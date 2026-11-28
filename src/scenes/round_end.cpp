/**
 *    Name:        scenes/round_end.cpp
 *    Description: the end of a round: the announcement of its winner (or of a draw), and the bonus count's
 *                 steps that follow a human's win
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
/* The round end's steps (game_step_c), the order round_end_step_dispatch_table 0x00F800 runs them in. */
enum : uint16_t
{
	TIMER_SET = 0,        /* the first wait: 3 frames, 0xB4 after the computer's win */
	FIRST_WAIT = 2,
	FIRST_LINE = 4,       /* the bonus count's first line (or the final round's object) */
	FIRST_LINE_WAIT = 6,
	SECOND_LINE = 8,
	SECOND_LINE_WAIT = 10,
	THIRD_LINE = 12,
	BONUS_WAIT = 14,      /* until the bonus is counted */
	FINISH = 16           /* the last wait, then the next game state */
};
}

/* Announces the round's end. A draw (round_winner negative) puts text list 0xA (0xB with
   round_end_selector negative) and waits 0x78 frames; a win frees the objects, takes the announcer object
   (variant: the winner's character, or 0x10 for Akuma, with both players human; else 0x10 for a human's
   win, 0x11 for the computer's) and waits 0x3C frames, asking for sound 0xDA past the first round. 'line_attr' the
   text lines' attributes, handed to the list put and sound request (the original's D1). 'last_position' left as the
   list put leaves it, handed to the sound request (the original's D2). 'kept_pointer' pointer kept, unused here (the
   original's A4). */
void round_end::announce(uint32_t &line_attr, uint32_t &last_position, uint32_t &third, ram_ref<struct object> p_object)
{
	const int8_t winner = (int8_t)round_winner;
	cycles(winner >= 0 ? 22 : 20);
	if (winner < 0)
	{
		game_step_b += 2u;
		game_timer_b = 0x78u;
		uint32_t list = 0xAu;
		const int8_t selector = (int8_t)round_end_selector;
		cycles(selector >= 0 ? 62 : 60);
		if (selector < 0)
		{
			list = 0xBu;
			cycles(8);
		}
		cycles(10);
		last_position = put_list(list, line_attr);
		return;
	}
	game_step_b += 2u;
	game_timer_b = 0x3Cu;
	objects_frozen = 0u;
	cycles(66);
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0;
	ignored = obj8_alloc(ignored_2, p_object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		p_object->active = 1u;
		p_object->obj_type = OBJ_ROUND_ANNOUNCE_48;
		const uint8_t sides = player_sides;
		cycles((sides == 3u) ? 58 : 56);
		if (sides == 3u)
		{
			p_object->variant = round_winner_char;
			const uint8_t akuma = round_winner_akuma;
			cycles((akuma == 0u) ? 42 : 40);
			if (akuma != 0u)
			{
				p_object->variant = 0x10u;
				cycles(16);
			}
		}
		else
		{
			p_object->variant = 0x10u;
			const uint8_t human = round_winner_human;
			cycles((human != 0u) ? 38 : 36);
			if (human == 0u)
			{
				p_object->variant = 0x11u;
				cycles(26);
			}
		}
	}
	const uint8_t later = later_round;
	cycles((later == 0u) ? 22 : 20);
	if (later != 0u)
	{
		const uint16_t sound = 0xDAu;
		cycles(18);
		sound_req_id_and_ff07(sound, line_attr, last_position, third, p_object.address);
		return;
	}
	cycles(16);
}

/* Waits out the round's announcement (asking for sound 0xDA each frame past the first round). After a
   win the round end's steps follow (game_step_b 8, the objects frozen); after a draw text list 0x8A
   (0x8B with round_end_selector negative) is put and the game state steps on. 'line_attr' the text lines'
   attributes, handed to the sound request and list put (the original's D1). 'last_position' left as the list put
   leaves it, handed to the sound request (the original's D2). */
