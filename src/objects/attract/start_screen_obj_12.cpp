/**
 *    Name:        objects/attract/start_screen_obj_12.cpp
 *    Description: the start screen's object of type 0x12 (class 0x08), at (0xA0, 0xB0): variant 1 waits 0xB8
 *                 frames and fades in, then calls its sound and starts the screen's other objects (types 0x53
 *                 and 0x54, then the linked game's two captions, types 0x26 or 0x3E, or the legal text, type
 *                 0x29, and its two marks, type 0x65)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02DE5A, by 0x02DE66's table), called by the class-0x08 object loop through obj8's
   type table: init, run, free. 'unused' unused word (the original's D0). 'jump_offset' step's jump-table offset
   handed on (the original's D1). 'third' sound request's third word (the original's D3). 'new_object' new object
   slot pointer (the original's A4). */
void start_screen_obj_12::dispatch(uint32_t unused, uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &new_object)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, start_screen_obj_12_dispatch_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init(jump_offset, sound_pan, third, new_object);
		return;
	case RUN:
		run(jump_offset, sound_pan, third, new_object);
		return;
	case FREE:
	case FREE_2:
		free();
		return;
	default:
		invalid_jump(start_screen_obj_12_dispatch_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT, by its substate: sets up, then (variant 1) waits (the shared obj_word_1e_step_state: the
   original has its own copy). 'jump_offset' step's jump-table offset handed on (the original's D1). 'third' sound
   request's third word (the original's D3). 'new_object' new object slot pointer (the original's A4). */
void start_screen_obj_12::init(uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &new_object)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, start_screen_obj_12_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		set_up(jump_offset, sound_pan, third, new_object);
		return;
	case WAIT:
		obj_word_1e_step_state(object);
		return;
	default:
		invalid_jump(start_screen_obj_12_state_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Substate SET_UP: placed at (0xA0, 0xB0) on list 6 with its animation. Variant 1 waits 0xB8 frames (with its
   palette overridden: 0xC0, from which it fades in); the others are shown at once (RUN's IDLE) and run.
   'jump_offset' jump offset word handed to the run (the original's D1). 'third' sound request's third word (the
   original's D3). 'new_object' new object slot pointer (the original's A4). */
void start_screen_obj_12::set_up(uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &new_object)
{
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant != 0u)
	{
		object->substate += 2u;
		object->list_index = 6u;
		object->plane_sel = 0xFFu;
		object->palette_override = 0xFFu;
		object->palette = 0xC0u;
		object->pos_x = 0xA0;
		object->pos_y = 0xB0;
		object->timer = 0u;
		object->timer_b = 0xB8u;
		cycles(146);
		anim::install_resolved(rom_pointer(start_screen_obj_12_state_0_start_anim_record_ADDRESS), object);
		return;
	}
	object->state += 2u;
	object->substate = 2u;
	object->list_index = 6u;
	object->plane_sel = 0xFFu;
	object->pos_x = 0xA0;
	object->pos_y = 0xB0;
	cycles(122);
	anim::install_resolved(rom_pointer(start_screen_obj_12_state_0_start_anim_record_ADDRESS), object);
	cycles(10);
	run(jump_offset, sound_pan, third, new_object);
}

/* State RUN, by its substate: fades in and starts the screen's objects, then idles; is drawn. 'jump_offset' step's
   jump-table offset, then the class dispatch word handed back (the original's D1). 'third' sound request's third
   word (the original's D3). 'new_object' new object slot pointer (the original's A4). */
void start_screen_obj_12::run(uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &new_object)
{
	const uint16_t substate = object->substate;
	uint32_t offset = jump_offset;
	set_low_word(offset, start_screen_obj_12_state_2_table[substate / 2u]);

	cycles(48);
	switch (substate)
	{
	case FADE_IN:
		fade_in(offset, sound_pan, third, new_object);
		break;
	case IDLE:
		idle();
		break;
	default:
		invalid_jump(start_screen_obj_12_state_2_table_ADDRESS + (int16_t)offset);
	}
	cycles(10);
	jump_offset = obj_class_dispatch(offset);
}

/* Substate FADE_IN: its palette down by 0x18 a frame; at 0, idles with its own colours, calls its sound (0x1A0, with
   the registers kept around it) and starts the objects of types 0x53 and 0x54 (variant 1); then, in a linked game,
   its two captions (types 0x26 if the link's flag B is set, else 0x3E), otherwise the legal text (type 0x29) and its
   two marks (type 0x65 at (0x110, 0x40) and, facing right, at (0x70, 0x40)). Each from the one before only if that
   one had a slot. 'third' sound request's third word, kept around the request (the original's D3). 'new_object' slot
   pointer of the last object started (the original's A4). */
void start_screen_obj_12::fade_in(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &new_object)
{
	uint32_t ignored = 0, ignored_2 = 0;
	bool none_free = false;

	/* Starts an object of type in a slot, if there is one (true); cycles_on_slot the test's cycles then. */
	const auto spawn = [&](uint32_t type, int cycles_on_slot) {
		obj8_alloc(ignored, new_object, none_free);
		cycles(none_free ? 10 : cycles_on_slot);
		if (none_free)
			return false;
		const ram_ptr<struct object> spawned = pointer_to(new_object);
		spawned->active = 1u;
		spawned->obj_type = type;
		return true;
	};
	/* Two captions of type, variant 0 in the slot at the higher address, variant 1 in the other. */
	const auto captions_spawn = [&](uint32_t type) {
		cycles(18);
		obj8_alloc(ignored, new_object, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			uint32_t other = new_object;
			cycles(22);
			obj8_alloc(ignored, new_object, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				cycles((other < new_object) ? 16 : 14);
				if (new_object <= other)
				{
					const uint32_t swapped = other;
					other = new_object;
					new_object = swapped;
					cycles(6);
				}
				const ram_ptr<struct object> higher = pointer_to(new_object);
				const ram_ptr<struct object> lower = pointer_to(other);
				higher->active = 1u;
				higher->obj_type = type;
				higher->variant = 0u;
				lower->active = 1u;
				lower->obj_type = type;
				lower->variant = 1u;
				cycles(96);
			}
		}
		cycles(16);
	};

	const uint16_t palette = object->palette;
	object->palette = palette - 0x18u;
	cycles((palette != 0x18u) ? 30 : 32);
	if (palette != 0x18u)
		cycles(16);
	else
	{
		object->substate += 2u;
		object->palette_override = 0u;
		cycles(50);
		sound_req_save(sound_id, sound_pan, third, 0u, new_object);
		set_low_word(third, 0x1C7u);
		cycles(46);
		sound_req_post(0x1A0u, 0x71820u, third, new_object);
		cycles(18);
		sound_request_restore(sound_id, sound_pan, third, ignored_2, new_object);
		cycles(10);
		cycles(18);
		if (!spawn(OBJ_START_SCREEN_OBJ_53, 12))
			cycles(16);
		else
		{
			ram_ptr<struct object>(new_object)->variant = 1u;
			cycles(66);
			if (!spawn(OBJ_START_SCREEN_OBJ_54, 8))
				cycles(16);
			else
			{
				ram_ptr<struct object>(new_object)->variant = 1u;
				cycles((net_link_active != 0u) ? 70 : 68);
				if (net_link_active != 0u)
				{
					cycles((net_link_flag_b != 0u) ? 22 : 20);
					captions_spawn((net_link_flag_b != 0u) ? OBJ_START_SCREEN_OBJ_26 : OBJ_START_SCREEN_OBJ_3E);
				}
				else
				{
					cycles(18);
					if (!spawn(OBJ_LEGAL_TEXT_29, 8))
						cycles(16);
					else
					{
						cycles(50);
						if (!spawn(OBJ_START_SCREEN_OBJ_65, 8))
							cycles(16);
						else
						{
							const ram_ptr<struct object> mark = pointer_to(new_object);
							mark->pos_x = 0x110;
							mark->pos_y = 0x40;
							cycles(82);
							if (!spawn(OBJ_START_SCREEN_OBJ_65, 8))
								cycles(16);
							else
							{
								const ram_ptr<struct object> mark_2 = pointer_to(new_object);
								mark_2->pos_x = 0x70;
								mark_2->pos_y = 0x40;
								mark_2->facing = FACING_RIGHT;
								cycles(80);
								cycles(16);
							}
						}
					}
				}
			}
		}
	}
}

/* Substate IDLE: does nothing. */
void start_screen_obj_12::idle(void)
{
	cycles(16);
}

/* State FREE: frees its slot. */
void start_screen_obj_12::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
