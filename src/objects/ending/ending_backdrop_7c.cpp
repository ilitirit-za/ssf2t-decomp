/**
 *    Name:        objects/ending/ending_backdrop_7c.cpp
 *    Description: the object of type 0x7C (class 0x08): an ending's backdrop, which does what the scene's cue
 *                 says: draws the first scroll layer and its picture by the region (cue 1), shows the
 *                 animation the game timer's high byte picks, making a blinking object 0x80 from 7 down
 *                 (cue 2), or another picture by the region (cue 3)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x066ACC: waits for a cue,
   does what it says, and frees its slot. 'unused' 0 from the object loop, unused (the original's D0). 'kept_word'
   the loop's word scratch, given back as the cue's work leaves it (the original's D1). 'tile_columns' low word: what
   the layer draw's last column leaves (the original's D3). 'tile_rows' low word: the layer draw's column count left
   (the original's D4). */
void ending_backdrop_7c::step(uint32_t unused, uint32_t &kept_word, uint32_t &fill_attr, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &blink_address, ram_ref<struct object> p_object)
{
	ending_backdrop_7c backdrop(p_object);
	const uint16_t state = p_object->state;
	uint32_t jump_word = kept_word;

	set_low_word(jump_word, ending_backdrop_7c_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		backdrop.init(jump_word, fill_attr, tile_columns, tile_rows, blink_address);
		break;
	case RUN:
		backdrop.run(jump_word, fill_attr, tile_columns, tile_rows, blink_address);
		break;
	case FREE:
	case FREE_6:
		backdrop.obj_types_7c_80_free();
		break;
	default:
		invalid_jump(ending_backdrop_7c_step_table_ADDRESS + (int16_t)jump_word);
	}
	kept_word = jump_word;
}

/* Takes the scene's cue as its substate; with none, waits. With one, moves on (state RUN), its step 0 and
   its own palette off, and does what the cue says. 'jump_word' the state jump word, then what the cue's work leaves
   (the original's D1). 'tile_columns' low word: what the layer draw's last column leaves (the original's D3).
   'tile_rows' low word: the layer draw's column count left (the original's D4). */
void ending_backdrop_7c::init(uint32_t &jump_word, uint32_t &fill_attr, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &blink_address)
{
	object->substate = scene_cue;
	cycles((scene_cue == 0u) ? 30 : 28);
	if (scene_cue == 0u)
	{
		idle();
		return;
	}
	object->state += 2u;
	object->step = 0u;
	object->palette_override = 0u;
	cycles(48);
	run(jump_word, fill_attr, tile_columns, tile_rows, blink_address);
}

/* State RUN: does what its cue (its substate) says, by the table at 0x066AF6. 'jump_word' the cue jump word, then
   what the cue's work leaves (the original's D1). 'tile_columns' low word: what the layer draw's last column leaves
   (the original's D3). 'tile_rows' low word: the layer draw's column count left (the original's D4). */
