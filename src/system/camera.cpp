/**
 *    Name:        system/camera.cpp
 *    Description: the collision boxes and their overlap test, the players' push apart and the thrown-into
 *                 objects' contact test, the portraits and the linked game's palettes, the overlay's sprite pass,
 *                 its draw queues and the sprite emitter (players' and objects' tiles into the sprite list), the
 *                 overlay's glyphs, the stage's objects and its palette animations, the main camera's setup and
 *                 follow and layer A's camera
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include <utility>

#include "game.h"

/* Picks the vulnerable box a hit lands on between box 4 (the kept box) and box 2 (vulnerable box 1): the one
   with the greater hit depth, box 2 in a tie. Its index goes to collision_vuln_index and its centre to
   box_b_centre_*. 'kept_depth_word' handed back with box 4's depth in its low word (the original's D1). */
uint32_t vuln_box_pick_nearer_2_4(uint32_t kept_depth_word)
{
	const uint16_t box1_depth = vuln_box1_hit_depth;
	const uint16_t kept_depth = kept_box_hit_depth;

	set_low_word(kept_depth_word, kept_depth);
	collision_vuln_index = 4u;
	box_b_centre_x = (uint16_t)(box_b_centre_kept >> 16u);
	box_b_centre_y = (uint16_t)box_b_centre_kept;
	cycles((box1_depth < kept_depth) ? 82 : 80);
	if (kept_depth <= box1_depth)
	{
		collision_vuln_index = 2u;
		box_b_centre_x = (uint16_t)(vuln_box1_hit_centre >> 16u);
		box_b_centre_y = (uint16_t)vuln_box1_hit_centre;
		cycles(44);
	}
	cycles(16);
	return kept_depth_word;
}

/* Picks the vulnerable box a hit lands on among boxes 0, 2 and 4 (their depths at 0xFF28F2-0xFF28F6): the one
   with the greatest hit depth (box 2 over box 0 and over box 4 in a tie, box 0 over box 4). Its index goes to
   collision_vuln_index and its centre to box_b_centre_*; 'last_depth's low word comes back with the last depth
   compared. 'last_depth' the last depth compared, in its low word out (the original's D1). */
uint32_t vuln_box_pick_nearest(uint32_t last_depth)
{
	const uint16_t box0_depth = vuln_box0_hit_depth;
	const uint16_t box1_depth = vuln_box1_hit_depth;

	set_low_word(last_depth, box1_depth);
	cycles((box1_depth < box0_depth) ? 38 : 36);
	if (box1_depth < box0_depth)
	{
		collision_vuln_index = 0u;
		box_b_centre_x = (uint16_t)(vuln_box0_hit_centre >> 16u);
		box_b_centre_y = (uint16_t)vuln_box0_hit_centre;
		const uint16_t kept_depth = kept_box_hit_depth;
		set_low_word(last_depth, kept_depth);
		cycles((kept_depth <= box0_depth) ? 70 : 68);
		if (box0_depth < kept_depth)
		{
			collision_vuln_index = 4u;
			box_b_centre_x = (uint16_t)(box_b_centre_kept >> 16u);
			box_b_centre_y = (uint16_t)box_b_centre_kept;
			cycles(44);
		}
		cycles(16);
		return last_depth;
	}
	collision_vuln_index = 2u;
	box_b_centre_x = (uint16_t)(vuln_box1_hit_centre >> 16u);
	box_b_centre_y = (uint16_t)vuln_box1_hit_centre;
	const uint16_t kept_depth = kept_box_hit_depth;
	cycles((kept_depth <= box1_depth) ? 70 : 68);
	if (kept_depth <= box1_depth)
	{
		cycles(16);
		return last_depth;
	}
	collision_vuln_index = 4u;
	box_b_centre_x = (uint16_t)(box_b_centre_kept >> 16u);
	box_b_centre_y = (uint16_t)box_b_centre_kept;
	cycles(60);
	return last_depth;
}

/* The attack box of the player or object at 'striker': the box byte (+0x0C) of its animation record (+0x1A) picks a
   record (0x10 bytes each) of the attack box list of its hitbox table (+0x34; the list's offset, at +6 of the
   table, comes back in 'list_offset'). p_zero set where the frame has no attack box; p_box is then the animation
   record. 'striker'
   the player or object whose attack box it is (the original's A6). 'list_offset' the attack box list's offset in the
   hitbox table (the original's D1). */
void get_box(uint32_t striker, uint32_t &list_offset, uint32_t &p_box, bool &p_zero)
{
	uint32_t box = mem_read32(striker + 0x1Au);
	const uint8_t attack_box = mem_read8(box + 0xCu);

	cycles((attack_box == 0u) ? 38 : 36);
	if (attack_box != 0u)
	{
		const uint32_t hitboxes = mem_read32(striker + 0x34u);
		list_offset = mem_read16(hitboxes + 6u);
		box = hitboxes + (int16_t)list_offset + (int16_t)((uint32_t)(int8_t)attack_box << 4);
		cycles(80);
	}
	cycles(16);
	p_box = box;
	p_zero = attack_box == 0u;
}

/* The box `box` of the frame from the box list at offset `list` of the player's hitbox table, into p_box by
   box_record_ptr; zero where the frame has none (box 0), p_box then left at the animation record. The test's
   charges are the caller's: the vulnerable boxes' copies take the longer one without a box, the push box's
   with one. */
static void frame_box(ram_ptr<struct player> player, uint8_t box, uint32_t cycles_with_box, uint32_t cycles_without_box, uint32_t &p_list, uint32_t &p_box, bool &p_zero)
{
	cycles((box != 0u) ? cycles_with_box : cycles_without_box);
	if (box != 0u)
		p_box = box_record_ptr(box, player, p_list, p_zero);
	else
	{
		p_zero = true;
		cycles(16);
	}
}

/* The player's vulnerable box 0 of its frame (box list 0), returned; p_zero set where it has none. */
uint32_t get_vuln_box0(ram_ptr<struct player> player, bool &p_zero)
{
	uint32_t list = 0u;
	uint32_t box_record = player->anim_ptr;

	frame_box(player, ANIM_RECORD(box_record)->vuln_box0, 42, 44, list, box_record, p_zero);
	return box_record;
}

/* The player's vulnerable box 1 of its frame (box list 2), returned; p_zero set where it has none. */
uint32_t get_vuln_box1(ram_ptr<struct player> player, bool &p_zero)
{
	uint32_t list = 2u;
	uint32_t box_record = player->anim_ptr;

	frame_box(player, ANIM_RECORD(box_record)->vuln_box1, 42, 44, list, box_record, p_zero);
	return box_record;
}

/* The player's vulnerable box 2 of its frame (box list 4, its offset back in 'list'), into p_anim_record; p_zero
   set where it has none. 'list' the box list's slot (4), its offset back in the low word (the original's D1). */
void get_vuln_box2(ram_ptr<struct player> player, uint32_t &list, uint32_t &p_anim_record, bool &p_zero)
{
	list = 4u;
	p_anim_record = player->anim_ptr;
	frame_box(player, ANIM_RECORD(p_anim_record)->vuln_box2, 42, 44, list, p_anim_record, p_zero);
}

/* The player's push box of its frame (box list 8, its offset back in 'list'), into 'box_record'; p_zero set
   where it has none. 'list' the box list's slot (8), its offset back in the low word (the original's D1). 'box_record' the
   animation record, then the push box record (the original's A4). */
void get_push_box(ram_ptr<struct player> player, uint32_t &list, uint32_t &box_record, bool &p_zero)
{
	list = 8u;
	box_record = player->anim_ptr;
	frame_box(player, ANIM_RECORD(box_record)->push_box, 44, 42, list, box_record, p_zero);
}

/* The box record `box` (4 bytes each) of the list whose offset is at 'list' in the player's hitbox table
   (hitbox_ptr), returned (the original's A4); p_zero cleared. 'list' the list's slot in the hitbox table, its
   offset back in the low word (the original's D1). */
uint32_t box_record_ptr(uint8_t box, ram_ptr<struct player> player, uint32_t &list, bool &p_zero)
{
	const uint32_t hitboxes = player->hitbox_ptr;
	const uint16_t list_offset = mem_read16(hitboxes + (uint16_t)list);

	cycles(88);
	set_low_word(list, list_offset);
	const uint32_t box_record = hitboxes + (int16_t)list_offset + (int16_t)((uint32_t)(int8_t)box << 2);
	p_zero = false;
	return box_record;
}

/* The shared box-overlap test of the whole collision engine: the object's box 'hitbox' against the player's box
   record (passed as anim_record: its words are the box's x and y offsets, then its radii). The box's x
   offset is its hval, or minus its hval2 where hval2 is negative (taken as an unsigned byte: a quirk the
   original has). 'object_box' the object's box (the original's A3). 'y_span' the y distance plus reach of the last
   test (the original's D1). 'depth_x' the overlap's signed depth in x (the original's D2). 'depth_y' the overlap's
   signed depth in y (the original's D3). 'overlapped' 1 where the boxes overlap, else 0 (the original's D4). */
void box_overlap(ram_ptr<struct player> player, rom_ptr<struct hitbox> object_box, rom_ptr<struct anim_record> anim_record, ram_ptr<struct object> object, uint32_t &y_span, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, bool &p_zero)
{
	depth_x = 0;
	const uint8_t hval2 = object_box->hval2;

	cycles((int8_t)hval2 >= 0 ? 26 : 24);
	if ((int8_t)hval2 >= 0)
		box_overlap_alt(player, object_box, anim_record, object, y_span, depth_x, depth_y, overlapped, p_zero);
	else
	{
		cycles(14);
		overlapped = box_overlap_test((uint16_t)(0u - hval2), player, object_box, anim_record, object, y_span, depth_x, depth_y, p_zero);
	}
}

/* box_overlap with the box's x offset its hval. 'object_box' the object's box (the original's A3). 'y_span' the y
   distance plus reach of the last test (the original's D1). 'depth_x' the overlap's signed depth in x (the
   original's D2). 'depth_y' the overlap's signed depth in y (the original's D3). 'overlapped' 1 where the boxes
   overlap, else 0 (the original's D4). */
void box_overlap_alt(ram_ptr<struct player> player, rom_ptr<struct hitbox> object_box, rom_ptr<struct anim_record> anim_record, ram_ptr<struct object> object, uint32_t &y_span, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, bool &p_zero)
{
	depth_x = 0;

	cycles(16);
	overlapped = box_overlap_test((uint16_t)object_box->hval, player, object_box, anim_record, object, y_span, depth_x, depth_y, p_zero);
}

/* Whether the object's box (x offset offset_x, mirrored by the object's facing) overlaps the player's box
   record `other` (mirrored by the player's facing): the centres go to box_a_* and box_b_*. Returns 1 (the
   original's D4) with p_zero clear where they overlap, with the overlap's signed depth in x in 'depth_x' and in y in
   'depth_y' (the distance less the radii, or plus them where the distance is negative); 0 with p_zero set where
   they do not, 'y_span', 'depth_x' and 'depth_y' then left as the original's registers were at the test that
   failed. 'y_span' the y distance plus reach of the last test, in its low word (the original's D1). 'depth_x' the
   overlap's signed depth in x, in its low word (the original's D2). 'depth_y' the overlap's signed depth in y, in
   its low word (the original's D3). */
uint32_t box_overlap_test(uint16_t offset_x, ram_ptr<struct player> player, rom_ptr<struct hitbox> hitbox, rom_ptr<struct anim_record> other, ram_ptr<struct object> object, uint32_t &y_span, uint32_t &depth_x, uint32_t &depth_y, bool &p_zero)
{
	uint16_t span = (uint16_t)y_span;
	uint16_t x_value = 0;
	uint16_t y_value = (uint16_t)depth_y;
	bool zero = p_zero;
	uint32_t overlap = 0;

	cycles((object->facing == 0u) ? 22 : 20);
	if (object->facing != 0u)
	{
		offset_x = (uint16_t)(0u - offset_x);
		cycles(4);
	}
	const uint16_t a_x = (uint16_t)(offset_x + object->pos_x);
	box_a_centre_x = a_x;
	uint16_t other_offset_x = (uint16_t)(int8_t)(uint8_t)(other->duration >> 8u);
	cycles((player->facing == 0u) ? 62 : 60);
	if (player->facing != 0u)
	{
		other_offset_x = (uint16_t)(0u - other_offset_x);
		cycles(4);
	}
	x_value = (uint16_t)(other_offset_x + player->pos_x);
	box_b_centre_x = x_value;
	const uint16_t reach_x = (uint16_t)(hitbox->hrad + (int8_t)(uint8_t)(other->frame >> 8u));
	const uint16_t distance_x = (uint16_t)(a_x - x_value);
	cycles(((uint16_t)(reach_x * 2u) < (uint16_t)(distance_x + reach_x)) ? 94 : 92);
	if ((uint16_t)(reach_x * 2u) < (uint16_t)(distance_x + reach_x))
	{
		zero = true;
		overlap = 0u;
		cycles(20);
	}
	else
	{
		uint16_t radius_x = reach_x;
		cycles((int16_t)distance_x < 0 ? 14 : 12);
		if ((int16_t)distance_x >= 0)
		{
			radius_x = (uint16_t)(0u - radius_x);
			cycles(4);
		}
		x_value = (uint16_t)(distance_x + radius_x);
		const uint16_t a_y = (uint16_t)(hitbox->vval + object->pos_y);
		box_a_centre_y = a_y;
		y_value = (uint16_t)((int8_t)(uint8_t)other->duration + player->pos_y);
		box_b_centre_y = y_value;
		const uint16_t reach_y = (uint16_t)(hitbox->vrad + (int8_t)(uint8_t)other->frame);
		const uint16_t distance_y = (uint16_t)(a_y - y_value);
		span = (uint16_t)(distance_y + reach_y);
		cycles(((uint16_t)(reach_y * 2u) < span) ? 158 : 156);
		if ((uint16_t)(reach_y * 2u) < span)
		{
			zero = true;
			overlap = 0u;
			cycles(20);
		}
		else
		{
			uint16_t radius_y = reach_y;
			cycles((int16_t)distance_y < 0 ? 14 : 12);
			if ((int16_t)distance_y >= 0)
			{
				radius_y = (uint16_t)(0u - radius_y);
				cycles(4);
			}
			y_value = (uint16_t)(distance_y + radius_y);
			zero = false;
			overlap = 1u;
			cycles(28);
		}
	}
	set_low_word(y_span, span);
	set_low_word(depth_x, x_value);
	set_low_word(depth_y, y_value);
	p_zero = zero;
	return overlap;
}

/* Resolves the physical push between the two players with the program's pointer kept around it (for the
   computer's moves): pushbox_separation_body. 'push_flags' the push box list offset, then the wall flag tested (the
   original's D1). 'push_amount' the push the players are moved by (the original's D2). 'box_record' player 2's push
   box record (the original's A4). 'program' the program pointer kept around the push (the original's A6). */
void pushbox_separation(uint32_t &push_flags, uint32_t &push_amount, uint32_t &p2_speed, uint32_t &push_depth, uint32_t &box_record, uint32_t &program)
{
	pushbox_saved_ptr = program;
	cycles(34);
	pushbox_separation_body(push_flags, push_amount, p2_speed, push_depth, box_record);
	program = pushbox_saved_ptr;
	cycles(32);
}

/* The end of every push: player 1's push_side 1 and player 2's 0, swapped where `keep` is false. The
   charges for the test (`cycles_keep` or `cycles_swap`) are the caller's; the swap's tail is one charge of 48
   or, where the original has it in two (`split_tail`), 32 and 16. */
static void push_sides_set(bool keep, uint32_t cycles_keep, uint32_t cycles_swap, bool split_tail)
{
	players[0]->push_side = 1u;
	players[1]->push_side = 0u;
	cycles(keep ? cycles_keep : cycles_swap);
	if (keep)
	{
		cycles(16);
		return;
	}
	players[0]->push_side = 0u;
	players[1]->push_side = 1u;
	if (split_tail)
	{
		cycles(32);
		cycles(16);
	}
	else
		cycles(48);
}

/* The push's low word made non-negative (`positive`) or non-positive. */
static void push_direction(uint32_t &push, bool positive)
{
	if (positive)
	{
		cycles((int16_t)push >= 0 ? 14 : 12);
		if ((int16_t)push < 0)
		{
			set_low_word(push, 0u - push);
			cycles(14);
		}
	}
	else
	{
		cycles((int16_t)push < 0 ? 14 : 12);
		if ((int16_t)push >= 0)
		{
			set_low_word(push, 0u - push);
			cycles(14);
		}
	}
}

/* Moves player 2 by the push alone (player 1 is against a wall); the sides by the push's low byte. */
static void push_player2(uint32_t push)
{
	players[1]->pos_x += push;
	push_sides_set((int8_t)push < 0, 62, 64, false);
}

/* Moves player 1 back by the push alone (player 2 is against a wall); the sides by the low byte of the
   overlap's depth. */
static void push_player1(uint32_t push, uint16_t depth)
{
	players[0]->pos_x -= push;
	push_sides_set((int8_t)depth >= 0, 62, 64, false);
}

/* Moves both players apart by half the push each. */
static void push_both_half(uint32_t &push)
{
	set_low_word(push, (int16_t)push >> 1);
	players[1]->pos_x += push;
	players[0]->pos_x -= push;
	push_sides_set((int8_t)push < 0, 86, 84, true);
}

/* The push split by speed: half the overlap's depth each (its odd unit to one of them), the slower player (by
   move_delta_x) moving more. 'p1_speed'
   player 1's speed (the original's D2). 'p2_speed' player 2's speed (the original's D3). 'push_depth' the overlap's
   signed depth (the original's D4). */
static void push_split_by_speed(uint16_t depth, uint32_t &p1_speed, uint32_t &p2_speed, uint32_t &push_depth)
{
	push_depth = depth;
	cycles((int16_t)depth >= 0 ? 14 : 12);
	if ((int16_t)depth < 0)
	{
		depth = (uint16_t)(0u - depth);
		cycles(4);
	}
	uint16_t odd = 0u;
	const bool carry = depth & 1u;
	depth = (uint16_t)((int16_t)depth >> 1);
	cycles((!carry) ? 22 : 20);
	if (carry)
	{
		odd = 1u;
		cycles(4);
	}
	cycles((int16_t)push_depth >= 0 ? 14 : 12);
	if ((int16_t)push_depth < 0)
	{
		odd = (uint16_t)(0u - odd);
		depth = (uint16_t)(0u - depth);
		cycles(8);
	}
	uint32_t speed1 = players[0]->move_delta_x >> 8;
	cycles((int16_t)speed1 >= 0 ? 54 : 52);
	if ((int16_t)speed1 < 0)
	{
		set_low_word(speed1, 0u - speed1);
		cycles(4);
	}
	p2_speed = players[1]->move_delta_x >> 8;
	cycles((int16_t)p2_speed >= 0 ? 54 : 52);
	if ((int16_t)p2_speed < 0)
	{
		set_low_word(p2_speed, 0u - p2_speed);
		cycles(4);
	}
	p1_speed = speed1;
	cycles((uint16_t)p2_speed == (uint16_t)speed1 ? 14 : 12);
	if ((uint16_t)p2_speed != (uint16_t)speed1)
	{
		cycles((uint16_t)p2_speed < (uint16_t)speed1 ? 10 : 8);
		if ((uint16_t)p2_speed < (uint16_t)speed1)
		{
			players[0]->pos_x -= depth;
			players[0]->pos_x -= odd;
			players[1]->pos_x += depth;
			push_sides_set((int8_t)depth < 0, 94, 92, false);
			return;
		}
		players[1]->pos_x += depth;
		players[1]->pos_x += odd;
		players[0]->pos_x -= depth;
		push_sides_set((int8_t)depth < 0, 94, 92, true);
		return;
	}
	players[0]->pos_x -= depth;
	players[1]->pos_x += depth;
	players[0]->push_side = 1u;
	players[1]->push_side = 0u;
	cycles(80);
}

/* Resolves the physical push between the two players: where both are in play and their push boxes overlap
   (box_overlap_alt), moves them apart along x by the overlap's depth (a depth under -8 taken as -8). With both
   on the ground the push is split by speed. With one in the air: a player against a wall (cornered_flag or
   wall_contact) stays and the other takes the whole push; both against one, the one higher up (the greater
   pos_y) takes it; neither, both move by half, or split it by speed where both are in the air and both move
   (vel_x). push_side says which side each was pushed to. The test at its start skips the push only where the
   game is cleared and neither pushbox_off nor ending_fight is set, as the original has it. 'push_flags' the push box
   list offset, then the wall flag tested (the original's D1). 'push_amount' the push the players are moved by (the
   original's D2). 'box_record' player 2's push box record (the original's A4). */
