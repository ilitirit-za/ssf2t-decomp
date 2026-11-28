/**
 *    Name:        objects/linked/linked_obj_7b.cpp
 *    Description: the linked game's object of type 0x7B: a slot's character (its variant the slot), with its
 *                 colours: this board's two from the round's players, the other board's once their transfer
 *                 has come
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x063826), called by the object loop: its init, its drawing, and its end. 'loop_word' the
   object loop's zeroed word, unused (the original's D0). 'jump_word' the state table's word, then what the handler
   it runs leaves (the original's D1). */
void linked_obj_7b::step(uint32_t loop_word, uint32_t &jump_word, uint32_t &copy_count)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7b_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init(jump_word, copy_count);
		return;
	case DRAW:
		jump_word = draw(jump_word);
		return;
	case FREE:
	case FREE_6:
		obj_types_77_86_free();
		return;
	default:
		invalid_jump(linked_obj_7b_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Its init's substates (0x063846): its own board's slots take their character at once; the others wait for
   the other board's transfer. 'jump_word' the state table's word, then what the handler leaves (the original's D1).
   'copy_count' the colour copy's count (0xFFFF) in its low word (the original's D2). */
void linked_obj_7b::init(uint32_t &jump_word, uint32_t &copy_count)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_word, linked_obj_7b_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case PICK:
		pick(jump_word, copy_count);
		return;
	case AWAIT_TRANSFER:
		jump_word = await_transfer(jump_word);
		return;
	default:
		invalid_jump(linked_obj_7b_step_state_0_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Puts it in draw list 0 with palette variant + 1. A slot of the other board waits (AWAIT_TRANSFER). One of
   this board's (twice the board, or one more) moves on with the character of the round's player its slot
   is (player 1's if bit (variant & 1) of round_winner is set, else player 2's), as animation and step_index,
   copies its eight pairs of colours (the table 0x063984) into its palette (0x900020 + variant * 0x20) under
   the old ones' brightness bits, and faces by the slot's side (variant & 1), the other way if round_winner
   is 1. 'brightness_bits' the last colour pair's brightness bits (the original's D1).
   'copy_count' the colour copy's count (0xFFFF) in its low word (the original's D2). */
void linked_obj_7b::pick(uint32_t &brightness_bits, uint32_t &copy_count)
{
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	object->palette_override = 1u;
	object->palette = (object->palette & 0xFF00u) | (object->variant + 1u & 0xFFu);

	const uint8_t own_slot = (uint8_t)(link_board_id * 2u);
	cycles((own_slot == object->variant) ? 114 : 112);
	if (own_slot != object->variant)
	{
		cycles(((uint8_t)(own_slot + 1u) == object->variant) ? 26 : 24);
		if ((uint8_t)(own_slot + 1u) != object->variant)
		{
			object->substate += 2u;
			cycles(32);
			return;
		}
	}

	object->state += 2u;
	uint32_t character = players[PLAYER_1]->character;
	object->step_index = character;
	const uint32_t side_bit = shl32(1u, (int)(uint8_t)(object->variant & 1u));
	cycles((round_winner & side_bit) != 0u ? 88 : 86);
	if ((round_winner & side_bit) == 0u)
	{
		character = players[PLAYER_2]->character;
		object->step_index = character;
		cycles(24);
	}
	cycles(26);
	anim::install(character, rom_pointer(linked_obj_anim_table_ADDRESS), object);

	uint32_t palette = GFX_RAM_900020 + (uint16_t)((uint32_t)object->variant << 5);
	uint32_t colours = 0x63984u + (uint16_t)((uint32_t)object->step_index << 5);
	uint16_t count = 7u;
	cycles(116);
	do
	{
		brightness_bits = io_read32(palette) & ~0xFFF0FFFu;
		io_write32(palette, (DATA32(colours) & 0xFFF0FFFu) | brightness_bits);
		count--;
		colours += 4u;
		palette += 4u;
		cycles((count != 0xFFFFu) ? 86 : 90);
	} while (count != 0xFFFFu);

	object->facing = object->variant & 1u;
	cycles((round_winner != 1u) ? 58 : 56);
	if (round_winner == 1u)
	{
		object->facing ^= 1u;
		cycles(20);
	}
	cycles(16);
	set_low_word(copy_count, count);
}

/* Waits while the worker is done (worker_done) or the transfer has not started (xfer_started); then moves
   on with the character its slot goes to (slot_dest_a): its colours (the table 0x063984) into its palette
   (0x900020 + variant * 0x20), its animation, and faces by the slot's side (variant & 1), the other way if
   its pair's bit of slot_pair_swap is set. Hands back 'jump_word', with slot_pair_swap in its low byte once it
   moves on (the original's D1). */
uint32_t linked_obj_7b::await_transfer(uint32_t jump_word)
{
	uint32_t swap_word = jump_word;
	cycles((worker_done != 0u) ? 22 : 24);
	if (worker_done != 0u)
	{
		cycles(16);
		return swap_word;
	}
	cycles((xfer_started == 0u) ? 22 : 24);
	if (xfer_started == 0u)
	{
		cycles(16);
		return swap_word;
	}

	object->state += 2u;
	const uint16_t variant = object->variant;
	uint32_t colours = 0x63984u + (uint16_t)((uint32_t)RAM8(slot_dest_a_ADDRESS + variant) << 5);
	uint32_t palette = GFX_RAM_900020 + (uint16_t)((uint32_t)object->variant << 5);
	cycles(160);
	copy_8_lwords(colours, palette);
	cycles(64);
	anim::install(RAM8(slot_dest_a_ADDRESS + object->variant), rom_pointer(linked_obj_anim_table_ADDRESS), object);

	object->facing = object->variant & 1u;
	set_low_byte(swap_word, slot_pair_swap);
	const uint32_t pair_bit = shl32(1u, (int)(object->variant & 6u));
	cycles((swap_word & pair_bit) == 0u ? 80 : 78);
	if ((swap_word & pair_bit) != 0u)
	{
		object->facing ^= 1u;
		cycles(20);
	}
	cycles(16);
	return swap_word;
}

/* Draws it. 'dispatch_word' the word handed to the draw dispatch, as it leaves it (the original's D1). */
uint32_t linked_obj_7b::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}