void ending_backdrop_7c::run(uint32_t &jump_word, uint32_t &fill_attr, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &blink_address)
{
	const uint16_t cue_x2 = (uint16_t)(object->substate * 2u);

	set_low_word(jump_word, ending_backdrop_7c_step_state_2_table[cue_x2 / 2u]);
	cycles(44);
	switch (cue_x2)
	{
	case 0:
		idle();
		break;
	case 2:
		layer_and_picture(jump_word, fill_attr, tile_columns, tile_rows);
		break;
	case 4:
		timer_picture(cue_x2, jump_word, blink_address);
		break;
	case 6:
		jump_word = last_picture(jump_word);
		break;
	default:
		invalid_jump(ending_backdrop_7c_step_state_2_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Does nothing. */
void ending_backdrop_7c::idle(void)
{
	cycles(16);
}

/* Cue 1. With the versus backdrop's flag, only puts the first scroll layer 0x80 down. The first time, draws
   the first scroll layer from the stage camera at (0, 0xFFC0) (scroll_follow), at list 4, and installs its
   picture by the region (0x066B62) and its variant (for region 0 with its own palette, 0x1A); then is
   drawn until the cue changes, when it fills (fill_setup775_c) and goes back to waiting (state INIT). 'work' the
   jump word, block offset, region offset and dispatch word in turn (the original's D1). 'tile_columns' low word:
   what the layer draw's last column leaves (the original's D3). 'tile_rows' low word: the layer draw's column count
   left (the original's D4). */
void ending_backdrop_7c::layer_and_picture(uint32_t &work, uint32_t &fill_attr, uint32_t &tile_columns, uint32_t &tile_rows)
{
	cycles((versus_backdrop_flag != 0u) ? 22 : 24);
	if (versus_backdrop_flag != 0u)
	{
		layer1_cam_y = 0x80u;
		scroll1_y = 0x80u;
		cycles(48);
		return;
	}

	cycles((object->step != 0u) ? 22 : 24);
	if (object->step != 0u)
	{
		cycles((scene_cue == object->substate) ? 34 : 32);
		if (scene_cue == object->substate)
		{
			cycles(10);
			work = obj_class_dispatch(work);
			return;
		}
		cycles(18);
		fill_attr = fill_setup775_c(work);
		object->state = 0u;
		cycles(32);
		return;
	}

	object->step += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 4u;
	obj7c_saved_object = address_of(object);    /* (where the original keeps itself across the drawing) */
	stage_cam_x0 = 0u;
	stage_cam_y0 = 0xFFC0u;
	work = 0;
	cycles(124);
	work = scroll_follow(pointer_to(0xFFFF8E4Eu), tile_columns, tile_rows);

	const uint32_t anim_index = object->variant;
	set_low_word(work, region);
	cycles((region != 0u) ? 50 : 48);
	if (region == 0u)
	{
		object->palette_override = 1u;
		object->palette = 0x1Au;
		cycles(32);
	}
	set_low_word(work, work * 2u);
	const uint32_t anim_table = PROGRAM32(ending_backdrop_7c_follow_scroll_anim_table_ADDRESS + (int16_t)work);
	cycles(40);
	anim::install(anim_index, rom_pointer(anim_table), object);
	cycles(10);
	work = obj_class_dispatch(work);
}

/* Cue 2, by its step (the table at 0x066BB2): sets up, shows the timer's animation and makes the blinking
   object, then only shows it; when the cue changes, goes back to waiting (state INIT). 'jump_word' low word: the
   step's dispatch word (the original's D1). */
void ending_backdrop_7c::timer_picture(uint16_t cue_x2, uint32_t &jump_word, uint32_t &blink_address)
{
	uint16_t cue = cue_x2;
	set_low_byte(cue, scene_cue);
	cycles((uint8_t)cue != object->substate ? 34 : 32);
	if ((uint8_t)cue != object->substate)
	{
		object->state = 0u;
		cycles(32);
		return;
	}

	uint16_t step = cue;
	set_low_byte(step, object->step);
	uint32_t dispatch_word = ending_backdrop_7c_step_state_2_sub_4_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case SET_UP:
		dispatch_word = set_up_timer_picture(blink_address);
		break;
	case TIMER_AND_BLINK:
		dispatch_word = timer_and_blink(blink_address);
		break;
	case TIMER:
		dispatch_word = timer(dispatch_word);
		break;
	default:
		invalid_jump(ending_backdrop_7c_step_state_2_sub_4_table_ADDRESS + (int16_t)dispatch_word);
		return;
	}
	set_low_word(jump_word, dispatch_word);
}

/* Moves on (step TIMER_AND_BLINK): list 0, palette 0x12 of its own, 0x12 up, no animation yet; then as
   timer_and_blink. Hands back the draw dispatch's word (the original's D1). 'blink_address' the blinking object made
   (the original's A4). */
uint32_t ending_backdrop_7c::set_up_timer_picture(uint32_t &blink_address)
{
	object->step += 2u;
	object->sub_step = 0xFFu;
	object->list_index = 0u;
	object->palette_override = 1u;
	object->palette = 0x12u;
	object->pos_y = 0x12;
	cycles(96);
	return timer_and_blink(blink_address);
}

/* When the game timer's high byte changes, installs the animation it picks (by the region, 0x066C24); from 7
   down, makes the blinking object 0x80 at its x, 0xBC up, and moves on (step TIMER). Is drawn. Hands back the draw
   dispatch's word (the original's D1). 'blink_address' the blinking object made (the original's A4). */
uint32_t ending_backdrop_7c::timer_and_blink(uint32_t &blink_address)
{
	const uint32_t digit = (uint8_t)(game_timer_b >> 8u);
	cycles((digit == object->sub_step) ? 34 : 32);
	if (digit != object->sub_step)
	{
		object->sub_step = digit;
		const uint32_t anim_table = PROGRAM32(ending_backdrop_7c_anim_table_ADDRESS + (int16_t)(region * 2u));
		cycles(64);
		anim::install(digit, rom_pointer(anim_table), object);
		cycles(((uint8_t)(game_timer_b >> 8u) > 7u) ? 26 : 24);
		if ((uint8_t)(game_timer_b >> 8u) <= 7u)
		{
			uint32_t ignored = 0;
			bool none_free = false;
			cycles(18);
			obj8_alloc(ignored, blink_address, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				const ram_ptr<struct object> blink = pointer_to(blink_address);
				blink->active = 1u;
				blink->obj_type = OBJ_ENDING_OBJ_80;
				blink->pos_x = object->pos_x;
				blink->pos_y = 0xBC;
				object->step += 2u;
				cycles(84);
			}
		}
	}
	cycles(10);
	return obj_class_dispatch(0u);
}

/* When the game timer's high byte changes, installs the animation it picks (by the region, 0x066C24). Is
   drawn. 'dispatch_word' the word the region's table offset and the draw dispatch use (the original's D1). */
uint32_t ending_backdrop_7c::timer(uint32_t dispatch_word)
{
	const uint32_t digit = (uint8_t)(game_timer_b >> 8u);
	cycles((digit == object->sub_step) ? 34 : 32);
	if (digit != object->sub_step)
	{
		object->sub_step = digit;
		set_low_word(dispatch_word, region);
		set_low_word(dispatch_word, dispatch_word * 2u);
		const uint32_t anim_table = PROGRAM32(ending_backdrop_7c_anim_table_ADDRESS + (int16_t)dispatch_word);
		cycles(64);
		anim::install(digit, rom_pointer(anim_table), object);
	}
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Cue 3: the first time, goes 0x70 up with the picture the region picks (0x066C7E). Is drawn. 'dispatch_word' the
   word the region's table offset and the draw dispatch use (the original's D1). */
uint32_t ending_backdrop_7c::last_picture(uint32_t dispatch_word)
{
	cycles((object->step != 0u) ? 22 : 20);
	if (object->step == 0u)
	{
		object->step += 2u;
		object->pos_y = 0x70;
		set_low_word(dispatch_word, region);
		set_low_word(dispatch_word, dispatch_word * 2u);
		const uint32_t anim_record = PROGRAM32(ending_backdrop_7c_draw_anim_anim_record_ADDRESS + (int16_t)dispatch_word);
		cycles(84);
		anim::install_resolved(rom_pointer(anim_record), object);
	}
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Puts the first scroll layer's camera at the stage camera's place and draws its 16 columns of tiles
   (0x20 apart) from 0x40 left of it. Hands back the block offset the drawing leaves (the original's D1).
   'stage_camera' the stage camera whose map the columns are drawn from (the
   original's A6). 'tile_columns' low word: what the last column's draw leaves (the original's D3). 'tile_rows' low
   word: the column count left (the original's D4). */
uint32_t ending_backdrop_7c::scroll_follow(ram_ptr<struct camera> stage_camera, uint32_t &tile_columns, uint32_t &tile_rows)
{
	uint32_t block_offset = 0;
	uint16_t column_x = stage_cam_x0;
	layer1_cam_x = column_x;
	scroll1_x = column_x;
	column_x -= 0x40u;
	uint16_t row_y = stage_cam_y0;
	layer1_cam_y = row_y;
	scroll1_y = row_y;
	row_y = (uint16_t)~(row_y + 0x160u);

	uint16_t left = 0xFu;
	uint32_t column_scratch = 0, ignored = 0;
	cycles(100);
	do
	{
		cycles(18);
		const uint32_t entry = tile_column_address90_c(column_x, row_y);
		cycles(18);
		const uint32_t first_block = tile_column_rows30_e(column_x, row_y, stage_camera);
		cycles(18);
		tile_column_last((uint8_t)row_y, entry, first_block, stage_camera, ignored, block_offset, column_scratch);
		column_x += 0x20u;
		left--;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(16);
	set_low_word(tile_columns, column_scratch);
	set_low_word(tile_rows, left);
	return block_offset;
}
