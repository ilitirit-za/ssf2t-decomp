/**
 *    Name:        objects/hud/credit_display_74.cpp
 *    Description: the object of type 0x74: the credit displays, by variant: a sign by region while its player
 *                 is out of play (0), a picker of eight animations (2), a still one (4), the credit count while
 *                 its player is out of play (6), and an animation by the round slot and region (8)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The variant handler (0x062468): each variant's state handler. 'loop_word' the object loop's word (0), unused (the
   original's D0). 'frame_word' takes the low word the variant's handler leaves (the original's D1). */
void credit_display_74::step(uint32_t loop_word, uint32_t &frame_word, uint32_t &flag_address)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);
	uint32_t dispatch_word = credit_display_74_step_table[variant_x2 / 2u];

	cycles(44);
	switch (variant_x2)
	{
	case 0:
		dispatch_word = variant_0_step(dispatch_word);
		break;
	case 2:
		dispatch_word = variant_2_step(dispatch_word);
		break;
	case 4:
		dispatch_word = variant_4_step(dispatch_word);
		break;
	case 6:
		variant_6_step(dispatch_word, flag_address);
		break;
	case 8:
		dispatch_word = variant_8_step(dispatch_word);
		break;
	default:
		invalid_jump(credit_display_74_step_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(frame_word, dispatch_word);
}

/* Variant 0's state handler (0x062480): init, run and its end (the code types 0x72 and 0x74 share). 'frame_word' the
   state table's word, then the frame word its handler leaves (the original's D1). */
uint32_t credit_display_74::variant_0_step(uint32_t frame_word)
{
	const uint16_t state = object->state;

	set_low_word(frame_word, credit_display_74_variant_0_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return variant_0_init(frame_word);
	case RUN:
		return variant_0_run(frame_word);
	case FREE:
		obj_types_72_74_free();
		return frame_word;
	default:
		invalid_jump(credit_display_74_variant_0_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves on to RUN; while its player is out of play, installs its sign by the region; else ends. 'frame_word' the
   word handed back, or whose high word the region index keeps (the original's D1). */
uint32_t credit_display_74::variant_0_init(uint32_t frame_word)
{
	object->state += 2u;
	object->list_index = 4u;
	object->plane_sel = 0xFFu;
	cycles(66);
	const bool absent = player_absent();
	cycles(absent ? 12 : 10);
	if (!absent)
	{
		obj_types_72_74_free();
		return frame_word;
	}
	uint32_t region_x4 = frame_word;
	set_low_word(region_x4, region);
	set_low_word(region_x4, region_x4 * 2u);
	const uint32_t anim_record = PROGRAM32(credit_display_74_step_variant_0_init_anim_record_ADDRESS + (int16_t)region_x4);
	cycles(44);
	anim::install_resolved(rom_pointer(anim_record), object);
	return region_x4;
}

/* Animates and draws while its player is out of play; else ends. 'frame_word' the frame word the advance leaves,
   handed to the draw dispatch (the original's D1). */
uint32_t credit_display_74::variant_0_run(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	const bool absent = player_absent();
	cycles(absent ? 12 : 10);
	if (!absent)
	{
		obj_types_72_74_free();
		return frame_word;
	}
	cycles(18);
	anim::advance(object, frame_word, ignored);
	cycles(10);
	return obj_class_dispatch(frame_word);
}

/* Variant 2's state handler (0x0624E2): init, run and its end (the code types 0x72 and 0x74 share). 'frame_word' the
   state table's word, then the frame word its handler leaves (the original's D1). */
uint32_t credit_display_74::variant_2_step(uint32_t frame_word)
{
	const uint16_t state = object->state;

	set_low_word(frame_word, credit_display_74_step_variant_2_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		variant_2_init();
		return frame_word;
	case RUN:
		return variant_2_run(frame_word);
	case FREE:
		obj_types_72_74_free();
		return frame_word;
	default:
		invalid_jump(credit_display_74_step_variant_2_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves on to RUN and installs the first of its eight animations. */
void credit_display_74::variant_2_init(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->plane_sel = 0xFFu;
	object->spawn_param = 0u;
	cycles(94);
	anim::install(object->spawn_param, rom_pointer(credit_display_74_anim_table_2_ADDRESS), object);
}

/* Player 1's button 0x20, newly pressed, installs the next of its eight animations; animates and draws. */
uint32_t credit_display_74::variant_2_run(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	const uint8_t pressed = (uint8_t)(~p1_input_prev & p1_input);
	cycles((pressed & 0x20u) == 0u ? 48 : 46);
	if ((pressed & 0x20u) != 0u)
	{
		object->spawn_param++;
		object->spawn_param &= 7u;
		cycles(74);
		anim::install(object->spawn_param, rom_pointer(credit_display_74_anim_table_2_ADDRESS), object);
	}
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* Variant 4's state handler (0x062546): init and draw. 'frame_word' the state table's word, then the frame word its
   handler leaves (the original's D1). */
uint32_t credit_display_74::variant_4_step(uint32_t frame_word)
{
	const uint16_t state = object->state;

	set_low_word(frame_word, credit_display_74_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return variant_4_init(frame_word);
	case RUN:
		return draw(frame_word);
	default:
		invalid_jump(credit_display_74_step_variant_4_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves on to RUN, installs its animation and draws. */
uint32_t credit_display_74::variant_4_init(uint32_t region_x4)
{
	object->state += 2u;
	object->list_index = 0u;
	object->plane_sel = 0xFFu;
	cycles(74);
	anim::install_resolved(rom_pointer(credit_display_74_step_variant_4_init_anim_record_ADDRESS), object);
	return draw(region_x4);
}

/* Draws it: its class's dispatch. The original has this twice (variant 4's 0x062572, variant 8's
   0x0626A0). */
uint32_t credit_display_74::draw(uint32_t region_x4)
{
	cycles(10);
	return obj_class_dispatch(region_x4);
}

/* Variant 6's state handler (0x062576): init and run. 'frame_word' takes the low word the state's handler leaves
   (the original's D1). */
void credit_display_74::variant_6_step(uint32_t &frame_word, uint32_t &flag_address)
{
	const uint16_t state = object->state;

	uint32_t dispatch_word = credit_display_74_step_variant_6_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		variant_6_init(dispatch_word, flag_address);
		break;
	case RUN:
		variant_6_run(dispatch_word, flag_address);
		break;
	default:
		invalid_jump(credit_display_74_step_variant_6_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(frame_word, dispatch_word);
}

/* Moves on to RUN in its palette (0x12, 0x13 for player 2); while its player is out of play, installs the
   animation of its credit count and runs; else ends. 'dispatch_word' the draw dispatch's jump table word in its low
   word (the original's D1). 'flag_address' the credit flag's address credit_step leaves (the original's A4). */
void credit_display_74::variant_6_init(uint32_t &dispatch_word, uint32_t &flag_address)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	object->palette_override = 1u;
	object->palette = 0x12u;
	cycles((object->spawn_param == 0u) ? 102 : 100);
	if (object->spawn_param != 0u)
	{
		object->palette = 0x13u;
		cycles(16);
	}
	cycles(18);
	const bool absent = player_absent();
	cycles(absent ? 12 : 10);
	if (!absent)
		obj_types_72_74_free();
	else
	{
		cycles(18);
		flag_address = credit_step(flag_address);
		cycles(38);
		anim::install(my.credit_count, rom_pointer(credit_display_74_anim_table_ADDRESS), object);
		variant_6_run(dispatch_word, flag_address);
	}
}

/* While its player is out of play, counts its credits, installs the animation of the count when it
   changed, animates and draws; else ends. 'dispatch_word' the draw dispatch's jump table word in its low word (the
   original's D1). 'flag_address' the credit flag's address credit_step leaves (the original's A4). */
void credit_display_74::variant_6_run(uint32_t &dispatch_word, uint32_t &flag_address)
{
	uint32_t ignored = 0;

	cycles(18);
	const bool absent = player_absent();
	cycles(absent ? 12 : 10);
	if (!absent)
		obj_types_72_74_free();
	else
	{
		cycles(18);
		flag_address = credit_step(flag_address);
		cycles((my.credit_count_shown == my.credit_count) ? 34 : 32);
		if (my.credit_count_shown != my.credit_count)
		{
			cycles(38);
			anim::install(my.credit_count, rom_pointer(credit_display_74_anim_table_ADDRESS), object);
		}
		cycles(18);
		anim::advance(object, dispatch_word, ignored);
		cycles(10);
		dispatch_word = obj_class_dispatch(dispatch_word);
	}
}

/* Whether its player (1, or 2 with a spawn parameter) is out of play. */
bool credit_display_74::player_absent(void)
{
	uint8_t player_bit = 1u;

	cycles((object->spawn_param == 0u) ? 26 : 24);
	if (object->spawn_param != 0u)
	{
		player_bit = 2u;
		cycles(4);
	}
	const bool absent = (player_bit & players_in_play) == 0u;
	cycles(28);
	return absent;
}

/* Keeps the credit count shown and counts its player's credits: 5 in free play; with shared credits, the
   coinage's less the adjustments while there are no credits (else 0); with separate ones, its player's
   (the difference of 0xFF82AA's two counters, 0xFF82B2's for player 2) while the byte at 0xFF82E9
   (0xFF834B for player 2) is clear (else 0). Hands back 'flag_address' as the original leaves it. 'flag_address' the
   credit flag's address, set with separate credits (the original's A4). */
uint32_t credit_display_74::credit_step(uint32_t flag_address)
{
	my.credit_count_shown = my.credit_count;
	const uint8_t is_free_play = free_play;
	cycles((is_free_play != 0u) ? 42 : 40);
	if (is_free_play != 0u)
	{
		my.credit_count = 5u;
		cycles(32);
		return flag_address;
	}
	const uint8_t separate = separate_credits;
	cycles((separate == 0u) ? 26 : 24);
	if (separate == 0u)
	{
		const uint8_t shared_credits = credits;
		cycles((shared_credits != 0u) ? 22 : 20);
		if (shared_credits != 0u)
		{
			my.credit_count = 0u;
			cycles(28);
			return flag_address;
		}
		my.credit_count = (uint8_t)(coinage_1 >> 8u) - credit_adjust_a - credit_adjust_b;
		cycles(64);
		return flag_address;
	}
	flag_address = 0xFFFF82E9u;
	uint32_t counters = 0xFFFF82AAu;
	cycles((object->spawn_param == 0u) ? 38 : 36);
	if (object->spawn_param != 0u)
	{
		flag_address = 0xFFFF834Bu;
		counters = 0xFFFF82B2u;
		cycles(16);
	}
	const uint8_t flag = mem_read8(flag_address);
	cycles((flag != 0u) ? 18 : 16);
	if (flag != 0u)
	{
		my.credit_count = 0u;
		cycles(28);
		return flag_address;
	}
	const uint8_t credit_count = (uint8_t)(mem_read8(counters + 4u) - mem_read8(counters + 2u));
	cycles(24);
	my.credit_count = credit_count;
	cycles(28);
	return flag_address;
}

/* Variant 8's state handler (0x062660): init, draw and its end (the code types 0x72 and 0x74 share). 'frame_word'
   the state table's word, then the frame word its handler leaves (the original's D1). */
uint32_t credit_display_74::variant_8_step(uint32_t frame_word)
{
	const uint16_t state = object->state;

	set_low_word(frame_word, credit_display_74_step_variant_8_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return variant_8_init(frame_word);
	case RUN:
		return draw(frame_word);
	case FREE:
		obj_types_72_74_free();
		return frame_word;
	default:
		invalid_jump(credit_display_74_step_variant_8_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Installs its animation by the round slot from the region's table (palette 0x13 outside region 0) and
   draws. (It does not move on: the original installs it again every frame.) 'frame_word' the word whose high word
   the region index keeps (the original's D1). */
uint32_t credit_display_74::variant_8_init(uint32_t frame_word)
{
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	const uint32_t anim_index = slot_round_8;
	const uint16_t region_now = region;
	uint32_t region_x4 = frame_word;
	set_low_word(region_x4, region_now);
	cycles((region_now == 0u) ? 66 : 64);
	if (region_now != 0u)
	{
		object->palette_override = 1u;
		object->palette = 0x13u;
		cycles(32);
	}
	set_low_word(region_x4, region_x4 * 2u);
	const uint32_t anim_table = PROGRAM32(credit_display_74_variant_8_init_anim_table_ADDRESS + (int16_t)region_x4);
	cycles(40);
	anim::install(anim_index, rom_pointer(anim_table), object);
	return draw(region_x4);
}
