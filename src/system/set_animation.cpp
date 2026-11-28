/**
 *    Name:        system/set_animation.cpp
 *    Description: set_animation and its entries: an animation started by the character's animation
 *                 loader, picked from one of three tables of loaders (the prologues 0x100000, the loaders
 *                 0x100088 and the resets 0x100110) by the character
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace {

/* The table of the characters' prologues (each works out the animation's index from the object's step
   and facing, then runs the character's loader). */
constexpr uint32_t PROLOGUE_TABLE = 0x100000u;

/* A character's entry of the loader tables: 0 to 0x10 the characters (0x10 Akuma), 0x11 to 0x20 their
   old versions, 0x21 the computer's Akuma. */
constexpr uint8_t ENTRY_AKUMA = 0x10u;
constexpr uint8_t ENTRY_OLD = 0x11u;
constexpr uint8_t ENTRY_AKUMA_CPU = 0x21u;

/* Runs the loader at the address a loader table gave: a prologue (which hands back the index it worked
   out in p_facing_index, and the facing in D2's low byte) or a character's loader (which starts
   animation p_index of group p_group). Stops the program at any other address. The original has this
   switch three times, in set_animation_prologue_a, set_animation_a and set_animation_body_b. 'object_address' the
   object whose animation starts (the original's A6). 'facing' a prologue's facing in its low byte (the original's
   D2). 'anim_record' the animation record installed (the original's A0). */
