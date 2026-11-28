/**
 *    Name:        system/object_pools.cpp
 *    Description: the world reset (the players, the camera block and the work areas cleared, the object
 *                 pools and draw queues built afresh) and the object pools' allocation and freeing
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A pool's free list is a stack of its objects' addresses (their low words) growing down from its stack
 *    pointer, with a count: class 0x02 (2 objects of 0x100 bytes at 0xFF95A2), 0x04 (8 at 0xFF97A2), 0x06
 *    (16 at 0xFF9DA2), 0x08 (60 at 0xFFA9A2), 0x0A (20 of 0x80 bytes at 0xFFD71E); the class 0x0C pair at
 *    0xFF210E has none. An object's class byte is at +0x22 in the 68000's view (obj_class).
 */
#include "game.h"

/* Writes zeros to 'count_less_1' + 1 longwords from 'at' (a dbra loop). The original has the loop inline
   in each of its clears and pool builds. */
static void clear_longwords(uint32_t at, uint16_t count_less_1)
{
	uint16_t remaining = 0;

	do
	{
		mem_write32(at, 0u);
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		at += 4u;
		cycles((remaining != 0xFFFFu) ? 22 : 26);
	} while (remaining != 0xFFFFu);
}

/* Builds a pool of 'count_less_1' + 1 objects (struct object, 0xC0 bytes each) from 'first': each cleared,
   given its class 'obj_class', and pushed on the free list whose stack ends at 'free_list_end'. Returns
   the free list's stack pointer. The original has it inline three times (classes 0x06, 0x04, 0x08). */
static uint32_t pool_build(uint32_t free_list_end, uint32_t first, uint16_t count_less_1, uint8_t obj_class)
{
	uint32_t free_list = free_list_end;
	ram_ptr<struct object> object = pointer_to(first);
	uint16_t remaining = 0;

	do
	{
		cycles(12);
		clear_longwords(address_of(object), 0x2Fu);
		object->obj_class = obj_class;
		free_list -= 2u;
		mem_write16(free_list, address_of(object));
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		object = object + 1;
		cycles((remaining != 0xFFFFu) ? 42 : 46);
	} while (remaining != 0xFFFFu);
	return free_list;
}

/* Pops an object off a pool's free list ('sp', 'count'): p_new_object its address (sign-extended from the
   list's word), p_a0 the list's new stack pointer, p_d0 1 and p_zero false; or, the pool empty,
   spawn_result_none (p_d0 0, p_zero true). The original has it four times (classes 0x04, 0x06, 0x08,
   0x0A). 'found' 1 when an object was taken, else 0 (the original's D0). 'new_free_sp' the free list's new stack
   pointer (the original's A0). */
static void pool_pop(uint16_t &sp, uint8_t &count, uint32_t &found, uint32_t &new_free_sp, uint32_t &p_new_object, bool &p_zero)
{
	const uint8_t free_count = count;
	cycles((free_count == 0u) ? 22 : 20);
	if (free_count == 0u)
	{
		found = spawn_result_none(p_zero);
		return;
	}
	uint32_t free_list = (int16_t)sp;
	p_new_object = (int16_t)mem_read16(free_list);
	free_list += 2u;
	sp = free_list;
	count--;
	p_zero = false;
	found = 1u;
	cycles(68);
	new_free_sp = free_list;
}

/* Hands back D0 = 0 with p_zero set: no object. 'found' 0: no object (the original's D0). */
uint32_t spawn_result_none(bool &p_zero)
{
	uint32_t found = 0;
	found = 0u;
	cycles(20);
	p_zero = true;
	return found;
}

/* The world reset of the endings (from 0x0175C6 and 0x017A6A): the ending's plane columns cleared in
   place of the camera block (see world_reset). 'zeroed' left zero by the reset (the original's D1). */
void world_reset_partial(uint32_t &zeroed, uint32_t &cleared_end)
{
	cycles(18);
	ending::plane_columns_clear();
	cycles(10);
	reset_call_tick(zeroed, cleared_end);
}

/* The world reset: the camera block cleared and the raster register reloaded, then reset_call_tick. 'zeroed' left
   zero by the reset (the original's D1). */
void world_reset(uint32_t &zeroed, uint32_t &cleared_end)
{
	cycles(18);
	camera_clear_raster_reload();
	reset_call_tick(zeroed, cleared_end);
}

