/**
 *    Name:        players/hit_reactions.cpp
 *    Description: a strike's hit: the attack box against the vulnerability boxes, the projectiles' hits and
 *                 pushes, the damage, the combo count and its sound, the reaction the struck player is given,
 *                 and the hit's effects; and the scenery's flash spawn and the winner's pick its quotes use
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The struck player is `player` (A2 in the original), the attacker `player_2` or an address `attacker`
 *    (A6: a player or a projectile, read through struct actor where the field is in the common header). A
 *    hit the struck player blocks sets its hit_landed (as its uses read): a blocked hit is given reaction 6
 *    or 8 (by the struck player's frame's stance), adds no stun and requests no spawn.
 */
#include "game.h"

/* The players' records as the original's registers hold their addresses. */
constexpr uint32_t PLAYER_1_RECORD = 0xFFFF844Eu;
constexpr uint32_t PLAYER_2_RECORD = 0xFFFF884Eu;

/* Spawns the scenery's flash (an object of kind 0x31, variant 0). */
ram_ptr<struct object> spawn_scenery_flash(ram_ptr<struct object> object)
{
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_SCENERY_PART_31;
		object->variant = 0u;
		cycles(48);
	}
	cycles(16);
	return object;
}

/* Picks the winning player (player 2 where saved_stage_index_p2 is set, else player 1) and sets the object's
   timer from 0x0BE43C by the winner's continue counter. */
ram_ptr<struct player> winner_quote_pick(ram_ptr<struct object> object)
{
	ram_ptr<struct player> player = pointer_to(PLAYER_1_RECORD);
	const uint8_t player_2_won = saved_stage_index_p2;
	cycles((player_2_won == 0u) ? 30 : 28);
	if (player_2_won != 0u)
	{
		player = pointer_to(PLAYER_2_RECORD);
		cycles(8);
	}
	object->timer = winner_quote_pick_timer[(int16_t)player->continue_counter];
	cycles(50);
	return player;
}

/* Whether a player's strikes are checked this frame: a human's every frame, the computer's on the frames
   whose service counter is 0. */
static bool strikes_checked_this_frame(uint8_t human)
{
	cycles((human != 0u) ? 38 : 36);
	if (human != 0u)
		return true;
	const uint8_t service = frame_service_counter;
	cycles((service != 0u) ? 22 : 20);
	return service == 0u;
}

/* The frame's strike pass: fills scroll 1's fixed column, and unless a throw holds, counts down both players'
   strike block timers and, with both players active, checks player 1's attack against player 2, then
   player 2's against player 1 and the projectiles. 'work' scratch word threaded through the strike checks (the
   original's D1). 'record' box record / effect object pointer threaded through the strike checks (the original's
   A4). */
void strike_pass(uint32_t &work, uint32_t &count, uint32_t &depth_y, uint32_t &overlapped, uint32_t &record)
{
	cycles(22);
	scroll1_column_fill_fixed(work, count);
	const uint8_t held = throw_hold_mask;
	cycles((held != 0u) ? 22 : 20);
	if (held == 0u)
	{
		const uint8_t timer_1 = players[0]->strike_block_timer;
		cycles((timer_1 == 0u) ? 22 : 20);
		if (timer_1 != 0u)
		{
			players[0]->strike_block_timer--;
			cycles(16);
		}
		const uint8_t timer_2 = players[1]->strike_block_timer;
		cycles((timer_2 == 0u) ? 22 : 20);
		if (timer_2 != 0u)
		{
			players[1]->strike_block_timer--;
			cycles(16);
		}
		const uint8_t both_active = players[0]->obj_status & players[1]->obj_status;
		cycles((both_active == 0u) ? 34 : 32);
		if (both_active != 0u)
		{
			if (strikes_checked_this_frame(players[0]->human_controlled))
			{
				cycles(18);
				player_methods(pointer_to(PLAYER_2_RECORD)).strike_check(pointer_to(PLAYER_1_RECORD), work, count, depth_y, overlapped, record);
			}
			if (strikes_checked_this_frame(players[1]->human_controlled))
			{
				cycles(18);
				player_methods(pointer_to(PLAYER_1_RECORD)).strike_check(pointer_to(PLAYER_2_RECORD), work, count, depth_y, overlapped, record);
				cycles(18);
				projectile_strike_pass(work, count, depth_y, overlapped, record);
			}
		}
	}
	cycles(16);
}

/* Checks player_2's attack box against this player and, where it hits, runs the hit: nothing while this
   player is strike blocked or in a throw, for the same hit id as the last (which a frame without an attack
   box clears), for a multi-hit attack (0x2C, 0x16, 0x1A) inside its re-hit delay, past the juggle limit
   (hit_repeat_gate) or without a vulnerability box hit. A hit sets the re-hit delay, the hit freeze, the
   facing, the damage (unless the flags spare it), the reaction, the meter, the combo and the effects, and
   requests the hit's spawn (the KO's at a life below 0) unless it was blocked or the final round is reached. 'work'
   box list offset, reaction offset, then opponent index for the spawn request (the original's D1). 'depth_x' overlap
   depth x, then damage variance index and spawn cursor (the original's D2). 'hit_id' hit id of the box, handed on as
   the overlap flag (the original's D4). 'record' vulnerability box record, then the spawned effect object (the
   original's A4). */
void player_methods::strike_check(ram_ptr<struct player> player_2, uint32_t &work, uint32_t &depth_x, uint32_t &depth_y, uint32_t &hit_id, uint32_t &record)
{
	bool zero = false;
	rom_ptr<struct hitbox> hitbox;

	cycles(18);
	get_box(address_of(player_2), work, hitbox.address, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		player->hit_id_last = 0u;
		cycles(32);
		return;
	}
	const auto busy = [](uint8_t flag) {
		cycles((flag != 0u) ? 22 : 20);
		if (flag != 0u)
			cycles(16);
		return flag != 0u;
	};
	if (busy(player->strike_block_timer) || busy(player->throw_state_b) || busy(player->throw_state_c))
		return;
	/* the hit id: hval2, or hval where hval2 is negative */
	const uint8_t hval2 = hitbox->hval2;
	set_low_byte(hit_id, hval2);
	cycles((int8_t)hval2 >= 0 ? 22 : 20);
	if ((int8_t)hval2 < 0)
	{
		set_low_byte(hit_id, (uint8_t)hitbox->hval);
		cycles(12);
	}
	const uint8_t hit_id_last = player->hit_id_last;
	cycles((uint8_t)hit_id == hit_id_last ? 22 : 20);
	if ((uint8_t)hit_id == hit_id_last)
	{
		cycles(16);
		return;
	}
	const uint8_t attack_type = hitbox->attack_type;
	cycles((attack_type == 0x2Cu) ? 26 : 24);
	bool multi_hit = attack_type == 0x2Cu;
	if (!multi_hit)
	{
		cycles((attack_type == 0x16u) ? 26 : 24);
		multi_hit = attack_type == 0x16u;
		if (!multi_hit)
		{
			cycles((attack_type != 0x1Au) ? 26 : 24);
			multi_hit = attack_type == 0x1Au;
		}
	}
	if (multi_hit)
	{
		const uint8_t rehit_delay = player->rehit_delay;
		cycles((rehit_delay != 0u) ? 22 : 20);
		if (rehit_delay != 0u)
		{
			cycles(16);
			return;
		}
	}
	cycles(18);
	zero = hit_repeat_gate(hitbox);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	cycles(18);
	pick_vulnerability_box(hitbox, (ram_ptr<struct object> )player_2, work, depth_x, depth_y, hit_id, record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return;
	}
	cycles((attack_type != 0x2Cu) ? 26 : 24);
	if (attack_type == 0x2Cu)
	{
		player->rehit_delay = 0xAu;
		cycles(26);
	}
	else
	{
		cycles((attack_type == 0x16u) ? 26 : 24);
		if (attack_type == 0x16u)
		{
			player->rehit_delay = 0x12u;
			cycles(16);
		}
		else
		{
			cycles((attack_type != 0x1Au) ? 26 : 24);
			if (attack_type == 0x1Au)
			{
				player->rehit_delay = 0x12u;
				cycles(16);
			}
		}
	}
	const uint8_t human = player->human_controlled;
	cycles((human != 0u) ? 22 : 20);
	if (human == 0u)
	{
		cpu_hits_landed++;
		cycles(16);
	}
	/* the hit id again, written twice where hval2 is negative */
	player->hit_id_last = hval2;
	cycles((int8_t)hval2 >= 0 ? 30 : 28);
	if ((int8_t)hval2 < 0)
	{
		player->hit_id_last = hitbox->hval;
		cycles(20);
	}
	player->hit_strength_pending = hitbox->award_index;
	player->dizzy_shake = 0u;
	cycles(54);
	hit_freeze_set_both(address_of(player_2));
	cycles(18);
	hit_facing_by_box_kind(hitbox, player_2);
	cycles(18);
	uint32_t defence = 0, damage = 0;
	const uint32_t box_found = strike_damage_base(hitbox, address_of(player_2), depth_x, defence, damage);
	cycles(18);
	hit_flags_take(box_found, player, hitbox, address_of(player_2), work, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		bool extend = false;
		cycles(18);
		depth_x = strike_damage_variance((uint16_t)defence, hitbox, address_of(player_2), damage, extend);
		cycles(18);
		strike_damage_low_life(work, damage, extend);
		const uint8_t taken = hit_spawn_taken;
		cycles((taken == 0u) ? 22 : 20);
		if (taken != 0u)
		{
			/* a quarter of the damage, at least 1 */
			const uint16_t quarter = (uint16_t)damage >> 2;
			extend = ((uint16_t)damage >> 1) & 1u;
			damage = quarter;
			cycles((quarter != 0u) ? 20 : 18);
			if (quarter == 0u)
			{
				damage = 1u;
				cycles(4);
			}
		}
		const uint8_t flags = hit_spawn_flags;
		cycles((flags == 0u) ? 22 : 20);
		if (flags != 0u)
		{
			cycles(18);
			damage = damage_shift_by_spawn_flags(damage, extend);
		}
		const uint16_t life = player->life - damage;
		player->life = life;
		cycles((int16_t)life >= 0 ? 26 : 24);
		if ((int16_t)life < 0)
		{
			player->life = 0xFFFFu;
			const uint8_t pad = hitbox->pad;
			cycles((int8_t)pad >= 0 ? 38 : 36);
			if ((int8_t)pad < 0)
			{
				unread_8df2 = player_2->index;
				unread_8df2++;
				cycles(36);
			}
			cycles(18);
			record = address_of(spawn_hit_ko_effect(pointer_to(record)));
			const uint8_t no_damage = linked_no_damage;
			cycles((no_damage != 0u) ? 22 : 20);
			if (no_damage == 0u)
			{
				hit_spawn_taken = 0u;
				hit_spawn_flags = 0u;
				player->hit_landed = 0u;
				cycles(48);
			}
		}
	}
	player->stun_attack_id_pending = hitbox->dizzy_index;
	player->knockback_dir_flag_pending = 0u;
	cycles(54);
	ai(player_2).retry_flag_on_hit();
	cycles(18);
	work = hit_reaction_from_box(work, player, hitbox, address_of(player_2));
	cycles(18);
	super_meter_award_on_hit(hitbox, player_2);
	cycles(18);
	hit_combo_bookkeeping(hitbox, work, depth_x, depth_y, record);
	cycles(18);
	record = address_of(spawn_hit_effect(hitbox, pointer_to(record), address_of(player_2)));
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t final_round = final_round_reached;
	cycles((final_round != 0u) ? 22 : 24);
	if (final_round != 0u)
	{
		cycles(16);
		return;
	}
	work = player_2->index;
	uint16_t request = hit_spawn_req;
	const uint16_t life = player->life;
	cycles((int16_t)life >= 0 ? 50 : 48);
	if ((int16_t)life < 0)
	{
		request = hit_spawn_req_ko;
		cycles(12);
	}
	cycles(10);
	spawn_request_post(request, (uint16_t)work, depth_x, record);
}