void pushbox_separation_body(uint32_t &push_flags, uint32_t &push_amount, uint32_t &p2_speed, uint32_t &push_depth, uint32_t &box_record)
{
	const uint8_t off = pushbox_off;
	cycles((off != 0u) ? 22 : 20);
	if (off == 0u)
	{
		const uint8_t ending = ending_fight;
		cycles((ending != 0u) ? 22 : 20);
		if (ending == 0u)
		{
			const uint8_t cleared = game_cleared;
			cycles((cleared != 0u) ? 22 : 24);
			if (cleared != 0u)
			{
				cycles(16);
				return;
			}
		}
	}
	collision_push_flag = 0u;
	const ram_ptr<struct player> player1 = pointer_to(0xFFFF844Eu);
	const ram_ptr<struct player> player2 = pointer_to(0xFFFF884Eu);
	bool zero = false;

	const uint8_t status1 = players[0]->obj_status;
	cycles((status1 == 0u) ? 46 : 44);
	if (status1 == 0u)
	{
		cycles(16);
		return;
	}
	cycles(22);
	get_push_box(player1, push_flags, box_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	const uint32_t box1 = box_record;
	const uint8_t status2 = players[1]->obj_status;
	cycles((status2 == 0u) ? 34 : 32);
	if (status2 == 0u)
	{
		cycles(16);
		return;
	}
	cycles(18);
	get_push_box(player2, push_flags, box_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	cycles(18);
	uint32_t push = push_amount;
	box_overlap_alt(player2, rom_pointer(box1), rom_pointer(box_record), pointer_to(0xFFFF844Eu), push_flags, push, p2_speed, push_depth, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(16);
		push_amount = push;
		return;
	}
	cycles((uint16_t)push == 0u ? 14 : 12);
	if ((uint16_t)push != 0u)
	{
		collision_push_flag = 1u;
		cycles(16);
	}
	const uint16_t depth = (uint16_t)push;
	set_low_word(push, push + 8u);
	cycles((uint16_t)push <= 0x10u ? 30 : 28);
	if ((uint16_t)push > 0x10u)
	{
		cycles((int16_t)depth >= 0 ? 14 : 12);
		if ((int16_t)depth < 0)
		{
			push = 0u;
			cycles(4);
		}
	}
	set_low_word(push, push - 8u);

	const uint8_t airborne = players[0]->air_state | players[1]->air_state;
	cycles((airborne != 0u) ? 42 : 44);
	if (airborne == 0u)
	{
		push_split_by_speed(depth, push_amount, p2_speed, push_depth);
		return;
	}

	/* The flag (cornered_flag, else wall_contact) of the player against a wall, player 2 first. */
	uint8_t wall = player2->cornered_flag;
	cycles((wall != 0u) ? 22 : 20);
	if (wall == 0u)
	{
		wall = player2->wall_contact;
		cycles((wall != 0u) ? 22 : 20);
	}
	if (wall != 0u)
	{
		/* Player 2 against a wall: player 1 takes the push where it is not against one. */
		const uint8_t cornered = player1->cornered_flag;
		set_low_byte(push_flags, cornered);
		cycles((cornered != 0u) ? 22 : 20);
		if (cornered == 0u)
		{
			const uint8_t wall_contact = player1->wall_contact;
			set_low_byte(push_flags, wall_contact);
			cycles((wall_contact == 0u) ? 22 : 20);
			if (wall_contact == 0u)
			{
				cycles((wall != 1u) ? 18 : 16);
				push_direction(push, wall != 1u);
				push_player1(push, depth);
				push_amount = push;
				return;
			}
		}
		cycles((uint8_t)push_flags != wall ? 14 : 12);
		if ((uint8_t)push_flags != wall)
		{
			cycles(16);
			push_amount = push;
			return;
		}
		cycles(10);
	}
	else
	{
		wall = player1->cornered_flag;
		cycles((wall != 0u) ? 22 : 20);
		if (wall == 0u)
		{
			wall = player1->wall_contact;
			cycles((wall != 0u) ? 22 : 20);
		}
		if (wall == 0u)
		{
			/* Neither against a wall. */
			const uint8_t both_airborne = players[0]->air_state & players[1]->air_state;
			cycles((both_airborne != 0u) ? 34 : 36);
			if (both_airborne == 0u)
			{
				push_both_half(push);
				push_amount = push;
				return;
			}
			const uint16_t vel_x1 = players[0]->vel_x;
			cycles((vel_x1 == 0u) ? 22 : 20);
			if (vel_x1 == 0u)
			{
				push_both_half(push);
				push_amount = push;
				return;
			}
			const uint16_t vel_x2 = players[1]->vel_x;
			cycles((vel_x2 == 0u) ? 22 : 20);
			if (vel_x2 == 0u)
			{
				push_both_half(push);
				push_amount = push;
				return;
			}
			cycles(10);
			push_split_by_speed(depth, push_amount, p2_speed, push_depth);
			return;
		}
		/* Player 1 against a wall: player 2 takes the push where it is not against one (its flags, found clear
		   above, are read again as the original does). */
		const uint8_t cornered = player2->cornered_flag;
		set_low_byte(push_flags, cornered);
		cycles((cornered != 0u) ? 22 : 20);
		if (cornered == 0u)
		{
			const uint8_t wall_contact = player2->wall_contact;
			set_low_byte(push_flags, wall_contact);
			cycles((wall_contact == 0u) ? 22 : 20);
			if (wall_contact == 0u)
			{
				cycles((wall == 1u) ? 18 : 16);
				push_direction(push, wall == 1u);
				push_player2(push);
				push_amount = push;
				return;
			}
		}
		cycles((uint8_t)push_flags != wall ? 14 : 12);
		if ((uint8_t)push_flags != wall)
		{
			cycles(16);
			push_amount = push;
			return;
		}
	}

	/* Both against a wall with the same flag: the one higher up (the greater pos_y) takes the push. */
	const uint16_t pos_y1 = (uint16_t)players[0]->pos_y;
	const uint16_t pos_y2 = players[1]->pos_y;
	cycles((pos_y1 < pos_y2) ? 34 : 32);
	if (pos_y1 < pos_y2)
	{
		cycles((uint8_t)push_flags != 1u ? 18 : 16);
		push_direction(push, (uint8_t)push_flags == 1u);
		push_player2(push);
		push_amount = push;
		return;
	}
	cycles((uint8_t)push_flags != 1u ? 18 : 16);
	push_direction(push, (uint8_t)push_flags != 1u);
	push_player1(push, depth);
	push_amount = push;
}

/* The contact test of a stage object a player can be thrown into: where the object is active and an airborne
   player (air_state negative; player 1 first) touches it (contact_boxes), the object is broken (life 0xFFFF,
   a hit freeze of 6, the player's knockback walk timer 6) with its sound (by the object's type and the
   player, panned by the object's side of the screen) and, before the final round, two requests of the task
   0x2008 (arguments 0 and 1). 'kept_id' the caller's sound word, saved around the request (the original's D1).
   'kept_pan' the caller's pan word, saved around the request (the original's D2). 'third' the sound request's third
   word (0x150) (the original's D3). 'overlap' the push box test's result: nonzero where they touch (the original's
   D4). 'kept_pointer' the caller's pointer, saved around the request (the original's A4). */
void contact_test(ram_ptr<struct object> object, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0, ignored_2 = 0;

	const uint8_t active = object->active;
	cycles((active & 1u) == 0u ? 26 : 28);
	if ((active & 1u) == 0u)
	{
		cycles(16);
		return;
	}
	ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);    /* (player 1) */
	const uint8_t status1 = players[0]->obj_status;
	cycles((status1 == 0u) ? 30 : 28);
	bool missed = status1 == 0u;
	if (!missed)
	{
		const uint8_t air_state = player->air_state;
		cycles((int8_t)air_state >= 0 ? 22 : 20);
		missed = (int8_t)air_state >= 0;
		if (!missed)
		{
			cycles(18);
			kept_pointer = contact_boxes(player, object, kept_id, kept_pan, third, overlap, zero);
			cycles((!zero) ? 10 : 8);
			missed = zero;
		}
	}
	if (missed)
	{
		player = pointer_to(0xFFFF884Eu);    /* (player 2) */
		const uint8_t status2 = players[1]->obj_status;
		cycles((status2 == 0u) ? 30 : 28);
		if (status2 == 0u)
		{
			cycles(16);
			return;
		}
		const uint8_t air_state = player->air_state;
		cycles((int8_t)air_state >= 0 ? 22 : 20);
		if ((int8_t)air_state >= 0)
		{
			cycles(16);
			return;
		}
		cycles(18);
		kept_pointer = contact_boxes(player, object, kept_id, kept_pan, third, overlap, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return;
		}
	}
	object->life = 0xFFFFu;
	object->hitfreeze_counter = 6u;
	player->knockback_walk_timer = 6u;
	const uint16_t type_x4 = (uint16_t)(object->obj_type * 2u * 2u);
	cycles(90);
	sound_req_save(kept_id, kept_pan, third, 0u, kept_pointer);
	uint16_t sound_id = contact_test_data[type_x4 / 2u];
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 36 : 34);
	if (index != PLAYER_1)
	{
		sound_id = contact_test_sound_id[type_x4 / 2u];
		cycles(14);
	}
	uint32_t sound_pan = 0x31020u;
	const uint16_t screen_offset = (uint16_t)(object->pos_x - screen_x);
	cycles((screen_offset >= 0xC0u) ? 54 : 52);
	if (screen_offset < 0xC0u)
	{
		sound_pan = 0x41020u;
		cycles(12);
	}
	set_low_word(third, 0x150u);
	cycles(26);
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
	cycles(18);
	sound_request_restore(kept_id, kept_pan, third, ignored, kept_pointer);
	const uint8_t final_round = final_round_reached;
	cycles((final_round != 0u) ? 22 : 20);
	if (final_round != 0u)
	{
		cycles(16);
		return;
	}
	cycles(30);
	spawn_request_post(0x2008u, 0u, kept_pan, ignored_2);
	kept_id = 1u;
	cycles(22);
	spawn_request_post(0x2008u, (uint16_t)kept_id, kept_pan, kept_pointer);
}

/* Whether the object's push box touches the player's: both frames' push boxes (from box list 8 of their
   hitbox tables; the list's offset left in 'list_offset') by box_overlap_alt, an object with unk0e set tested at
   its row_shifted_x (its pos_x kept in contact_saved_pos_x and put back). p_zero set where either has no push box
   or they do not touch; where they do, the object takes the player's hit_attacker_facing as its step_index and
   attacker_facing. 'list_offset' the push box list's offset in the hitbox table (the original's D1). 'depth_x' the
   overlap's signed depth in x, in its low word (the original's D2). 'depth_y' the overlap's signed depth in y, in
   its low word (the original's D3). 'overlapped' 1 where the boxes touch, else 0 (the original's D4). */
uint32_t contact_boxes(ram_ptr<struct player> player, ram_ptr<struct object> object, uint32_t &list_offset, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, bool &p_zero)
{
	bool zero = false;
	uint32_t x_work = 0;
	uint32_t y_work = depth_y;

	uint32_t p_anim_record = player->anim_ptr;
	const uint8_t player_box = ANIM_RECORD(p_anim_record)->push_box;
	cycles((player_box == 0u) ? 38 : 36);
	if (player_box == 0u)
	{
		cycles(20);
		p_zero = true;
		return p_anim_record;
	}
	p_anim_record = player->hitbox_ptr;
	list_offset = mem_read16(p_anim_record + 8u);
	p_anim_record = p_anim_record + (int16_t)list_offset + (int16_t)((uint32_t)(int8_t)player_box << 2);
	const uint8_t object_has_box = ANIM_RECORD(object->anim_ptr)->push_box;
	cycles((object_has_box == 0u) ? 110 : 108);
	if (object_has_box == 0u)
	{
		cycles(20);
		p_zero = true;
		return p_anim_record;
	}
	const uint8_t object_box = ANIM_RECORD(object->anim_ptr)->push_box;
	cycles((object_box == 0u) ? 42 : 40);
	if (object_box == 0u)
	{
		cycles(20);
		p_zero = true;
		return p_anim_record;
	}
	uint32_t box = object->hitbox_ptr;
	list_offset = mem_read16(box + 8u);
	box = box + (int16_t)list_offset + (int16_t)((uint32_t)(int8_t)object_box << 2);
	const uint16_t shifted = object->unk0e;
	cycles((shifted != 0u) ? 94 : 92);
	if (shifted != 0u)
	{
		contact_saved_pos_x = object->pos_x;
		object->pos_x = object->row_shifted_x;
		cycles(58);
		box_overlap_alt(player, rom_pointer(box), rom_pointer(p_anim_record), object, list_offset, x_work, y_work, overlapped, zero);
		object->pos_x = contact_saved_pos_x;
		cycles(20);
	}
	else
	{
		cycles(18);
		box_overlap_alt(player, rom_pointer(box), rom_pointer(p_anim_record), object, list_offset, x_work, y_work, overlapped, zero);
		cycles(10);
	}
	cycles((overlapped == 0u) ? 14 : 12);
	if (overlapped != 0u)
	{
		object->step_index = player->hit_attacker_facing;
		object->attacker_facing = player->hit_attacker_facing;
		cycles(40);
	}
	cycles(20);
	set_low_word(depth_x, x_work);
	set_low_word(depth_y, y_work);
	p_zero = overlapped == 0u;
	return p_anim_record;
}

/* Merges a colour record into the graphics RAM at 0x900020, or 0x900200 where 'side' is set: the record of the
   colour table 0x0BFAF2 by 'table_index', the character (0x10 where 'entry_word' is 0x0A or more), its entry
   'entry_word', the colour (both bytes,
   sign-extended): a count of rows of eight longs, each merged into the graphics RAM's long (its bits 0x0FFF0FFF
   from the record, the rest kept). The long counter's end (0xFFFF), the last long and 'table_index' doubled come
   back. 'side' nonzero for the second place (0x900200) (the original's D0). 'p_count' the long counter's end in
   its low word out (the original's D2). 'entry_word' the colour in; the last long merged out (the
   original's D3). 'table_index' the character in; doubled out (the original's D4). */
void player_colours_merge(uint8_t side, uint32_t &p_count, uint32_t &entry_word, uint32_t &table_index)
{
	uint16_t entry = (uint16_t)entry_word;
	uint16_t table = (uint16_t)table_index;

	uint32_t target = GFX_RAM_900020;
	cycles((side == 0u) ? 26 : 24);
	if (side != 0u)
	{
		target = 0x900200u;
		cycles(12);
	}
	cycles((entry < 0xAu) ? 18 : 16);
	if (entry >= 0xAu)
	{
		table = 0x10u;
		cycles(8);
	}
	table = (uint16_t)(int8_t)table;
	set_low_byte(table, table * 2u);
	uint32_t record = player_colour_table_ADDRESS + (int16_t)TABLE16(player_colour_table, (uint32_t)(int16_t)table);
	entry = (uint16_t)(int8_t)entry;
	record += (int16_t)DATA16(record + (int16_t)((entry & ~0xFFu) | (uint8_t)(entry * 2u)));
	uint16_t rows = (uint16_t)(DATA16(record) - 1u);
	record += 2u;
	cycles(88);
	uint16_t longs = 0;
	uint32_t merged = 0;
	uint16_t rows_left = 0;
	do
	{
		longs = 7u;
		cycles(8);
		uint16_t longs_left = 0;
		do
		{
			merged = (io_read32(target) & ~0xFFF0FFFu) | DATA32(record);
			io_write32(target, merged);
			longs_left = longs - 1u;
			longs = longs_left;
			record += 4u;
			target += 4u;
			cycles((longs_left != 0xFFFFu) ? 64 : 68);
		} while (longs_left != 0xFFFFu);
		rows_left = rows - 1u;
		rows = rows_left;
		cycles((rows_left != 0xFFFFu) ? 10 : 14);
	} while (rows_left != 0xFFFFu);
	cycles(16);
	set_low_word(p_count, longs);
	entry_word = merged;
	set_low_word(table_index, table);
}

/* The player's colour record of the colour table 0x0BFAF2: its character's list (0x10's, Akuma's, where
   char_akuma is set), entry colour. The test's charges are the caller's. */
static uint32_t colour_record(ram_ptr<struct player> player, uint32_t cycles_not_akuma, uint32_t cycles_akuma)
{
	uint16_t character = player->character;
	const uint8_t akuma = player->char_akuma;

	cycles((akuma == 0u) ? cycles_not_akuma : cycles_akuma);
	if (akuma != 0u)
	{
		character = 0x10u;
		cycles(8);
	}
	character = (uint8_t)(character * 2u);
	const uint32_t list = player_colour_table_ADDRESS + (int16_t)player_colour_table[character / 2u];
	return list + (int16_t)DATA16(list + (uint8_t)(player->colour * 2u));
}

/* Loads player 1's colours (colour_record) into the graphics RAM at 0x900020. */
void player1_colours_load(void)
{
	uint32_t ignored = 0, ignored_2 = 0;

	const uint32_t record = colour_record(players[0], 50, 48);
	cycles(90);
	gfxram::record_block_copy(record, GFX_RAM_900020, ignored, ignored_2);
}

/* Loads both players' colours (colour_record) into the graphics RAM at 0x900020 and 0x900200. 'outer_left' the
   copy's record loop end (0xFFFF) in its low word (the original's D1). 'inner_left' the copy's longword loop end
   (0xFFFF) in its low word (the original's D2). */
void player_colours_load(uint32_t &outer_left, uint32_t &inner_left)
{
	outer_left = 0; inner_left = 0; uint32_t ignored = 0, ignored_2 = 0;

	const uint32_t record1 = colour_record(players[0], 50, 48);
	cycles(98);
	gfxram::record_block_copy(record1, GFX_RAM_900020, ignored, ignored_2);
	const uint32_t record2 = colour_record(players[1], 46, 44);
	cycles(80);
	gfxram::record_block_copy(record2, 0x900200u, outer_left, inner_left);
}

/* Copies the linked board's two palette records (0x40 bytes a board, by link_board_id) of the palettes at
   `palettes` to `first` and `second` in the graphics RAM, brightened; returns the second's offset. */
static uint16_t board_palettes_load(uint32_t palettes, uint32_t first, uint32_t second)
{
	const uint16_t offset = (uint16_t)((uint32_t)link_board_id << 6);

	cycles(84);
	copy_record_raise_bright(palettes + offset, first);
	cycles(42);
	copy_record_raise_bright(palettes + (uint16_t)(offset + 0x20u), second);
	return (uint16_t)(offset + 0x20u);
}

/* Loads the linked board's two palettes of 0x0C64CA into the graphics RAM at 0x900380 and 0x9003A0. */
void palette_pair_brighten_load(void)
{
	board_palettes_load(0xC64CAu, 0x900380u, 0x9003A0u);
}

/* Loads the palette rows 'first_row' at 0x9002E0 and 'second_row' at 0x900300 (palette_row_bright_load); returns
   the second row's offset. 'first_row' the palette row loaded at 0x9002E0 (the original's D0). 'second_row' the
   palette row loaded at 0x900300 (the original's D1). 'row_offset' the register word the rows go in, its high
   word kept in the offsets (the original's D2). */
uint32_t palette_rows_pair_load(uint8_t first_row, uint8_t second_row, uint32_t row_offset)
{
	uint32_t row_word = row_offset;
	set_low_byte(row_word, first_row);
	cycles(34);
	row_word = palette_row_bright_load(row_word, 0x9002E0u);
	set_low_byte(row_word, second_row);
	cycles(16);
	return palette_row_bright_load(row_word, 0x900300u);
}

/* Copies palette row 'row' (its low nibble; 0x20 bytes each, from 0x0C64CA) to 'target', brightened; returns the row's
   offset. 'target' where in the graphics RAM the row goes (the original's A1). 'row' the palette row in its low
   nibble; its offset out (the original's D2). */
uint32_t palette_row_bright_load(uint32_t row, uint32_t target)
{
	row = row & ~0xFFF0u;
	set_low_word(row, row << 5);
	cycles(54);
	copy_record_raise_bright(0xC64CAu + (uint16_t)row, target);
	return row;
}

/* Loads the linked board's two palettes of 0x0C65CA into the graphics RAM at 0x9001E0 and 0x9001C0; returns
   the second's offset. */
uint32_t palette_pair_brighten_load_b(void)
{
	return board_palettes_load(0xC65CAu, 0x9001E0u, 0x9001C0u);
}

/* Loads the linked board's two palettes of 0x0C63CA into the graphics RAM at 0x900240 and 0x900260. */
void linked_side_palettes_load(void)
{
	board_palettes_load(0xC63CAu, 0x900240u, 0x900260u);
}

/* The overlay's sprite pass: arms it (sprite_pass_armed, sprite_pass_done), fills scroll 1's column 5, and
   orders the objects into the sprite list at 0x708FA8 (0x1F4 entries, slots from 0x2C0; sprite::order_a0),
   clearing the rest of the list; returns what the pass's tail hands back (the original's D0). 'origin_y' the
   screen y of the last object emitted (the original's D1). 'attributes' the sprite attribute word of the last object
   emitted (the original's D2). 'tile_count' the emitted frame's tile count (the original's D3). 'scratch' the
   emitter's scratch (the original's D4). 'queue_stack' where the last draw queue's stack stopped (the original's
   A4). */
uint32_t overlay_announce_sprite_pass(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t draw_y = origin_y;
	uint32_t attr_word = attributes;
	uint32_t pass_value = 5u;

	sprite_pass_armed = 0xFFu;
	sprite_pass_done = 1u;
	cycles(54);
	scroll1_column_fill((uint16_t)pass_value, draw_y, attr_word);
	uint32_t list = 0x708FA8u;
	uint32_t entries = 0x1F4u;
	sprite_slot_cursor = 0x2C0u;
	cycles(54);
	sprite::order_a0(pass_value, draw_y, attr_word, tile_count, scratch, entries, list, queue_stack);
	cycles(18);
	pass_value = sprite::list_clear(pass_value, (uint16_t)entries, list);
	cycles(10);
	const uint32_t pass_result = sprite::pass_tail(pass_value);
	set_low_word(origin_y, draw_y);
	set_low_word(attributes, attr_word);
	return pass_result;
}

/* overlay_announce_sprite_pass with sprite::order_c0's order. (The original hands list_clear and pass_tail
   the column's 5, not what they return.) 'origin_y' the screen y of the last object emitted (the original's
   D1). 'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the
   emitted frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'queue_stack'
   where the last draw queue's stack stopped (the original's A4). */
void overlay_announce_sprite_pass_b(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t draw_y = origin_y;
	uint32_t attr_word = attributes;
	const uint32_t column = 5u;

	sprite_pass_armed = 0xFFu;
	sprite_pass_done = 1u;
	cycles(54);
	scroll1_column_fill((uint16_t)column, draw_y, attr_word);
	uint32_t list = 0x708FA8u;
	uint32_t entries = 0x1F4u;
	sprite_slot_cursor = 0x2C0u;
	cycles(54);
	sprite::order_c0(draw_y, attr_word, tile_count, scratch, entries, list, queue_stack);
	cycles(18);
	sprite::list_clear(column, (uint16_t)entries, list);
	cycles(10);
	sprite::pass_tail(column);
	set_low_word(origin_y, draw_y);
	set_low_word(attributes, attr_word);
}

/* Emits the objects of one draw queue through emit_object: its count (count_address) and stack pointer
   (sp_address) are kept first in their copies (count_save_address, sp_save_address), then each object address
   the queue's stack holds is popped and emitted, the count going down to 0. The count also goes to 'origin_x': its
   whole where `count_whole` (class 8's queue 1, as the original has it), else its low byte. 'origin_x' the screen
   x of the last object emitted (the queue count before) (the original's D0). 'origin_y' the screen y of the last
   object emitted (the original's D1). 'attributes' the sprite attribute word of the last object emitted (the
   original's D2). 'tile_count' the emitted frame's tile count (the original's D3). 'scratch' the emitter's scratch
   (the original's D4). 'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next sprite
   slot of the list (the original's A0). 'queue_stack' where the draw queue's stack stopped (the original's A4). */
static void draw_queue_emit(uint32_t count_address, uint32_t count_save_address, uint32_t sp_address, uint32_t sp_save_address, bool count_whole, uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	uint32_t stack = queue_stack;

	RAM8(count_save_address) = RAM8(count_address);
	RAM16(sp_save_address) = RAM16(sp_address);
	const uint8_t count = RAM8(count_address);
	if (count_whole)
		origin_x = count;
	else
		set_low_byte(origin_x, count);
	cycles((count == 0u) ? 62 : 60);
	if (count != 0u)
	{
		stack = (int16_t)RAM16(sp_address);
		cycles(12);
		uint8_t left = 0;
		do
		{
			const uint32_t object = (int16_t)mem_read16(stack);
			stack += 2u;
			cycles(26);
			emit_object(pointer_to(object), origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot);
			left = RAM8(count_address);
			RAM8(count_address) = left - 1u;
			cycles((left != 1u) ? 26 : 24);
		} while (left != 1u);
		RAM16(sp_address) = stack;
		cycles(12);
	}
	cycles(16);
	queue_stack = stack;
}

