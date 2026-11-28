/**
 *    Name:        objects/effects/cpu_entrance_9a.cpp
 *    Description: the objects of type 0x9A, the pair the computer's Akuma's entrance spawns
 *                 (akuma_cpu_entrance_spawn_pair): variant 0, owned by him, takes the screen over at
 *                 the round's intro, flashes sparks about him and gives the screen back; the other
 *                 variant shows a picture at his place for 0xBE frames
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Frees the object's slot (both variants' last state). */
void cpu_entrance_9a::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* The state handler (0x06DE56), called by the class-0x08 object loop: variant 0's states by the table
   at 0x06DE6A, the other variant's by the table at 0x06E0BC. 'unused' unused word (the original's D0). 'jump_offset'
   step's jump-table offset handed on (the original's D1). 'third' sound request's third word (the original's D3). */
void cpu_entrance_9a::step(uint32_t unused, uint32_t &jump_offset, uint32_t &anim_facing, uint32_t &third, uint32_t &anim_loader)
{
	const uint16_t state = object->state;

	cycles((object->variant != 0u) ? 22 : 24);
	if (object->variant != 0u)
	{
		set_low_word(jump_offset, cpu_entrance_9a_step_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case PICTURE_FREE:
			free();
			return;
		case PICTURE_INIT:
			init();
			return;
		case PICTURE_WAIT:
			jump_offset = wait(jump_offset);
			return;
		default:
			invalid_jump(cpu_entrance_9a_step_table_ADDRESS + (int16_t)jump_offset);
		}
	}
	set_low_word(jump_offset, cpu_entrance_9a_step_data[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_TOO:
		free();
		return;
	case TAKEOVER:
		takeover(jump_offset, anim_facing, anim_loader);
		return;
	case SPARKS:
		sparks(jump_offset, anim_facing, third, anim_loader);
		return;
	default:
		invalid_jump(cpu_entrance_9a_step_data_ADDRESS + (int16_t)jump_offset);
	}
}

/* Variant 0's TAKEOVER, by the substate (its place, then the wait for the round's intro), and its culling
   either way. 'jump_offset' step's jump-table offset, then the cull's word handed back (the original's D1). */
void cpu_entrance_9a::takeover(uint32_t &jump_offset, uint32_t &anim_facing, uint32_t &anim_loader)
{
	const uint8_t substate = object->substate;
	uint32_t offset = jump_offset;
	set_low_word(offset, cpu_entrance_9a_takeover_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case PLACE:
		place(offset, anim_facing, anim_loader);
		break;
	case AWAIT_ROUND_INTRO:
		offset = await_round_intro(offset);
		break;
	default:
		invalid_jump(cpu_entrance_9a_takeover_table_ADDRESS + (int16_t)offset);
	}
	cycles(10);
	jump_offset = obj_cull_service(offset);
}

/* Takes its owner's place and facing, palette 0x1A (0x1B when his opponent is the Dictator with his
   colour clear), and its animation (set_animation_a 2, 8). 'anim_group' the animation's group, handed back
   (the original's D1). 'anim_facing' the facing byte the animation's prologue leaves (the original's D2).
   'anim_loader' the animation loader table's address (the original's A4). */
void cpu_entrance_9a::place(uint32_t &anim_group, uint32_t &anim_facing, uint32_t &anim_loader)
{
	object->substate += 2u;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	object->pos_x = owner->pos_x;
	object->pos_y = owner->pos_y;
	object->facing = owner->facing;
	const ram_ptr<struct player> opponent = pointer_to((int16_t)owner->opponent);
	object->palette_override = 1u;
	object->palette = 0x1Au;
	cycles((opponent->character != CHAR_DICTATOR) ? 158 : 156);
	if (opponent->character == CHAR_DICTATOR)
	{
		cycles((opponent->colour != 0u) ? 22 : 20);
		if (opponent->colour == 0u)
		{
			object->palette = 0x1Bu;
			cycles(16);
		}
	}
	anim_group = 0u;
	cycles(26);
	set_animation_a(2u, 8u, address_of(object), anim_group, anim_facing, anim_loader);
}

/* Animates until the round's intro reaches phase 2; then moves on to SPARKS (the intro to phase 3) and
   takes the screen over: the effects and the camera held, the video layer mode 0 (its own kept), layer
   3's camera, the layer control, the object priorities and the put bank kept and set for itself, and the
   graphics register 0x900C02's low 12 bits set; clear_tail hands back 'frame_slot'. 'frame_slot' frame slot word handed to the
   advance (the original's D1). */
uint32_t cpu_entrance_9a::await_round_intro(uint32_t frame_slot)
{
	cycles((round_intro_phase != 2u) ? 26 : 24);
	if (round_intro_phase != 2u)
	{
		uint32_t ignored = 0;
		cycles(10);
		anim::advance(object, frame_slot, ignored);
		return frame_slot;
	}
	object->state += 2u;
	object->substate = 0u;
	round_intro_phase = 3u;
	takeover_effects_hold = 1u;
	takeover_camera_hold = 1u;
	my.saved_layer_mode = video_layer_mode;
	video_layer_mode = 0u;
	saved9a_layer_b_plane_x = layer3_cam_x;
	saved9a_layer_b_plane_y = layer3_cam_y;
	saved9a_layer_ctrl = cps_layer_ctrl;
	saved9a_obj_pri = obj_pri;
	saved9a_put_bank = put_bank;
	layer3_cam_x = 0u;
	layer3_cam_y = 0x500u;
	cps_layer_ctrl = 0xE4Eu;
	obj_pri = 0x6540u;
	put_bank = 0x4000u;
	io_write16(GFX_RAM_900C02, io_read16(GFX_RAM_900C02) | 0xFFFu);
	cycles(354);
	return clear_tail();
}

/* Variant 0's SPARKS, by the substate: a random wait, a spark, and the hold after the last. 'jump_offset' step's
   jump-table offset handed on (the original's D1). 'anim_facing' word the spark's sound request keeps (the
   original's D2). 'third' sound request's third word (the original's D3). 'spark_slot' new spark slot pointer (the
   original's A4). */
void cpu_entrance_9a::sparks(uint32_t &jump_offset, uint32_t &anim_facing, uint32_t &third, uint32_t &spark_slot)
{
	const uint8_t substate = object->substate;

	set_low_word(jump_offset, cpu_entrance_9a_step_state_2_b_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_DELAY:
		jump_offset = set_delay(jump_offset);
		return;
	case SPARK:
		spark(jump_offset, anim_facing, third, spark_slot);
		return;
	case HOLD:
		hold();
		return;
	default:
		invalid_jump(cpu_entrance_9a_step_state_2_b_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Picks a random wait before the next spark (0x06DF7A). 'rng_taps' random call's taps word handed back (the
   original's D1). */
uint32_t cpu_entrance_9a::set_delay(uint32_t rng_taps)
{
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	const uint32_t random = rng(rng_taps, zero);
	object->timer_b = cpu_entrance_9a_set_delay_data[random & 7u];
	cycles(46);
	return rng_taps;
}

/* Once its wait is out, counts the spark (object->timer): at 7 it holds (HOLD, 0x78 frames); otherwise it
   picks a new wait and spawns a spark (a hit effect, type 0x20 variant 2) at a random jog from its
   owner's place, with its sound (0x4B, 0x10B for player 2's side, panned by his facing). 'rng_taps' random
   taps for the jitter, kept around the sound request (the original's D1). 'kept_word' word the sound request
   keeps (the original's D2). 'third' sound request's third word, kept around the request (the original's D3).
   'p_spark' the spark, as the sound request leaves it (the original's A4). */
void cpu_entrance_9a::spark(uint32_t &rng_taps, uint32_t &kept_word, uint32_t &third, ram_ref<struct object> p_spark)
{
	ram_ptr<struct object> spark = p_spark;

	const uint8_t delay = object->timer_b;
	object->timer_b = delay - 1u;
	cycles((delay != 1u) ? 26 : 24);
	if (delay != 1u)
	{
		cycles(16);
		return;
	}
	object->timer++;
	cycles((object->timer != 7u) ? 42 : 40);
	if (object->timer == 7u)
	{
		object->substate += 2u;
		object->timer = 0x78u;
		cycles(48);
		return;
	}
	object->substate = SET_DELAY;
	cycles(34);
	uint32_t ignored = 0;
	bool none_free = false;
	obj8_alloc(ignored, spark.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		cycles(16);
		p_spark = spark;
		return;
	}
	spark->active = 1u;
	spark->obj_type = OBJ_HIT_EFFECT_20;
	spark->variant = 2u;
	spark->spawn_param = 1u;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	spark->pos_x = owner->pos_x;
	spark->pos_y = owner->pos_y;
	cycles(134);
	rng_taps = cpu_entrance_9a(spark).random_jitter(rng_taps);
	cycles(18);
	sound_req_save(rng_taps, kept_word, third, 0u, address_of(spark));
	uint16_t sound_id = 0x4Bu;
	cycles((owner->index == PLAYER_1) ? 30 : 28);
	if (owner->index != PLAYER_1)
	{
		sound_id = 0x10Bu;
		cycles(8);
	}
	uint32_t sound_pan = 0x41020u;
	cycles((owner->facing == FACING_LEFT) ? 34 : 32);
	if (owner->facing != FACING_LEFT)
	{
		sound_pan = 0x31020u;
		cycles(12);
	}
	set_low_word(third, 0x1E0u);
	cycles(26);
	sound_req_post(sound_id, sound_pan, third, address_of(spark));
	cycles(10);
	p_spark = spark;
	uint32_t ignored_2 = 0;
	sound_request_restore(rng_taps, kept_word, third, ignored_2, p_spark.address);
}

/* Holds for its frames, then gives the screen back as await_round_intro kept it (the round's intro to
   phase 4) and moves on (state FREE). */
void cpu_entrance_9a::hold(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = 0u;
	round_intro_phase = 4u;
	layer3_cam_x = saved9a_layer_b_plane_x;
	layer3_cam_y = saved9a_layer_b_plane_y;
	cps_layer_ctrl = saved9a_layer_ctrl;
	obj_pri = saved9a_obj_pri;
	put_bank = saved9a_put_bank;
	takeover_camera_hold = 0u;
	video_layer_mode = my.saved_layer_mode;
	takeover_effects_hold = 0u;
	cycles(216);
}

/* Moves the object (the spark) by a random x and y (tables 0x06E070, 0x06E090). 'rng_taps' random call's taps word,
   then the jitter handed back (the original's D1). */
uint32_t cpu_entrance_9a::random_jitter(uint32_t rng_taps)
{
	bool zero = false;

	cycles(18);
	uint32_t random = rng(rng_taps, zero);
	set_low_word(rng_taps, cpu_entrance_9a_random_jitter_data[(random & 0x1Eu) / 2u]);
	object->pos_x += rng_taps;
	cycles(56);
	random = rng(rng_taps, zero);
	set_low_word(rng_taps, cpu_entrance_9a_random_jitter_data_2[(random & 0x1Eu) / 2u]);
	object->pos_y += rng_taps;
	cycles(54);
	return rng_taps;
}

/* The picture: 0xBE frames, draw list 6, its animation (0x0B982A, by the word at 0x0B987A). */
void cpu_entrance_9a::init(void)
{
	object->state += 2u;
	object->timer = 0xBEu;
	object->list_index = 6u;
	cycles(104);
	const uint32_t anim_record = cpu_entrance_9a_init_anim_record_ADDRESS + (int16_t)cpu_entrance_9a_init_data;
	anim::install_resolved(rom_pointer(anim_record), object);
}

/* Shows the picture for its frames, then moves on (state PICTURE_FREE). 'jump_offset' jump offset word handed to the
   cull service (the original's D1). */
uint32_t cpu_entrance_9a::wait(uint32_t jump_offset)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(10);
		return obj_cull_service(jump_offset);
	}
	object->state += 2u;
	cycles(32);
	return jump_offset;
}