/* Awards player_2 (the attacker) super meter for a landed or blocked hit: by its character's row of
   0x0E7896 (the blocked amounts 8 bytes on) and the hit's award index. None for Akuma, for a projectile's
   box (pad's sign) or for a human playing an old character. */
void player_methods::super_meter_award_on_hit(rom_ptr<struct hitbox> hitbox, ram_ptr<struct player> player_2)
{
	const uint8_t akuma = player_2->char_akuma;
	cycles((akuma != 0u) ? 22 : 20);
	if (akuma != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t human = player_2->human_controlled;
	cycles((human == 0u) ? 22 : 20);
	if (human != 0u)
	{
		const uint8_t old = player_2->char_old;
		cycles((old != 0u) ? 22 : 20);
		if (old != 0u)
		{
			cycles(16);
			return;
		}
	}
	const uint8_t pad = hitbox->pad;
	cycles((int8_t)pad < 0 ? 22 : 20);
	if ((int8_t)pad < 0)
	{
		cycles(16);
		return;
	}
	uint32_t amounts = 0xE7896u + (uint16_t)((uint32_t)player_2->character << 4);
	const uint8_t blocked = player->hit_landed;
	cycles((blocked == 0u) ? 76 : 74);
	if (blocked != 0u)
	{
		amounts += 8u;
		cycles(8);
	}
	const uint8_t meter_amount = (uint8_t)DATA16(amounts + (uint16_t)((hitbox->award_index & 3u) * 2u));
	cycles(52);
	player_methods(player_2).super_meter_add(meter_amount);
}

/* The juggle limiter: hands back true (the hit is refused) for a player already in a juggle reaction (0x48,
   0x3E, 0x44) struck by an attack of a juggle type past its limit (3 hits for 0x3E and 0x4A, 5 for 0x44,
   0x48, 0x42 and 0x46) or by any other attack; false for a player not juggled. */
bool player_methods::hit_repeat_gate(rom_ptr<struct hitbox> hitbox)
{
	const uint8_t state = player->state;
	cycles((state != PLAYER_HIT) ? 26 : 24);
	if (state != PLAYER_HIT)
	{
		cycles(20);
		return false;
	}
	/* the original reads the reaction again for each test; nothing writes it between them */
	const uint8_t reaction = player->hit_reaction;
	cycles((reaction == 0x48u) ? 26 : 24);
	if (reaction != 0x48u)
	{
		cycles((reaction == 0x3Eu) ? 26 : 24);
		if (reaction != 0x3Eu)
		{
			cycles((reaction != 0x44u) ? 26 : 24);
			if (reaction != 0x44u)
			{
				cycles(20);
				return false;
			}
		}
	}
	static const struct
	{
		uint8_t attack_type, max_hits;
	} juggle_limits[] = { { 0x3Eu, 3u }, { 0x44u, 5u }, { 0x48u, 5u }, { 0x42u, 5u }, { 0x46u, 5u }, { 0x4Au, 3u } };
	const uint8_t attack_type = hitbox->attack_type;
	for (const auto &limit : juggle_limits)
	{
		cycles((attack_type == limit.attack_type) ? 26 : 24);
		if (attack_type == limit.attack_type)
		{
			const bool past_limit = player->juggle_count >= limit.max_hits;
			cycles(past_limit ? 26 : 24);
			cycles(20);
			return past_limit;
		}
	}
	cycles(20);
	return true;
}

/* Shifts the damage right by hit_spawn_flags (its low 6 bits), leaving at least 1. */
uint32_t damage_shift_by_spawn_flags(uint32_t damage, bool extend)
{
	const uint8_t shift = hit_spawn_flags;
	cycles((shift & 0x3Fu) << 1);
	const uint16_t shifted = m68k_shift(M68K_LSR, (uint16_t)damage, shift & 0x3Fu, extend, 16);
	set_low_word(damage, shifted);
	cycles((shifted != 0u) ? 28 : 26);
	if (shifted == 0u)
	{
		damage = 1u;
		cycles(4);
	}
	cycles(16);
	return damage;
}

/* Sets the struck player's hit_attacker_facing by the box's kind (the low nibble of its byte 0x0D, the table
   at 0x0BE7B2): 0 the attacker's facing, 1 the side the attacker is on, 2 the attacker's facing reversed,
   3 the attacker's latched facing. */
void player_methods::hit_facing_by_box_kind(rom_ptr<struct hitbox> hitbox, ram_ptr<struct player> player_2)
{
	const uint8_t kind = hitbox->f0d & 0xFu;
	const uint16_t offset = hit_facing_by_box_kind_table[kind];
	cycles(52);
	switch (kind)
	{
	case 0:
		hit_facing_from_attacker(player_2);
		return;
	case 1:
		hit_facing_from_side(player_2);
		return;
	case 2:
		hit_facing_from_attacker_flipped(player_2);
		return;
	case 3:
		hit_facing_from_attacker_latch(player_2);
		return;
	default:
		invalid_jump(hit_facing_by_box_kind_table_ADDRESS + (int16_t)offset);
	}
}

/* The struck player's hit_attacker_facing: the attacker's facing. */
void player_methods::hit_facing_from_attacker(ram_ptr<struct player> player_2)
{
	player->hit_attacker_facing = player_2->facing;
	cycles(36);
}

/* The struck player's hit_attacker_facing: 1 when the attacker is to its left, else 0. */
void player_methods::hit_facing_from_side(ram_ptr<struct player> player_2)
{
	player->hit_attacker_facing = 0u;
	const uint16_t attacker_x = (uint16_t)player_2->pos_x;
	const uint16_t own_x = player->pos_x;
	cycles((own_x <= attacker_x) ? 50 : 48);
	if (attacker_x < own_x)
	{
		player->hit_attacker_facing = 1u;
		cycles(16);
	}
	cycles(16);
}

/* The struck player's hit_attacker_facing: the attacker's facing, reversed. */
void player_methods::hit_facing_from_attacker_flipped(ram_ptr<struct player> player_2)
{
	player->hit_attacker_facing = player_2->facing;
	player->hit_attacker_facing ^= 1u;
	cycles(56);
}

/* The struck player's hit_attacker_facing: the attacker's latched facing. */
void player_methods::hit_facing_from_attacker_latch(ram_ptr<struct player> player_2)
{
	player->hit_attacker_facing = player_2->facing_latch;
	cycles(36);
}

/* Notes the hit's damage class in the struck player's last_hit_damage_class: the box's award index, 3 for a
   projectile's box (pad's sign), 8 for one with byte 0x0E set (written in that order). */
static void note_last_hit_damage_class(ram_ptr<struct player> player, rom_ptr<struct hitbox> hitbox)
{
	player->last_hit_damage_class = hitbox->award_index;
	const uint8_t pad = hitbox->pad;
	cycles((int8_t)pad >= 0 ? 42 : 40);
	if ((int8_t)pad < 0)
	{
		player->last_hit_damage_class = 3u;
		const uint8_t f0e = hitbox->f0e;
		cycles((f0e == 0u) ? 38 : 36);
		if (f0e != 0u)
		{
			player->last_hit_damage_class = 8u;
			cycles(16);
		}
	}
}

/* Run on the struck player after a hit: notes a KO by a box with byte 0x0E set, counts the combo (from the
   second hit of a hit reaction other than a block, and not while dizzy or about to be) with its bonus, and
   requests the hit's sound by the box's hit sound (0x58/0x124 for a blocked or spawn-flagged hit), panned
   by the attacker's side. With debug mode's switch 0x10 a combo hit requests the combo count's sound
   instead. Hands back in D3 and A4 what the sound request's restore leaves. 'kept_pan' sound pan word kept across
   the sound request (the original's D2). 'third' third sound-request word, restored on return (the original's D3).
   'record' effect object pointer, restored on return (the original's A4). */
void player_methods::hit_combo_bookkeeping(rom_ptr<struct hitbox> hitbox, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &record)
{
	const uint32_t kept_pointer = record;
	uint32_t restored_third = 0, restored_pointer = 0, ignored = 0;

	const uint16_t life = player->life;
	cycles((int16_t)life >= 0 ? 22 : 20);
	if ((int16_t)life < 0)
	{
		const uint8_t f0e = hitbox->f0e;
		cycles((f0e == 0u) ? 22 : 20);
		if (f0e != 0u)
		{
			player->ko_by_class_bit6 = 1u;
			cycles(16);
		}
	}
	bool hit_sound = true;
	const uint8_t state = player->state;
	cycles((state != PLAYER_HIT) ? 26 : 28);
	if (state == PLAYER_HIT)
	{
		/* the original reads the reaction again for its second test; nothing writes it between them */
		const uint8_t reaction = player->hit_reaction;
		cycles((reaction == 6u) ? 26 : 28);
		if (reaction != 6u)
		{
			cycles((reaction == 8u) ? 26 : 28);
			if (reaction != 8u)
			{
				const uint8_t dizzy = player->dizzy_flag | player->dizzy_suppress_b_pending | player->dizzy_suppress_pending;
				cycles((dizzy == 0u) ? 46 : 44);
				if (dizzy != 0u)
				{
					player->combo_counter = 0u;
					cycles(26);
				}
				else
				{
					player->combo_counter++;
					const uint8_t combo = player->combo_counter;
					cycles((combo != 1u) ? 66 : 64);
					if (combo == 1u)
					{
						const uint32_t first_class = player->last_hit_damage_class;
						cycles(34);
						hit_bonus_award(first_class);
					}
					uint32_t damage_class = hitbox->award_index;
					const uint8_t pad = hitbox->pad;
					cycles((int8_t)pad >= 0 ? 38 : 36);
					if ((int8_t)pad < 0)
					{
						damage_class = 3u;
						const uint8_t f0e = hitbox->f0e;
						cycles((f0e == 0u) ? 26 : 24);
						if (f0e != 0u)
						{
							damage_class = 8u;
							cycles(8);
						}
					}
					/* the same class as the last hit's counts as its own (+4), but for 8 */
					const uint8_t last_class = player->last_hit_damage_class;
					cycles((damage_class != last_class) ? 22 : 20);
					if (damage_class == last_class)
					{
						cycles((damage_class == 8u) ? 18 : 16);
						if (damage_class != 8u)
						{
							damage_class = (uint16_t)(damage_class + 4u);
							cycles(4);
						}
					}
					cycles(18);
					hit_bonus_award(damage_class);
					const uint8_t debug = debug_mode;
					cycles((debug == 0u) ? 50 : 48);
					if (debug != 0u)
					{
						const uint8_t switches = debug_switches_a;
						cycles((switches & 0x10u) == 0u ? 26 : 24);
						if ((switches & 0x10u) != 0u)
						{
							hit_sound = false;
							cycles(18);
							sound_req_save(sound_id, kept_pan, third, 0u, kept_pointer);
							uint16_t sound = 0x1C7u;
							const uint8_t index = player->index;
							cycles((index == 0u) ? 30 : 28);
							if (index != 0u)
							{
								/* a quirk of the original: the same sound for either player */
								sound = 0x1C7u;
								cycles(8);
							}
							set_low_byte(sound, sound + player->combo_counter);
							cycles(46);
							sound_req_post(sound, 0x3E8u, 0u, kept_pointer);
							note_last_hit_damage_class(player, hitbox);
							cycles(10);
							sound_request_restore(sound_id, kept_pan, restored_third, ignored, restored_pointer);
						}
					}
				}
			}
		}
	}
	if (hit_sound)
	{
		note_last_hit_damage_class(player, hitbox);
		cycles(18);
		sound_req_save(sound_id, kept_pan, third, 0u, kept_pointer);
		uint16_t box_sound = hitbox->hit_sound;
		/* the sound for player 2 struck, and for player 1 */
		uint16_t sound_p2 = 0, sound_p1 = 0;
		const auto is = [box_sound](uint16_t value) {
			const bool match = box_sound == value;
			cycles(match ? 18 : 20);
			return match;
		};
		const uint8_t blocked = player->hit_landed | hit_spawn_taken | hit_spawn_flags;
		cycles((blocked != 0u) ? 58 : 60);
		if (blocked != 0u)
		{
			sound_p2 = 0x58u;
			sound_p1 = 0x124u;
			cycles(26);
		}
		else if (is(0x36u))
		{
			sound_p2 = 0x5Du;
			sound_p1 = 0x131u;
			cycles(26);
		}
		else if (is(0x3Eu))
		{
			sound_p2 = 0x5Cu;
			sound_p1 = 0x12Eu;
			cycles(26);
		}
		else if (is(0x86u))
		{
			sound_p2 = 0x56u;
			sound_p1 = 0x120u;
			cycles(26);
		}
		else
		{
			box_sound = (uint16_t)((box_sound - 0x28u) << 2);
			sound_p2 = hit_combo_bookkeeping_sound_id[(int16_t)box_sound / 2];
			sound_p1 = hit_combo_bookkeeping_data[(int16_t)box_sound / 2];
			cycles(54);
		}
		uint16_t sound = sound_p2;
		const uint8_t index = player->index;
		cycles((index != 0u) ? 22 : 20);
		if (index == 0u)
		{
			sound = sound_p1;
			cycles(4);
		}
		uint32_t sound_pan = 0x41020u;
		const uint8_t attacker_facing = player->hit_attacker_facing;
		cycles((attacker_facing == 0u) ? 34 : 32);
		if (attacker_facing != 0u)
		{
			sound_pan = 0x31020u;
			cycles(12);
		}
		set_low_word(third, 0x1E0u);
		cycles(26);
		sound_req_post(sound, sound_pan, third, kept_pointer);
		cycles(10);
		sound_request_restore(sound_id, kept_pan, restored_third, ignored, restored_pointer);
	}
	third = restored_third;
	record = restored_pointer;
}

/* Gives the opponent the bonus for the hit's damage class (a big hit, class 8, by the player's count of them
  ; the others from their own table) and adds it to the opponent's 4-byte BCD bonus. */
void player_methods::hit_bonus_award(uint32_t damage_class)
{
	ram_ptr<struct player> opponent;

	cycles((damage_class == 8u) ? 18 : 16);
	if (damage_class == 8u)
	{
		const uint8_t big_hits = player->big_hit_count;
		player->big_hit_count++;
		opponent = pointer_to((int16_t)player->opponent);
		opponent->hit_bonus_bcd = hit_bonus_award_data[big_hits & 7u];
		cycles(106);
	}
	else
	{
		damage_class = (uint16_t)(damage_class * 2u);
		opponent = pointer_to((int16_t)player->opponent);
		opponent->hit_bonus_bcd = combo_big_hit_count_update_hit_bonus_bcd[damage_class / 2u];
		cycles(54);
	}
	bool extend = false;
	const auto add_bcd = [&extend](uint8_t total, uint8_t bonus) {
		const uint8_t sum = m68k_abcd(total, bonus, extend);
		extend = m68k_abcd_cy(total, bonus, extend);
		return sum;
	};
	opponent->bonus_bcd_0 = add_bcd(opponent->bonus_bcd_0, (uint8_t)opponent->hit_bonus_bcd);
	opponent->bonus_bcd_1 = add_bcd(opponent->bonus_bcd_1, (uint8_t)(opponent->hit_bonus_bcd >> 8u));
	opponent->bonus_bcd_2 = add_bcd(opponent->bonus_bcd_2, (uint8_t)(opponent->hit_bonus_bcd >> 16u));
	opponent->bonus_bcd_3 = add_bcd(opponent->bonus_bcd_3, (uint8_t)(opponent->hit_bonus_bcd >> 24u));
	cycles(124);
}

/* The projectiles' strike pass: runs projectile_strike_check on each player's two projectile slots (player 1's,
   then player 2's) that hold one. 'work' scratch word threaded through the projectile checks (the original's D1).
   'depth_x' overlap depth x threaded through the projectile checks (the original's D2). 'record' box record / effect
   object pointer threaded through the projectile checks (the original's A4). */
void projectile_strike_pass(uint32_t &work, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, uint32_t &record)
{
	const auto check = [&](uint16_t projectile) {
		cycles((projectile == 0u) ? 22 : 20);
		if (projectile != 0u)
		{
			cycles(18);
			projectile_strike_check(projectile, work, depth_x, depth_y, overlapped, record);
		}
	};
	check(players[0]->owned_object_ptr);
	check(players[0]->owned_object2_ptr);
	check(players[1]->owned_object_ptr);
	const uint16_t last = players[1]->owned_object2_ptr;
	cycles((last == 0u) ? 22 : 24);
	if (last == 0u)
		cycles(16);
	else
		projectile_strike_check(last, work, depth_x, depth_y, overlapped, record);
}

/* One live projectile (its address's low word 'slot'): its hit on its owner's opponent and its push against
   the opponent's projectiles; then, where it is still alive and of type 0, it dies (life 0xFFFF) where the
   opponent's attack box (one whose byte 0x0C has its sign set) overlaps its push box. 'work' box list offset
   threaded through the checks (the original's D1). 'depth_x' overlap depth x threaded through the checks (the
   original's D2). 'box_record' push box record pointer (the original's A4). */
void projectile_strike_check(uint16_t slot, uint32_t &work, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, uint32_t &box_record)
{
	bool zero = false;
	const uint32_t address = (int16_t)slot;
	const ram_ptr<struct object> projectile = pointer_to(address);

	const uint8_t active = projectile->active;
	cycles((active != 1u) ? 30 : 32);
	if (active != 1u)
	{
		cycles(16);
		return;
	}
	const uint16_t life = projectile->life;
	cycles((int16_t)life < 0 ? 22 : 24);
	if ((int16_t)life < 0)
	{
		cycles(16);
		return;
	}
	cycles(18);
	projectile_hit_check(projectile, work, depth_x, depth_y, overlapped, box_record);
	cycles(18);
	projectile_push_check(projectile, work, depth_x, depth_y, overlapped, box_record);
	cycles(10);
	const uint16_t life_after = projectile->life;
	cycles((int16_t)life_after < 0 ? 22 : 24);
	if ((int16_t)life_after < 0)
	{
		cycles(16);
		return;
	}
	const uint8_t type = projectile->unk24;
	cycles((type != 0u) ? 22 : 20);
	if (type != 0u)
	{
		cycles(20);
		return;
	}
	cycles(22);
	get_push_box(pointer_to(address), work, box_record, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		cycles(16);
		return;
	}
	const ram_ptr<struct player> owner = pointer_to((int16_t)projectile->owner);
	const uint32_t opponent = (int16_t)owner->opponent;
	const uint8_t opponent_active = mem_read8(opponent);
	cycles((opponent_active == 0u) ? 46 : 44);
	if (opponent_active == 0u)
	{
		cycles(20);
		return;
	}
	cycles(18);
	rom_ptr<struct hitbox> hitbox;
	get_box(opponent, work, hitbox.address, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		cycles(20);
		return;
	}
	const uint8_t f0c = hitbox->f0c;
	cycles((int8_t)f0c >= 0 ? 22 : 20);
	if ((int8_t)f0c >= 0)
	{
		cycles(20);
		return;
	}
	cycles(18);
	box_overlap(pointer_to(address), hitbox, rom_pointer(box_record), pointer_to(opponent), work, depth_x, depth_y, overlapped, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(20);
		return;
	}
	projectile->life = 0xFFFFu;
	cycles(16);
	cycles(20);
}

/* A projectile's hit on its owner's opponent (player_2): nothing while player_2 is not active, a throw
   holds, the projectile is in hit freeze, player_2 is strike blocked or in a throw, on the computer's frames
   whose service counter is not 0, without an attack box, past the juggle limit or without a vulnerability
   box hit. A hit spends one of the projectile's hits (script_bank's low byte; all of them at a KO), sets
   the hit freeze, the facing (the projectile's), the damage (unless the flags spare it), the reaction and
   the combo, spawns the effects (the projectile's end where it is spent or the KO), and requests the hit's
   spawn unless it was blocked or the final round is reached. 'work' box list offset, reaction offset, then opponent
   index for the spawn request (the original's D1). 'depth_x' overlap depth x, then damage variance index and spawn
   cursor (the original's D2). 'record' vulnerability box record, then the spawned effect object (the original's A4). */
void projectile_hit_check(ram_ptr<struct object> object, uint32_t &work, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, uint32_t &record)
{
	bool zero = false;

	const ram_ptr<struct player> player = pointer_to((int16_t)object->owner);
	const ram_ptr<struct player> player_2 = pointer_to((int16_t)player->opponent);
	const uint8_t obj_status = player_2->obj_status;
	cycles((obj_status != 1u) ? 50 : 52);
	if (obj_status != 1u)
	{
		cycles(16);
		return;
	}
	const auto busy = [](uint8_t flag) {
		cycles((flag != 0u) ? 22 : 24);
		if (flag != 0u)
			cycles(16);
		return flag != 0u;
	};
	if (busy(throw_hold_mask) || busy(object->hitfreeze_counter) || busy(player_2->strike_block_timer) || busy(player_2->throw_state_b) || busy(player_2->throw_state_c))
		return;
	const uint8_t human = player->human_controlled;
	cycles((human != 0u) ? 22 : 20);
	if (human == 0u && busy(frame_service_counter))
		return;
	cycles(18);
	rom_ptr<struct hitbox> hitbox;
	get_box(address_of(object), work, hitbox.address, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		cycles(16);
		return;
	}
	cycles(18);
	zero = player_methods(player_2).hit_repeat_gate(hitbox);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		cycles(16);
		return;
	}
	cycles(18);
	player_methods(player_2).pick_vulnerability_box(hitbox, object, work, depth_x, depth_y, overlapped, record, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		cycles(16);
		return;
	}
	/* one hit fewer left (script_bank's low byte) */
	set_low_byte(object->script_bank, (uint8_t)object->script_bank - 1u);
	player_2->hit_strength_pending = hitbox->award_index;
	/* the next object's (a projectile's pair's) flag */
	OBJECT(address_of(object) + 0xC0u)->paired_hit_flag = 0u;
	player_2->hit_attacker_facing = object->facing;
	cycles(90);
	player_methods(player_2).hit_freeze_set_both(address_of(object));
	cycles(18);
	uint32_t defence = 0, damage = 0;
	const uint32_t box_found = player_methods(player_2).strike_damage_base(hitbox, address_of(object), depth_x, defence, damage);
	cycles(18);
	hit_flags_take(box_found, player_2, hitbox, address_of(object), work, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		bool extend = false;
		cycles(18);
		depth_x = strike_damage_variance((uint16_t)defence, hitbox, address_of(object), damage, extend);
		cycles(18);
		player_methods(player_2).strike_damage_low_life(work, damage, extend);
		const uint8_t taken = hit_spawn_taken;
		cycles((taken == 0u) ? 22 : 20);
		if (taken != 0u)
		{
			/* a quarter of the damage, at least 1 */
			const uint16_t quarter = (uint16_t)damage >> 2;
			damage = quarter;
			cycles((quarter != 0u) ? 20 : 18);
			if (quarter == 0u)
			{
				damage = 1u;
				cycles(4);
			}
		}
		const uint16_t life = player_2->life - damage;
		player_2->life = life;
		cycles((int16_t)life >= 0 ? 26 : 24);
		if ((int16_t)life < 0)
		{
			player_2->life = 0xFFFFu;
			set_low_byte(object->script_bank, 0xFFu);
			const uint8_t pad = hitbox->pad;
			cycles((int8_t)pad >= 0 ? 54 : 52);
			if ((int8_t)pad < 0)
			{
				unread_8df2 = ram_ptr<struct player>(pointer_to((int16_t)player_2->opponent))->index;
				unread_8df2++;
				cycles(48);
			}
			const uint8_t no_damage = linked_no_damage;
			cycles((no_damage != 0u) ? 22 : 20);
			if (no_damage == 0u)
			{
				hit_spawn_taken = 0u;
				player_2->hit_landed = 0u;
				cycles(32);
			}
		}
	}
	player_2->stun_attack_id_pending = hitbox->dizzy_index;
	player_2->knockback_dir_flag_pending = 1u;
	cycles(54);
	work = hit_reaction_from_box(work, player_2, hitbox, address_of(object));
	cycles(18);
	player_methods(player_2).hit_combo_bookkeeping(hitbox, work, depth_x, depth_y, record);
	/* a KO, or the projectile's last hit (spent; with the KO effect unless blocked), ends the projectile;
	   any other hit spawns the hit's effects */
	bool spent = true, ko_effect = true;
	const uint16_t life = player_2->life;
	cycles((int16_t)life < 0 ? 22 : 20);
	if ((int16_t)life >= 0)
	{
		const uint8_t hits_left = (uint8_t)object->script_bank;
		cycles((int8_t)hits_left < 0 ? 22 : 20);
		if ((int8_t)hits_left < 0)
		{
			const uint8_t blocked = player_2->hit_landed;
			cycles((blocked != 0u) ? 22 : 20);
			ko_effect = blocked == 0u;
		}
		else
			spent = false;
	}
	if (spent)
	{
		if (ko_effect)
		{
			cycles(18);
			record = address_of(player_methods(player_2).spawn_hit_ko_effect(pointer_to(record)));
		}
		cycles(18);
		record = address_of(spawn_hit_effect_variant(pointer_to(record), object));
		object->life = 0xFFFEu;
		cycles(16);
	}
	else
	{
		cycles(18);
		record = address_of(player_methods(player_2).spawn_hit_effect(hitbox, pointer_to(record), address_of(object)));
		cycles(10);
	}
	const uint8_t blocked = player_2->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t final_round = final_round_reached;
	cycles((final_round != 0u) ? 22 : 24);
	if (final_round != 0u)
	{
		cycles(16);
		return;
	}
	work = ram_ptr<struct player>(pointer_to((int16_t)player_2->opponent))->index;
	uint16_t request = hit_spawn_req;
	const uint16_t life_now = player_2->life;
	cycles((int16_t)life_now >= 0 ? 62 : 60);
	if ((int16_t)life_now < 0)
	{
		request = hit_spawn_req_ko;
		cycles(12);
	}
	cycles(10);
	spawn_request_post(request, (uint16_t)work, depth_x, record);
}

