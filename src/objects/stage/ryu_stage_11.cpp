/**
 *    Name:        objects/stage/ryu_stage_11.cpp
 *    Description: the stage object of type 0x11 on Ryu's stage: variant 0 a spawner that keeps up to 7 of the
 *                 others out; each of those appears at a random place, jitters about it, poses and drifts away
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02D96E), called by the stage objects' loop for the object `it`. Variant 0, the spawner: every
   0x1E frames, while fewer than 7 are out, on 4 draws of 16 (the bits of 0x4221) it spawns another of its type
   (variant 1, owned by it). The others run by their state: start, run, free. 'p_object' the one it spawned (the
   original's A4). 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the state
   table's entry, then the word its handler leaves (the original's D1). */
void ryu_stage_11::step(uint32_t loop_word, ram_ptr<struct object> it, uint32_t &dispatch_word, ram_ref<struct object> p_object)
{
	uint32_t work = dispatch_word;

	cycles((it->variant == 0u) ? 22 : 24);
	if (it->variant != 0u)
	{
		const uint16_t state = it->state;
		set_low_word(work, ryu_stage_11_step_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case START:
			dispatch_word = ryu_stage_11(it).start(work);
			return;
		case RUN:
			dispatch_word = ryu_stage_11(it).run(work);
			return;
		case FREE:
		case FREE_2:
			ryu_stage_11(it).free();
			dispatch_word = work;
			return;
		default:
			invalid_jump(ryu_stage_11_step_table_ADDRESS + (int16_t)work);
		}
	}

	/* the spawner: its jitter_count counts the others out */
	cycles((it->state != 0u) ? 22 : 20);
	if (it->state == 0u)
	{
		it->state += 2u;
		it->timer = 0x1Eu;
		it->ryu_stage_11.jitter_count = 0u;
		cycles(64);
		dispatch_word = work;
		return;
	}
	const uint8_t timer = it->timer;
	it->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		it->timer = 0x1Eu;
		cycles((it->ryu_stage_11.jitter_count >= 7u) ? 42 : 40);
		if (it->ryu_stage_11.jitter_count < 7u)
		{
			bool zero = false;
			cycles(18);
			const uint32_t random = rng(work, zero);
			set_low_word(work, 0x4221u);
			const uint32_t draw = shl32(1u, (int)(random & 0xFu));
			cycles((work & draw) == 0u ? 32 : 30);
			if ((work & draw) != 0u)
			{
				uint32_t ignored = 0;
				bool none_free = false;
				cycles(18);
				obj8_alloc(ignored, p_object.address, none_free);
				cycles(none_free ? 10 : 8);
				if (!none_free)
				{
					p_object->active = 1u;
					p_object->obj_type = OBJ_RYU_STAGE_11;
					p_object->variant = 1u;
					p_object->unk0e = it->unk0e;
					p_object->owner = address_of(it);
					it->ryu_stage_11.jitter_count++;
					cycles(96);
				}
			}
		}
	}
	cycles(16);
	dispatch_word = work;
}

/* Draws on plane 0 in list 6 and goes to a random one of eight places (ryu_stage_11_start_data and _pos_y),
   moved by a random step across (-8 to 7) and up (ryu_stage_11_init_random_data), which it keeps as the place
   it jitters about (its jitter_count field holds the x). Waits a random time (ryu_stage_11_init_timer),
   jitters every 0x1E frames by the offsets at 0x2F8AB4, and starts animation 0. 'rng_taps' the word the random draw
   leaves, handed back (the original's D1). */
uint32_t ryu_stage_11::start(uint32_t rng_taps)
{
	uint32_t random = 0;
	bool zero = false;

	object->state += 2u;
	object->plane_sel = 0u;
	object->list_index = 6u;
	object->unk5a = (object->unk5a & 0xFFu) | 0x100u;
	cycles(82);
	random = rng(rng_taps, zero);
	const uint32_t place = random & 0x1Cu;
	object->pos_x = ryu_stage_11_start_data[place / 2u];
	object->pos_y = ryu_stage_11_init_pos_y[place / 2u];
	cycles(70);
	random = rng(rng_taps, zero);
	object->pos_x += (random & 0xFu) - 8u;
	cycles(50);
	random = rng(rng_taps, zero);
	object->pos_y += ryu_stage_11_init_random_data[(random & 0xEu) / 2u];
	my.jitter_count = object->pos_x;
	my.saved_y = object->pos_y;
	cycles(96);
	random = rng(rng_taps, zero);
	object->timer = ryu_stage_11_init_timer[random & 3u];
	object->timer_b = 0x1Eu;
	object->data_ptr = 0x2F8AB4u;
	cycles(92);
	anim::install(0u, rom_pointer(ryu_stage_11_anim_table_ADDRESS), object);
	return rng_taps;
}