/* Emits class 4's draw queue 0 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool0_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj4_queue0_count_ADDRESS, obj4_queue0_count_save_ADDRESS, obj4_queue0_sp_ADDRESS, obj4_queue0_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 8's draw queue 0 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool2_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj8_queue0_count_ADDRESS, obj8_queue0_count_save_ADDRESS, obj8_queue0_sp_ADDRESS, obj8_queue0_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 8's draw queue 1 (draw_queue_emit; its count in the whole of 'origin_x'). 'origin_x' the screen x of the last
   object emitted (the queue count before) (the original's D0). 'origin_y' the screen y of the last object emitted
   (the original's D1). 'attributes' the sprite attribute word of the last object emitted (the original's D2).
   'tile_count' the emitted frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's
   D4). 'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list
   (the original's A0). 'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool3_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj8_queue1_count_ADDRESS, obj8_queue1_count_save_ADDRESS, obj8_queue1_sp_ADDRESS, obj8_queue1_sp_save_ADDRESS, true, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 8's draw queue 2 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool4_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj8_queue2_count_ADDRESS, obj8_queue2_count_save_ADDRESS, obj8_queue2_sp_ADDRESS, obj8_queue2_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 8's draw queue 3 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool5_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj8_queue3_count_ADDRESS, obj8_queue3_count_save_ADDRESS, obj8_queue3_sp_ADDRESS, obj8_queue3_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 8's draw queue 4 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool6_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj8_queue4_count_ADDRESS, obj8_queue4_count_save_ADDRESS, obj8_queue4_sp_ADDRESS, obj8_queue4_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 8's draw queue 5 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool7_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj8_queue5_count_ADDRESS, obj8_queue5_count_save_ADDRESS, obj8_queue5_sp_ADDRESS, obj8_queue5_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 8's draw queue 6 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool8_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj8_queue6_count_ADDRESS, obj8_queue6_count_save_ADDRESS, obj8_queue6_sp_ADDRESS, obj8_queue6_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 8's draw queue 7 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool9_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj8_queue7_count_ADDRESS, obj8_queue7_count_save_ADDRESS, obj8_queue7_sp_ADDRESS, obj8_queue7_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 6's draw queue 0 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool10_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj6_queue0_count_ADDRESS, obj6_queue0_count_save_ADDRESS, obj6_queue0_sp_ADDRESS, obj6_queue0_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits class 6's draw queue 1 (draw_queue_emit). 'origin_x' the screen x of the last object emitted (the queue
   count before) (the original's D0). 'origin_y' the screen y of the last object emitted (the original's D1).
   'attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the emitted
   frame's tile count (the original's D3). 'scratch' the emitter's scratch (the original's D4). 'slots_left' the
   sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'queue_stack' where the draw queue's stack stopped (the original's A4). */
void obj_pool11_head(uint32_t &origin_x, uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &queue_stack)
{
	draw_queue_emit(obj6_queue1_count_ADDRESS, obj6_queue1_count_save_ADDRESS, obj6_queue1_sp_ADDRESS, obj6_queue1_sp_save_ADDRESS, false, origin_x, origin_y, attributes, tile_count, scratch, slots_left, slot, queue_stack);
}

/* Emits the record a player carries (Vega's claw: the tiles at record_data_ptr, placed record_dx and
   record_dy from the player), where the player is in play, on screen, with record_probe_latch and claw_flag
   set: its tile count takes slots of sprite_slot_cursor (nothing where too few are left or no sprite of the
   list 'slots_left' is), its attributes take the player's palette (0x01, 0x10 for player 2) and flips (the animation
   record's flip_bits, and the sprite list's), and its tiles go out by emit_object_tiles_a, or
   emit_object_tiles_b where the record's first word is negative. 'draw_x' the screen origin x of the last object
   emitted (the original's D0). 'draw_y' the screen y of the last object emitted (the original's D1).
   'sprite_attributes' the sprite attribute word of the last object emitted (the original's D2). 'tile_count' the
   emitted record's tile count (the original's D3). 'emit_scratch' the emitter's scratch (the original's D4).
   'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the
   original's A0). */
void emit_claw(ram_ptr<struct player> player, uint32_t &draw_x, uint32_t &draw_y, uint32_t &sprite_attributes, uint32_t &tile_count, uint32_t &emit_scratch, uint32_t &slots_left, uint32_t &slot)
{
	const uint8_t status = player->obj_status;
	cycles((status == 0u) ? 22 : 24);
	if (status == 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t onscreen = player->onscreen;
	cycles((onscreen == 0u) ? 22 : 24);
	if (onscreen == 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t latch = player->record_probe_latch;
	cycles((latch == 0u) ? 22 : 24);
	if (latch == 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t claw = player->claw_flag;
	cycles((claw == 0u) ? 22 : 24);
	if (claw == 0u)
	{
		cycles(16);
		return;
	}

	uint32_t origin_y = draw_y;
	uint32_t attributes = sprite_attributes;
	uint32_t count = tile_count;
	uint32_t scratch = emit_scratch;
	uint32_t slots = slots_left;
	const auto put_back = [&]()
	{
		set_low_word(draw_y, origin_y);
		set_low_word(sprite_attributes, attributes);
		tile_count = count;
		emit_scratch = scratch;
		set_low_word(slots_left, slots);
	};

	sprite_dx = player->record_dx;
	sprite_dx = 0u - sprite_dx;
	sprite_dy = player->record_dy;
	sprite_dy = 0u - sprite_dy;
	uint32_t record = player->record_data_ptr;
	sprite_y_bits = 0u;
	cycles(122);
	draw_x = screen_origin_pick(player, origin_y);
	const rom_ptr<struct anim_record> anim_record = rom_pointer(player->anim_ptr);
	set_low_word(count, mem_read16(record));
	const uint16_t tiles = count & 0x7FFFu;
	set_low_word(count, tiles);
	record += 2u;
	cycles((tiles == 0u) ? 42 : 44);
	if (tiles == 0u)
	{
		cycles(16);
		put_back();
		return;
	}
	const uint16_t cursor = sprite_slot_cursor;
	cycles((cursor < (uint16_t)count) ? 26 : 28);
	if (cursor < (uint16_t)count)
	{
		cycles(16);
		put_back();
		return;
	}
	sprite_slot_cursor = (uint16_t)(cursor - count);
	cycles((uint16_t)slots == 0u ? 26 : 28);
	if ((uint16_t)slots == 0u)
	{
		cycles(16);
		put_back();
		return;
	}
	attributes = mem_read16(record);
	set_low_word(scratch, 1u);
	const uint8_t index = player->index;
	record += 2u;
	cycles((index == PLAYER_1) ? 38 : 36);
	if (index != PLAYER_1)
	{
		set_low_word(scratch, 0x10u);
		cycles(8);
	}
	attributes = (uint16_t)((attributes & ~0x1Fu) | scratch);
	set_low_word(scratch, attributes);
	/* A block size in the attributes' high byte: one block. */
	const uint16_t block_size = scratch & 0xFF00u;
	cycles((block_size == 0u) ? 34 : 32);
	if (block_size != 0u)
	{
		count = 1u;
		cycles(4);
	}
	set_low_word(count, count - 1u);
	set_low_word(scratch, mem_read16(record));
	record += 6u;
	cycles(38);
	const uint32_t frame = frame_lookup((uint16_t)scratch);
	set_low_byte(scratch, anim_record->flip_bits);
	const uint16_t flips = scratch & 3u;
	set_low_word(scratch, flips);
	cycles((flips == 0u) ? 30 : 28);
	if (flips != 0u)
	{
		set_low_word(scratch, scratch << 5);
		attributes = (uint16_t)(attributes ^ scratch);
		set_low_word(scratch, anim_record->y_adjust);
		scratch = scratch & ~0xFF00u;
		sprite_dy += scratch;
		cycles(56);
	}
	set_low_word(scratch, player->draw_offset_x);
	sprite_dx -= scratch;
	set_low_word(scratch, mem_read16(ANIM_RECORD(player->anim_ptr)->sprite_list + 2u));
	scratch = scratch & ~0xFFFCu;
	set_low_word(scratch, scratch << 5);
	attributes = (uint16_t)(attributes ^ scratch);
	const uint16_t first_word = mem_read16(record - 0xAu);
	cycles((int16_t)first_word >= 0 ? 122 : 124);
	if ((int16_t)first_word >= 0)
		emit_object_tiles_a((uint16_t)draw_x, player, record, frame, origin_y, attributes, scratch, slots, slot, count);
	else
	{
		attributes = attributes & ~0x1Fu;
		cycles(18);
		emit_object_tiles_b((uint16_t)draw_x, player, record, frame, origin_y, attributes, scratch, slots, slot, count);
	}
	put_back();
}

/* The placement of an emitted record, shared by emit_object's two kinds of record: a 0x3FFF word first sets
   sprite_y_bits (0x2000); sprite_dx and sprite_dy are the record's; the animation record's flip bits (+0x13)
   flip the attributes, a vertical flip moving sprite_dy by the byte at +0x14 (the high byte of its
   y_adjust); the record is left at the frame's tiles (the sprite list's + 0x0A, 2 more with the y bits) and
   sprite_dx moved back by the draw offset. */
static void emitted_record_place(ram_ptr<struct player> owner, uint32_t &record, uint32_t &attributes, uint32_t &scratch)
{
	sprite_y_bits = 0u;
	const uint16_t marker = mem_read16(record);
	cycles((marker != 0x3FFFu) ? 38 : 36);
	if (marker == 0x3FFFu)
	{
		sprite_y_bits = 0x2000u;
		record += 2u;
		cycles(24);
	}
	sprite_dx = mem_read16(record);
	sprite_dy = mem_read16(record + 2u);
	const uint32_t anim_record = owner->anim_ptr;
	set_low_byte(scratch, mem_read8(anim_record + 0x13u));
	const uint16_t flips = scratch & 3u;
	set_low_word(scratch, flips);
	cycles((flips == 0u) ? 78 : 76);
	if (flips != 0u)
	{
		set_low_word(scratch, scratch << 5);
		attributes = (uint16_t)(attributes ^ scratch);
		set_low_byte(scratch, mem_read8(anim_record + 0x14u));
		sprite_dy += scratch;
		cycles(56);
	}
	record = mem_read32(anim_record + 4u) + 0xAu;
	const uint16_t y_bits = sprite_y_bits;
	cycles((y_bits == 0u) ? 46 : 44);
	if (y_bits != 0u)
	{
		record += 2u;
		cycles(8);
	}
	set_low_word(scratch, owner->draw_offset_x);
	sprite_dx -= scratch;
}

/* Emits a player or an object ('owner') into the sprite list from its frame's sprite list (the animation record's
   sprite_list): its tile count (the list's first word) takes slots of sprite_slot_cursor (nothing where too
   few are left or no sprite of the list 'slots_left' is). A negative count marks a record with its own palette
   (attributes 0xE0 of its word; an object, obj_class set, with a palette override of 0x01-0x7F adds its
   palette), out by emit_object_tiles_b. Otherwise the record's attribute word (a block size in its high byte
   makes it one block) goes out by emit_object_tiles_a, a player's (obj_class 0) palette made its own (0x01, 0x10
   for player 2) unless it is 0x09, 0x0F or 0x11 (0x11 becoming 0x06). In debug mode with debug switch 0x02 the
   original calls an empty function first. 'owner' the player or object emitted (the original's A1). 'draw_x' the
   screen origin x of the last object emitted (the original's D0). 'draw_y' the screen y of the last object emitted
   (the original's D1). 'sprite_attributes' the sprite attribute word of the last object emitted (the original's D2).
   'tile_count' the emitted record's tile count (the original's D3). 'emit_scratch' the emitter's scratch (the
   original's D4). 'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of
   the list (the original's A0). */
void emit_object(ram_ptr<struct player> owner, uint32_t &draw_x, uint32_t &draw_y, uint32_t &sprite_attributes, uint32_t &tile_count, uint32_t &emit_scratch, uint32_t &slots_left, uint32_t &slot)
{
	uint32_t attributes = sprite_attributes;
	uint32_t count = tile_count;
	uint32_t scratch = emit_scratch;
	uint32_t slots = slots_left;
	uint32_t origin_x = 0, origin_y = 0;
	const auto put_back = [&]()
	{
		draw_x = origin_x;
		set_low_word(draw_y, origin_y);
		set_low_word(sprite_attributes, attributes);
		tile_count = count;
		emit_scratch = scratch;
		set_low_word(slots_left, slots);
	};

	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_a;
		cycles((switches & 2u) == 0u ? 26 : 24);
		if ((switches & 2u) != 0u)
		{
			cycles(18);
			emit_object_nop();
		}
	}
	cycles(18);
	origin_x = screen_origin_pick(owner, origin_y);
	uint32_t record = mem_read32(owner->anim_ptr + 4u);
	const uint16_t first_word = mem_read16(record);
	set_low_word(count, first_word);
	record += 2u;
	cycles((first_word == 0u) ? 50 : 52);
	if (first_word == 0u)
	{
		cycles(16);
		put_back();
		return;
	}
	const bool own_palette = first_word >> 15;
	cycles(own_palette ? 10 : 12);
	if (own_palette)
	{
		count = count & ~0x8000u;
		const uint16_t cursor = sprite_slot_cursor;
		cycles((cursor < (uint16_t)count) ? 34 : 36);
		if (cursor < (uint16_t)count)
		{
			cycles(16);
			put_back();
			return;
		}
		sprite_slot_cursor = (uint16_t)(cursor - count);
		cycles((uint16_t)slots == 0u ? 26 : 28);
		if ((uint16_t)slots == 0u)
		{
			cycles(16);
			put_back();
			return;
		}
		set_low_word(count, count - 1u);
		attributes = mem_read16(record) & 0xE0u;
		record += 2u;
		set_low_word(scratch, mem_read16(record));
		record += 2u;
		cycles(46);
		const uint32_t frame = frame_lookup((uint16_t)scratch);
		emitted_record_place(owner, record, attributes, scratch);
		const uint8_t obj_class = owner->obj_class;
		cycles((obj_class == 0u) ? 50 : 48);
		if (obj_class != 0u)
		{
			const uint8_t palette_override = owner->palette_override;
			cycles((palette_override == 0u) ? 22 : 20);
			if (palette_override != 0u)
			{
				const bool negative = palette_override >> 7;
				cycles(negative ? 10 : 8);
				if (!negative)
				{
					attributes = attributes | owner->palette;
					cycles(20);
				}
			}
		}
		emit_object_tiles_b((uint16_t)origin_x, owner, record, frame, origin_y, attributes, scratch, slots, slot, count);
		put_back();
		return;
	}
	const uint16_t cursor = sprite_slot_cursor;
	cycles((cursor < (uint16_t)count) ? 26 : 28);
	if (cursor < (uint16_t)count)
	{
		cycles(16);
		put_back();
		return;
	}
	sprite_slot_cursor = (uint16_t)(cursor - count);
	cycles((uint16_t)slots == 0u ? 26 : 28);
	if ((uint16_t)slots == 0u)
	{
		cycles(16);
		put_back();
		return;
	}
	attributes = mem_read16(record);
	set_low_word(scratch, attributes);
	const uint16_t block_size = scratch & 0xFF00u;
	record += 2u;
	cycles((block_size == 0u) ? 30 : 28);
	if (block_size != 0u)
	{
		count = 1u;
		cycles(4);
	}
	set_low_word(count, count - 1u);
	set_low_word(scratch, mem_read16(record));
	record += 2u;
	cycles(30);
	const uint32_t frame = frame_lookup((uint16_t)scratch);
	emitted_record_place(owner, record, attributes, scratch);
	const uint8_t obj_class = owner->obj_class;
	cycles((obj_class != 0u) ? 50 : 48);
	if (obj_class == 0u)
	{
		set_low_word(scratch, attributes);
		scratch = scratch & ~0xFFE0u;
		cycles((uint16_t)scratch == 9u ? 30 : 28);
		if ((uint16_t)scratch != 9u)
		{
			cycles((uint16_t)scratch == 0xFu ? 18 : 16);
			if ((uint16_t)scratch != 0xFu)
			{
				cycles((uint16_t)scratch != 0x11u ? 18 : 16);
				if ((uint16_t)scratch != 0x11u)
				{
					set_low_word(scratch, 1u);
					const uint8_t index = owner->index;
					cycles((index == PLAYER_1) ? 30 : 28);
					if (index != PLAYER_1)
					{
						set_low_word(scratch, 0x10u);
						cycles(8);
					}
				}
				else
				{
					set_low_word(scratch, 6u);
					cycles(18);
				}
			}
		}
		attributes = (uint16_t)((attributes & ~0x1Fu) | scratch);
		cycles(12);
	}
	emit_object_tiles_a((uint16_t)origin_x, owner, record, frame, origin_y, attributes, scratch, slots, slot, count);
	put_back();
}

/* Puts a player's or an object's tiles into the sprite list, from `entry` ('slot') down 8 bytes a sprite: the
   attributes take its palette where its palette_override is 0x01-0x7F, its facing flips them in x, and by
   their flips (0x20 in x, 0x40 in y) the frame's tile offsets (`frame`, x then y) are mirrored. The record's
   words: 0 skips a tile, 0xF000 makes a block of tiles (its size from emit_object_tiles_data, its attribute
   word, its offsets by the block's size), 0xF200 gives an offset (sprite_x_offset, sprite_y_offset) to the next
   sprite, 0xFFxx skips xx of the frame's tiles, any other is a tile number. A sprite is four words: x (with the
   tile bank's sprite_x_bits), y (masked, with sprite_y_bits), the tile and the attributes. It ends where the
   list's slots ('slots_left') or the record's count run out. Not flipped with a negative palette_override, the sprites
   are scaled by its palette and the scale table at 0x0C82A4 by its step_index (a position past 0x200 put to
   0). 'draw_y' the screen y the sprites are placed from (the original's D1). 'sprite_attributes' the sprite
   attribute word (the original's D2). 'emit_scratch' the emitter's scratch (the tile word last read) (the original's
   D4). 'slots_left' the sprite slots left in the list (the original's D7). 'slot' the next sprite slot of the list
   (the original's A0). 'p_count' the record's tile count less one in, what is left of it out, in its low word (the
   original's D3). */
void emit_object_tiles_a(uint16_t origin_x, ram_ptr<struct player> player, uint32_t record, uint32_t frame, uint32_t &draw_y, uint32_t &sprite_attributes, uint32_t &emit_scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &p_count)
{
	uint16_t origin_y = (uint16_t)draw_y;
	uint16_t attributes = (uint16_t)sprite_attributes;
	uint16_t count = (uint16_t)p_count;
	uint32_t word = emit_scratch;
	uint16_t slots = (uint16_t)slots_left;
	uint32_t entry = slot;
	uint32_t block = 0, width = 0, height = 0;

	set_low_word(word, player->tile_bank);
	sprite_x_bits = put_bank;
	cycles((uint16_t)word == 0u ? 46 : 44);
	if ((uint16_t)word != 0u)
	{
		sprite_x_bits = word;
		cycles(12);
	}
	const uint8_t palette_override = player->palette_override;
	const bool negative = palette_override >> 7;
	cycles((palette_override == 0u) ? 22 : 20);
	if (palette_override != 0u)
	{
		cycles(negative ? 10 : 8);
		if (!negative)
		{
			attributes = (attributes & ~0x1Fu) | player->palette;
			cycles(20);
		}
	}
	set_low_byte(word, player->facing);
	word = word & ~0xFFFCu;
	set_low_word(word, word << 5);
	attributes ^= word;
	cycles((attributes & 0x20u) != 0u ? 60 : 62);
	if ((attributes & 0x20u) != 0u)
	{
		width = (uint16_t)(((attributes & 0xF00u) >> 4) + 0x10u);
		cycles((attributes & 0x40u) != 0u ? 54 : 56);
		if ((attributes & 0x40u) != 0u)
		{
			/* Flipped in x and in y. */
			origin_x += sprite_dx;
			origin_y -= sprite_dy;
			height = (uint16_t)(((attributes & ~0xFFFu) >> 8) + 0x10u);
			cycles(66);
			for (;;)
			{
				set_low_word(word, mem_read16(record));
				cycles(((uint16_t)word != 0u) ? 18 : 16);
				if ((uint16_t)word == 0u)
				{
					record += 2u;
					frame += 4u;
					cycles(26);
					continue;
				}
				cycles((uint16_t)word == 0xF000u ? 18 : 20);
				if ((uint16_t)word == 0xF000u)
				{
					sprite_tile = attributes;
					record += 2u;
					block = (word & ~0xFFFFu) | mem_read16(record);
					attributes = (uint16_t)((attributes & 0xFFu) | block);
					set_low_word(block, (uint16_t)block >> 8);
					word = (block & ~0xFFu) | emit_object_tiles_data[(uint16_t)block];
					count -= word;
					width = (width << 16) | (width >> 16);
					set_low_word(width, attributes);
					width = width & ~0xF0FFu;
					set_low_word(width, (uint16_t)width >> 4);
					set_low_word(width, width + 0x10u);
					height = (height << 16) | (height >> 16);
					set_low_word(height, attributes);
					height = height & ~0xFFFu;
					set_low_word(height, (uint16_t)height >> 8);
					set_low_word(height, height + 0x10u);
					set_low_word(word, mem_read16(frame));
					set_low_word(word, 0u - word);
					set_low_word(word, word - width);
					set_low_word(word, word + origin_x);
					set_low_word(word, word - sprite_x_offset);
					word = word & ~0xFC00u;
					word = word | sprite_x_bits;
					io_write16(entry, word);
					entry += 2u;
					frame += 2u;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, 0u - word);
					set_low_word(word, word - height);
					set_low_word(word, word + origin_y);
					set_low_word(word, word - sprite_y_offset);
					word = word & (sprite_y_mask | 0xFFFF0000u);
					word = word | sprite_y_bits;
					io_write16(entry, word);
					entry += 2u;
					record += 2u;
					io_write16(entry, mem_read16(record));
					entry += 2u;
					io_write16(entry, attributes);
					attributes = sprite_tile;
					width = (width << 16) | (width >> 16);
					height = (height << 16) | (height >> 16);
					record += 2u;
					set_low_word(word, mem_read16(record));
					set_low_word(word, word << 2);
					frame = frame + 2u + (int16_t)word;
					sprite_x_offset = 0u;
					sprite_y_offset = 0u;
					slots = (uint16_t)(slots - 1u);
					record += 2u;
					entry = entry + 2u - 0x10u;
					cycles((slots == 0u) ? 436 : 438);
					if (slots == 0u)
						break;
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count != 0xFFFFu)
						continue;
					break;
				}
				cycles((uint16_t)word != 0xF200u ? 18 : 16);
				if ((uint16_t)word == 0xF200u)
				{
					sprite_x_offset = mem_read16(record + 2u);
					sprite_y_offset = mem_read16(record + 4u);
					record += 6u;
					cycles(58);
					continue;
				}
				word = word & ~0xFFu;
				cycles((uint16_t)word != 0xFF00u ? 26 : 24);
				if ((uint16_t)word == 0xFF00u)
				{
					set_low_word(word, mem_read16(record));
					word = word & ~0xFF00u;
					set_low_word(word, word << 2);
					frame += (uint16_t)word;
					record += 2u;
					cycles(48);
					continue;
				}
				set_low_word(word, mem_read16(frame));
				set_low_word(word, 0u - word);
				set_low_word(word, word - width);
				set_low_word(word, word + origin_x);
				set_low_word(word, word - sprite_x_offset);
				word = word & ~0xFC00u;
				word = word | sprite_x_bits;
				io_write16(entry, word);
				frame += 2u;
				set_low_word(word, mem_read16(frame));
				set_low_word(word, 0u - word);
				set_low_word(word, word - height);
				set_low_word(word, word + origin_y);
				set_low_word(word, word - sprite_y_offset);
				word = word & (sprite_y_mask | 0xFFFF0000u);
				word = word | sprite_y_bits;
				entry += 2u;
				io_write16(entry, word);
				entry += 2u;
				io_write16(entry, mem_read16(record));
				record += 2u;
				entry += 2u;
				io_write16(entry, attributes);
				sprite_x_offset = 0u;
				sprite_y_offset = 0u;
				slots = (uint16_t)(slots - 1u);
				frame += 2u;
				entry = entry + 2u - 0x10u;
				cycles((slots == 0u) ? 206 : 208);
				if (slots == 0u)
					break;
				count = (uint16_t)(count - 1u);
				cycles((count != 0xFFFFu) ? 10 : 14);
				if (count == 0xFFFFu)
					break;
			}
			cycles(16);
		}
		else
		{
			/* Flipped in x. */
			origin_x += sprite_dx;
			origin_y += sprite_dy;
			cycles(24);
			for (;;)
			{
				set_low_word(word, mem_read16(record));
				cycles(((uint16_t)word != 0u) ? 18 : 16);
				if ((uint16_t)word == 0u)
				{
					record += 2u;
					frame += 4u;
					cycles(26);
					continue;
				}
				cycles((uint16_t)word == 0xF000u ? 18 : 20);
				if ((uint16_t)word == 0xF000u)
				{
					sprite_tile = attributes;
					record += 2u;
					block = (word & ~0xFFFFu) | mem_read16(record);
					attributes = (uint16_t)((attributes & 0xFFu) | block);
					set_low_word(block, (uint16_t)block >> 8);
					word = (block & ~0xFFu) | emit_object_tiles_data[(uint16_t)block];
					count -= word;
					width = (width << 16) | (width >> 16);
					set_low_word(width, attributes);
					width = width & ~0xF0FFu;
					set_low_word(width, (uint16_t)width >> 4);
					set_low_word(width, width + 0x10u);
					set_low_word(word, mem_read16(frame));
					set_low_word(word, 0u - word);
					set_low_word(word, word - width);
					set_low_word(word, word + origin_x);
					set_low_word(word, word - sprite_x_offset);
					word = word & ~0xFC00u;
					word = word | sprite_x_bits;
					io_write16(entry, word);
					entry += 2u;
					frame += 2u;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, word + origin_y);
					set_low_word(word, word + sprite_y_offset);
					word = word & (sprite_y_mask | 0xFFFF0000u);
					word = word | sprite_y_bits;
					io_write16(entry, word);
					entry += 2u;
					record += 2u;
					io_write16(entry, mem_read16(record));
					entry += 2u;
					io_write16(entry, attributes);
					attributes = sprite_tile;
					width = (width << 16) | (width >> 16);
					record += 2u;
					set_low_word(word, mem_read16(record));
					set_low_word(word, word << 2);
					frame = frame + 2u + (int16_t)word;
					sprite_x_offset = 0u;
					sprite_y_offset = 0u;
					slots = (uint16_t)(slots - 1u);
					record += 2u;
					entry = entry + 2u - 0x10u;
					cycles((slots == 0u) ? 378 : 380);
					if (slots == 0u)
						break;
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count != 0xFFFFu)
						continue;
					break;
				}
				cycles((uint16_t)word != 0xF200u ? 18 : 16);
				if ((uint16_t)word == 0xF200u)
				{
					sprite_x_offset = mem_read16(record + 2u);
					sprite_y_offset = mem_read16(record + 4u);
					record += 6u;
					cycles(58);
					continue;
				}
				word = word & ~0xFFu;
				cycles((uint16_t)word != 0xFF00u ? 26 : 24);
				if ((uint16_t)word == 0xFF00u)
				{
					set_low_word(word, mem_read16(record));
					word = word & ~0xFF00u;
					set_low_word(word, word << 2);
					frame += (uint16_t)word;
					record += 2u;
					cycles(48);
					continue;
				}
				set_low_word(word, mem_read16(frame));
				set_low_word(word, 0u - word);
				set_low_word(word, word - width);
				set_low_word(word, word + origin_x);
				set_low_word(word, word - sprite_x_offset);
				word = word & ~0xFC00u;
				word = word | sprite_x_bits;
				io_write16(entry, word);
				frame += 2u;
				set_low_word(word, mem_read16(frame));
				set_low_word(word, word + origin_y);
				set_low_word(word, word + sprite_y_offset);
				word = word & (sprite_y_mask | 0xFFFF0000u);
				word = word | sprite_y_bits;
				entry += 2u;
				io_write16(entry, word);
				entry += 2u;
				io_write16(entry, mem_read16(record));
				record += 2u;
				entry += 2u;
				io_write16(entry, attributes);
				sprite_x_offset = 0u;
				sprite_y_offset = 0u;
				slots = (uint16_t)(slots - 1u);
				frame += 2u;
				entry = entry + 2u - 0x10u;
				cycles((slots == 0u) ? 198 : 200);
				if (slots == 0u)
					break;
				count = (uint16_t)(count - 1u);
				cycles((count != 0xFFFFu) ? 10 : 14);
				if (count == 0xFFFFu)
					break;
			}
			cycles(16);
		}
	}
	else
	{
		cycles((attributes & 0x40u) != 0u ? 20 : 22);
		if ((attributes & 0x40u) != 0u)
		{
			/* Flipped in y. */
			origin_x -= sprite_dx;
			origin_y -= sprite_dy;
			height = (uint16_t)(((attributes & ~0xFFFu) >> 8) + 0x10u);
			cycles(66);
			for (;;)
			{
				set_low_word(word, mem_read16(record));
				cycles(((uint16_t)word != 0u) ? 18 : 16);
				if ((uint16_t)word == 0u)
				{
					record += 2u;
					frame += 4u;
					cycles(26);
					continue;
				}
				cycles((uint16_t)word == 0xF000u ? 18 : 20);
				if ((uint16_t)word == 0xF000u)
				{
					sprite_tile = attributes;
					record += 2u;
					block = (word & ~0xFFFFu) | mem_read16(record);
					attributes = (uint16_t)((attributes & 0xFFu) | block);
					set_low_word(block, (uint16_t)block >> 8);
					word = (block & ~0xFFu) | emit_object_tiles_data[(uint16_t)block];
					count -= word;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, word + origin_x);
					set_low_word(word, word + sprite_x_offset);
					word = word & ~0xFC00u;
					word = word | sprite_x_bits;
					io_write16(entry, word);
					entry += 2u;
					frame += 2u;
					set_low_word(word, mem_read16(frame));
					height = (height << 16) | (height >> 16);
					set_low_word(height, attributes);
					height = height & ~0xFFFu;
					set_low_word(height, (uint16_t)height >> 8);
					set_low_word(height, height + 0x10u);
					set_low_word(word, 0u - word);
					set_low_word(word, word - height);
					set_low_word(word, word + origin_y);
					set_low_word(word, word - sprite_y_offset);
					word = word & (sprite_y_mask | 0xFFFF0000u);
					word = word | sprite_y_bits;
					io_write16(entry, word);
					entry += 2u;
					record += 2u;
					io_write16(entry, mem_read16(record));
					entry += 2u;
					io_write16(entry, attributes);
					attributes = sprite_tile;
					height = (height << 16) | (height >> 16);
					record += 2u;
					set_low_word(word, mem_read16(record));
					set_low_word(word, word << 2);
					frame = frame + 2u + (int16_t)word;
					sprite_x_offset = 0u;
					sprite_y_offset = 0u;
					slots = (uint16_t)(slots - 1u);
					record += 2u;
					entry = entry + 2u - 0x10u;
					cycles((slots == 0u) ? 386 : 388);
					if (slots == 0u)
						break;
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count != 0xFFFFu)
						continue;
					break;
				}
				cycles((uint16_t)word != 0xF200u ? 18 : 16);
				if ((uint16_t)word == 0xF200u)
				{
					sprite_x_offset = mem_read16(record + 2u);
					sprite_y_offset = mem_read16(record + 4u);
					record += 6u;
					cycles(58);
					continue;
				}
				word = word & ~0xFFu;
				cycles((uint16_t)word != 0xFF00u ? 26 : 24);
				if ((uint16_t)word == 0xFF00u)
				{
					set_low_word(word, mem_read16(record));
					word = word & ~0xFF00u;
					set_low_word(word, word << 2);
					frame += (uint16_t)word;
					record += 2u;
					cycles(48);
					continue;
				}
				set_low_word(word, mem_read16(frame));
				set_low_word(word, word + origin_x);
				set_low_word(word, word + sprite_x_offset);
				word = word & ~0xFC00u;
				word = word | sprite_x_bits;
				io_write16(entry, word);
				frame += 2u;
				set_low_word(word, mem_read16(frame));
				set_low_word(word, 0u - word);
				set_low_word(word, word - height);
				set_low_word(word, word + origin_y);
				set_low_word(word, word - sprite_y_offset);
				word = word & (sprite_y_mask | 0xFFFF0000u);
				word = word | sprite_y_bits;
				entry += 2u;
				io_write16(entry, word);
				entry += 2u;
				io_write16(entry, mem_read16(record));
				record += 2u;
				entry += 2u;
				io_write16(entry, attributes);
				sprite_x_offset = 0u;
				sprite_y_offset = 0u;
				slots = (uint16_t)(slots - 1u);
				frame += 2u;
				entry = entry + 2u - 0x10u;
				cycles((slots == 0u) ? 198 : 200);
				if (slots == 0u)
					break;
				count = (uint16_t)(count - 1u);
				cycles((count != 0xFFFFu) ? 10 : 14);
				if (count == 0xFFFFu)
					break;
			}
			cycles(16);
		}
		else
		{
			/* Not flipped. */
			origin_x -= sprite_dx;
			origin_y += sprite_dy;
			const uint8_t scale = player->palette_override;
			cycles((int8_t)scale < 0 ? 46 : 48);
			if ((int8_t)scale < 0)
			{
				const uint32_t scale_table = 0xC82A4u + (uint16_t)((uint32_t)player->step_index << 3);
				cycles(48);
				for (;;)
				{
					const uint16_t command = mem_read16(record);
					cycles((command == 0u) ? 18 : 20);
					if (command == 0u)
					{
						record += 2u;
						frame += 4u;
						cycles(26);
						continue;
					}
					const uint16_t palette = player->palette;
					uint16_t scaled = (uint16_t)(mem_read16(frame) + 8u);
					cycles(muls_cycles(palette));
					scaled = (uint16_t)(((int16_t)((uint32_t)scaled * palette) >> 4) + mem_read16(frame) + 8u);
					sprite_scale_x = scaled;
					uint16_t factor = DATA16(scale_table);
					frame += 2u;
					cycles(muls_cycles(factor));
					io_write16(entry, ((int32_t)((uint32_t)(int16_t)scaled * (int16_t)factor) >> 8) + origin_x);
					scaled = sprite_scale_x;
					factor = DATA16(scale_table + 2u);
					cycles(muls_cycles(factor));
					io_write16(entry + 2u, ((int32_t)((uint32_t)(int16_t)scaled * (int16_t)factor) >> 8) + origin_y);
					scaled = (uint16_t)(mem_read16(frame) + 8u);
					cycles(muls_cycles(palette));
					scaled = (uint16_t)(((int16_t)((uint32_t)scaled * palette) >> 4) + mem_read16(frame) + 8u);
					sprite_scale_y = scaled;
					factor = DATA16(scale_table + 4u);
					frame += 2u;
					cycles(muls_cycles(factor));
					io_write16(entry, io_read16(entry) - 8u);
					io_write16(entry, io_read16(entry) + ((int32_t)((uint32_t)(int16_t)scaled * (int16_t)factor) >> 8));
					word = sprite_scale_y;
					factor = DATA16(scale_table + 6u);
					entry += 2u;
					cycles(muls_cycles(factor));
					word = (int32_t)((uint32_t)(int16_t)word * (int16_t)factor) >> 8;
					io_write16(entry, io_read16(entry) - 8u);
					io_write16(entry, io_read16(entry) + word);
					entry += 2u;
					const uint16_t placed_x = io_read16(entry - 4u);
					cycles((placed_x < 0x200u) ? 602 : 600);
					if (placed_x >= 0x200u)
					{
						io_write16(entry - 4u, 0u);
						cycles(16);
					}
					const uint16_t placed_y = io_read16(entry - 2u);
					cycles((placed_y < 0x200u) ? 26 : 24);
					if (placed_y >= 0x200u)
					{
						io_write16(entry - 2u, 0u);
						cycles(16);
					}
					io_write16(entry, mem_read16(record));
					entry += 2u;
					io_write16(entry, attributes);
					entry += 2u;
					set_low_word(word, io_read16(entry - 8u));
					word = word | sprite_x_bits;
					io_write16(entry - 8u, word);
					set_low_word(word, io_read16(entry - 6u));
					word = word | sprite_y_bits;
					io_write16(entry - 6u, word);
					slots = (uint16_t)(slots - 1u);
					record += 2u;
					entry -= 0x10u;
					cycles((slots == 0u) ? 122 : 124);
					if (slots == 0u)
					{
						cycles(16);
						set_low_word(draw_y, origin_y);
						set_low_word(sprite_attributes, attributes);
						set_low_word(p_count, count);
						emit_scratch = word;
						set_low_word(slots_left, slots);
						slot = entry;
						return;
					}
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count == 0xFFFFu)
						break;
				}
				cycles(16);
			}
			else
			{
				for (;;)
				{
					set_low_word(word, mem_read16(record));
					cycles(((uint16_t)word != 0u) ? 18 : 16);
					if ((uint16_t)word == 0u)
					{
						record += 2u;
						frame += 4u;
						cycles(26);
						continue;
					}
					cycles((uint16_t)word == 0xF000u ? 18 : 20);
					if ((uint16_t)word == 0xF000u)
					{
						sprite_tile = attributes;
						record += 2u;
						block = (word & ~0xFFFFu) | mem_read16(record);
						attributes = (uint16_t)((attributes & 0xFFu) | block);
						set_low_word(block, (uint16_t)block >> 8);
						word = (block & ~0xFFu) | emit_object_tiles_data[(uint16_t)block];
						count -= word;
						set_low_word(word, mem_read16(frame));
						set_low_word(word, word + origin_x);
						set_low_word(word, word + sprite_x_offset);
						word = word & ~0xFC00u;
						word = word | sprite_x_bits;
						io_write16(entry, word);
						entry += 2u;
						frame += 2u;
						set_low_word(word, mem_read16(frame));
						set_low_word(word, word + origin_y);
						set_low_word(word, word + sprite_y_offset);
						word = word & (sprite_y_mask | 0xFFFF0000u);
						word = word | sprite_y_bits;
						io_write16(entry, word);
						entry += 2u;
						record += 2u;
						io_write16(entry, mem_read16(record));
						entry += 2u;
						io_write16(entry, attributes);
						attributes = sprite_tile;
						record += 2u;
						set_low_word(word, mem_read16(record));
						set_low_word(word, word << 2);
						frame = frame + 2u + (int16_t)word;
						sprite_x_offset = 0u;
						sprite_y_offset = 0u;
						slots = (uint16_t)(slots - 1u);
						record += 2u;
						entry = entry + 2u - 0x10u;
						cycles((slots == 0u) ? 328 : 326);
						if (slots == 0u)
							break;
						count = (uint16_t)(count - 1u);
						cycles((count != 0xFFFFu) ? 10 : 14);
						if (count != 0xFFFFu)
							continue;
						break;
					}
					cycles((uint16_t)word != 0xF200u ? 18 : 16);
					if ((uint16_t)word == 0xF200u)
					{
						sprite_x_offset = mem_read16(record + 2u);
						sprite_y_offset = mem_read16(record + 4u);
						record += 6u;
						cycles(58);
						continue;
					}
					word = word & ~0xFFu;
					cycles((uint16_t)word != 0xFF00u ? 26 : 24);
					if ((uint16_t)word == 0xFF00u)
					{
						set_low_word(word, mem_read16(record));
						word = word & ~0xFF00u;
						set_low_word(word, word << 2);
						frame += (uint16_t)word;
						record += 2u;
						cycles(48);
						continue;
					}
					set_low_word(word, mem_read16(frame));
					set_low_word(word, word + origin_x);
					set_low_word(word, word + sprite_x_offset);
					word = word & ~0xFC00u;
					word = word | sprite_x_bits;
					io_write16(entry, word);
					frame += 2u;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, word + origin_y);
					set_low_word(word, word + sprite_y_offset);
					word = word & (sprite_y_mask | 0xFFFF0000u);
					word = word | sprite_y_bits;
					entry += 2u;
					io_write16(entry, word);
					entry += 2u;
					io_write16(entry, mem_read16(record));
					record += 2u;
					entry += 2u;
					io_write16(entry, attributes);
					sprite_x_offset = 0u;
					sprite_y_offset = 0u;
					slots = (uint16_t)(slots - 1u);
					frame += 2u;
					entry = entry + 2u - 0x10u;
					cycles((slots == 0u) ? 190 : 192);
					if (slots == 0u)
						break;
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count == 0xFFFFu)
						break;
				}
				cycles(16);
			}
		}
	}
	set_low_word(draw_y, origin_y);
	set_low_word(sprite_attributes, attributes);
	set_low_word(p_count, count);
	emit_scratch = word;
	set_low_word(slots_left, slots);
	slot = entry;
}

