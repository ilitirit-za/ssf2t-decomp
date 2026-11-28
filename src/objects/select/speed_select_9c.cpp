/**
 *    Name:        objects/select/speed_select_9c.cpp
 *    Description: the speed select's object of type 0x9C (class 0x08), three by its variant: a side's label
 *                 (0), a side's speed as its player picks it (1, through side_dispatch_pick), and the game's
 *                 speed setting at (0xBC, 0x18) (2)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The handler (0x06E56C's table, by its variant), called by the class-0x08 object loop: each variant's state
   handler. 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the variant
   table's entry, then the word its handler leaves (the original's D1). */
uint32_t speed_select_9c::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);

	set_low_word(dispatch_word, speed_select_9c_step_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2 / 2u)
	{
	case LABEL:
		return label_step(dispatch_word);
	case SIDE_SPEED:
		return side_dispatch_pick(variant_x2, dispatch_word, object);
	case SETTING:
		return setting_step(dispatch_word);
	default:
		invalid_jump(speed_select_9c_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant LABEL's state handler (0x06E57E's table): init, animate while its player picks (the shared
   side_anim_while89), free (the shared side_pick_free). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). */
uint32_t speed_select_9c::label_step(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, speed_select_9c_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return label_init(dispatch_word);
	case RUN:
		return side_anim_while89(dispatch_word);
	case FREE:
	case FREE_2:
		side_pick_free();
		return dispatch_word;
	default:
		invalid_jump(speed_select_9c_step_variant_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant LABEL's state INIT: placed at (0x30, 0x70) on list 0, on the right (x 0x150) for the second side
   (its spawn parameter), with its animation, and runs. 'kept_word' the word scratch handed on to the drawing (the
   original's D1). */
uint32_t speed_select_9c::label_init(uint32_t kept_word)
{
	object->state += 2u;
	object->list_index = 0u;
	object->pos_x = 0x30;
	cycles((object->spawn_param == 0u) ? 70 : 68);
	if (object->spawn_param != 0u)
	{
		object->pos_x = 0x150;
		cycles(16);
	}
	object->pos_y = 0x70;
	cycles(42);
	anim::install_resolved(rom_pointer(speed_select_9c_step_variant_0_init_anim_record_ADDRESS), object);
	return side_anim_while89(kept_word);
}

/* Variant SIDE_SPEED's state INIT (the first entry of side_dispatch_pick's table, 0x06E5E8): at y 0x80 on
   list 4, showing no speed yet, and runs. 'frame_word' the frame word the animation advance leaves (the original's
   D1). */
uint32_t speed_select_9c::side_pick_init(uint32_t frame_word, ram_ptr<struct player> player)
{
	object->state += 2u;
	object->list_index = 4u;
	object->pos_y = 0x80;
	my.shown_speed = 0xFFFFu;
	cycles(64);
	return side_mode_anim(frame_word, player);
}

/* Variant SIDE_SPEED's state RUN: while its player picks (move_state_89), shows the speed picked
   (select_option) at its place (its tables, the second side's own), animated and drawn; otherwise shows no
   speed. 'frame_word' the frame word the animation advance leaves (the original's D1). */
uint32_t speed_select_9c::side_mode_anim(uint32_t frame_word, ram_ptr<struct player> player)
{
	cycles((player->move_state_89 == 0u) ? 22 : 20);
	if (player->move_state_89 == 0u)
	{
		my.shown_speed = 0xFFFFu;
		cycles(32);
		return frame_word;
	}
	const uint32_t speed = select_option;
	cycles((speed == my.shown_speed) ? 34 : 32);
	if (speed != my.shown_speed)
	{
		my.shown_speed = speed;
		cycles(38);
		anim::install(speed, rom_pointer(speed_select_9c_side_mode_anim_anim_table_ADDRESS), object);
		const uint16_t speed_x2 = (uint16_t)(select_option * 2u);
		object->pos_x = speed_select_9c_side_mode_anim_pos_x[(int16_t)speed_x2 / 2];
		cycles((object->spawn_param == 0u) ? 60 : 58);
		if (object->spawn_param != 0u)
		{
			object->pos_x = speed_select_9c_side_mode_anim_pos_x_alt[(int16_t)speed_x2 / 2];
			cycles(22);
		}
	}
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_word, ignored);
	cycles(10);
	return obj_class_dispatch(frame_word);
}

/* Variant SETTING's state handler (0x06E662's table): init, draw (screen_object's: the original has its own
   copy), free (the shared side_pick_free). 'dispatch_word' the state table's entry, then the word its handler leaves
   (the original's D1). */
uint32_t speed_select_9c::setting_step(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, speed_select_9c_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		setting_init();
		return dispatch_word;
	case RUN:
		return draw(dispatch_word);
	case FREE:
	case FREE_2:
		side_pick_free();
		return dispatch_word;
	default:
		invalid_jump(speed_select_9c_step_variant_4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant SETTING's state INIT: placed at (0xBC, 0x18) on list 6 with the animation of the setting:
   speed_free_select + 1 when turbo_word is 4, otherwise turbo_word (one more in region 0). */
void speed_select_9c::setting_init(void)
{
	object->state += 2u;
	object->list_index = 6u;
	object->pos_x = 0xBC;
	object->pos_y = 0x18;
	uint32_t setting = (uint8_t)(speed_free_select + 1u);
	cycles((turbo_word == 4u) ? 106 : 104);
	if (turbo_word != 4u)
	{
		setting = turbo_word;
		cycles((region != 0u) ? 34 : 32);
		if (region == 0u)
		{
			setting = (uint8_t)(setting + 1u);
			cycles(4);
		}
	}
	cycles(18);
	anim::install(setting, rom_pointer(speed_select_9c_step_variant_4_init_anim_table_ADDRESS), object);
}
