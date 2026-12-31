/**
 *    Name:        shadow_env_shim.cpp
 *    Description: what the Shadow (ports/sdl2/shadow.h) needs of the window, for a build that has no window:
 *                 the players' controls in the board's inputs, the attack box of the frame shown, and nothing at
 *                 all where it would draw its readout
 *    Version:     0.1.0
 *    Created:     11-12-2026
 *    Modified:    11-12-2026
 *
 *    license:BSD-3-Clause
 *    The Shadow asks the window for very little: pad_read and pad_write (ports/sdl2/modes.cpp), one box from the
 *    training aids (ports/sdl2/training_aids.cpp, whose rest is all drawing), and four things it draws its
 *    readout with. Those are given here as they are there, so that runtime/src/env.cpp can set the Shadow
 *    against something else with no screen in the way.
 */
#include "board_io.h"
#include "frontend.h"
#include "letters.h"
#include "training_aids.h"

#include "cps2/machine.h"
#include "game/data.h"

#include <stdint.h>

/* ---- the controls (ports/sdl2/modes.cpp's, as they are there) ---- */

uint16_t pad_read(int player)
{
	const uint16_t in0 = (uint16_t)~cps2_board.in0, in1 = (uint16_t)~cps2_board.in1,
		in2 = (uint16_t)~cps2_board.in2;
	uint16_t pad = (uint16_t)((in0 >> (8 * player)) & 0x7F);

	if (player == 0)
		pad |= (uint16_t)((in1 & CPS2_P1_BUTTON4 ? PAD_LK : 0) | (in1 & CPS2_P1_BUTTON5 ? PAD_MK : 0)
			| (in1 & CPS2_P1_BUTTON6 ? PAD_HK : 0) | (in2 & CPS2_START1 ? PAD_START : 0)
			| (in2 & CPS2_COIN1 ? PAD_COIN : 0));
	else
		pad |= (uint16_t)((in1 & CPS2_P2_BUTTON4 ? PAD_LK : 0) | (in1 & CPS2_P2_BUTTON5 ? PAD_MK : 0)
			| (in2 & CPS2_P2_BUTTON6 ? PAD_HK : 0) | (in2 & CPS2_START2 ? PAD_START : 0)
			| (in2 & CPS2_COIN2 ? PAD_COIN : 0));
	return pad;
}

static void put_bit(uint16_t *port, uint16_t bit, bool pressed)
{
	*port = pressed ? (uint16_t)(*port & ~bit) : (uint16_t)(*port | bit);
}

void pad_write(int player, uint16_t pad)
{
	const int shift = 8 * player;

	cps2_board.in0 = (uint16_t)((cps2_board.in0 & ~(0x7F << shift)) | ((~pad & 0x7F) << shift));
	put_bit(&cps2_board.in1, player == 0 ? CPS2_P1_BUTTON4 : CPS2_P2_BUTTON4, pad & PAD_LK);
	put_bit(&cps2_board.in1, player == 0 ? CPS2_P1_BUTTON5 : CPS2_P2_BUTTON5, pad & PAD_MK);
	put_bit(player == 0 ? &cps2_board.in1 : &cps2_board.in2, player == 0 ? CPS2_P1_BUTTON6 : CPS2_P2_BUTTON6,
		pad & PAD_HK);
	put_bit(&cps2_board.in2, player == 0 ? CPS2_START1 : CPS2_START2, pad & PAD_START);
	put_bit(&cps2_board.in2, player == 0 ? CPS2_COIN1 : CPS2_COIN2, pad & PAD_COIN);
}

/* ---- the attack box (ports/sdl2/training_aids.cpp's box_of, the attack list alone) ---- */

#define GROUND_Y 40

static uint8_t program8(uint32_t address)
{
	address &= 0xFFFFFFu;
	return address < GAME_PROGRAM_SIZE ? game_program[address] : 0u;
}

bool aids_attack_box(int player, int *bottom, int *top)
{
	const uint32_t base = RAM_PLAYER(player);
	const uint32_t frame = ram32(base + PLAYER_ANIM_PTR), table = ram32(base + PLAYER_HITBOX_PTR);
	uint8_t id;

	if (!frame || !table || !(id = program8(frame + 0x0Cu)))
		return false;
	/* (a signed word from the table set's base, the id a signed byte scaled by the record's size) */
	const uint32_t list_at = table + 0x06u;
	const int16_t list_from = (int16_t)(program8(list_at) << 8 | program8(list_at + 1u));
	const uint32_t record = (uint32_t)((int32_t)table + list_from + (int8_t)id * 16);
	const int y = (int16_t)ram16(base + PLAYER_Y) + (int8_t)program8(record + 1u);
	const int half_height = (int8_t)program8(record + 3u);

	*bottom = y - half_height - GROUND_Y;
	*top = y + half_height - GROUND_Y;
	return true;
}

/* ---- the readout it would draw: there is no screen, so there is nothing to draw it on ---- */

letters frontend_font;

int letters_width(const letters *, const char *, int)
{
	return 0;
}

void letters_draw_at(const letters *, const char *, int, int, int, SDL_Color)
{
}

void display_fill(SDL_Rect, SDL_Color)
{
}

/* Akuma's place on the select screen (ports/sdl2/akuma_choice.h): nothing chooses him here, so no side is ever
   armed for him */
bool akuma_choice_armed(int)
{
	return false;
}
