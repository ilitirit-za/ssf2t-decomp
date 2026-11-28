/**
 *    Name:        objects/hud/round_end_obj_3b.cpp
 *    Description: the object of type 0x3B (the last of the "move family", class 0x08): the round end's bonus
 *                 lines, by variant: the time bonus (0), the vital bonus (2), the bonus total (4), the bonus
 *                 added over the slot's rounds (6); each counted into the total, and the winner's points
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Its init (state 0 of obj_move_family_dispatch's table at 0x04E9C0): moves on, clears its bonus, puts its
   line's text and places it by its variant; then its variant's init (the table at 0x04EA06) and installs
   the animation that init chose. 'result_word' word as the variant's init leaves it (the original's D1). 'digits' the
   count of digits drawn (the original's D2). 'third' the sound third word kept around the call (the original's D3).
   'kept_pointer' pointer kept around the sound request (the original's A4). */
void round_end_obj_3b::obj_move_family_init(uint32_t &result_word, uint32_t &digits, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t work = result_word;
	uint32_t anim_record = 0;

	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 2u;
	my.bonus_bcd = 0u;
	cycles(82);
	const uint32_t text_word = text_pick();
	uint32_t place_word = text_word;
	set_low_byte(place_word, object->variant);
	const uint16_t place = (uint16_t)(place_word * 2u);
	object->pos_x = obj_move_family_init_data[place / 2u];
	object->pos_y = round_end_obj_3b_obj_move_family_init_pos_y[place / 2u];
	const uint8_t variant = object->variant;
	set_low_word(work, round_end_obj_3b_obj_move_family_init_table[(int16_t)(int8_t)variant / 2]);
	cycles(112);
	switch (variant)
	{
	case TIME_BONUS:
		anim_record = time_bonus_init(work, digits);
		break;
	case VITAL_BONUS:
		anim_record = vital_bonus_init(work, digits, third, kept_pointer);
		break;
	case BONUS_TOTAL:
		anim_record = bonus_total_init();
		break;
	case BONUS_ADD:
		bonus_add_init(work, digits, third, anim_record);
		break;
	case SLOT_ROUND:
		anim_record = obj_move_family_init_free(work);
		break;
	default:
		invalid_jump(round_end_obj_3b_obj_move_family_init_table_ADDRESS + (int16_t)work);
	}
	cycles(10);
	anim::install_resolved(rom_pointer(anim_record), object);
	result_word = work;
}

/* The time bonus: the clock's seconds left (round_timer, BCD) in its bonus's high byte, drawn in three or
   four digits; its part of the bonus marked. Hands back its animation. 'work' the digits' work word as digit_tiles_put
   leaves it (the original's D1). 'digits' the count of digits drawn (the original's D2). 'anim_record' the animation
   record it picks (the original's A0). */
uint32_t round_end_obj_3b::time_bonus_init(uint32_t &work, uint32_t &digits)
{
	const uint8_t seconds = round_timer;
	my.bonus_bcd = (my.bonus_bcd & 0xFFu) | ((seconds & 0xFFu) << 8u);
	cycles((seconds == 0u) ? 30 : 32);
	if (seconds != 0u)
	{
		const uint16_t seconds_now = round_timer;
		digits = 4u;
		cycles((seconds_now & 0xF0u) != 0u ? 42 : 40);
		if ((seconds_now & 0xF0u) == 0u)
		{
			digits = 3u;
			cycles(4);
		}
		move_family_sprite_0 = digits;
		move_family_attr_0 = 0x8100u;
		cycles(58);
		digit_tiles_put(seconds_now, 0xFFFF223Au, work, digits);
	}
	round_bonus_parts |= 1u;
	const uint32_t anim_record = round_end_obj_3b_time_bonus_init_data_2_ADDRESS;
	cycles(44);
	return anim_record;
}

/* The vital bonus: from the winner's life left (in BCD), or with its life full (0x90) the call 0xB1 and
   the bonus by the loser (0x300 for a human or over the network link, else its character's, 0x800 for
   Akuma); drawn in three to five digits. Its part of the bonus marked; hands back its animation. 'sound_id' life in BCD, the
   sound id kept around the call, then the digits' work word (the original's D1). 'digits' the count of digits drawn
   (the original's D2). 'third' the sound third word kept around the call (the original's D3). 'anim_record' the
   animation record it picks (the original's A0). 'kept_pointer' pointer kept around the sound request (the
   original's A4). */
