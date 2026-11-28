/**
 *    Name:        objects/ending/ending_picture_8e.cpp
 *    Description: the object of type 0x8E (class 0x08): an ending's pictures. Without a spawn parameter, a
 *                 still picture placed by its variant; with one, a picture of the ending's sequence (its
 *                 record at 0x06AFAE by its variant), which brightens its palette row, makes the next, and
 *                 fades out
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop: a picture of the sequence (with a spawn
   parameter, its table at 0x06AEEC) or a still picture (the table at 0x06AD92); each frees its slot in its
   last state. 'loop_word' the object loop's word (0), unused (the original's D0). 'dispatch_word' takes the low word
   the state's handler leaves (the original's D1). */
void ending_picture_8e::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &record_pick, uint32_t &anim_loader)
{
	const uint16_t state = object->state;
	uint32_t handler_word = 0;

	cycles((object->spawn_param != 0u) ? 22 : 24);
	if (object->spawn_param != 0u)
	{
		handler_word = ending_picture_8e_step_state_table[state / 2u];
		cycles(40);
		switch (state)
		{
		case INIT:
			init();
			break;
		case RUN:
			run(handler_word, record_pick, anim_loader);
			break;
		case FREE:
		case FREE_6:
			obj_free();
			break;
		default:
			invalid_jump(ending_picture_8e_step_state_table_ADDRESS + (int16_t)handler_word);
		}
	}
	else
	{
		handler_word = ending_picture_8e_step_table[state / 2u];
		cycles(40);
		switch (state)
		{
		case INIT:
			anim_loader = still_init(handler_word, record_pick);
			break;
		case RUN:
			handler_word = draw(handler_word);
			break;
		case FREE:
		case FREE_6:
			obj_free();
			break;
		default:
			invalid_jump(ending_picture_8e_step_table_ADDRESS + (int16_t)handler_word);
		}
	}
	set_low_word(dispatch_word, handler_word);
}

/* The still picture, every frame (it stays in state INIT): its facing, palette (0 for none of its own) and
   animation by its variant (0x06ADD8, 0x06ADE8, 0x06AE08...), placed and drawn. 'frame_word' takes the frame word
   the draw leaves in its low word (the original's D1). 'record_pick' takes the record pick anim_set leaves in its
   low word (the original's D2). */
uint32_t ending_picture_8e::still_init(uint32_t &frame_word, uint32_t &record_pick)
{
	uint32_t anim_loader = 0;
	object->plane_sel = 0xFFu;
	object->palette_override = 1u;

	uint16_t index = object->variant;
	object->facing = ending_picture_8e_still_init_data[index];
	index = (uint16_t)(index * 2u);
	const uint16_t palette = ending_picture_8e_still_init_data_2[index / 2u];
	object->palette = palette;
	cycles((palette != 0u) ? 102 : 100);
	if (palette == 0u)
	{
		object->palette_override = 0u;
		cycles(16);
	}

	index = (uint16_t)((uint32_t)index << 2);
	const uint8_t variant = object->variant;
	uint32_t group_word = ending_picture_8e_still_init_data_3[index / 2u];
	uint32_t record_word = ending_picture_8e_still_init_data_5[index / 2u];
	const uint8_t anim = (uint8_t)ending_picture_8e_still_init_data_4[index / 2u];
	cycles(82);
	anim_loader = anim_set(anim, group_word, variant, record_word);
	cycles(10);
	group_word = draw(group_word);
	set_low_word(frame_word, group_word);
	set_low_word(record_pick, record_word);
	return anim_loader;
}

/* Places the still picture where its variant says (0x06AE88) and draws it. 'frame_word' the frame word handed to the
   draw dispatch (the original's D1). */
uint32_t ending_picture_8e::draw(uint32_t frame_word)
{
	const uint16_t index = (uint16_t)((uint32_t)object->variant << 2);
	object->pos_x = ending_picture_8e_step_state_2_b_data[index / 2u];
	object->pos_y = ending_picture_8e_draw_pos_y[index / 2u];
	cycles(80);
	return obj_class_dispatch(frame_word);
}

/* A picture of the sequence: moves on (state RUN), list 0. */
void ending_picture_8e::init(void)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	cycles(64);
}

/* State RUN of a picture of the sequence, by its substate (the table at 0x06AF1A): takes its record,
   brightens and makes the next, fades out; then steps its frames and is drawn. 'frame_word' takes the frame word the
   draw dispatch leaves in its low word (the original's D1). 'anim_loader' the animation loader table's address, then
   the next picture made (the original's A4). */
