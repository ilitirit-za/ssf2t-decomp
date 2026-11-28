/**
 *    Name:        objects/stage/stage_obj_01.cpp
 *    Description: the stage object of type 0x01: the stages' props by variant (variant 0 cycles a palette row
 *                 once the win pose begins, 2 drifts the screen, 8 walks to and fro and calls three others at
 *                 the win pose, 0x12 animates, 0x1A plays a random script of animations, the rest are drawn)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x028700), called by the stage objects' loop: start, run, free. 'loop_word' the object loop's
   cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its handler
   leaves (the original's D1). 'third' the sound request's third word, kept across it (the original's D3).
   'kept_pointer' the pointer kept across the sound request, the last object the walker spawns (the original's A4). */
void stage_obj_01::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &last_colour, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_obj_01_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case START:
		dispatch_word = start(dispatch_word);
		return;
	case RUN:
		run(dispatch_word, last_colour, third, kept_pointer);
		return;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(stage_obj_01_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Takes its variant's draw list, the high byte of unk5a and animation record (stage_obj_01_start_data, _unk5a,
   _anim_record). 'record_offset' low word: the animation record's offset, handed back (the original's D1). */
uint32_t stage_obj_01::start(uint32_t record_offset)
{
	object->state += 2u;
	const uint16_t variant = object->variant;
	object->list_index = stage_obj_01_start_data[variant];
	object->unk5a = (object->unk5a & 0xFFu) | ((stage_obj_01_init_unk5a[variant] & 0xFFu) << 8u);
	set_low_word(record_offset, stage_obj_01_init_anim_record[variant & 0x7FFFu]);
	cycles(112);
	anim::install_resolved(rom_pointer(stage_obj_01_init_anim_record_ADDRESS + (int16_t)record_offset), object);
	return record_offset;
}

/* Runs by its variant (the table at 0x02877C). 'dispatch_word' the variant table's entry, then the word its handler
   leaves (the original's D1). 'third' the sound request's third word, kept across it (the original's D3).
   'kept_pointer' the pointer kept across the sound request, the last object the walker spawns (the original's A4). */
void stage_obj_01::run(uint32_t &dispatch_word, uint32_t &last_colour, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);

	set_low_word(dispatch_word, stage_obj_01_run_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
		palette_cycler(dispatch_word, last_colour);
		return;
	case 2:
		dispatch_word = screen_drift_init(dispatch_word);
		return;
	case 4:
	case 6:
	case 10:
	case 12:
	case 14:
	case 16:
	case 20:
	case 22:
	case 24:
		dispatch_word = draw(dispatch_word);
		return;
	case 18:
		dispatch_word = obj_anim_advance_and_cull_service(dispatch_word, object);
		return;
	case 8:
		walker(dispatch_word, last_colour, third, kept_pointer);
		return;
	case 26:
		dispatch_word = scripted(dispatch_word);
		return;
	default:
		invalid_jump(stage_obj_01_run_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant 0: waits for the win pose, then cycles a palette row (by its substate); drawn while on screen. 'kept_word'
   low word: the word the drawing leaves (the original's D1). */
void stage_obj_01::palette_cycler(uint32_t &kept_word, uint32_t &last_colour)
{
	const uint16_t substate = object->substate;
	uint32_t work = stage_obj_01_step_state_2_variant_0_table[substate / 2u];

	cycles(48);
	switch (substate)
	{
	case AWAIT_WIN:
		await_win();
		break;
	case CYCLE_PALETTE:
		cycle_palette(work, last_colour);
		break;
	default:
		invalid_jump(stage_obj_01_step_state_2_variant_0_table_ADDRESS + (int16_t)work);
	}
	cycles(10);
	work = obj_cull_service(work);
	set_low_word(kept_word, work);
}

/* Once the win pose has begun, starts cycling the palette (timer 0xA, from the cycle's first row). */
void stage_obj_01::await_win(void)
{
	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun != 0u)
	{
		object->substate += 2u;
		object->timer = 0xAu;
		object->work_timer = 0u;
		cycles(48);
	}
	cycles(16);
}

/* Every 10 frames, copies the next of the eight rows the cycle names (stage_obj_01_cycle_palette_data, rows
   of 0x20 bytes from 0x28802) into the palette row at 0x9003E0. 'kept_brightness' low word: the brightness bits of
   the row copied (the original's D1). 'last_colour' low word: the last colour written (the original's D2). */
void stage_obj_01::cycle_palette(uint32_t &kept_brightness, uint32_t &last_colour)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->timer = 0xAu;
		const uint32_t row = 0x28802u + (int16_t)((uint32_t)stage_obj_01_cycle_palette_data[(int16_t)object->work_timer / 2] << 5);
		cycles(100);
		palette_row_copy(row, 0x9003E0u, kept_brightness, last_colour);
		object->work_timer += 2u;
		object->work_timer &= 0xEu;
		cycles(36);
	}
	cycles(16);
}

