/**
 *    Name:        objects/effects/hit_effect_23.cpp
 *    Description: the object of type 0x23: effects on a hit player (its owner), by its variant: 0 and 2
 *                 at his head on a heavy hit, following him; 4 circling a place by his head while he is
 *                 dizzy; 6 and 8 flickering bursts at a place by him
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The variant's handler (0x04D11E), called by the class-0x08 object loop. 'x_jog' and 'y_jog' as
   the variant's start leaves them. 'unused' unused word (the original's D0). 'jump_offset' step's jump-table offset
   handed on (the original's D1). 'x_jog' x jog word handed to the variant step (the original's D2). 'y_jog' y jog
   word handed to the variant step (the original's D3). */
void hit_effect_23::step(uint32_t unused, uint32_t &jump_offset, uint32_t &x_jog, uint32_t &y_jog)
{
	const uint16_t variant = object->variant;
	uint32_t offset = jump_offset;
	set_low_word(offset, hit_effect_23_step_table[variant / 2u]);
	cycles(40);
	switch (variant)
	{
	case 0:
	case 2:
		variant_0_step(offset, x_jog, y_jog);
		break;
	case 4:
		variant_4_step(offset, x_jog, y_jog);
		break;
	case 6:
		variant_6_step(offset, x_jog, y_jog);
		break;
	case 8:
		variant_8_step(offset, x_jog, y_jog);
		break;
	default:
		invalid_jump(hit_effect_23_step_table_ADDRESS + (int16_t)offset);
	}
	jump_offset = offset;
}