/* Checks a live projectile's push box against the owner's opponent's two projectiles (its slots at
   +0x1D4 and +0x2AE). 'depth_x' overlap depth x handed back (the original's D2). 'depth_y' overlap depth y handed
   back (the original's D3). 'overlapped' overlap flag handed back (the original's D4). 'box_record' own push box
   record pointer (the original's A4). */
void projectile_push_check(ram_ptr<struct object> object, uint32_t &list, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, uint32_t &box_record)
{
	bool zero = false;

	const uint16_t life = object->life;
	cycles((int16_t)life < 0 ? 22 : 24);
	if ((int16_t)life >= 0)
	{
		const uint32_t own = (int16_t)address_of(object);
		cycles(22);
		get_push_box(pointer_to(own), list, box_record, zero);
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			const uint32_t push_box = box_record;
			uint32_t opponent = (int16_t)mem_read16((int16_t)object->owner + 0x39Eu);
			const uint16_t first = mem_read16(opponent + 0x1D4u);
			cycles((first == 0u) ? 50 : 48);
			if (first != 0u)
			{
				cycles(18);
				opponent = projectile_push_box_check(first, rom_pointer(push_box), object, list, depth_x, depth_y, overlapped, box_record);
			}
			/* a quirk of the original: where the first slot was checked, its check leaves that projectile's
			   address in the register this reads the second slot through, so it reads +0x2AE of the
			   projectile in place of the opponent */
			const uint16_t second = mem_read16(opponent + 0x2AEu);
			cycles((second == 0u) ? 22 : 24);
			if (second != 0u)
			{
				projectile_push_box_check(second, rom_pointer(push_box), object, list, depth_x, depth_y, overlapped, box_record);
				return;
			}
		}
	}
	cycles(16);
}