namespace
{
/* The origins a player or object can be drawn from (its origin_table_index; the index of
   screen_origin_pick_table). */
enum screen_origin : uint8_t { ORIGIN_SCREEN = 0, ORIGIN_STAGE_0 = 2, ORIGIN_STAGE_1 = 4 };
}

/* The screen origin a player or object is drawn from (x returned, y in 'origin_y'): by its origin_table_index, its
   position from the screen's (screen_origin_screen) or a stage layer's camera (screen_origin_stage0,
   screen_origin_stage1); with a negative index, its position itself. x is 0x40 on and y 0x100 less (the sprites' y
   goes down). Returns the origin's x (the original's D0). 'origin_y' the origin's y, in its low word (the
   original's D1). */
uint32_t screen_origin_pick(ram_ptr<struct player> player, uint32_t &origin_y)
{
	const uint8_t origin = player->origin_table_index;
	uint32_t origin_x = origin;

	cycles((int8_t)origin < 0 ? 26 : 24);
	if ((int8_t)origin >= 0)
	{
		uint32_t y = 0;
		origin_x = screen_origin_pick_table[origin / 2u];
		cycles(28);
		switch (origin)
		{
		case ORIGIN_SCREEN:
			screen_origin_screen(player, origin_x, y);
			set_low_word(origin_y, y);
			return origin_x;
		case ORIGIN_STAGE_0:
			screen_origin_stage0(player, origin_x, y);
			set_low_word(origin_y, y);
			return origin_x;
		case ORIGIN_STAGE_1:
			screen_origin_stage1(player, origin_x, y);
			set_low_word(origin_y, y);
			return origin_x;
		default:
			invalid_jump(screen_origin_pick_table_ADDRESS + (int16_t)origin_x);
		}
	}
	origin_x = (uint16_t)player->pos_x;
	origin_x = (uint16_t)(origin_x + 0x40u);
	const uint16_t y = (uint16_t)(0u - player->pos_y + 0x100u);
	cycles(60);
	set_low_word(origin_y, y);
	return origin_x;
}

/* The origin from a camera at (camera_x, camera_y): the position less the camera's, x 0x40 on and y 0x100 less
   (with camera_shake_y where the player is drawn in the air). 'origin_x' the origin's x, in its low word (the
   original's D0). 'origin_y' the origin's y, in its low word (the original's D1). */
static void screen_origin_from(ram_ptr<struct player> player, uint16_t camera_x, uint16_t camera_y, uint32_t &origin_x, uint32_t &origin_y)
{
	const uint16_t x = (uint16_t)(player->pos_x - camera_x + 0x40u);
	uint16_t y = (uint16_t)(player->pos_y - camera_y);
	const uint8_t drawn_in_air = player->air_state_drawn;

	cycles((drawn_in_air == 0u) ? 78 : 76);
	if (drawn_in_air != 0u)
	{
		y += camera_shake_y;
		cycles(12);
	}
	y = (uint16_t)(0u - y + 0x100u);
	cycles(28);
	set_low_word(origin_x, x);
	set_low_word(origin_y, y);
}

/* The origin from stage layer A's camera (stage_cam_x0, stage_cam_y0). 'origin_x' the origin's x, in its low word
   (the original's D0). 'origin_y' the origin's y, in its low word (the original's D1). */
void screen_origin_stage0(ram_ptr<struct player> player, uint32_t &origin_x, uint32_t &origin_y)
{
	screen_origin_from(player, stage_cam_x0, stage_cam_y0, origin_x, origin_y);
}

/* The origin from the screen (screen_x, screen_y); on a row of the row scroll (row_scroll_row, counted from 1),
   x from that row's scroll (its word of row_scroll_ptr's table, 0xC0 less) as well. 'origin_x' the origin's x, in
   its low word (the original's D0). 'origin_y' the origin's y, in its low word (the original's D1). */
void screen_origin_screen(ram_ptr<struct player> player, uint32_t &origin_x, uint32_t &origin_y)
{
	const uint16_t row = AT16(player->row_scroll_row, -1);

	cycles((row != 0u) ? 22 : 20);
	if (row == 0u)
	{
		screen_origin_from(player, screen_x, screen_y, origin_x, origin_y);
		return;
	}
	const uint16_t x = (uint16_t)(player->pos_x - (mem_read16(row_scroll_ptr + (int16_t)(0x800u - (row + 1u) * 2u)) - 0xC0u) - screen_x + 0x40u);
	uint16_t y = (uint16_t)(player->pos_y - screen_y);
	const uint8_t drawn_in_air = player->air_state_drawn;
	cycles((drawn_in_air == 0u) ? 140 : 138);
	if (drawn_in_air != 0u)
	{
		y += camera_shake_y;
		cycles(12);
	}
	y = (uint16_t)(0u - y + 0x100u);
	cycles(28);
	set_low_word(origin_x, x);
	set_low_word(origin_y, y);
}

/* The origin from stage layer B's camera (stage_cam_x1, stage_cam_y1). 'origin_x' the origin's x, in its low word
   (the original's D0). 'origin_y' the origin's y, in its low word (the original's D1). */
void screen_origin_stage1(ram_ptr<struct player> player, uint32_t &origin_x, uint32_t &origin_y)
{
	screen_origin_from(player, stage_cam_x1, stage_cam_y1, origin_x, origin_y);
}

/* A frame's tile offsets: the frame list of frame_lookup_data by the frame number's bits 7-14, its entry by the
   low 7 bits. 'frame_index' the frame number (the original's D4). */
uint32_t frame_lookup(uint16_t frame_index)
{
	const uint32_t list = PROGRAM32(frame_lookup_data_ADDRESS + ((frame_index & 0x7F80u) >> 5));
	const uint32_t frame = list + (int16_t)mem_read16(list + (uint16_t)((frame_index & 0x7Fu) * 2u));

	cycles(92);
	return frame;
}

/* A tile's attribute word for emit_object_tiles_b: the record's word (in `word`) with a player's palette
   picked (obj_class 0: pal_pick), object type 0x8F's own palette (the attributes' low five bits cleared), then
   flipped by the attributes. The test's charges are the caller's. */
