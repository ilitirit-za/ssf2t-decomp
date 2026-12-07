/**
 *    Name:        akuma_choice.cpp
 *    Description: Akuma on the character select screen (akuma_choice.h)
 *    Version:     0.1.0
 *    Created:     30-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "akuma_choice.h"

#include "board_io.h"
#include "palette_choice.h"
#include "cps2/pads.h"

#include <string.h>

#define PLAYER_CODE_STATE  0x0A2u    /* u8: the Akuma code's state (select.akuma_code_state): 1 armed, 2 chosen */
#define PLAYER_CODE_FRAMES 0x0A1u    /* u8: its frame count (select.akuma_code_frames) */
#define PLAYER_SHOWN_PORTRAIT 0x0A4u /* u8: the colour the large portrait was drawn in (select.shown_portrait) */
#define PLAYER_CHARACTER   0x391u    /* u8: the character under the cursor while choosing */
#define PLAYER_CONFIRM     0x3ACu    /* u8: the confirm timer (select_confirm_timer), running once the character is chosen */
#define PLAYER_COLOUR      0x3B1u    /* u8: the colour (0xA and on: Akuma's, his portrait the game's silhouette) */
#define PLAYER_AKUMA       0x3BDu    /* u8: Akuma (char_akuma) */
#define CHAR_RYU           0
#define CHAR_KEN           4         /* the bottom row's first: Right from the place, as from M. Bison's */
#define CHAR_BISON         8         /* the bottom row's last: the place is right of his */
#define CHAR_SAGAT         9         /* the top row's last: above the place */
#define AKUMA_COLOUR       0xAu
#define START_COLOUR       6         /* the colour the side's Start chooses (select::choose_by_button) */
#define CURSOR_SOUND       0x42u     /* the cursor's move, as move_cursor posts it */
#define RAM_SOUND_WRITE    0xFF0A7Au /* u16: the sound requests' ring, where the next goes (sound_req_write) */
#define RAM_SOUND_RING     0xFF0A7Eu /* 16 bytes each: the sound id, the pan and a third long (sound_req_ring) */
#define DIRECTIONS         (CPS2_PAD_RIGHT | CPS2_PAD_LEFT | CPS2_PAD_DOWN | CPS2_PAD_UP)
#define PUNCHES            (CPS2_PAD_LP | CPS2_PAD_MP | CPS2_PAD_HP)
#define BUTTONS            (PUNCHES | CPS2_PAD_LK | CPS2_PAD_MK | CPS2_PAD_HK | CPS2_PAD_START)

static const akuma_choice_state *current;

void akuma_choice_start(akuma_choice_state *state)
{
	memset(state, 0, sizeof(*state));
}

void akuma_choice_use(const akuma_choice_state *state)
{
	current = state;
}

const akuma_choice_state *akuma_choice_current(void)
{
	return current;
}

bool akuma_choice_armed(int side)
{
	return current && side >= 0 && side < 2 && current->phase[side] == AKUMA_CHOICE_ARMED;
}

/* A side's controls in the inputs replaced by 'pad', the other side's and the rest (the test switch, the service coin)
   as they were */
static void put_pad(game_inputs *inputs, int side, uint16_t pad)
{
	uint16_t pads[2] = { cps2_pad_from_inputs(0, inputs->in0, inputs->in1, inputs->in2),
		cps2_pad_from_inputs(1, inputs->in0, inputs->in1, inputs->in2) };
	const uint16_t all[2] = { 0xFFF, 0xFFF };
	uint16_t mask0, mask1, mask2, in0, in1, in2;

	pads[side] = pad;
	cps2_inputs_from_pads(all, &mask0, &mask1, &mask2);    /* (the pads' bits: 0 in these, active low) */
	cps2_inputs_from_pads(pads, &in0, &in1, &in2);
	inputs->in0 = (uint16_t)((inputs->in0 & mask0) | (in0 & ~mask0));
	inputs->in1 = (uint16_t)((inputs->in1 & mask1) | (in1 & ~mask1));
	inputs->in2 = (uint16_t)((inputs->in2 & mask2) | (in2 & ~mask2));
}

static void arm(int side, uint8_t state)
{
	set_ram8(RAM_PLAYER(side) + PLAYER_CODE_STATE, state);
	set_ram8(RAM_PLAYER(side) + PLAYER_CODE_FRAMES, 0);
}

/* The cursor's move sound on the side's side, as move_cursor posts it (player 1's pan 0, player 2's 0x2000) */
static void cursor_sound(int side)
{
	const uint16_t write = ram16(RAM_SOUND_WRITE);
	const uint32_t at = RAM_SOUND_RING + write;

	for (uint32_t word = 0; word < 8; word++)
		set_ram16(at + 2u * word, 0);
	set_ram16(at + 2u, CURSOR_SOUND);
	set_ram16(at + 6u, (uint16_t)(side ? 0x2000u : 0u));
	set_ram16(RAM_SOUND_WRITE, (uint16_t)((write + 0x10u) & 0xFF0u));
}