/* Frees the effect's slot (every variant's state FREE). */
void hit_effect_23::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* Variants 0 and 2's state handler (the table at 0x04D144). 'y_jog_index' the jog's y index random_offset leaves
   (the original's D1). 'x_jog' the random jog's x in its low word (the original's D2). 'y_jog' the random jog's y in
   its low word (the original's D3). */
void hit_effect_23::variant_0_step(uint32_t &y_jog_index, uint32_t &x_jog, uint32_t &y_jog)
{
	const uint16_t state = object->state;
	const uint16_t offset = hit_effect_23_step_variant_0_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
		free();
		break;
	case INIT:
		variant_0_init(y_jog_index, x_jog, y_jog);
		break;
	case RUN:
		y_jog_index = variant_0_run(y_jog_index);
		break;
	default:
		invalid_jump(hit_effect_23_step_variant_0_table_ADDRESS + (int16_t)offset);
	}
}

/* Its animation, facing and place as its owner's (place_by_owner), the owner's place kept, 0x1E frames,
   draw list 0, and a random jog. The registers as random_offset leaves them. 'y_jog_index' the jog's y index
   random_offset leaves (the original's D1). 'x_jog' the random jog's x in its low word (the original's D2). 'y_jog'
   the random jog's y in its low word (the original's D3). */
void hit_effect_23::variant_0_init(uint32_t &y_jog_index, uint32_t &x_jog, uint32_t &y_jog)
{
	object->state += 2u;
	cycles(34);
	anim_set();
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	object->facing = owner->facing;
	my.owner_x = owner->pos_x;
	my.owner_y = owner->pos_y;
	object->timer = 0x1Eu;
	object->list_index = 0u;
	cycles(122);
	place_by_owner();
	cycles(18);
	y_jog_index = 0; x_jog = 0; y_jog = 0;
	random_offset(y_jog_index, x_jog, y_jog);
	object->pos_x += x_jog;
	object->pos_y += y_jog;
	cycles(48);
}

/* In draw list 8 (0xA with frame_flag set), moves as its owner moved, and animates; it ends (state FREE)
   when its frame's low byte is set or its frames run out. Variant 0 is not drawn every third frame. 'frame_slot'
   frame slot word handed to the advance and cull (the original's D1). */
uint32_t hit_effect_23::variant_0_run(uint32_t frame_slot)
{
	object->list_index = 8u;
	cycles((my.frame_flag == 0u) ? 38 : 36);
	if (my.frame_flag != 0u)
	{
		object->list_index = 0xAu;
		cycles(16);
	}
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	object->pos_x += owner->pos_x - my.owner_x;
	my.owner_x = owner->pos_x;
	object->pos_y += owner->pos_y - my.owner_y;
	my.owner_y = owner->pos_y;
	cycles(((uint8_t)object->anim_frame != 0u) ? 154 : 152);
	if ((uint8_t)object->anim_frame != 0u)
	{
		object->state += 2u;
		cycles(16);
	}
	else
	{
		const uint8_t timer = object->timer;
		object->timer = timer - 1u;
		cycles((timer != 1u) ? 26 : 24);
		if (timer == 1u)
		{
			object->state += 2u;
			cycles(16);
		}
	}
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant == 0u)
	{
		const uint8_t frame_timer = my.frame_timer;
		my.frame_timer = frame_timer - 1u;
		cycles((frame_timer != 1u) ? 26 : 24);
		if (frame_timer == 1u)
		{
			my.frame_timer = 3u;
			cycles(32);
			return frame_slot;
		}
	}
	cycles(10);
	return obj_cull_service(frame_slot);
}

/* Variant 4's state handler (the table at 0x04D1FA). 'record_speed_x' the record's x speed in its low word (the
   original's D1). 'record_jog_y' the record's y jog in its low word (the original's D2). 'record_speed_y' the
   record's y speed in its low word (the original's D3). */
void hit_effect_23::variant_4_step(uint32_t &record_speed_x, uint32_t &record_jog_y, uint32_t &record_speed_y)
{
	const uint16_t state = object->state;
	const uint16_t offset = hit_effect_23_step_variant_4_table[state / 2u];

	cycles(44);
	switch (state)
	{
	case FREE:
		free();
		break;
	case INIT:
		variant_4_init(record_speed_x, record_jog_y, record_speed_y);
		break;
	case RUN:
		record_speed_x = variant_4_orbit(record_speed_x);
		break;
	default:
		invalid_jump(hit_effect_23_step_variant_4_table_ADDRESS + (int16_t)offset);
	}
}

/* Variant 4's start, by the substate (the table at 0x04D20E): a frame's wait, then its place. (The
   original indexes the table with the state table's entry for INIT, 0x0008, in its high byte: 0.) 'record_speed_x'
   the record's x speed in its low word (the original's D1). 'record_jog_y' the record's y jog in its low word (the
   original's D2). 'record_speed_y' the record's y speed in its low word (the original's D3). */
void hit_effect_23::variant_4_init(uint32_t &record_speed_x, uint32_t &record_jog_y, uint32_t &record_speed_y)
{
	const uint8_t substate = object->substate;
	const uint16_t offset = hit_effect_23_variant_4_init_table[(int16_t)substate / 2];

	cycles(40);
	switch (substate)
	{
	case WAIT:
		variant_4_wait();
		break;
	case PLACE:
		variant_4_place(record_speed_x, record_jog_y, record_speed_y);
		break;
	default:
		invalid_jump(hit_effect_23_variant_4_init_table_ADDRESS + (int16_t)offset);
	}
}

/* Waits a frame before its place. */
void hit_effect_23::variant_4_wait(void)
{
	object->substate += 2u;
	object->timer = 1u;
	cycles(48);
}

/* At the end of its wait: its animation, its place by its owner (place_by_owner), his facing and place
   kept, the place it circles (origin) its own, then a jog and its speed from its record (4 words at
   0x04D274 plus frame_table_offset: x, x speed, y, y speed). Leaves the record's last three words in
   'record_speed_x', 'record_jog_y' and 'record_speed_y'. 'record_speed_x' the record's x speed in its low word (the original's D1). 'record_jog_y' the record's y
   jog in its low word (the original's D2). 'record_speed_y' the record's y speed in its low word (the original's
   D3). */
void hit_effect_23::variant_4_place(uint32_t &record_speed_x, uint32_t &record_jog_y, uint32_t &record_speed_y)
{
	uint16_t speed_x = (uint16_t)record_speed_x;
	uint16_t jog_y = (uint16_t)record_jog_y;
	uint16_t speed_y = (uint16_t)record_speed_y;

	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->state += 2u;
		cycles(34);
		anim_set();
		cycles(18);
		const ram_ptr<struct actor> owner = pointer_to(place_by_owner());
		object->facing = owner->facing;
		my.owner_x = owner->pos_x;
		my.owner_y = owner->pos_y;
		const uint32_t record = 0x4D274u + (int16_t)my.frame_table_offset;
		my.origin_x = object->pos_x;
		my.origin_y = object->pos_y;
		const uint16_t jog_x = DATA16(record);
		speed_x = DATA16(record + 2u);
		jog_y = DATA16(record + 4u);
		speed_y = DATA16(record + 6u);
		object->pos_x += jog_x;
		object->vel_x = speed_x;
		object->pos_y += jog_y;
		object->vel_y = speed_y;
		cycles(220);
	}
	cycles(16);
	set_low_word(record_speed_x, speed_x);
	set_low_word(record_jog_y, jog_y);
	set_low_word(record_speed_y, speed_y);
}

