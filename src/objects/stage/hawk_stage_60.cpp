/**
 *    Name:        objects/stage/hawk_stage_60.cpp
 *    Description: the object of type 0x60 (class 0x08): one of the birds of T.Hawk's stage (hawk_stage_5a's
 *                 flock), which looks about where it is perched until its time runs out or the win pose
 *                 begins, then takes off and flies, turning at the screen's edges or at random, until it
 *                 flies off high enough
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05D182), called by the class-0x08 object loop: the start, run, and free. 'loop_word' the
   object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). */
uint32_t hawk_stage_60::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, hawk_stage_60_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(dispatch_word);
	case RUN:
		return run(dispatch_word);
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(hawk_stage_60_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to RUN (perched) on list 6, facing either way at random, with its first animation
   (hawk_stage_60_init_anim_table); variant 0 takes a random time to stay perched (work_timer, from
   hawk_stage_60_init_data). 'rng_taps' the word the random draw leaves, handed back (the original's D1). */
uint32_t hawk_stage_60::init(uint32_t rng_taps)
{
	bool zero = false;

	object->state += 2u;
	object->list_index = 6u;
	cycles((object->variant != 0u) ? 54 : 52);
	if (object->variant == 0u)
	{
		cycles(18);
		const uint32_t random = rng(rng_taps, zero);
		object->work_timer = hawk_stage_60_init_data[(random & 0xEu) / 2u];
		cycles(30);
	}
	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	object->facing = random & 1u;
	cycles(42);
	anim::install(0u, rom_pointer(hawk_stage_60_init_anim_table_ADDRESS), object);
	return rng_taps;
}

/* RUN by its substate (perched, flying), then the cull service. 'dispatch_word' the substate table's entry, then the
   word its handler leaves (the original's D1). */
uint32_t hawk_stage_60::run(uint32_t dispatch_word)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, hawk_stage_60_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case PERCHED:
		dispatch_word = perch(dispatch_word);
		break;
	case FLYING:
		dispatch_word = fly_by_step(dispatch_word);
		break;
	default:
		invalid_jump(hawk_stage_60_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Perched, by its step: looks about, then pauses. 'dispatch_word' the step table's entry, then the word its handler
   leaves (the original's D1). */
uint32_t hawk_stage_60::perch(uint32_t dispatch_word)
{
	const uint8_t step = object->step;

	set_low_word(dispatch_word, hawk_stage_60_step_state_2_sub_0_table[step / 2u]);
	cycles(40);
	switch (step)
	{
	case LOOK:
		return look(dispatch_word);
	case PAUSE:
		return pause(dispatch_word);
	default:
		invalid_jump(hawk_stage_60_step_state_2_sub_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Animates; at the animation's mark (its frame's low byte set) moves on to PAUSE and, at the win pose or
   when its time to stay (work_timer) runs out, takes off; otherwise turns about and pauses a random time,
   with one of two animations: 2 (hawk_stage_60_step_anim_install_timer's times) or 1
   (hawk_stage_60_step_state_2_sub_0_04_0_data's), by a random bit. 'frame_word' the frame word the animation advance
   leaves, the random draws' on the way (the original's D1). */
uint32_t hawk_stage_60::look(uint32_t frame_word)
{
	uint32_t ignored = 0;
	bool zero = false;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame == 0u)
	{
		cycles(16);
		return frame_word;
	}
	object->step += 2u;
	cycles(26);
	cycles((win_pose_begun != 0u) ? 22 : 20);
	if (win_pose_begun != 0u)
	{
		take_off();
		return frame_word;
	}
	const uint16_t work_timer = object->work_timer;
	object->work_timer = work_timer - 1u;
	cycles((work_timer != 1u) ? 30 : 28);
	if (work_timer == 1u)
	{
		take_off();
		return frame_word;
	}
	object->facing ^= 1u;
	cycles(38);
	rng(frame_word, zero);
	cycles(26);
	uint32_t random = rng(frame_word, zero);
	const uint16_t longer = random & 2u;
	cycles((longer == 0u) ? 18 : 16);
	cycles(18);
	random = rng(frame_word, zero);
	uint32_t anim_index = 1u;
	if (longer == 0u)
	{
		scenery_shared(object).timer_word_set(hawk_stage_60_step_anim_install_timer[(random & 0xEu) / 2u]);
		anim_index = 2u;
	}
	else
		scenery_shared(object).timer_word_set(hawk_stage_60_step_state_2_sub_0_04_0_data[(random & 0xEu) / 2u]);
	cycles(56);
	anim::install(anim_index, rom_pointer(hawk_stage_60_init_anim_table_ADDRESS), object);
	return frame_word;
}

/* Takes off (FLYING, TAKE_OFF): one bird fewer in its flock's counter (the flock's whole address in owner and
   owner_low). */
void hawk_stage_60::take_off(void)
{
	object->substate = FLYING;
	object->step = TAKE_OFF;
	object->sub_step = 0u;
	const ram_ptr<struct object> flock = pointer_to(((uint32_t)object->owner << 16u) | object->owner_low);
	flock->hawk_stage_5a.counter--;
	cycles(96);
}

/* Animates; at the animation's mark, counts its pause (word timer) down, and at its end goes back to LOOK
   with its first animation. 'frame_word' the frame word the animation advance leaves (the original's D1). */
uint32_t hawk_stage_60::pause(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame != 0u)
	{
		const uint16_t timer = scenery_shared(object).timer_word_count_down();
		cycles((timer != 1u) ? 26 : 24);
		if (timer == 1u)
		{
			object->step = LOOK;
			cycles(38);
			anim::install(0u, rom_pointer(hawk_stage_60_init_anim_table_ADDRESS), object);
			return frame_word;
		}
	}
	cycles(16);
	return frame_word;
}

/* Flying, by its step: the take-off (obj_sub_step_anim_then_animate, shared), the flight, the turn. 'dispatch_word'
   the step table's entry, then the word its handler leaves (the original's D1). */
uint32_t hawk_stage_60::fly_by_step(uint32_t dispatch_word)
{
	const uint16_t step = object->step;

	set_low_word(dispatch_word, hawk_stage_60_step_state_2_sub_2_table[step / 2u]);
	cycles(40);
	switch (step)
	{
	case TAKE_OFF:
		return obj_sub_step_anim_then_animate(dispatch_word);
	case FLY:
		return fly(dispatch_word);
	case TURN:
		return turn(dispatch_word);
	default:
		invalid_jump(hawk_stage_60_step_state_2_sub_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The flight, by its sub-step: its animation (obj_sub_step_anim_install, of which the original has a copy
   here), then the flight on. 'dispatch_word' the sub-step table's entry, then the word its handler leaves (the
   original's D1). */
uint32_t hawk_stage_60::fly(uint32_t dispatch_word)
{
	const uint8_t sub_step = object->sub_step;

	set_low_word(dispatch_word, hawk_stage_60_step_state_2_sub_2_04_2_table[sub_step / 2u]);
	cycles(40);
	switch (sub_step)
	{
	case BEGIN:
		obj_sub_step_anim_install(object);
		return dispatch_word;
	case MOVE:
		return fly_on(dispatch_word);
	default:
		invalid_jump(hawk_stage_60_step_state_2_sub_2_04_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Animates, checking the screen's edges at the animation's mark; glides, its vel_x at most 0x200 and vel_y
   at most 0x100 (their accelerations stopped there). 'frame_word' the frame word the animation advance leaves (the
   original's D1). */
uint32_t hawk_stage_60::fly_on(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame != 0u)
	{
		cycles(18);
		frame_word = edge_check(frame_word);
	}
	glide();
	cycles((int16_t)object->vel_x <= 0x200 ? 26 : 24);
	if ((int16_t)object->vel_x > 0x200)
	{
		object->vel_x = 0x200u;
		object->accel_x = 0u;
		cycles(32);
	}
	limit_vel_y();
	cycles(16);
	return frame_word;
}

/* The turn, by its sub-step: its start, then the turn on. 'dispatch_word' the sub-step table's entry, then the word
   its handler leaves (the original's D1). */
uint32_t hawk_stage_60::turn(uint32_t dispatch_word)
{
	const uint8_t sub_step = object->sub_step;

	set_low_word(dispatch_word, hawk_stage_60_step_state_2_sub_2_04_4_table[sub_step / 2u]);
	cycles(40);
	switch (sub_step)
	{
	case BEGIN:
		turn_begin();
		return dispatch_word;
	case MOVE:
		return turn_on(dispatch_word);
	default:
		invalid_jump(hawk_stage_60_step_state_2_sub_2_04_4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to MOVE with accel_x 0x20 (braking) and its animation 5. */
void hawk_stage_60::turn_begin(void)
{
	object->sub_step += 2u;
	object->accel_x = 0x20u;
	cycles(58);
	anim::install(5u, rom_pointer(hawk_stage_60_init_anim_table_ADDRESS), object);
}

/* Animates and glides; once it has stopped (vel_x 0 or less), turns round and flies again (FLY, accel_x
   -0x20); vel_y at most 0x100. 'frame_word' the frame word the animation advance leaves (the original's D1). */
uint32_t hawk_stage_60::turn_on(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	glide();
	cycles((int16_t)object->vel_x > 0 ? 22 : 20);
	if ((int16_t)object->vel_x <= 0)
	{
		object->step = FLY;
		object->sub_step = BEGIN;
		object->accel_x = 0xFFE0u;
		object->facing ^= 1u;
		cycles(68);
	}
	limit_vel_y();
	cycles(16);
	return frame_word;
}

/* Moves under friction (apply_friction), its x motion mirrored when it faces left. */
void hawk_stage_60::glide(void)
{
	cycles((object->facing != FACING_LEFT) ? 22 : 20);
	if (object->facing != FACING_LEFT)
	{
		cycles(18);
		apply_friction(object);
	}
	else
	{
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(50);
		apply_friction(object);
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(42);
	}
}

/* Keeps vel_y at most 0x100 (accel_y stopped there). */
void hawk_stage_60::limit_vel_y(void)
{
	cycles((int16_t)object->vel_y <= 0x100 ? 26 : 24);
	if ((int16_t)object->vel_y > 0x100)
	{
		object->vel_y = 0x100u;
		object->accel_y = 0u;
		cycles(32);
	}
}

/* Past the screen's edge it turns round: facing right, past x 0x2E0 at y 0xC0 or more, past 0x1E0 below;
   facing left, before x 0x1F8. Otherwise it may turn at random (maybe_turn). 'rng_taps' the word the random draw
   leaves, handed back (the original's D1). */
uint32_t hawk_stage_60::edge_check(uint32_t rng_taps)
{
	const bool high = (int16_t)object->pos_y >= 0xC0;
	cycles(high ? 26 : 24);
	const int16_t pos_x = (int16_t)object->pos_x;
	cycles((object->facing != FACING_LEFT) ? 34 : 32);
	bool past = false;
	if (object->facing != FACING_LEFT)
		past = pos_x > (high ? 0x2E0 : 0x1E0);
	else
		past = pos_x < 0x1F8;
	cycles(past ? 18 : 20);
	if (past)
	{
		turn_round();
		return rng_taps;
	}
	cycles(10);
	return maybe_turn(rng_taps);
}

/* One time in 128 turns round; otherwise, at y 0x100 or more, flies off. 'rng_taps' the word the random draw leaves,
   handed back (the original's D1). */
uint32_t hawk_stage_60::maybe_turn(uint32_t rng_taps)
{
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	const uint8_t chance = random & 0x7Fu;
	cycles((chance == 0u) ? 18 : 16);
	if (chance == 0u)
	{
		turn_round();
		return rng_taps;
	}
	cycles(10);
	cycles((int16_t)object->pos_y < 0x100 ? 26 : 24);
	if ((int16_t)object->pos_y >= 0x100)
		fly_off();
	cycles(16);
	return rng_taps;
}

/* Turns round (TURN); at y 0x100 or more, flies off instead. */
void hawk_stage_60::turn_round(void)
{
	object->step = TURN;
	object->sub_step = BEGIN;
	cycles((int16_t)object->pos_y < 0x100 ? 58 : 56);
	if ((int16_t)object->pos_y >= 0x100)
		fly_off();
	cycles(16);
}

/* Flies off: moves on to FREE. */
void hawk_stage_60::fly_off(void)
{
	object->state += 2u;
	object->substate = 0u;
	object->step = 0u;
	object->sub_step = 0u;
	cycles(64);
}
