/**
 *    Name:        objects/ending/ending_intro_89.cpp
 *    Description: the object of type 0x89 (class 0x08): an ending's introduction by variant: a picture by the
 *                 character's slot and the region that fades (variant 0), or a picture that fades in and
 *                 starts the ending's script 0 (variant 1: then the round banner) or 1 (variant 2: then the
 *                 timer D)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Makes the round banner (an object of type 0x22, spawn parameter 0). When M. Bison is a human player, or the CPU
   after the first round, copies the 8 longs at cpu_entrance_3c_set_palette_data_2 to the palette at 0x900040 if
   player 1 is M. Bison, 0x900220 if not. Hands back the banner's address, or the object's with no free slot (the
   original's A4). */
uint32_t ending_intro_89::spawn(void)
{
	uint32_t banner_address = address_of(object);
	uint32_t ignored = 0;
	bool none_free = false;
	cycles(18);
	obj8_alloc(ignored, banner_address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		const ram_ptr<struct object> banner = pointer_to(banner_address);
		banner->active = 1u;
		banner->obj_type = OBJ_ROUND_BANNER_22;
		banner->spawn_param = 0u;
		cycles(48);
	}

	const auto copy_palette = [] {
		uint32_t to = 0x900220u;
		cycles((players[0]->character != CHAR_DICTATOR) ? 38 : 36);
		if (players[0]->character == CHAR_DICTATOR)
		{
			to = 0x900040u;
			cycles(12);
		}
		uint32_t from = cpu_entrance_3c_set_palette_data_2_ADDRESS;
		cycles(18);
		copy_8_lwords(from, to);
	};
	const auto copy_palette_after_round_1 = [&] {
		cycles((match_round != 0u) ? 22 : 20);
		if (match_round == 0u)
		{
			cycles(16);
			return;
		}
		copy_palette();
	};

	bool human_bison = false;
	cycles((players[0]->character != CHAR_DICTATOR) ? 30 : 28);
	if (players[0]->character == CHAR_DICTATOR)
	{
		cycles((players[0]->human_controlled == 0u) ? 22 : 20);
		if (players[0]->human_controlled == 0u)
		{
			copy_palette_after_round_1();
			return banner_address;
		}
		human_bison = true;
		cycles(4);
	}
	cycles((players[1]->character != CHAR_DICTATOR) ? 26 : 24);
	if (players[1]->character == CHAR_DICTATOR)
	{
		cycles((players[1]->human_controlled == 0u) ? 22 : 20);
		if (players[1]->human_controlled == 0u)
		{
			copy_palette_after_round_1();
			return banner_address;
		}
		human_bison = true;
		cycles(4);
	}
	cycles(human_bison ? 14 : 12);
	if (!human_bison)
	{
		cycles(16);
		return banner_address;
	}
	copy_palette();
	return banner_address;
}

/* The handler, called by the class-0x08 object loop: by its variant (the table at 0x0698DC). 'unused' 0 from the
   object loop, unused (the original's D0). 'jump_word' the variant jump word, then what the variant's work leaves
   (the original's D1). 'script_id' the script started (the original's D2). 'banner' the round banner spawn made (the
   original's A4). */
