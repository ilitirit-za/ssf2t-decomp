/**
 *    Name:        objects/attract/attract_intro_5b.cpp
 *    Description: the attract intro's object of type 0x5B (class 0x08): a particle of the vortex its owner
 *                 (type 0x5C) spawns, which spirals in to the point (0x60, 0x70), ever faster
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05BEF4's table), called by the class-0x08 object loop: wait, spiral in, free. count
   the loop's count, whose parity with the frame's says on which frames it animates. 'unused' unused word (the
   original's D0). 'jump_offset' word whose low half takes the step's jump-table offset (the original's D1). */
void attract_intro_5b::step(uint32_t unused, uint8_t count, uint32_t &jump_offset, uint32_t &placed_y, uint32_t &owner_address)
{
	const uint16_t state = object->state;
	uint32_t offset = attract_intro_5b_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case WAIT:
		wait();
		break;
	case SPIRAL:
		spiral(count, offset, placed_y, owner_address);
		break;
	case FREE:
	case FREE_2:
		free();
		break;
	default:
		invalid_jump(attract_intro_5b_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* State WAIT: waits out its timer (its owner set it at random), then spirals with its first animation. */
void attract_intro_5b::wait(void)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	cycles(38);
	anim::install(0u, rom_pointer(attract_intro_5b_anim_table_ADDRESS), object);
}

/* State SPIRAL: turns by its owner's spin (the high byte of its rise_speed) and closes in by its owner's pull
   (the high word of its fall_speed, and its word 0x90); at the centre it is done. Placed on its orbit, it
   animates by its distance and is drawn on every other frame. Hands back its owner in A4. 'trig_word' the last orbit
   table word, then the dispatch word (the original's D1). 'placed_y' the orbit's y (the original's D2).
   'owner_address' its owner (the original's A4). */
void attract_intro_5b::spiral(uint8_t count, uint32_t &trig_word, uint32_t &placed_y, uint32_t &owner_address)
{
	trig_word = 0;

	owner_address = ((uint32_t)object->owner << 16u) | object->owner_low;
	const ram_ptr<struct object> owner = pointer_to(owner_address);
	object->step_index += (uint8_t)(owner->attract_intro_5c.rise_speed >> 8u);
	const uint16_t distance = (uint16_t)(my.orbit_offset - (uint16_t)(owner->attract_intro_5c.fall_speed >> 16u) -
	                                     owner->attract_intro_5c.child_x);
	my.orbit_offset = distance;
	cycles((int16_t)distance >= 0 ? 110 : 108);
	if ((int16_t)distance < 0)
	{
		object->state += 2u;
		my.orbit_offset = 0u;
		cycles(32);
	}
	cycles(18);
	placed_y = orbit_place(trig_word);

	const bool this_frame = ((frame_number ^ count) & 1u) != 0u;
	cycles(this_frame ? 32 : 34);
	if (!this_frame)
	{
		cycles(16);
		return;
	}
	cycles(18);
	anim_by_distance();
	cycles(10);
	trig_word = obj_class_dispatch(trig_word);
}

/* Installs its animation by its distance from the centre (orbit_offset's bits 4-5). */
void attract_intro_5b::anim_by_distance(void)
{
	cycles(52);
	anim::install((my.orbit_offset >> 4) & 3u, rom_pointer(attract_intro_5b_anim_table_ADDRESS), object);
}

/* Places it on its orbit: its angle's (step_index) sine and cosine (the tables 0x2F9874) by its radius make
   its orbit's x and y, which its distance scales about the centre (0x60, 0x70). Hands back the last table
   word in D1's low word and the orbit's y in D2. 'trig_word' the last orbit table word in its low word (the
   original's D1). 'placed_y' the orbit's y (the original's D2). */
uint32_t attract_intro_5b::orbit_place(uint32_t &trig_word)
{
	uint32_t placed_y = 0;
	const uint16_t angle_x2 = (uint16_t)((object->step_index & 0xFEu) * 2u);

	uint16_t trig = attract_intro_5b_orbit_place_data[angle_x2 / 2u];
	const uint16_t radius = my.orbit_radius;
	cycles(muls_cycles(trig));
	my.orbit_x = (int32_t)((uint32_t)(int16_t)radius * (int16_t)trig) >> 8;

	trig = attract_intro_5b_orbit_place_data_2[angle_x2 / 2u];
	uint32_t orbit_y = my.orbit_radius;
	cycles(muls_cycles(trig));
	orbit_y = (int32_t)((uint32_t)(int16_t)orbit_y * (int16_t)trig) >> 8;
	my.orbit_y = orbit_y;

	const uint16_t orbit_x = my.orbit_x;
	const uint16_t distance = my.orbit_offset;
	cycles(muls_cycles(distance));
	object->pos_x = ((int32_t)((uint32_t)(int16_t)orbit_x * (int16_t)distance) >> 7) + 0x60u;
	const uint16_t orbit_y_word = my.orbit_y;
	cycles(muls_cycles(my.orbit_offset));
	object->pos_y = ((int32_t)((uint32_t)(int16_t)orbit_y_word * (int16_t)my.orbit_offset) >> 7) + 0x70u;
	cycles(452);
	trig_word = (trig_word & 0xFFFF0000u) | trig;
	placed_y = orbit_y;
	return placed_y;
}

/* State FREE: frees its slot. */
void attract_intro_5b::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