/* The side's cursor onto a character of the grid as the game would have moved it there (the game takes the frame's
   character as the one shown: the colour is the rule's to set, the sound too) */
static void place_on(int side, uint8_t character, uint8_t colour)
{
	set_ram8(RAM_PLAYER(side) + PLAYER_CHARACTER, character);
	set_ram8(RAM_PLAYER(side) + PLAYER_COLOUR, colour);
	cursor_sound(side);
}

void akuma_choice_frame(akuma_choice_state *state, game_inputs *inputs)
{
	if (state->banned)
	{
		/* (the host's: no Akuma; the place not shown, and the game's own code taken back as soon as it is armed or
		   chosen) */
		for (int side = 0; side < 2; side++)
		{
			const uint8_t code = ram8(RAM_PLAYER(side) + PLAYER_CODE_STATE);
			if (code == 1 || code == 2)
				arm(side, 0);
			state->phase[side] = AKUMA_CHOICE_NONE;
		}
		return;
	}
	for (int side = 0; side < 2; side++)
	{
		const uint16_t pad = cps2_pad_from_inputs(side, inputs->in0, inputs->in1, inputs->in2);
		const uint16_t pressed = (uint16_t)(pad & ~state->last_pad[side]);
		const bool choosing = palette_choice_choosing(side);
		uint8_t *phase = &state->phase[side];

		state->last_pad[side] = pad;
		state->held_back[side] &= pad;
		if (state->held_back[side])
			put_pad(inputs, side, (uint16_t)(pad & ~state->held_back[side]));
		switch (*phase)
		{
		case AKUMA_CHOICE_NONE:
			/* Right from M. Bison's: his place (Select held: the colours' own, which has taken the directions away) */
			if (choosing && !(pad & CPS2_PAD_COIN) && (pressed & CPS2_PAD_RIGHT)
				&& ram8(RAM_PLAYER(side) + PLAYER_CHARACTER) == CHAR_BISON && !ram8(RAM_PLAYER(side) + PLAYER_AKUMA))
			{
				*phase = AKUMA_CHOICE_ARMED;
				place_on(side, CHAR_RYU, AKUMA_COLOUR);    /* (his record is Ryu's; his colours, his portrait) */
				arm(side, 1);
				state->held_back[side] |= (uint16_t)(pad & DIRECTIONS);
				put_pad(inputs, side, (uint16_t)(pad & ~DIRECTIONS));
			}
			break;
		case AKUMA_CHOICE_ARMED:
			if (!choosing)
			{
				/* chosen by the select's clock on his place: his, as a button would have made him */
				if (ram8(RAM_PLAYER(side) + PLAYER_CONFIRM) && !ram8(RAM_PLAYER(side) + PLAYER_AKUMA))
				{
					arm(side, 2);
					*phase = AKUMA_CHOICE_CHOSEN;
				}
				else
					*phase = AKUMA_CHOICE_NONE;
				break;
			}
			if (pad & CPS2_PAD_COIN)
			{
				put_pad(inputs, side, (uint16_t)(pad & ~DIRECTIONS));
				break;    /* (Select held: the colours'; the cursor stays) */
			}
			if (pressed & DIRECTIONS)
			{
				/* off his place: Left back to M. Bison, Up or Down to Sagat above, Right on to the row's first */
				*phase = AKUMA_CHOICE_NONE;
				arm(side, 0);
				place_on(side, (pressed & CPS2_PAD_LEFT) ? CHAR_BISON : (pressed & CPS2_PAD_RIGHT) ? CHAR_KEN
					: CHAR_SAGAT, 0);
				state->held_back[side] |= (uint16_t)(pad & DIRECTIONS);
				put_pad(inputs, side, (uint16_t)(pad & ~DIRECTIONS));
				break;
			}
			if (pressed & BUTTONS)
			{
				/* the choice: Start for the game, its code's last part (state 2); the portrait kept his (Start
				   chooses colour 6, which would draw Ryu's for a frame) */
				*phase = AKUMA_CHOICE_CHOSEN;
				set_ram8(RAM_PLAYER(side) + PLAYER_SHOWN_PORTRAIT, START_COLOUR);
				put_pad(inputs, side, (uint16_t)((pad & ~(BUTTONS | DIRECTIONS)) | CPS2_PAD_START));
				break;
			}
			put_pad(inputs, side, (uint16_t)(pad & ~DIRECTIONS));    /* (a direction held: the cursor stays) */
			break;
		case AKUMA_CHOICE_CHOSEN:
			/* the three punches together, newly pressed (the frame before had no button) */
			*phase = AKUMA_CHOICE_PUNCHED;
			put_pad(inputs, side, (uint16_t)((pad & ~(BUTTONS | DIRECTIONS)) | PUNCHES));
			break;
		case AKUMA_CHOICE_PUNCHED:
		default:
			/* released, and done: the game has made the player Akuma */
			*phase = AKUMA_CHOICE_NONE;
			put_pad(inputs, side, (uint16_t)(pad & ~(BUTTONS | DIRECTIONS)));
			break;
		}
	}
}