uint32_t round_end_obj_3b::vital_bonus_init(uint32_t &sound_id, uint32_t &digits, uint32_t &third, uint32_t &kept_pointer)
{
	ram_ptr<struct player> winner = pointer_to(0xFFFF844Eu);    /* (player 1) */
	const uint8_t winner_index = round_winner_index;
	cycles((winner_index == 0u) ? 30 : 28);
	if (winner_index != 0u)
	{
		winner = pointer_to(0xFFFF884Eu);    /* (player 2) */
		cycles(8);
	}
	cycles((winner->life == 0u) ? 22 : 24);
	if (winner->life != 0u)
	{
		uint16_t bonus_bcd = 0;

		cycles((winner->life < 0x90u) ? 26 : 24);
		if (winner->life < 0x90u)
		{
			const uint16_t life = winner->life;
			cycles(30);
			sound_id = binary_to_bcd(life);
			bonus_bcd = (uint16_t)bcd_digits;
			cycles(16);
		}
		else
		{
			uint32_t ignored = 0, ignored_2 = 0;

			cycles(18);
			sound_req_save(sound_id, digits, third, 0u, kept_pointer);
			set_low_word(third, 0xC10u);
			cycles(50);
			sound_req_post(0xB1u, 0x71020u, third, kept_pointer);
			cycles(18);
			sound_request_restore(sound_id, ignored, third, ignored_2, kept_pointer);
			const ram_ptr<struct player> loser = pointer_to((int16_t)winner->opponent);
			const uint8_t link = net_link_active;
			cycles((link != 0u) ? 34 : 32);
			if (link != 0u)
			{
				bonus_bcd = 0x300u;
				cycles(18);
			}
			else
			{
				cycles((loser->human_controlled == 0u) ? 22 : 20);
				if (loser->human_controlled == 0u)
				{
					bonus_bcd = round_end_obj_3b_vital_bonus_init_bonus_bcd[(int16_t)((int8_t)loser->character * 2u) / 2];
					cycles((loser->char_akuma == 0u) ? 56 : 54);
					if (loser->char_akuma != 0u)
					{
						bonus_bcd = 0x800u;
						cycles(8);
					}
					cycles(10);
				}
				else
				{
					bonus_bcd = 0x300u;
					cycles(18);
				}
			}
		}
		my.bonus_bcd = bonus_bcd;
		digits = 3u;
		cycles(bonus_bcd < 0x10u ? 34 : 36);
		if (bonus_bcd >= 0x10u)
		{
			digits = 4u;
			cycles(bonus_bcd < 0x100u ? 22 : 20);
			if (bonus_bcd >= 0x100u)
			{
				digits = 5u;
				cycles(4);
			}
		}
		move_family_sprite_2 = digits;
		move_family_attr_2 = 0x8100u;
		cycles(58);
		digit_tiles_put(bonus_bcd, 0xFFFF224Eu, sound_id, digits);
	}
	round_bonus_parts |= 2u;
	const uint32_t anim_record = round_end_obj_3b_vital_bonus_init_data_2_ADDRESS;
	cycles(44);
	return anim_record;
}

/* The bonus total: its bonus the round's total. Hands back its animation. */
uint32_t round_end_obj_3b::bonus_total_init(void)
{
	my.bonus_bcd = round_bonus_bcd;
	cycles(44);
	return round_end_obj_3b_bonus_total_anim_record_ADDRESS;
}

/* Adds the BCD word 'addend' into the BCD word 'sum' a byte at a time, the low byte first and its carry
   into the high (the original's two ABCDs, the extend cleared before them). */
void round_end_obj_3b::bcd_add(uint16_t &sum, uint16_t addend)
{
	const uint32_t carry = m68k_abcd_cy((uint8_t)sum, (uint8_t)addend, 0u);
	sum = (sum & 0xFF00u) | (m68k_abcd((uint8_t)sum, (uint8_t)addend, 0u) & 0xFFu);
	sum = (sum & 0xFFu) | ((m68k_abcd((uint8_t)(sum >> 8u), (uint8_t)(addend >> 8u), carry) & 0xFFu) << 8u);
}

/* The bonus added over the slot's rounds: without a slot round, frees itself ('anim_record' what that hands back);
   else its bonus the round's total times the slot's rounds and one (the total before the last addition
   kept in bonus_total's low word), drawn in three to six digits, and added to the winner's score. 'anim_record' its
   animation; p_count the count digit_tiles_put leaves. 'digits_out' the count of digits drawn, as the score's
   addition leaves it (the original's D2). 'kept_third' third word as the score's addition leaves its low word (the
   original's D3). 'anim_record' the animation record it picks (the original's A0). */