static void tile_attributes(ram_ptr<struct player> player, uint32_t cycles_object, uint32_t cycles_player, uint32_t &attributes, uint32_t &word)
{
	const uint8_t obj_class = player->obj_class;
	cycles((obj_class != 0u) ? cycles_object : cycles_player);
	if (obj_class == 0u)
	{
		cycles(18);
		pal_pick(player, attributes, word);
	}
	const uint8_t obj_type = player->obj_type;
	cycles((obj_type != 0x8Fu) ? 26 : 24);
	if (obj_type == 0x8Fu)
	{
		attributes = attributes & 0xFFE0u;
		word = word & ~0x1Fu;
		word = word | player->palette;
		cycles(28);
	}
	word = word ^ (uint16_t)attributes;
}

/* emit_object_tiles_a for a record whose tiles carry their own attribute words: a tile is its number and its
   attributes (through tile_attributes; a skipped tile two words), a sprite is 16 pixels square (a flipped
   sprite's offset 0x10, a block's by its size), and the palette_override's palette is not taken. 'draw_y' the screen
   y the sprites are placed from (the original's D1). 'sprite_attributes' the sprite attribute word (the original's
   D2). 'emit_scratch' the emitter's scratch (the tile word last read) (the original's D4). 'slots_left' the sprite
   slots left in the list (the original's D7). 'slot' the next sprite slot of the list (the original's A0).
   'p_count' the record's tile count less one in, what is left of it out, in its low word (the original's D3). */
void emit_object_tiles_b(uint16_t origin_x, ram_ptr<struct player> player, uint32_t record, uint32_t frame, uint32_t &draw_y, uint32_t &sprite_attributes, uint32_t &emit_scratch, uint32_t &slots_left, uint32_t &slot, uint32_t &p_count)
{
	uint16_t origin_y = (uint16_t)draw_y;
	uint32_t attributes = sprite_attributes;
	uint16_t count = (uint16_t)p_count;
	uint32_t word = emit_scratch;
	uint16_t slots = (uint16_t)slots_left;
	uint32_t entry = slot;
	uint32_t block = 0;

	set_low_word(word, player->tile_bank);
	sprite_x_bits = put_bank;
	cycles((uint16_t)word == 0u ? 46 : 44);
	if ((uint16_t)word != 0u)
	{
		sprite_x_bits = word;
		cycles(12);
	}
	set_low_byte(word, player->facing);
	word = word & ~0xFFFCu;
	set_low_word(word, word << 5);
	attributes = (uint16_t)(attributes ^ word);
	cycles((attributes & 0x20u) != 0u ? 60 : 62);
	if ((attributes & 0x20u) != 0u)
	{
		cycles((attributes & 0x40u) != 0u ? 20 : 22);
		if ((attributes & 0x40u) != 0u)
		{
			/* Flipped in x and in y. */
			origin_x += sprite_dx;
			origin_y -= sprite_dy;
			cycles(24);
			for (;;)
			{
				set_low_word(word, mem_read16(record));
				cycles(((uint16_t)word != 0u) ? 18 : 16);
				if ((uint16_t)word == 0u)
				{
					record += 4u;
					frame += 4u;
					cycles(26);
					continue;
				}
				cycles((uint16_t)word == 0xF000u ? 18 : 20);
				if ((uint16_t)word == 0xF000u)
				{
					sprite_tile = attributes;
					record += 2u;
					block = (word & ~0xFFFFu) | mem_read16(record);
					attributes = (uint16_t)((attributes & 0xFFu) | block);
					set_low_word(block, (uint16_t)block >> 8);
					word = (block & ~0xFFu) | emit_object_tiles_data[(uint16_t)block];
					count -= word;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, 0u - word);
					set_low_word(word, word - (((attributes & 0xF00u) >> 4) + 0x10u));
					set_low_word(word, word + origin_x);
					set_low_word(word, word - sprite_x_offset);
					word = word & ~0xFC00u;
					word = word | sprite_x_bits;
					io_write16(entry, word);
					entry += 2u;
					frame += 2u;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, 0u - word);
					set_low_word(word, word - (((attributes & ~0xFFFu) >> 8) + 0x10u));
					set_low_word(word, word + origin_y);
					set_low_word(word, word - sprite_y_offset);
					word = word & (sprite_y_mask | 0xFFFF0000u);
					word = word | sprite_y_bits;
					io_write16(entry, word);
					entry += 2u;
					record += 2u;
					io_write16(entry, mem_read16(record));
					entry += 2u;
					record += 2u;
					set_low_word(word, mem_read16(record));
					record += 2u;
					frame += 2u;
					tile_attributes(player, 338, 336, attributes, word);
					io_write16(entry, word);
					attributes = sprite_tile;
					set_low_word(word, mem_read16(record));
					set_low_word(word, word << 2);
					frame += (int16_t)word;
					sprite_x_offset = 0u;
					sprite_y_offset = 0u;
					slots = (uint16_t)(slots - 1u);
					entry = entry + 2u - 0x10u;
					record += 2u;
					cycles((slots == 0u) ? 116 : 118);
					if (slots == 0u)
						break;
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count != 0xFFFFu)
						continue;
					break;
				}
				cycles((uint16_t)word != 0xF200u ? 18 : 16);
				if ((uint16_t)word == 0xF200u)
				{
					sprite_x_offset = mem_read16(record + 2u);
					sprite_y_offset = mem_read16(record + 4u);
					record += 6u;
					cycles(58);
					continue;
				}
				word = word & ~0xFFu;
				cycles((uint16_t)word != 0xFF00u ? 26 : 24);
				if ((uint16_t)word == 0xFF00u)
				{
					set_low_word(word, mem_read16(record));
					word = word & ~0xFF00u;
					set_low_word(word, word << 2);
					frame += (uint16_t)word;
					record += 2u;
					cycles(48);
					continue;
				}
				set_low_word(word, mem_read16(frame));
				set_low_word(word, 0u - word);
				set_low_word(word, word - 0x10u);
				set_low_word(word, word + origin_x);
				set_low_word(word, word - sprite_x_offset);
				word = word & ~0xFC00u;
				word = word | sprite_x_bits;
				io_write16(entry, word);
				frame += 2u;
				set_low_word(word, mem_read16(frame));
				set_low_word(word, 0u - word);
				set_low_word(word, word - 0x10u);
				set_low_word(word, word + origin_y);
				set_low_word(word, word - sprite_y_offset);
				word = word & (sprite_y_mask | 0xFFFF0000u);
				word = word | sprite_y_bits;
				entry += 2u;
				io_write16(entry, word);
				entry += 2u;
				io_write16(entry, mem_read16(record));
				record += 2u;
				set_low_word(word, mem_read16(record));
				record += 2u;
				frame += 2u;
				entry += 2u;
				tile_attributes(player, 174, 172, attributes, word);
				io_write16(entry, word);
				sprite_x_offset = 0u;
				sprite_y_offset = 0u;
				slots = (uint16_t)(slots - 1u);
				entry = entry + 2u - 0x10u;
				cycles((slots == 0u) ? 74 : 76);
				if (slots == 0u)
					break;
				count = (uint16_t)(count - 1u);
				cycles((count != 0xFFFFu) ? 10 : 14);
				if (count == 0xFFFFu)
					break;
			}
			cycles(16);
		}
		else
		{
			/* Flipped in x. */
			origin_x += sprite_dx;
			origin_y += sprite_dy;
			cycles(24);
			for (;;)
			{
				set_low_word(word, mem_read16(record));
				cycles(((uint16_t)word != 0u) ? 18 : 16);
				if ((uint16_t)word == 0u)
				{
					record += 4u;
					frame += 4u;
					cycles(26);
					continue;
				}
				cycles((uint16_t)word == 0xF000u ? 18 : 20);
				if ((uint16_t)word == 0xF000u)
				{
					sprite_tile = attributes;
					record += 2u;
					block = (word & ~0xFFFFu) | mem_read16(record);
					attributes = (uint16_t)((attributes & 0xFFu) | block);
					set_low_word(block, (uint16_t)block >> 8);
					word = (block & ~0xFFu) | emit_object_tiles_data[(uint16_t)block];
					count -= word;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, 0u - word);
					set_low_word(word, word - (((attributes & 0xF00u) >> 4) + 0x10u));
					set_low_word(word, word + origin_x);
					set_low_word(word, word - sprite_x_offset);
					word = word & ~0xFC00u;
					word = word | sprite_x_bits;
					io_write16(entry, word);
					entry += 2u;
					frame += 2u;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, word + origin_y);
					set_low_word(word, word + sprite_y_offset);
					word = word & (sprite_y_mask | 0xFFFF0000u);
					word = word | sprite_y_bits;
					io_write16(entry, word);
					entry += 2u;
					record += 2u;
					io_write16(entry, mem_read16(record));
					entry += 2u;
					record += 2u;
					set_low_word(word, mem_read16(record));
					record += 2u;
					frame += 2u;
					tile_attributes(player, 288, 286, attributes, word);
					io_write16(entry, word);
					attributes = sprite_tile;
					set_low_word(word, mem_read16(record));
					set_low_word(word, word << 2);
					frame += (int16_t)word;
					sprite_x_offset = 0u;
					sprite_y_offset = 0u;
					slots = (uint16_t)(slots - 1u);
					entry = entry + 2u - 0x10u;
					record += 2u;
					cycles((slots == 0u) ? 116 : 118);
					if (slots == 0u)
						break;
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count != 0xFFFFu)
						continue;
					break;
				}
				cycles((uint16_t)word != 0xF200u ? 18 : 16);
				if ((uint16_t)word == 0xF200u)
				{
					sprite_x_offset = mem_read16(record + 2u);
					sprite_y_offset = mem_read16(record + 4u);
					record += 6u;
					cycles(58);
					continue;
				}
				word = word & ~0xFFu;
				cycles((uint16_t)word != 0xFF00u ? 26 : 24);
				if ((uint16_t)word == 0xFF00u)
				{
					set_low_word(word, mem_read16(record));
					word = word & ~0xFF00u;
					set_low_word(word, word << 2);
					frame += (uint16_t)word;
					record += 2u;
					cycles(48);
					continue;
				}
				set_low_word(word, mem_read16(frame));
				set_low_word(word, 0u - word);
				set_low_word(word, word - 0x10u);
				set_low_word(word, word + origin_x);
				set_low_word(word, word - sprite_x_offset);
				word = word & ~0xFC00u;
				word = word | sprite_x_bits;
				io_write16(entry, word);
				frame += 2u;
				set_low_word(word, mem_read16(frame));
				set_low_word(word, word + origin_y);
				set_low_word(word, word + sprite_y_offset);
				word = word & (sprite_y_mask | 0xFFFF0000u);
				word = word | sprite_y_bits;
				entry += 2u;
				io_write16(entry, word);
				entry += 2u;
				io_write16(entry, mem_read16(record));
				record += 2u;
				set_low_word(word, mem_read16(record));
				record += 2u;
				frame += 2u;
				entry += 2u;
				tile_attributes(player, 162, 160, attributes, word);
				io_write16(entry, word);
				sprite_x_offset = 0u;
				sprite_y_offset = 0u;
				slots = (uint16_t)(slots - 1u);
				entry = entry + 2u - 0x10u;
				cycles((slots == 0u) ? 74 : 76);
				if (slots == 0u)
					break;
				count = (uint16_t)(count - 1u);
				cycles((count != 0xFFFFu) ? 10 : 14);
				if (count == 0xFFFFu)
					break;
			}
			cycles(16);
		}
	}
	else
	{
		cycles((attributes & 0x40u) != 0u ? 20 : 22);
		if ((attributes & 0x40u) != 0u)
		{
			/* Flipped in y. */
			origin_x -= sprite_dx;
			origin_y -= sprite_dy;
			cycles(24);
			for (;;)
			{
				set_low_word(word, mem_read16(record));
				cycles(((uint16_t)word != 0u) ? 18 : 20);
				if ((uint16_t)word == 0u)
				{
					record += 4u;
					frame += 4u;
					cycles(26);
					continue;
				}
				cycles((uint16_t)word == 0xF000u ? 18 : 20);
				if ((uint16_t)word == 0xF000u)
				{
					sprite_tile = attributes;
					record += 2u;
					block = (word & ~0xFFFFu) | mem_read16(record);
					attributes = (uint16_t)((attributes & 0xFFu) | block);
					set_low_word(block, (uint16_t)block >> 8);
					word = (block & ~0xFFu) | emit_object_tiles_data[(uint16_t)block];
					count -= word;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, word + origin_x);
					set_low_word(word, word + sprite_x_offset);
					word = word & ~0xFC00u;
					word = word | sprite_x_bits;
					io_write16(entry, word);
					entry += 2u;
					frame += 2u;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, 0u - word);
					set_low_word(word, word - (((attributes & ~0xFFFu) >> 8) + 0x10u));
					set_low_word(word, word + origin_y);
					set_low_word(word, word - sprite_y_offset);
					word = word & (sprite_y_mask | 0xFFFF0000u);
					word = word | sprite_y_bits;
					io_write16(entry, word);
					entry += 2u;
					record += 2u;
					io_write16(entry, mem_read16(record));
					entry += 2u;
					record += 2u;
					set_low_word(word, mem_read16(record));
					record += 2u;
					frame += 2u;
					tile_attributes(player, 296, 294, attributes, word);
					io_write16(entry, word);
					attributes = sprite_tile;
					set_low_word(word, mem_read16(record));
					set_low_word(word, word << 2);
					frame += (int16_t)word;
					sprite_x_offset = 0u;
					sprite_y_offset = 0u;
					slots = (uint16_t)(slots - 1u);
					entry = entry + 2u - 0x10u;
					record += 2u;
					cycles((slots == 0u) ? 116 : 118);
					if (slots == 0u)
						break;
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count != 0xFFFFu)
						continue;
					break;
				}
				cycles((uint16_t)word != 0xF200u ? 18 : 16);
				if ((uint16_t)word == 0xF200u)
				{
					sprite_x_offset = mem_read16(record + 2u);
					sprite_y_offset = mem_read16(record + 4u);
					record += 6u;
					cycles(58);
					continue;
				}
				word = word & ~0xFFu;
				cycles((uint16_t)word != 0xFF00u ? 26 : 24);
				if ((uint16_t)word == 0xFF00u)
				{
					set_low_word(word, mem_read16(record));
					word = word & ~0xFF00u;
					set_low_word(word, word << 2);
					frame += (uint16_t)word;
					record += 2u;
					cycles(48);
					continue;
				}
				set_low_word(word, mem_read16(frame));
				set_low_word(word, word + origin_x);
				set_low_word(word, word + sprite_x_offset);
				word = word & ~0xFC00u;
				word = word | sprite_x_bits;
				io_write16(entry, word);
				frame += 2u;
				set_low_word(word, mem_read16(frame));
				set_low_word(word, 0u - word);
				set_low_word(word, word - 0x10u);
				set_low_word(word, word + origin_y);
				set_low_word(word, word - sprite_y_offset);
				word = word & (sprite_y_mask | 0xFFFF0000u);
				word = word | sprite_y_bits;
				entry += 2u;
				io_write16(entry, word);
				entry += 2u;
				io_write16(entry, mem_read16(record));
				record += 2u;
				set_low_word(word, mem_read16(record));
				record += 2u;
				frame += 2u;
				entry += 2u;
				tile_attributes(player, 162, 160, attributes, word);
				io_write16(entry, word);
				sprite_x_offset = 0u;
				sprite_y_offset = 0u;
				slots = (uint16_t)(slots - 1u);
				entry = entry + 2u - 0x10u;
				cycles((slots == 0u) ? 74 : 76);
				if (slots == 0u)
					break;
				count = (uint16_t)(count - 1u);
				cycles((count != 0xFFFFu) ? 10 : 14);
				if (count == 0xFFFFu)
					break;
			}
			cycles(16);
		}
		else
		{
			/* Not flipped. */
			origin_x -= sprite_dx;
			origin_y += sprite_dy;
			const uint8_t scale = player->palette_override;
			cycles((int8_t)scale < 0 ? 46 : 48);
			if ((int8_t)scale < 0)
			{
				const uint32_t scale_table = 0xC82A4u + (uint16_t)((uint32_t)player->step_index << 3);
				cycles(48);
				for (;;)
				{
					const uint16_t command = mem_read16(record);
					cycles((command == 0u) ? 18 : 20);
					if (command == 0u)
					{
						record += 4u;
						frame += 4u;
						cycles(26);
						continue;
					}
					uint16_t palette = player->palette;
					uint16_t scaled = (uint16_t)(mem_read16(frame) + 8u);
					cycles(muls_cycles(palette));
					scaled = (uint16_t)(((int16_t)((uint32_t)scaled * palette) >> 4) + mem_read16(frame) + 8u);
					sprite_scale_x = scaled;
					uint16_t factor = DATA16(scale_table);
					frame += 2u;
					cycles(muls_cycles(factor));
					io_write16(entry, ((int32_t)((uint32_t)(int16_t)scaled * (int16_t)factor) >> 8) + origin_x);
					scaled = sprite_scale_x;
					factor = DATA16(scale_table + 2u);
					cycles(muls_cycles(factor));
					io_write16(entry + 2u, ((int32_t)((uint32_t)(int16_t)scaled * (int16_t)factor) >> 8) + origin_y);
					palette = player->palette;
					scaled = (uint16_t)(mem_read16(frame) + 8u);
					cycles(muls_cycles(palette));
					scaled = (uint16_t)(((int16_t)((uint32_t)scaled * palette) >> 4) + mem_read16(frame) + 8u);
					sprite_scale_y = scaled;
					factor = DATA16(scale_table + 4u);
					frame += 2u;
					cycles(muls_cycles(factor));
					io_write16(entry, io_read16(entry) - 8u);
					io_write16(entry, io_read16(entry) + ((int32_t)((uint32_t)(int16_t)scaled * (int16_t)factor) >> 8));
					word = sprite_scale_y;
					factor = DATA16(scale_table + 6u);
					entry += 2u;
					cycles(muls_cycles(factor));
					word = (int32_t)((uint32_t)(int16_t)word * (int16_t)factor) >> 8;
					io_write16(entry, io_read16(entry) - 8u);
					io_write16(entry, io_read16(entry) + word);
					entry += 2u;
					io_write16(entry, mem_read16(record));
					record += 2u;
					set_low_word(word, mem_read16(record));
					word = word ^ attributes;
					entry += 2u;
					io_write16(entry, word);
					entry += 2u;
					set_low_word(word, io_read16(entry - 8u));
					word = word | sprite_x_bits;
					io_write16(entry - 8u, word);
					set_low_word(word, io_read16(entry - 6u));
					word = word | sprite_y_bits;
					io_write16(entry - 6u, word);
					slots = (uint16_t)(slots - 1u);
					entry -= 0x10u;
					record += 2u;
					cycles((slots == 0u) ? 738 : 740);
					if (slots == 0u)
					{
						cycles(16);
						set_low_word(draw_y, origin_y);
						set_low_word(sprite_attributes, attributes);
						set_low_word(p_count, count);
						emit_scratch = word;
						set_low_word(slots_left, slots);
						slot = entry;
						return;
					}
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count == 0xFFFFu)
						break;
				}
				cycles(16);
			}
			else
			{
				for (;;)
				{
					set_low_word(word, mem_read16(record));
					cycles(((uint16_t)word != 0u) ? 18 : 16);
					if ((uint16_t)word == 0u)
					{
						record += 4u;
						frame += 4u;
						cycles(26);
						continue;
					}
					cycles((uint16_t)word == 0xF000u ? 18 : 20);
					if ((uint16_t)word == 0xF000u)
					{
						sprite_tile = attributes;
						record += 2u;
						block = (word & ~0xFFFFu) | mem_read16(record);
						attributes = (uint16_t)((attributes & 0xFFu) | block);
						set_low_word(block, (uint16_t)block >> 8);
						word = (block & ~0xFFu) | emit_object_tiles_data[(uint16_t)block];
						count -= word;
						set_low_word(word, mem_read16(frame));
						set_low_word(word, word + origin_x);
						set_low_word(word, word + sprite_x_offset);
						word = word & ~0xFC00u;
						word = word | sprite_x_bits;
						io_write16(entry, word);
						entry += 2u;
						frame += 2u;
						set_low_word(word, mem_read16(frame));
						set_low_word(word, word + origin_y);
						set_low_word(word, word + sprite_y_offset);
						word = word & (sprite_y_mask | 0xFFFF0000u);
						word = word | sprite_y_bits;
						io_write16(entry, word);
						entry += 2u;
						record += 2u;
						io_write16(entry, mem_read16(record));
						entry += 2u;
						record += 2u;
						set_low_word(word, mem_read16(record));
						record += 2u;
						frame += 2u;
						tile_attributes(player, 246, 244, attributes, word);
						io_write16(entry, word);
						attributes = sprite_tile;
						set_low_word(word, mem_read16(record));
						set_low_word(word, word << 2);
						frame += (int16_t)word;
						sprite_x_offset = 0u;
						sprite_y_offset = 0u;
						slots = (uint16_t)(slots - 1u);
						entry = entry + 2u - 0x10u;
						record += 2u;
						cycles((slots == 0u) ? 116 : 118);
						if (slots == 0u)
							break;
						count = (uint16_t)(count - 1u);
						cycles((count != 0xFFFFu) ? 10 : 14);
						if (count != 0xFFFFu)
							continue;
						break;
					}
					cycles((uint16_t)word != 0xF200u ? 18 : 16);
					if ((uint16_t)word == 0xF200u)
					{
						sprite_x_offset = mem_read16(record + 2u);
						sprite_y_offset = mem_read16(record + 4u);
						record += 6u;
						cycles(58);
						continue;
					}
					word = word & ~0xFFu;
					cycles((uint16_t)word != 0xFF00u ? 26 : 24);
					if ((uint16_t)word == 0xFF00u)
					{
						set_low_word(word, mem_read16(record));
						word = word & ~0xFF00u;
						set_low_word(word, word << 2);
						frame += (uint16_t)word;
						record += 2u;
						cycles(48);
						continue;
					}
					set_low_word(word, mem_read16(frame));
					set_low_word(word, word + origin_x);
					set_low_word(word, word + sprite_x_offset);
					word = word & ~0xFC00u;
					word = word | sprite_x_bits;
					io_write16(entry, word);
					frame += 2u;
					set_low_word(word, mem_read16(frame));
					set_low_word(word, word + origin_y);
					set_low_word(word, word + sprite_y_offset);
					word = word & (sprite_y_mask | 0xFFFF0000u);
					word = word | sprite_y_bits;
					entry += 2u;
					io_write16(entry, word);
					entry += 2u;
					io_write16(entry, mem_read16(record));
					record += 2u;
					set_low_word(word, mem_read16(record));
					record += 2u;
					frame += 2u;
					entry += 2u;
					tile_attributes(player, 150, 148, attributes, word);
					io_write16(entry, word);
					sprite_x_offset = 0u;
					sprite_y_offset = 0u;
					slots = (uint16_t)(slots - 1u);
					entry = entry + 2u - 0x10u;
					cycles((slots == 0u) ? 74 : 76);
					if (slots == 0u)
						break;
					count = (uint16_t)(count - 1u);
					cycles((count != 0xFFFFu) ? 10 : 14);
					if (count == 0xFFFFu)
						break;
				}
				cycles(16);
			}
		}
	}
	set_low_word(draw_y, origin_y);
	set_low_word(sprite_attributes, attributes);
	set_low_word(p_count, count);
	emit_scratch = word;
	set_low_word(slots_left, slots);
	slot = entry;
}

