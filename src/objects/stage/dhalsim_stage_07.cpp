/**
 *    Name:        objects/stage/dhalsim_stage_07.cpp
 *    Description: the object of type 0x07 (class 0x08): Dhalsim's stage's four performers (variants 1 to 4)
 *                 and their leader (variant 0), which spawns them and sends one at random times to perform
 *                 (an animation with its sounds), and at the win pose, once none performs, sends them all to
 *                 their win animation
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02AC8A), called by the class-0x08 object loop. A performer: its start, run, and free;
   the leader: the performers' spawn, its lead, the win pose, and free. 'loop_word' the object loop's cleared word,
   unused (the original's D0). 'dispatch_word' the state table's entry, then the word its handler leaves (the
   original's D1). */
void dhalsim_stage_07::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &performer_addr)
{
	const uint16_t state = object->state;

	cycles((object->variant != 0u) ? 22 : 24);
	if (object->variant != 0u)
	{
		set_low_word(dispatch_word, dhalsim_stage_07_step_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case INIT:
			init();
			return;
		case RUN:
			run(dispatch_word, count, tile_columns, tile_rows, performer_addr);
			return;
		case FREE:
		case FREE + 2:
			obj8_free_tail();
			return;
		default:
			invalid_jump(dhalsim_stage_07_step_table_ADDRESS + (int16_t)dispatch_word);
		}
	}

	set_low_word(dispatch_word, dhalsim_stage_07_step_data[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		spawn_performers(count, performer_addr);
		return;
	case RUN:
		dispatch_word = lead(dispatch_word);
		return;
	case WIN_POSE:
		win_pose(dispatch_word, count);
		return;
	case LEADER_FREE:
		obj8_free_tail();
		return;
	default:
		invalid_jump(dhalsim_stage_07_step_data_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The leader moves on to RUN and spawns its four performers (type 0x07, list 2, variants 4 down to 1), keeping their
   addresses at +0x80 of its record (performer); it stops when no slot is free. 'p_count' low word: the loop's count
   as the original leaves it (the original's D2). 'performer_addr' the last performer allocated (the original's A4).
   */
void dhalsim_stage_07::spawn_performers(uint32_t &p_count, uint32_t &performer_addr)
{
	uint32_t slot = address_of(object) + 0x80u;
	uint16_t count = 3u;

	object->state += 2u;
	cycles(32);
	do
	{
		uint32_t ignored = 0;
		bool zero = false;

		cycles(18);
		obj8_alloc(ignored, performer_addr, zero);
		cycles(zero ? 10 : 8);
		if (zero)
			break;
		const ram_ptr<struct object> performer = pointer_to(performer_addr);
		performer->active = 1u;
		performer->obj_type = OBJ_DHALSIM_STAGE_07;
		performer->variant = (uint8_t)count;
		performer->variant++;
		mem_write16(slot, address_of(performer));
		performer->list_index = 2u;
		count--;
		slot += 2u;
		cycles((count != 0xFFFFu) ? 94 : 98);
	} while (count != 0xFFFFu);
	cycles(16);
	set_low_word(p_count, count);
}

/* The leader's performer number `number` (0 to 3): their addresses are the words at +0x80 of its record. */
ram_ptr<struct object> dhalsim_stage_07::performer(uint32_t number)
{
	return pointer_to((int16_t)mem_read16(address_of(object) + 0x80u + number * 2u));
}

/* The leader's RUN by its substate (a random wait set, then counted down); at the win pose it moves on to
   WIN_POSE. 'dispatch_word' the substate table's entry, then the word its handler leaves (the original's D1). */
uint32_t dhalsim_stage_07::lead(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, dhalsim_stage_07_step_state_2_b_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case SET_WAIT:
		dispatch_word = set_wait(dispatch_word);
		break;
	case WAIT:
		dispatch_word = wait(dispatch_word);
		break;
	default:
		invalid_jump(dhalsim_stage_07_step_state_2_b_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun != 0u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	cycles(16);
	return dispatch_word;
}

/* Moves on to WAIT with a random wait (dhalsim_stage_07_set_wait_data) in its word timer. 'rng_taps' the
   word the random draw leaves, handed back (the original's D1). */
uint32_t dhalsim_stage_07::set_wait(uint32_t rng_taps)
{
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	const uint32_t random = rng(rng_taps, zero);
	scenery_shared(object).timer_word_set(dhalsim_stage_07_set_wait_data[(random & 0xEu) / 2u]);
	cycles(46);
	return rng_taps;
}

/* Counts its wait down; at its end, back to SET_WAIT, and sends a performer at random to perform (waited)
   unless it is performing already (phase). 'rng_taps' the word the random draw leaves, handed back (the original's
   D1). */
uint32_t dhalsim_stage_07::wait(uint32_t rng_taps)
{
	const uint16_t timer = scenery_shared(object).timer_word_count_down();

	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		bool zero = false;

		object->substate = SET_WAIT;
		cycles(34);
		const uint32_t random = rng(rng_taps, zero);
		const ram_ptr<struct object> chosen = performer(random & 3u);
		cycles((chosen->dhalsim_stage_07.phase != 0u) ? 56 : 54);
		if (chosen->dhalsim_stage_07.phase == 0u)
		{
			chosen->dhalsim_stage_07.waited = 1u;
			cycles(16);
		}
	}
	cycles(16);
	return rng_taps;
}

/* The leader's WIN_POSE by its substate: waits until no performer performs, then sends them all to their win.
   'step_offset' low word: the substate's jump table offset (the original's D1). 'p_count' low word: the count as the
   original leaves it (the original's D2). */
void dhalsim_stage_07::win_pose(uint32_t &step_offset, uint32_t &p_count)
{
	const uint8_t substate = object->substate;
	const uint16_t offset = dhalsim_stage_07_step_state_4_table[substate / 2u];
	uint16_t count = 0;

	cycles(40);
	switch (substate)
	{
	case WAIT_ALL_IDLE:
		count = wait_all_idle();
		break;
	case SEND_WIN:
		count = send_win();
		break;
	default:
		invalid_jump(dhalsim_stage_07_step_state_4_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(step_offset, offset);
	set_low_word(p_count, count);
}

/* Moves on to SEND_WIN once none of its four performers performs (phase). Hands back the count as the
   original leaves it. */
uint16_t dhalsim_stage_07::wait_all_idle(void)
{
	uint32_t number = 0;
	uint16_t count = 3u;

	cycles(16);
	do
	{
		const uint8_t phase = performer(number)->dhalsim_stage_07.phase;

		cycles((phase != 0u) ? 34 : 32);
		if (phase != 0u)
		{
			cycles(16);
			return count;
		}
		count--;
		number++;
		cycles((count != 0xFFFFu) ? 18 : 22);
	} while (count != 0xFFFFu);
	object->substate += 2u;
	cycles(16);
	cycles(16);
	return count;
}

/* Moves on to LEADER_FREE and sends its four performers to their win (substate WIN_START). Hands back the
   count as the original leaves it. */
uint16_t dhalsim_stage_07::send_win(void)
{
	uint32_t number = 0;
	uint16_t count = 3u;

	object->state += 2u;
	object->substate = 0u;
	cycles(48);
	do
	{
		performer(number)->substate = WIN_START;
		count--;
		number++;
		cycles((count != 0xFFFFu) ? 46 : 50);
	} while (count != 0xFFFFu);
	cycles(16);
	return count;
}

/* A performer moves on to RUN, idle, on its variant's plane (dhalsim_stage_07_init_data) and at its place
   (dhalsim_stage_07_init_pos_x, _pos_y: two words a performer). */
void dhalsim_stage_07::init(void)
{
	object->state += 2u;
	my.phase = 0u;
	my.waited = 0u;
	const uint16_t number = (uint8_t)(object->variant - 1u);
	object->plane_sel = dhalsim_stage_07_init_data[number];
	const uint16_t number_x4 = (uint16_t)((uint32_t)number << 2);
	object->pos_x = dhalsim_stage_07_init_pos_x[number_x4 / 2u];
	object->pos_y = dhalsim_stage_07_init_pos_y[number_x4 / 2u];
	cycles(156);
}

/* A performer's RUN by its substate: idle, perform, the win's start and the win. 'dispatch_word' the substate
   table's entry, then the word its handler leaves (the original's D1). 'kept_pointer' the pointer kept across the
   sound request (the original's A4). */
void dhalsim_stage_07::run(uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, dhalsim_stage_07_step_state_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case IDLE:
		idle(dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case PERFORM:
		perform(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	case WIN_START:
		win_start(dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case WIN:
		win(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	default:
		invalid_jump(dhalsim_stage_07_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Waits until the leader sends it (waited); then moves on to PERFORM for 0x70 frames (phase 1) with its
   variant's tile animation (dhalsim_stage_07_idle_data_2). */
void dhalsim_stage_07::idle(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	cycles((my.waited == 0u) ? 22 : 20);
	if (my.waited == 0u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	my.waited = 0u;
	object->timer = 0x70u;
	my.phase = 1u;
	cycles(98);
	tile_anim_pick((uint8_t)(object->variant - 1u), dhalsim_stage_07_idle_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Animates its tiles; on a marked frame (its low byte set, then cleared) requests its variant's sound
   (dhalsim_stage_07_step_state_2_sub_2_data; pan 0x2000 for the even variants) at random (the bits of
   0xAAAA the random number picks). When its time runs out, back to IDLE (phase 0). 'work' the tile animation's word,
   then the random mask, kept across the sound request (the original's D1). 'blit_count' the tile animation's blit
   count, kept across the sound request (the original's D2). 'tile_rows' the tile animation's rows (the original's
   D4). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void dhalsim_stage_07::perform(uint32_t &work, uint32_t &blit_count, uint32_t &third, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	cycles(18);
	tile_anim_tick(object, work, blit_count, third, tile_rows);
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame != 0u)
	{
		bool zero = false;

		object->anim_frame &= 0xFF00u;
		cycles(34);
		const uint32_t random = rng(work, zero) & 0xFu;
		set_low_word(work, 0xAAAAu);
		const uint32_t bit = shl32(1u, (int)random);
		cycles((work & bit) == 0u ? 32 : 30);
		if ((work & bit) != 0u)
		{
			uint32_t ignored = 0;

			cycles(18);
			sound_req_save(work, blit_count, third, 0u, kept_pointer);
			const uint16_t sound_id = dhalsim_stage_07_step_state_2_sub_2_data[(uint8_t)(object->variant - 1u)];
			uint32_t sound_pan = 0u;
			cycles((object->variant & 1u) != 0u ? 72 : 70);
			if ((object->variant & 1u) == 0u)
			{
				sound_pan = 0x2000u;
				cycles(12);
			}
			cycles(30);
			sound_req_post(sound_id, sound_pan, 0u, kept_pointer);
			cycles(18);
			sound_request_restore(work, blit_count, third, ignored, kept_pointer);
		}
	}
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate = IDLE;
		my.phase = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Moves on to WIN with its variant's win animation (dhalsim_stage_07_step_tile_pick_data_2). */
void dhalsim_stage_07::win_start(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->substate += 2u;
	cycles(58);
	tile_anim_pick((uint8_t)(object->variant - 1u), dhalsim_stage_07_step_tile_pick_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
	cycles(36);
}

/* Animates its tiles; variant 1 requests the sound 0x5F on a marked frame (its low byte set, then cleared)
   and sets stage_cam_y0 by its frame's bit 8 (0x100 or 0). 'tile_rows' the tile animation's rows (the original's
   D4). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void dhalsim_stage_07::win(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	cycles(18);
	tile_anim_tick(object, sound_id, sound_pan, third, tile_rows);
	cycles((object->variant != 1u) ? 26 : 24);
	if (object->variant == 1u)
	{
		cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)object->anim_frame != 0u)
		{
			uint32_t ignored = 0;

			object->anim_frame &= 0xFF00u;
			cycles(34);
			sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
			cycles(54);
			sound_req_post(0x5Fu, 0x1000u, 0u, kept_pointer);
			cycles(18);
			sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
		}
		stage_cam_y0 = 0u;
		const uint8_t bit_8 = (uint8_t)(object->anim_frame >> 8u) & 1u;
		cycles((bit_8 == 0u) ? 46 : 44);
		if (bit_8 != 0u)
		{
			stage_cam_y0 = 0x100u;
			cycles(16);
		}
	}
	cycles(16);
}
