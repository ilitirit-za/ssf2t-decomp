/**
 *    Name:        ai_reaction.h
 *    Description: a port's choice of how quickly the computer player reacts: the original's at once, or a number of
 *                 frames later
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    The computer player sees its opponent as the frame has them: each of its frames it looks for a threat (the
 *    opponent's attack flag, set at the attack's first frame, or the opponent's projectile in flight:
 *    src/players/cpu_ai.cpp's threat_pick), checks whether the opponent is within its close reach box (ai.cpp's
 *    close_check) and, at its script's anti-air opcode, whether the opponent is in the air (op_opponent_airborne_
 *    start); what it finds it answers in that frame. So it answers an attack 0 or 1 frames after the button.
 *    A delay of N frames: each of those is taken only once N of the board's frames have passed since it began (the
 *    frame game_ai_seen keeps for it, looked at the start of each of the computer's turns that is not frozen:
 *    ai_reaction_observe), so the answer comes N frames later, and an attack over sooner is not answered at all.
 *    The board's frames, not the computer's turns: at the Turbo speeds it takes more than one a frame, and the delay
 *    is the same time at every speed. What it keeps is the game's state (saved with it: game/state.h). 0 (the
 *    default, and in netplay and the checkers): the original's, nothing of the game's logic touched.
 */
#ifndef GAME_AI_REACTION_H
#define GAME_AI_REACTION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int game_ai_reaction_delay;    /* frames, 0 the original's */

/* What a side's computer player sees of its opponent, and since which of the board's frames (the frame each began) */
struct game_ai_seen_state
{
	uint32_t attack_since, air_since, close_since, projectile_since[2];
	uint16_t projectile[2];       /* the opponent's two projectile pointers, as last seen */
	uint8_t attack, air, close;   /* the opponent's attack flag set, in the air, within the close reach box */
	uint8_t close_seen;           /* (within it at this frame's close check) */
};
extern struct game_ai_seen_state game_ai_seen[2];

/* What it keeps, saved and loaded with the game's state, and cleared at the program's reset */
size_t ai_reaction_state_save(void *into, size_t room);
void ai_reaction_state_load(const void *from);

#ifdef __cplusplus
}
#endif

#endif
