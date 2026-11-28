/**
 *    Name:        objects/linked/linked_slots_79.cpp
 *    Description: the linked game's object of type 0x79: a slot (its variant the slot's side), run by the
 *                 scene's cue: the round's result over it, then the slot shown with its parts (types 0x81 to
 *                 0x86) and its palette cycling
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x063CE8), called by the object loop: its init, its run, and its end. 'loop_word' the object
   loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). 'byte_left' the low byte its states leave (its variant or round_winner) (the
   original's D2). 'parts_left' the parts' spawn count left (the original's D4). 'last_part' the last part spawned
   (the original's A4). */
void linked_slots_79::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &byte_left, uint32_t &parts_left, uint32_t &last_part)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, linked_slots_79_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init(dispatch_word, byte_left, parts_left, last_part);
		return;
	case RUN:
		run(dispatch_word, byte_left, parts_left, last_part);
		return;
	case FREE:
	case FREE_6:
		obj_types_77_86_free();
		return;
	default:
		invalid_jump(linked_slots_79_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Takes the scene's cue as its substate, its step 0, and runs. (Its run comes back here, by state 0, when the
   cue moves on.) 'dispatch_word' the state table's entry, then the word its handler leaves (the original's D1).
   'byte_left' the low byte its states leave (its variant or round_winner) (the original's D2). 'parts_left' the
   parts' spawn count left (the original's D4). 'last_part' the last part spawned (the original's A4). */
void linked_slots_79::init(uint32_t &dispatch_word, uint32_t &byte_left, uint32_t &parts_left, uint32_t &last_part)
{
	object->substate = scene_cue;
	object->state += 2u;
	object->step = 0u;
	cycles(52);
	run(dispatch_word, byte_left, parts_left, last_part);
}

/* Its run by the cue it took (0x063D18): cues 0 and 1 the round's result, cue 2 the slot and its parts,
   cue 3 nothing. 'dispatch_word' the cue table's entry, then the word its handler leaves (the original's D1).
   'byte_left' the low byte its states leave (its variant or round_winner) (the original's D2). 'parts_left' the
   parts' spawn count left (the original's D4). 'last_part' the last part spawned (the original's A4). */
void linked_slots_79::run(uint32_t &dispatch_word, uint32_t &byte_left, uint32_t &parts_left, uint32_t &last_part)
{
	const uint16_t cue_x2 = (uint16_t)(object->substate * 2u);

	set_low_word(dispatch_word, linked_slots_79_step_state_2_table[cue_x2 / 2u]);
	cycles(44);
	switch (cue_x2)
	{
	case 0:
	case 2:
		result(dispatch_word, byte_left);
		return;
	case 4:
		slot(dispatch_word, byte_left, parts_left, last_part);
		return;
	case 6:
		idle();
		return;
	default:
		invalid_jump(linked_slots_79_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Cues 0 and 1: from cue 2 on it starts again (state 0). Otherwise, the first time, puts it in draw list 4
   with the result of the slot's side (by round_winner's bit 0 for variant 0, bit 1 for the others): set,
   animation 0 in palette 0x1F; clear, animation 1 in palette 0x1E; and draws. 'side_word' the slot's side (the
   first time), then what the drawing hands back (the original's D1).
   'winner_byte' round_winner in its low byte the first time (the original's D2). */
void linked_slots_79::result(uint32_t &side_word, uint32_t &winner_byte)
{
	cycles((scene_cue >= 2u) ? 26 : 24);
	if (scene_cue >= 2u)
	{
		object->state = 0u;
		cycles(32);
		return;
	}

	cycles((object->step != 0u) ? 22 : 20);
	if (object->step == 0u)
	{
		object->step += 2u;
		object->plane_sel = 0xFFu;
		object->list_index = 4u;
		side_word = 0u;    /* (the slot's side, which the drawing gets) */
		cycles((object->variant == 0u) ? 78 : 76);
		if (object->variant != 0u)
		{
			side_word = 1u;
			cycles(8);
		}
		set_low_byte(winner_byte, round_winner);
		uint32_t anim_index = 1u;
		object->palette = 0x1Eu;
		const uint32_t side_bit = shl32(1u, (int)(side_word));
		cycles((round_winner & side_bit) == 0u ? 48 : 46);
		if ((round_winner & side_bit) != 0u)
		{
			anim_index = 0u;
			object->palette = 0x1Fu;
			cycles(20);
		}
		object->palette_override = 1u;
		cycles(42);
		anim::install(anim_index, rom_pointer(linked_slots_79_draw_anim_table_ADDRESS), object);
	}
	cycles(10);
	set_low_word(side_word, obj_class_dispatch(side_word));
}

/* Cue 2, by its step (0x063D92), while the scene's cue is the one it took (else it starts again, state 0):
   it shows the slot, spawns its parts, then cycles its palette or stays. 'dispatch_word' the step table's entry,
   then the word its handler leaves (the original's D1). 'byte_left' the low byte its steps leave (its variant or the
   copy's count) (the original's D2). 'parts_left' the parts' spawn count left (the original's D4). 'last_part' the
   last part spawned (the original's A4). */
void linked_slots_79::slot(uint32_t &dispatch_word, uint32_t &byte_left, uint32_t &parts_left, uint32_t &last_part)
{
	cycles((scene_cue != object->substate) ? 34 : 32);
	if (scene_cue != object->substate)
	{
		object->state = 0u;
		cycles(32);
		return;
	}

	const uint16_t step = object->step;
	set_low_word(dispatch_word, linked_slots_79_step_state_2_sub_4_table[step / 2u]);
	cycles(40);
	switch (step)
	{
	case SHOW:
		show(dispatch_word, byte_left);
		return;
	case SPAWN:
		spawn(dispatch_word, byte_left, parts_left, last_part);
		return;
	case CYCLE:
		dispatch_word = cycle(byte_left);
		return;
	case STAY:
		stay(dispatch_word, byte_left);
		return;
	default:
		invalid_jump(linked_slots_79_step_state_2_sub_4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on (SPAWN) at y 0x70, its slot number 0, its own palette. In the demo, or with its side in play
   (players_in_play's bit of its variant): slot 3 if the slot moved (slot_moved_mask's bit of twice the
   board plus its variant), else 2, as its slot number and its animation (the region's table), and draws.
   'scratch' a word as the draw queue leaves it (the original's
   D1). 'variant_byte' low byte: the object's variant (the original's D2). */
void linked_slots_79::show(uint32_t &scratch, uint32_t &variant_byte)
{
	object->step += 2u;
	object->pos_y = 0x70;
	my.slot = 0u;
	object->palette_override = 0u;
	const uint8_t variant = object->variant;

	const auto show_slot = [&] {
		uint32_t slot = 3u;
		const uint8_t moved_bit = shl32(1u, (int)((link_board_id * 2u + variant) & 7u));
		cycles((slot_moved_mask & moved_bit) != 0u ? 46 : 44);
		if ((slot_moved_mask & moved_bit) == 0u)
		{
			slot = 2u;
			cycles(4);
		}
		my.slot = slot;
		const uint32_t anim_table = PROGRAM32(linked_slots_79_show_anim_table_ADDRESS + (int16_t)(region * 2u));
		cycles(64);
		anim::install(slot, rom_pointer(anim_table), object);
		cycles(10);
		scratch = obj_class_dispatch(scratch);
	};

	cycles((demo_input_mode != 0u) ? 98 : 96);
	if (demo_input_mode != 0u)
		show_slot();
	else
	{
		const uint8_t side_bit = shl32(1u, (int)(variant & 7u));
		cycles((players_in_play & side_bit) == 0u ? 22 : 20);
		if ((players_in_play & side_bit) == 0u)
			cycles(16);
		else
			show_slot();
	}
	set_low_byte(variant_byte, variant);
}

/* Once game_timer_b's high byte is 7 or less (until then it stays): counts its slot number down by 2; at 2
   it draws and stays (STAY). Otherwise it spawns its parts where it is, with frame_number as their trigger
   frame: in the demo, or with its pair's bit set (slot_pair_bits_out of the board, its variant's bit), the
   three of types 0x84 to 0x86; then, in the demo or with its side in play, the three of types 0x81 to 0x83,
   and moves on (CYCLE) facing right if its slot goes further on (slot_permutation), palette 0x11 for a
   non-zero variant, in draw list 4 0x20 higher, with its animation, undrawn this frame. Out of play it
   stays (STAY). 'kept_word' the word handed back: the next part
   type or the drawing's (the original's D1). 'variant_byte' its variant in the low byte (the original's D2).
   'parts_left' the parts' spawn count left (the original's D4). 'last_part' the last part spawned (the original's
   A4). */
void linked_slots_79::spawn(uint32_t &kept_word, uint32_t &variant_byte, uint32_t &parts_left, uint32_t &last_part)
{
	cycles(((uint8_t)(game_timer_b >> 8u) > 7u) ? 26 : 28);
	if ((uint8_t)(game_timer_b >> 8u) > 7u)
	{
		stay(kept_word, variant_byte);
		return;
	}

	uint32_t part_type = kept_word;
	const uint8_t slot = my.slot;
	my.slot = slot - 2u;
	cycles((slot == 2u) ? 26 : 28);
	if (slot == 2u)
	{
		cycles(18);
		part_type = obj_class_dispatch(part_type);
		object->step = STAY;
		cycles(32);
		set_low_word(kept_word, part_type);
		return;
	}

	const uint8_t trigger_frame = frame_number;
	const uint16_t board = link_board_id;
	const uint32_t variant = object->variant;
	uint32_t ignored = 0;

	/* Spawns three parts from the type first_type on (fewer if the pool runs out). */
	const auto spawn_parts = [&](uint8_t first_type) {
		parts_left = 2u;
		set_low_byte(part_type, first_type);
		cycles(20);
		uint16_t left = 0;
		do
		{
			cycles(18);
			bool none_free = false;
			obj8_alloc(ignored, last_part, none_free);
			cycles(none_free ? 10 : 8);
			if (none_free)
				break;
			const ram_ptr<struct object> part = pointer_to(last_part);
			part->active = 1u;
			part->obj_type = part_type;
			part->pos_x = object->pos_x;
			part->pos_y = object->pos_y;
			part->linked_slots_79.slot_value = trigger_frame;
			part->variant = object->variant;
			set_low_byte(part_type, part_type + 1u);
			left = parts_left - 1u;
			parts_left = left;
			cycles((left != 0xFFFFu) ? 114 : 118);
		} while (left != 0xFFFFu);
	};

	cycles((demo_input_mode != 0u) ? 70 : 68);
	if (demo_input_mode != 0u)
		spawn_parts(OBJ_LINKED_OBJ_84);
	else
	{
		const uint8_t pair_bits = RAM8(slot_pair_bits_out_ADDRESS + board);
		const uint8_t side_bit = shl32(1u, (int)(variant & 7u));
		cycles((pair_bits & side_bit) == 0u ? 24 : 22);
		if ((pair_bits & side_bit) != 0u)
			spawn_parts(OBJ_LINKED_OBJ_84);
	}

	cycles((demo_input_mode != 0u) ? 22 : 20);
	if (demo_input_mode == 0u)
	{
		const uint8_t side_bit = shl32(1u, (int)(variant & 7u));
		cycles((players_in_play & side_bit) == 0u ? 22 : 24);
		if ((players_in_play & side_bit) == 0u)
		{
			object->step = STAY;
			cycles(32);
			set_low_word(kept_word, part_type);
			set_low_byte(variant_byte, variant);
			return;
		}
	}
	spawn_parts(OBJ_LINKED_OBJ_81);

	object->step += 2u;
	const uint16_t own_slot = (uint8_t)((uint8_t)(board * 2u) + variant);
	const uint8_t goes_to = slot_permutation(own_slot);
	cycles((goes_to <= own_slot) ? 56 : 54);
	if (own_slot < goes_to)
	{
		object->facing = FACING_RIGHT;
		cycles(16);
	}
	object->timer = 0u;
	cycles((object->variant == 0u) ? 38 : 36);
	if (object->variant != 0u)
	{
		object->palette_override = 1u;
		object->palette = 0x11u;
		cycles(32);
	}
	object->list_index = 4u;
	object->pos_y -= 0x20u;
	cycles(54);
	anim::install_resolved(rom_pointer(linked_slots_79_spawn_anim_record_ADDRESS), object);
	set_low_word(kept_word, part_type);
	set_low_byte(variant_byte, variant);
}

/* Steps its palette (by its variant: linked_objects::palette_cycle), and draws. 'scratch' a word as the palette cycle and draw queue leave it (the original's
   D1). 'count_left' low word: the palette loop's count (the original's D2). */
uint32_t linked_slots_79::cycle(uint32_t &count_left)
{
	uint32_t scratch = 0;
	const uint16_t count = palette_cycle(object->variant, scratch);
	cycles(10);
	scratch = obj_class_dispatch(scratch);
	set_low_word(count_left, count);
	return scratch;
}

/* Draws it in the demo or with its side in play. 'scratch' a word as the draw queue leaves it (the original's D1).
   'variant_byte' low byte: the object's variant, outside the demo (the original's D2). */
void linked_slots_79::stay(uint32_t &scratch, uint32_t &variant_byte)
{
	cycles((demo_input_mode != 0u) ? 22 : 20);
	if (demo_input_mode == 0u)
	{
		set_low_byte(variant_byte, object->variant);
		const uint8_t side_bit = shl32(1u, (int)(object->variant & 7u));
		cycles((players_in_play & side_bit) == 0u ? 34 : 36);
		if ((players_in_play & side_bit) == 0u)
		{
			cycles(16);
			return;
		}
	}
	cycles(10);
	set_low_word(scratch, obj_class_dispatch(scratch));
}

/* Cue 3: nothing but its time. */
void linked_slots_79::idle(void)
{
	cycles(16);
}
