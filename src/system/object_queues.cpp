/**
 *    Name:        system/object_queues.cpp
 *    Description: the objects' frame service: their screen coordinates, the cull to the area around the
 *                 screen, and the draw queues by class and list; an object's sound pan from its x
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    29-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A draw queue is a stack of object addresses (their low words) growing down from its stack pointer, with
 *    a count: two for class 0x04, three for class 0x06, eight for class 0x08, picked by the object's list
 *    index.
 */
#include "game.h"

/* The object's frame service: if it is active, it is on screen (onscreen) when its position, relative to
   its layer's camera (obj_screen_coords), is within 0x40 of the screen (x - camera x + 0x40 at most
   0x200, y - camera y + 0x40 at most 0x180), and then goes on its class's draw queue
   (obj_class_dispatch). Returns D1 as it leaves it. 'dispatch_word' word given the screen y, returned as the class
   dispatch leaves it (the original's D1). */
uint32_t object_methods::obj_cull_service(uint32_t dispatch_word)
{
	uint32_t jump_word = 0;
	jump_word = dispatch_word;
	uint32_t camera = 0, x = 0;

	const uint8_t active = object->active;
	cycles((active == 0u) ? 22 : 24);
	if (active != 0u)
	{
		object->onscreen = 0u;
		cycles(34);
		obj_screen_coords(x, jump_word, camera);
		x = (uint16_t)(x - mem_read16(camera + 6u) + 0x40u);
		cycles((x > 0x200u) ? 38 : 40);
		if (x <= 0x200u)
		{
			set_low_word(jump_word, jump_word - mem_read16(camera + 0xAu));
			set_low_word(jump_word, jump_word + 0x40u);
			cycles((uint16_t)jump_word > 0x180u ? 38 : 40);
			if ((uint16_t)jump_word <= 0x180u)
			{
				object->onscreen++;
				cycles(26);
				return obj_class_dispatch(jump_word);
			}
		}
	}
	obj_class_dispatch_table_idle();
	return jump_word;
}

/* The frame service's wider form (0x0030A6): as obj_cull_service, within 0x40 of a larger screen (x - camera x +
   0x40 at most 0x280, y - camera y + 0x40 at most 0x200), then straight on to the class's draw queue (its tests are
   short branches, and it ends where obj_class_dispatch starts). The original also has a middle form (0x00306E,
   0x240 by 0x1C0) that nothing decompiled reaches. 'dispatch_word' as obj_cull_service's. */
uint32_t object_methods::obj_cull_service_wide(uint32_t dispatch_word)
{
	uint32_t jump_word = dispatch_word;
	uint32_t camera = 0, x = 0;

	const uint8_t active = object->active;
	cycles((active == 0u) ? 22 : 20);
	if (active != 0u)
	{
		object->onscreen = 0u;
		cycles(34);
		obj_screen_coords(x, jump_word, camera);
		x = (uint16_t)(x - mem_read16(camera + 6u) + 0x40u);
		cycles((x > 0x280u) ? 38 : 36);
		if (x <= 0x280u)
		{
			set_low_word(jump_word, jump_word - mem_read16(camera + 0xAu));
			set_low_word(jump_word, jump_word + 0x40u);
			cycles((uint16_t)jump_word > 0x200u ? 38 : 36);
			if ((uint16_t)jump_word <= 0x200u)
			{
				object->onscreen++;
				cycles(16);
				return obj_class_dispatch(jump_word);
			}
		}
	}
	obj_class_dispatch_table_idle();
	return jump_word;
}

/* Puts the object on its class's draw queue by its list index (classes 0x04, 0x06 and 0x08; classes 0 and
   2 have none). Returns D1 with the jump table's word in its low word. 'dispatch_word' jump-table word, returned as
   the draw queue leaves it (the original's D1). */
