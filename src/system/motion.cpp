/**
 *    Name:        system/motion.cpp
 *    Description: the random numbers, an object's motion by its table, its velocity and friction, the
 *                 off-screen cull, the angle to a point and the division it uses
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Stores 'anim_record' at +0x1A of the record at 'record' (move.l a0,$1a(a6); rts). Nothing calls it. */
void record_slot1a_store_dead(uint32_t anim_record, uint32_t record)
{
	mem_write32(record + 0x1Au, anim_record);
	cycles(32);
}

/* The game's random byte: rng_state, a shift register over 16 bits, rotates right through X, which is
   bit 1 XOR bit 9 of it (the original computes it in the condition codes: andi #$EE,ccr clears X, and
   ori #$11,ccr sets it when the XOR is not zero). p_random its new low byte; p_zero whether that is 0;
   p_d1's low word the taps (bits 1 and 9) with their XOR in its low byte, as the original leaves D1. 'rng_taps' the
   taps (bits 1 and 9) with their XOR in the low byte (the original's D1). */
uint32_t rng(uint32_t &rng_taps, bool &p_zero)
{
	uint32_t p_random = 0;
	const uint16_t taps = rng_state & 0x202u;
	const uint8_t feedback = taps ^ (taps >> 8);
	const uint16_t tap_word = (uint16_t)((taps & ~0xFFu) | feedback);
	bool extend = false;
	cycles((feedback == 0u) ? 80 : 78);
	if (feedback != 0u)
	{
		extend = true;
		cycles(20);
	}
	rng_state = m68k_shift(M68K_ROXR, rng_state, 1u, extend, 16);
	const uint8_t random = (uint8_t)rng_state;
	p_random = random;
	cycles(48);
	rng_taps = (rng_taps & 0xFFFF0000u) | tap_word;
	p_zero = random == 0u;
	return p_random;
}

/* Moves the actor by its motion table's entry for its step index (player_offset_move). D0 and A0 as
   player_offset_move leaves them. 'entry_index' the step index; the y step times 0x100 out (the original's D0).
   'entry_ptr' the motion table, then the entry's y word (the original's A0). */
void object_motion(ram_ptr<struct actor> actor, uint32_t &entry_index, uint32_t &entry_ptr)
{
	entry_ptr = actor->motion_table_ptr;
	entry_index = actor->step_index;
	cycles(28);
	player_offset_move(address_of(actor), entry_index, entry_ptr);
}

/* Adds the signed x and y words of the table entry at A0 + 4 * D0's low byte, times 0x100, to the
   16.16 position of the actor at 'actor_address' (x at +6, y at +0xA in the 68000's view). D0 the y step
   times 0x100, A0 the entry's y word. 'entry_index' the entry's index in its low byte; the y step times 0x100 out
   (the original's D0). 'entry_ptr' the motion table, then the entry's y word (the original's A0). */
void player_offset_move(uint32_t actor_address, uint32_t &entry_index, uint32_t &entry_ptr)
{
	const uint8_t index = (uint8_t)entry_index;
	uint32_t entry = entry_ptr;

	entry += (int16_t)((int8_t)index * 2u * 2u);
	const uint32_t x = mem_read32(actor_address + 6u) + ((uint32_t)(int16_t)mem_read16(entry) << 8);
	mem_write16(actor_address + 8u, x);
	mem_write16(actor_address + 6u, x >> 16);
	entry += 2u;
	const uint32_t step_y = (uint32_t)(int16_t)mem_read16(entry) << 8;
	const uint32_t y = mem_read32(actor_address + 0xAu) + step_y;
	mem_write16(actor_address + 0xCu, y);
	mem_write16(actor_address + 0xAu, y >> 16);
	cycles(160);
	entry_index = step_y;
	entry_ptr = entry;
}

/* Takes the actor's acceleration from its velocity, then moves it by it (apply_velocity, whose result it
   returns). */
