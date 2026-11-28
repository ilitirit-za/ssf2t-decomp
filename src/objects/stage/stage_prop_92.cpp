/**
 *    Name:        objects/stage/stage_prop_92.cpp
 *    Description: the stage object of type 0x92 (stage_objects_92_spawn's): a prop that shows its variant's
 *                 animation, variant 0 only while the player of its side is or was human
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06CC6E), called by the stage objects' loop: start, draw, free. 'unused' not read, the loop's
   zero word (the original's D0). 'jump_word' the word it hands back, the state's jump table word in its low word
   (the original's D1). */
uint32_t stage_prop_92::step(uint32_t unused, uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, stage_prop_92_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case START:
		return start(jump_word);
	case DRAW:
		return draw(state, jump_word);
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return jump_word;
	default:
		invalid_jump(stage_prop_92_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Takes the stage's tile bank, draws in list 6 on no plane and starts its variant's animation, then draws at
   once. 'jump_word' the jump table word, handed on to draw (the original's D1). */
uint32_t stage_prop_92::start(uint32_t jump_word)
{
	object->state += 2u;
	object->tile_bank = stage_object_tile_bank;
	object->list_index = 6u;
	object->plane_sel = 0xFFu;
	cycles(106);
	const uint32_t anim_offset = anim::install(object->variant, rom_pointer(stage_prop_92_init_anim_table_ADDRESS), object);
	return draw((uint16_t)anim_offset, jump_word);
}

/* Draws by its variant (the table at 0x06CCB2): variant 0 while the player of its side is or was human
   (side_joined_end), variant 1 always. The original reads the table by the variant over the high byte of 'state' (the
   original's D0): the state (2) from step, but from start the offset anim::install leaves in it; the switch stays on
   the table's offset, which that index may take past the table's two entries. 'jump_word' the word whose low word
   takes the variant's jump table word (the original's D1). */
uint32_t stage_prop_92::draw(uint16_t state, uint32_t jump_word)
{
	uint16_t variant_index = state;
	set_low_byte(variant_index, object->variant);
	uint32_t jump_entry = jump_word;
	set_low_word(jump_entry, stage_prop_92_draw_table[(int16_t)(variant_index * 2u) / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)jump_entry)
	{
	case 0x4u:
		return side_joined_end(jump_entry);
	case 0x1Eu:
		return variant_2_draw(jump_entry);
	default:
		invalid_jump(stage_prop_92_draw_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* Draws (obj_class_dispatch). 'jump_word' the jump table word, handed on to obj_class_dispatch (the original's D1). */
uint32_t stage_prop_92::variant_2_draw(uint32_t jump_word)
{
	cycles(10);
	return obj_class_dispatch(jump_word);
}
