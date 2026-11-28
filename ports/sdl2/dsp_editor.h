/**
 *    Name:        dsp_editor.h
 *    Description: the DSP panel: the QSound chip's mixing (game/audio_tweaks.h) changed while the game goes on
 *                 under it, heard as it is changed
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    Unlike the options screen and the colour editor, the panel does not stop the game: the window keeps running
 *    its frames and queueing their sound, and the panel is drawn over the picture, so that every change is heard
 *    at once (as soon as the sound already queued has played: the window shortens its queue while the panel is up).
 *    The settings hold what the panel sets (settings.h's dsp_*), and the window hands them to the chip; in netplay
 *    they are not handed over at all, and the panel says so.
 */
#ifndef SSF2T_SDL2_DSP_EDITOR_H
#define SSF2T_SDL2_DSP_EDITOR_H

#include <SDL.h>
#include <stdbool.h>

/* The panel up or down (the window's F4) */
void dsp_editor_toggle(void);
bool dsp_editor_open(void);

/* A key while it is up: true when the panel took it */
bool dsp_editor_key(const SDL_KeyboardEvent *key);

/* Over the game's picture ('place', where the frame is in the window) */
void dsp_editor_draw(SDL_Rect place);

/* The settings' mixing into the chip, or nothing of it while a netplay match is on (the game's own sound then) */
void dsp_editor_apply(bool online);

#endif