/* The world reset from the frame tick's work area on: 0xFFE1CE..0xFFE20D cleared, then reset_call_players. 'zeroed'
   left zero by the reset (the original's D1). */
void reset_call_tick(uint32_t &zeroed, uint32_t &cleared_end)
{
	cycles(18);
	ffe1ce_block_clear();
	reset_call_players(zeroed, cleared_end);
}

/* The world reset from the players on: both players cleared, the camera block's tail, the class 0x0A
   pool built, the frame tick's longword at 0xFFE1CA and the 0x80 bytes at 0xFFE20E cleared; the pools of
   classes 0x02, 0x06, 0x04, the class 0x0C pair and the pool of class 0x08 built, and every draw queue
   emptied. D1 0; A4 as players_clear leaves it. 'zeroed' left zero by the reset (the original's D1). */
void reset_call_players(uint32_t &zeroed, uint32_t &cleared_end)
{
	uint32_t ignored = 0;
	const uint32_t zero = 0u;

	cycles(18);
	players_clear(ignored, cleared_end);
	cycles(18);
	camera_block_tail_clear();
	cycles(18);
	objA_pool_build();
	cycles(18);
	ffe1ca_longword_clear();
	cycles(20);
	clear_longwords(0xFFFFE20Eu, 0x1Fu);

	/* Class 0x02: two objects of 0x100 bytes, their variants 0 and 1 (written again on each pass). */
	uint32_t free_list = 0xFFFF9052u;
	uint32_t block = 0xFFFF95A2u;
	obj2_free_count = 2u;
	uint16_t count_less_1 = 1u;
	uint16_t remaining = 0;
	cycles(44);
	do
	{
		cycles(12);
		clear_longwords(block, 0x3Fu);
		class2_obj0_variant = 0u;
		class2_obj1_variant = 1u;
		mem_write8(block + 0x22u, 2u);
		free_list -= 2u;
		mem_write16(free_list, block);
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		block += 0x100u;
		cycles((remaining != 0xFFFFu) ? 74 : 78);
	} while (remaining != 0xFFFFu);
	obj2_free_sp = free_list;

	obj6_free_count = 0x10u;
	cycles(52);
	obj6_free_sp = pool_build(0xFFFF9082u, 0xFFFF9DA2u, 0xFu, 6u);
	obj4_free_count = 8u;
	cycles(52);
	obj4_free_sp = pool_build(0xFFFF9062u, 0xFFFF97A2u, 7u, 4u);

	/* Class 0x0C: a pair of 0x80 bytes at 0xFF210E, on no free list. */
	block = 0xFFFF210Eu;
	count_less_1 = 1u;
	cycles(28);
	do
	{
		cycles(12);
		clear_longwords(block, 0x1Fu);
		mem_write8(block + 0x22u, 0xCu);
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		block += 0x80u;
		cycles((remaining != 0xFFFFu) ? 34 : 38);
	} while (remaining != 0xFFFFu);

	obj8_free_count = 0x3Cu;
	cycles(40);
	obj8_free_sp = pool_build(0xFFFF90FAu, 0xFFFFA9A2u, 0x3Bu, 8u);

	/* The draw queues, empty. */
	obj2_queue0_count = zero;
	obj2_queue1_count = zero;
	obj2_queue0_sp = 0x90FEu;
	obj2_queue1_sp = 0x9102u;
	obj4_queue0_count = zero;
	obj4_queue1_count = zero;
	obj4_queue0_sp = 0x9112u;
	obj4_queue1_sp = 0x9122u;
	obj6_queue0_count = zero;
	obj6_queue1_count = zero;
	obj6_queue2_count = zero;
	obj6_queue0_sp = 0x9142u;
	obj6_queue1_sp = 0x9162u;
	obj6_queue2_sp = 0x9182u;
	obj8_queue0_count = zero;
	obj8_queue1_count = zero;
	obj8_queue2_count = zero;
	obj8_queue3_count = zero;
	obj8_queue4_count = zero;
	obj8_queue5_count = zero;
	obj8_queue6_count = zero;
	obj8_queue7_count = zero;
	obj8_queue0_sp = 0x91FAu;
	obj8_queue1_sp = 0x9272u;
	obj8_queue2_sp = 0x92EAu;
	obj8_queue3_sp = 0x9362u;
	obj8_queue4_sp = 0x93DAu;
	obj8_queue5_sp = 0x9452u;
	obj8_queue6_sp = 0x94CAu;
	obj8_queue7_sp = 0x9542u;
	cycles(508);
	zeroed = zero;
}

