/**
 *    Name:        objects/stage/stage_obj_55.cpp
 *    Description: the stage object of type 0x55 (its running state is obj8_type85_frame's, by variant): watchers
 *                 that turn about at random and call out once seen (variants 0x1A and 0x1C), one that animates
 *                 with a sound from the win pose on (variant 6), and a palette animation (variant 0xE)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05561A), called by the stage objects' loop: start, run by variant (obj8_type85_frame),
   free. 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's
   entry, then the word its handler leaves (the original's D1). 'fill_count' the loop's blit count, handed on to the
   variants (the original's D2). 'tile_columns' the loop's tile columns or sound third word, handed on to the
   variants (the original's D3). 'kept_pointer' the loop's pointer scratch (the sound ring), handed on to the
   variants (the original's A4). */
void stage_obj_55::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_obj_55_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case START:
		start();
		return;
	case RUN:
		obj8_type85_frame(state, object, dispatch_word, fill_count, tile_columns, kept_pointer);
		return;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(stage_obj_55_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Starts its variant's animation; variant 3 holds its flash once more (hold_timer 1). */
void stage_obj_55::start(void)
{
	object->state += 2u;
	cycles((object->variant != 3u) ? 42 : 40);
	if (object->variant == 3u)
	{
		my.hold_timer = 1u;
		cycles(16);
	}
	cycles(30);
	anim::install(object->variant, rom_pointer(stage_obj_55_init_anim_table_ADDRESS), object);
}

/* Variant 0x1A, a watcher (entry 0x1A of obj8_type85_frame's table at 0x055660): runs by its substate (the
   table at 0x0556C6), then calls out if seen. state is not read. 'sound_id' the call-out's sound id, or the
   drawing's word, handed back (the original's D1). 'third' the sound request's third word (random_shown's mask on
   the way) (the original's D3). */
void stage_obj_55::type85_variant_1a_step(uint32_t state, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t substate = object->substate;
	uint32_t dispatch_word = sound_id;
	set_low_word(dispatch_word, obj8_type85_frame_variant_1a_table[substate / 2u]);

	cycles(48);
	switch (substate)
	{
	case TURN:
		turn(dispatch_word, third, stage_obj_55_obj8_type85_frame_variant_1a_start_anim_table_ADDRESS, FACING_RIGHT);
		break;
	case RANDOM_ANIM:
		dispatch_word = obj8_type85_random_anim(dispatch_word);
		break;
	case ANIMATE:
		dispatch_word = obj8_type85_frame_variant_1a_animate(dispatch_word);
		break;
	case SLIDE:
		dispatch_word = obj8_type85_slide(dispatch_word);
		break;
	default:
		invalid_jump(obj8_type85_frame_variant_1a_table_ADDRESS + (int16_t)dispatch_word);
	}
	sound_id = call_out_if_seen(dispatch_word, sound_pan, third, kept_pointer);
}

/* Variant 0x1C, a watcher facing the other way at the win pose (entry 0x1C of obj8_type85_frame's table): as
   variant 0x1A, by the table at 0x05581E. state is not read. 'sound_id' the call-out's sound id, or the drawing's
   word, handed back (the original's D1). 'third' the sound request's third word (random_shown's mask on the way)
   (the original's D3). */
void stage_obj_55::type85_variant_1c_step(uint32_t state, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t substate = object->substate;
	uint32_t dispatch_word = sound_id;
	set_low_word(dispatch_word, obj8_type85_frame_variant_1c_table[substate / 2u]);

	cycles(48);
	switch (substate)
	{
	case TURN:
		turn(dispatch_word, third, stage_obj_55_obj8_type85_frame_variant_1c_start_anim_table_ADDRESS, FACING_LEFT);
		break;
	case RANDOM_ANIM:
		dispatch_word = obj8_type85_random_anim_b(dispatch_word);
		break;
	case ANIMATE:
		dispatch_word = obj8_type85_frame_variant_1a_animate(dispatch_word);
		break;
	case SLIDE:
		dispatch_word = obj8_type85_slide(dispatch_word);
		break;
	default:
		invalid_jump(obj8_type85_frame_variant_1c_table_ADDRESS + (int16_t)dispatch_word);
	}
	sound_id = call_out_if_seen(dispatch_word, sound_pan, third, kept_pointer);
}

/* The two watchers' common end (the same code at two places): drawn while on screen; on screen and marked shown, it
   calls out once, sound 0x19A from the object once the win pose has begun, else 0x1A6 (sound_req_player_saved, with
   the object as the player). Hands back the sound id requested, or the drawing's word (the original's D1).
   'kept_word' the substate's word, then what the drawing leaves (the original's D1). */
uint32_t stage_obj_55::call_out_if_seen(uint32_t kept_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles(18);
	kept_word = obj_cull_service(kept_word);
	cycles((object->onscreen == 0u) ? 22 : 20);
	if (object->onscreen != 0u)
	{
		cycles((my.shown == 0u) ? 22 : 20);
		if (my.shown != 0u)
		{
			my.shown = 0u;
			cycles((win_pose_begun != 0u) ? 38 : 36);
			if (win_pose_begun != 0u)
			{
				cycles(22);
				uint32_t sound_id = 0x19A019Au;
				sound_req_object_panned(address_of(object), sound_id, sound_pan, third, kept_pointer);
				return sound_id;
			}
			cycles(22);
			uint32_t sound_id = 0x1A601A6u;
			sound_req_player_saved((ram_ptr<struct player>)object, sound_id, sound_pan, third, kept_pointer);
			return sound_id;
		}
	}
	cycles(16);
	return kept_word;
}

/* A watcher's first substate (the two variants' the same code at two places, but for the animation table and the
   facing). Until the win pose: turns about on a random draw, and when its timer word runs out, moves on with
   animation 0 or, on a random draw, animation 1 (and on another draw it is marked shown, random_shown). At the win
   pose: faces `win_facing`, is marked shown and takes animation 2 (substate ANIMATE). 'rng_taps' low word: the random
   taps rng leaves, handed back (the original's D1). 'show_mask' the mask random_shown leaves (the original's D3). */
void stage_obj_55::turn(uint32_t &rng_taps, uint32_t &show_mask, uint32_t anim_table, uint8_t win_facing)
{
	const uint16_t kept_low = (uint16_t)rng_taps;
	uint32_t taps_word = 0;
	bool zero = false;

	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun == 0u)
	{
		cycles(18);
		rng(taps_word, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			object->facing ^= 1u;
			cycles(20);
		}
		const uint16_t timer = ((uint32_t)object->timer << 8u) | object->timer_b;
		const uint32_t timer_left = timer - 1u;
		object->timer = (uint8_t)(timer_left >> 8u);
		object->timer_b = (uint8_t)timer_left;
		cycles((int16_t)timer >= 1 ? 26 : 24);
		if ((int16_t)timer < 1)
		{
			object->substate += 2u;
			cycles(34);
			const uint32_t random = rng(taps_word, zero);
			uint32_t anim_index = random & 1u;
			cycles((anim_index == 0u) ? 18 : 16);
			if (anim_index != 0u)
			{
				cycles(18);
				random_shown(anim_index, taps_word, show_mask);
			}
			cycles(18);
			anim::install(anim_index, rom_pointer(anim_table), object);
			set_low_word(rng_taps, taps_word);
			return;
		}
		cycles(16);
		set_low_word(rng_taps, taps_word);
		return;
	}
	object->substate = ANIMATE;
	my.shown = 1u;
	object->facing = win_facing;
	cycles(70);
	anim::install(2u, rom_pointer(anim_table), object);
	set_low_word(rng_taps, kept_low);
}