/* Copies the 16 colours at `source` to the palette at `target`, each with the brightness bits of the target's first
   colour. 'kept_brightness' low word: the brightness bits kept (the original's D1). 'last_colour' low word: the last
   colour written (the original's D2). */
void stage_obj_01::palette_row_copy(uint32_t source, uint32_t target, uint32_t &kept_brightness, uint32_t &last_colour)
{
	const uint16_t brightness = io_read16(target) & ~0xFFFu;
	uint16_t colour = 0;
	uint16_t left = 0xFu;

	cycles(24);
	do
	{
		colour = (mem_read16(source) & 0xFFFu) | brightness;
		io_write16(target, colour);
		target += 2u;
		left = left - 1u;
		source += 2u;
		cycles((left != 0xFFFFu) ? 38 : 42);
	} while (left != 0xFFFFu);
	cycles(16);
	set_low_word(kept_brightness, brightness);
	set_low_word(last_colour, colour);
}

/* Drawn while on screen (obj_cull_service): most variants. 'kept_word' the word scratch handed on to the drawing
   (the original's D1). */
uint32_t stage_obj_01::draw(uint32_t kept_word)
{
	cycles(10);
	return obj_cull_service(kept_word);
}

/* Variant 8: sets off, walks to and fro until the win pose, then animates (by its substate); drawn while on
   screen. 'dispatch_word' low word: the word the drawing leaves (the original's D1). 'spawn_count' the sound
   request's pan, then the spawn loop's count (the original's D2). 'third' the sound request's third word, kept
   across it (the original's D3). 'kept_pointer' the pointer kept across the sound request, the last object spawned
   (the original's A4). */
void stage_obj_01::walker(uint32_t &dispatch_word, uint32_t &spawn_count, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t substate = object->substate;
	uint32_t work = dispatch_word;
	set_low_word(work, stage_obj_01_step_state_2_variant_8_table[substate / 2u]);

	cycles(48);
	switch (substate)
	{
	case WALKER_SET_OFF:
		set_off();
		break;
	case WALK:
		walk(work, spawn_count, third, kept_pointer);
		break;
	case WALKER_ANIMATE:
		work = stage_obj_01_anim_advance_ret(work, object);
		break;
	default:
		invalid_jump(stage_obj_01_step_state_2_variant_8_table_ADDRESS + (int16_t)work);
	}
	cycles(10);
	dispatch_word = obj_cull_service(work);
}

/* Walks out at 0x100; a nonzero step_index starts it on its way back instead (step WALK_BACK, turned, with
   palette 0x1D). */
void stage_obj_01::set_off(void)
{
	object->substate += 2u;
	object->vel_x = 0x100u;
	cycles((object->step_index == 0u) ? 54 : 52);
	if (object->step_index != 0u)
	{
		object->step = WALK_BACK;
		object->vel_x = 0u - object->vel_x;
		object->facing ^= 1u;
		object->palette_override = 1u;
		object->palette = 0x1Du;
		cycles(84);
	}
	cycles(16);
}