/* Clears both players' records (0x380 bytes each, player 1's at 0xFF844E and player 2's at 0xFF884E) a
   longword of each at a time. D1 0; A4 past player 2's cleared bytes. 'cleared' 0 (the original's D1). 'cleared_end'
   past player 2's cleared bytes (the original's A4). */
void players_clear(uint32_t &cleared, uint32_t &cleared_end)
{
	const uint32_t zero = 0u;
	uint16_t remaining = 0;

	uint32_t p1_at = 0xFFFF844Eu;
	uint32_t p2_at = 0xFFFF884Eu;
	uint16_t count = 0xDFu;
	cycles(28);
	do
	{
		mem_write32(p1_at, zero);
		const uint32_t at = p2_at;
		p2_at += 4u;
		mem_write32(at, zero);
		remaining = count - 1u;
		count = remaining;
		p1_at += 4u;
		cycles((remaining != 0xFFFFu) ? 34 : 38);
	} while (remaining != 0xFFFFu);
	cycles(16);
	cleared = zero;
	cleared_end = p2_at;
}

/* Reloads the raster register (0x804152 = 0x106) and clears the camera block (0x180 bytes at 0xFF8E4E). */
void camera_clear_raster_reload(void)
{
	io_write16(IO_804152, 0x106u);
	cycles(40);
	clear_longwords(0xFFFF8E4Eu, 0x5Fu);
	cycles(16);
}

/* Clears the 0x80 bytes at 0xFF8FCE, after the camera block (up to the free lists at 0xFF904E). */
void camera_block_tail_clear(void)
{
	cycles(20);
	clear_longwords(0xFFFF8FCEu, 0x1Fu);
	cycles(16);
}

/* Clears the 0x40 bytes at 0xFFE1CE, after the frame tick's longword. */
void ffe1ce_block_clear(void)
{
	cycles(20);
	clear_longwords(0xFFFFE1CEu, 0xFu);
	cycles(16);
}

/* Clears the longword at 0xFFE1CA (frame_tick_enabled and its neighbours). */
void ffe1ca_longword_clear(void)
{
	AT32(frame_tick_enabled, -3) = 0u;
	cycles(44);
}

/* Builds the pool of class 0x0A: 20 objects of 0x80 bytes from 0xFFD71E, each cleared, given its class
   and pushed on the free list whose stack ends at 0xFFE14A. */
void objA_pool_build(void)
{
	uint16_t remaining = 0;

	uint32_t free_list = 0xFFFFE14Au;
	uint32_t block = 0xFFFFD71Eu;
	objA_free_count = 0x14u;
	uint16_t count_less_1 = 0x13u;
	cycles(44);
	do
	{
		cycles(12);
		clear_longwords(block, 0x1Fu);
		mem_write8(block + 0x22u, 0xAu);
		free_list -= 2u;
		mem_write16(free_list, block);
		block += 0x80u;
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		cycles((remaining != 0xFFFFu) ? 42 : 46);
	} while (remaining != 0xFFFFu);
	objA_free_sp = free_list;
	cycles(28);
}

/* Takes an object of class 0x06 off its free list (pool_pop): A4 the object; D0 1 and p_zero false,
   or D0 0 and p_zero true when there is none. 'found' 1 when an object was taken, else 0 (the original's D0).
   'new_object' the object taken (the original's A4). */
uint32_t obj6_alloc(uint32_t &new_object, bool &p_zero)
{
	uint32_t found = 0;
	uint32_t ignored = 0;

	pool_pop(obj6_free_sp, obj6_free_count, found, ignored, new_object, p_zero);
	return found;
}

/* Puts an object of class 0x06 back on its free list, its state and kind cleared. */
void obj6_free(ram_ptr<struct object> object)
{
	object->active = 0u;
	object->onscreen = 0u;
	object->state = 0u;
	object->substate = 0u;
	object->step = 0u;
	object->sub_step = 0u;
	object->unk0e = 0u;
	object->list_index = 0u;
	object->step_index = 0u;
	object->facing = 0u;
	object->palette_override = 0u;
	object->obj_type = 0u;
	object->variant = 0u;
	object->unk24 = 0u;
	object->plane_sel = 0u;
	object->tile_bank = 0u;
	object->unk5a &= 0xFFu;
	const uint32_t free_list = (int16_t)obj6_free_sp - 2u;
	mem_write16(free_list, address_of(object));
	obj6_free_sp = free_list;
	obj6_free_count++;
	cycles(172);
}