/* Ends (state FREE) unless its owner is dizzy (one of his dizzy flags set, his state 0xE or 0x14), yet
   runs this frame: its speed pulled toward its origin (x by 0x100, y by 0x40), it and its origin moved
   as its owner moved, its facing and draw list by its x speed (moving right: facing 1, list 4; left:
   facing 0, list 0), its animation by its facing and spawn_param, its move, and with spawn_param clear a
   palette by the frame number (0x04D34A). 'list_word's low word carries the draw list to the culling. 'list_word' word whose
   low half becomes the list index, handed to the cull (the original's D1). */
uint32_t hit_effect_23::variant_4_orbit(uint32_t list_word)
{
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	const ram_ptr<struct actor> owner_actor = pointer_to((int16_t)object->owner);

	const uint8_t dizzy = owner->dizzy_suppress_b_pending | owner->dizzy_suppress_pending;
	cycles((dizzy == 0u) ? 46 : 44);
	if (dizzy == 0u)
	{
		object->state += 2u;
		cycles(16);
	}
	else
	{
		cycles((owner_actor->state == 0xEu) ? 26 : 24);
		if (owner_actor->state != 0xEu)
		{
			cycles((owner_actor->state == 0x14u) ? 26 : 24);
			if (owner_actor->state != 0x14u)
			{
				object->state += 2u;
				cycles(16);
			}
		}
	}
	uint16_t pull = 0x100u;
	cycles((int16_t)object->pos_x < (int16_t)my.origin_x ? 42 : 40);
	if ((int16_t)my.origin_x <= (int16_t)object->pos_x)
	{
		pull = (uint16_t)(0u - pull);
		cycles(4);
	}
	object->vel_x += pull;
	pull = 0x40u;
	cycles((uint16_t)object->pos_y < my.origin_y ? 58 : 56);
	if (my.origin_y <= (uint16_t)object->pos_y)
	{
		pull = (uint16_t)(0u - pull);
		cycles(4);
	}
	object->vel_y += pull;
	uint16_t moved = (uint16_t)(owner_actor->pos_x - my.owner_x);
	object->pos_x += moved;
	my.origin_x += moved;
	my.owner_x = owner_actor->pos_x;
	moved = (uint16_t)(owner_actor->pos_y - my.owner_y);
	object->pos_y += moved;
	my.origin_y += moved;
	my.owner_y = owner_actor->pos_y;
	uint32_t facing = 0u;
	cycles((int16_t)object->vel_x < 0 ? 194 : 192);
	if ((int16_t)object->vel_x >= 0)
	{
		facing = 1u;
		cycles(4);
	}
	object->facing = facing;
	const uint16_t facing_x2 = (uint16_t)(facing * 2u);
	set_low_word(list_word, facing_x2);
	set_low_word(list_word, list_word * 2u);
	object->list_index = list_word;
	cycles(78);
	const uint32_t anim_index = (uint8_t)((uint16_t)(facing_x2 + 4u) + object->spawn_param);
	anim::install(anim_index, rom_pointer(hit_effect_23_anim_table_ADDRESS), object);
	cycles(18);
	apply_velocity(object);
	cycles((object->spawn_param != 0u) ? 22 : 20);
	if (object->spawn_param == 0u)
	{
		object->palette_override = 1u;
		const uint16_t frame_word = ((uint32_t)frame_counter << 8u) | frame_number;
		object->palette = hit_effect_23_step_variant_4_state_2_data[(frame_word & 6u) / 2u];
		cycles(58);
	}
	cycles(10);
	return obj_cull_service(list_word);
}