void round_end_obj_3b::bonus_add_init(uint32_t &p_count, uint32_t &digits_out, uint32_t &kept_third, uint32_t &anim_record)
{
	uint32_t digits = digits_out;
	uint32_t third = kept_third;

	my.bonus_bcd = round_bonus_bcd;
	my.round_bonus = round_bonus_bcd;
	const uint8_t slot_rounds = slot_round_8;
	uint32_t count = slot_rounds;
	cycles((slot_rounds == 0u) ? 66 : 68);
	if (slot_rounds == 0u)
		anim_record = obj_move_family_free();
	else
	{
		count = (uint16_t)(count - 1u);
		my.bonus_total &= 0xFFFFu;
		cycles(20);
		uint16_t rounds_left = 0;
		do
		{
			set_low_word(my.bonus_total, my.bonus_bcd);
			bcd_add(my.bonus_bcd, my.round_bonus);
			rounds_left = (uint16_t)(count - 1u);
			count = rounds_left;
			cycles((rounds_left != 0xFFFFu) ? 102 : 106);
		} while (rounds_left != 0xFFFFu);
		const uint16_t bonus_bcd = my.bonus_bcd;
		digits = 3u;
		cycles((bonus_bcd < 0x10u) ? 34 : 36);
		if (bonus_bcd >= 0x10u)
		{
			digits = 4u;
			cycles((bonus_bcd < 0x100u) ? 22 : 20);
			if (bonus_bcd >= 0x100u)
			{
				digits = 5u;
				cycles((bonus_bcd < 0x1000u) ? 22 : 20);
				if (bonus_bcd >= 0x1000u)
				{
					digits = 6u;
					cycles(4);
				}
			}
		}
		move_family_sprite_6 = digits;
		move_family_attr_6 = 0x8100u;
		cycles(58);
		digit_tiles_put(bonus_bcd, 0xFFFF2278u, count, digits);
		my.bonus_total = my.bonus_total << 8;
		const uint8_t winner_index = round_winner_index;
		cycles(92);
		/* (the address past bonus_total, where the score's addition reads it backwards) */
		score_add_bonus(winner_index, address_of(object) + 0x84u, (ram_ptr<struct task>)object, count, digits, third);
		anim_record = round_end_obj_3b_bonus_add_init_data_2_ADDRESS;
		cycles(24);
	}
	p_count = count;
	digits_out = digits;
	set_low_word(kept_third, third);
}

/* While the digit of its count (my.round_bonus) at 'shift' is not 0, takes 'step' off it and spawns the
   task 'task_entry' (a share of the winner's points) for the winner; 'done_wait' and 'more_wait' the test's
   time. 'winner_index' the winner's index once it spawned one. The original has this six times. 'winner_index' the round
   winner's index (the original's D1). 'task_offset' the task table offset task_spawn_when_free leaves (the
   original's D2). 'kept_entry' the task entry task_spawn_when_free leaves (the original's D3). */
void round_end_obj_3b::points_spawn(uint32_t shift, uint16_t step, uint16_t task_entry, uint32_t done_wait, uint32_t more_wait, uint32_t &winner_index, uint32_t &task_offset, uint32_t &kept_entry)
{
	for (;;)
	{
		const uint16_t digit = (my.round_bonus >> shift) & 0xFu;
		cycles((digit == 0u) ? done_wait : more_wait);
		if (digit == 0u)
			return;
		my.round_bonus -= step;
		winner_index = round_winner_index;
		cycles(62);
		task_spawn_when_free(task_entry, (uint16_t)winner_index, task_offset, kept_entry);
		cycles(10);
	}
}

/* Counts the time bonus once the bonus count has started: adds it (its bonus's high byte) to the round's
   total and spawns the winner's points for its tens and its ones; with none left, its part of the bonus
   is done. 'winner_index' the round winner's index (the original's D1). 'task_offset' the task table offset
   task_spawn_when_free leaves (the original's D2). 'kept_entry' the task entry task_spawn_when_free leaves (the
   original's D3). */
void round_end_obj_3b::time_bonus_count(uint32_t &winner_index, uint32_t &task_offset, uint32_t &kept_entry)
{
	const uint8_t started = round_bonus_started;
	cycles((started == 0u) ? 22 : 20);
	if (started != 0u)
	{
		const uint8_t seconds = (uint8_t)(my.bonus_bcd >> 8u);
		cycles((seconds == 0u) ? 22 : 20);
		if (seconds == 0u)
		{
			round_bonus_parts &= ~1u;
			cycles(20);
			cycles(16);
			return;
		}
		my.round_bonus = 0u;
		set_low_byte(my.round_bonus, (uint8_t)(my.bonus_bcd >> 8u));
		bcd_add(round_bonus_bcd, my.round_bonus);
		my.bonus_bcd &= 0xFFu;
		cycles(124);
		points_spawn(4u, 0x10u, 0x2008u, 40, 38, winner_index, task_offset, kept_entry);
		points_spawn(0u, 1u, 0x2002u, 34, 32, winner_index, task_offset, kept_entry);
	}
	cycles(16);
}

