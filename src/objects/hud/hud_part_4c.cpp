/**
 *    Name:        objects/hud/hud_part_4c.cpp
 *    Description: the object of type 0x4C (run by the class-0x08 object loop): a debug panel of its owner's CPU
 *                 opponent state (its level, script phase and requests) as a row of tiles
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Init (state 0 of obj8_class_dispatch's table at 0x054278): moves on, places the panel by its variant, writes
   its tile row's header (0xE, 0xD, 0x97, 0), blanks it and installs its variant's animation. (state the
   object's, which it does not read.) */
void hud_part_4c::obj8_class_init(uint32_t state)
{
	object->state += 2u;
	object->list_index = 2u;
	object->plane_sel = 0xFFu;
	const uint16_t variant_x4 = (uint16_t)((uint32_t)object->variant << 2);
	object->pos_x = obj8_class_init_data[variant_x4 / 2u];
	object->pos_y = hud_part_4c_obj8_class_init_pos_y[variant_x4 / 2u];
	my.tiles_ptr = PROGRAM32(hud_part_4c_obj8_class_init_tiles_ptr_ADDRESS + variant_x4);
	const uint32_t tiles_ptr = my.tiles_ptr;
	mem_write16(tiles_ptr, 0xEu);
	mem_write16(tiles_ptr + 2u, 0xDu);
	mem_write16(tiles_ptr + 4u, 0x97u);
	mem_write32(tiles_ptr + 6u, 0u);
	cycles(250);
	blank(tiles_ptr);
	cycles(30);
	anim::install(object->variant, rom_pointer(hud_part_4c_obj8_class_init_anim_table_ADDRESS), object);
}

/* Run (state 2 of obj8_class_dispatch's table): blanks the panel and puts its owner's state in it; in debug
   mode, without debug switch 0x10, moves on (to its end). Draws; A4 the owner. 'dispatch_word' the draw dispatch's
   jump table word in its low word (the original's D1). 'owner_address' its owner (the original's A4). */
uint32_t hud_part_4c::obj8_class_run(uint32_t &dispatch_word)
{
	uint32_t owner_address = 0;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	const uint32_t tiles_ptr = my.tiles_ptr;

	cycles(46);
	blank(tiles_ptr);
	cycles(18);
	icon_1d6(tiles_ptr, owner);
	cycles(18);
	icons_200(tiles_ptr, owner);
	cycles(18);
	icon_270(tiles_ptr, owner);
	cycles(18);
	icon_278(tiles_ptr, owner);
	cycles(18);
	icon_199(tiles_ptr, owner);
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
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
	cycles(10);
	/* (the original's D1 here is not the caller's: the C has it 0) */
	set_low_word(dispatch_word, obj_class_dispatch(0u));
	owner_address = address_of(owner);
	return owner_address;
}

/* Puts a byte's two hexadecimal digits' tiles (from 'digits') at dest and dest + 2. */
void hud_part_4c::hex_put(uint32_t dest, const uint16_t *digits, uint8_t value)
{
	mem_write16(dest, digits[value >> 4]);
	mem_write16(dest + 2u, digits[value & 0xFu]);
}

/* The panel's tile for its owner's CPU level (+0x1D6, table 0x054332). */
void hud_part_4c::icon_1d6(uint32_t tiles_ptr, ram_ptr<struct player> player)
{
	mem_write16(tiles_ptr + 0xAu, hud_part_4c_icon_1d6_data[(int16_t)(player->ai_level * 2u) / 2]);
	cycles(54);
}

/* The panel's tiles for its owner's script: a mark for its half (+0x1EE), its phase (+0x200, table 0x054342)
   and the phase's byte in hexadecimal (phase 2 the sub-action, 4 the decision rank, else the current
   request); in phase 4 or 6 the action record's byte too (table 0x054342's second). */