void round_end::wait(uint32_t &line_attr, uint32_t &last_position, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		const uint8_t later = later_round;
		cycles((later == 0u) ? 22 : 20);
		if (later == 0u)
		{
			cycles(16);
			return;
		}
		const uint16_t sound = 0xDAu;
		cycles(18);
		sound_req_id_and_ff07(sound, line_attr, last_position, third, kept_pointer);
		return;
	}
	const int8_t winner = (int8_t)round_winner;
	cycles(winner >= 0 ? 22 : 20);
	if (winner >= 0)
	{
		game_step_b = 8u;
		objects_frozen = 1u;
		turbo_mode = 0u;
		cycles(64);
		return;
	}
	uint32_t list = 0x8Au;
	const int8_t selector = (int8_t)round_end_selector;
	cycles(selector >= 0 ? 30 : 28);
	if (selector < 0)
	{
		list = 0x8Bu;
		cycles(8);
	}
	cycles(18);
	last_position = put_list(list, line_attr);
	curr_gamestate += 2u;
	game_step_b = 0u;
	turbo_mode = 0u;
	cycles(64);
}

/* Runs the round end's step (round_end_step_dispatch_table 0x00F800), any button held (or the link on)
   turning the turbo mode on. 'jump_offset' player 2's input, then left holding the step's jump offset (the
   original's D1). 'kept_object' object pointer handed to the line spawns, left as the wait clear leaves it (the
   original's A4). */
void round_end::step_dispatch(uint32_t &jump_offset, uint32_t &last_position, uint32_t &kept_object)
{
	uint32_t ignored = 0;

	cycles(18);
	input_any_button_held_paid(ignored, jump_offset);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked != 0u)
	{
		turbo_mode = 1u;
		cycles(16);
	}
	const uint16_t step = game_step_c;
	jump_offset = (jump_offset & ~0xFFFFu) | round_end_step_dispatch_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case TIMER_SET:
		round_end::step_timer_set();
		return;
	case FIRST_WAIT:
	case FIRST_LINE_WAIT:
	case SECOND_LINE_WAIT:
		round_end::step_timer_wait();
		return;
	case FIRST_LINE:
		round_end::step_spawn_a(jump_offset, last_position, kept_object);
		return;
	case SECOND_LINE:
		round_end::step_spawn_b(jump_offset, last_position, kept_object);
		return;
	case THIRD_LINE:
		round_end::step_spawn_c(jump_offset, last_position, kept_object);
		return;
	case BONUS_WAIT:
		kept_object = address_of(round_end::step_wait_clear(pointer_to(kept_object)));
		return;
	case FINISH:
		round_end::step_finish();
		return;
	default:
		invalid_jump(round_end_step_dispatch_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Steps on, clears the round's bonus and sets the round end's timer to 3 frames, or 0xB4 when the
   computer won. */
void round_end::step_timer_set(void)
{
	game_step_c += 2u;
	game_timer_c = 3u;
	round_bonus_started = 0u;
	round_bonus_bcd = 0u;
	const uint8_t human = round_winner_human;
	cycles((human != 0u) ? 86 : 84);
	if (human == 0u)
	{
		game_timer_c = 0xB4u;
		cycles(16);
	}
	cycles(16);
}

/* Counts the round end's timer down, then steps on; after the computer's win there is no bonus count and
   the game state steps on. */
void round_end::step_timer_wait(void)
{
	const uint16_t timer = game_timer_c;
	game_timer_c = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_c += 2u;
		const uint8_t human = round_winner_human;
		cycles((human == 0u) ? 38 : 40);
		if (human != 0u)
		{
			cycles(16);
			return;
		}
		curr_gamestate += 2u;
		game_step_b = 0u;
		game_step_c = 0u;
		turbo_mode = 0u;
		cycles(80);
		return;
	}
	cycles(16);
}

