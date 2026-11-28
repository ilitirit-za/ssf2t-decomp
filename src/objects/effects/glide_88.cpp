/**
 *    Name:        objects/effects/glide_88.cpp
 *    Description: the object of type 0x88 (one per player, its owner the player): the bonus that glides,
 *                 its wait for its player's count (player->win_quote) and its glide toward its target
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* State 0 of glide_dispatch (its owner the player): waits, in the demo and in a linked game for any
   player, otherwise only while the player of its side (variant 0 player 1, else player 2) is
   human-controlled, for the player's count; then it moves on (state 2) from its start place, with 0x78
   frames to glide, and awards the count's bonus (glide_bonus_award). state is unused. 'work' word the bonus award
   works with (the original's D1). 'score_word' second word the bonus award works with (the original's D2).
   'score_third' third word the bonus award works with, low half handed back (the original's D3). 'award_velocity'
   bonus award's velocity word handed back (the original's D4). */
void glide_88::glide_arm(uint32_t state, ram_ptr<struct player> player, uint32_t &work, uint32_t &score_word, uint32_t &score_third, uint32_t &award_velocity)
{
	const auto arm_on_count = [&] {
		const uint8_t count = player->win_quote;
		cycles((count == 0u) ? 22 : 20);
		if (count == 0u)
		{
			cycles(16);
			return;
		}
		object->state += 2u;
		object->timer = 0x78u;
		AT32(object->pos_x, -2) = my.start_x;    /* (pos_x with its fraction) */
		cycles(70);
		uint32_t third = score_third;
		award_velocity = glide_bonus_award(count, player, work, score_word, third);
		set_low_word(score_third, third);
	};

	cycles((demo_input_mode != 0u) ? 22 : 20);
	if (demo_input_mode != 0u)
	{
		arm_on_count();
		return;
	}
	cycles((net_link_active != 0u) ? 22 : 20);
	if (net_link_active != 0u)
	{
		arm_on_count();
		return;
	}
	ram_ptr<struct player> side_player = pointer_to(0xFFFF844Eu);    /* (player 1) */
	cycles((object->variant == 0u) ? 30 : 28);
	if (object->variant != 0u)
	{
		side_player = pointer_to(0xFFFF884Eu);    /* (player 2) */
		cycles(8);
	}
	cycles((side_player->human_controlled == 0u) ? 22 : 20);
	if (side_player->human_controlled == 0u)
	{
		cycles(16);
		return;
	}
	arm_on_count();
}

/* State 2 of glide_dispatch: glides an eighth of the way to its target each frame; while the player has a
   count, it starts again from its start place with 0x78 frames and awards it. Out of frames, it goes back
   to waiting (state 0). state is unused. 'work' word the bonus award works with, then the class dispatch word (the
   original's D1). 'score_word' second word the bonus award works with (the original's D2). 'score_third' third word
   the bonus award works with (the original's D3). 'award_velocity' bonus award's velocity word handed back (the
   original's D4). */
void glide_88::glide_step(uint32_t state, ram_ptr<struct player> player, uint32_t &work, uint32_t &score_word, uint32_t &score_third, uint32_t &award_velocity)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->state = 0u;
		cycles(32);
		return;
	}
	const uint8_t count = player->win_quote;
	cycles((count == 0u) ? 22 : 20);
	if (count != 0u)
	{
		object->timer = 0x78u;
		AT32(object->pos_x, -2) = my.start_x;
		cycles(62);
		award_velocity = glide_bonus_award(count, player, work, score_word, score_third);
	}
	AT32(object->pos_x, -2) += (int32_t)(my.target_x - AT32(object->pos_x, -2)) >> 3;
	cycles(82);
	work = obj_class_dispatch(work);
}