/* Counts the vital bonus once the bonus count has started: adds it to the round's total and spawns the
   winner's points for each of its four digits; with none, its part of the bonus is done. 'winner_index' the round
   winner's index (the original's D1). 'task_offset' the task table offset task_spawn_when_free leaves (the
   original's D2). 'kept_entry' the task entry task_spawn_when_free leaves (the original's D3). */
void round_end_obj_3b::vital_bonus_count(uint32_t &winner_index, uint32_t &task_offset, uint32_t &kept_entry)
{
	const uint8_t started = round_bonus_started;
	cycles((started == 0u) ? 22 : 24);
	if (started != 0u)
	{
		cycles((my.bonus_bcd == 0u) ? 22 : 24);
		if (my.bonus_bcd == 0u)
		{
			round_bonus_parts &= ~2u;
			cycles(20);
		}
		else
		{
			my.round_bonus = 0u;
			my.round_bonus = my.bonus_bcd;
			bcd_add(round_bonus_bcd, my.round_bonus);
			my.bonus_bcd = 0u;
			cycles(124);
			points_spawn(12u, 0x1000u, 0x2018u, 62, 60, winner_index, task_offset, kept_entry);
			points_spawn(8u, 0x100u, 0x2012u, 56, 54, winner_index, task_offset, kept_entry);
			points_spawn(4u, 0x10u, 0x2008u, 48, 46, winner_index, task_offset, kept_entry);
			points_spawn(0u, 1u, 0x2002u, 34, 32, winner_index, task_offset, kept_entry);
		}
	}
	cycles(16);
}

/* Shows the bonus total: starts the bonus count; while there is a total, draws it in three to five digits
   and, every fourth frame it changed, keeps it and requests the tick (sound 0x44, the registers kept
   around it); installs its animation. 'digits' the count of digits drawn (the original's D2). 'kept_pointer' pointer
   kept around the sound request (the original's A4). */
void round_end_obj_3b::bonus_total_show(uint32_t &sound_id, uint32_t &digits, uint32_t &third, uint32_t &kept_pointer)
{
	round_bonus_started = 1u;
	const uint16_t total = round_bonus_bcd;
	cycles((total == 0u) ? 38 : 36);
	if (total != 0u)
	{
		digits = 3u;
		cycles((total < 0x10u) ? 22 : 24);
		if (total >= 0x10u)
		{
			digits = 4u;
			cycles((total < 0x100u) ? 22 : 20);
			if (total >= 0x100u)
			{
				digits = 5u;
				cycles(4);
			}
		}
		move_family_sprite_4 = digits;
		move_family_attr_4 = 0x8100u;
		cycles(54);
		digit_tiles_put(total, 0xFFFF2262u, sound_id, digits);
		const uint8_t phase = frame_number & 3u;
		cycles((phase != 0u) ? 30 : 28);
		if (phase == 0u)
		{
			const uint16_t total_now = round_bonus_bcd;
			cycles((total_now == my.bonus_bcd) ? 34 : 32);
			if (total_now != my.bonus_bcd)
			{
				uint32_t ignored = 0;

				my.bonus_bcd = total_now;
				cycles(30);
				sound_req_save(sound_id, digits, third, 0u, kept_pointer);
				cycles(54);
				sound_req_post(0x44u, 0x1000u, 0u, kept_pointer);
				cycles(18);
				sound_request_restore(sound_id, digits, third, ignored, kept_pointer);
			}
		}
	}
	cycles(18);
	anim::install_resolved(rom_pointer(round_end_obj_3b_bonus_total_anim_record_ADDRESS), object);
}

/* Puts its line's text for its variant (five long words, variant 6 a word more, from the table at
   0x04EE0E to where the table at 0x04EE16 says); variant 8 none. Hands back the variant, doubled when it
   put a text (the original's D0). */
uint32_t round_end_obj_3b::text_pick(void)
{
	uint32_t variant_index = object->variant;
	cycles((variant_index == 8u) ? 34 : 32);
	if (variant_index == 8u)
	{
		cycles(16);
		return variant_index;
	}
	uint32_t source = round_end_obj_3b_text_pick_data_ADDRESS + (int16_t)round_end_obj_3b_text_pick_data[variant_index / 2u];
	variant_index = (uint16_t)(variant_index * 2u);
	uint32_t dest = PROGRAM32(round_end_obj_3b_text_pick_data_2_ADDRESS + variant_index);
	uint16_t count = 4u;
	cycles(52);
	do
	{
		mem_write32(dest, DATA32(source));
		count--;
		source += 4u;
		dest += 4u;
		cycles((count != 0xFFFFu) ? 30 : 34);
	} while (count != 0xFFFFu);
	cycles((object->variant != 6u) ? 26 : 24);
	if (object->variant == 6u)
	{
		mem_write16(dest, DATA16(source));
		cycles(12);
	}
	cycles(16);
	return variant_index;
}
