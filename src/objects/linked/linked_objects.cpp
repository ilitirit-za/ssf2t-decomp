/**
 *    Name:        objects/linked/linked_objects.cpp
 *    Description: what the objects of the linked game (two boards playing each other) share: a slot's parts'
 *                 wait for the frame after their spawn, and the palette the slots and the board's banner cycle
 *    Version:     0.1.0
 *    Created:     18-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Whether it is still the frame a slot's part (types 0x81 to 0x86) was spawned on (its trigger_frame, the
   slot's frame_number then): its init waits for the next one. The original has this at the head of each
   part's init. */
bool linked_objects::before_trigger(uint8_t trigger_frame)
{
	cycles((frame_number != trigger_frame) ? 34 : 32);
	if (frame_number != trigger_frame)
		return false;
	cycles(16);
	return true;
}

/* Copies the next of the palette's nine steps (the object's timer, 0 to 8) for the board and `side` (from the
   table obj_type_data) into the palette 0x900220 (side 0: 0x900200), eight pairs of colours or'd over the old
   ones' brightness bits (0xF000F000). D1 the last colour copied; hands back the count register the copy leaves (0xFFFF). The original
   has this twice (linked_obj_7d's palette, by its spawn_param, and linked_slots_79's, by its variant). 'colour' the
   last colour long written (the original's D1). */
uint16_t linked_objects::palette_cycle(uint8_t side, uint32_t &colour)
{
	const uint16_t board_x2 = (uint16_t)(link_board_id * 2u);
	uint32_t colours = obj_type_data_ADDRESS
		+ (int16_t)obj_type_data[((board_x2 & ~0xFFu) | (uint8_t)(board_x2 + side)) & 0x7FFFu]
		+ (uint16_t)((uint32_t)object->timer << 5);
	uint32_t palette = 0x900220u;
	cycles((side != 0u) ? 144 : 142);
	if (side == 0u)
	{
		palette = 0x900200u;
		cycles(12);
	}

	uint16_t count = 7u;
	cycles(8);
	do
	{
		colour = DATA32(colours);
		io_write32(palette, (io_read32(palette) & ~0xFFF0FFFu) | colour);
		count--;
		colours += 4u;
		palette += 4u;
		cycles((count != 0xFFFFu) ? 70 : 74);
	} while (count != 0xFFFFu);

	object->timer++;
	cycles((object->timer != 9u) ? 42 : 40);
	if (object->timer == 9u)
	{
		object->timer = 0u;
		cycles(16);
	}
	return count;
}