/* Variant 6's state handler (the table at 0x04D35E). 'y_jog_index' the jog's y index random_offset leaves (the
   original's D1). 'x_jog' the random jog's x in its low word (the original's D2). 'y_jog' the random jog's y in its
   low word (the original's D3). */
void hit_effect_23::variant_6_step(uint32_t &y_jog_index, uint32_t &x_jog, uint32_t &y_jog)
{
	const uint16_t state = object->state;
	const uint16_t offset = hit_effect_23_step_variant_6_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
		free();
		break;
	case INIT:
		variant_6_init(y_jog_index, x_jog, y_jog);
		break;
	case RUN:
		y_jog_index = flicker_run(y_jog_index);
		break;
	default:
		invalid_jump(hit_effect_23_step_variant_6_table_ADDRESS + (int16_t)offset);
	}
}

/* Faces and takes its owner's place, moved by one of two offsets (the pairs at 0x04D3CC: the second when
   the object 0x300 on from it has obj_work_91 2; x the other way when facing right), 0x1E frames, draw
   list 0, a random jog, and animation 8, flickering. The registers as random_offset leaves them. 'y_jog_index' the
   offset pair's index, then the jog's y index (the original's D1). 'x_jog' the random jog's x in its low word (the
   original's D2). 'y_jog' the random jog's y in its low word (the original's D3). */
void hit_effect_23::variant_6_init(uint32_t &y_jog_index, uint32_t &x_jog, uint32_t &y_jog)
{
	object->state += 2u;
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	y_jog_index = y_jog_index & ~0xFFFFu;
	const uint8_t other_work = OBJECT(address_of(object) + 0x300u)->obj_work_91;
	cycles((other_work != 2u) ? 58 : 56);
	if (other_work == 2u)
	{
		y_jog_index = 4u;
		cycles(4);
	}
	object->facing = owner->facing;
	object->pos_x = owner->pos_x;
	object->pos_y = owner->pos_y;
	uint16_t offset_x = hit_effect_23_variant_6_init_data[(uint16_t)y_jog_index / 2u];
	cycles((object->facing == FACING_LEFT) ? 96 : 94);
	if (object->facing != FACING_LEFT)
	{
		offset_x = (uint16_t)(0u - offset_x);
		cycles(4);
	}
	object->pos_x += offset_x;
	object->pos_y += hit_effect_23_variant_6_init_data_2[(uint16_t)y_jog_index / 2u];
	object->timer = 0x1Eu;
	object->list_index = 0u;
	cycles(104);
	x_jog = 0; y_jog = 0;
	random_offset(y_jog_index, x_jog, y_jog);
	object->pos_x += x_jog;
	object->pos_y += y_jog;
	my.frame_timer = 3u;
	cycles(66);
	anim::install(8u, rom_pointer(hit_effect_23_anim_table_ADDRESS), object);
}

/* Variants 6 and 8's run: animates, not drawn every third frame; it ends (state FREE) when its frame's low
   byte is set. 'frame_slot' frame slot word handed to the advance and cull (the original's D1). */
uint32_t hit_effect_23::flicker_run(uint32_t frame_slot)
{
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame != 0u)
	{
		object->state += 2u;
		cycles(16);
	}
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	const uint8_t frame_timer = my.frame_timer;
	my.frame_timer = frame_timer - 1u;
	cycles((frame_timer == 1u) ? 26 : 24);
	if (frame_timer == 1u)
	{
		my.frame_timer = 3u;
		cycles(32);
		return frame_slot;
	}
	cycles(10);
	return obj_cull_service(frame_slot);
}

/* Installs its animation by its variant plus spawn_param (0x04D524). */
void hit_effect_23::anim_set(void)
{
	cycles(42);
	anim::install((uint8_t)(object->variant + object->spawn_param), rom_pointer(hit_effect_23_anim_table_ADDRESS), object);
}