/* Walks out and back by its step and animates until the win pose; then requests sound 0x1A1, spawns three objects of
   type 0x0F 0x14 across (to the right facing left, to the left facing right) and 0x4B up, and takes its last
   animation record. 'frame_word' the step table's entry, then the frame word the animation advance leaves (the
   original's D1). 'spawn_count' low word: the spawn loop's count left, the sound request's pan on the way (the
   original's D2). 'third' the sound request's third word, kept across it (the original's D3). 'spawned_addr' the last
   object spawned, handed back (the original's A4). */
void stage_obj_01::walk(uint32_t &frame_word, uint32_t &spawn_count, uint32_t &third, uint32_t &spawned_addr)
{
	uint32_t work_pointer = spawned_addr;
	uint32_t ignored = 0, ignored_3 = 0;

	const uint16_t step = object->step;
	set_low_word(frame_word, stage_obj_01_step_state_2_variant_8_sub_2_table[step / 2u]);
	cycles(48);
	switch (step)
	{
	case WALK_OUT:
		walk_out();
		break;
	case WALK_BACK:
		walk_back();
		break;
	default:
		invalid_jump(stage_obj_01_step_state_2_variant_8_sub_2_table_ADDRESS + (int16_t)frame_word);
	}
	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun == 0u)
	{
		cycles(10);
		anim::advance(object, frame_word, ignored_3);
		spawned_addr = work_pointer;
		return;
	}

	object->substate += 2u;
	cycles(34);
	sound_req_save(frame_word, spawn_count, third, 0u, work_pointer);
	set_low_word(third, 0x50u);
	cycles(46);
	sound_req_post(0x1A1u, 0x71020u, third, work_pointer);
	cycles(18);
	sound_request_restore(frame_word, spawn_count, third, ignored, work_pointer);

	object->step = WALK_OUT;
	set_low_word(spawn_count, 2u);
	cycles(24);
	uint16_t left;
	do
	{
		bool none_free = false;
		cycles(18);
		obj8_alloc(ignored_3, work_pointer, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
			break;
		const ram_ptr<struct object> called = pointer_to(work_pointer);
		called->active = 1u;
		called->obj_type = OBJ_BOXER_STAGE_0F;
		called->plane_sel = 4u;
		called->pos_x = object->pos_x;
		called->pos_y = object->pos_y;
		uint16_t ahead = 0x14u;
		cycles((object->facing == FACING_LEFT) ? 118 : 116);
		if (object->facing != FACING_LEFT)
		{
			ahead = (uint16_t)(0u - ahead);
			cycles(4);
		}
		called->pos_x += ahead;
		called->pos_y += 0x4Bu;
		left = spawn_count - 1u;
		set_low_word(spawn_count, left);
		cycles((left != 0xFFFFu) ? 46 : 50);
	} while (left != 0xFFFFu);
	cycles(18);
	anim::install_resolved(rom_pointer(stage_obj_01_variant_8_spawn_anim_record_ADDRESS), object);
	spawned_addr = work_pointer;
}

/* Moves; at x 0x322 or more, turns back (step WALK_BACK). */
void stage_obj_01::walk_out(void)
{
	cycles(18);
	move_x();
	cycles(((uint16_t)object->pos_x < 0x322u) ? 26 : 24);
	if ((uint16_t)object->pos_x >= 0x322u)
	{
		object->step += 2u;
		object->vel_x = 0u - object->vel_x;
		object->facing ^= 1u;
		cycles(52);
	}
	cycles(16);
}

/* Moves; below x 0x2CB, turns out again (step WALK_OUT). */
void stage_obj_01::walk_back(void)
{
	cycles(18);
	move_x();
	cycles(((uint16_t)object->pos_x >= 0x2CBu) ? 26 : 24);
	if ((uint16_t)object->pos_x < 0x2CBu)
	{
		object->step = WALK_OUT;
		object->vel_x = 0u - object->vel_x;
		object->facing ^= 1u;
		cycles(52);
	}
	cycles(16);
}

