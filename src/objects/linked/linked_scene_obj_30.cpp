/**
 *    Name:        objects/linked/linked_scene_obj_30.cpp
 *    Description: the linked game's scene object of type 0x30, five by its variant (each with its own state
 *                 table, through linked_scene_obj_30_scene_step): two rising pictures, an animated one, the
 *                 camera's scripted path, and one that loads the scene's words
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Its entry in the scene loop's table (0x028284): nothing but its time. */
void linked_scene_obj_30::step(void)
{
	cycles(16);
}

/* Variant 0's states (0x051DD8's entry 0): a picture that rises, with layer 3. 'variant_x2' the variant times two,
   as linked_scene_obj_30_scene_step hands it (the original's D0). 'dispatch_word' variant 0's state table entry, then the word its
   handler leaves (the original's D1). */
uint32_t linked_scene_obj_30::variant_0_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	uint32_t jump_entry = dispatch_word;
	uint16_t state = variant_x2;
	set_low_byte(state, object->state);

	set_low_word(jump_entry, linked_scene_obj_30_scene_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		obj_anim_install_facing_zero(object);
		return jump_entry;
	case RUN:
		return variant_0_run(jump_entry);
	case FREE:
	case FREE_6:
		free();
		return jump_entry;
	default:
		invalid_jump(linked_scene_obj_30_scene_step_variant_0_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* Rises 0xA (layer 3's camera 3 down), animates, and draws. */
uint32_t linked_scene_obj_30::variant_0_run(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	object->pos_y -= 0xAu;
	layer3_cam_y += 3u;
	cycles(58);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* Variant 2's states (0x051DD8's entry 1): a picture that rises. 'dispatch_word' variant 2's state table entry, then
   the word its handler leaves (the original's D1). */
uint32_t linked_scene_obj_30::variant_2_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	uint32_t jump_entry = dispatch_word;
	uint16_t state = variant_x2;
	set_low_byte(state, object->state);

	set_low_word(jump_entry, linked_scene_obj_30_scene_step_variant_2_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		variant_2_init();
		return jump_entry;
	case RUN:
		return variant_2_run(jump_entry);
	case FREE:
	case FREE_6:
		free();
		return jump_entry;
	default:
		invalid_jump(linked_scene_obj_30_scene_step_variant_2_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* Moves on in draw list 8 with tile bank 0xA000, facing left, with its animation, undrawn this frame. A copy
   of obj_anim_install_facing_zero (the same C, at its own addresses, with its own animation). */
void linked_scene_obj_30::variant_2_init(void)
{
	object->state += 2u;
	object->list_index = 8u;
	object->tile_bank = 0xA000u;
	object->facing = FACING_LEFT;
	cycles(82);
	anim::install_resolved(rom_pointer(linked_scene_obj_30_scene_anim_install_facing_zero_anim_record_ADDRESS), object);
}

/* Rises 6, animates, and draws. */
uint32_t linked_scene_obj_30::variant_2_run(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	object->pos_y -= 6u;
	cycles(38);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* Variant 4's states (0x051DD8's entry 2): an animated picture. 'dispatch_word' variant 4's state table entry, then
   the word its handler leaves (the original's D1). */
uint32_t linked_scene_obj_30::variant_4_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	uint32_t jump_entry = dispatch_word;
	uint16_t state = variant_x2;
	set_low_byte(state, object->state);

	set_low_word(jump_entry, linked_scene_obj_30_scene_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		variant_4_init();
		return jump_entry;
	case RUN:
		return animate(jump_entry);
	case FREE:
	case FREE_6:
		free();
		return jump_entry;
	default:
		invalid_jump(linked_scene_obj_30_scene_step_variant_4_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* Moves on in draw list 0 with tile bank 0, facing left, with its animation, undrawn this frame. */
void linked_scene_obj_30::variant_4_init(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->tile_bank = 0u;
	object->facing = FACING_LEFT;
	cycles(82);
	anim::install_resolved(rom_pointer(linked_scene_obj_30_scene_step_variant_4_init_anim_record_ADDRESS), object);
}

/* Animates and draws: variants 4 and 8's run. The original has it twice (0x051E94, 0x051FCA), copies of
   obj_anim_advance_and_cull but for its time. */
uint32_t linked_scene_obj_30::animate(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* Variant 6's states (0x051DD8's entry 3): the camera's scripted path. 'dispatch_word' variant 6's state table
   entry, then the word its handler leaves (the original's D1). */
uint32_t linked_scene_obj_30::variant_6_step(uint16_t variant_x2, uint32_t dispatch_word)
{
	uint32_t jump_entry = dispatch_word;
	uint16_t state = variant_x2;
	set_low_byte(state, object->state);

	set_low_word(jump_entry, linked_scene_obj_30_scene_step_variant_6_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return variant_6_init(jump_entry);
	case RUN:
		variant_6_run();
		return jump_entry;
	case FREE:
	case FREE_6:
		free();
		return jump_entry;
	default:
		invalid_jump(linked_scene_obj_30_scene_step_variant_6_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* Moves on at the start of the scene's script (by linked_scene_offset: its place, then its targets), with
   the scene's path of counts and its threshold, its next step at once. Hands back 'kept_word' with the scene's
   offset in its low word, as the original leaves it. 'kept_word' the word whose high half is kept, the scene's
   offset in its low word on the way out (the original's D1). */
uint32_t linked_scene_obj_30::variant_6_init(uint32_t kept_word)
{
	object->state += 2u;
	my.step_timer = 0u;
	uint32_t scene_offset_word = kept_word;
	set_low_word(scene_offset_word, linked_scene_offset);
	const uint32_t script = TABLE32(linked_scene_obj_30_variant_6_init_data, (uint32_t)(int16_t)scene_offset_word);
	object->pos_x = mem_read16(script);
	object->pos_y = mem_read16(script + 2u);
	my.script_ptr = script + 4u;
	const uint32_t path_ptr = TABLE32(linked_scene_obj_30_scene_step_variant_6_init_path_ptr, (uint32_t)(int16_t)scene_offset_word);
	my.path_length = mem_read16(path_ptr);
	my.path_timer = mem_read16(path_ptr);
	my.path_ptr = path_ptr;
	my.scene_threshold = mem_read16(TABLE32(linked_scene_obj_30_scene_step_variant_data, (uint32_t)(int16_t)scene_offset_word));
	cycles(234);
	return scene_offset_word;
}

/* Glides 0x40 frames to each of the script's targets (x, y: one 64th of the way a frame, the screen and
   layer 2 with it) until a zero x ends the script, taking the path's next count at each target (the first
   count twice: the init reads it without moving the path on); and each time its path_timer runs out, adds
   3 to the scene's counter (linked_scene_counter), up to its threshold, and starts it again from the
   count. */
void linked_scene_obj_30::variant_6_run(void)
{
	const auto glide = [&] {
		AT32(object->pos_x, -2) += my.path_vel_x;
		AT32(object->pos_y, -2) += my.path_vel_y;
		layer2_cam_x = object->pos_x;
		layer2_cam_y = object->pos_y;
		screen_x = object->pos_x;
		screen_y = object->pos_y;
		cycles(160);
	};

	const uint16_t step_timer = my.step_timer;
	my.step_timer = step_timer - 1u;
	cycles((int16_t)step_timer > 1 ? 26 : 24);
	if ((int16_t)step_timer > 1)
		glide();
	else
	{
		my.step_timer = 0x40u;
		uint32_t script = my.script_ptr;
		uint32_t target = mem_read16(script);
		script += 2u;
		cycles((target != 0u) ? 54 : 52);
		if (target != 0u)
		{
			my.path_vel_x = (int32_t)(((target << 16) | (target >> 16)) - AT32(object->pos_x, -2)) >> 6;
			target = mem_read16(script);
			my.path_vel_y = (int32_t)(((target << 16) | (target >> 16)) - AT32(object->pos_y, -2)) >> 6;
			my.script_ptr = script + 2u;
			const uint32_t path_ptr = my.path_ptr;
			my.path_length = mem_read16(path_ptr);
			my.path_timer = mem_read16(path_ptr);
			my.path_ptr = path_ptr + 2u;
			cycles(208);
			glide();
		}
		else
		{
			my.step_timer = 0u;
			cycles(26);
		}
	}

	const uint16_t path_timer = my.path_timer;
	my.path_timer = path_timer - 1u;
	cycles((int16_t)path_timer > 1 ? 26 : 24);
	if ((int16_t)path_timer <= 1)
	{
		my.path_timer = my.path_length;
		linked_scene_counter += 3u;
		const uint16_t threshold = my.scene_threshold;
		const uint16_t counter = linked_scene_counter;
		cycles((int16_t)counter <= (int16_t)threshold ? 70 : 68);
		if ((int16_t)threshold < (int16_t)counter)
		{
			linked_scene_counter = threshold;
			cycles(12);
		}
	}
	cycles(16);
}

/* Variant 8's states (0x051DD8's entry 4): the scene's words, and an animated picture. 'result_word' low word: the
   table's entry, or what the state leaves in it (the original's D1). 'scene_offset' low word: the scene's offset
   after the init (the original's D2). */
void linked_scene_obj_30::variant_8_step(uint16_t variant_x2, uint32_t &result_word, uint32_t &scene_offset)
{
	uint16_t state = variant_x2;
	set_low_byte(state, object->state);
	uint32_t dispatch_word = linked_scene_obj_30_scene_step_variant_8_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		variant_8_init(dispatch_word, scene_offset);
		break;
	case RUN:
		dispatch_word = animate(dispatch_word);
		break;
	case FREE:
	case FREE_6:
		free();
		break;
	default:
		invalid_jump(linked_scene_obj_30_scene_step_variant_8_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(result_word, dispatch_word);
}

/* Moves on in draw list 0 with tile bank 0, facing left; copies the scene's words (by linked_scene_offset:
   a count, then that many words and four more) to 0xFF22FA, sets the scene's counter to 1, and installs the scene's
   animation, undrawn this frame. 'copy_count' low word: the copy's count as it ends, 0xFFFF (the original's D1).
   'scene_offset' low word: the scene's offset (the original's D2). */
void linked_scene_obj_30::variant_8_init(uint32_t &copy_count, uint32_t &scene_offset)
{
	object->state += 2u;
	object->list_index = 0u;
	object->tile_bank = 0u;
	object->facing = FACING_LEFT;

	const uint16_t offset = linked_scene_offset;
	uint32_t words = TABLE32(linked_scene_obj_30_scene_step_variant_data, (uint32_t)(int16_t)offset);
	uint16_t count = mem_read16(words);
	uint32_t to = 0xFFFF22FAu;
	linked_scene_counter = 1u;
	count += 3u;
	words += 2u;
	cycles(134);
	do
	{
		mem_write16(to, mem_read16(words));
		count--;
		words += 2u;
		to += 2u;
		cycles((count != 0xFFFFu) ? 22 : 26);
	} while (count != 0xFFFFu);
	cycles(28);
	anim::install_resolved(rom_pointer(DATA32(linked_scene_obj_30_variant_6_init_data_ADDRESS + 4u + (int16_t)offset)),
		object);
	set_low_word(copy_count, count);
	set_low_word(scene_offset, offset);
}

/* Frees it: every variant's end (0x051FD2). */
void linked_scene_obj_30::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