/* Takes its place by its owner: his place plus the signed byte pair for his character and its variant
   (the tables at 0x04D442; x the other way when he faces right). Hands back the owner. */
uint32_t hit_effect_23::place_by_owner(void)
{
	const uint32_t owner_address = (int16_t)object->owner;
	const ram_ptr<struct player> owner = pointer_to(owner_address);

	const uint16_t character_x2 = (uint16_t)((int8_t)owner->character * 2u);
	const uint32_t places = hit_effect_23_place_by_owner_data_ADDRESS
		+ (int16_t)hit_effect_23_place_by_owner_data[(int16_t)character_x2 / 2];
	uint16_t entry = character_x2;
	set_low_byte(entry, object->variant);
	uint16_t offset_x = (uint16_t)(int8_t)DATA8(places + (int16_t)entry);
	const uint16_t offset_y = (uint16_t)(int8_t)DATA8(places + 1u + (int16_t)entry);
	cycles((owner->facing == FACING_LEFT) ? 128 : 126);
	if (owner->facing != FACING_LEFT)
	{
		offset_x = (uint16_t)(0u - offset_x);
		cycles(4);
	}
	object->pos_x = offset_x + owner->pos_x;
	object->pos_y = offset_y + owner->pos_y;
	cycles(64);
	return owner_address;
}

/* Variant 8's state handler (the table at 0x04D4CE). 'y_jog_index' the jog's y index random_offset leaves (the
   original's D1). 'x_jog' the random jog's x in its low word (the original's D2). 'y_jog' the random jog's y in its
   low word (the original's D3). */
void hit_effect_23::variant_8_step(uint32_t &y_jog_index, uint32_t &x_jog, uint32_t &y_jog)
{
	const uint16_t state = object->state;
	const uint16_t offset = hit_effect_23_step_variant_8_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
		free();
		break;
	case INIT:
		variant_8_init(y_jog_index, x_jog, y_jog);
		break;
	case RUN:
		cycles(10);
		y_jog_index = flicker_run(y_jog_index);
		break;
	default:
		invalid_jump(hit_effect_23_step_variant_8_table_ADDRESS + (int16_t)offset);
	}
}

/* Turns about, takes a random jog and its animation (0x04D790), flickering. The registers as
   random_offset leaves them. 'y_jog_index' the jog's y index random_offset leaves (the original's D1). 'x_jog' the
   random jog's x in its low word (the original's D2). 'y_jog' the random jog's y in its low word (the original's
   D3). */
void hit_effect_23::variant_8_init(uint32_t &y_jog_index, uint32_t &x_jog, uint32_t &y_jog)
{
	object->state += 2u;
	object->facing ^= 1u;
	cycles(54);
	y_jog_index = 0; x_jog = 0; y_jog = 0;
	random_offset(y_jog_index, x_jog, y_jog);
	object->pos_x += x_jog;
	object->pos_y += y_jog;
	my.frame_timer = 3u;
	cycles(66);
	anim::install_resolved(rom_pointer(hit_effect_23_step_variant_8_init_anim_record_ADDRESS), object);
}

/* A random jog: x and y two of the signed bytes at 0x04D51C (by the random number's bits 0-2 and 3-5),
   in the low words of 'x_jog' and 'y_jog'; the low word of 'y_jog_index' the second's index. 'y_jog_index' the jog's y index random_offset leaves
   (the original's D1). 'x_jog' the random jog's x in its low word (the original's D2). 'y_jog' the random jog's y in
   its low word (the original's D3). */
void hit_effect_23::random_offset(uint32_t &y_jog_index, uint32_t &x_jog, uint32_t &y_jog)
{
	uint32_t ignored = 0;
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(ignored, zero);
	const uint16_t jog_x = (uint16_t)(int8_t)hit_effect_23_random_offset_data[random & 7u];
	const uint16_t y_index = (random >> 3) & 7u;
	const uint16_t jog_y = (uint16_t)(int8_t)hit_effect_23_random_offset_data[y_index];
	cycles(84);
	set_low_word(y_jog_index, y_index);
	set_low_word(x_jog, jog_x);
	set_low_word(y_jog, jog_y);
}
