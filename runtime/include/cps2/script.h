/**
 *    Name:        script.h
 *    Description: scripted controls for test runs: coins, the service and test buttons, the two players'
 *                 joysticks and six buttons, and memory pokes, applied when VBLANK starts in the frames a
 *                 text script names
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    A run that applies the same script at the same frame boundaries sees the same inputs, so two runs of the game
 *    (or the game and an emulator of the board) stay comparable frame by frame. The board has no DIP switches.
 *
 *    Script format, one event per line, '#' starts a comment:
 *      FRAME ACTION [ARGUMENTS]        FRAME is a frame number (the VBLANKs before it), or +N for N frames
 *                                      after the previous event
 *      press INPUT [FRAMES]            pressed for FRAMES frames (4 by default), then released
 *      hold INPUT / release INPUT      pressed / released until another event changes it
 *      poke ADDRESS VALUE              writes a byte through the bus (hexadecimal address and value)
 *      end                             the run ends with this frame
 *    INPUT: coin1 coin2 service1 test start1 start2, and for players 1-2 rightN leftN downN upN lpN mpN hpN
 *    lkN mkN hkN (the punches and kicks: MAME's buttons 1-3 and 4-6)
 */
#ifndef CPS2_SCRIPT_H
#define CPS2_SCRIPT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct cps2_script cps2_script;

/* NULL if the script cannot be read or parsed; 'error' then says what and where */
cps2_script *cps2_script_load(const char *path, char *error, size_t error_size);
void cps2_script_free(cps2_script *script);

/* Applies what is due in 'frame': call it when the frame's VBLANK starts, the moment MAME polls the
   controls, with the VBLANKs so far (frame 0 before the program starts) */
void cps2_script_apply(cps2_script *script, uint64_t frame);

/* Frames the script asks to run ('end'), or 0 if it does not say */
uint64_t cps2_script_frames(const cps2_script *script);

#ifdef __cplusplus
}
#endif

#endif