/* Moves the object by its vel_x (pos_x += vel_x << 8). */
void stage_obj_01::move_x(void)
{
	AT32(object->pos_x, -2) += (uint32_t)(int16_t)object->vel_x << 8;
	cycles(80);
}

/* Variant 0x1A: plays a script of animations (by its substate); drawn while on screen. 'dispatch_word' the substate
   table's entry, then the word its handler leaves (the original's D1). */
uint32_t stage_obj_01::scripted(uint32_t dispatch_word)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, stage_obj_01_step_state_2_variant_1a_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case SCRIPT_START:
		dispatch_word = script_start(dispatch_word);
		break;
	case SCRIPT_READ:
		dispatch_word = script_read(dispatch_word);
		break;
	case SCRIPT_ANIMATE:
		dispatch_word = script_animate(dispatch_word);
		break;
	default:
		invalid_jump(stage_obj_01_step_state_2_variant_1a_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Takes a random one of four scripts (stage_obj_01_script_start_data) from its start. 'rng_taps'
   the word the random draw leaves, handed back (the original's D1). */
uint32_t stage_obj_01::script_start(uint32_t rng_taps)
{
	object->substate += 2u;
	my.script_index = 0u;
	cycles(50);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	my.script_ptr = stage_obj_01_script_start_data[(random & 0xCu) / 4u];
	cycles(54);
	return rng_taps;
}

/* Reads the script's next byte: an animation number takes that animation script (of the table at
   stage_obj_01_variant_1a_idle_anim_script) to play; a negative byte ends the script, to take another. 'script_word'
   the script's byte, its low word times four, handed back (the original's D1). */
uint32_t stage_obj_01::script_read(uint32_t script_word)
{
	object->substate += 2u;
	const uint8_t entry = mem_read8(my.script_ptr + my.script_index);
	set_low_byte(script_word, entry);
	cycles((int8_t)entry >= 0 ? 72 : 70);
	if ((int8_t)entry >= 0)
	{
		set_low_word(script_word, script_word * 2u);
		set_low_word(script_word, script_word * 2u);
		my.anim_script = PROGRAM32(stage_obj_01_variant_1a_idle_anim_script_ADDRESS + (int16_t)script_word);
		cycles(38);
	}
	else
	{
		object->substate = SCRIPT_START;
		cycles(26);
	}
	cycles(16);
	return script_word;
}

/* Takes its animation script's record. A frame of 0 drops the palette override and only animates (the same
   entry again next time); a frame below 0x100 is a palette to take, and animates; then the script steps on.
   The step adds 1 to the long that starts at script_index (the original's ADDQ.L, kept as it is). 'frame_word' the
   frame word the animation advance leaves (the original's D1). */
uint32_t stage_obj_01::script_animate(uint32_t frame_word)
{
	cycles(34);
	anim::install_resolved(rom_pointer(my.anim_script), object);
	cycles((object->anim_frame == 0u) ? 22 : 24);
	if (object->anim_frame == 0u)
	{
		object->palette_override = 0u;
		cycles(16);
		return stage_obj_01_anim_advance_ret(frame_word, object);
	}
	cycles(((uint8_t)(object->anim_frame >> 8u) != 0u) ? 22 : 24);
	if ((uint8_t)(object->anim_frame >> 8u) == 0u)
	{
		object->palette_override = 1u;
		object->palette = object->anim_frame;
		cycles(54);
		frame_word = stage_obj_01_anim_advance_ret(frame_word, object);
	}
	const uint32_t script_index_long = (((uint32_t)my.script_index << 24u) | ((uint32_t)my.script_page << 16u) | (my.script_ptr >> 16u)) + 1u;
	my.script_index = (uint8_t)(script_index_long >> 24u);
	my.script_page = (uint8_t)(script_index_long >> 16u);
	my.script_ptr = (my.script_ptr & 0xFFFFu) | ((script_index_long & 0xFFFFu) << 16u);
	object->substate = SCRIPT_READ;
	cycles(56);
	return frame_word;
}
