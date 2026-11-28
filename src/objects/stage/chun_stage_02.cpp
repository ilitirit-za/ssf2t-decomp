/**
 *    Name:        objects/stage/chun_stage_02.cpp
 *    Description: the object of type 0x02 (class 0x08): Chun-Li's stage's passers-by. Variant 0 is the spawner,
 *                 which sends a pair at random times (up to three pairs at once): a carrier (variant 1), which
 *                 walks across the stage animated, with a random sound at its animation's end, and its rider
 *                 (variant 0xFF), which the carrier places on itself
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0297AC), called by the class-0x08 object loop (count its count, which staggers the
   cull). The spawner (variant 0): its start (no pairs out), run, and free; the pair: their start, run, and
   free. 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's
   entry, then the word its handler leaves (the original's D1). 'third' the sound request's third longword, from the
   run (the original's D3). 'kept_pointer' the pointer the steps keep as scratch, handed back (the original's A4). */
void chun_stage_02::step(uint32_t loop_word, uint8_t count, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	cycles((object->variant != 0u) ? 22 : 24);
	if (object->variant != 0u)
	{
		set_low_word(dispatch_word, chun_stage_02_step_state_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case INIT:
			dispatch_word = init(dispatch_word);
			return;
		case RUN:
			run(count, dispatch_word, sound_pan, third, kept_pointer);
			return;
		case FREE:
		case FREE + 2:
			free();
			return;
		default:
			invalid_jump(chun_stage_02_step_state_table_ADDRESS + (int16_t)dispatch_word);
		}
	}

	set_low_word(dispatch_word, chun_stage_02_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		object->state += 2u;
		my.children_spawned = 0u;
		cycles(48);
		return;
	case RUN:
		spawner_run(dispatch_word, kept_pointer);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(chun_stage_02_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The spawner: sets a random wait (chun_stage_02_step_state_2_b_data, substate 2) and counts it down; at its end,
   with fewer than three pairs out and two free slots, sends a pair (spawn_pair), then waits again. 'scratch' a word
   as rng and spawn_pair leave it (the original's D1). 'carrier_addr' the second object allocated, the carrier (the
   original's A4). */
void chun_stage_02::spawner_run(uint32_t &scratch, uint32_t &carrier_addr)
{
	bool zero = false;

	cycles((object->substate != 0u) ? 22 : 24);
	if (object->substate == 0u)
	{
		object->substate += 2u;
		cycles(34);
		const uint32_t random = rng(scratch, zero);
		scenery_shared(object).timer_word_set(chun_stage_02_step_state_2_b_data[(random & 0xEu) / 2u]);
		cycles(46);
		return;
	}
	const uint16_t timer = scenery_shared(object).timer_word_count_down();
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		cycles((my.children_spawned >= 3u) ? 26 : 24);
		if (my.children_spawned < 3u)
		{
			cycles((obj8_free_count < 2u) ? 26 : 24);
			if (obj8_free_count >= 2u)
			{
				uint32_t ignored = 0;

				cycles(18);
				obj8_alloc(ignored, carrier_addr, zero);
				const uint32_t rider = carrier_addr;
				cycles(22);
				obj8_alloc(ignored, carrier_addr, zero);
				cycles(18);
				scratch = spawn_pair(scratch, pointer_to(rider), pointer_to(carrier_addr));
			}
		}
		object->substate = 0u;
		cycles(16);
	}
	cycles(16);
}

/* The spawner sends a pair (one more counted out): the carrier (type 0x02, variant 1) with its rider (type 0x02,
   variant 0xFF), both owned by the spawner; both start from the left at random (step_index 1), and take a random
   palette (chun_stage_02_spawn_pair_data). 'rng_taps' the generator's taps, its low word then the palette picked,
   handed back (the original's D1). */
uint32_t chun_stage_02::spawn_pair(uint32_t rng_taps, ram_ptr<struct object> rider, ram_ptr<struct object> carrier)
{
	uint32_t random = 0;
	bool zero = false;

	my.children_spawned++;
	carrier->active = 1u;
	carrier->obj_type = OBJ_CHUN_STAGE_02;
	carrier->variant = 1u;
	carrier->owner = address_of(object);
	carrier->chun_stage_02.parent_object = address_of(rider);
	rider->active = 1u;
	rider->obj_type = OBJ_CHUN_STAGE_02;
	rider->variant = 0xFFu;
	rider->owner = address_of(object);
	cycles(166);
	random = rng(rng_taps, zero);
	const uint16_t from_left = random & 1u;
	cycles((from_left == 0u) ? 18 : 16);
	if (from_left != 0u)
	{
		carrier->step_index = 1u;
		rider->step_index = 1u;
		cycles(32);
	}
	carrier->palette_override = 1u;
	rider->palette_override = 1u;
	cycles(50);
	random = rng(rng_taps, zero);
	set_low_word(rng_taps, chun_stage_02_spawn_pair_data[(random & 0xEu) / 2u]);
	carrier->palette = rng_taps;
	rider->palette = rng_taps;
	cycles(62);
	return rng_taps;
}

/* The pair's start: moves on to RUN on list 6 (plane 0, unk0e 0x40), facing its step_index, at y 0x40 and
   at x 0x1D0 into the screen (0x50 left of it for step_index 1), with its data (0x2991A); the carrier takes
   its animation (chun_stage_02_init_anim_record), the rider one of eight at random
   (chun_stage_02_init_anim_table). 'rng_taps' the random number generator's taps, handed back (the original's D1). */
uint32_t chun_stage_02::init(uint32_t rng_taps)
{
	object->state += 2u;
	object->list_index = 6u;
	object->plane_sel = 0u;
	object->unk0e = 0x40u;
	object->facing = object->step_index;
	object->pos_x = screen_x;
	uint16_t offset_x = 0x1D0u;
	cycles((object->step_index == 0u) ? 134 : 132);
	if (object->step_index != 0u)
	{
		offset_x = 0xFFB0u;
		cycles(8);
	}
	object->pos_x += offset_x;
	object->pos_y = 0x40;
	object->data_ptr = 0x2991Au;
	cycles((int8_t)object->variant < 0 ? 78 : 80);
	if ((int8_t)object->variant >= 0)
	{
		cycles(18);
		anim::install_resolved(rom_pointer(chun_stage_02_init_anim_record_ADDRESS), object);
		return rng_taps;
	}
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero) & 7u;
	cycles(26);
	anim::install(random, rom_pointer(chun_stage_02_init_anim_table_ADDRESS), object);
	return rng_taps;
}

/* The pair's run: the rider only goes to the cull service. The carrier is culled off screen every eighth
   frame (staggered by count), moves, places its rider and animates; at its animation's end, unless the
   round has a winner, requests the sound 0x197 at random (the bits of 0x80008 the random number picks). 'frame_word'
   the frame word the animation advance leaves, then the sound request's id (the original's D1). 'third' the sound
   request's third longword (the original's D3). */
void chun_stage_02::run(uint8_t count, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles((int8_t)object->variant < 0 ? 22 : 24);
	if ((int8_t)object->variant >= 0)
	{
		uint32_t ignored = 0, motion = 0;

		const uint8_t frame = (frame_number + count) & 7u;
		cycles((frame != 0u) ? 34 : 32);
		if (frame == 0u)
		{
			cycles(18);
			cull_offscreen(object);
		}
		cycles(18);
		object_motion(object, ignored, motion);
		cycles(18);
		place_rider();
		cycles(18);
		/* (motion as object_motion leaves it, the original's A0) */
		anim::advance(object, frame_word, motion);
		cycles((int16_t)object->anim_frame >= 0 ? 22 : 20);
		if ((int16_t)object->anim_frame < 0)
		{
			cycles((round_winner != 0u) ? 22 : 20);
			if (round_winner == 0u)
			{
				bool zero = false;

				cycles(18);
				const uint32_t random = rng(frame_word, zero);
				third = 0x80008u;
				const uint32_t bit = shl32(1u, (int)(random & 0x1Fu));
				cycles((0x80008u & bit) == 0u ? 36 : 34);
				if ((0x80008u & bit) != 0u)
				{
					frame_word = 0x1970197u;
					cycles(30);
					sound_req_player_saved((ram_ptr<struct player>)object, frame_word, sound_pan, third, kept_pointer);
				}
			}
		}
	}
	cycles(10);
	frame_word = obj_cull_service(frame_word);
}

/* The carrier places its rider (parent_object) on itself: 8 to its left (8 to its right for step_index 1)
   and 0x40 above it; the rider does nothing. */
void chun_stage_02::place_rider(void)
{
	cycles((int8_t)object->variant < 0 ? 22 : 24);
	if ((int8_t)object->variant < 0)
	{
		cycles(16);
		return;
	}
	const ram_ptr<struct object> rider = pointer_to((int16_t)my.parent_object);
	rider->pos_x = object->pos_x;
	rider->pos_x -= 8u;
	cycles((object->step_index == 0u) ? 70 : 72);
	if (object->step_index != 0u)
	{
		rider->pos_x += 0x10u;
		cycles(20);
	}
	rider->pos_y = object->pos_y;
	rider->pos_y += 0x40u;
	cycles(44);
	cycles(16);
}

/* The pair's free: the carrier counts its pair off the spawner's and sets its rider's state to free (6);
   then frees its slot. */
void chun_stage_02::free(void)
{
	cycles((int8_t)object->variant < 0 ? 22 : 24);
	if ((int8_t)object->variant >= 0)
	{
		const ram_ptr<struct object> spawner = pointer_to((int16_t)object->owner);
		spawner->chun_stage_02.children_spawned--;
		const ram_ptr<struct object> rider = pointer_to((int16_t)my.parent_object);
		rider->state = FREE + 2u;
		cycles(56);
	}
	cycles(10);
	obj8_free(address_of(object));
}
