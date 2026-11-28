/**
 *    Name:        board.h
 *    Description: which sound board the decompiled sound program (src/sound/) runs on: the sequencer or the timed
 *                 board
 *    Version:     0.1.0
 *    Created:     10-11-2026
 *    Modified:    10-11-2026
 *
 *    license:BSD-3-Clause
 *    Both are linked in (runtime/src/sound_select.cpp), each behind the reference's interface (csound.h):
 *
 *    - the sequencer (sound_sequencer.cpp): the program a tick at a time, with no Z80; a command plays at the
 *      tick it comes in;
 *    - the timed board (sound_board.cpp): the program with the Z80's time, cycle by cycle, as the arcade board
 *      runs it; a command can wait there while the track work of a tick runs late.
 *
 *    The choice is made before cs_attach and holds until the program ends.
 */
#ifndef SOUND_BOARD_H
#define SOUND_BOARD_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
	SOUND_SEQUENCER,      /* (the default) */
	SOUND_TIMED_BOARD
} sound_board_kind;

/* The board the sound program runs on: call it before cs_attach */
void sound_board_choose(sound_board_kind kind);
sound_board_kind sound_board_chosen(void);

#ifdef __cplusplus
}
#endif

#endif