/* Pushes two projectiles against each other: where the other projectile (at the low word 'slot') is active
   and alive and its push box overlaps this one's 'push_box', the weaker dies (life 0xFFFF): a type 5
   outlasts any other type, two of a kind both die. Hands back the other's address (the original's A2). 'depth_x'
   overlap depth x; low word handed back (the original's D2). 'depth_y' overlap depth y; low word handed back (the
   original's D3). 'overlapped' overlap flag handed back (the original's D4). 'box_record' other projectile push box record (the original's A4). */
uint32_t projectile_push_box_check(uint16_t slot, rom_ptr<struct hitbox> push_box, ram_ptr<struct object> object, uint32_t &list, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, uint32_t &box_record)
{
	uint32_t work_x = depth_x;
	uint32_t work_y = depth_y;
	bool zero = false;

	const uint32_t address = (int16_t)slot;
	const ram_ptr<struct object> other = pointer_to(address);
	const uint8_t active = other->active;
	cycles((active == 0u) ? 26 : 28);
	if (active == 0u)
		cycles(16);
	else
	{
		const uint16_t life = other->life;
		cycles((int16_t)life < 0 ? 22 : 24);
		if ((int16_t)life < 0)
			cycles(16);
		else
		{
			cycles(18);
			get_push_box(pointer_to(address), list, box_record, zero);
			cycles(zero ? 10 : 12);
			if (zero)
				cycles(16);
			else
			{
				cycles(18);
				box_overlap(pointer_to(address), push_box, rom_pointer(box_record), object, list, work_x, work_y, overlapped, zero);
				cycles(zero ? 10 : 12);
				if (zero)
					cycles(16);
				else
				{
					const uint8_t own_type = object->unk24;
					cycles((own_type != 5u) ? 26 : 24);
					if (own_type != 5u)
					{
						const uint8_t other_type = other->unk24;
						cycles((other_type == 5u) ? 26 : 24);
						if (other_type == 5u)
						{
							object->life = 0xFFFFu;
							cycles(32);
						}
						else
						{
							other->life = 0xFFFFu;
							object->life = 0xFFFFu;
							cycles(48);
						}
					}
					else
					{
						const uint8_t other_type = other->unk24;
						cycles((other_type != 5u) ? 26 : 24);
						if (other_type != 5u)
						{
							other->life = 0xFFFFu;
							cycles(32);
						}
						else
						{
							other->life = 0xFFFFu;
							object->life = 0xFFFFu;
							cycles(48);
						}
					}
				}
			}
		}
	}
	set_low_word(depth_x, work_x);
	set_low_word(depth_y, work_y);
	return address;
}

/* Sets the attacker's (at 'attacker': a player or a projectile) and this struck player's hit freeze to
   0x0E, or the attacker's to its own hitfreeze_self and this player's to the attacker's byte +0x70 (a
   player's hitfreeze_target) where those are set. */
void player_methods::hit_freeze_set_both(uint32_t attacker)
{
	const ram_ptr<struct actor> actor = pointer_to(attacker);

	actor->hitfreeze_counter = 0xEu;
	player->hitfreeze_counter = 0xEu;
	const uint8_t own_freeze = actor->hitfreeze_self;
	cycles((own_freeze == 0u) ? 54 : 52);
	if (own_freeze != 0u)
	{
		actor->hitfreeze_counter = own_freeze;
		cycles(12);
	}
	const uint8_t target_freeze = mem_read8(attacker + 0x70u);
	cycles((target_freeze == 0u) ? 22 : 20);
	if (target_freeze != 0u)
	{
		player->hitfreeze_counter = target_freeze;
		cycles(12);
	}
	cycles(16);
}