/* Takes an object of class 0x04 off its free list (pool_pop): p_new_object the object, A0 the list's
   new stack pointer; D0 1 and p_zero false, or D0 0 and p_zero true when there is none. 'found' 1 when an object was
   taken, else 0 (the original's D0). 'list_top' the free list's new stack pointer (the original's A0). */
uint32_t obj4_alloc(uint32_t &list_top, uint32_t &p_new_object, bool &p_zero)
{
	uint32_t found = 0;
	pool_pop(obj4_free_sp, obj4_free_count, found, list_top, p_new_object, p_zero);
	return found;
}

/* Puts an object of class 0x04 back on its free list, its state, kind, hit freeze and script cleared
   (unk24 twice, as the original). */
void obj4_free(ram_ptr<struct object> object)
{
	object->active = 0u;
	object->onscreen = 0u;
	object->state = 0u;
	object->substate = 0u;
	object->step = 0u;
	object->sub_step = 0u;
	object->unk0e = 0u;
	object->list_index = 0u;
	object->step_index = 0u;
	object->facing = 0u;
	object->palette_override = 0u;
	object->obj_type = 0u;
	object->variant = 0u;
	object->unk24 = 0u;
	object->plane_sel = 0u;
	object->unk5a &= 0xFFu;
	object->unk24 = 0u;
	object->tile_bank = 0u;
	object->spawn_param = 0u;
	object->hitfreeze_self = 0u;
	object->hitfreeze_target = 0u;
	object->script_index = 0u;
	object->script_bank = 0u;
	object->hitfreeze_counter = 0u;
	object->hit_influence_b_given = 0u;
	const uint32_t free_list = (int16_t)obj4_free_sp - 2u;
	mem_write16(free_list, address_of(object));
	obj4_free_sp = free_list;
	obj4_free_count++;
	cycles(260);
}

/* Takes an object of class 0x08 off its free list (pool_pop): p_new_object the object, p_a0 the list's
   new stack pointer; p_d0 1 and p_zero false, or p_d0 0 and p_zero true when there is none. 'found' 1 when an object
   was taken, else 0 (the original's D0). 'new_free_sp' the free list's new stack pointer (the original's A0). */
uint32_t obj8_alloc(uint32_t &new_free_sp, uint32_t &p_new_object, bool &p_zero)
{
	uint32_t found = 0;
	pool_pop(obj8_free_sp, obj8_free_count, found, new_free_sp, p_new_object, p_zero);
	return found;
}

/* Puts the object of class 0x08 at 'freed' back on its free list, its state and kind cleared (nine stores by
   offset in the 68000's view). Returns the list's new stack pointer (A0). */
uint32_t obj8_free(uint32_t freed)
{
	mem_write32(freed, 0u);
	mem_write16(freed + 4u, 0u);
	mem_write16(freed + 0xEu, 0u);
	mem_write32(freed + 0x10u, 0u);
	mem_write16(freed + 0x20u, 0u);
	mem_write16(freed + 0x24u, 0u);
	mem_write16(freed + 0x5Au, 0u);
	mem_write16(freed + 0x50u, 0u);
	mem_write8(freed + 0x46u, 0u);
	const uint32_t free_list = (int16_t)obj8_free_sp - 2u;
	mem_write16(free_list, freed);
	obj8_free_sp = free_list;
	obj8_free_count++;
	cycles(184);
	return free_list;
}

/* Takes an object of class 0x0A off its free list (pool_pop): A4 the object; D0 1 and p_zero false,
   or D0 0 and p_zero true when there is none. 'found' 1 when an object was taken, else 0 (the original's D0).
   'new_object' the object taken (the original's A4). */
uint32_t objA_alloc(uint32_t &new_object, bool &p_zero)
{
	uint32_t found = 0;
	uint32_t ignored = 0;

	pool_pop(objA_free_sp, objA_free_count, found, ignored, new_object, p_zero);
	return found;
}
