/**
 *    Name:        objects/effects/hit_spark_35.cpp
 *    Description: the object of type 0x35: a spark that follows a path of steps (x, y, animation) about a
 *                 base place, its own start or its owner's place
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x04DE30), called by the class-0x08 object loop: start, the path and its end. A4
   the owner when follow_path reads it, as the original leaves A4. 'unused' unused word (the original's D0).
   'jump_offset' word whose low half takes the step's jump-table offset (the original's D1). 'owner_actor' owner
   actor pointer handed to the path follow (the original's A4). */
void hit_spark_35::step(uint32_t unused, uint32_t &jump_offset, uint32_t &owner_actor)
{
	const uint16_t state = object->state;
	uint32_t offset = hit_spark_35_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case START:
		start();
		break;
	case FOLLOW_PATH:
		follow_path(offset, owner_actor);
		break;
	case FREE:
		free();
		break;
	default:
		invalid_jump(hit_spark_35_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Variant 0 starts at once, about its own place, on the path at 0x04DEF4; the others follow their owner
   on the path at 0x04DF58, variant 2 at once and the rest when their timer runs out. */
void hit_spark_35::start(void)
{
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant != 0u)
	{
		cycles((object->variant == 2u) ? 26 : 24);
		if (object->variant != 2u)
		{
			const uint8_t timer = object->timer;
			object->timer = timer - 1u;
			cycles((timer != 1u) ? 26 : 24);
			if (timer != 1u)
			{
				cycles(16);
				return;
			}
		}
		object->state += 2u;
		my.path_ptr = 0x4DF58u;
		cycles(56);
		return;
	}
	object->state += 2u;
	my.base_x = object->pos_x;
	my.base_y = object->pos_y;
	my.path_ptr = 0x4DEF4u;
	cycles(80);
	cycles(16);
}

/* Takes the path's next step (3 bytes: x, negated when step_index is 0, y and the animation): its place
   is the base (the owner's place, for variants other than 0) and the step. An animation 0 hides it, a
   negative one ends it (state FREE); otherwise it shows the animation, from the second table on
   E. Honda's stage. p_owner the owner when it reads it. 'dispatch_word' the draw dispatch's jump table word in its
   low word (the original's D1). */
void hit_spark_35::follow_path(uint32_t &dispatch_word, ram_ref<struct actor> p_owner)
{
	cycles((object->variant == 0u) ? 22 : 20);
	if (object->variant != 0u)
	{
		p_owner = pointer_to((int16_t)object->owner);
		my.base_x = p_owner->pos_x;
		my.base_y = p_owner->pos_y;
		cycles(52);
	}
	const uint32_t path_step = my.path_ptr;
	uint16_t step_x = (uint16_t)(int8_t)mem_read8(path_step);
	cycles((object->step_index != 0u) ? 50 : 48);
	if (object->step_index == 0u)
	{
		step_x = (uint16_t)(0u - step_x);
		cycles(4);
	}
	object->pos_x = step_x + my.base_x;
	object->pos_y = (int8_t)mem_read8(path_step + 1u) + my.base_y;
	my.path_ptr += 3u;
	const uint8_t anim_index = mem_read8(path_step + 2u);
	cycles((anim_index == 0u) ? 110 : 108);
	if (anim_index == 0u)
	{
		object->onscreen = 0u;
		cycles(32);
		return;
	}
	cycles((anim_index & 0x80u) ? 10 : 8);
	if (anim_index & 0x80u)
	{
		object->state += 2u;
		cycles(32);
		return;
	}
	cycles((stage_number != STAGE_HONDA) ? 26 : 24);
	const uint32_t anim_table = (stage_number != STAGE_HONDA) ? hit_spark_35_obj_path_anchor_anim_table_ADDRESS
		: hit_spark_35_obj_path_anchor_anim_table_2_ADDRESS;
	cycles(26);
	anim::install(anim_index, rom_pointer(anim_table), object);
	cycles(10);
	set_low_word(dispatch_word, obj_cull_service(dispatch_word));
}

/* Frees the spark's slot. */
void hit_spark_35::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