/* Runs by its substate (wait, pose, leave), then jitters, animates and draws while on screen. 'dispatch_word' the
   substate table's entry, then the word its handler leaves (the original's D1). */
uint32_t ryu_stage_11::run(uint32_t dispatch_word)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, ryu_stage_11_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case WAIT:
		dispatch_word = wait(dispatch_word);
		break;
	case POSE:
		pose();
		break;
	case LEAVE:
		leave();
		break;
	default:
		invalid_jump(ryu_stage_11_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}

	uint32_t ignored = 0;
	cycles(18);
	dispatch_word = jitter(dispatch_word);
	cycles(18);
	anim::advance(object, dispatch_word, ignored);
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Counts its timer down; then poses for a random time (ryu_stage_11_wait_data) with animation 1.
   'rng_taps' the word the random draw leaves, handed back (the original's D1). */
uint32_t ryu_stage_11::wait(uint32_t rng_taps)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return rng_taps;
	}

	bool zero = false;
	object->substate += 2u;
	cycles(34);
	const uint32_t random = rng(rng_taps, zero);
	object->timer = ryu_stage_11_wait_data[random & 7u];
	cycles(52);
	anim::install(1u, rom_pointer(ryu_stage_11_anim_table_ADDRESS), object);
	return rng_taps;
}

/* Counts its timer down; then leaves at a vel_y of 0x20 with animation 2. */
void ryu_stage_11::pose(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	object->vel_y = 0x20u;
	cycles(54);
	anim::install(2u, rom_pointer(ryu_stage_11_anim_table_ADDRESS), object);
}

/* Moves by its vel_y, keeping its y as the place it jitters about; at its animation's end, it is freed (state
   FREE). */
void ryu_stage_11::leave(void)
{
	cycles((int16_t)object->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)object->anim_frame < 0)
	{
		object->state += 2u;
		cycles(16);
	}
	AT32(object->pos_y, -2) += (uint32_t)(int16_t)object->vel_y << 8;
	my.saved_y = object->pos_y;
	cycles(100);
}

/* Every 0x1E frames, on 2 draws of 8 (the bits of 0x24), goes back to the place it keeps and moves off it by a
   random one of the sixteen (x, y) offsets at its data_ptr. 'jitter_word' the random mask, then the y step it moves
   by, handed back (the original's D1). */
uint32_t ryu_stage_11::jitter(uint32_t jitter_word)
{
	const uint8_t timer_b = object->timer_b;
	object->timer_b = timer_b - 1u;
	cycles((timer_b != 1u) ? 26 : 24);
	if (timer_b == 1u)
	{
		bool zero = false;
		object->timer_b = 0x1Eu;
		cycles(34);
		const uint32_t random = rng(jitter_word, zero);
		set_low_word(jitter_word, 0x24u);
		const uint32_t draw = shl32(1u, (int)(random & 7u));
		cycles((jitter_word & draw) == 0u ? 32 : 30);
		if ((jitter_word & draw) != 0u)
		{
			object->pos_x = my.jitter_count;
			object->pos_y = my.saved_y;
			cycles(58);
			uint32_t ignored = 0;
			const uint32_t pick = rng(ignored, zero);
			const uint32_t offset = (uint16_t)((pick & 0xFu) << 2);
			const uint32_t offsets = object->data_ptr;
			AT32(object->pos_x, -2) += (uint32_t)(int16_t)mem_read16(offsets + offset) << 8;
			jitter_word = (uint32_t)(int16_t)mem_read16(offsets + 2u + offset) << 8;
			AT32(object->pos_y, -2) += jitter_word;
			cycles(166);
		}
	}
	cycles(16);
	return jitter_word;
}

/* Counts itself off its spawner's jitter_count and frees its slot. */
void ryu_stage_11::free(void)
{
	const ram_ptr<struct object> spawner = pointer_to((int16_t)object->owner);
	spawner->ryu_stage_11.jitter_count--;
	cycles(38);
	obj8_free(address_of(object));
}
