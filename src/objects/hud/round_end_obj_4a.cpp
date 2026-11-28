/**
 *    Name:        objects/hud/round_end_obj_4a.cpp
 *    Description: the object of type 0x4A: a round-end animation at the screen's centre that changes to its
 *                 second animation after 0x2D frames
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x053F56): init, run and its end (the code types 0x4A and 0x4B share). 'loop_word' the object
   loop's zeroed word, unused (the original's D0). 'jump_word' the state table's word, then what the handler it runs
   leaves (the original's D1). */
uint32_t round_end_obj_4a::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, round_end_obj_4a_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init();
		return jump_word;
	case RUN:
		return run(jump_word);
	case FREE:
	case FREE_2:
		obj_types_4a_4b_free();
		return jump_word;
	default:
		invalid_jump(round_end_obj_4a_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Moves on to RUN at (0xC0, 0xA0), its wait 0x2D frames, and installs its first animation. */
void round_end_obj_4a::init(void)
{
	object->state += 2u;
	object->list_index = 2u;
	object->plane_sel = 0xFFu;
	object->pos_x = 0xC0;
	object->pos_y = 0xA0;
	object->timer = 0x2Du;
	cycles(118);
	anim::install(0u, rom_pointer(round_end_obj_4a_anim_table_ADDRESS), object);
}

/* Its substate (wait, then idle), and draws unless the objects are halted. 'jump_word' the substate table's word,
   then what the draw dispatch leaves (the original's D1). */
uint32_t round_end_obj_4a::run(uint32_t jump_word)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_word, round_end_obj_4a_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case WAIT:
		wait();
		break;
	case IDLE:
		idle();
		break;
	default:
		invalid_jump(round_end_obj_4a_step_state_2_table_ADDRESS + (int16_t)jump_word);
	}
	const uint8_t halted = objects_halted;
	cycles((halted != 0u) ? 22 : 20);
	if (halted != 0u)
	{
		cycles(16);
		return jump_word;
	}
	cycles(10);
	return obj_class_dispatch(jump_word);
}

/* Counts its wait down; at its end moves on to IDLE with its second animation. */
void round_end_obj_4a::wait(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		idle();
		return;
	}
	object->substate += 2u;
	cycles(38);
	anim::install(1u, rom_pointer(round_end_obj_4a_anim_table_ADDRESS), object);
}

/* Does nothing. */
void round_end_obj_4a::idle(void)
{
	cycles(16);
}