void ending_picture_8e::run(uint32_t &frame_word, uint32_t &record_pick, uint32_t &anim_loader)
{
	const uint16_t substate = object->substate;
	uint32_t dispatch_word = ending_picture_8e_step_state_2_table[substate / 2u];

	cycles(48);
	switch (substate)
	{
	case TAKE_RECORD:
		take_record(record_pick, anim_loader);
		break;
	case BRIGHTEN:
		anim_loader = brighten_and_next(anim_loader);
		break;
	case FADE:
		fade();
		break;
	default:
		invalid_jump(ending_picture_8e_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(18);
	frame_step();
	cycles(10);
	dispatch_word = obj_class_dispatch(dispatch_word);
	set_low_word(frame_word, dispatch_word);
}

/* Moves on (substate BRIGHTEN) with its own palette and takes its record (16 bytes at 0x06AFAE by its
   variant): x, y, palette row, facing, animation (three words), command, columns per frame, the wait before
   the next picture and the time it brightens. A negative x ends the sequence: the pictures are done
   (ending_pictures_done) and it frees its slot (but goes on through run, as the original does). 'record_pick' the
   record of the animation to install (the original's D2). 'anim_loader' the animation loader table's address (the
   original's A4). */
void ending_picture_8e::take_record(uint32_t &record_pick, uint32_t &anim_loader)
{
	object->substate += 2u;
	object->palette_override = 1u;

	uint32_t record = 0x6AFAEu + (uint16_t)((uint32_t)object->variant << 4);
	const uint16_t x = DATA16(record);
	object->pos_x = x;
	record += 2u;
	cycles((int16_t)x < 0 ? 96 : 94);
	if ((int16_t)x < 0)
	{
		ending_pictures_done = 1u;
		cycles(26);
		obj8_free(address_of(object));
		return;
	}
	object->pos_y = DATA16(record);
	record += 2u;
	my.palette_row = DATA8(record);
	record++;
	object->facing = DATA8(record);
	record++;
	const uint8_t anim = (uint8_t)DATA16(record);
	record += 2u;
	const uint16_t group = DATA16(record);
	record += 2u;
	record_pick = DATA16(record);
	record += 2u;
	my.command = DATA8(record);
	record++;
	my.picture_column = DATA8(record);
	record++;
	object->timer = DATA8(record);
	object->timer_b = DATA8(record + 1u);
	my.picture_column_drawn = my.picture_column;
	my.command_index = 0u;

	uint8_t palette = (uint8_t)(my.palette_row + 0x10u);
	object->palette = (object->palette & 0xFF00u) | (palette & 0xFFu);
	palette -= 0x10u;
	cycles(222);
	anim_loader = anim_set(anim, group, palette, record_pick);
}

/* When its wait ends, makes the next picture (next); when its time ends, moves on (substate FADE).
   Brightens its palette row a step (0x1000 on its colours) until its first colour is at 0xC000. Hands back
   A4: the next picture, or 'next_picture' as it was. 'next_picture' the next picture made, else as it was (the original's A4). */
uint32_t ending_picture_8e::brighten_and_next(uint32_t next_picture)
{
	cycles((object->timer == 0u) ? 22 : 20);
	if (object->timer != 0u)
	{
		const uint8_t wait = object->timer;
		object->timer = wait - 1u;
		cycles((wait != 1u) ? 26 : 24);
		if (wait == 1u)
		{
			cycles(18);
			next_picture = next(next_picture);
		}
	}
	const uint8_t time = object->timer_b;
	object->timer_b = time - 1u;
	cycles((time != 1u) ? 26 : 24);
	if (time == 1u)
	{
		object->substate += 2u;
		cycles(16);
	}

	cycles(10);
	const uint32_t colours = 0x900200u + (uint16_t)((uint32_t)my.palette_row << 5);
	const uint16_t brightness = io_read16(colours) & ~0xFFFu;
	cycles((brightness == 0xC000u) ? 90 : 92);
	if (brightness == 0xC000u)
	{
		cycles(16);
		return next_picture;
	}
	cycles(18);
	palette_colours_add_14(0x1000u, colours);
	return next_picture;
}

/* Fades its palette row a step; once dark, moves on (state FREE). */
void ending_picture_8e::fade(void)
{
	cycles(18);
	const bool dark = palette_fade_step();
	cycles((!dark) ? 10 : 8);
	if (dark)
	{
		object->state += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Makes the next picture of the sequence in A4's place: an object of its type, spawn parameter 1, the next
   variant. Hands back A4: the new one, or 'next_picture' as it was with no free slot. 'next_picture' the new picture, else as it
   was with no free slot (the original's A4). */
uint32_t ending_picture_8e::next(uint32_t next_picture)
{
	uint32_t ignored = 0, ignored_2 = 0;
	bool none_free = false;

	cycles(18);
	ignored = obj8_alloc(ignored_2, next_picture, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		const ram_ptr<struct object> next = pointer_to(next_picture);
		next->active = 1u;
		next->obj_type = OBJ_ENDING_PICTURE_8E;
		next->spawn_param = 1u;
		next->variant = object->variant + 1u;
		cycles(76);
	}
	cycles(16);
	return next_picture;
}

/* Steps its frames: every 'picture_column' frames counts its frame's time down, and at its end takes the
   animation's next frame (following a link, a negative frame word, to the record it gives), counting the
   commands. With a command (not negative), only until it has counted that many. */
void ending_picture_8e::frame_step(void)
{
	cycles((int8_t)my.command < 0 ? 22 : 20);
	if ((int8_t)my.command >= 0)
	{
		cycles((my.command == my.command_index) ? 22 : 20);
		if (my.command == my.command_index)
		{
			cycles(16);
			return;
		}
	}

	const uint8_t columns_left = my.picture_column_drawn;
	my.picture_column_drawn = columns_left - 1u;
	cycles((columns_left != 1u) ? 26 : 24);
	if (columns_left == 1u)
	{
		my.picture_column_drawn = my.picture_column;
		const uint16_t frames_left = object->anim_frames_left;
		object->anim_frames_left = frames_left - 1u;
		cycles((frames_left != 1u) ? 46 : 44);
		if (frames_left == 1u)
		{
			rom_ptr<struct anim_record> anim_record = rom_pointer(object->anim_ptr);
			const uint16_t frame = anim_record->frame;
			anim_record = anim_record + 1;
			cycles((int16_t)frame >= 0 ? 50 : 48);
			if ((int16_t)frame < 0)
			{
				anim_record = rom_pointer((((uint32_t)anim_record->duration << 16u) | anim_record->frame));
				cycles(12);
			}
			my.command_index++;
			object->anim_ptr = address_of(anim_record);
			object->anim_frames_left = mem_read16(address_of(anim_record));
			object->anim_frame = mem_read16(address_of(anim_record) + 2u);
			cycles(72);
		}
	}
	cycles(16);
}

/* Sets its animation (set_animation_a with d0, 'group' and the palette row 'palette_row') and installs the record D2
   picks in it (six words each). 'anim_index' the animation to start (set_animation_a's d0) (the original's D0).
   'group' the animation's group (set_animation_a's D1) (the original's D1). 'palette_row' the palette row,
   set_animation_a's loader table entry (the original's D6). 'record_pick' the record of the animation to install
   (the original's D2). 'anim_loader' the animation loader table's address (the original's A4). */
uint32_t ending_picture_8e::anim_set(uint8_t anim_index, uint32_t group, uint8_t palette_row, uint32_t &record_pick)
{
	uint32_t anim_loader = 0;

	cycles(18);
	set_animation_a(anim_index, palette_row, address_of(object), group, record_pick, anim_loader);
	record_pick = (uint16_t)(record_pick << 3);
	const uint32_t anim_record = object->anim_ptr + (int16_t)(record_pick * 2u + record_pick);
	cycles(66);
	anim::install_resolved(rom_pointer(anim_record), object);
	return anim_loader;
}

/* Darkens its palette row (0x900200 on by the row) a step (0x1000 off its colours) unless its first colour's
   brightness is 0. Whether it is dark: true at 0, else as palette_colours_add_14 says. */
bool ending_picture_8e::palette_fade_step(void)
{
	const uint32_t colours = 0x900200u + (uint16_t)((uint32_t)my.palette_row << 5);
	const uint16_t brightness = io_read16(colours) & ~0xFFFu;
	cycles((brightness == 0u) ? 82 : 80);
	if (brightness == 0u)
	{
		cycles(16);
		return true;
	}
	cycles(8);
	return palette_colours_add_14(0xF000u, colours);
}