/* Marks the watcher shown on 24 draws of 32 (the bits of 0xFF4B3BDF). 'result' always 1 (the original's D0).
   'rng_taps' low word: the random taps, as rng leaves them (the original's D1). 'show_mask' the mask 0xFF4B3BDF (the
   original's D3). */
void stage_obj_55::random_shown(uint32_t &result, uint32_t &rng_taps, uint32_t &show_mask)
{
	rng_taps = 0;
	bool zero = false;

	cycles(22);
	const uint32_t random = rng(rng_taps, zero);
	show_mask = 0xFF4B3BDFu;
	const uint32_t draw = shl32(1u, (int)(random & 0x1Fu));
	cycles((0xFF4B3BDFu & draw) == 0u ? 36 : 34);
	if ((0xFF4B3BDFu & draw) != 0u)
	{
		my.shown = 1u;
		cycles(16);
	}
	result = 1u;
	cycles(20);
}

/* Variant 6 (entry 6 of obj8_type85_frame's table): from the win pose on, animates, and flashes for 0xB4
   frames with sound 0x19D (requested from the object, saved and restored around it); once more if its
   hold_timer has one left. Drawn while on screen. 'kept_word' the word the drawing leaves, handed back (the
   original's D1). 'third' the sound request's third word (the original's D3). 'kept_pointer' the sound request's
   kept value (the original's A4). */