uint32_t object_methods::obj_class_dispatch(uint32_t dispatch_word)
{
	const uint16_t obj_class = object->obj_class;
	dispatch_word = (dispatch_word & ~0xFFFFu) | obj_class_dispatch_table[obj_class / 2u];
	cycles(44);
	switch (obj_class)
	{
	case 0:
	case 2:
		obj_class_dispatch_table_idle();
		return dispatch_word;
	case 4:
		return obj4_queue_dispatch(dispatch_word);
	case 6:
		return obj6_queue_dispatch(dispatch_word);
	case 8:
		return obj8_queue_dispatch(dispatch_word);
	default:
		invalid_jump(obj_class_dispatch_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* No queue (the dispatch table's entry for classes 0 and 2, and the cull's end). */
void obj_class_dispatch_table_idle(void)
{
	cycles(16);
}

/* The object's position for its layer: D0 its x (less the row scroll of its row, unk0e, on the main
   layer), D1's low word its y; the x also kept in row_shifted_x. A0 the layer's camera (0xFFFF8ECE for
   plane 0, else the table at 0x316E's entry for its plane_sel). 'layer_x' left with the object's x for its layer
   (the original's D0). 'y_word' low word left with the object's y (the original's D1). 'camera' left holding the
   layer's camera address (the original's A0). */
void object_methods::obj_screen_coords(uint32_t &layer_x, uint32_t &y_word, uint32_t &camera)
{
	camera = 0x316Eu;
	const uint8_t plane = object->plane_sel;
	uint32_t row_index = plane;
	cycles((plane == 0u) ? 34 : 32);
	if (plane == 0u)
	{
		camera = 0xFFFF8ECEu;
		const uint16_t row = object->unk0e;
		row_index = row;
		cycles((row == 0u) ? 30 : 28);
		if (row == 0u)
		{
			const uint32_t x = (uint16_t)object->pos_x;
			object->row_shifted_x = x;
			const uint16_t y = (uint16_t)object->pos_y;
			cycles(52);
			layer_x = x;
			y_word = (y_word & 0xFFFF0000u) | y;
			return;
		}
		row_index = (uint16_t)(row_index + 1u);
		row_index = (uint16_t)(row_index * 2u);
		const uint16_t row_scroll = (uint16_t)(mem_read16(row_scroll_ptr + (int16_t)(0x800u - row_index)) - 0xC0u);
		uint32_t row_shifted_x = (uint16_t)object->pos_x;
		row_shifted_x = (uint16_t)(row_shifted_x - row_scroll);
		object->row_shifted_x = row_shifted_x;
		const uint16_t y = (uint16_t)object->pos_y;
		cycles(114);
		layer_x = row_shifted_x;
		y_word = (y_word & 0xFFFF0000u) | y;
		return;
	}
	row_index = (uint16_t)(row_index * 2u);
	camera = DATA32(camera + row_index);
	cycles(22);
	const uint32_t x = (uint16_t)object->pos_x;
	object->row_shifted_x = x;
	const uint16_t y = (uint16_t)object->pos_y;
	cycles(52);
	layer_x = x;
	y_word = (y_word & 0xFFFF0000u) | y;
}

/* Class 0x04's draw queues (obj4_queue_table): 0 or 1 by the list index / 2. Returns D1 with the table's word
   in its low word. 'dispatch_word' jump-table word of the draw queue, returned (the original's D1). */
uint32_t object_methods::obj4_queue_dispatch(uint32_t dispatch_word)
{
	const uint8_t queue = object->list_index / 2u;
	dispatch_word = (dispatch_word & ~0xFFFFu) | obj4_queue_table[queue];
	cycles(40);
	switch (queue)
	{
	case 0:
		obj_queue_push(obj4_queue0_sp, obj4_queue0_count);
		return dispatch_word;
	case 1:
		obj_queue_push(obj4_queue1_sp, obj4_queue1_count);
		return dispatch_word;
	default:
		invalid_jump(obj4_queue_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Pushes the object (its address's low word) on the draw queue whose stack pointer is 'sp' and count
   'count'. The original has it once for each of the twelve queues. */
void object_methods::obj_queue_push(uint16_t &sp, uint8_t &count)
{
	const uint32_t top = (int16_t)sp - 2u;
	mem_write16(top, address_of(object));
	sp = top;
	count++;
	cycles(64);
}

/* Class 0x06's draw queues (obj6_queue_table): 0, 1 or 2 by the list index / 2. Returns D1 with the table's
   word in its low word. 'dispatch_word' jump-table word of the draw queue, returned (the original's D1). */
uint32_t object_methods::obj6_queue_dispatch(uint32_t dispatch_word)
{
	const uint8_t queue = object->list_index / 2u;
	dispatch_word = (dispatch_word & ~0xFFFFu) | obj6_queue_table[queue];
	cycles(40);
	switch (queue)
	{
	case 0:
		obj_queue_push(obj6_queue0_sp, obj6_queue0_count);
		return dispatch_word;
	case 1:
		obj_queue_push(obj6_queue1_sp, obj6_queue1_count);
		return dispatch_word;
	case 2:
		obj_queue_push(obj6_queue2_sp, obj6_queue2_count);
		return dispatch_word;
	default:
		invalid_jump(obj6_queue_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Class 0x08's draw queues (obj8_queue_table): 0 to 7 by the list index / 2. Returns D1 with the table's word
   in its low word. 'dispatch_word' jump-table word of the draw queue, returned (the original's D1). */
uint32_t object_methods::obj8_queue_dispatch(uint32_t dispatch_word)
{
	const uint8_t queue = object->list_index / 2u;
	dispatch_word = (dispatch_word & ~0xFFFFu) | obj8_queue_table[queue];
	cycles(40);
	switch (queue)
	{
	case 0:
		obj_queue_push(obj8_queue0_sp, obj8_queue0_count);
		return dispatch_word;
	case 1:
		obj_queue_push(obj8_queue1_sp, obj8_queue1_count);
		return dispatch_word;
	case 2:
		obj_queue_push(obj8_queue2_sp, obj8_queue2_count);
		return dispatch_word;
	case 3:
		obj_queue_push(obj8_queue3_sp, obj8_queue3_count);
		return dispatch_word;
	case 4:
		obj_queue_push(obj8_queue4_sp, obj8_queue4_count);
		return dispatch_word;
	case 5:
		obj_queue_push(obj8_queue5_sp, obj8_queue5_count);
		return dispatch_word;
	case 6:
		obj_queue_push(obj8_queue6_sp, obj8_queue6_count);
		return dispatch_word;
	case 7:
		obj_queue_push(obj8_queue7_sp, obj8_queue7_count);
		return dispatch_word;
	default:
		invalid_jump(obj8_queue_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The stereo pan of the actor at 'source' by its x on the screen (x - screen_x, sound_pan_from_screen_x), in
   bits 15..8 of the result (D2): where sound_req_post puts it in the sound ring's request. */
uint32_t sound_pan_from_x(uint32_t source)
{
	const uint32_t screen_x_of = (uint16_t)(mem_read16(source + 6u) - screen_x);
	cycles(24);
	return sound_pan_from_screen_x((uint16_t)screen_x_of);
}

/* The stereo pan for x 'screen_x_of' on the screen (sound_pan_from_screen_x_data), in bits 15..8 of the
   result (D2). */
uint32_t sound_pan_from_screen_x(uint16_t screen_x_of)
{
	const uint32_t pan = (uint16_t)((uint32_t)sound_pan_from_screen_x_data[(int16_t)screen_x_of] << 8);
	cycles(68);
	return pan;
}