uint32_t apply_friction(ram_ptr<struct actor> actor)
{
	actor->vel_x -= actor->accel_x;
	actor->vel_y -= actor->accel_y;
	cycles(72);
	return apply_velocity(actor);
}

/* Adds the actor's velocity (x 0x100) to its 16.16 position. Returns the y velocity x 0x100 (D0). */
uint32_t apply_velocity(ram_ptr<struct actor> actor)
{
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)actor->pos_x << 16u) | actor->pos_x_frac) + ((uint32_t)actor->vel_x << 8);
	actor->pos_x = (uint16_t)(pos_x_long >> 16u);
	actor->pos_x_frac = (uint16_t)pos_x_long;
	const uint32_t step_y = (uint32_t)actor->vel_y << 8;
	const uint32_t pos_y_long = (((uint32_t)(uint16_t)actor->pos_y << 16u) | actor->pos_y_frac) + step_y;
	actor->pos_y = (uint16_t)(pos_y_long >> 16u);
	actor->pos_y_frac = (uint16_t)pos_y_long;
	cycles(144);
	return step_y;
}

/* Sets the object's state to 6 (its end) when it is out of the area around the screen: x - screen_x
   + 0x60 beyond 0x240, or y - screen_y + 0x60 beyond 0x1C0 (unsigned, so below the low edges too). */
void cull_offscreen(ram_ptr<struct object> object)
{
	const uint16_t x_in_area = (uint16_t)(object->pos_x - screen_x + 0x60u);
	cycles((x_in_area > 0x240u) ? 50 : 48);
	if (x_in_area <= 0x240u)
	{
		const uint16_t y_in_area = (uint16_t)(object->pos_y + 0x60u - screen_y);
		cycles((y_in_area > 0x1C0u) ? 50 : 48);
		if (y_in_area <= 0x1C0u)
		{
			cycles(16);
			return;
		}
	}
	object->state = 6u;
	cycles(32);
}

/* The angle (0x00-0xFF, in D6) from 'object' to the point ('target_x', D1's low word): a binary
   atan2. The signs of the two differences pick the octant (direction_to_angle_data for a diagonal or a
   straight line, motion_direction_to_angle_data else), and the smaller difference divided by the larger
   (divide_u32, to 5 bits) is added to or taken from the octant's angle. D1, D2 and D3 as the original
   leaves D1 (dy - dx where they were compared), D2 (|dx|) and D3 (|dy|, or the 5-bit ratio); p_count the
   divide's count. 'point_y' the point's y in its low word; dy - dx out (the original's D1). 'x_magnitude' the x
   difference's magnitude (the original's D2). 'y_magnitude' the y difference's magnitude, or the 5-bit ratio (the
   original's D3). 'angle_out' the angle (0x00-0xFF) (the original's D6). */