void stage_obj_55::type85_animate_with_sound(uint32_t &kept_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t frame_word = kept_word;

	/* (the flash's start, twice in the original: 'kept_word' obj_cull_service's on what the restore leaves) */
	const auto flash = [&] {
		uint32_t restored_word = 0, ignored = 0;
		object->substate = 2u;
		my.flash_timer = 0xB4u;
		cycles(50);
		sound_req_save(frame_word, sound_pan, third, 0u, kept_pointer);
		set_low_word(third, 0x60u);
		cycles(46);
		sound_req_post(0x19Du, 0x71020u, third, kept_pointer);
		cycles(18);
		sound_request_restore(restored_word, sound_pan, third, ignored, kept_pointer);
		cycles(10);
		kept_word = obj_cull_service(restored_word);
	};

	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun == 0u)
	{
		cycles(10);
		kept_word = obj_cull_service(frame_word);
		return;
	}
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_word, ignored);
	cycles((object->substate == 0u) ? 22 : 20);
	if (object->substate == 0u)
	{
		flash();
		return;
	}
	const uint8_t flash_timer = my.flash_timer;
	my.flash_timer = flash_timer - 1u;
	cycles((flash_timer != 1u) ? 26 : 24);
	if (flash_timer != 1u)
	{
		cycles(10);
		kept_word = obj_cull_service(frame_word);
		return;
	}
	cycles((my.hold_timer == 0u) ? 22 : 20);
	if (my.hold_timer == 0u)
	{
		cycles(10);
		kept_word = obj_cull_service(frame_word);
		return;
	}
	my.hold_timer--;
	cycles(16);
	flash();
}

/* Variant 0xE's start (entry 0 of obj8_type85_frame_variant_e's table at 0x0559DA): its palette animation from
   the first of its colour rows (0x2EB200), its first step 6 frames on. 'rng_taps' the random taps, handed back (the
   original's D1). */
uint32_t stage_obj_55::obj8_type85_frame_variant_e_start(uint32_t rng_taps)
{
	object->substate += 2u;
	my.frame_timer = 6u;
	my.tiles_ptr = 0x2EB200u;
	cycles(60);
	return type85_variant_e_random(rng_taps);
}

/* Variant 0xE's run (entry 2 of obj8_type85_frame_variant_e's table): when its frame timer runs out, waits a
   random time again (obj8_type85_frame_variant_e_sub_2_data), steps 0x20 bytes on through its colours
   (0x2EB200 to 0x2EB400, round) and copies 0x100 of them from there into the palette at 0x900A00, each
   keeping its brightness bits. 'rng_taps' the random taps, handed back (the original's D1). */
uint32_t stage_obj_55::type85_variant_e_random(uint32_t rng_taps)
{
	const uint16_t frame_timer = my.frame_timer;
	my.frame_timer = frame_timer - 1u;
	cycles((int16_t)frame_timer > 1 ? 26 : 28);
	if ((int16_t)frame_timer > 1)
	{
		cycles(16);
		return rng_taps;
	}

	bool zero = false;
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	my.frame_timer = obj8_type85_frame_variant_e_sub_2_data[(random & 0xEu) / 2u];
	uint32_t colours = my.tiles_ptr + 0x20u;
	cycles((int32_t)colours < 0x2EB400 ? 78 : 76);
	if ((int32_t)colours >= 0x2EB400)
	{
		colours = 0x2EB200u;
		cycles(12);
	}
	my.tiles_ptr = colours;

	uint32_t palette = 0x900A00u;
	uint16_t left = 0xFFu;
	cycles(36);
	do
	{
		const uint16_t colour = (io_read16(palette) & ~0xFFFu) | mem_read16(colours);
		io_write16(palette, colour);
		palette += 2u;
		colours += 2u;
		cycles((int32_t)colours < 0x2EB400 ? 56 : 54);
		if ((int32_t)colours >= 0x2EB400)
		{
			colours = 0x2EB200u;
			cycles(12);
		}
		left = left - 1u;
		cycles((left != 0xFFFFu) ? 10 : 14);
	} while (left != 0xFFFFu);
	cycles(16);
	return rng_taps;
}
