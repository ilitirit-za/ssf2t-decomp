/**
 *    Name:        objects/hud/hud_part_58.cpp
 *    Description: the object of type 0x58: a debug number on the HUD, by its variant one of its owner's values
 *                 (the CPU's strength, the players' gaps, the reaches of its animation, its dizziness) in
 *                 hexadecimal digits
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x057B98): init, show and its end. 'loop_word' the object loop's D0, unused (the original's
   D0). 'dispatch_out' D1 with the dispatch's jump table word in its low word (the original's D1). */
void hud_part_58::step(uint32_t loop_word, uint32_t &dispatch_out, uint32_t &digit_count, uint32_t &owner_address)
{
	const uint16_t state = object->state;
	uint32_t dispatch_word = hud_part_58_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		break;
	case INIT:
		init();
		break;
	case SHOW:
		show(dispatch_word, digit_count, owner_address);
		break;
	default:
		invalid_jump(hud_part_58_step_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(dispatch_out, dispatch_word);
}

/* Frees its slot; variant 0 clears debug_obj33_done first. */
void hud_part_58::free(void)
{
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant == 0u)
	{
		debug_obj33_done = 0u;
		cycles(16);
	}
	cycles(10);
	obj8_free(address_of(object));
}

/* Moves on to SHOW, places itself and its digits' record by its variant and installs its variant's
   animation. */
void hud_part_58::init(void)
{
	object->state += 2u;
	object->list_index = 2u;
	object->plane_sel = 0xFFu;
	const uint16_t variant_x4 = (uint16_t)((uint32_t)object->variant << 2);
	object->pos_x = hud_part_58_init_data[variant_x4 / 2u];
	object->pos_y = hud_part_58_init_pos_y[variant_x4 / 2u];
	my.digits_dest = PROGRAM32(hud_part_58_init_digits_dest_ADDRESS + variant_x4);
	cycles(174);
	anim::install(object->variant, rom_pointer(hud_part_58_init_anim_table_ADDRESS), object);
}

/* Shows its variant's value in its digits' record (the jump table at 0x057C9C, by the variant): 0 the CPU's
   strength, 1-2 the x gap, 3-4 the y gap, 5-6 and 7-8 the reaches of its owner's animation, 9-10 the
   dizzy timeout, 11-12 the stun points. In debug mode, without debug switch 0x10, moves on (to its end).
   Draws; D4 the count of digits it put (or the dashes' count), A4 the owner. 'dispatch_word' the draw dispatch's
   jump table word in its low word (the original's D1). 'digit_count' the count of digits put (the original's D4).
   'owner_address' its owner (the original's A4). */
void hud_part_58::show(uint32_t &dispatch_word, uint32_t &digit_count, uint32_t &owner_address)
{
	const uint32_t owner = (int16_t)object->owner;
	const uint32_t digits_dest = my.digits_dest;

	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 50 : 48);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_a;
		cycles((switches & 0x10u) != 0u ? 26 : 24);
		if ((switches & 0x10u) == 0u)
		{
			object->state += 2u;
			cycles(16);
		}
	}
	const uint16_t variant = object->variant;
	const uint16_t offset = hud_part_58_step_state_2_table[variant & 0x7FFFu];
	cycles(52);
	switch (variant)
	{
	case 0:
	{
		const uint32_t strength = cpu_strength_level;
		cycles(22);
		digit_count = digits_put(strength, digits_dest);
		break;
	}
	case 1:
	case 2:
		cycles(22);
		digit_count = digits_put(PLAYER(owner)->x_gap, digits_dest);
		break;
	case 3:
	case 4:
		cycles(22);
		digit_count = digits_put(PLAYER(owner)->y_gap, digits_dest);
		break;
	case 5:
	case 6:
		digit_count = reach_put((int8_t)ANIM_RECORD(ACTOR(owner)->anim_ptr)->ai_reach_b, digit_count, digits_dest);
		break;
	case 7:
	case 8:
		digit_count = reach_put((int8_t)ANIM_RECORD(ACTOR(owner)->anim_ptr)->ai_reach_rank, digit_count, digits_dest);
		break;
	case 9:
	case 10:
		cycles(22);
		digit_count = digits_put(ACTOR(owner)->dizzy_timeout, digits_dest);
		break;
	case 11:
	case 12:
		cycles(22);
		digit_count = digits_put(ACTOR(owner)->stun_points, digits_dest);
		break;
	default:
		invalid_jump(hud_part_58_step_state_2_table_ADDRESS + (int16_t)offset);
	}
	cycles(10);
	/* (the original's D1 here is not the caller's: the C has it 0) */
	set_low_word(dispatch_word, obj_class_dispatch(0u));
	owner_address = owner;
}