/* A tile word's palette by the player alone: 0x01 for player 1, 0x10 for player 2. */
static void palette_by_player(ram_ptr<struct player> player, uint16_t &word)
{
	word &= ~0x1Fu;
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 30 : 28);
	word |= (index == PLAYER_1) ? 1u : 0x10u;
	cycles(24);
}

/* Zangief's and Guile's tile palettes (the original has the code twice): palette 0x0E becomes 0x02 (0x11 for
   player 2), any other 0x01 (0x10 for player 2). */
static void palette_zangief_guile(ram_ptr<struct player> player, uint16_t &attributes, uint16_t &word)
{
	sprite_palette = attributes;
	const uint16_t rest = (uint16_t)(word & ~0x1Fu);
	word &= 0x1Fu;
	cycles((word == 0xEu) ? 50 : 48);
	if (word != 0xEu)
	{
		word = 1u;
		const uint8_t index = player->index;
		cycles((index == PLAYER_1) ? 30 : 28);
		if (index != PLAYER_1)
		{
			word = 0x10u;
			cycles(8);
		}
		word |= rest;
		attributes = sprite_palette;
		cycles(32);
		return;
	}
	word = 2u;
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 30 : 28);
	if (index == PLAYER_1)
	{
		word |= rest;
		attributes = sprite_palette;
		cycles(32);
	}
	else
	{
		word = 0x11u | rest;
		attributes = sprite_palette;
		cycles(40);
	}
}

/* The palette of a player's tile word (its low five bits) for emit_object_tiles_b: 0x01 for player 1, 0x10 for
   player 2 (palette_by_player), but for Zangief and Guile palette_zangief_guile; for Dictator player 1's
   palette 0x0F less (0x10-0x1F to 0x01-0x10) and player 2's kept; for Ken palettes 0x0E and 0x0F kept; for Fei
   Long a palette whose low four bits are 0x0F kept. The attributes pass through sprite_palette. 'tile_attrs' the
   tile's attributes, in and out (low word) (the original's D2). 'tile_word' the tile word whose palette bits are
   picked (low word) (the original's D4). */
void pal_pick(ram_ptr<struct player> player, uint32_t &tile_attrs, uint32_t &tile_word)
{
	uint16_t attributes = (uint16_t)tile_attrs;
	uint16_t word = (uint16_t)tile_word;
	const uint8_t character = player->character;

	cycles((character == CHAR_ZANGIEF) ? 26 : 24);
	if (character == CHAR_ZANGIEF)
	{
		palette_zangief_guile(player, attributes, word);
		set_low_word(tile_attrs, attributes);
		set_low_word(tile_word, word);
		return;
	}
	cycles((character == CHAR_DICTATOR) ? 26 : 24);
	if (character == CHAR_DICTATOR)
	{
		sprite_palette = attributes;
		const uint16_t rest = (uint16_t)(word & ~0x1Fu);
		word &= 0x1Fu;
		const uint8_t index = player->index;
		cycles((index != PLAYER_1) ? 54 : 52);
		if (index == PLAYER_1)
		{
			word = (uint16_t)(word - 0x10u + 1u);
			cycles(12);
		}
		word |= rest;
		attributes = sprite_palette;
		cycles(32);
		set_low_word(tile_attrs, attributes);
		set_low_word(tile_word, word);
		return;
	}
	cycles((character == CHAR_KEN) ? 26 : 28);
	if (character == CHAR_KEN)
	{
		sprite_palette = attributes;
		const uint16_t rest = (uint16_t)(word & ~0x1Fu);
		word &= 0x1Fu;
		cycles((word == 0xFu) ? 50 : 48);
		if (word != 0xFu)
		{
			cycles((word == 0xEu) ? 18 : 16);
			if (word != 0xEu)
			{
				word = 1u;
				const uint8_t index = player->index;
				cycles((index == PLAYER_1) ? 30 : 32);
				if (index != PLAYER_1)
				{
					word = 0x10u;
					cycles(8);
				}
			}
		}
		word |= rest;
		attributes = sprite_palette;
		cycles(32);
		set_low_word(tile_attrs, attributes);
		set_low_word(tile_word, word);
		return;
	}
	cycles((character == CHAR_GUILE) ? 26 : 24);
	if (character == CHAR_GUILE)
	{
		palette_zangief_guile(player, attributes, word);
		set_low_word(tile_attrs, attributes);
		set_low_word(tile_word, word);
		return;
	}
	cycles((character != CHAR_FEI) ? 26 : 24);
	if (character != CHAR_FEI)
	{
		palette_by_player(player, word);
		set_low_word(tile_attrs, attributes);
		set_low_word(tile_word, word);
		return;
	}
	sprite_palette = attributes;
	const uint16_t low = word & 0xFu;
	cycles((low != 0xFu) ? 42 : 40);
	if (low != 0xFu)
	{
		attributes = sprite_palette;
		cycles(12);
		palette_by_player(player, word);
	}
	else
	{
		attributes = sprite_palette;
		cycles(28);
	}
	set_low_word(tile_attrs, attributes);
	set_low_word(tile_word, word);
}

/* Puts one of the overlay's glyphs into the sprite list at p_tilemap_cell (tilemap_cell_quad_put, a sprite of
   four words down 8 bytes each): its four 16-pixel sprites, tiles `tile_1`-`tile_4` with the attributes, at
   overlay_cell_tile + x (the first word; the second two sprites 0x10 on) and overlay_cell_pos + y (the second
   word; every other sprite 0x10 on); overlay_cell_tile then moves on by `advance`. 'last_pos' the last sprite's
   second word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the
   original's D2). 'p_tilemap_cell' the sprite list's entry, left at the one below the last sprite. */
static void overlay_glyph_put(uint16_t x, uint16_t y, uint16_t tile_1, uint16_t tile_2, uint16_t tile_3, uint16_t tile_4, uint16_t attributes, uint16_t advance, uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	uint16_t first = (uint16_t)(overlay_cell_tile + x);
	uint16_t second = (uint16_t)(overlay_cell_pos + y);
	cycles(74);
	p_tilemap_cell = tilemap_cell_quad_put(first, second, attributes, tile_1, p_tilemap_cell);
	first = (uint16_t)(overlay_cell_tile + x);
	second = (uint16_t)(overlay_cell_pos + y + 0x10u);
	cycles(74);
	p_tilemap_cell = tilemap_cell_quad_put(first, second, attributes, tile_2, p_tilemap_cell);
	first = (uint16_t)(overlay_cell_tile + x + 0x10u);
	second = (uint16_t)(overlay_cell_pos + y);
	cycles(74);
	p_tilemap_cell = tilemap_cell_quad_put(first, second, attributes, tile_3, p_tilemap_cell);
	first = (uint16_t)(overlay_cell_tile + x + 0x10u);
	second = (uint16_t)(overlay_cell_pos + y + 0x10u);
	cycles(74);
	p_tilemap_cell = tilemap_cell_quad_put(first, second, attributes, tile_4, p_tilemap_cell);
	overlay_cell_tile += advance;
	cycles(36);
	set_low_word(last_pos, second);
	set_low_word(attrs_out, attributes);
}

/* The overlay's glyph of tiles 0x9A8, 0x9B8, 0x9AF and 0x9BF (attributes 0x0E). 'last_pos' the last sprite's second
   word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the original's
   D2). */
void overlay_cells_put_9a8(uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	overlay_glyph_put(0u, (uint16_t)-8, 0x9A8u, 0x9B8u, 0x9AFu, 0x9BFu, 0xEu, 0x1Cu, last_pos, attrs_out, p_tilemap_cell);
}

/* The overlay's glyph of tiles 0x908, 0x918, 0x928 and 0x93F (attributes 0x0E). 'last_pos' the last sprite's second
   word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the original's
   D2). */
void overlay_cells_put_908(uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	overlay_glyph_put((uint16_t)-4, (uint16_t)-8, 0x908u, 0x918u, 0x928u, 0x93Fu, 0xEu, 0x18u, last_pos, attrs_out, p_tilemap_cell);
}

/* The overlay's glyph of tiles 0xA30, 0xA40, 0xAEE and 0xAFE (attributes 0x0E). 'last_pos' the last sprite's second
   word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the original's
   D2). */
void overlay_cells_put_a30(uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	overlay_glyph_put((uint16_t)-4, (uint16_t)-0xC, 0xA30u, 0xA40u, 0xAEEu, 0xAFEu, 0xEu, 0x1Cu, last_pos, attrs_out, p_tilemap_cell);
}

/* The overlay's glyph of tiles 0x918, 0x908, 0x93F and 0x928 (attributes 0x4E). 'last_pos' the last sprite's second
   word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the original's
   D2). */
void overlay_cells_put_918(uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	overlay_glyph_put((uint16_t)-4, (uint16_t)-8, 0x918u, 0x908u, 0x93Fu, 0x928u, 0x4Eu, 0x18u, last_pos, attrs_out, p_tilemap_cell);
}

/* The overlay's glyph of tiles 0x9B8, 0x9A8, 0x9BF and 0x9AF (attributes 0x4E). 'last_pos' the last sprite's second
   word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the original's
   D2). */
void overlay_cells_put_9b8(uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	overlay_glyph_put(0u, (uint16_t)-8, 0x9B8u, 0x9A8u, 0x9BFu, 0x9AFu, 0x4Eu, 0x1Cu, last_pos, attrs_out, p_tilemap_cell);
}

/* The overlay's glyph of tiles 0x93F, 0x928, 0x918 and 0x908 (attributes 0x6E). 'last_pos' the last sprite's second
   word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the original's
   D2). */
void overlay_cells_put_93f(uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	overlay_glyph_put((uint16_t)-2, (uint16_t)-8, 0x93Fu, 0x928u, 0x918u, 0x908u, 0x6Eu, 0x14u, last_pos, attrs_out, p_tilemap_cell);
}

/* The overlay's glyph of tiles 0xAEE, 0xAFE, 0xA30 and 0xA40 (attributes 0x2E). 'last_pos' the last sprite's second
   word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the original's
   D2). */
void overlay_cells_put_aee(uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	overlay_glyph_put(0u, (uint16_t)-0xC, 0xAEEu, 0xAFEu, 0xA30u, 0xA40u, 0x2Eu, 0x1Cu, last_pos, attrs_out, p_tilemap_cell);
}

/* The overlay's glyph of tiles 0x928, 0x93F, 0x908 and 0x918 (attributes 0x2E). 'last_pos' the last sprite's second
   word, in its low word (the original's D1). 'attrs_out' the glyph's attributes, in its low word (the original's
   D2). */
void overlay_cells_put_928(uint32_t &last_pos, uint32_t &attrs_out, uint32_t &p_tilemap_cell)
{
	overlay_glyph_put(0u, (uint16_t)-8, 0x928u, 0x93Fu, 0x908u, 0x918u, 0x2Eu, 0x18u, last_pos, attrs_out, p_tilemap_cell);
}

/* Puts one sprite of four words (word 0, word 1, word 2, word 3 in that order) into the sprite list at
   tilemap_cell and returns the entry 8 bytes below it. */
uint32_t tilemap_cell_quad_put(uint16_t tile_word_0, uint16_t tile_word_1, uint16_t tile_word_3, uint16_t tile_word_2, uint32_t tilemap_cell)
{
	io_write16(tilemap_cell, tile_word_0);
	io_write16(tilemap_cell + 2u, tile_word_1);
	io_write16(tilemap_cell + 4u, tile_word_2);
	io_write16(tilemap_cell + 6u, tile_word_3);
	cycles(64);
	return tilemap_cell + 8u - 0x10u;
}

/* Does nothing (an empty entry of emit_object). */
void emit_object_nop(void)
{
	cycles(16);
}

/* The first half of a stage object list's entry (shared by the three lists' loops): its pool byte ('table_offset'
   its offset in stage_pool_objects_alloc_table) picks the allocator, none or class 6's, 4's, 8's or 0x0A's.
   Returns whether an object came; where none was free the rest of the entry (11 bytes) is skipped. 'table_offset'
   the pool byte's offset in stage_pool_objects_alloc_table (the original's D1). */
static bool stage_entry_alloc(uint32_t &entry, uint32_t &found, uint32_t &table_offset, ram_ptr<struct object> &object)
{
	bool zero = false;
	uint32_t ignored = 0;

	table_offset = mem_read8(entry);
	table_offset = (uint16_t)(table_offset * 2u);
	const uint32_t allocator = TABLE32(stage_pool_objects_alloc_table, table_offset);
	entry++;
	cycles(62);
	switch (allocator)
	{
	case spawn_result_none_ADDRESS:
		found = spawn_result_none(zero);
		break;
	case obj6_alloc_ADDRESS:
		found = obj6_alloc(object.address, zero);
		break;
	case obj4_alloc_ADDRESS:
		found = obj4_alloc(ignored, object.address, zero);
		break;
	case obj8_alloc_ADDRESS:
		found = obj8_alloc(ignored, object.address, zero);
		break;
	case objA_alloc_ADDRESS:
		found = objA_alloc(object.address, zero);
		break;
	default:
		invalid_jump(allocator);
	}
	cycles(zero ? 10 : 8);
	if (zero)
	{
		entry += 0xBu;
		cycles(18);
	}
	return !zero;
}

/* The second half of a stage object list's entry: the object made active, with the entry's variant, obj_type,
   step_index, plane_sel, spawn_param, unk0e, pos_x and pos_y. */
static void stage_entry_fill(ram_ptr<struct object> object, uint32_t &entry)
{
	object->active = 1u;
	object->variant = mem_read8(entry);
	entry++;
	object->obj_type = mem_read8(entry);
	entry++;
	object->step_index = mem_read8(entry);
	entry++;
	object->plane_sel = mem_read8(entry);
	entry++;
	object->spawn_param = mem_read8(entry);
	entry++;
	object->unk0e = mem_read16(entry);
	entry += 2u;
	object->pos_x = mem_read16(entry);
	entry += 2u;
	object->pos_y = mem_read16(entry);
	entry += 2u;
}

/* Allocates the stage's pool objects: the list of stage_pool_objects_alloc_data by the stage (stage_number),
   its count less 1 first, then its entries (stage_entry_alloc, stage_entry_fill). 'table_offset' the last pool
   byte's offset in stage_pool_objects_alloc_table (the original's D1). 'p_object' left as the last allocator left
   it. */
void stage_pool_objects_alloc(uint32_t &table_offset, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	uint32_t ignored = 0;

	const bool packed = stage_pack_is(stage_number);
	uint32_t entry = packed ? stage_pack_object_list()
		: PROGRAM32(stage_pool_objects_alloc_data_ADDRESS + (int16_t)((uint32_t)stage_number << 2));
	uint16_t count = mem_read16(entry);
	entry += 2u;
	cycles((int16_t)count < 0 ? 58 : 56);
	if ((int16_t)count >= 0)
	{
		uint16_t left = 0;
		do
		{
			if (stage_entry_alloc(entry, ignored, table_offset, object))
			{
				stage_entry_fill(object, entry);
				cycles(144);
			}
			left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 10 : 14);
		} while (left != 0xFFFFu);
	}
	cycles(16);
	p_object = object;
}

namespace
{
/* The stage's palette animations: the class-0x0A objects (20 of them, 0x80 bytes each from 0xFFD71E), of two
   kinds (obj_type, the index of obja_type_table), their states and the frame list kind's substates. */
enum palette_animation_kind : uint8_t { PALETTE_FRAMES = 0, PALETTE_SCRIPT = 1 };
enum palette_animation_state : uint8_t { PALETTE_START = 0, PALETTE_RUN = 2, PALETTE_FREE = 4, PALETTE_FREE_2 = 6 };
enum palette_frames_substate : uint8_t { FRAMES_FIRST = 0, FRAMES_WAIT = 2 };
}

/* Fills scroll 1's column 3, then runs the stage's palette animations (the active class-0x0A objects) by their
   kind: split_dispatch6_read (a frame list) or split_dispatch8_read (a script). 'last_colours' the last palette long
   written, or a jump offset (the original's D1). 'kept_bits' the last palette long's kept bits (the original's D2).
   'copy_count' the script palette copy's counter (the original's D3). */
