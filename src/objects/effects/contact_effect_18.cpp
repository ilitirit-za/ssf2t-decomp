/**
 *    Name:        objects/effects/contact_effect_18.cpp
 *    Description: the object of type 0x18, spawned when a breakable stage object's life runs out
 *                 (stage_piece_contact_effect): its burst of debris, its broken flag, and the broken picture
 *                 drawn into the stage's layer whenever its place comes into view
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02F1DC), called by the class-0x08 object loop: its place, its run and its end.
   D2-D4 and A4 as the original leaves its registers. 'unused' unused word (the original's D0). 'jump_offset' word
   whose low half takes the step's jump-table offset (the original's D1). 'left_count' count the tile blit leaves,
   handed back (the original's D3). 'row_count' tile blit's row count (the original's D4). 'debris_object' last
   debris slot pointer (the original's A4). */
void contact_effect_18::step(uint32_t unused, uint32_t &jump_offset, uint32_t &count, uint32_t &left_count, uint32_t &row_count, uint32_t &debris_object)
{
	const uint16_t state = object->state;
	uint32_t offset = contact_effect_18_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		init();
		break;
	case RUN:
		run(offset, count, left_count, row_count, debris_object);
		break;
	case FREE:
	case FREE_TOO:
		free();
		break;
	default:
		invalid_jump(contact_effect_18_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Takes its variant's place (the (x, y) pairs at 0x02F20E), in plane 2. */
void contact_effect_18::init(void)
{
	object->state += 2u;
	object->plane_sel = 2u;
	const uint16_t place_x2 = (uint16_t)((uint32_t)object->variant << 2);
	object->pos_x = contact_effect_18_init_data[place_x2 / 2u];
	object->pos_y = contact_effect_18_init_pos_y[place_x2 / 2u];
	cycles(114);
}

/* The run's handler, by the substate: the debris, then the broken picture each time its place comes into
   view. 'jump_offset' word whose low half takes the step's jump-table offset (the original's D1). 'left_count' count
   the tile blit leaves, handed back (the original's D3). 'row_count' tile blit's row count (the original's D4).
   'debris_object' last debris slot pointer (the original's A4). */
void contact_effect_18::run(uint32_t &jump_offset, uint32_t &count, uint32_t &left_count, uint32_t &row_count, uint32_t &debris_object)
{
	const uint8_t substate = object->substate;
	uint32_t offset = contact_effect_18_step_state_2_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case SPAWN_DEBRIS:
		spawn_debris(offset, count, debris_object);
		break;
	case DRAW_BROKEN:
		draw_broken(offset, count, left_count, row_count);
		break;
	case WAIT_OUT_OF_VIEW:
		wait_out_of_view();
		break;
	default:
		invalid_jump(contact_effect_18_step_state_2_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Spawns up to 15 debris objects (type 0x17) 0x14 right of and 0x40 above its place, each a random
   variant (0x02F284), and sets its variant's broken flag (dictator_stage_0d_flags). p_count the count
   left (0xFFFF when all 15 came), p_debris the last debris, as the original leaves its registers. 'rng_taps' the
   random number's taps as rng leaves them (the original's D1). */
void contact_effect_18::spawn_debris(uint32_t &rng_taps, uint32_t &p_count, ram_ref<struct object> p_debris)
{
	ram_ptr<struct object> debris = p_debris;
	uint32_t ignored = 0, ignored_2 = 0;
	bool zero = false;

	object->substate += 2u;
	uint16_t count = 0xEu;
	cycles(24);
	do
	{
		cycles(18);
		ignored = obj8_alloc(ignored_2, debris.address, zero);
		cycles(zero ? 10 : 8);
		if (zero)
			break;
		debris->active = 1u;
		debris->obj_type = OBJ_DEBRIS_17;
		debris->plane_sel = 2u;
		debris->pos_x = object->pos_x;
		debris->pos_y = object->pos_y;
		debris->pos_y -= 0x40u;
		debris->pos_x += 0x14u;
		cycles(146);
		uint32_t random = 0;
		random = rng(rng_taps, zero);
		debris->variant = contact_effect_18_spawn_debris_data[random & 0xFu];
		count--;
		cycles((count != 0xFFFFu) ? 40 : 44);
	} while (count != 0xFFFFu);
	dictator_stage_0d_flags((uint32_t)(int16_t)(int8_t)object->variant) = 1u;
	cycles(58);
	set_low_word(p_count, count);
	p_debris = debris;
}

/* Once its place is in view, draws the broken picture (0x02F2E4: 8 tile pairs, 0x11) into layer A and
   moves on to waiting. Its registers as the blit leaves them. 'blit_work' cleared word the tile blit works with,
   handed back (the original's D1). 'blit_count' cleared count handed to the tile blit (the original's D2).
   'left_count' word whose low half takes the count the blit leaves (the original's D3). 'row_count' tile blit's row
   count (the original's D4). */
void contact_effect_18::draw_broken(uint32_t &blit_work, uint32_t &blit_count, uint32_t &left_count, uint32_t &row_count)
{
	cycles(18);
	const bool seen = in_view();
	cycles((!seen) ? 10 : 8);
	if (!seen)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	blit_work = 0; blit_count = 0; row_count = 0x11u;
	uint32_t count = 8u;
	cycles(50);
	blit_work = tile_blit_layer_a_pairs_address(contact_effect_18_draw_broken_data_2_ADDRESS, row_count, blit_count, count);
	set_low_word(left_count, count);
}

/* Once its place is out of view (the layer drawn again without it), goes back to drawing it. */
void contact_effect_18::wait_out_of_view(void)
{
	cycles(18);
	const bool seen = in_view();
	cycles(seen ? 10 : 8);
	if (!seen)
	{
		object->substate = DRAW_BROKEN;
		cycles(16);
	}
	cycles(16);
}

/* Whether its place is in view: variant 0's while the camera (stage_cam_x0) is left of 0x1A0, the
   other's once it is at 0x1C0 or right of it. */
bool contact_effect_18::in_view(void)
{
	cycles((object->variant == 0u) ? 22 : 20);
	if (object->variant == 0u)
	{
		cycles((stage_cam_x0 >= 0x1A0u) ? 26 : 24);
		cycles(20);
		return !(stage_cam_x0 >= 0x1A0u);
	}
	cycles((stage_cam_x0 < 0x1C0u) ? 26 : 24);
	cycles(20);
	return !(stage_cam_x0 < 0x1C0u);
}

/* Frees its slot. */
void contact_effect_18::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