void run_loader(uint32_t loader, uint32_t object_address, uint32_t &p_facing_index, uint32_t &p_index, uint32_t &p_group, uint32_t &facing, uint32_t &anim_record, bool &p_negative)
{
	switch (loader)
	{
	case anim_load_ryu_by_facing_ADDRESS:
		anim_record = anim::load_ryu_by_facing(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_ryu_ADDRESS:
		anim_record = anim::loader_ryu(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_honda_prologue_ADDRESS:
		anim_record = anim::loader_honda_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_honda_ADDRESS:
		anim_record = anim::loader_honda(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_blanka_prologue_ADDRESS:
		anim_record = anim::loader_blanka_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_blanka_ADDRESS:
		anim_record = anim::loader_blanka(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_guile_prologue_ADDRESS:
		anim_record = anim::loader_guile_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_guile_ADDRESS:
		anim_record = anim::loader_guile(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_load_ken_by_facing_ADDRESS:
		anim_record = anim::load_ken_by_facing(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_ken_ADDRESS:
		anim_record = anim::loader_ken(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_chun_prologue_ADDRESS:
		anim_record = anim::loader_chun_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_chun_ADDRESS:
		anim_record = anim::loader_chun(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_zangief_prologue_ADDRESS:
		anim_record = anim::loader_zangief_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_zangief_ADDRESS:
		anim_record = anim::loader_zangief(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_dhalsim_prologue_ADDRESS:
		anim_record = anim::loader_dhalsim_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_load_dhalsim_table_ADDRESS:
		anim_record = anim::load_dhalsim_table(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_dictator_prologue_ADDRESS:
		anim_record = anim::loader_dictator_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_dictator_ADDRESS:
		anim_record = anim::loader_dictator(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_sagat_prologue_ADDRESS:
		anim_record = anim::loader_sagat_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_sagat_ADDRESS:
		anim_record = anim::loader_sagat(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_boxer_prologue_ADDRESS:
		anim_record = anim::loader_boxer_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_boxer_ADDRESS:
		anim_record = anim::loader_boxer(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_claw_prologue_ADDRESS:
		anim_record = anim::loader_claw_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_claw_ADDRESS:
		anim_record = anim::loader_claw(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_cammy_prologue_ADDRESS:
		anim_record = anim::loader_cammy_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_cammy_ADDRESS:
		anim_record = anim::loader_cammy(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_hawk_prologue_ADDRESS:
		anim_record = anim::loader_hawk_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_hawk_ADDRESS:
		anim_record = anim::loader_hawk(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_load_fei_by_facing_ADDRESS:
		anim_record = anim::load_fei_by_facing(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_fei_ADDRESS:
		anim_record = anim::loader_fei(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_deejay_prologue_ADDRESS:
		anim_record = anim::loader_deejay_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_deejay_ADDRESS:
		anim_record = anim::loader_deejay(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_akuma_prologue_ADDRESS:
		anim_record = anim::loader_akuma_prologue(pointer_to(object_address), p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_akuma_ADDRESS:
		anim_record = anim::loader_akuma(pointer_to(object_address), p_index, p_group, p_negative);
		return;
	case anim_loader_akuma_cpu_prologue_ADDRESS:
		anim_record = anim::loader_akuma_cpu_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_akuma_cpu_ADDRESS:
		anim_record = anim::loader_akuma_cpu(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_ryu_prologue_ADDRESS:
		anim_record = anim::loader_old_ryu_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_ryu_ADDRESS:
		anim_record = anim::loader_old_ryu(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_honda_prologue_ADDRESS:
		anim_record = anim::loader_old_honda_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_honda_ADDRESS:
		anim_record = anim::loader_old_honda(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_blanka_prologue_ADDRESS:
		anim_record = anim::loader_old_blanka_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_blanka_ADDRESS:
		anim_record = anim::loader_old_blanka(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_guile_prologue_ADDRESS:
		anim_record = anim::loader_old_guile_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_guile_ADDRESS:
		anim_record = anim::loader_old_guile(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_ken_prologue_ADDRESS:
		anim_record = anim::loader_old_ken_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_ken_ADDRESS:
		anim_record = anim::loader_old_ken(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_chun_prologue_ADDRESS:
		anim_record = anim::loader_old_chun_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_chun_ADDRESS:
		anim_record = anim::loader_old_chun(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_zangief_prologue_ADDRESS:
		anim_record = anim::loader_old_zangief_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_zangief_ADDRESS:
		anim_record = anim::loader_old_zangief(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_dhalsim_prologue_ADDRESS:
		anim_record = anim::loader_old_dhalsim_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_dhalsim_ADDRESS:
		anim_record = anim::loader_old_dhalsim(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_dictator_prologue_ADDRESS:
		anim_record = anim::loader_old_dictator_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_dictator_ADDRESS:
		anim_record = anim::loader_old_dictator(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_sagat_prologue_ADDRESS:
		anim_record = anim::loader_old_sagat_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_sagat_ADDRESS:
		anim_record = anim::loader_old_sagat(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_boxer_prologue_ADDRESS:
		anim_record = anim::loader_old_boxer_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_boxer_ADDRESS:
		anim_record = anim::loader_old_boxer(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_claw_prologue_ADDRESS:
		anim_record = anim::loader_old_claw_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_claw_ADDRESS:
		anim_record = anim::loader_old_claw(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_cammy_prologue_ADDRESS:
		anim_record = anim::loader_old_cammy_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_cammy_ADDRESS:
		anim_record = anim::loader_old_cammy(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_hawk_prologue_ADDRESS:
		anim_record = anim::loader_old_hawk_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_hawk_ADDRESS:
		anim_record = anim::loader_old_hawk(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_fei_prologue_ADDRESS:
		anim_record = anim::loader_old_fei_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_fei_ADDRESS:
		anim_record = anim::loader_old_fei(object_address, p_index, p_group, p_negative);
		return;
	case anim_loader_old_deejay_prologue_ADDRESS:
		anim_record = anim::loader_old_deejay_prologue(object_address, p_facing_index, p_group, facing, p_negative);
		return;
	case anim_loader_old_deejay_ADDRESS:
		anim_record = anim::loader_old_deejay(object_address, p_index, p_group, p_negative);
		return;
	default:
		invalid_jump(loader);
	}
}

/* Runs the loader at the address the reset table gave, when it is a character's reset (animation 0 of
   group p_group). Hands back whether it was one. 'object_address' the object whose animation starts (the original's
   A6). */
bool run_reset_loader(uint32_t loader, uint32_t object_address, uint32_t &p_index, uint32_t &p_group, uint32_t &anim_record, bool &p_negative)
{
	switch (loader)
	{
	case anim_loader_ryu_reset_ADDRESS:
		anim::loader_ryu_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_honda_reset_ADDRESS:
		anim::loader_honda_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_blanka_reset_ADDRESS:
		anim::loader_blanka_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_guile_reset_ADDRESS:
		anim::loader_guile_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_ken_reset_ADDRESS:
		anim::loader_ken_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_chun_reset_ADDRESS:
		anim::loader_chun_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_zangief_reset_ADDRESS:
		anim::loader_zangief_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_dhalsim_reset_ADDRESS:
		anim::loader_dhalsim_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_dictator_reset_ADDRESS:
		anim::loader_dictator_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_sagat_reset_ADDRESS:
		anim::loader_sagat_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_boxer_reset_ADDRESS:
		anim::loader_boxer_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_claw_reset_ADDRESS:
		anim::loader_claw_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_cammy_reset_ADDRESS:
		anim::loader_cammy_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_hawk_reset_ADDRESS:
		anim::loader_hawk_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_fei_reset_ADDRESS:
		anim::loader_fei_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_deejay_reset_ADDRESS:
		anim::loader_deejay_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_akuma_reset_ADDRESS:
		anim::loader_akuma_reset(pointer_to(object_address), p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_akuma_cpu_reset_ADDRESS:
		anim::loader_akuma_cpu_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_ryu_reset_ADDRESS:
		anim::loader_old_ryu_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_honda_reset_ADDRESS:
		anim::loader_old_honda_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_blanka_reset_ADDRESS:
		anim::loader_old_blanka_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_guile_reset_ADDRESS:
		anim::loader_old_guile_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_ken_reset_ADDRESS:
		anim::loader_old_ken_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_chun_reset_ADDRESS:
		anim::loader_old_chun_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_zangief_reset_ADDRESS:
		anim::loader_old_zangief_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_dhalsim_reset_ADDRESS:
		anim::loader_old_dhalsim_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_dictator_reset_ADDRESS:
		anim::loader_old_dictator_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_sagat_reset_ADDRESS:
		anim::loader_old_sagat_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_boxer_reset_ADDRESS:
		anim::loader_old_boxer_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_claw_reset_ADDRESS:
		anim::loader_old_claw_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_cammy_reset_ADDRESS:
		anim::loader_old_cammy_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_hawk_reset_ADDRESS:
		anim::loader_old_hawk_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_fei_reset_ADDRESS:
		anim::loader_old_fei_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	case anim_loader_old_deejay_reset_ADDRESS:
		anim::loader_old_deejay_reset(object_address, p_index, p_group, anim_record, p_negative);
		return true;
	default:
		return false;
	}
}

}  /* namespace */

/* Starts the animation of the object at 'object_address' by the prologue table's entry 'entry' (its index from its step and
   facing), animation 'anim_index' of group 'anim_group' for an entry that is a character's loader. 'anim_index' the animation a
   character's loader starts (the original's D0). 'anim_group' the animation's group (the original's D1). 'entry' the
   prologue table's entry (the original's D6). 'object_address' the object whose animation starts (the original's
   A6). */
void set_animation_prologue_a(uint32_t anim_index, uint32_t anim_group, uint8_t entry, uint32_t object_address)
{
	uint32_t index = 0, group = 0, object_at = 0;
	index = anim_index;
	group = anim_group;
	object_at = object_address;
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(22);
	const uint32_t loader = DATA32(PROLOGUE_TABLE + (int16_t)((uint32_t)(int8_t)entry << 2));
	cycles(40);
	run_loader(loader, object_at, ignored, index, group, ignored_2, ignored_3, negative);
}

/* Starts animation 'anim_index' of group D1 for the object at 'object_address' by entry 'entry' of the loader table
   (anim_loader_table_setter, 0x100088). Hands back the group (D1's low word), the facing a prologue leaves
   (D2's low byte) and the loader's address (A4). 'anim_index' the animation to start (the original's D0). 'entry'
   the loader table's entry (the original's D6). 'object_address' the object whose animation starts (the original's
   A6). 'group_word' the animation group, its low word handed back (the original's D1). 'loader_facing' the facing
   the loader leaves, in its low byte (the original's D2). 'anim_loader' the animation loader entry (the original's
   A4). */
void set_animation_a(uint32_t anim_index, uint8_t entry, uint32_t object_address, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	uint32_t anim_group = group_word;
	uint32_t facing = loader_facing;
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(22);
	const uint32_t loader = DATA32(anim_loader_table_setter_ADDRESS + (int16_t)((uint32_t)(int8_t)entry << 2));
	cycles(40);
	run_loader(loader, object_address, ignored, anim_index, anim_group, facing, ignored_2, negative);
	set_low_word(group_word, anim_group);
	set_low_byte(loader_facing, facing);
	anim_loader = loader;
}

/* Starts the player's animation by its character's prologue (set_animation_body_b on the prologue table).
   'loader_facing' the facing the loader leaves, in its low byte (the original's D2). 'anim_record' the animation
   record (the original's A0). 'anim_loader' the animation loader entry (the original's A4). */
uint32_t set_animation_prologue(uint32_t anim_index, ram_ptr<struct player> player, uint32_t &p_anim_group, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	uint32_t anim_group = p_anim_group;
	uint32_t facing = loader_facing;
	bool negative = false;

	anim_loader = PROLOGUE_TABLE;
	cycles(22);
	set_animation_body_b(address_of(player), anim_index, anim_group, facing, anim_record, anim_loader, negative);
	set_low_word(p_anim_group, anim_group);
	set_low_byte(loader_facing, facing);
	return anim_loader;
}

/* Starts animation p_anim_index of group p_anim_group of the actor's character: the character's entry of
   anim_loader_table_setter (0x100088), Akuma's for him. 'loader_facing' the facing the loader leaves, in its low
   byte (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation
   loader entry (the original's A4). */
void set_animation(ram_ptr<struct actor> actor, uint32_t &p_anim_index, uint32_t &p_anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	uint32_t anim_group = p_anim_group;
	uint32_t facing = loader_facing;
	bool negative = p_negative;

	anim_loader = anim_loader_table_setter_ADDRESS;
	cycles(22);
	set_animation_body_b(address_of(actor), p_anim_index, anim_group, facing, anim_record, anim_loader, negative);
	set_low_word(p_anim_group, anim_group);
	set_low_byte(loader_facing, facing);
	p_negative = negative;
}

/* Starts animation 0 of group p_anim_group of the player's character (the reset table, 0x100110). 'loader_facing'
   the facing the loader leaves, in its low byte (the original's D2). 'anim_record' the animation record (the
   original's A0). 'anim_loader' the animation loader entry (the original's A4). */
uint32_t set_animation_reset(uint32_t anim_index, ram_ptr<struct player> player, uint32_t &p_anim_group, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	uint32_t anim_group = p_anim_group;
	uint32_t facing = loader_facing;
	bool negative = false;

	anim_loader = anim_loader_table_reset_ADDRESS;
	cycles(12);
	set_animation_body_b(address_of(player), anim_index, anim_group, facing, anim_record, anim_loader, negative);
	set_low_word(p_anim_group, anim_group);
	set_low_byte(loader_facing, facing);
	return anim_loader;
}

/* Runs the loader the table at A4 has for the player at 'player_address': its character's entry, the old version's
   (+0x11) for a human player who picked it, ENTRY_AKUMA for Akuma played by a human and ENTRY_AKUMA_CPU
   for the computer's. Hands back the group (p_anim_group's low word), D2's low byte and the loader's
   address (A4). 'player_address' the player whose animation starts (the original's A6). 'anim_loader' loader table
   in, left holding the loader run (the original's A4). */
void set_animation_body_b(uint32_t player_address, uint32_t &p_anim_index, uint32_t &p_anim_group, uint32_t &facing, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const ram_ptr<struct player> player = pointer_to(player_address);
	uint32_t anim_group = p_anim_group;
	bool negative = p_negative;

	uint8_t entry = player->character;
	const uint8_t akuma = player->char_akuma;
	cycles((akuma == 0u) ? 34 : 32);
	if (akuma == 0u)
	{
		const uint8_t human = player->human_controlled;
		cycles((human == 0u) ? 22 : 20);
		if (human != 0u)
		{
			const uint8_t old = player->char_old;
			cycles((old == 0u) ? 22 : 20);
			if (old != 0u)
			{
				entry += ENTRY_OLD;
				cycles(8);
			}
		}
	}
	else
	{
		entry = ENTRY_AKUMA;
		const uint8_t human = player->human_controlled;
		cycles((human != 0u) ? 26 : 24);
		if (human == 0u)
		{
			entry = ENTRY_AKUMA_CPU;
			cycles(14);
		}
	}
	const uint32_t loader = mem_read32(anim_loader + (int16_t)((uint32_t)(int8_t)entry << 2));
	cycles(40);
	if (!run_reset_loader(loader, player_address, p_anim_index, anim_group, anim_record, negative))
		run_loader(loader, player_address, p_anim_index, p_anim_index, anim_group, facing, anim_record, negative);
	set_low_word(p_anim_group, anim_group);
	anim_loader = loader;
	p_negative = negative;
}
