/**
 *    Name:        moves.h
 *    Description: what each character can be made to do: the normals, the jumps, the specials in each strength and
 *                 the supers
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    The training dummy's reversals (training_aids.cpp) are chosen from these. A special or a super is started by
 *    the game's own reversal (game/reversal.h) by the id its command would have left; a normal or a jump is done
 *    from the controls. The command shown is in numpad digits facing right (6 forward, 2 down), "[4]" a charge.
 */
#ifndef SSF2T_SDL2_MOVES_H
#define SSF2T_SDL2_MOVES_H
#include <stdbool.h>
#include <stdint.h>

/* the characters by the game's ids (a player's record +0x391) */
enum
{
	CHAR_RYU, CHAR_HONDA, CHAR_BLANKA, CHAR_GUILE, CHAR_KEN, CHAR_CHUN, CHAR_ZANGIEF, CHAR_DHALSIM, CHAR_DICTATOR,
	CHAR_SAGAT, CHAR_BOXER, CHAR_CLAW, CHAR_CAMMY, CHAR_HAWK, CHAR_FEI, CHAR_DEEJAY, CHARACTERS
};

enum
{
	MOVE_MASH  = 1,     /* the button pressed over and over */
	MOVE_HOLD  = 2,     /* the buttons held, and let go to do it (Balrog's Turn Punch) */
	MOVE_SUPER = 4,
	MOVE_NORMAL = 8     /* a normal or a jump: from the controls */
};

#define MOVES_MOST 64

typedef struct
{
	char name[32];
	const char *motion;    /* the command, to be shown; a normal's or a jump's direction (5 none) */
	uint16_t buttons;      /* PAD_* (board_io.h) */
	uint8_t flags;         /* MOVE_* */
	int8_t id;             /* the game's reversal id (game/reversal.h), -1 a normal or a jump */
	uint8_t strength;      /* 0, 2 or 4 */
} move;

/* The character's moves in the order the panel shows them (its old version's, or Akuma's): how many */
int moves_list(int character, bool old, bool akuma, move *out, int most);
#endif