void overlay_announce_obj10(uint32_t &last_colours, uint32_t &kept_bits, uint32_t &copy_count)
{
	cycles(22);
	scroll1_column_fill(3u, last_colours, kept_bits);
	uint32_t object = 0xFFFFD71Eu;
	uint16_t count = 0x13u;
	cycles(16);
	uint16_t left = 0;
	do
	{
		const uint8_t active = mem_read8(object);
		cycles((active == 0u) ? 22 : 20);
		if (active != 0u)
		{
			const uint8_t kind = mem_read8(object + 0x20u);
			const uint16_t kind_x4 = (uint16_t)((uint32_t)kind << 2);
			const uint32_t handler = PROGRAM32(obja_type_table_ADDRESS + kind_x4);
			cycles(60);
			switch (kind)
			{
			case PALETTE_FRAMES:
				split_dispatch6_read(kind_x4, pointer_to(object), last_colours, kept_bits);
				break;
			case PALETTE_SCRIPT:
				split_dispatch8_read(kind_x4, pointer_to(object), last_colours, copy_count);
				break;
			default:
				invalid_jump(handler);
			}
		}
		left = count - 1u;
		count = left;
		object += 0x80u;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* A frame list palette animation's states (stage_obja_0_table by its state; the high byte of 'kind_x4', the kind
   times 4, kept in the index as the original has it): its start, its run (split_dispatch7_read), its free. 'last_colours' the
   last palette long written (the jump offset before it) (the original's D1). 'kept_bits' the last palette long's
   kept bits (the original's D2). 'animation' the palette animation object (the original's A6). */
void split_dispatch6_read(uint16_t kind_x4, ram_ptr<struct object> animation, uint32_t &last_colours, uint32_t &kept_bits)
{
	const uint16_t state = (uint16_t)((kind_x4 & ~0xFFu) | animation->state);

	set_low_word(last_colours, stage_obja_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case PALETTE_START:
		split_object_start(state, animation);
		return;
	case PALETTE_RUN:
		split_dispatch7_read(state, animation, last_colours, kept_bits);
		return;
	case PALETTE_FREE:
	case PALETTE_FREE_2:
		split_object_free(animation);
		return;
	default:
		invalid_jump(stage_obja_0_table_ADDRESS + (int16_t)last_colours);
	}
}

/* Starts a frame list palette animation by its variant (the tables from 0x0C8EA6 on): its flags (split_flags),
   its frames' set (spawn_param, also accel_x's high byte), its palette (accel_x's low byte), its frame time
   (timer_b) and its frame list (script_bank:tile_bank); its target in the graphics RAM goes to
   accel_y:row_shifted_x (0x900000, 0x400 a set and 0x20 a palette). 'state_word' the animation's state, its high
   byte kept in the variant index (the original's D0). */
void split_object_start(uint16_t state_word, ram_ptr<struct object> object)
{
	object->state += 2u;
	object->script_index = 0u;
	const uint16_t variant = (uint16_t)((state_word & ~0xFFu) | object->variant);
	object->split_flags = split_object_start_data[variant];
	object->spawn_param = split_object_start_spawn_param[variant];
	object->accel_x = (object->accel_x & 0xFFu) | ((split_object_start_spawn_param[variant] & 0xFFu) << 8u);
	object->accel_x = (object->accel_x & 0xFF00u) | (split_object_start_accel_x[variant] & 0xFFu);
	object->timer_b = split_object_start_timer_b[variant];
	const uint32_t frames = split_object_start_script_bank_long_ADDRESS + (int16_t)split_object_start_script_bank_long[variant & 0x7FFFu];
	object->script_bank = (uint16_t)(frames >> 16u);
	object->tile_bank = (uint16_t)frames;
	cycles(222);
	const uint32_t target = 0x900000u + (int16_t)(((uint32_t)(uint8_t)(object->accel_x >> 8u) << 2) << 8) + (uint16_t)((uint32_t)(uint8_t)object->accel_x << 5);
	object->accel_y = (uint16_t)(target >> 16u);
	object->row_shifted_x = (uint16_t)target;
	cycles(148);
}

/* A frame list palette animation's run (split_dispatch7_read_table by its substate): its first frame, then its
   waits. 'last_colours' the last palette long written (the jump offset before it) (the original's D1). 'kept_bits'
   the last palette long's kept bits (the original's D2). 'animation' the palette animation object (the original's
   A6). */
void split_dispatch7_read(uint16_t state, ram_ptr<struct object> animation, uint32_t &last_colours, uint32_t &kept_bits)
{
	const uint16_t substate = (uint16_t)((state & ~0xFFu) | animation->substate);

	set_low_word(last_colours, split_dispatch7_read_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case FRAMES_FIRST:
		split_object_step_on(animation, last_colours, kept_bits);
		return;
	case FRAMES_WAIT:
		split_object_wait(animation, last_colours, kept_bits);
		return;
	default:
		invalid_jump(split_dispatch7_read_table_ADDRESS + (int16_t)last_colours);
	}
}

/* Steps the animation's substate on and puts its first frame (split_object_frame_next). 'last_colours' the last
   palette long written (the jump offset before it) (the original's D1). 'kept_bits' the last palette long's kept
   bits (the original's D2). */
void split_object_step_on(ram_ptr<struct object> object, uint32_t &last_colours, uint32_t &kept_bits)
{
	object->substate += 2u;
	cycles(16);
	split_object_frame_next(object, last_colours, kept_bits);
}

/* Puts the animation's next frame: the frame time again (timer from timer_b), the next byte of its frame list
   (script_bank:tile_bank, at script_index; a negative byte goes back to its start, or ends the animation's run
   where split_flags is negative) into hitfreeze_counter, and that frame's palette (split_object_frame_ptr, eight
   longs) into its target, each colour's bits 0x0FFF0FFF from the frame and the rest kept. 'last_colours' the last palette long written (the jump offset before it)
   (the original's D1). 'kept_bits' the last palette long's kept bits (the original's D2). */
void split_object_frame_next(ram_ptr<struct object> object, uint32_t &last_colours, uint32_t &kept_bits)
{
	uint8_t frame = 0;

	object->timer = object->timer_b;
	cycles(20);
	for (;;)
	{
		frame = mem_read8((((uint32_t)object->script_bank << 16u) | object->tile_bank) + (int16_t)object->script_index);
		cycles((int8_t)frame >= 0 ? 52 : 50);
		if ((int8_t)frame >= 0)
			break;
		const uint8_t flags = object->split_flags;
		cycles((int8_t)flags >= 0 ? 22 : 20);
		if ((int8_t)flags < 0)
		{
			object->state += 2u;
			cycles(32);
			return;
		}
		object->script_index = 0u;
		cycles(26);
	}
	object->hitfreeze_counter = frame;
	object->script_index++;
	cycles(46);
	uint32_t source = split_object_frame_ptr(object);
	uint32_t target = (((uint32_t)object->accel_y << 16u) | (uint16_t)object->row_shifted_x);
	cycles(26);
	for (int i = 0; i < 8; i++)
	{
		kept_bits = mem_read32(target) & ~0xFFF0FFFu;
		last_colours = mem_read32(source) | kept_bits;
		mem_write32(target, last_colours);
		source += 4u;
		target += 4u;
	}
	cycles(496);
}

/* Counts the animation's frame time down, putting its next frame at its end. 'last_colours' the last palette long
   written (the jump offset before it) (the original's D1). 'kept_bits' the last palette long's kept bits (the
   original's D2). */
void split_object_wait(ram_ptr<struct object> object, uint32_t &last_colours, uint32_t &kept_bits)
{
	const uint8_t timer = object->timer;

	object->timer = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
		split_object_frame_next(object, last_colours, kept_bits);
	else
		cycles(16);
}

/* Clears the animation's object and pushes it back on class 0x0A's free stack (objA_free_sp, objA_free_count). */
void split_object_free(ram_ptr<struct object> object)
{
	cycles(10);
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
	const uint32_t free_sp = (int16_t)objA_free_sp - 2u;
	mem_write16(free_sp, address_of(object));
	objA_free_sp = free_sp;
	objA_free_count++;
	cycles(148);
}

/* A frame's palette (kept in split_source): split_object_frame_ptr_data by the frames' set (spawn_param), 0x400
   bytes on for each stage (stage_number_shown) and 0x20 for each frame (hitfreeze_counter). */
uint32_t split_object_frame_ptr(ram_ptr<struct object> object)
{
	const uint32_t source = split_object_frame_ptr_data[object->spawn_param] + (int16_t)(((uint32_t)stage_pack_row(stage_number_shown) << 8) << 2) + (uint16_t)((uint32_t)object->hitfreeze_counter << 5);

	object->split_source = source;
	cycles(176);
	return source;
}

/* A script palette animation's states (stage_obja_1_table by its state, the high byte of 'kind_x4' kept in the
   index as in split_dispatch6_read): its start, its run, its free. 'animation' the palette animation object (the original's A6).
   'jump_offset' the state's jump offset, or the script's offset, in its low word (the original's D1). 'copy_count'
   the script palette copy's counter (the original's D3). */
void split_dispatch8_read(uint16_t kind_x4, ram_ptr<struct object> animation, uint32_t &jump_offset, uint32_t &copy_count)
{
	const uint16_t state = (uint16_t)((kind_x4 & ~0xFFu) | animation->state);
	uint32_t offset = stage_obja_1_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case PALETTE_FREE:
	case PALETTE_FREE_2:
		split_object_free(animation);
		break;
	case PALETTE_START:
		offset = split_object_script_start(state, offset, animation);
		break;
	case PALETTE_RUN:
		copy_count = split_object_script_step(copy_count, animation);
		break;
	default:
		invalid_jump(stage_obja_1_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Starts a script palette animation: its script (split_object_script_start_data by its variant) into
   script_bank:tile_bank and the script's first wait into script_index. 'state_word' the animation's state, its high
   byte kept in the variant index (the original's D0). 'script_offset' the register word whose low word takes the
   script's offset in split_object_script_start_data, returned (the original's D1). */
uint32_t split_object_script_start(uint16_t state_word, uint32_t script_offset, ram_ptr<struct object> object)
{
	object->state += 2u;
	const uint16_t variant = (uint16_t)((state_word & ~0xFFu) | object->variant);
	set_low_word(script_offset, split_object_script_start_data[((variant & ~0xFFu) | (uint8_t)(variant * 2u)) / 2u]);
	const uint32_t script = split_object_script_start_data_ADDRESS + (int16_t)script_offset;
	object->script_bank = (uint16_t)(script >> 16u);
	object->tile_bank = (uint16_t)script;
	object->script_index = DATA16(script);
	cycles(110);
	return script_offset;
}

/* Counts the script's wait (script_index) down; at its end takes the script's next entry (6 bytes on: its wait,
   0 to jump to the script its long names, negative to free the animation) and puts the entry's palettes: a list
   of a palette group byte (split_object_script_step_data's longs) and a palette byte (0x20 bytes each), eight
   longs each, merged as split_object_frame_next does, to a negative byte. The counter comes back. */
uint32_t split_object_script_step(uint32_t count, ram_ptr<struct object> object)
{
	const uint16_t wait = object->script_index;

	object->script_index = wait - 1u;
	cycles((wait != 1u) ? 26 : 28);
	if (wait != 1u)
	{
		cycles(16);
		return count;
	}
	uint32_t script = (((uint32_t)object->script_bank << 16u) | object->tile_bank) + 6u;
	uint16_t next_wait = mem_read16(script);
	const bool jump = next_wait == 0u;
	cycles((int16_t)next_wait < 0 ? 46 : 48);
	if ((int16_t)next_wait < 0)
	{
		split_object_free(object);
		return count;
	}
	cycles((!jump) ? 10 : 8);
	if (jump)
	{
		script = mem_read32(script + 2u);
		next_wait = mem_read16(script);
		cycles(28);
	}
	object->script_index = next_wait;
	object->script_bank = (uint16_t)(script >> 16u);
	object->tile_bank = (uint16_t)script;
	uint32_t palettes = mem_read32(script + 2u);
	cycles(44);
	for (;;)
	{
		const uint8_t group = mem_read8(palettes);
		palettes++;
		cycles((int8_t)group < 0 ? 22 : 20);
		if ((int8_t)group < 0)
			break;
		uint16_t group_x4 = group;
		group_x4 = (uint8_t)(group_x4 * 2u);
		group_x4 = (uint8_t)(group_x4 * 2u);
		uint32_t target = PROGRAM32(split_object_script_step_data_ADDRESS + group_x4) + (uint16_t)((uint32_t)mem_read8(palettes) << 5);
		set_low_word(count, 7u);
		palettes++;
		cycles(70);
		uint16_t left = 0;
		do
		{
			mem_write32(target, (mem_read32(target) & ~0xFFF0FFFu) | mem_read32(palettes));
			left = count - 1u;
			set_low_word(count, left);
			palettes += 4u;
			target += 4u;
			cycles((left != 0xFFFFu) ? 64 : 68);
		} while (left != 0xFFFFu);
		cycles(10);
	}
	cycles(16);
	return count;
}

/* Spawns the stage's objects: the list of stage_objects_spawn_data by the stage's object set
   (stage_object_set), as stage_pool_objects_alloc does. 'alloc_result' what the last allocator left (the set times 4 where
   the list is empty) (the original's D0). 'table_offset' the last pool byte's offset in
   stage_pool_objects_alloc_table (the original's D1). 'p_object' left as the last allocator left it. */
void stage_objects_spawn(uint32_t &alloc_result, uint32_t &table_offset, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	uint32_t set_x4 = (alloc_result & ~0xFFFFu) | stage_object_set;
	set_low_word(set_x4, set_x4 << 2);
	uint32_t entry = PROGRAM32(stage_objects_spawn_data_ADDRESS + (int16_t)set_x4);
	uint16_t count = mem_read16(entry);
	entry += 2u;
	cycles((int16_t)count < 0 ? 58 : 56);
	if ((int16_t)count >= 0)
	{
		uint16_t left = 0;
		do
		{
			if (stage_entry_alloc(entry, set_x4, table_offset, object))
			{
				stage_entry_fill(object, entry);
				cycles(144);
			}
			left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 10 : 14);
		} while (left != 0xFFFFu);
	}
	cycles(16);
	alloc_result = set_x4;
	p_object = object;
}

/* Spawns the stage's second list of objects (stage_objects_spawn_b_data by stage_object_set) as
   stage_objects_spawn does, keeping each object's address in the list at 0xFF2948 and their number less 1 in
   stage_objects_spawned. 'table_offset' the last pool byte's offset in stage_pool_objects_alloc_table (the
   original's D1). 'p_object' left as the last allocator left it. */
void stage_objects_spawn_b(uint32_t &table_offset, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	uint32_t ignored = 0;

	uint32_t entry = PROGRAM32(stage_objects_spawn_b_data_ADDRESS + (int16_t)((uint32_t)stage_object_set << 2));
	uint32_t spawned = 0xFF2948u;
	stage_objects_spawned = 0xFFFFu;
	uint16_t count = mem_read16(entry);
	entry += 2u;
	cycles((int16_t)count < 0 ? 86 : 84);
	if ((int16_t)count >= 0)
	{
		uint16_t left = 0;
		do
		{
			if (stage_entry_alloc(entry, ignored, table_offset, object))
			{
				stage_objects_spawned++;
				mem_write32(spawned, address_of(object));
				stage_entry_fill(object, entry);
				spawned += 4u;
				cycles(172);
			}
			left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 10 : 14);
		} while (left != 0xFFFFu);
	}
	cycles(16);
	p_object = object;
}

namespace
{
/* The cameras' states (the main camera's camera_state, layer A's the second byte of ending_state) and their
   setup's substates (camera_substate; ending_state's low byte), the follow's ways (camera_x_dispatch,
   camera_y_dispatch) and layer A's (layer_a_x_dispatch, layer_a_y_dispatch): each the index of its jump table. */
enum camera_state_index : uint8_t { CAMERA_SETUP = 0, CAMERA_RUN = 2 };
enum camera_setup : uint8_t { SETUP_LOAD = 0, SETUP_WAIT = 2, SETUP_REFRESH = 4, SETUP_DONE = 6 };
enum camera_follow_way : uint8_t { FOLLOW_PLAYERS = 0, FOLLOW_NONE = 2 };
enum layer_a_setup : uint8_t { LAYER_A_REFRESH = 0, LAYER_A_START = 2, LAYER_A_WAIT = 4, LAYER_A_DONE = 6 };
enum layer_a_x_way : uint8_t { LAYER_A_X_FOLLOW = 0, LAYER_A_X_AUTO = 2, LAYER_A_X_AUTO_PLAIN = 4, LAYER_A_X_NONE = 6 };
enum layer_a_y_way : uint8_t
{
	LAYER_A_Y_NONE = 0, LAYER_A_Y_SNAP = 2, LAYER_A_Y_HALF = 4, LAYER_A_Y_FIVE_FOURTHS = 6, LAYER_A_Y_NINE_EIGHTHS = 8,
	LAYER_A_Y_SEVEN_EIGHTHS = 10, LAYER_A_Y_FIVE_EIGHTHS = 12, LAYER_A_Y_WORD = 14, LAYER_A_Y_QUARTER = 16, LAYER_A_Y_PAN = 18
};
}

/* Fills scroll 1's column 4, then runs the main camera (its block at 0xFF8ECE: camera_state_main) and the
   layers' cameras (camera_task_layer_c). 'block_offset' the layers' jump and block offsets (the original's D1).
   'left_edge' the follow's left edge (the original's D2). 'kept_pointer' the pointer the layers' pan leaves (the
   original's A4). */
void overlay_announce_camera(uint32_t &block_offset, uint32_t &left_edge, uint32_t &right_edge, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	cycles(22);
	scroll1_column_fill(4u, block_offset, left_edge);
	cycles(26);
	camera_state_main(left_edge, right_edge, left_body_offset);
	camera_task_layer_c(block_offset, left_edge, right_edge, left_body_offset, kept_pointer);
}

/* Runs the layers' cameras: layer C's (camera_state_layer_c), layer A's (its block at 0xFF8E4E) and layer B's
   (0xFF8F4E); on Cammy's stage scroll 2's shift follows screen_y. 'block_offset' the layers' jump and block offsets
   (the original's D1). 'left_body_offset' the left player's body offset (the original's D4). 'kept_pointer' the
   pointer layer A's pan leaves (the original's A4). */
void camera_task_layer_c(uint32_t &block_offset, uint32_t &sound_pan, uint32_t &column_offset, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	cycles(18);
	camera_state_layer_c(block_offset, sound_pan, column_offset, left_body_offset);
	cycles(26);
	camera_state_layer_a(0xFFFF8E4Eu, block_offset, sound_pan, column_offset, left_body_offset, kept_pointer);
	cycles(26);
	camera_state_layer_b(block_offset, sound_pan, column_offset);
	const uint16_t stage = stage_number;
	cycles((stage != STAGE_CAMMY) ? 26 : 24);
	if (stage == STAGE_CAMMY)
	{
		scroll2_shift = screen_y;
		cycles(20);
	}
	cycles(16);
}

/* The main camera by its state (camera_state_main_table): its setup, then each frame's follow. 'left_edge' the
   follow's left edge (the setup's word loop end) (the original's D2). 'right_edge' the follow's right edge (the
   setup's block offset) (the original's D3). 'left_body_offset' the left player's body offset (the original's D4). */
void camera_state_main(uint32_t &left_edge, uint32_t &right_edge, uint32_t &left_body_offset)
{
	const uint16_t state = camera_state;
	const uint16_t offset = camera_state_main_table[state / 2u];

	cycles(44);
	switch (state)
	{
	case CAMERA_SETUP:
		camera_substate_main(left_edge, right_edge);
		return;
	case CAMERA_RUN:
		camera_step_frame(left_edge, right_edge, left_body_offset);
		return;
	default:
		invalid_jump(camera_state_main_table_ADDRESS + (int16_t)offset);
	}
}

/* The main camera's setup by its substate (camera_substate_main_table): the stage's tiles and bounds, a wait,
   layer 2's tile map, the end. 'copy_end' the refresh's word loop end (0xFFFF) in its low word (the original's D2).
   'block_offset' the refresh's last block offset from 0x320000 (the original's D3). */
void camera_substate_main(uint32_t &copy_end, uint32_t &block_offset)
{
	const uint16_t substate = camera_substate;
	const uint16_t offset = camera_substate_main_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case SETUP_LOAD:
		camera_setup_load_tiles_a();
		break;
	case SETUP_WAIT:
		camera_setup_wait_main();
		break;
	case SETUP_REFRESH:
		block_offset = camera_setup_refresh_main(copy_end);
		break;
	case SETUP_DONE:
		camera_setup_done();
		break;
	default:
		invalid_jump(camera_substate_main_table_ADDRESS + (int16_t)offset);
	}
}

/* Loads the stage's tiles for layer A, the main layer and layer B, its bounds, planes, layer control and row
   scroll offset, and clears the cameras' phases and follow modes (stage_camera_ready cleared). */
void camera_setup_load_tiles_a(void)
{
	camera_substate += 2u;
	video_layer_mode = 1u;
	cycles(50);
	scroll_tiles_stage_layer_a();
	cycles(18);
	scroll_tiles_stage_main();
	cycles(18);
	scroll_tiles_stage_layer_b();
	cycles(18);
	stage_bounds_load();
	cycles(18);
	stage_plane_params_set();
	cycles(18);
	stage_layer_control_set();
	cycles(18);
	stage_row_scroll_offset_set();
	camera_column_phase = 0u;
	camera_row_phase = 0u;
	camera_follow_mode = 0u;
	camera_follow_mode_y = 0u;
	stage_camera_ready = 0u;
	cycles(84);
}

/* A frame's wait in the main camera's setup. */
void camera_setup_wait_main(void)
{
	camera_substate += 2u;
	cycles(32);
}

/* Puts layer 2's camera at the screen's (0xC0 less in x) and copies its tile map into the graphics RAM at
   0x906000: eight columns of camera_map's blocks (0x400 bytes each from 0x320000), each word pair's first word
   0x2000 on. 'copy_end' the word loop end (0xFFFF) in its low word (the original's D2). 'block_offset' the last
   column's block offset from 0x320000 (the original's D3). */
uint32_t camera_setup_refresh_main(uint32_t &copy_end)
{
	uint32_t block_offset = 0;
	camera_substate += 2u;
	cycles(26);
	layer2_cam_x = screen_x - 0xC0u;
	layer2_cam_y = screen_y;
	if (stage_pack_windows_held())
		return block_offset;    /* the packed stage's windows are written whole at its load */
	uint32_t target = 0x906000u;
	uint16_t column = 0u;
	uint16_t columns = 7u;
	cycles(76);
	uint16_t words = 0;
	uint16_t columns_left = 0;
	do
	{
		block_offset = ((uint32_t)mem_read16(camera_map + (int16_t)column) << 8) << 2;
		uint32_t source = 0x320000u + block_offset;
		words = 0xFFu;
		cycles(110);
		uint16_t words_left = 0;
		do
		{
			io_write32(target, mem_read32(source));
			target += 4u;
			io_write16(target - 4u, io_read16(target - 4u) + 0x2000u);
			words_left = words - 1u;
			words = words_left;
			source += 4u;
			cycles((words_left != 0xFFFFu) ? 50 : 54);
		} while (words_left != 0xFFFFu);
		column += 2u;
		columns_left = columns - 1u;
		columns = columns_left;
		cycles((columns_left != 0xFFFFu) ? 14 : 18);
	} while (columns_left != 0xFFFFu);
	cycles(16);
	set_low_word(copy_end, words);
	return block_offset;
}

/* Ends the main camera's setup: its state on, its hold cleared, stage_camera_ready set. */
void camera_setup_done(void)
{
	camera_state += 2u;
	camera_substate = 0u;
	camera_hold = 0u;
	stage_camera_ready = 1u;
	cycles(80);
}

/* The main camera's frame: its steps cleared, the follow in x and y unless it is held (camera_hold), and layer
   2's camera put at the screen's. 'left_edge' the follow's left edge (the original's D2). 'right_edge' the follow's
   right edge (the original's D3). 'left_body_offset' the left player's body offset (the original's D4). */
void camera_step_frame(uint32_t &left_edge, uint32_t &right_edge, uint32_t &left_body_offset)
{
	screen_x_step = 0u;
	screen_y_step = 0u;
	const uint8_t hold = camera_hold;
	cycles((hold != 0u) ? 54 : 52);
	if (hold == 0u)
	{
		cycles(18);
		camera_follow_dispatch(left_edge, right_edge, left_body_offset);
		cycles(18);
		left_edge = camera_follow_dispatch_y(left_edge);
	}
	layer2_cam_x = screen_x - 0xC0u;
	layer2_cam_y = screen_y;
	cycles(68);
}

/* The follow in x by camera_x_dispatch (camera_follow_dispatch_table): the players', or none. 'left_edge' the
   follow's left edge (the original's D2). 'right_edge' the follow's right edge (the original's D3).
   'left_body_offset' the left player's body offset (the original's D4). */
void camera_follow_dispatch(uint32_t &left_edge, uint32_t &right_edge, uint32_t &left_body_offset)
{
	const uint16_t way = camera_x_dispatch;
	const uint16_t offset = camera_follow_dispatch_table[way / 2u];

	cycles(44);
	switch (way)
	{
	case FOLLOW_NONE:
		camera_follow_nop();
		break;
	case FOLLOW_PLAYERS:
		camera_follow(left_edge, right_edge, left_body_offset);
		break;
	default:
		invalid_jump(camera_follow_dispatch_table_ADDRESS + (int16_t)offset);
	}
}

/* Does nothing (an empty entry of camera_follow_dispatch). */
void camera_follow_nop(void)
{
	cycles(16);
}

/* Follows the players in x: each player's x (the other's where its screen_clamp_off is set) with its body
   offset (body_offset_x where body_offset_on, ahead of it by its facing) and its body_span out on its side.
   Where the two are less than 0x100 apart the screen scrolls right while the right one is past screen_x +
   0x140, else left while the left one is short of screen_x + 0x40 (no scroll between); where they are
   0x100-0x17F apart it scrolls to keep their middle at screen_x + 0xC0; wider apart it stays. A scroll is at
   most 6 a frame either way (collision_push_flag's test sets the same 6: a quirk of the original) and stops at
   the stage's bounds; screen_x_step and camera_follow_mode (0x0C left, 4 right) say how it went. 'left_edge' the follow's left edge (the original's D2).
   'right_edge' the follow's right edge (the original's D3). 'left_body_offset' the left player's body offset (the
   original's D4). */
void camera_follow(uint32_t &left_edge, uint32_t &right_edge, uint32_t &left_body_offset)
{
	/* Player 1's and player 2's x and body offset, then the left one's and the right one's. */
	uint32_t left_x = (left_edge & ~0xFFFFu) | (uint16_t)players[0]->pos_x;
	const uint8_t clamp_off1 = players[0]->screen_clamp_off;
	cycles((clamp_off1 == 0u) ? 34 : 32);
	if (clamp_off1 != 0u)
	{
		set_low_word(left_x, players[1]->pos_x);
		cycles(12);
	}
	uint32_t left_offset = 0u;
	const uint8_t offset_on1 = players[0]->body_offset_on;
	cycles((offset_on1 == 0u) ? 26 : 24);
	if (offset_on1 != 0u)
	{
		left_offset = players[0]->body_offset_x;
		const uint8_t facing = players[0]->facing;
		cycles((facing != FACING_LEFT) ? 34 : 32);
		if (facing == FACING_LEFT)
		{
			left_offset = (uint16_t)(0u - left_offset);
			cycles(4);
		}
		set_low_word(left_x, left_x + left_offset);
		cycles(4);
	}
	uint32_t right_x = (right_edge & ~0xFFFFu) | (uint16_t)players[1]->pos_x;
	const uint8_t clamp_off2 = players[1]->screen_clamp_off;
	cycles((clamp_off2 == 0u) ? 34 : 32);
	if (clamp_off2 != 0u)
	{
		set_low_word(right_x, players[0]->pos_x);
		cycles(12);
	}
	uint32_t right_offset = 0u;
	const uint8_t offset_on2 = players[1]->body_offset_on;
	cycles((offset_on2 == 0u) ? 26 : 24);
	if (offset_on2 != 0u)
	{
		right_offset = players[1]->body_offset_x;
		const uint8_t facing = players[1]->facing;
		cycles((facing != FACING_LEFT) ? 34 : 32);
		if (facing == FACING_LEFT)
		{
			right_offset = (uint16_t)(0u - right_offset);
			cycles(4);
		}
		set_low_word(right_x, right_x + right_offset);
		cycles(4);
	}
	ram_ptr<struct player> left = pointer_to(0xFFFF844Eu);     /* (player 1) */
	ram_ptr<struct player> right = pointer_to(0xFFFF884Eu);    /* (player 2) */
	cycles((int16_t)left_x < (int16_t)right_x ? 30 : 28);
	if ((int16_t)right_x <= (int16_t)left_x)
	{
		std::swap(left_x, right_x);
		std::swap(left, right);
		std::swap(left_offset, right_offset);
		cycles(18);
	}
	set_low_word(left_x, left_x - left->body_span);
	set_low_word(right_x, right_x + right->body_span);
	const auto put_back = [&]()
	{
		left_edge = left_x;
		right_edge = right_x;
		left_body_offset = left_offset;
	};

	const uint16_t apart = (uint16_t)(right_x - left_x);
	uint16_t to_right = apart;
	uint16_t scroll = 0u;
	bool past_right = false;
	bool past_left = false;
	cycles((apart >= 0x100u) ? 54 : 56);
	if (apart < 0x100u)
	{
		to_right = (uint16_t)(right_x - screen_x - 0x140u);
		cycles((int16_t)to_right >= 0 ? 38 : 36);
		past_right = (int16_t)to_right >= 0;
		if (!past_right)
		{
			scroll = (uint16_t)(left_x - screen_x - 0x40u);
			cycles((int16_t)scroll < 0 ? 30 : 32);
			if ((int16_t)scroll >= 0)
			{
				cycles(16);
				put_back();
				return;
			}
			past_left = true;
		}
	}
	bool scroll_left = past_left;
	if (!past_right && !past_left)
	{
		cycles((to_right >= 0x180u) ? 18 : 16);
		if (to_right >= 0x180u)
		{
			cycles(16);
			put_back();
			return;
		}
		scroll = ((uint16_t)(left->pos_x + left_offset - left->body_span + right->pos_x + right_offset + right->body_span) >> 1) - screen_x - 0xC0u;
		cycles((int16_t)scroll < 0 ? 94 : 96);
		scroll_left = (int16_t)scroll < 0;
	}
	if (scroll_left)
	{
		uint16_t most = 0xFFFAu;
		const uint16_t pushed = collision_push_flag;
		cycles((pushed == 0u) ? 26 : 24);
		if (pushed != 0u)
		{
			most = 0xFFFAu;
			cycles(4);
		}
		cycles((most <= scroll) ? 14 : 12);
		if (scroll < most)
		{
			scroll = most;
			cycles(4);
		}
		set_low_word(right_x, screen_x);
		screen_x += scroll;
		set_low_word(left_x, stage_bound_x_min);
		const uint16_t new_x = screen_x;
		cycles(((uint16_t)left_x < new_x) ? 62 : 60);
		if ((uint16_t)left_x < new_x)
		{
			screen_x_step = scroll;
			camera_follow_mode = 0xCu;
			cycles(44);
		}
		else
		{
			screen_x = stage_bound_x_min;
			set_low_word(left_x, left_x - right_x);
			screen_x_step = left_x;
			camera_follow_mode = 0xCu;
			cycles(68);
		}
	}
	else
	{
		if (!past_right)
		{
			to_right = scroll;
			cycles(4);
		}
		uint16_t most = 6u;
		const uint16_t pushed = collision_push_flag;
		cycles((pushed == 0u) ? 26 : 24);
		if (pushed != 0u)
		{
			most = 6u;
			cycles(4);
		}
		cycles((to_right < most) ? 14 : 12);
		if (most <= to_right)
		{
			to_right = most;
			cycles(4);
		}
		set_low_word(right_x, screen_x);
		screen_x += to_right;
		set_low_word(left_x, stage_bound_x_max);
		const uint16_t new_x = screen_x;
		cycles((new_x <= (uint16_t)left_x) ? 62 : 60);
		if (new_x <= (uint16_t)left_x)
		{
			screen_x_step = to_right;
			camera_follow_mode = 4u;
			cycles(44);
		}
		else
		{
			screen_x = stage_bound_x_max;
			set_low_word(left_x, left_x - right_x);
			screen_x_step = left_x;
			camera_follow_mode = 4u;
			cycles(68);
		}
	}
	put_back();
}

/* The follow in y by camera_y_dispatch (camera_follow_dispatch_y_table): the players', or none. Returns
   'left_edge', with screen_y before the scroll in its low word where the follow scrolls (the original's D2). */
uint32_t camera_follow_dispatch_y(uint32_t left_edge)
{
	const uint16_t way = camera_y_dispatch;
	const uint16_t offset = camera_follow_dispatch_y_table[way / 2u];

	cycles(44);
	switch (way)
	{
	case FOLLOW_PLAYERS:
		return camera_follow_y(left_edge);
	case FOLLOW_NONE:
		camera_follow_y_nop();
		return left_edge;
	default:
		invalid_jump(camera_follow_dispatch_y_table_ADDRESS + (int16_t)offset);
	}
}

/* Follows the players in y, unless a takeover holds the camera (takeover_camera_hold), a throw holds it
   (throw_hold_mask) or it shakes (camera_shake_y): the higher of the two (a player with camera_raise counts as
   0x28), at most 0xA8, puts screen_y at an eighth of its height over 0x28. It scrolls at most 2 a frame down
   (camera_follow_mode_y 0) and up (8; -1 and -2 kept, less made -2) and stops at the stage's bounds;
   screen_y_step says how far it went. 'prior_y' screen_y before the follow, in its low word (the original's D2). */
uint32_t camera_follow_y(uint32_t prior_y)
{
	const uint8_t takeover = takeover_camera_hold;
	cycles((takeover != 0u) ? 22 : 24);
	if (takeover != 0u)
	{
		camera_follow_y_nop();
		return prior_y;
	}
	const uint8_t throw_hold = throw_hold_mask;
	cycles((throw_hold != 0u) ? 22 : 24);
	if (throw_hold != 0u)
	{
		camera_follow_y_nop();
		return prior_y;
	}
	const uint16_t shake = camera_shake_y;
	cycles((shake != 0u) ? 22 : 24);
	if (shake != 0u)
	{
		camera_follow_y_nop();
		return prior_y;
	}
	uint16_t height = (uint16_t)players[0]->pos_y;
	const uint8_t raise1 = players[0]->camera_raise;
	cycles((raise1 == 0u) ? 34 : 32);
	if (raise1 != 0u)
	{
		height = 0x28u;
		cycles(8);
	}
	uint16_t height2 = (uint16_t)players[1]->pos_y;
	const uint8_t raise2 = players[1]->camera_raise;
	cycles((raise2 == 0u) ? 34 : 32);
	if (raise2 != 0u)
	{
		height2 = 0x28u;
		cycles(8);
	}
	cycles((height2 < height) ? 14 : 12);
	if (height <= height2)
	{
		height = height2;
		cycles(4);
	}
	cycles((height < 0xA8u) ? 18 : 16);
	if (height >= 0xA8u)
	{
		height = 0xA8u;
		cycles(8);
	}
	uint16_t scroll = ((uint16_t)(height - 0x28u) >> 3) - screen_y;
	cycles((int16_t)scroll < 0 ? 42 : 44);
	if ((int16_t)scroll < 0)
	{
		camera_follow_mode_y = 8u;
		cycles((int16_t)scroll > -3 ? 34 : 32);
		if ((int16_t)scroll <= -3)
		{
			scroll = 0xFFFEu;
			cycles(4);
		}
		set_low_word(prior_y, screen_y);
		screen_y += scroll;
		const uint16_t bound = stage_bound_y_min;
		const uint16_t new_y = screen_y;
		cycles((int16_t)bound < (int16_t)new_y ? 62 : 60);
		if ((int16_t)bound < (int16_t)new_y)
		{
			screen_y_step = scroll;
			cycles(12);
			camera_follow_y_nop();
			return prior_y;
		}
		screen_y = stage_bound_y_min;
		screen_y_step = bound - prior_y;
		cycles(52);
		return prior_y;
	}
	camera_follow_mode_y = 0u;
	cycles((int16_t)scroll < 3 ? 34 : 32);
	if ((int16_t)scroll >= 3)
	{
		scroll = 2u;
		cycles(4);
	}
	set_low_word(prior_y, screen_y);
	screen_y += scroll;
	const uint16_t bound = stage_bound_y_max;
	const uint16_t new_y = screen_y;
	cycles((new_y < bound) ? 62 : 60);
	if (new_y < bound)
	{
		screen_y_step = scroll;
		cycles(28);
		return prior_y;
	}
	screen_y = stage_bound_y_max;
	screen_y_step = bound - prior_y;
	cycles(52);
	return prior_y;
}

/* Does nothing (an empty entry of camera_follow_dispatch_y). */
void camera_follow_y_nop(void)
{
	cycles(16);
}

/* Layer A's camera by its state (the second byte of ending_state; camera_state_layer_a_table): its setup, then
   each frame's. 'camera' layer A's camera (the original's A6). 'block_offset' the state's jump offset, then the
   setup's block offset (the original's D1). 'column_offset' the column offset of the tile column drawn (the
   original's D3). 'left_body_offset' the left player's body offset (the original's D4). 'kept_pointer' the pointer
   layer A's pan leaves (the original's A4). */
void camera_state_layer_a(uint32_t camera, uint32_t &block_offset, uint32_t &sound_pan, uint32_t &column_offset, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	const uint16_t state = (uint8_t)(ending_state >> 8u);

	set_low_word(block_offset, camera_state_layer_a_table[state / 2u]);
	cycles(44);
	switch (state)
	{
	case CAMERA_SETUP:
		camera_substate_layer_a(camera, block_offset, column_offset, left_body_offset);
		return;
	case CAMERA_RUN:
		camera_layer_a_frame(camera, block_offset, sound_pan, column_offset, kept_pointer);
		return;
	default:
		invalid_jump(camera_state_layer_a_table_ADDRESS + (int16_t)block_offset);
	}
}

/* Layer A's setup by its substate (ending_state's low byte; camera_substate_layer_a_table): its redraw, its
   start, a wait, the end. 'camera' layer A's camera (the original's A6). 'block_offset' the substate's jump offset,
   then the setup's block offset (the original's D1). 'column_offset' the column offset of the tile column drawn (the
   original's D3). 'left_body_offset' the left player's body offset (the original's D4). */
void camera_substate_layer_a(uint32_t camera, uint32_t &block_offset, uint32_t &column_offset, uint32_t &left_body_offset)
{
	const uint16_t substate = (uint8_t)ending_state;

	set_low_word(block_offset, camera_substate_layer_a_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case LAYER_A_REFRESH:
		camera_setup_refresh_layer_a(pointer_to(camera), block_offset, column_offset, left_body_offset);
		break;
	case LAYER_A_START:
		camera_setup_layer_a_step(pointer_to(camera), block_offset, column_offset);
		break;
	case LAYER_A_WAIT:
		camera_setup_wait_layer_a();
		break;
	case LAYER_A_DONE:
		camera_setup_next_state_layer_a();
		break;
	default:
		invalid_jump(camera_substate_layer_a_table_ADDRESS + (int16_t)block_offset);
	}
}

/* Redraws layer A (scroll_a_redraw). 'layer_camera' layer A's camera (the original's A6). 'column_offset' the
   redraw's column offset (the original's D3). 'redraw_count' the redraw's counter (the original's D4). */
void camera_setup_refresh_layer_a(ram_ptr<struct camera> layer_camera, uint32_t &block_offset, uint32_t &column_offset, uint32_t &redraw_count)
{
	column_offset = 0; redraw_count = 0; uint32_t ignored = 0;

	AS8(ending_state) += 2u;
	cycles(26);
	scroll_a_redraw(layer_camera, ignored, block_offset, column_offset, redraw_count);
}

/* Starts layer A: its scroll timer, row phase and follow modes cleared, and its first column
   (camera_layer_a_publish). 'layer_camera' layer A's camera (the original's A6). 'block_offset' the block offset the
   first column leaves (the original's D1). 'column_offset' the column offset of the tile column drawn (the
   original's D3). */
void camera_setup_layer_a_step(ram_ptr<struct camera> layer_camera, uint32_t &block_offset, uint32_t &column_offset)
{
	AS8(ending_state) += 2u;
	ending_scroll_timer = 0u;
	layer_a_row_phase = 0u;
	AT8(layer_a_follow_mode, 1) = 0u;
	AS8(layer_a_follow_mode) = 0u;
	cycles(78);
	camera_layer_a_publish(layer_camera, block_offset, column_offset);
}

/* A frame's wait in layer A's setup. */
void camera_setup_wait_layer_a(void)
{
	AS8(ending_state) += 2u;
	cycles(32);
}

/* Ends layer A's setup: its state on, its substate cleared. */
void camera_setup_next_state_layer_a(void)
{
	AT8(ending_state, 1) += 2u;
	AS8(ending_state) = 0u;
	cycles(48);
}

/* Layer A's frame: its follow in x and y, and the column it shows next (camera_layer_a_publish). 'camera' layer A's
   camera (the original's A6). 'block_offset' the jump offset, then the block offset the column leaves (the
   original's D1). 'column_offset' the column offset of the tile column drawn (the original's D3). 'kept_pointer' the
   pointer layer A's pan leaves (the original's A4). */
void camera_layer_a_frame(uint32_t camera, uint32_t &block_offset, uint32_t &sound_pan, uint32_t &column_offset, uint32_t &kept_pointer)
{
	cycles(18);
	camera_layer_a_dispatch_x();
	cycles(18);
	camera_layer_a_dispatch_y(block_offset, sound_pan, column_offset, kept_pointer);
	camera_layer_a_publish(pointer_to(camera), block_offset, column_offset);
}

/* Puts layer A's camera at stage_cam_x0/y0 for the layers (layer1_cam_x/y) and draws the tile column it has
   come to: where its x crosses a 0x20 boundary (ending_scroll_timer keeps the phase), by tile_column_setup and
   tile_column_last; on stage 0x0F, by screen_x and scroll2_shift (layer_a_column_phase), three columns' worth
   of rows from row 0x1A0 by tile_column_copy and tile_column_next. 'layer_camera' layer A's camera (the original's
   A6). 'block_offset' the column phase byte, then the block offset the copy leaves (the original's D1).
   'column_offset' the column offset of the tile column drawn, in its low word (the original's D3). */
void camera_layer_a_publish(ram_ptr<struct camera> layer_camera, uint32_t &block_offset, uint32_t &column_offset)
{
	const uint16_t column_low = (uint16_t)column_offset;
	uint32_t ignored = 0, ignored_3 = 0;

	layer1_cam_x = stage_cam_x0;
	layer1_cam_y = stage_cam_y0;
	const uint16_t stage = stage_number;
	cycles((stage == 0xFu) ? 66 : 68);
	if (stage != 0xFu)
	{
		set_low_byte(block_offset, ending_scroll_timer);
		const uint8_t crossed = ((uint8_t)stage_cam_x0 & 0x20u) ^ block_offset;
		cycles((crossed != 0u) ? 46 : 44);
		if (crossed != 0u)
		{
			cycles(16);
			return;
		}
		ending_scroll_timer ^= 0x20u;
		const uint8_t mode = (uint8_t)(layer_a_follow_mode >> 8u);
		uint32_t column = 0, row = 0;
		cycles(50);
		tile_column_setup(mode, layer_camera, column, row);
		cycles(18);
		const uint32_t target = tile_column_address90_c((uint16_t)column, (uint16_t)row);
		cycles(18);
		const uint32_t source = tile_column_rows30_e((uint16_t)column, (uint16_t)row, layer_camera);
		cycles(10);
		uint32_t last_column = 0;
		tile_column_last((uint8_t)row, target, source, layer_camera, ignored_3, block_offset, last_column);
		set_low_word(column_offset, last_column);
		return;
	}
	uint32_t column = (uint16_t)(screen_x + scroll2_shift - 0xC0u);
	set_low_byte(block_offset, layer_a_column_phase);
	const uint8_t crossed = (column & 0x20u) ^ block_offset;
	cycles((crossed != 0u) ? 70 : 68);
	if (crossed != 0u)
	{
		cycles(16);
		return;
	}
	layer_a_column_phase ^= 0x20u;
	const uint8_t mode = camera_follow_mode;
	cycles(50);
	tile_column_setup_regs(mode, column, ignored);
	const uint16_t row = 0x1A0u;
	cycles(26);
	uint32_t target = tile_column_address90_c((uint16_t)column, row);
	cycles(18);
	uint32_t source = tile_column_rows30_e((uint16_t)column, row, layer_camera);
	uint16_t rows_left = 3u;
	cycles(18);
	uint32_t rows = (uint16_t)(((~row & 0xE0u) >> 5) + 1u);
	cycles((int16_t)rows <= (int16_t)rows_left ? 54 : 52);
	if ((int16_t)rows_left < (int16_t)rows)
	{
		rows = rows_left;
		cycles(4);
	}
	for (;;)
	{
		const uint16_t before = rows_left;
		rows_left = (uint16_t)(before - rows);
		cycles((int16_t)rows < (int16_t)before ? 14 : 12);
		if ((int16_t)before <= (int16_t)rows)
			break;
		rows = (uint16_t)(rows - 1u);
		cycles(26);
		tile_column_copy(source, rows, target);
		cycles(18);
		source = tile_column_next(layer_camera, target);
		rows = 8u;
		cycles(18);
	}
	rows = (uint16_t)(rows + rows_left - 1u);
	cycles(22);
	block_offset = tile_column_copy(source, rows, target);
	set_low_word(column_offset, column_low);
}

/* Layer A's follow in x by layer_a_x_dispatch (camera_layer_a_dispatch_x_table), the main camera's follow mode
   kept in layer_a_follow_mode's second byte first: following the screen, an auto scroll, a plain auto scroll,
   or none. */
void camera_layer_a_dispatch_x(void)
{
	AT8(layer_a_follow_mode, 1) = camera_follow_mode;
	const uint16_t way = layer_a_x_dispatch;
	const uint16_t offset = camera_layer_a_dispatch_x_table[way / 2u];

	cycles(64);
	switch (way)
	{
	case LAYER_A_X_FOLLOW:
		camera_layer_a_step_x();
		return;
	case LAYER_A_X_AUTO:
		camera_layer_a_auto_scroll();
		return;
	case LAYER_A_X_AUTO_PLAIN:
		camera_layer_a_auto_scroll_plain();
		return;
	case LAYER_A_X_NONE:
		camera_layer_a_x_nop();
		return;
	default:
		invalid_jump(camera_layer_a_dispatch_x_table_ADDRESS + (int16_t)offset);
	}
}

/* Layer A follows the screen in x: stage_cam_x0 at screen_x with layer_a_scroll_accum's whole part, 0xC0
   less; how far it moved into unread_298a and its follow mode 0x0C (left) or 4. */
void camera_layer_a_step_x(void)
{
	const uint16_t was = stage_cam_x0;

	stage_cam_x0 = screen_x;
	stage_cam_x0 += (uint16_t)(layer_a_scroll_accum >> 16u) - 0xC0u;
	const uint16_t moved = (uint16_t)(stage_cam_x0 - was);
	AT8(layer_a_follow_mode, 1) = 0xCu;
	unread_298a = moved;
	cycles((int16_t)moved < 0 ? 122 : 120);
	if ((int16_t)moved >= 0)
	{
		AT8(layer_a_follow_mode, 1) = 4u;
		cycles(16);
	}
	cycles(16);
}

/* Layer A's auto scroll: stage_cam_x0 a quarter on each frame (its long with the fraction); in the first
   substate, at 0x200 the substate moves on and stage_cam_y0 goes to 0x100. Its follow mode 4. */
void camera_layer_a_auto_scroll(void)
{
	AT32(stage_cam_x0, -2) += 0x4000u;
	const uint8_t substate = (uint8_t)ending_state;
	cycles((substate != 0u) ? 54 : 52);
	if (substate == 0u)
	{
		const uint16_t x = stage_cam_x0;
		cycles((x < 0x200u) ? 26 : 24);
		if (x >= 0x200u)
		{
			AS8(ending_state) += 2u;
			stage_cam_y0 = 0x100u;
			cycles(32);
		}
	}
	AT8(layer_a_follow_mode, 1) = 4u;
	cycles(32);
}

/* Layer A's plain auto scroll: stage_cam_x0 a quarter on each frame, its follow mode 4. */
void camera_layer_a_auto_scroll_plain(void)
{
	AT32(stage_cam_x0, -2) += 0x4000u;
	AT8(layer_a_follow_mode, 1) = 4u;
	cycles(64);
}

/* Does nothing (an empty entry of camera_layer_a_dispatch_x). */
void camera_layer_a_x_nop(void)
{
	cycles(16);
}

/* Layer A's follow in y (not while the camera shakes) by layer_a_y_dispatch (camera_layer_a_dispatch_y_table),
   the main camera's follow mode in y kept in layer_a_follow_mode's low byte first: none, at the screen's y, by
   a part of the screen's step in y (a half, five fourths, nine eighths, seven eighths, five eighths, its word,
   a quarter), or a pan (camera_pan_dispatch). 'block_offset' the way's jump offset, then the step it returns (the
   original's D1). 'column_offset' the column offset of the tile column drawn (the original's D3). 'kept_pointer' the
   pointer the pan leaves (the original's A4). */
void camera_layer_a_dispatch_y(uint32_t &block_offset, uint32_t &sound_pan, uint32_t &column_offset, uint32_t &kept_pointer)
{
	const uint16_t shake = camera_shake_y;
	cycles((shake != 0u) ? 22 : 20);
	if (shake != 0u)
	{
		camera_layer_a_y_nop();
		return;
	}
	AS8(layer_a_follow_mode) = camera_follow_mode_y;
	const uint32_t way = layer_a_y_dispatch;
	set_low_word(block_offset, camera_layer_a_dispatch_y_table[way / 2u]);
	cycles(64);
	switch (way)
	{
	case LAYER_A_Y_SNAP:
		camera_snap_y();
		return;
	case LAYER_A_Y_NONE:
		camera_layer_a_y_nop();
		return;
	case LAYER_A_Y_HALF:
		camera_layer_a_accumulate_half();
		return;
	case LAYER_A_Y_FIVE_FOURTHS:
		block_offset = camera_layer_a_accumulate_five_fourths();
		return;
	case LAYER_A_Y_NINE_EIGHTHS:
		block_offset = camera_layer_a_accumulate_nine_eighths();
		return;
	case LAYER_A_Y_SEVEN_EIGHTHS:
		block_offset = camera_layer_a_accumulate_seven_eighths();
		return;
	case LAYER_A_Y_FIVE_EIGHTHS:
		block_offset = camera_layer_a_accumulate_five_eighths();
		return;
	case LAYER_A_Y_WORD:
		camera_layer_a_accumulate_word();
		return;
	case LAYER_A_Y_QUARTER:
		camera_layer_a_accumulate_quarter();
		return;
	case LAYER_A_Y_PAN:
		camera_pan_dispatch(block_offset, sound_pan, column_offset, kept_pointer);
		return;
	default:
		invalid_jump(camera_layer_a_dispatch_y_table_ADDRESS + (int16_t)block_offset);
	}
}

/* Puts layer A's camera at the screen's y. */
void camera_snap_y(void)
{
	stage_cam_y0 = screen_y;
	cycles(20);
	camera_layer_a_y_nop();
}

/* Does nothing (an empty entry of camera_layer_a_dispatch_y). */
void camera_layer_a_y_nop(void)
{
	cycles(16);
}

/* Moves layer A's camera in y (its long with the fraction) by half the screen's step. 'y_step' the screen's step
   in y (the original's D0). */
void camera_layer_a_accumulate_half(void)
{
	const uint32_t y_step = screen_y_step;
	AT32(stage_cam_y0, -2) += (int32_t)((y_step << 16) | (y_step >> 16)) >> 1;
	cycles(66);
}

/* Moves layer A's camera in y by five fourths of the screen's step; returns the step as a long's whole part.
   'y_step' the screen's step in y (the original's D0). */
uint32_t camera_layer_a_accumulate_five_fourths(void)
{
	uint32_t y_step = screen_y_step;
	y_step = (y_step << 16) | (y_step >> 16);
	const uint32_t step = y_step;
	AT32(stage_cam_y0, -2) += ((int32_t)y_step >> 2) + step;
	cycles(80);
	return step;
}

/* Moves layer A's camera in y by nine eighths of the screen's step; returns the step as a long's whole part.
   'y_step' the screen's step in y (the original's D0). */
uint32_t camera_layer_a_accumulate_nine_eighths(void)
{
	uint32_t y_step = screen_y_step;
	y_step = (y_step << 16) | (y_step >> 16);
	const uint32_t step = y_step;
	AT32(stage_cam_y0, -2) += ((int32_t)y_step >> 3) + step;
	cycles(82);
	return step;
}