void hud_part_4c::icons_200(uint32_t tiles_ptr, ram_ptr<struct player> player)
{
	cycles((player->script_half_select == 0u) ? 22 : 20);
	if (player->script_half_select != 0u)
	{
		mem_write16(tiles_ptr + 0x1Eu, 0x8001u);
		cycles(16);
	}
	const uint8_t phase = player->ai_script_phase;
	mem_write16(tiles_ptr + 0xCu, hud_part_4c_icons_200_data[phase / 2u]);
	cycles((phase == 0u) ? 52 : 50);
	if (phase == 0u)
	{
		cycles(16);
		return;
	}
	uint8_t shown = player->sub_action_select_byte;
	cycles((phase == 2u) ? 34 : 32);
	if (phase != 2u)
	{
		shown = player->ai_decision_rank;
		cycles((phase == 4u) ? 30 : 28);
		if (phase != 4u)
		{
			shown = player->ai_request_current;
			cycles(12);
		}
	}
	hex_put(tiles_ptr + 0xEu, hud_part_4c_data, shown);
	cycles((player->ai_script_phase == 4u) ? 116 : 114);
	if (player->ai_script_phase == 4u)
	{
		const uint8_t record = player->action_record3_select_byte;
		cycles(12);
		hex_put(tiles_ptr + 0x1Au, hud_part_4c_icons_200_data_2, record);
		cycles(106);
		return;
	}
	cycles((player->ai_script_phase == 6u) ? 26 : 24);
	if (player->ai_script_phase != 6u)
	{
		cycles(16);
		return;
	}
	const uint8_t record = player->action_record4_select_byte;
	cycles(22);
	hex_put(tiles_ptr + 0x1Au, hud_part_4c_icons_200_data_2, record);
	cycles(106);
}

/* With a request pending (+0x199), the panel's tile 0x80C5 and the request's check (+0x19A) in
   hexadecimal (table 0x0543FA). (The original's index has the D0 of the calls before as its high byte,
   always clear.) */
void hud_part_4c::icon_199(uint32_t tiles_ptr, ram_ptr<struct player> player)
{
	cycles((player->ai_request_pending == 0u) ? 22 : 20);
	if (player->ai_request_pending != 0u)
	{
		mem_write16(tiles_ptr + 0x20u, 0x80C5u);
		hex_put(tiles_ptr + 0x22u, hud_part_4c_data, player->ai_request_check);
		cycles(118);
	}
	cycles(16);
}

/* With its owner's threat latched (+0x278), the panel's tile 0x80D9 and the probe's result (+0x274) in
   hexadecimal. */
void hud_part_4c::icon_278(uint32_t tiles_ptr, ram_ptr<struct player> player)
{
	cycles((player->ai_threat_latch == 0u) ? 22 : 20);
	if (player->ai_threat_latch != 0u)
	{
		mem_write16(tiles_ptr + 0x14u, 0x80D9u);
		hex_put(tiles_ptr + 0x16u, hud_part_4c_data, player->ai_probe_result);
		cycles(118);
	}
	cycles(16);
}

/* With its owner's timer ready (+0x270), the panel's tile 0x80DA. */
void hud_part_4c::icon_270(uint32_t tiles_ptr, ram_ptr<struct player> player)
{
	cycles((player->ai_timer_ready == 0u) ? 22 : 20);
	if (player->ai_timer_ready != 0u)
	{
		mem_write16(tiles_ptr + 0x12u, 0x80DAu);
		cycles(16);
	}
	cycles(16);
}

/* Fills the panel's tiles with the blank 0x83CB. */
void hud_part_4c::blank(uint32_t tiles_ptr)
{
	mem_write32(tiles_ptr + 0xAu, 0x83CB83CBu);
	mem_write32(tiles_ptr + 0xEu, 0x83CB83CBu);
	mem_write32(tiles_ptr + 0x12u, 0x83CB83CBu);
	mem_write32(tiles_ptr + 0x16u, 0x83CB83CBu);
	mem_write32(tiles_ptr + 0x1Au, 0x83CB83CBu);
	mem_write32(tiles_ptr + 0x1Eu, 0x83CB83CBu);
	mem_write32(tiles_ptr + 0x22u, 0x83CB83CBu);
	cycles(184);
}