/* The hit's base damage and its spawn requests, by the box's damage index (pad's low 6 bits). Indexes from
   0x20 take a share of the struck player's life (the table at 0x24EA98: all of it up to a threshold, a
   fixed amount from another, else the life less the life shifted right); the others read the damage table
   (0x24E834, or 0x24E614 in regions 2, 4, 6 and 8) by the attacker's strength level (a projectile's: 0, or
   its owner's for a box with byte 0x0E set). The KO's spawn request differs for a projectile's box (pad's
   sign). Hands back the defence (the struck player's defence ramp by its strength level) in D5's low word,
   the damage in D6's, and the life or hit-spawn request word it leaves in D0. 'shift_word' low word gets the shifted life (the original's D2). 'defence_word' low word gets the
   defence (the original's D5). 'damage_word' low word gets the base damage (the original's D6). */
uint32_t player_methods::strike_damage_base(rom_ptr<struct hitbox> hitbox, uint32_t attacker, uint32_t &shift_word, uint32_t &defence_word, uint32_t &damage_word)
{
	uint16_t life_shift = (uint16_t)shift_word;
	uint16_t damage = 0;
	uint32_t work = 0;

	const uint32_t strength_level = player->strength_level;
	const uint16_t defence = (uint16_t)(int8_t)mem_read8(player->defence_ramp_ptr + (int16_t)strength_level);
	const uint32_t index = hitbox->pad & 0x3Fu;
	cycles((index >= 0x20u) ? 84 : 86);
	if (index >= 0x20u)
	{
		const uint16_t share = (uint16_t)(index - 0x20u);
		const uint16_t request_offset = (uint16_t)(share * 2u);
		hit_spawn_req = TABLE16(strike_damage_base_hit_spawn_req, (uint32_t)(int16_t)request_offset);
		hit_spawn_req_ko = TABLE16(strike_damage_base_hit_spawn_req, (uint32_t)(int16_t)request_offset);
		const uint8_t pad = hitbox->pad;
		cycles((pad & 0x80u) == 0u ? 98 : 96);
		if ((pad & 0x80u) != 0u)
		{
			hit_spawn_req_ko = TABLE16(strike_damage_base_data, (uint32_t)(int16_t)request_offset);
			cycles(34);
		}
		bool extend = (share >> 12) & 1u;
		const uint32_t entry = 0x24EA98u + (int16_t)(uint16_t)(share << 4);
		work = player->life;
		const uint16_t all_below = DATA16(entry + 2u);
		cycles((work <= all_below) ? 72 : 70);
		if (work <= all_below)
		{
			damage = DATA16(entry + 4u);
			cycles(28);
		}
		else
		{
			const uint16_t fixed_from = DATA16(entry + 6u);
			cycles((fixed_from <= work) ? 22 : 20);
			if (fixed_from <= work)
			{
				damage = DATA16(entry + 8u);
				cycles(28);
			}
			else
			{
				const uint8_t shift = (uint8_t)DATA16(entry);
				life_shift = player->life;
				cycles((shift & 0x3Fu) << 1);
				life_shift = m68k_shift(M68K_ASR, life_shift, shift & 0x3Fu, extend, 16);
				damage = (uint16_t)(player->life - life_shift);
				cycles(62);
			}
		}
	}
	else
	{
		uint32_t table = 0x24E834u;
		/* the original reads the region again for each test; nothing writes it between them */
		const uint16_t region_code = region;
		cycles((region_code == 6u) ? 58 : 56);
		bool other_table = region_code == 6u;
		if (!other_table)
		{
			cycles((region_code == 4u) ? 26 : 24);
			other_table = region_code == 4u;
			if (!other_table)
			{
				cycles((region_code == 2u) ? 26 : 24);
				other_table = region_code == 2u;
				if (!other_table)
				{
					/* a quirk (as decompiled): this test's charges are the other way round to the others' */
					cycles((region_code != 8u) ? 26 : 24);
					other_table = region_code == 8u;
				}
			}
		}
		if (other_table)
		{
			table = 0x24E614u;
			cycles(12);
		}
		table += (uint16_t)(index << 5);
		/* the attacker's word at +0x58 (a player's strength_level) */
		work = mem_read16(attacker + 0x58u);
		const ram_ptr<struct actor> actor = pointer_to(attacker);
		const uint8_t projectile = actor->obj_class;
		cycles((projectile == 0u) ? 46 : 44);
		if (projectile != 0u)
		{
			const uint32_t owner = (int16_t)actor->owner;
			work = 0u;
			const uint8_t f0e = hitbox->f0e;
			cycles((f0e == 0u) ? 38 : 36);
			if (f0e != 0u)
			{
				work = mem_read16(owner + 0x58u);
				cycles(12);
			}
		}
		damage = (uint16_t)(int8_t)DATA8(table + (int16_t)work);
		const uint16_t request_offset = (uint16_t)(index * 2u);
		work = hit_reactions_strike_damage_base_data[request_offset / 2u];
		hit_spawn_req = work;
		hit_spawn_req_ko = work;
		set_low_byte(work, hitbox->pad);
		cycles((work & 0x80u) == 0u ? 104 : 102);
		if ((work & 0x80u) != 0u)
		{
			work = TABLE16(strike_damage_base_data_2, request_offset);
			hit_spawn_req_ko = work;
			cycles(38);
		}
		cycles(16);
	}
	set_low_word(shift_word, life_shift);
	set_low_word(defence_word, defence);
	set_low_word(damage_word, damage);
	return work;
}

/* Varies the damage at random by the box's variance (byte 0x0A, or 0x09 where the attacker's life word is
   0x3C or more: a row of 32 bytes of its table), at least 1, then takes the defence's share (defence *
   damage / 32) off, leaving at least 1. Hands back the variance's index (the original's D2). 'damage' the damage,
   in and out (the original's D6). 'extend' the subtraction's borrow (the original's X flag). */
uint32_t strike_damage_variance(uint16_t defence, rom_ptr<struct hitbox> hitbox, uint32_t attacker, uint32_t &damage, bool &extend)
{
	bool zero = false;
	uint32_t ignored = 0;

	uint32_t variance = hitbox->f0a;
	const uint16_t attacker_life = ram_ptr<struct actor>(pointer_to(attacker))->life;
	cycles((attacker_life < 0x3Cu) ? 42 : 40);
	if (attacker_life >= 0x3Cu)
	{
		variance = hitbox->f09;
		cycles(12);
	}
	variance = (uint16_t)(variance << 5);
	cycles(34);
	const uint32_t random = rng(ignored, zero);
	variance = (uint16_t)(variance + (random & 0x1Fu));
	const uint16_t varied = damage + (int8_t)hit_reactions_strike_damage_variance_data[variance];
	zero = varied == 0u;
	set_low_word(damage, varied);
	cycles((int16_t)varied < 0 ? 56 : 54);
	if ((int16_t)varied < 0)
	{
		damage = 1u;
		cycles(4);
	}
	else
	{
		cycles(zero ? 10 : 8);
		if (zero)
		{
			damage = 1u;
			cycles(4);
		}
		else
			cycles(10);
	}
	cycles(mulu_cycles((uint16_t)damage));
	defence = (uint16_t)(defence * damage) >> 5;
	const uint16_t before = damage;
	extend = before < defence;
	set_low_word(damage, before - defence);
	cycles((before != defence) ? 68 : 66);
	if (before == defence)
	{
		damage = 1u;
		cycles(4);
	}
	cycles(16);
	return variance;
}

/* At a life under 0x1F, takes a share of the damage off (damage * the life's byte of its table / 32),
   leaving at least 1. 'life_share' the low life's share taken off, handed back (the original's D1). 'damage' the
   damage, in and out (the original's D6). 'extend' the subtraction's borrow (the original's X flag). */
void player_methods::strike_damage_low_life(uint32_t &life_share, uint32_t &damage, bool &extend)
{
	const uint16_t life = player->life;
	cycles((life >= 0x1Fu) ? 26 : 24);
	if (life < 0x1Fu)
	{
		life_share = (uint16_t)(int8_t)TABLE8(strike_damage_low_life_data, (uint32_t)(int16_t)player->life);
		cycles(mulu_cycles((uint16_t)damage));
		life_share = life_share * (uint16_t)damage;
		set_low_word(life_share, (uint16_t)life_share >> 5);
		const uint16_t before = damage;
		extend = before < (uint16_t)life_share;
		set_low_word(damage, before - life_share);
		cycles((before != (uint16_t)life_share) ? 110 : 108);
		if (before == (uint16_t)life_share)
		{
			damage = 1u;
			cycles(4);
		}
	}
	cycles(16);
}

/* Whether the hit does its damage (zero set): clears the spawn flags, takes the attacker's pending flags
   (its byte +0x280, cleared) and the struck player's frame's attack flags (a block's: where neither is set
   the hit does its damage; with only the first, the attacker's byte +0x281), and decides by the attack's
   type (the table at 0x0BEED8): a block takes the hit's spawn flags (hit_spawn_flag_consume). 'block' the frame's
   attack flags (or the attacker's byte +0x281) less one in its low byte, which the entries test (the original's D0).
   'vuln_half' attacker hit flag, then the attack-type jump offset handed on (the original's D1). */
void hit_flags_take(uint32_t block, ram_ptr<struct player> player, rom_ptr<struct hitbox> hitbox, uint32_t attacker, uint32_t &vuln_half, bool &p_zero)
{
	hit_spawn_taken = 0u;
	hit_spawn_flags = 0u;
	set_low_byte(vuln_half, mem_read8(attacker + 0x280u));
	mem_write8(attacker + 0x280u, 0u);
	const uint8_t attack_flags = ANIM_RECORD(player->anim_ptr)->attack_flags;
	set_low_byte(block, attack_flags);
	cycles((attack_flags != 0u) ? 98 : 96);
	if (attack_flags == 0u)
	{
		cycles((uint8_t)vuln_half == 0u ? 14 : 16);
		if ((uint8_t)vuln_half == 0u)
		{
			cycles(20);
			p_zero = true;
			return;
		}
		set_low_byte(block, mem_read8(attacker + 0x281u));
		cycles(12);
	}
	set_low_byte(block, block - 1u);
	uint32_t attack_word = vuln_half;
	set_low_byte(attack_word, hitbox->attack_type);
	set_low_word(attack_word, (uint16_t)(int8_t)attack_word);
	const int16_t entry = (int16_t)attack_word / 2;
	vuln_half = attack_word;
	set_low_word(vuln_half, hit_flags_take_table[entry]);
	cycles(48);
	/* the entries by attack type */
	switch (entry)
	{
	case 0x00 / 2: case 0x02 / 2: case 0x04 / 2: case 0x06 / 2: case 0x08 / 2: case 0x0A / 2: case 0x10 / 2:
	case 0x16 / 2: case 0x2C / 2: case 0x2E / 2: case 0x30 / 2:
		player_methods(player).hit_flags_take_vuln_check(block, hitbox, vuln_half, p_zero);
		return;
	case 0x0C / 2: case 0x24 / 2: case 0x26 / 2: case 0x34 / 2: case 0x4A / 2:
		p_zero = player_methods(player).hit_flags_take_if_clear((uint8_t)block, hitbox);
		return;
	case 0x0E / 2:
	case 0x28 / 2:
		/* the original has the entry for 0x28 as a copy of 0x0E's at its own addresses */
		p_zero = hit_flags_take_if_set((uint8_t)block, player, hitbox);
		return;
	case 0x12 / 2: case 0x14 / 2: case 0x18 / 2: case 0x1A / 2: case 0x1C / 2: case 0x1E / 2: case 0x20 / 2:
	case 0x22 / 2: case 0x2A / 2: case 0x32 / 2: case 0x36 / 2: case 0x38 / 2: case 0x3A / 2: case 0x3C / 2:
	case 0x3E / 2: case 0x40 / 2: case 0x42 / 2: case 0x44 / 2: case 0x46 / 2: case 0x48 / 2:
		p_zero = player_methods(player).hit_flags_take_always(hitbox);
		return;
	default:
		invalid_jump(hit_flags_take_table_ADDRESS + (int16_t)vuln_half);
	}
}

