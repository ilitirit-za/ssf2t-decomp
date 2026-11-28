/**
 *    Name:        pads.h
 *    Description: a player's controls as one word (pressed bits set), and the board's inputs (active low) made of the
 *                 two players' words: what netplay sends of a frame's input
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef CPS2_PADS_H
#define CPS2_PADS_H

#include "cps2/machine.h"

#include <stdint.h>

enum
{
	CPS2_PAD_RIGHT = 0x001, CPS2_PAD_LEFT = 0x002, CPS2_PAD_DOWN = 0x004, CPS2_PAD_UP = 0x008,
	CPS2_PAD_LP = 0x010, CPS2_PAD_MP = 0x020, CPS2_PAD_HP = 0x040, CPS2_PAD_LK = 0x080, CPS2_PAD_MK = 0x100,
	CPS2_PAD_HK = 0x200, CPS2_PAD_START = 0x400, CPS2_PAD_COIN = 0x800
};

/* Player 'player''s word in the board's inputs */
static inline uint16_t cps2_pad_from_inputs(int player, uint16_t in0, uint16_t in1, uint16_t in2)
{
	const uint16_t i0 = (uint16_t)~in0, i1 = (uint16_t)~in1, i2 = (uint16_t)~in2;
	uint16_t pad = (uint16_t)((i0 >> (8 * player)) & 0x7F);

	if (player == 0)
		pad |= (uint16_t)((i1 & CPS2_P1_BUTTON4 ? CPS2_PAD_LK : 0) | (i1 & CPS2_P1_BUTTON5 ? CPS2_PAD_MK : 0)
			| (i1 & CPS2_P1_BUTTON6 ? CPS2_PAD_HK : 0) | (i2 & CPS2_START1 ? CPS2_PAD_START : 0)
			| (i2 & CPS2_COIN1 ? CPS2_PAD_COIN : 0));
	else
		pad |= (uint16_t)((i1 & CPS2_P2_BUTTON4 ? CPS2_PAD_LK : 0) | (i1 & CPS2_P2_BUTTON5 ? CPS2_PAD_MK : 0)
			| (i2 & CPS2_P2_BUTTON6 ? CPS2_PAD_HK : 0) | (i2 & CPS2_START2 ? CPS2_PAD_START : 0)
			| (i2 & CPS2_COIN2 ? CPS2_PAD_COIN : 0));
	return pad;
}

/* The board's inputs of the two players' words, every other input (the test switch, the service coin) released */
static inline void cps2_inputs_from_pads(const uint16_t pads[2], uint16_t *in0, uint16_t *in1, uint16_t *in2)
{
	uint16_t i0 = 0, i1 = 0, i2 = 0;

	for (int player = 0; player < 2; player++)
	{
		const uint16_t pad = pads[player];

		i0 |= (uint16_t)((pad & 0x7F) << (8 * player));
		if (player == 0)
			i1 |= (uint16_t)((pad & CPS2_PAD_LK ? CPS2_P1_BUTTON4 : 0) | (pad & CPS2_PAD_MK ? CPS2_P1_BUTTON5 : 0)
				| (pad & CPS2_PAD_HK ? CPS2_P1_BUTTON6 : 0));
		else
			i1 |= (uint16_t)((pad & CPS2_PAD_LK ? CPS2_P2_BUTTON4 : 0) | (pad & CPS2_PAD_MK ? CPS2_P2_BUTTON5 : 0));
		if (player == 1 && (pad & CPS2_PAD_HK))
			i2 |= CPS2_P2_BUTTON6;
		if (pad & CPS2_PAD_START)
			i2 |= player == 0 ? CPS2_START1 : CPS2_START2;
		if (pad & CPS2_PAD_COIN)
			i2 |= player == 0 ? CPS2_COIN1 : CPS2_COIN2;
	}
	*in0 = (uint16_t)~i0;
	*in1 = (uint16_t)~i1;
	*in2 = (uint16_t)~i2;
}

#endif