/* The bonus count's first line: an object of type 0x3B, variant 0, with text list 0xE and 0x1E frames.
   Once the final round is reached the object is type 0x4A instead and the steps go straight to the last
   wait (0x78 frames). 'kept_pointer' pointer kept, unused here (the original's A4). */
void round_end::step_spawn_a(uint32_t &line_attr, uint32_t &last_position, ram_ref<struct object> p_object)
{
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	ignored = obj8_alloc(ignored_2, p_object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		cycles(16);
		return;
	}
	p_object->active = 1u;
	p_object->obj_type = OBJ_ROUND_END_OBJ_3B;
	p_object->variant = 0u;
	const uint8_t final_round = final_round_reached;
	cycles((final_round == 0u) ? 70 : 68);
	if (final_round != 0u)
	{
		p_object->obj_type = OBJ_ROUND_END_OBJ_4A;
		game_step_c = FINISH;
		game_timer_c = 0x78u;
		cycles(64);
		return;
	}
	uint32_t list = 0xEu;
	cycles(22);
	last_position = put_list(list, line_attr);
	game_step_c += 2u;
	game_timer_c = 0x1Eu;
	cycles(32);
	cycles(16);
}

/* The bonus count's second line: an object of type 0x3B, variant 2, with text list 0xF; then 0x32
   frames. 'kept_pointer' pointer kept, unused here (the original's A4). */
void round_end::step_spawn_b(uint32_t &line_attr, uint32_t &last_position, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	ignored = obj8_alloc(ignored_2, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_ROUND_END_OBJ_3B;
		object->variant = 2u;
		uint32_t list = 0xFu;
		cycles(70);
		last_position = put_list(list, line_attr);
	}
	game_step_c += 2u;
	game_timer_c = 0x32u;
	cycles(48);
	p_object = object;
}

/* The bonus count's third line: an object of type 0x3B, variant 4, with text list 0x10. 'kept_pointer' pointer kept,
   unused here (the original's A4). */
void round_end::step_spawn_c(uint32_t &line_attr, uint32_t &last_position, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	ignored = obj8_alloc(ignored_2, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_ROUND_END_OBJ_3B;
		object->variant = 4u;
		uint32_t list = 0x10u;
		cycles(70);
		last_position = put_list(list, line_attr);
	}
	game_step_c += 2u;
	cycles(32);
	p_object = object;
}

/* Waits for the bonus's parts to be counted (round_bonus_parts clear), then steps on with 0x3C frames;
   with the link on, also takes two more objects of type 0x3B (variants 6 and 8). */
ram_ptr<struct object> round_end::step_wait_clear(ram_ptr<struct object> object)
{
	const uint8_t parts = round_bonus_parts;
	cycles((parts != 0u) ? 22 : 20);
	if (parts == 0u)
	{
		game_step_c += 2u;
		game_timer_c = 0x3Cu;
		const uint8_t linked = net_link_active;
		cycles((linked == 0u) ? 54 : 52);
		if (linked != 0u)
		{
			bool none_free = false;
			uint32_t ignored = 0, ignored_2 = 0;
			cycles(18);
			ignored = obj8_alloc(ignored_2, object.address, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				object->active = 1u;
				object->obj_type = OBJ_ROUND_END_OBJ_3B;
				object->variant = 6u;
				cycles(66);
				ignored = obj8_alloc(ignored_2, object.address, none_free);
				cycles(none_free ? 10 : 8);
				if (!none_free)
				{
					object->active = 1u;
					object->obj_type = OBJ_ROUND_END_OBJ_3B;
					object->variant = 8u;
					cycles(48);
				}
			}
		}
	}
	cycles(16);
	return object;
}

/* Counts the round end's timer down, then ends the round end: the game state steps on and the step words
   clear. */
void round_end::step_finish(void)
{
	const uint16_t timer = game_timer_c;
	game_timer_c = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	curr_gamestate += 2u;
	game_step_b = 0u;
	game_step_c = 0u;
	turbo_mode = 0u;
	cycles(80);
}