/* A blocked hit: marks it (hit_landed) and takes the box's spawn flags (byte 0x0C's low seven bits, into
   hit_spawn_flags). Hands back zero (the hit does its damage, reduced) for spawn flags or for a projectile's
   box (pad's sign: hit_spawn_taken, a quarter of it); else the difficulty rises and no damage. */
bool hit_spawn_flag_consume(ram_ptr<struct player> player, rom_ptr<struct hitbox> hitbox)
{
	hit_spawn_flags = hitbox->f0c;
	const uint8_t flags = hit_spawn_flags & 0x7Fu;
	hit_spawn_flags = flags;
	cycles((flags == 0u) ? 50 : 48);
	if (flags == 0u)
	{
		const uint8_t pad = hitbox->pad;
		cycles((pad & 0x80u) == 0u ? 26 : 24);
		if ((pad & 0x80u) != 0u)
		{
			player->hit_landed = 1u;
			hit_spawn_taken = 1u;
			cycles(52);
			return true;
		}
		player->hit_landed = 1u;
		cycles(34);
		difficulty_level_raise();
		cycles(20);
		return false;
	}
	player->hit_landed = 1u;
	cycles(34);
	difficulty_level_raise();
	cycles(20);
	return true;
}

/* With 'block' set, a block (hit_spawn_flag_consume); without it, a hit on vulnerability box 0 or 2 or 6
   (collision_vuln_index / 2 a bit of 0xB) blocks too, others do the damage (zero). Hands back the index / 2
   in D1 where it tests it. 'vuln_half' the vulnerability index halved (the original's D1). */
void player_methods::hit_flags_take_vuln_check(uint32_t block, rom_ptr<struct hitbox> hitbox, uint32_t &vuln_half, bool &p_zero)
{
	cycles((uint8_t)block != 0u ? 14 : 12);
	if ((uint8_t)block != 0u)
	{
		p_zero = hit_spawn_flag_consume(player, hitbox);
		return;
	}
	const uint32_t box = (uint32_t)collision_vuln_index >> 1;
	const uint32_t blocking_boxes = 0xBu;
	const uint32_t bit = shl32(1u, (int)(box & 0x1Fu));
	cycles((blocking_boxes & bit) == 0u ? 48 : 46);
	if ((blocking_boxes & bit) == 0u)
	{
		cycles(20);
		vuln_half = box;
		p_zero = true;
		return;
	}
	cycles(10);
	const bool zero = hit_spawn_flag_consume(player, hitbox);
	vuln_half = box;
	p_zero = zero;
}

/* Without 'block' set, a block (hit_spawn_flag_consume); with it, the damage (zero). */
bool player_methods::hit_flags_take_if_clear(uint8_t block, rom_ptr<struct hitbox> hitbox)
{
	cycles(block != 0u ? 14 : 12);
	if (block != 0u)
	{
		cycles(20);
		return true;
	}
	cycles(10);
	return hit_spawn_flag_consume(player, hitbox);
}

/* With 'block' set, a block (hit_spawn_flag_consume); without it, the damage (zero). */
bool hit_flags_take_if_set(uint8_t block, ram_ptr<struct player> player, rom_ptr<struct hitbox> hitbox)
{
	cycles(block == 0u ? 14 : 12);
	if (block == 0u)
	{
		cycles(20);
		return true;
	}
	cycles(10);
	return hit_spawn_flag_consume(player, hitbox);
}

/* Always a block (hit_spawn_flag_consume). */
bool player_methods::hit_flags_take_always(rom_ptr<struct hitbox> hitbox)
{
	cycles(10);
	return hit_spawn_flag_consume(player, hitbox);
}

/* Sets the struck player's pending hit from the attack box: the box flag for a projectile's box (pad's
   sign), the reaction (the box's attack type, or the attacker's byte +0x4E where its byte +0x4D is set)
   and, by the reaction (the table at 0x0BEFCA), the reaction it becomes and its influences. Hands back the
   D1 the table's read leaves. 'high_bits' word whose upper bits carry into the reaction (the original's D1). */
uint32_t hit_reaction_from_box(uint32_t high_bits, ram_ptr<struct player> player, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const rom_ptr<struct anim_record> frame = rom_pointer(player->anim_ptr);
	player->hit_box_flag_pending = 0u;
	player->hit_influence_b_pending = 0u;
	player->hit_influence_a_pending = 0u;
	const uint8_t pad = hitbox->pad;
	cycles((pad & 0x80u) == 0u ? 90 : 88);
	if ((pad & 0x80u) != 0u)
	{
		player->hit_box_flag_pending = 1u;
		cycles(16);
	}
	uint32_t reaction = high_bits;
	set_low_byte(reaction, hitbox->attack_type);
	const uint8_t override = mem_read8(attacker + 0x4Du);
	cycles((override == 0u) ? 34 : 32);
	if (override != 0u)
	{
		set_low_byte(reaction, mem_read8(attacker + 0x4Eu));
		cycles(12);
	}
	player->hit_reaction_pending = reaction;
	set_low_word(reaction, (uint16_t)(int8_t)reaction);
	const int16_t entry = (int16_t)reaction / 2;
	uint32_t offset = reaction;
	set_low_word(offset, hit_reaction_from_box_table[entry]);
	cycles(44);
	player_methods struck(player);
	/* the entries by reaction */
	switch (entry)
	{
	case 0x00 / 2: case 0x02 / 2: case 0x04 / 2: case 0x06 / 2: case 0x08 / 2: case 0x0A / 2:
		struck.reaction_pending_00(frame);
		return offset;
	case 0x0C / 2:
		struck.reaction_pending_0c(frame, hitbox, attacker);
		return offset;
	case 0x0E / 2:
		struck.reaction_pending_0e(frame);
		return offset;
	case 0x10 / 2:
		struck.reaction_pending_10();
		return offset;
	case 0x12 / 2:
		struck.reaction_pending_12(frame);
		return offset;
	case 0x14 / 2:
	case 0x28 / 2:
		struck.reaction_pending_14(frame, hitbox, attacker);
		return offset;
	case 0x16 / 2:
	case 0x2C / 2:
	case 0x38 / 2:
		struck.reaction_pending_16(frame, hitbox, attacker);
		return offset;
	case 0x18 / 2: case 0x1A / 2: case 0x1C / 2: case 0x22 / 2: case 0x34 / 2: case 0x3A / 2: case 0x3C / 2:
		struck.reaction_pending_18(frame);
		return offset;
	case 0x1E / 2:
		struck.reaction_pending_1e(frame);
		return offset;
	case 0x20 / 2:
		struck.reaction_pending_20(frame);
		return offset;
	case 0x24 / 2:
		struck.reaction_pending_24(frame, attacker);
		return offset;
	case 0x26 / 2:
	case 0x2E / 2:
		struck.reaction_pending_26(frame);
		return offset;
	case 0x2A / 2:
	case 0x30 / 2:
		struck.reaction_pending_2a(frame, hitbox, attacker);
		return offset;
	case 0x32 / 2:
	case 0x36 / 2:
		struck.reaction_pending_32(frame, hitbox, attacker);
		return offset;
	case 0x3E / 2:
	case 0x44 / 2:
		struck.reaction_pending_3e(frame);
		return offset;
	case 0x40 / 2:
		struck.reaction_pending_40(frame, hitbox, attacker);
		return offset;
	case 0x42 / 2:
		struck.reaction_pending_42(frame, hitbox, attacker);
		return offset;
	case 0x46 / 2:
		struck.reaction_pending_46(frame, hitbox, attacker);
		return offset;
	case 0x48 / 2:
		struck.reaction_pending_48(frame);
		return offset;
	case 0x4A / 2:
		struck.reaction_pending_4a(frame, hitbox, attacker);
		return offset;
	default:
		invalid_jump(hit_reaction_from_box_table_ADDRESS + (int16_t)offset);
	}
}

/* A blocked hit's reaction: 8 where the struck player's frame has a stance, else 6. */
static void block_reaction(ram_ptr<struct player> player, rom_ptr<struct anim_record> frame)
{
	const uint8_t stance = frame->stance;
	cycles((stance != 0u) ? 22 : 20);
	player->hit_reaction_pending = (stance != 0u) ? 8u : 6u;
	cycles(32);
}

/* Reactions 0-0x0A: 0x10 in the air; blocked, the block's; else 0x0A where the frame has a stance, or the
   vulnerability box's index. */
void player_methods::reaction_pending_00(rom_ptr<struct anim_record> anim_record)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 24);
	if (air != 0u)
	{
		reaction_pending_10();
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 20);
	if (blocked != 0u)
	{
		block_reaction(player, anim_record);
		return;
	}
	const uint8_t stance = anim_record->stance;
	cycles((stance != 0u) ? 22 : 20);
	if (stance != 0u)
	{
		player->hit_reaction_pending = 0xAu;
		cycles(32);
		return;
	}
	player->hit_reaction_pending = collision_vuln_index;
	cycles(36);
}

/* Reaction 0x4A: on the ground as reaction_pending_grounded; in the air 0x3E, a juggle hit more. 'attacker' the
   attacker's address (the original's A6). */
void player_methods::reaction_pending_4a(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air == 0u) ? 22 : 20);
	if (air == 0u)
	{
		reaction_pending_grounded(anim_record, hitbox, attacker);
		return;
	}
	player->hit_reaction_pending = 0x3Eu;
	cycles(26);
	player->juggle_count++;
	cycles(32);
}

