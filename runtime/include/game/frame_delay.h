/**
 *    Name:        frame_delay.h
 *    Description: a port's choice of the frame delay: the original's, or one frame less between the game's frame
 *                 and its picture
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    The game shows a frame's work a frame after it could: its sprite pass writes the frame's sprite list into the
 *    object RAM bank the video does not show, and the bank is handed to the video (0x8040E0) only in the vblank
 *    interrupt, after the board has latched the object list for the next picture; the scroll registers it writes
 *    there are the values it kept at the vblank before, the camera's of two frames past. Both wait the same frame, so
 *    the sprites and the layers agree.
 *    Reduced: the bank is handed to the video as the sprite pass ends (src/system/sprite.cpp), and the vblank
 *    interrupt takes the scroll values from the camera as it is before writing them (src/system/frame_video.cpp): the
 *    picture of a frame's work comes one frame sooner, the sprites and the layers still together. The game's logic,
 *    its timing and its cycles are the same; its video registers and object RAM bank change at other moments, so its
 *    state differs (the checkers compare the original's: they run with it off, and netplay's peers take the host's).
 *    0 (the default): the original's.
 */
#ifndef GAME_FRAME_DELAY_H
#define GAME_FRAME_DELAY_H

#ifdef __cplusplus
extern "C" {
#endif

extern int game_frame_delay_reduced;

#ifdef __cplusplus
}
#endif

#endif
