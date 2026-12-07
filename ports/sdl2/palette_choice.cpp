/**
 *    Name:        palette_choice.cpp
 *    Description: the players' choice of a custom colour on the character select screen (palette_choice.h)
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    30-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "palette_choice.h"

#include "akuma_choice.h"
#include "board_io.h"
#include "cps2/pads.h"

#include <string.h>

#define SELECT_CHOOSING   2
#define PLAYER_CHARACTER  0x391u    /* u8: the character, 0-15: the one under the cursor while choosing */
#define PLAYER_CHOSEN     0x3B5u    /* u8: the choice made (select_chosen) */
#define PLAYER_AKUMA      0x3BDu    /* u8: Akuma (char_akuma) */
#define DIRECTIONS        (CPS2_PAD_RIGHT | CPS2_PAD_LEFT | CPS2_PAD_DOWN | CPS2_PAD_UP)

void palette_choice_start(palette_choice_state *state)
{
	memset(state, 0, sizeof(*state));
}

bool palette_choice_choosing(int side)
{
	return ram8(RAM_SELECT_STATE) == SELECT_CHOOSING && (ram8(RAM_PLAYERS_IN_PLAY) & (1 << side))
		&& !ram8(RAM_PLAYER(side) + PLAYER_CHOSEN);
}

bool palette_choice_frame(palette_choice_state *state, game_inputs *inputs)
{
	bool stepped = false;

	for (int side = 0; side < 2; side++)
	{
		const uint16_t pad = cps2_pad_from_inputs(side, inputs->in0, inputs->in1, inputs->in2);
		const uint8_t held = (uint8_t)(pad & DIRECTIONS);

		if (!palette_choice_choosing(side) || !(pad & CPS2_PAD_COIN))
		{
			state->holding[side] = 0;
			state->last_pad[side] = held;
			continue;
		}
		const uint8_t pressed = (uint8_t)(held & ~state->last_pad[side]);
		/* (Akuma armed on Ryu: Akuma's colours, akuma_choice.h) */
		const int character = ram8(RAM_PLAYER(side) + PLAYER_AKUMA) || akuma_choice_armed(side) ? 16
			: ram8(RAM_PLAYER(side) + PLAYER_CHARACTER);
		state->holding[side] = 1;
		state->last_pad[side] = held;
		if (character < PALETTE_CHOICE_CHARACTERS && (pressed & (CPS2_PAD_LEFT | CPS2_PAD_RIGHT)))
		{
			state->steps[side][character] = (int8_t)(state->steps[side][character]
				+ ((pressed & CPS2_PAD_RIGHT) ? 1 : -1));
			stepped = true;
		}
		/* (the game sees neither: active low, released) */
		inputs->in0 = (uint16_t)(inputs->in0 | (0x0F << (8 * side)));
		inputs->in2 = (uint16_t)(inputs->in2 | (side ? CPS2_COIN2 : CPS2_COIN1));
	}
	return stepped;
}