/* Reaction 0x0C: 0x10 in the air, else reaction_pending_grounded. 'attacker' the attacker's address (the original's
   A6). */
void player_methods::reaction_pending_0c(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 24);
	if (air != 0u)
	{
		reaction_pending_10();
		return;
	}
	reaction_pending_grounded(anim_record, hitbox, attacker);
}

/* A grounded hit: blocked, the block's reaction; else 0x0A where the frame has a stance, or 0x0C with
   influence a 3 (1 for a box whose pad's sign is clear) and influence b. 'attacker' the attacker's address (the
   original's A6). */
void player_methods::reaction_pending_grounded(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 20);
	if (blocked != 0u)
	{
		block_reaction(player, anim_record);
		return;
	}
	const uint8_t stance = anim_record->stance;
	cycles((stance != 0u) ? 22 : 20);
	if (stance != 0u)
	{
		player->hit_reaction_pending = 0xAu;
		cycles(32);
		return;
	}
	player->hit_reaction_pending = 0xCu;
	player->hit_influence_a_pending = 3u;
	const uint8_t pad = hitbox->pad;
	cycles((int8_t)pad < 0 ? 54 : 52);
	if ((int8_t)pad >= 0)
	{
		player->hit_influence_a_pending = 1u;
		cycles(16);
	}
	hit_influence_b_pending_set(hitbox, attacker);
}

/* Sets the pending influence b from the high nibble of the box's byte 0x0D, then from the attacker's byte
   +0x56 (hit_influence_b_given), each where it is not zero. 'attacker' the attacker's address (the original's A6). */
void player_methods::hit_influence_b_pending_set(rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t from_box = (hitbox->f0d & 0xF0u) >> 4;
	cycles((from_box == 0u) ? 44 : 42);
	if (from_box != 0u)
	{
		player->hit_influence_b_pending = from_box;
		cycles(12);
	}
	const uint8_t given = ram_ptr<struct actor>(pointer_to(attacker))->hit_influence_b_given;
	cycles((given == 0u) ? 22 : 20);
	if (given != 0u)
	{
		player->hit_influence_b_pending = given;
		cycles(12);
	}
	cycles(16);
}

/* Reaction 0x0E: 0x10 in the air; blocked, the block's; else 0x0E. */
void player_methods::reaction_pending_0e(rom_ptr<struct anim_record> anim_record)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 20);
	if (air != 0u)
	{
		reaction_pending_10();
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		player->hit_reaction_pending = 0xEu;
		cycles(32);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reaction 0x10 (and any reaction in the air that becomes it): 0x10. */
void player_methods::reaction_pending_10(void)
{
	player->hit_reaction_pending = 0x10u;
	cycles(32);
}

/* Reaction 0x12: blocked, the block's; else 0x12. */
void player_methods::reaction_pending_12(rom_ptr<struct anim_record> anim_record)
{
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		player->hit_reaction_pending = 0x12u;
		cycles(32);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reactions 0x14 and 0x28: 0x12 in the air; blocked, the block's; else influence a 3 and influence b. 'attacker' the
   attacker's address (the original's A6). */
void player_methods::reaction_pending_14(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 24);
	if (air != 0u)
	{
		player->hit_reaction_pending = 0x12u;
		cycles(32);
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		player->hit_influence_a_pending = 3u;
		cycles(26);
		hit_influence_b_pending_set(hitbox, attacker);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reactions 0x16, 0x2C and 0x38: 0x12 in the air; blocked, the block's; else influence a 1 and influence
   b. 'attacker' the attacker's address (the original's A6). */
void player_methods::reaction_pending_16(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 24);
	if (air != 0u)
	{
		player->hit_reaction_pending = 0x12u;
		cycles(32);
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		player->hit_influence_a_pending = 1u;
		cycles(26);
		hit_influence_b_pending_set(hitbox, attacker);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reaction 0x40: as 0x14's but for the air test's charges. 'attacker' the attacker's address (the original's A6). */
void player_methods::reaction_pending_40(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 20);
	if (air != 0u)
	{
		player->hit_reaction_pending = 0x12u;
		cycles(32);
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		player->hit_influence_a_pending = 3u;
		cycles(26);
		hit_influence_b_pending_set(hitbox, attacker);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reaction 0x42: in the air 0x44, a juggle hit more; else 0x38, and blocked the block's, or influence a 1
   and influence b. 'attacker' the attacker's address (the original's A6). */
void player_methods::reaction_pending_42(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 20);
	if (air != 0u)
	{
		player->hit_reaction_pending = 0x44u;
		cycles(26);
		player->juggle_count++;
		cycles(32);
		return;
	}
	player->hit_reaction_pending = 0x38u;
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 38 : 40);
	if (blocked == 0u)
	{
		player->hit_influence_a_pending = 1u;
		cycles(26);
		hit_influence_b_pending_set(hitbox, attacker);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reaction 0x20: 0x12 in the air; blocked, the block's; else it stays. */
void player_methods::reaction_pending_20(rom_ptr<struct anim_record> anim_record)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 20);
	if (air != 0u)
	{
		player->hit_reaction_pending = 0x12u;
		cycles(32);
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		cycles(16);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reactions 0x3E and 0x44: blocked on the ground, the block's; else it stays, a juggle hit more. */
void player_methods::reaction_pending_3e(rom_ptr<struct anim_record> anim_record)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 20);
	if (air != 0u)
	{
		player->juggle_count++;
		cycles(32);
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		player->juggle_count++;
		cycles(32);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reaction 0x1E: 0x10 in the air; blocked, the block's; else it stays. */
void player_methods::reaction_pending_1e(rom_ptr<struct anim_record> anim_record)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 24);
	if (air != 0u)
	{
		reaction_pending_10();
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		cycles(16);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reactions 0x18, 0x1A, 0x1C, 0x22, 0x34, 0x3A and 0x3C (and 0x26 and 0x2E): blocked, the block's; else it
   stays. */
void player_methods::reaction_pending_18(rom_ptr<struct anim_record> anim_record)
{
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		cycles(16);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reactions 0x26 and 0x2E: as 0x18's. */
void player_methods::reaction_pending_26(rom_ptr<struct anim_record> anim_record)
{
	cycles(10);
	reaction_pending_18(anim_record);
}

/* Reactions 0x2A and 0x30: 0x18 in the air; blocked, the block's; else (0x30 where the frame has a stance)
   influence a 3 and influence b. 'attacker' the attacker's address (the original's A6). */
void player_methods::reaction_pending_2a(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 20);
	if (air != 0u)
	{
		player->hit_reaction_pending = 0x18u;
		cycles(32);
		return;
	}
	const uint8_t stance = anim_record->stance;
	cycles((stance != 0u) ? 22 : 20);
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked == 0u)
	{
		if (stance != 0u)
		{
			player->hit_reaction_pending = 0x30u;
			player->hit_influence_a_pending = 3u;
			cycles(42);
		}
		else
		{
			player->hit_influence_a_pending = 3u;
			cycles(26);
		}
		hit_influence_b_pending_set(hitbox, attacker);
		return;
	}
	block_reaction(player, anim_record);
}

/* Reactions 0x32 and 0x36: 0x18 in the air; blocked, the block's; else (0x36 off vulnerability box 0)
   influence a 3 and influence b. 'attacker' the attacker's address (the original's A6). */
void player_methods::reaction_pending_32(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 22 : 20);
	if (air != 0u)
	{
		player->hit_reaction_pending = 0x18u;
		cycles(32);
		return;
	}
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked != 0u)
	{
		block_reaction(player, anim_record);
		return;
	}
	const uint8_t box = collision_vuln_index;
	cycles((box == 0u) ? 22 : 20);
	if (box != 0u)
	{
		player->hit_reaction_pending = 0x36u;
		cycles(16);
	}
	player->hit_influence_a_pending = 3u;
	cycles(26);
	hit_influence_b_pending_set(hitbox, attacker);
}

/* Reaction 0x46: on the ground as 0x2A's; in the air 0x48, then as 0x48's. 'attacker' the attacker's address (the
   original's A6). */
void player_methods::reaction_pending_46(rom_ptr<struct anim_record> anim_record, rom_ptr<struct hitbox> hitbox, uint32_t attacker)
{
	const uint8_t air = player->air_state;
	cycles((air == 0u) ? 22 : 20);
	if (air == 0u)
	{
		reaction_pending_2a(anim_record, hitbox, attacker);
		return;
	}
	player->hit_reaction_pending = 0x48u;
	cycles(16);
	reaction_pending_48(anim_record);
}

/* Reaction 0x48: blocked, the block's; else it stays, a juggle hit more. */
void player_methods::reaction_pending_48(rom_ptr<struct anim_record> anim_record)
{
	const uint8_t blocked = player->hit_landed;
	cycles((blocked != 0u) ? 22 : 24);
	if (blocked != 0u)
	{
		block_reaction(player, anim_record);
		return;
	}
	cycles(10);
	player->juggle_count++;
	cycles(32);
}

/* Reaction 0x24: 0x10 in the air; blocked, the block's; else 0x0C (0x0A where the frame has a stance). The
   attacker's byte +0x90 is set to 0xFF, then (on the ground, where its byte +0x38E is set, or unblocked) 1,
   and 0xFF again for a KO. 'attacker' the attacker's address (the original's A6). */
void player_methods::reaction_pending_24(rom_ptr<struct anim_record> anim_record, uint32_t attacker)
{
	mem_write8(attacker + 0x90u, 0xFFu);
	const uint8_t air = player->air_state;
	cycles((air != 0u) ? 38 : 36);
	if (air != 0u)
	{
		player->hit_reaction_pending = 0x10u;
		cycles(32);
		return;
	}
	const uint8_t flag = mem_read8(attacker + 0x38Eu);
	cycles((flag != 0u) ? 22 : 20);
	if (flag != 0u)
	{
		mem_write8(attacker + 0x90u, 1u);
		const uint8_t blocked = player->hit_landed;
		cycles((blocked != 0u) ? 38 : 36);
		if (blocked != 0u)
		{
			block_reaction(player, anim_record);
			return;
		}
	}
	else
	{
		const uint8_t blocked = player->hit_landed;
		cycles((blocked != 0u) ? 22 : 20);
		if (blocked != 0u)
		{
			block_reaction(player, anim_record);
			return;
		}
		cycles(10);
	}
	mem_write8(attacker + 0x90u, 1u);
	const uint16_t life = player->life;
	cycles((int16_t)life >= 0 ? 38 : 36);
	if ((int16_t)life < 0)
	{
		mem_write8(attacker + 0x90u, 0xFFu);
		cycles(16);
	}
	player->hit_reaction_pending = 0xCu;
	const uint8_t stance = anim_record->stance;
	cycles((stance == 0u) ? 38 : 36);
	if (stance != 0u)
	{
		player->hit_reaction_pending = 0xAu;
		cycles(16);
	}
	cycles(16);
}