void ending_intro_89::step(uint32_t unused, uint32_t &jump_word, uint32_t &script_id, uint32_t &banner)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);

	set_low_word(jump_word, ending_intro_89_step_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
		jump_word = picture(variant_x2, jump_word);
		return;
	case 2:
		script_0(variant_x2, jump_word, script_id, banner);
		return;
	case 4:
		script_1(variant_x2, jump_word, script_id);
		return;
	default:
		invalid_jump(ending_intro_89_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 0, by its state (the table at 0x0698EE): sets up, fades, and frees its slot. (Its index has the
   doubled variant's high byte, as each of the variants' has: 0 for all three.) 'jump_word' the state jump word, then
   what the state's work leaves (the original's D1). */
uint32_t ending_intro_89::picture(uint16_t variant_x2, uint32_t jump_word)
{
	uint16_t state = variant_x2;
	set_low_byte(state, object->state);

	set_low_word(jump_word, ending_intro_89_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return picture_init(variant_x2, jump_word);
	case RUN:
		return picture_fade(jump_word);
	case FREE:
	case FREE_6:
		obj_free();
		return jump_word;
	default:
		invalid_jump(ending_intro_89_step_variant_0_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Moves on (state RUN) at (0xC0, 0xA0) with the animation the character's slot (slot_round_8) picks from the
   region's table (0x069CC6 for region 0, 0x069D02 for region 6, 0x069CE4 for the others) and link_board_id
   in it; its own palette, its fade at 0x60 and a wait of 0x18; fades. 'anim_offset' the animation table's offset,
   then the draw dispatch's word (the original's D1). */
uint32_t ending_intro_89::picture_init(uint16_t variant_x2, uint32_t anim_offset)
{
	object->state += 2u;
	object->pos_x = 0xC0;
	object->pos_y = 0xA0;

	uint16_t slot = variant_x2;
	set_low_byte(slot, slot_round_8);
	const uint16_t slot_x2 = (uint16_t)(slot * 2u);
	uint32_t anims = ending_intro_89_picture_init_data_2_ADDRESS;
	cycles((region == 0u) ? 94 : 92);
	if (region != 0u)
	{
		anims = ending_intro_89_picture_init_data_4_ADDRESS;
		cycles((region == 6u) ? 34 : 32);
		if (region != 6u)
		{
			anims = ending_intro_89_picture_init_data_3_ADDRESS;
			cycles(8);
		}
	}
	set_low_word(anim_offset, DATA16(anims + slot_x2));
	anims += (int16_t)anim_offset;
	cycles(56);
	anim::install(link_board_id, rom_pointer(anims), object);
	object->palette_override = 0xFFu;
	object->step_index = 0u;
	object->palette = 0x60u;
	object->timer = 0x18u;
	cycles(64);
	return picture_fade(anim_offset);
}

/* Fades out by 3 a frame (the step index counting down through 0x1F) until below -0x10; then, after its
   wait, back in by 1 a frame until 0, when it gives up its own palette. Is drawn. 'dispatch_word' the word handed to
   the draw dispatch (the original's D1). */
uint32_t ending_intro_89::picture_fade(uint32_t dispatch_word)
{
	cycles((object->substate != 0u) ? 22 : 20);
	if (object->substate == 0u)
	{
		object->step_index--;
		object->step_index &= 0x1Fu;
		object->palette -= 3u;
		cycles((int16_t)object->palette >= -0x10 ? 78 : 76);
		if ((int16_t)object->palette < -0x10)
		{
			object->substate = 2u;
			object->step_index = 0u;
			cycles(42);
		}
	}
	else
	{
		cycles((object->timer != 0u) ? 22 : 20);
		if (object->timer != 0u)
		{
			object->timer--;
			cycles(16);
		}
		else
		{
			object->palette += 1u;
			cycles((int16_t)object->palette < 0 ? 26 : 24);
			if ((int16_t)object->palette >= 0)
			{
				object->palette_override = 0u;
				cycles(26);
			}
		}
	}
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Variant 1, by its state (the table at 0x06999E): sets up at (0xC0, 0x98) with a wait of 0x3C, runs, and
   frees its slot. 'jump_word' the state table's word, then what the handler leaves (the original's D1). 'script_id'
   the script started (the original's D2). 'banner' the round banner spawn made (the original's A4). */
void ending_intro_89::script_0(uint16_t variant_x2, uint32_t &jump_word, uint32_t &script_id, uint32_t &banner)
{
	uint16_t state = variant_x2;
	set_low_byte(state, object->state);

	set_low_word(jump_word, ending_intro_89_step_variant_2_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		obj_anim_install_at_c0_98(object);
		return;
	case RUN:
		script_0_run(variant_x2, jump_word, script_id, banner);
		return;
	case FREE:
	case FREE_6:
		obj_free();
		return;
	default:
		invalid_jump(ending_intro_89_step_variant_2_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 1's state RUN, by its substate (the table at 0x0699DC): waits, fades in and starts script 0,
   then makes the round banner when the script is done. 'jump_word' the state table's word, then what the handler
   leaves (the original's D1). 'script_id' the script started (the original's D2). 'banner' the round banner spawn
   made (the original's A4). */
void ending_intro_89::script_0_run(uint16_t variant_x2, uint32_t &jump_word, uint32_t &script_id, uint32_t &banner)
{
	uint16_t substate = variant_x2;
	set_low_byte(substate, object->substate);

	set_low_word(jump_word, ending_intro_89_step_variant_2_state_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case WAIT:
		jump_word = obj_word_80_timer_step(jump_word, object);
		return;
	case FADE_IN:
		fade_in_then_script(0u, jump_word, script_id);
		return;
	case SCRIPT:
		script_0_end(jump_word, banner);
		return;
	default:
		invalid_jump(ending_intro_89_step_variant_2_state_2_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Fades in by 2 a frame; at 0, moves on (substate SCRIPT) and starts the ending's script 'script' (the
   ending's character 0x10). Is drawn. 'dispatch_word' the draw dispatch's jump table word in its low word (the
   original's D1). 'script_id' the script started (the original's D2). */
void ending_intro_89::fade_in_then_script(uint16_t script, uint32_t &dispatch_word, uint32_t &script_id)
{
	object->palette += 2u;
	cycles((object->palette != 0u) ? 26 : 24);
	if (object->palette == 0u)
	{
		object->substate += 2u;
		ending_character = 0x10u;
		script_id = script;
		cycles(56);
		dispatch_word = ending::script_start((uint16_t)script_id);
	}
	cycles(10);
	dispatch_word = obj_class_dispatch(dispatch_word);
}

/* While the script runs, is drawn; then makes the round banner (spawn) and frees its slot. 'dispatch_word' the draw dispatch's jump table word in its low word (the original's D1). 'banner' the
   round banner spawn made (the original's A4). */
void ending_intro_89::script_0_end(uint32_t &dispatch_word, uint32_t &banner)
{
	cycles((script_task_running != 0u) ? 22 : 20);
	if (script_task_running != 0u)
	{
		cycles(10);
		set_low_word(dispatch_word, obj_class_dispatch(dispatch_word));
		return;
	}
	cycles(20);
	banner = ending_intro_89(pointer_to(banner)).spawn();
	cycles(10);
	obj_free();
}

/* Variant 2, by its state (the table at 0x069A3A): sets up at (0xC0, 0x98) with a wait of 0x3C (its own
   copy of obj_anim_install_at_c0_98, with its animation), runs, and frees its slot. 'jump_word' the state table's
   word, then what the handler leaves (the original's D1). 'script_id' the script started (the original's D2). */
void ending_intro_89::script_1(uint16_t variant_x2, uint32_t &jump_word, uint32_t &script_id)
{
	uint16_t state = variant_x2;
	set_low_byte(state, object->state);

	set_low_word(jump_word, ending_intro_89_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		ending_intro_89_obj_anim_install_at_c0_98();
		return;
	case RUN:
		script_1_run(variant_x2, jump_word, script_id);
		return;
	case FREE:
	case FREE_6:
		obj_free();
		return;
	default:
		invalid_jump(ending_intro_89_step_variant_4_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 2's state RUN, by its substate (the table at 0x069A78): waits, fades in and starts script 1,
   then sets the timer D when the script is done. 'jump_word' the state table's word, then what the handler leaves
   (the original's D1). 'script_id' the script started (the original's D2). */
void ending_intro_89::script_1_run(uint16_t variant_x2, uint32_t &jump_word, uint32_t &script_id)
{
	uint16_t substate = variant_x2;
	set_low_byte(substate, object->substate);

	set_low_word(jump_word, ending_intro_89_step_variant_4_state_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case WAIT:
		jump_word = obj_word_80_timer_step(jump_word, object);    /* (the original's copy of it, at its own addresses) */
		return;
	case FADE_IN:
		fade_in_then_script(1u, jump_word, script_id);
		return;
	case SCRIPT:
		jump_word = script_1_end(jump_word);
		return;
	default:
		invalid_jump(ending_intro_89_step_variant_4_state_2_table_ADDRESS + (int16_t)jump_word);
	}
}

/* While the script runs, is drawn; then sets game_timer_d to 1 and frees its slot. */
uint32_t ending_intro_89::script_1_end(uint32_t jump_word)
{
	cycles((script_task_running != 0u) ? 22 : 20);
	if (script_task_running != 0u)
	{
		cycles(10);
		return obj_class_dispatch(jump_word);
	}
	game_timer_d = 1u;
	cycles(26);
	obj_free();
	return jump_word;
}