/* Puts a reach of its owner's animation: its digits when it is not negative, else the dashes of the table
   at 0x057D6E (nine words). count the D4 its caller leaves; hands back the count of digits, or the
   dashes' loop count (its low word 0xFFFF). The original has this twice (0x057CD8, 0x057CEA), one for each
   reach. */
uint32_t hud_part_58::reach_put(uint16_t reach, uint32_t count, uint32_t digits_dest)
{
	cycles((int16_t)reach >= 0 ? 42 : 40);
	if ((int16_t)reach >= 0)
	{
		cycles(10);
		return digits_put(reach, digits_dest);
	}
	cycles(10);
	uint32_t dashes = hud_part_58_show_ai_reach_data_ADDRESS;
	set_low_word(count, 8u);
	cycles(16);
	uint16_t words_left = 0;
	do
	{
		mem_write16(digits_dest, DATA16(dashes));
		digits_dest += 2u;
		words_left = (uint16_t)(count - 1u);
		count = (count & ~0xFFFFu) | words_left;
		dashes += 2u;
		cycles((words_left != 0xFFFFu) ? 22 : 26);
	} while (words_left != 0xFFFFu);
	cycles(16);
	return count;
}

/* Puts the word 'value's four hexadecimal digits (its leading zeros blank) in the digits' record: its
   header (0x0D0140, 0) and its tiles from +0xA. Hands back the count of digits. The original has
   this six times: in number_put and in the five values' entries. */
uint32_t hud_part_58::digits_put(uint32_t value, uint32_t digits_dest)
{
	uint32_t digits = 0u;

	mem_write32(digits_dest + 2u, hud_part_58_data_2_ADDRESS);
	mem_write32(digits_dest + 6u, 0u);
	uint32_t tile = digits_dest + 0xAu;
	cycles(78);
	bcd_digit_put(digits_dest, value, digits, tile);
	cycles(18);
	bcd_digit_put(digits_dest, value, digits, tile);
	cycles(18);
	bcd_digit_put(digits_dest, value, digits, tile);
	bcd_digit_put(digits_dest, value, digits, tile);
	return digits;
}

/* Rotates the next digit to the bottom of p_value's word and puts its tile (from 0x057D3E) at p_tile, blank
   while there were no digits before and it is 0; writes the count of digits so far (p_digits) at the
   record's start. */
void hud_part_58::bcd_digit_put(uint32_t digits_dest, uint32_t &p_value, uint32_t &p_digits, uint32_t &p_tile)
{
	const uint16_t value = (uint16_t)(((uint16_t)p_value << 4) | ((uint16_t)p_value >> 12));
	uint16_t digits = (uint16_t)p_digits;
	const uint16_t digit = value & 0xFu;

	cycles((digit != 0u) ? 36 : 34);
	if (digit != 0u)
	{
		digits++;
		mem_write16(p_tile, bcd_digit_put_data[digit]);
		cycles(30);
	}
	else
	{
		cycles(digits != 0u ? 14 : 12);
		if (digits != 0u)
		{
			digits++;
			mem_write16(p_tile, bcd_digit_put_data[digit]);
			cycles(30);
		}
		else
		{
			mem_write16(p_tile, 0u);
			cycles(22);
		}
	}
	p_tile += 2u;
	mem_write16(digits_dest, digits);
	cycles(28);
	set_low_word(p_value, value);
	set_low_word(p_digits, digits);
}