/* Spawns the KO effect (object 0x38) for this player, noting it in ko_effect_spawned; variant 1 at a life
   below 0. */
ram_ptr<struct object> player_methods::spawn_hit_ko_effect(ram_ptr<struct object> object)
{
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		ko_effect_spawned = 1u;
		object->active = 1u;
		object->obj_type = OBJ_KO_EFFECT_38;
		object->owner = address_of(player);
		object->spawn_param = 0u;
		const uint16_t life = player->life;
		cycles((int16_t)life >= 0 ? 98 : 96);
		if ((int16_t)life < 0)
		{
			object->variant = 1u;
			cycles(16);
		}
	}
	cycles(16);
	return object;
}

/* Spawns the hit's spark (object 0x20) at the impact point, facing the attacker's way ('owner': a player or
   a projectile), of the hit's strength (variant 3 for a plain block); and for Vega's (CHAR_CLAW: the
   attacker's byte +0x391, a player's character) box with pad's bit 0x40, a second effect (object 0x23,
   variant 8). */
ram_ptr<struct object> player_methods::spawn_hit_effect(rom_ptr<struct hitbox> hitbox, ram_ptr<struct object> object, uint32_t owner)
{
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		cycles(18);
		impact_midpoint();
		object->active = 1u;
		object->obj_type = OBJ_HIT_EFFECT_20;
		object->pos_x = impact_x;
		object->pos_y = impact_y;
		object->owner = owner;
		object->facing = ram_ptr<struct actor>(pointer_to(owner))->facing;
		object->variant = player->hit_strength_pending;
		const uint8_t taken = hit_spawn_taken;
		cycles((taken != 0u) ? 146 : 144);
		if (taken == 0u)
		{
			const uint8_t flags = hit_spawn_flags;
			cycles((flags != 0u) ? 22 : 20);
			if (flags == 0u)
			{
				const uint8_t blocked = player->hit_landed;
				cycles((blocked == 0u) ? 22 : 20);
				if (blocked != 0u)
				{
					object->variant = 3u;
					cycles(32);
					return object;
				}
			}
		}
	}
	const uint8_t character = mem_read8(owner + 0x391u);
	cycles((character != CHAR_CLAW) ? 26 : 24);
	if (character == CHAR_CLAW)
	{
		const uint8_t pad = hitbox->pad;
		cycles((pad & 0x40u) == 0u ? 26 : 24);
		if ((pad & 0x40u) != 0u)
		{
			cycles(18);
			obj8_alloc(ignored, object.address, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				object->active = 1u;
				object->obj_type = OBJ_HIT_EFFECT_23;
				object->variant = 8u;
				object->pos_x = impact_x;
				object->pos_y = impact_y;
				object->owner = owner;
				object->facing = ram_ptr<struct actor>(pointer_to(owner))->facing;
				cycles(120);
			}
		}
	}
	cycles(16);
	return object;
}

/* Spawns a projectile's last hit's spark (object 0x20) at the impact point, facing the projectile's way, of
   the projectile type's variant (spawn_hit_effect_variant_data by its type), or where that is negative variant 6, or 7
   with the projectile's spawn parameter where that is negative. */
ram_ptr<struct object> spawn_hit_effect_variant(ram_ptr<struct object> object, ram_ptr<struct object> projectile)
{
	bool none_free = false;
	uint32_t ignored = 0;

	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		cycles(18);
		impact_midpoint();
		object->active = 1u;
		object->obj_type = OBJ_HIT_EFFECT_20;
		object->facing = projectile->facing;
		object->pos_x = impact_x;
		object->pos_y = impact_y;
		const uint8_t variant = spawn_hit_effect_variant_data[projectile->obj_type];
		object->variant = variant;
		cycles((int8_t)variant >= 0 ? 140 : 138);
		if ((int8_t)variant < 0)
		{
			object->variant = 6u;
			const uint8_t spawn_param = projectile->spawn_param;
			cycles((int8_t)spawn_param >= 0 ? 38 : 36);
			if ((int8_t)spawn_param < 0)
			{
				object->variant = 7u;
				object->spawn_param = projectile->spawn_param;
				cycles(36);
			}
		}
	}
	cycles(16);
	return object;
}

/* The impact point: halfway from box b's centre to box a's. */
void impact_midpoint(void)
{
	impact_x = ((int16_t)(box_a_centre_x - box_b_centre_x) >> 1) + box_b_centre_x;
	impact_y = ((int16_t)(box_a_centre_y - box_b_centre_y) >> 1) + box_b_centre_y;
	cycles(128);
}

/* The hit-confirm step: tests the attack box against each of this player's three vulnerability boxes in
   turn through box_overlap, sets a bit of collision_hit_mask for each hit (keeping its box b centre and its
   depth, made positive) and takes one box of those hit (by the mask: the deeper,
   box 0 at a tie). Hands back zero clear for a hit, zero set for none. 'pick_word' the box pick's dispatch word left over (the
   original's D1). 'depth_x' the last overlap test's depth in x (the original's D2). 'depth_y' the last overlap
   test's depth in y (the original's D3). 'overlapped' 1 when the last overlap test overlapped, else 0 (the
   original's D4). 'box2_record' vulnerability box 2's record (the original's A4). */
void player_methods::pick_vulnerability_box(rom_ptr<struct hitbox> hitbox, ram_ptr<struct object> object, uint32_t &pick_word, uint32_t &depth_x, uint32_t &depth_y, uint32_t &overlapped, uint32_t &box2_record, bool &p_zero)
{
	uint32_t work_x = depth_x;
	uint32_t depth = depth_y;
	bool zero = p_zero;
	uint32_t pick = 0, ignored = 0;

	collision_hit_mask = 0u;
	cycles(34);
	const uint32_t box0 = get_vuln_box0(player, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(18);
		box_overlap(player, hitbox, rom_pointer(box0), object, ignored, work_x, depth, overlapped, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			collision_hit_mask |= 1u;
			vuln_box0_hit_centre = (((uint32_t)box_b_centre_x << 16u) | box_b_centre_y);
			cycles((int16_t)depth >= 0 ? 62 : 60);
			if ((int16_t)depth < 0)
			{
				depth = (uint16_t)(0u - depth);
				cycles(4);
			}
			vuln_box0_hit_depth = depth;
			cycles(12);
		}
	}
	cycles(18);
	const uint32_t box1 = get_vuln_box1(player, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(18);
		box_overlap(player, hitbox, rom_pointer(box1), object, ignored, work_x, depth, overlapped, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			collision_hit_mask |= 2u;
			vuln_box1_hit_centre = (((uint32_t)box_b_centre_x << 16u) | box_b_centre_y);
			cycles((int16_t)depth >= 0 ? 62 : 60);
			if ((int16_t)depth < 0)
			{
				depth = (uint16_t)(0u - depth);
				cycles(4);
			}
			vuln_box1_hit_depth = depth;
			cycles(12);
		}
	}
	cycles(18);
	get_vuln_box2(player, pick, box2_record, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(18);
		box_overlap(player, hitbox, rom_pointer(box2_record), object, pick, work_x, depth, overlapped, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			collision_hit_mask |= 4u;
			box_b_centre_kept = (((uint32_t)box_b_centre_x << 16u) | box_b_centre_y);
			cycles((int16_t)depth >= 0 ? 62 : 60);
			if ((int16_t)depth < 0)
			{
				depth = (uint16_t)(0u - depth);
				cycles(4);
			}
			kept_box_hit_depth = depth;
			cycles(12);
		}
	}
	const uint16_t mask = collision_hit_mask;
	cycles((mask == 0u) ? 22 : 20);
	if (mask == 0u)
		spawn_result_none(zero);
	else
	{
		set_low_word(pick, pick_vulnerability_box_table[(int16_t)(mask * 2u) / 2]);
		cycles(40);
		switch (mask)
		{
		case 0:
			spawn_result_none(zero);
			break;
		case 1:
			vuln_box_pick_0();
			break;
		case 2:
			vuln_box_pick_2();
			break;
		case 3:
			pick = vuln_box_pick_nearer_0_2(pick);
			break;
		case 4:
			vuln_box_pick_4();
			break;
		case 5:
			pick = vuln_box_pick_nearer_0_4(pick);
			break;
		case 6:
			pick = vuln_box_pick_nearer_2_4(pick);
			break;
		case 7:
			pick = vuln_box_pick_nearest(pick);
			break;
		default:
			invalid_jump(pick_vulnerability_box_table_ADDRESS + (int16_t)pick);
		}
		zero = false;
		cycles(20);
	}
	pick_word = pick;
	set_low_word(depth_x, work_x);
	set_low_word(depth_y, depth);
	p_zero = zero;
}

/* Takes a vulnerability box: its index and its kept centre as box b's. */
static void vuln_box_take(uint8_t index, uint32_t centre)
{
	collision_vuln_index = index;
	box_b_centre_x = (uint16_t)(centre >> 16u);
	box_b_centre_y = (uint16_t)centre;
}

/* Takes vulnerability box 0. */
void vuln_box_pick_0(void)
{
	vuln_box_take(0u, vuln_box0_hit_centre);
	cycles(60);
}

/* Takes vulnerability box 2 (the second). */
void vuln_box_pick_2(void)
{
	vuln_box_take(2u, vuln_box1_hit_centre);
	cycles(60);
}

/* Takes vulnerability box 4 (the third). */
void vuln_box_pick_4(void)
{
	vuln_box_take(4u, box_b_centre_kept);
	cycles(60);
}

/* Takes box 'index' (whose depth and centre are given), or box 0 where box 0 is at least as deep. Hands
   back D1 with the other box's depth in its low word. 'pick_word' word whose low word gets the box depth, returned
   (the original's D1). */
static uint32_t vuln_box_pick_or_0(uint32_t pick_word, uint8_t index, uint16_t depth, uint32_t centre)
{
	const uint16_t depth_0 = vuln_box0_hit_depth;
	set_low_word(pick_word, depth);
	vuln_box_take(index, centre);
	cycles((depth_0 < (uint16_t)pick_word) ? 82 : 80);
	if ((uint16_t)pick_word <= depth_0)
	{
		vuln_box_take(0u, vuln_box0_hit_centre);
		cycles(44);
	}
	cycles(16);
	return pick_word;
}

/* Takes box 2, or box 0 where box 0 is at least as deep. 'pick_word' pick word handed through (the original's D1). */
uint32_t vuln_box_pick_nearer_0_2(uint32_t pick_word)
{
	return vuln_box_pick_or_0(pick_word, 2u, vuln_box1_hit_depth, vuln_box1_hit_centre);
}

/* Takes box 4, or box 0 where box 0 is at least as deep. 'pick_word' pick word handed through (the original's D1). */
uint32_t vuln_box_pick_nearer_0_4(uint32_t pick_word)
{
	return vuln_box_pick_or_0(pick_word, 4u, kept_box_hit_depth, box_b_centre_kept);
}
