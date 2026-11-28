/**
 *    Name:        reversal.h
 *    Description: a port's way into the game's own reversal: on the frame a player is let act again after a hit, a
 *                 guarded hit, a knockdown or a throw, a move started as if its command had been done in time
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    The game's reversal: a move's command done while the player is stunned (state 0x0E or 0x14) leaves its reversal
 *    id and strength in the player's record and the reversal flag and the commit latch up for that frame
 *    (action_hold_gate, src/players/player_common.cpp; some characters' entries read the one, some the other), and when the
 *    stun ends (wakeup_pending, which the stuns' last steps set) the return to neutral asks the character's reversal
 *    entry (reversal_entry_dispatch, src/players/player_states.cpp), which starts the move by the id. The hook is asked there
 *    first: what it answers is put in the record as the command would have put it, and the character's own entry does
 *    the rest (its checks too: the super meter, what the move needs). NULL, as in every run but Training Mode's, the
 *    game is as it was: the hook takes no time of the 68000's.
 */
#ifndef GAME_REVERSAL_H
#define GAME_REVERSAL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Asked as player 'player' (0 or 1) is let act again: true with the move's reversal id and strength (the ids the
   characters' strength picks publish, the strength 0, 2 or 4 for light, medium and heavy) to start it */
typedef bool (*game_reversal_request)(int player, uint8_t *id, uint8_t *strength);
extern game_reversal_request game_reversal_hook;

#ifdef __cplusplus
}
#endif
#endif