void direction_to_angle(uint16_t target_x, ram_ptr<struct object> object, uint32_t &point_y, uint32_t &x_magnitude, uint32_t &y_magnitude, uint32_t &count, uint32_t &angle_out)
{
	uint16_t y_diff = (uint16_t)point_y;
	bool zero = false, carry = false, extend = false;

	uint32_t dx = 0u;
	uint32_t angle = 0u;
	uint32_t dy = (uint16_t)y_diff;
	const uint16_t pos_y = object->pos_y;
	const uint16_t target_y = dy;
	carry = target_y < pos_y;
	extend = carry;
	dy = (uint16_t)(target_y - pos_y);
	cycles((target_y == pos_y) ? 38 : 36);
	if (target_y == pos_y)
	{
		/* Level: 0x80 rotated right through X (target to the left), so 0x40 or 0xC0. */
		angle = 0x80u;
		carry = target_x < (uint16_t)object->pos_x;
		extend = carry;
		angle = m68k_shift(M68K_ROXR, angle, 1u, extend, 8);
		cycles(28);
		cycles(16);
	}
	else
	{
		/* Bit 7 of the octant code: the target is above (dy borrowed). */
		const uint8_t above = m68k_shift(M68K_ROXR, angle, 1u, extend, 8);
		angle = above;
		cycles((int8_t)above >= 0 ? 18 : 16);
		if ((int8_t)above < 0)
		{
			dy = (uint16_t)(0u - dy);
			cycles(4);
		}
		dx = target_x;
		const uint16_t pos_x = object->pos_x;
		const uint16_t x = dx;
		carry = x < pos_x;
		extend = carry;
		dx = (uint16_t)(x - pos_x);
		cycles((x == pos_x) ? 26 : 24);
		if (x == pos_x)
			cycles(16);
		else
		{
			/* The next bit: the target is to the left (dx borrowed). */
			const uint8_t left = m68k_shift(M68K_ROXR, angle, 1u, extend, 8);
			angle = left;
			cycles((int8_t)left >= 0 ? 18 : 16);
			if ((int8_t)left < 0)
			{
				dx = (uint16_t)(0u - dx);
				cycles(4);
			}
			const uint16_t abs_dy = dy;
			const uint16_t difference = abs_dy - dx;
			carry = abs_dy < dx;
			extend = carry;
			zero = difference == 0u;
			y_diff = difference;
			cycles((abs_dy == dx) ? 18 : 16);
			if (abs_dy == dx)
			{
				/* A diagonal: the angle by the two sign bits. */
				angle = m68k_shift(M68K_ROL, angle, 2u, extend, 8);
				angle = direction_to_angle_data[angle];
				cycles(40);
			}
			else
			{
				/* The smaller over the larger, and which was larger as the octant code's next bit. */
				cycles((carry | zero) ? 10 : 8);
				if ((carry | zero) == 0u)
				{
					const uint32_t swapped = dx;
					dx = dy;
					dy = swapped;
					cycles(6);
				}
				angle = m68k_shift(M68K_ROXR, angle, 1u, extend, 8);
				dy = (dy << 16) | (dy >> 16);
				cycles(30);
				count = divide_u32(dx, dy);
				carry = (dy >> 27) & 1u;
				extend = carry;
				dy = dy << 5;
				dy = (dy << 16) | (dy >> 16);
				dy = dy & ~0xFFE0u;
				angle = m68k_shift(M68K_ROL, angle, 3u, extend, 8);
				const uint32_t octant = motion_direction_to_angle_data[angle];
				angle = octant & ~1u;
				cycles((octant & 1u) != 0u ? 78 : 76);
				if ((octant & 1u) != 0u)
				{
					angle = (uint8_t)(angle - dy);
					cycles(20);
				}
				else
				{
					angle = (uint8_t)(angle + dy);
					cycles(20);
				}
			}
		}
	}
	set_low_word(point_y, y_diff);
	x_magnitude = dx;
	y_magnitude = dy;
	angle_out = angle;
}

/* An unsigned 32-bit restoring division, 32 steps: D3 / 'divisor', the quotient left in D3 (the
   remainder, in the original's D0, is not handed back). p_count the loop's count as it ends (0xFFFF). 'dividend' the
   dividend in, the quotient out (the original's D3). */
uint32_t divide_u32(uint32_t divisor, uint32_t &dividend)
{
	uint32_t p_count = 0;
	uint32_t quotient = dividend;
	bool carry = false, extend = false;
	uint16_t remaining = 0;

	uint32_t remainder = 0u;
	uint32_t count = 0x1Fu;
	cycles(8);
	do
	{
		carry = quotient * 2u < quotient;
		extend = carry;
		quotient = quotient * 2u;
		remainder = remainder * 2u + extend;
		cycles((remainder < divisor) ? 32 : 30);
		if (divisor <= remainder)
		{
			remainder -= divisor;
			quotient++;
			cycles(16);
		}
		remaining = count - 1u;
		count = remaining;
		cycles((remaining != 0xFFFFu) ? 10 : 14);
	} while (remaining != 0xFFFFu);
	cycles(16);
	dividend = quotient;
	p_count = count;
	return p_count;
}
