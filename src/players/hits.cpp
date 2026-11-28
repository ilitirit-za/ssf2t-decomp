/**
 *    Name:        players/hits.cpp
 *    Description: throws, hit application, damage, stun, the players' placement
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the players' shared code for what lands: a throw's attempt
 *    and the thrown player's softening of it, the appliers of a hit (its effect, its sound, the damage taken from
 *    life, the knock-out and the stun), the damage tables, the players' places and setup at a match's start and the
 *    held player's place in a throw. The game's 68000 program, decompiled into C++ and maintained
 *    by hand.
 */
#include "game.h"

namespace
{
/* A throw attempt's answer: 1 (the zero flag clear) when it connects, 0 (the zero flag set) when not, handed back
   (the original's D0). */
uint32_t throw_answer(uint32_t connects, bool &p_zero, bool &p_negative)
{
	p_negative = false;
	p_zero = connects == 0u;
	cycles(20);
	return connects;
}

/* The player is dizzied: one more dizzy, its timeout and stun points back to 0. */
void make_dizzy(ram_ptr<struct player> player)
{
	player->dizzy_count++;
	player->dizzy_flag = 1u;
	player->dizzy_timeout = 0u;
	player->stun_points = 0u;
	cycles(64);
}
}

/* throw_attempt_plain with the throw mode 1 (the test only: nothing happens when it connects). 'throw_move' the move
   whose throw box is loaded (the original's D0). 'sound_id' throw box, then the throw sound word (the original's
   D1). 'sound_pan' throw sound pan (the original's D2). 'third' opponent throwable top, then the sound third
   longword (the original's D3). 'throw_reach' throw reach in the low word (the original's D4). 'saved_pointer'
   pointer kept across the attempt (the original's A0). */
uint32_t player_methods::throw_attempt(uint32_t throw_move, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	throw_mode = 1u;
	cycles(26);
	return throw_attempt_plain(throw_move, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
}

/* Loads the throw box for move d0 and attempts the throw (mode 0) with d6 = 1: the opponent may be in the air.
   'throw_kind' throw move in; 1 when the throw connects, 0 when not, out (the original's D0). 'sound_id' throw box,
   then the throw sound word (the original's D1). 'sound_pan' throw sound pan (the original's D2). 'third' opponent
   throwable top, then the sound third longword (the original's D3). 'throw_reach' throw reach in the low word (the
   original's D4). 'saved_pointer' pointer kept across the attempt (the original's A0). */
uint32_t player_methods::throw_attempt_air_ok(uint32_t &throw_kind, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero, bool &p_negative)
{
	const uint8_t move = (uint8_t)throw_kind;
	throw_mode = 0u;
	cycles(36);
	uint32_t sound_id = load_throw_box(move);
	cycles(14);
	throw_kind = throw_attempt_body(1u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero, p_negative);
	return sound_id;
}

/* throw_attempt_plain with the throw mode 0, unless the player's throws are refused (d0 = 0, the zero flag set).
   'throw_kind' the throw's move in; 1 when the throw connects, 0 when not, out (the original's D0). 'sound_id' the
   throw box loaded, then the throw sound's word (the original's D1). 'sound_pan' the throw sound's pan (the
   original's D2). 'third' the opponent's throwable top, then the sound's third longword (the original's D3).
   'throw_reach' the throw's reach in the low word (the original's D4). 'saved_pointer' kept across the attempt (the
   original's A0). 'kept_pointer' kept across the throw's sound request (the original's A4). */
void player_methods::throw_attempt_grounded(uint32_t &throw_kind, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	uint32_t reach_word = throw_reach;

	const uint8_t throw_refused = player->throw_refused;
	cycles((throw_refused != 0u) ? 22 : 24);
	if (throw_refused != 0u)
	{
		p_zero = true;
		throw_kind = 0u;
		cycles(20);
		return;
	}
	throw_mode = 0u;
	cycles(16);
	sound_id = throw_attempt_plain(throw_kind, sound_pan, third, reach_word, saved_pointer, kept_pointer, p_zero);
	set_low_word(throw_reach, reach_word);
}

/* Loads the throw box for move d0 and attempts the throw with d6 = 0: not on an opponent in the air. 'throw_kind'
   throw move in; 1 when the throw connects, 0 when not, out (the original's D0). 'sound_id' throw box, then the
   throw sound word (the original's D1). 'sound_pan' throw sound pan (the original's D2). 'third' opponent throwable
   top, then the sound third longword (the original's D3). 'throw_reach' throw reach in the low word (the original's
   D4). 'saved_pointer' pointer kept across the attempt (the original's A0). */
uint32_t player_methods::throw_attempt_plain(uint32_t &throw_kind, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t move = (uint8_t)throw_kind;
	bool negative = false;

	cycles(20);
	uint32_t sound_id = load_throw_box(move);
	cycles(4);
	throw_kind = throw_attempt_body(0u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero, negative);
	return sound_id;
}

/* Whether the player's throw connects (d0 = 1, the zero flag clear) or not (d0 = 0, the zero flag set): neither
   player hit, out of life or in a throw, the opponent not thrown, not hit (unless its dizziness is suppressed),
   on the ground unless air_ok, vulnerable and in the throw box. In the throw mode 0 a connecting throw starts:
   the throw flags, the first attack's win quote, the opponent's dizzy suppression taken up, the difficulty event
   and the sound. 'sound_id' throw box, then the throw sound word (the original's D1). 'sound_pan' throw sound pan
   (the original's D2). 'third' opponent throwable top, then the sound third longword (the original's D3).
   'throw_reach' throw reach in the low word (the original's D4). 'saved_pointer' pointer kept across the attempt
   (the original's A0). */
uint32_t player_methods::throw_attempt_body(uint8_t air_ok, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero, bool &p_negative)
{
	throw_attacker_index = player->index;
	const uint8_t throw_lockout = player->throw_lockout;
	cycles((throw_lockout != 0u) ? 42 : 44);
	if (throw_lockout != 0u)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled != 0u) ? 22 : 20);
	if (human_controlled == 0u)
	{
		const uint8_t service = frame_service_counter;
		cycles((service != 0u) ? 22 : 24);
		if (service != 0u)
		{
			return throw_answer(0u, p_zero, p_negative);
		}
	}
	const uint8_t hit_landed = player->hit_landed;
	cycles((hit_landed != 0u) ? 22 : 24);
	if (hit_landed != 0u)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint16_t life = player->life;
	cycles((int16_t)life < 0 ? 22 : 24);
	if ((int16_t)life < 0)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint16_t life_backup = player->life_backup;
	cycles((life != life_backup) ? 22 : 24);
	if (life != life_backup)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	const uint8_t opponent_hit_landed = opponent->hit_landed;
	cycles((opponent_hit_landed != 0u) ? 34 : 36);
	if (opponent_hit_landed != 0u)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint16_t opponent_life = opponent->life;
	cycles((int16_t)opponent_life < 0 ? 22 : 24);
	if ((int16_t)opponent_life < 0)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint16_t opponent_life_backup = opponent->life_backup;
	cycles((opponent_life != opponent_life_backup) ? 22 : 24);
	if (opponent_life != opponent_life_backup)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint8_t obj_status = opponent->obj_status;
	cycles((obj_status == 0u) ? 22 : 24);
	if (obj_status == 0u)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint8_t state = opponent->state;
	cycles((state == PLAYER_THROWN) ? 26 : 28);
	if (state == PLAYER_THROWN)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint8_t dizzy_suppress_pending = opponent->dizzy_suppress_pending;
	cycles((dizzy_suppress_pending != 0u) ? 22 : 20);
	if (dizzy_suppress_pending == 0u)
	{
		const uint8_t state_again = opponent->state;
		cycles((state_again == PLAYER_HIT) ? 26 : 28);
		if (state_again == PLAYER_HIT)
		{
			return throw_answer(0u, p_zero, p_negative);
		}
	}
	cycles((air_ok != 0u) ? 14 : 16);
	if (air_ok == 0u)
	{
		const uint8_t air_state = opponent->air_state;
		cycles((air_state != 0u) ? 22 : 24);
		if (air_state != 0u)
		{
			return throw_answer(0u, p_zero, p_negative);
		}
	}
	const uint8_t throw_state_a = opponent->throw_state_a;
	cycles((throw_state_a != 0u) ? 22 : 24);
	if (throw_state_a != 0u)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const rom_ptr<struct anim_record> anim_record = rom_pointer(opponent->anim_ptr);
	const uint8_t vuln_box0 = anim_record->vuln_box0;
	cycles((vuln_box0 != 0u) ? 38 : 36);
	if (vuln_box0 == 0u)
	{
		const uint8_t vuln_box1 = anim_record->vuln_box1;
		cycles((vuln_box1 != 0u) ? 22 : 20);
		if (vuln_box1 == 0u)
		{
			const uint8_t vuln_box2 = anim_record->vuln_box2;
			cycles((vuln_box2 == 0u) ? 22 : 24);
			if (vuln_box2 == 0u)
			{
				return throw_answer(0u, p_zero, p_negative);
			}
		}
	}
	const uint8_t throw_state_c = opponent->throw_state_c;
	cycles((throw_state_c != 0u) ? 22 : 24);
	if (throw_state_c != 0u)
	{
		return throw_answer(0u, p_zero, p_negative);
	}
	const uint8_t throw_state_b = opponent->throw_state_b;
	cycles((throw_state_b != 0u) ? 22 : 24);
	if (throw_state_b != 0u)
	{
		return throw_answer(0u, p_zero, p_negative);
	}

	/* the throw box's x against the opponent's body (its body offset when it has one) */
	uint16_t box_x = player->throw_box_x;
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 34 : 32);
	if (facing != FACING_LEFT)
	{
		box_x = (uint16_t)(0u - box_x);
		cycles(4);
	}
	box_x += player->pos_x;
	uint16_t body_x = (uint16_t)opponent->pos_x;
	const uint8_t body_offset_on = opponent->body_offset_on;
	cycles((body_offset_on == 0u) ? 46 : 44);
	if (body_offset_on != 0u)
	{
		body_x = opponent->body_offset_x;
		const uint8_t opponent_facing = opponent->facing;
		cycles((opponent_facing != FACING_LEFT) ? 34 : 32);
		if (opponent_facing == FACING_LEFT)
		{
			body_x = (uint16_t)(0u - body_x);
			cycles(4);
		}
		body_x += opponent->pos_x;
		cycles(12);
	}
	uint16_t reach = (uint16_t)(player->throw_box_w + (uint16_t)(opponent->throwable_box >> 16u));
	const uint16_t x_into = (uint16_t)(box_x - body_x + reach);
	reach = (uint16_t)(reach * 2u);
	cycles((reach < x_into) ? 50 : 52);
	if (reach < x_into)
	{
		const uint32_t answer = throw_answer(0u, p_zero, p_negative);
		set_low_word(throw_reach, reach);
		return answer;
	}
	/* and its y */
	set_low_word(third, (uint16_t)opponent->pos_y);
	set_low_word(third, third + (uint16_t)opponent->throwable_box);
	reach = player->throw_box_h;
	const uint16_t y_into = (uint16_t)(player->pos_y + player->throw_box_y - third + reach);
	reach = (uint16_t)(reach * 2u);
	cycles((reach < y_into) ? 86 : 88);
	if (reach < y_into)
	{
		const uint32_t answer = throw_answer(0u, p_zero, p_negative);
		set_low_word(throw_reach, reach);
		return answer;
	}
	const uint8_t test_only = throw_mode;
	cycles((test_only != 0u) ? 22 : 24);
	if (test_only != 0u)
	{
		const uint32_t answer = throw_answer(1u, p_zero, p_negative);
		set_low_word(throw_reach, reach);
		return answer;
	}

	/* the throw starts */
	const uint8_t attack_done = first_attack_done;
	first_attack_done = 1u;
	cycles((attack_done != 0u) ? 42 : 40);
	if (attack_done == 0u)
	{
		player->win_quote = 2u;
		player->win_quote_sub = 0u;
		cycles(32);
	}
	opponent->ko_record_kind = 0u;
	opponent->draw_offset_x = 0u;
	player->throw_flag = 1u;
	opponent->throw_flag = 0xFFu;
	opponent->throw_soften_window = 0u;
	opponent->throw_softened = 0u;
	player->attack_flag = 0u;
	opponent->attack_flag = 0u;
	opponent->special_cancel = 0u;
	opponent->special_cancel_b = 0u;
	opponent->body_offset_on = 0u;
	player->throw_attempts++;
	opponent->dizzy_suppress = opponent->dizzy_suppress_pending;
	opponent->dizzy_suppress_b = opponent->dizzy_suppress_b_pending;
	opponent->dizzy_suppress_pending = 0u;
	opponent->dizzy_suppress_b_pending = 0u;
	opponent->sprite_trails = 0u;
	throw_hold_mask |= shl32(1u, (int)(player->index & 7u));
	throw_saved_a0 = saved_pointer;
	cycles(342);
	sound_id = throw_difficulty_event(sound_id);
	cycles(18);
	sound_req_ff02(player, sound_id, sound_pan, third, kept_pointer);
	saved_pointer = throw_saved_a0;
	cycles(16);
	const uint32_t answer = throw_answer(1u, p_zero, p_negative);
	set_low_word(throw_reach, reach);
	return answer;
}

/* Polled on the player being thrown, once a frame for fourteen frames: a human softens the throw (throw_softened)
   with a direction held and a punch or kick pressed; the computer once, by a random bit of its strength level's
   chances (0x245374, in regions 4, 6 and 8 0x2453F4). Not for a human old character, nor while the opponent's
   byte +0x2BF is set. The return is 'input_word' (the chances when the computer drew). 'input_word' word whose low word gets
   the held direction, returned (the original's D2). */
uint32_t player_methods::poll_throw_soften(uint32_t input_word)
{
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 20);
	if (human_controlled != 0u)
	{
		const uint8_t char_old = player->char_old;
		cycles((char_old != 0u) ? 22 : 24);
		if (char_old != 0u)
		{
			cycles(16);
			return input_word;
		}
	}
	const uint8_t opponent_2bf = mem_read8((int16_t)player->opponent + 0x2BFu);
	cycles((opponent_2bf != 0u) ? 34 : 32);
	if (opponent_2bf != 0u)
	{
		cycles(16);
		return input_word;
	}
	const uint8_t window = player->throw_soften_window;
	cycles((window >= 0xEu) ? 26 : 24);
	if (window >= 0xEu)
	{
		cycles(16);
		return input_word;
	}
	const uint8_t throw_softened = player->throw_softened;
	cycles((throw_softened != 0u) ? 22 : 20);
	if (throw_softened != 0u)
	{
		cycles(16);
		return input_word;
	}
	const uint8_t human_again = player->human_controlled;
	cycles((human_again == 0u) ? 22 : 20);
	if (human_again != 0u)
	{
		player->throw_soften_window++;
		const uint16_t pressed = ~player->prev_input & player->curr_input;
		set_low_word(input_word, player->curr_input);
		const uint16_t direction = input_word & 3u;
		set_low_word(input_word, direction);
		cycles((direction == 0u) ? 74 : 72);
		if (direction == 0u)
		{
			cycles(16);
			return input_word;
		}
		const uint16_t attack = pressed & 0x660u;
		cycles((attack == 0u) ? 18 : 16);
		if (attack == 0u)
		{
			cycles(16);
			return input_word;
		}
		player->throw_softened = 1u;
		cycles(16);
		cycles(16);
		return input_word;
	}

	/* the computer: one draw */
	player->throw_soften_window = 0x10u;
	const uint16_t level_x4 = (uint16_t)((uint32_t)player->strength_level << 2);
	uint32_t chances_table = 0x245374u;
	bool other_table = false;
	const uint16_t region_1 = region;
	cycles((region_1 == 4u) ? 76 : 74);
	if (region_1 == 4u)
		other_table = true;
	else
	{
		const uint16_t region_2 = region;
		cycles((region_2 == 8u) ? 26 : 24);
		if (region_2 == 8u)
			other_table = true;
		else
		{
			const uint16_t region_3 = region;
			cycles((region_3 != 6u) ? 26 : 24);
			other_table = region_3 == 6u;
		}
	}
	if (other_table)
	{
		chances_table = 0x2453F4u;
		cycles(12);
	}
	const uint32_t chances = DATA32(chances_table + (int16_t)level_x4);
	cycles(36);
	uint32_t ignored = 0;
	bool ignored_zero = false;
	const uint32_t random = rng(ignored, ignored_zero);
	const uint32_t drawn_bit = shl32(1u, (int)(random & 0x1Fu));
	cycles((chances & drawn_bit) == 0u ? 24 : 22);
	if ((chances & drawn_bit) != 0u)
	{
		player->throw_softened = 1u;
		cycles(16);
	}
	cycles(16);
	return chances;
}

/* One of the two hit appliers the characters' throws use, the one that stops at the life's clamp: the opponent
   held, the hit effect (variant effect_variant at the player's place + d4, d5), the hit's sound (d6), the pending
   damage class taken up, the damage (short or full scaling) taken from the opponent's life (not after the round
   is won, over the link's no-damage or in the ending's fight), and the life clamped to 0 when it went below.
   'offset_y' the hit effect's y offset from the player (the original's D5). 'sounds' the hit's sound pair (the
   original's D6). 'sound_id' hit sound word, then the spawn request argument (the original's D1). 'sound_pan' hit
   sound pan, then the damage class (the original's D2). 'effect_variant' hit effect variant, also the third sound
   word (the original's D3). 'damage' effect x offset in, the damage dealt out (the original's D4). */
uint32_t player_methods::hit_apply_effect(uint16_t offset_y, uint32_t sounds, uint32_t &sound_pan, uint32_t &effect_variant, uint32_t &damage, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	damage_full_scaling = 0u;
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	opponent->being_held = 1u;
	player->hitfreeze_counter = 0xCu;
	cycles(78);
	bool none_free = false;
	obj8_alloc(new_free_sp, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_HIT_EFFECT_20;
		object->variant = effect_variant;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->pos_x += damage;
		object->pos_y += offset_y;
		object->owner = address_of(player);
		object->facing = opponent->facing;
		cycles(148);
	}
	cycles(18);
	uint32_t sound_id = hit_sound_request(sounds, sound_pan, effect_variant, object.address);
	const uint8_t pending_damage_class = player->pending_damage_class;
	cycles((int8_t)pending_damage_class < 0 ? 22 : 20);
	if ((int8_t)pending_damage_class >= 0)
	{
		set_low_byte(sound_pan, player->pending_damage_class);
		player->pending_damage_class = 0xFFu;
		cycles(28);
	}
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 20);
	if (winner == 0u)
	{
		uint32_t spawn_entry = 0;
		const uint8_t full_scaling = damage_full_scaling;
		cycles((full_scaling == 0u) ? 22 : 20);
		if (full_scaling == 0u)
		{
			cycles(18);
			player_methods(opponent).damage_calc_short(player, sound_id, sound_pan, damage, spawn_entry);
		}
		else
		{
			cycles(18);
			player_methods(opponent).damage_calc_full(player, sound_id, sound_pan, effect_variant, damage, spawn_entry);
			cycles(10);
		}
		const uint8_t final_round = final_round_reached;
		cycles((final_round != 0u) ? 22 : 20);
		if (final_round == 0u)
		{
			const uint16_t task_entry = (uint16_t)spawn_entry;
			sound_id = player->index;
			cycles(38);
			spawn_request_post(task_entry, (uint16_t)sound_id, sound_pan, object.address);
		}
		const uint8_t no_damage = linked_no_damage;
		cycles((no_damage != 0u) ? 22 : 20);
		if (no_damage == 0u)
		{
			const uint8_t in_ending = ending_fight;
			cycles((in_ending != 0u) ? 22 : 20);
			if (in_ending == 0u)
			{
				opponent->life -= damage;
				opponent->life_backup -= damage;
				cycles(32);
			}
		}
	}
	const uint16_t life = opponent->life;
	cycles((int16_t)life < 0 ? 22 : 20);
	if ((int16_t)life < 0)
	{
		opponent->life = 0u;
		opponent->life_backup = 0u;
		cycles(52);
	}
	else
		cycles(20);
	p_object = object;
	return sound_id;
}

/* The other of the two, the one that knocks out: as hit_apply_effect (always the short scaling), and when the
   opponent's life went below 0 it is set to 0xFFFF, the KO effect spawns and the opponent is put in its knock-out
   (the zero flag clear; set when the opponent lives). 'offset_y' the hit effect's y offset from the player (the
   original's D5). 'sounds' the hit's sound pair (the original's D6). 'sound_id' hit sound word, then the spawn
   request argument (the original's D1). 'sound_pan' hit sound pan, then the damage class (the original's D2).
   'damage' effect x offset and the damage dealt (the original's D4). 'effect_variant' the hit effect's variant, also
   the third sound word. */
uint32_t player_methods::hit_apply_ko(uint16_t offset_y, uint32_t sounds, uint32_t &sound_pan, uint32_t &damage, uint32_t &new_free_sp, uint32_t &effect_variant, ram_ref<struct object> p_object, bool &p_zero)
{
	uint32_t sound_id = 0;
	ram_ptr<struct object> object = p_object;

	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	opponent->being_held = 1u;
	player->hitfreeze_counter = 0xCu;
	cycles(62);
	bool none_free = p_zero;
	obj8_alloc(new_free_sp, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_HIT_EFFECT_20;
		object->variant = effect_variant;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->pos_x += damage;
		object->pos_y += offset_y;
		object->owner = address_of(player);
		object->facing = opponent->facing;
		cycles(148);
	}
	cycles(18);
	sound_id = hit_sound_request(sounds, sound_pan, effect_variant, object.address);
	const uint8_t pending_damage_class = player->pending_damage_class;
	cycles((int8_t)pending_damage_class < 0 ? 22 : 20);
	if ((int8_t)pending_damage_class >= 0)
	{
		set_low_byte(sound_pan, player->pending_damage_class);
		player->pending_damage_class = 0xFFu;
		cycles(28);
	}
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 20);
	if (winner == 0u)
	{
		uint32_t spawn_entry = 0;
		cycles(18);
		player_methods(opponent).damage_calc_short(player, sound_id, sound_pan, damage, spawn_entry);
		const uint8_t final_round = final_round_reached;
		cycles((final_round != 0u) ? 22 : 20);
		if (final_round == 0u)
		{
			const uint16_t task_entry = (uint16_t)spawn_entry;
			sound_id = player->index;
			cycles(38);
			spawn_request_post(task_entry, (uint16_t)sound_id, sound_pan, object.address);
		}
		const uint8_t no_damage = linked_no_damage;
		cycles((no_damage != 0u) ? 22 : 24);
		if (no_damage == 0u)
		{
			const uint8_t in_ending = ending_fight;
			cycles((in_ending != 0u) ? 22 : 20);
			if (in_ending == 0u)
			{
				opponent->life -= damage;
				opponent->life_backup -= damage;
				cycles(32);
			}
		}
	}
	const uint16_t life = opponent->life;
	cycles((int16_t)life < 0 ? 22 : 20);
	if ((int16_t)life >= 0)
	{
		cycles(20);
		p_object = object;
		p_zero = true;
		return sound_id;
	}
	opponent->life = 0xFFFFu;
	opponent->life_backup = 0xFFFFu;
	const uint8_t result = (uint8_t)damage_result;
	cycles((int8_t)result >= 0 ? 54 : 52);
	if ((int8_t)result < 0)
	{
		unread_8df2 = player->index;
		unread_8df2++;
		cycles(36);
	}
	cycles(18);
	spawn_ko_effect(new_free_sp, object);
	cycles(18);
	player_methods(opponent).hit_freeze_and_flags_clear(player);
	opponent->state_phase = 4u;
	opponent->state = PLAYER_STANDING;
	opponent->hit_attacker_facing = player->facing;
	opponent->substate = 0u;
	opponent->state_variant = 0u;
	opponent->attack_flag = 0u;
	opponent->ko_record_kind = 0u;
	opponent->dizzy_suppress_pending = 0u;
	opponent->dizzy_suppress_b_pending = 0u;
	opponent->dizzy_suppress = 0u;
	opponent->dizzy_suppress_b = 0u;
	cycles(176);
	p_object = object;
	p_zero = false;
	return sound_id;
}

/* Requests the hit's sound d6 on the player's side (sound_req_player_saved, the entry 0x007CA0). 'sounds' the sound
   pair to request (the original's D6). 'sound_id' the sound pair posted (the hit's) (the original's D1). 'sound_pan'
   kept across the request (the original's D2). 'third' kept across the request (the original's D3). 'kept_pointer'
   kept across the request (the original's A4). */
uint32_t player_methods::hit_sound_request(uint32_t sounds, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = sounds;
	cycles(14);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* Spawns the KO effect (a class-0x08 object of type 0x38, variant 1) and sets ko_effect_spawned; nothing when no
   object is free. */
void spawn_ko_effect(uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	cycles(18);
	bool none_free = false;
	obj8_alloc(new_free_sp, p_object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		cycles(16);
		return;
	}
	ko_effect_spawned = 1u;
	p_object->active = 1u;
	p_object->obj_type = OBJ_KO_EFFECT_38;
	p_object->variant = 1u;
	p_object->spawn_param = 1u;
	cycles(80);
	cycles(16);
}

/* The thrown player's damage, held back until the throw lands (deferred_damage and its spawn entry): none after
   the round is won, over the link's no-damage or in the ending's fight; when it would empty the life the life is
   set to 0xFFFF, the spawn request posted at once and the KO effect spawned. 'spawn_arg' the damage calculation's
   leftover, then the KO spawn request's argument (the other player's index) (the original's D1). 'hit_class' the
   damage class in, the spawn ring's cursor out (the original's D2). 'alloc_scratch' what the KO effect's allocation
   leaves (the original's A0). 'effect_object' the KO effect's object (the spawn ring's address meanwhile) (the
   original's A4). */
void player_methods::throw_damage_defer(ram_ptr<struct player> player_2, uint32_t &spawn_arg, uint32_t &hit_class, uint32_t &p_deferred_damage, uint32_t &alloc_scratch, uint32_t &effect_object)
{
	uint32_t class_word = hit_class;
	const auto no_damage = [&]() {
		player->deferred_damage = 0u;
		player->deferred_damage_spawn = 0u;
		cycles(48);
		set_low_word(hit_class, class_word);
	};

	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 24);
	if (winner != 0u)
	{
		no_damage();
		return;
	}
	cycles(18);
	uint32_t spawn_entry = 0;
	damage_calc_short(player_2, spawn_arg, class_word, p_deferred_damage, spawn_entry);
	player->deferred_damage = p_deferred_damage;
	player->deferred_damage_spawn = spawn_entry;
	const uint8_t linked = linked_no_damage;
	cycles((linked != 0u) ? 46 : 44);
	if (linked != 0u)
	{
		no_damage();
		return;
	}
	const uint8_t in_ending = ending_fight;
	cycles((in_ending != 0u) ? 22 : 24);
	if (in_ending != 0u)
	{
		no_damage();
		return;
	}
	const uint16_t life_after = player->life - p_deferred_damage;
	cycles((int16_t)life_after >= 0 ? 26 : 24);
	if ((int16_t)life_after >= 0)
	{
		cycles(16);
		set_low_word(hit_class, class_word);
		return;
	}
	player->life = 0xFFFFu;
	player->deferred_damage = 0u;
	const uint8_t final_round = final_round_reached;
	cycles((final_round != 0u) ? 54 : 52);
	if (final_round == 0u)
	{
		spawn_arg = player->index;
		spawn_arg = spawn_arg ^ 1u;
		const uint16_t task_entry = player->deferred_damage_spawn;
		cycles(54);
		spawn_request_post(task_entry, (uint16_t)spawn_arg, class_word, effect_object);
	}
	cycles(10);
	spawn_ko_effect(alloc_scratch, effect_object);
	set_low_word(hit_class, class_word);
}

/* damage_calc, then lowered by the low life table (damage_calc_low_life) of the player 'attacker' (the
   original's A6) hits. 'leftover_word' the calculation's leftover word (the original's D1). 'hit_class' the damage
   class in, the calculation's leftover out (the original's D2). 'damage' the damage to the life (the original's D4).
   'spawn_task' the spawn request's entry for the damage (the original's D5). */
void player_methods::damage_calc_short(ram_ptr<struct player> attacker, uint32_t &leftover_word, uint32_t &hit_class, uint32_t &damage, uint32_t &spawn_task)
{
	uint32_t class_word = hit_class;
	uint32_t leftover = 0, spawn_entry = 0;

	cycles(18);
	damage_calc(attacker, leftover, class_word, damage, spawn_entry);
	cycles(10);
	damage = player_methods(attacker).damage_calc_low_life(damage);
	set_low_word(leftover_word, leftover);
	set_low_word(hit_class, class_word);
	set_low_word(spawn_task, spawn_entry);
}

/* Turns the damage class d2 (kept in damage_result; bit 7 picks the other spawn entries) into an amount of life
   in 'damage_word' and the spawn request's entry in 'spawn_word' (damage_class_word too). Classes from 0x20 on are by the victim's life
   (0x24EA98: a fixed amount at or under a low mark, another at or over a high one, a shift of the life between);
   the others by class and the attacker's strength level (0x24E834, in regions 2, 4, 6 and 8 0x24E614).
   'leftover_word' low word gets the leftover class or shift word (the original's D1). 'hit_class' damage class in;
   low word gets the leftover class (the original's D2). 'damage_word' low word gets the damage amount (the
   original's D4). 'spawn_word' low word gets the spawn request entry (the original's D5). */
void player_methods::damage_calc(ram_ptr<struct player> player_2, uint32_t &leftover_word, uint32_t &hit_class, uint32_t &damage_word, uint32_t &spawn_word)
{
	uint16_t class_index = (uint16_t)hit_class;
	uint16_t leftover = 0, damage = 0, spawn_entry = 0;

	damage_result = class_index;
	class_index &= 0x3Fu;
	cycles((class_index >= 0x20u) ? 38 : 36);
	if (class_index >= 0x20u)
	{
		class_index -= 0x20u;
		const uint16_t class_x2 = (uint16_t)(class_index * 2u);
		spawn_entry = TABLE16(strike_damage_base_hit_spawn_req, (uint32_t)(int16_t)class_x2);
		damage_class_word = spawn_entry;
		leftover = damage_result;
		cycles((leftover & 0x80u) == 0u ? 86 : 84);
		if ((leftover & 0x80u) != 0u)
		{
			damage_class_word = TABLE16(strike_damage_base_data_2, (uint32_t)(int16_t)class_x2);
			cycles(34);
		}
		bool extend = (class_index >> 12) & 1u;
		class_index = (uint16_t)((uint32_t)class_index << 4);
		const uint32_t row = 0x24EA98u + (int16_t)class_index;
		const uint16_t life = player->life;
		const uint16_t low_mark = DATA16(row + 2u);
		cycles((life <= low_mark) ? 72 : 70);
		if (life <= low_mark)
		{
			damage = DATA16(row + 4u);
			cycles(28);
		}
		else
		{
			const uint16_t high_mark = DATA16(row + 6u);
			cycles((high_mark <= life) ? 22 : 20);
			if (high_mark <= life)
			{
				damage = DATA16(row + 8u);
				cycles(28);
			}
			else
			{
				leftover = DATA16(row);
				cycles((leftover & 0x3Fu) << 1);
				damage = (uint16_t)(player->life - m68k_shift(M68K_ASR, life, leftover & 0x3Fu, extend, 16));
				cycles(50);
			}
		}
	}
	else
	{
		leftover = (uint16_t)class_index;
		class_index = (uint16_t)((uint32_t)class_index << 5);
		uint32_t table = 0x24E834u;
		bool other_table = false;
		const uint16_t region_1 = region;
		cycles((region_1 == 4u) ? 58 : 56);
		if (region_1 == 4u)
			other_table = true;
		else
		{
			const uint16_t region_2 = region;
			cycles((region_2 == 6u) ? 26 : 24);
			if (region_2 == 6u)
				other_table = true;
			else
			{
				const uint16_t region_3 = region;
				cycles((region_3 == 2u) ? 26 : 24);
				if (region_3 == 2u)
					other_table = true;
				else
				{
					const uint16_t region_4 = region;
					cycles((region_4 != 8u) ? 26 : 24);
					other_table = region_4 == 8u;
				}
			}
		}
		if (other_table)
		{
			table = 0x24E614u;
			cycles(12);
		}
		damage = (uint16_t)(int8_t)DATA8(table + class_index + (int16_t)player_2->strength_level);
		leftover = (uint16_t)(leftover * 2u);
		spawn_entry = hit_reactions_strike_damage_base_data[leftover / 2u];
		damage_class_word = spawn_entry;
		class_index = damage_result;
		cycles((class_index & 0x80u) == 0u ? 116 : 114);
		if ((class_index & 0x80u) != 0u)
		{
			damage_class_word = TABLE16(strike_damage_base_data_2, leftover);
			cycles(34);
		}
		cycles(16);
	}
	set_low_word(leftover_word, leftover);
	set_low_word(hit_class, class_index);
	set_low_word(damage_word, damage);
	set_low_word(spawn_word, spawn_entry);
}

/* damage_calc with the full scaling: a random variance (by the row for a hurt player under 0x3C life, else its
   own row), at least 1, lowered by the defender's defence ramp by its strength level (at least 1 again), then by
   the low life table. d1-'third' are kept (damage_saved_d1..'third'). 'leftover_word' leftover word, kept across the scaling
   (the original's D1). 'hit_class' damage class, kept across the scaling (the original's D2). 'third' third word,
   kept across the scaling (the original's D3). 'damage' damage amount, out (the original's D4). 'spawn_word'
   low word gets the spawn request entry (the original's D5). */
void player_methods::damage_calc_full(ram_ptr<struct player> player_2, uint32_t &leftover_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &spawn_word)
{
	uint32_t spawn_entry = 0;

	cycles(18);
	damage_calc(player_2, leftover_word, hit_class, damage, spawn_entry);
	damage_saved_d1 = leftover_word;
	damage_saved_d2 = hit_class;
	damage_saved_d3 = third;
	const ram_ptr<struct player> defender = pointer_to((int16_t)player_2->opponent);
	const uint16_t defence = (uint16_t)(int8_t)mem_read8(defender->defence_ramp_ptr + (int16_t)defender->strength_level);
	uint16_t variance_row = player_2->damage_variance_row_hurt;
	const uint16_t life = player_2->life;
	cycles((life < 0x3Cu) ? 148 : 146);
	if (life >= 0x3Cu)
	{
		variance_row = player_2->damage_variance_row;
		cycles(12);
	}
	cycles(34);
	uint32_t ignored = 0;
	bool ignored_zero = false;
	const uint32_t random = rng(ignored, ignored_zero);
	const uint16_t varied = damage + (int8_t)hit_reactions_strike_damage_variance_data[(uint16_t)(((uint32_t)variance_row << 5) + (random & 0x1Fu))];
	set_low_word(damage, varied);
	cycles((int16_t)varied < 0 ? 56 : 54);
	if ((int16_t)varied < 0)
	{
		damage = 1u;
		cycles(4);
	}
	else
	{
		cycles(varied == 0u ? 10 : 8);
		if (varied == 0u)
		{
			damage = 1u;
			cycles(4);
		}
		else
			cycles(10);
	}
	cycles(mulu_cycles((uint16_t)damage));
	const uint16_t reduction = (uint16_t)(defence * damage) >> 5;
	const uint16_t before = damage;
	set_low_word(damage, before - reduction);
	cycles((before != reduction) ? 68 : 66);
	if (before == reduction)
	{
		damage = 1u;
		cycles(12);
	}
	leftover_word = damage_saved_d1;
	hit_class = damage_saved_d2;
	third = damage_saved_d3;
	cycles(58);
	damage = player_methods(player_2).damage_calc_low_life(damage);
	set_low_word(spawn_word, spawn_entry);
}

/* Lowers the damage d4 when the opponent has under 0x1F life, by the low life table (at least 1). 'damage' the
   damage to lower (the original's D4). */
uint32_t player_methods::damage_calc_low_life(uint32_t damage)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	const uint16_t life = opponent->life;
	cycles((life >= 0x1Fu) ? 38 : 36);
	if (life < 0x1Fu)
	{
		uint16_t reduction = (uint16_t)(int8_t)TABLE8(strike_damage_low_life_data, (uint32_t)(int16_t)opponent->life);
		cycles(mulu_cycles((uint16_t)damage));
		reduction = (uint16_t)(reduction * damage) >> 5;
		const uint16_t before = damage;
		set_low_word(damage, before - reduction);
		cycles((before != reduction) ? 110 : 108);
		if (before == reduction)
		{
			damage = 1u;
			cycles(4);
		}
	}
	cycles(16);
	return damage;
}

/* A throw lands on the opponent: its reaction, the deferred damage, the thrown state and the stun points (unless
   its dizziness is suppressed or it is out of life). Unless dizzy, a softened throw then does half its deferred
   damage now and the opponent goes in the hit state (reaction 0x10) instead. 'hit_class' the damage class in, the
   spawn ring's cursor out (the original's D2). 'damage' the throw's deferred damage (the original's D4).
   'threshold_table' the stun thresholds table the stun count leaves (the original's A0). 'effect_object' the KO
   effect's object, the stun jitter's object (the original's A4). */
void player_methods::hit_apply(uint8_t hit_reaction_major, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &damage, uint32_t &threshold_table, uint32_t &effect_object)
{
	uint32_t class_word = hit_class;

	ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	opponent->hit_reaction_major = hit_reaction_major;
	opponent->hit_attacker_facing = attacker_facing;
	cycles(54);
	player_methods(opponent).throw_damage_defer(player, attacker_facing, class_word, damage, threshold_table, effect_object);
	opponent->state = PLAYER_THROWN;
	opponent->substate = 0u;
	opponent->state_variant = 0u;
	const uint8_t dizzy_suppressed = opponent->dizzy_suppress | opponent->dizzy_suppress_b;
	opponent->dizzy_suppress = 0u;
	opponent->dizzy_suppress_b = 0u;
	cycles((dizzy_suppressed != 0u) ? 118 : 116);
	if (dizzy_suppressed == 0u)
	{
		const uint16_t life = opponent->life;
		cycles((int16_t)life < 0 ? 22 : 20);
		if ((int16_t)life >= 0)
		{
			cycles(18);
			player_methods(opponent).stun_points_accumulate(pointer_to(effect_object), player, attacker_facing, threshold_table);
		}
	}
	const uint8_t dizzy_flag = opponent->dizzy_flag;
	cycles((dizzy_flag != 0u) ? 22 : 20);
	if (dizzy_flag != 0u)
	{
		cycles(10);
		player_methods(opponent).hit_freeze_and_flags_clear(player);
		set_low_word(hit_class, class_word);
		return;
	}
	const uint8_t throw_softened = opponent->throw_softened;
	cycles((throw_softened != 0u) ? 22 : 20);
	if (throw_softened == 0u)
	{
		cycles(10);
		player_methods(opponent).hit_freeze_and_flags_clear(player);
		set_low_word(hit_class, class_word);
		return;
	}
	opponent = pointer_to((int16_t)player->opponent);
	const uint16_t deferred_damage = opponent->deferred_damage;
	cycles((deferred_damage == 0u) ? 34 : 32);
	if (deferred_damage != 0u)
	{
		opponent->deferred_damage = 0u;
		const uint16_t half = deferred_damage >> 1;
		opponent->life -= half;
		opponent->life_backup -= half;
		const uint8_t final_round = final_round_reached;
		cycles((final_round != 0u) ? 78 : 76);
		if (final_round == 0u)
		{
			const uint16_t task_entry = opponent->deferred_damage_spawn;
			attacker_facing = opponent->index;
			cycles(46);
			spawn_request_post(task_entry, (uint16_t)attacker_facing, class_word, effect_object);
		}
	}
	opponent->state = PLAYER_HIT;
	opponent->substate = 0u;
	opponent->state_variant = 0u;
	opponent->hit_reaction_pending = 0x10u;
	opponent->hit_reaction = 0x10u;
	opponent->hit_landed = 0u;
	cycles(106);
	player_methods(opponent).hit_freeze_and_flags_clear(player);
	set_low_word(hit_class, class_word);
}

/* Whether the opponent of player_2 is hit and cornered (the zero flag clear); A6 (p_player) is left on it. */
void opponent_hit_cornered(ram_ptr<struct player> player_2, ram_ref<struct player> p_player, bool &p_zero)
{
	p_player = pointer_to((int16_t)player_2->opponent);
	const uint8_t state = p_player->state;
	cycles((state != PLAYER_HIT) ? 38 : 36);
	if (state != PLAYER_HIT)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	const uint8_t cornered_flag = p_player->cornered_flag;
	cycles((cornered_flag != 0u) ? 22 : 20);
	if (cornered_flag != 0u)
	{
		p_zero = false;
		cycles(20);
		return;
	}
	p_zero = true;
	cycles(20);
}

/* Puts the opponent in the hit state with the reaction 0x10 (0x12 when dizzy), hit from hit_attacker_facing. */
void player_methods::hit_apply_reaction(uint8_t hit_attacker_facing)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	opponent->state = PLAYER_HIT;
	opponent->substate = 0u;
	opponent->state_variant = 0u;
	opponent->hit_reaction_pending = 0x10u;
	opponent->hit_reaction = 0x10u;
	const uint8_t dizzy_flag = opponent->dizzy_flag;
	cycles((dizzy_flag == 0u) ? 114 : 112);
	if (dizzy_flag != 0u)
	{
		opponent->hit_reaction_pending = 0x12u;
		opponent->hit_reaction = 0x12u;
		cycles(32);
	}
	opponent->hit_landed = 0u;
	opponent->hit_attacker_facing = hit_attacker_facing;
	cycles(38);
	player_methods(opponent).hit_freeze_and_flags_clear(player);
}

/* hit_apply_damage_body with the full scaling, bit 6 of the damage class d2 taken into damage_class_bit6. 'offset_y'
   the hit effect's y offset from the player (the original's D5). 'sounds' the hit's sound pair (the original's D6).
   'attacker_facing' the attacker's facing in, the sound and spawn scratch out (the original's D1). 'hit_class' the
   damage class (bit 6 the bit6 variant's flag) (the original's D2). 'effect_variant' the hit effect's variant (the
   original's D3). 'offset_x' the hit effect's x offset in, the damage dealt out (the original's D4).
   'threshold_table' the stun thresholds table the stun count leaves (the original's A0). 'effect_object' the hit
   effect's object, the KO effect's when one is spawned (the original's A4). */
void player_methods::hit_apply_damage_bit6(uint8_t hit_reaction_major, uint16_t offset_y, uint32_t sounds, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &threshold_table, uint32_t &effect_object)
{
	damage_class_bit6 = 0u;
	cycles((hit_class & 0x40u) == 0u ? 36 : 34);
	if ((hit_class & 0x40u) != 0u)
	{
		damage_class_bit6 = 1u;
		hit_class &= ~0x40u;
		cycles(24);
	}
	damage_full_scaling = 1u;
	cycles(26);
	hit_apply_damage_body(hit_reaction_major, offset_y, sounds, attacker_facing, hit_class, effect_variant, offset_x, threshold_table, effect_object);
}

/* hit_apply_damage_body with the short scaling. 'offset_y' the hit effect's y offset from the player (the original's
   D5). 'sounds' the hit's sound pair (the original's D6). 'attacker_facing' the attacker's facing in, the sound and
   spawn scratch out (the original's D1). 'hit_class' the damage class (bit 6 the bit6 variant's flag) (the
   original's D2). 'effect_variant' the hit effect's variant (the original's D3). 'offset_x' the hit effect's x
   offset in, the damage dealt out (the original's D4). 'threshold_table' the stun thresholds table the stun count
   leaves (the original's A0). 'effect_object' the hit effect's object, the KO effect's when one is spawned (the
   original's A4). */
void player_methods::hit_apply_damage(uint8_t hit_reaction_major, uint16_t offset_y, uint32_t sounds, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &threshold_table, uint32_t &effect_object)
{
	damage_class_bit6 = 0u;
	damage_full_scaling = 0u;
	cycles(32);
	hit_apply_damage_body(hit_reaction_major, offset_y, sounds, attacker_facing, hit_class, effect_variant, offset_x, threshold_table, effect_object);
}

/* A special throw's hit on the opponent: its reaction, the hit effect (variant d3 at + d4, d5) and sound (d6), the
   damage (full or short scaling) taken from its life and backup (none after the round is won, over the link's
   no-damage or in the ending's fight), on a lethal one the life at 0xFFFF and the KO effect (the reaction 0x10
   leaves the life at 0 instead), then the thrown state and the stun points. A softened throw, the opponent not
   dizzy and the damage not lethal, gives half the damage back and puts the opponent in the hit state. 'offset_y' the
   hit effect's y offset from the player (the original's D5). 'sounds' the hit's sound pair (the original's D6).
   'sound_id' attacker facing in, then the hit sound word and spawn argument (the original's D1). 'hit_class' damage
   class, also the hit sound pan (the original's D2). 'effect_variant' hit effect variant, also the third sound word
   (the original's D3). 'damage_word' effect x offset in, the damage dealt out (the original's D4). 'threshold_table'
   stun threshold table, also the free-slot stack (the original's A0). 'effect_object' spawned hit effect object (the
   original's A4). */
void player_methods::hit_apply_damage_body(uint8_t hit_reaction_major, uint16_t offset_y, uint32_t sounds, uint32_t &sound_id, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &damage_word, uint32_t &threshold_table, uint32_t &effect_object)
{
	const uint8_t attacker_facing = (uint8_t)sound_id;
	sound_id = 0;

	ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	opponent->hit_reaction_major = hit_reaction_major;
	opponent->hit_attacker_facing = attacker_facing;
	damage_dealt = 0u;
	damage_was_lethal = 0u;
	cycles(86);
	player_methods(opponent).hit_effect((uint8_t)effect_variant, (uint16_t)damage_word, offset_y, player, threshold_table, effect_object);
	cycles(18);
	sound_id = hit_sound_request(sounds, hit_class, effect_variant, effect_object);
	const uint8_t no_damage = linked_no_damage;
	cycles((no_damage != 0u) ? 22 : 24);
	if (no_damage == 0u)
	{
		const uint8_t in_ending = ending_fight;
		cycles((in_ending != 0u) ? 22 : 24);
		if (in_ending == 0u)
		{
			const uint8_t winner = round_winner;
			cycles((winner != 0u) ? 22 : 24);
			if (winner == 0u)
			{
				uint32_t spawn_entry = 0;
				const uint8_t full_scaling = damage_full_scaling;
				cycles((full_scaling == 0u) ? 22 : 20);
				if (full_scaling == 0u)
				{
					cycles(18);
					player_methods(opponent).damage_calc_short(player, sound_id, hit_class, damage_word, spawn_entry);
				}
				else
				{
					cycles(18);
					player_methods(opponent).damage_calc_full(player, sound_id, hit_class, effect_variant, damage_word, spawn_entry);
					cycles(10);
				}
				const uint8_t final_round = final_round_reached;
				cycles((final_round != 0u) ? 22 : 20);
				if (final_round == 0u)
				{
					/* a hit that empties the life posts damage_class_word's entry */
					const uint16_t beyond_life = damage_word - opponent->life;
					cycles((int16_t)beyond_life < 0 ? 22 : 20);
					if ((int16_t)beyond_life >= 0)
					{
						spawn_entry = damage_class_word;
						cycles(12);
					}
					const uint16_t task_entry = (uint16_t)spawn_entry;
					sound_id = player->index;
					cycles(38);
					spawn_request_post(task_entry, (uint16_t)sound_id, hit_class, effect_object);
				}
				damage_dealt = damage_word;
				damage_was_lethal = 0u;
				opponent->life -= damage_word;
				const uint16_t backup_after = opponent->life_backup - damage_word;
				opponent->life_backup = backup_after;
				cycles((int16_t)backup_after >= 0 ? 70 : 68);
				if ((int16_t)backup_after < 0)
				{
					damage_was_lethal = 1u;
					opponent->life = 0xFFFFu;
					opponent->life_backup = 0xFFFFu;
					const uint8_t reaction_major = opponent->hit_reaction_major;
					cycles((reaction_major == 0x10u) ? 74 : 72);
					if (reaction_major == 0x10u)
					{
						opponent->life = 0u;
						opponent->life_backup = 0u;
						cycles(42);
					}
					else
					{
						const uint8_t result = (uint8_t)damage_result;
						cycles((int8_t)result >= 0 ? 22 : 20);
						if ((int8_t)result < 0)
						{
							const uint8_t bit6 = damage_class_bit6;
							cycles((bit6 == 0u) ? 22 : 20);
							if (bit6 != 0u)
							{
								opponent->ko_by_class_bit6 = 1u;
								cycles(16);
							}
							unread_8df2 = player->index;
							unread_8df2++;
							cycles(46);
						}
						cycles(18);
						spawn_ko_effect(threshold_table, effect_object);
					}
				}
			}
		}
	}
	opponent->state = PLAYER_THROWN;
	opponent->substate = 0u;
	opponent->state_variant = 0u;
	const uint8_t dizzy_suppressed = opponent->dizzy_suppress | opponent->dizzy_suppress_b;
	opponent->dizzy_suppress = 0u;
	opponent->dizzy_suppress_b = 0u;
	cycles((dizzy_suppressed != 0u) ? 118 : 116);
	if (dizzy_suppressed == 0u)
	{
		const uint16_t life = opponent->life;
		cycles((int16_t)life < 0 ? 22 : 20);
		if ((int16_t)life >= 0)
		{
			cycles(18);
			player_methods(opponent).stun_points_accumulate(pointer_to(effect_object), player, sound_id, threshold_table);
			const uint8_t dizzy_flag = opponent->dizzy_flag;
			cycles((dizzy_flag != 0u) ? 22 : 20);
			if (dizzy_flag == 0u)
			{
				const uint8_t lethal = damage_was_lethal;
				cycles((lethal != 0u) ? 22 : 20);
				if (lethal == 0u)
				{
					const uint8_t throw_softened = opponent->throw_softened;
					cycles((throw_softened != 0u) ? 22 : 20);
					if (throw_softened == 0u)
					{
						player_methods(opponent).hit_freeze_and_flags_clear(player);
						return;
					}
					opponent = pointer_to((int16_t)player->opponent);
					const uint16_t half = damage_dealt >> 1;
					opponent->life += half;
					opponent->life_backup += half;
					opponent->state = PLAYER_HIT;
					opponent->substate = 0u;
					opponent->state_variant = 0u;
					opponent->hit_reaction_pending = 0x10u;
					opponent->hit_reaction = 0x10u;
					opponent->hit_landed = 0u;
					cycles(170);
					player_methods(opponent).hit_freeze_and_flags_clear(player);
					return;
				}
			}
		}
	}
	player_methods(opponent).hit_freeze_and_flags_clear(player);
}

/* Sets the post-hit timer to 0x1C and clears both players' throw flags, the throw hold mask, player_2's throw
   immunity and this player's attack flag. */
void player_methods::hit_freeze_and_flags_clear(ram_ptr<struct player> player_2)
{
	post_hit_timer = 0x1Cu;
	player_2->throw_immune = 0u;
	throw_hold_mask = 0u;
	player_2->throw_flag = 0u;
	player->throw_flag = 0u;
	player->attack_flag = 0u;
	cycles(112);
}

/* A hit's damage alone: the hit effect and sound, the full scaling's damage taken from the opponent's life (not
   its backup), on a lethal one the KO effect and the life at 0xFFFF, and the stun points; no reaction. 'offset_y'
   the hit effect's y offset from the player (the original's D5). 'sounds' the hit's sound pair (the original's D6).
   'sound_id' hit sound word, then the spawn argument (the original's D1). 'hit_class' damage class, also the hit
   sound pan (the original's D2). 'effect_variant' hit effect variant, also the third sound word (the original's D3).
   'damage' effect x offset in, the damage dealt out (the original's D4). 'threshold_table' stun threshold
   table, also the free-slot stack (the original's A0). 'effect_object' spawned hit effect object (the original's
   A4). */
uint32_t player_methods::hit_apply_damage_only(uint16_t offset_y, uint32_t sounds, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &damage, uint32_t &threshold_table, uint32_t &effect_object)
{
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	cycles(30);
	player_methods(opponent).hit_effect((uint8_t)effect_variant, (uint16_t)damage, offset_y, player, threshold_table, effect_object);
	cycles(18);
	uint32_t sound_id = hit_sound_request(sounds, hit_class, effect_variant, effect_object);
	cycles(18);
	uint32_t spawn_entry = 0;
	player_methods(opponent).damage_calc_full(player, sound_id, hit_class, effect_variant, damage, spawn_entry);
	const uint8_t final_round = final_round_reached;
	cycles((final_round != 0u) ? 22 : 20);
	if (final_round == 0u)
	{
		const uint16_t beyond_life = damage - opponent->life;
		cycles((int16_t)beyond_life < 0 ? 22 : 20);
		if ((int16_t)beyond_life >= 0)
		{
			spawn_entry = damage_class_word;
			cycles(12);
		}
		const uint16_t task_entry = (uint16_t)spawn_entry;
		sound_id = player->index;
		cycles(38);
		spawn_request_post(task_entry, (uint16_t)sound_id, hit_class, effect_object);
	}
	const uint16_t life_after = opponent->life - damage;
	opponent->life = life_after;
	cycles((int16_t)life_after >= 0 ? 26 : 24);
	if ((int16_t)life_after < 0)
	{
		cycles(18);
		spawn_ko_effect(threshold_table, effect_object);
		opponent->life = 0xFFFFu;
		unread_8df2 = player->index;
		unread_8df2++;
		cycles(52);
	}
	const uint8_t dizzy_suppressed = opponent->dizzy_suppress | opponent->dizzy_suppress_b;
	opponent->dizzy_suppress = 0u;
	opponent->dizzy_suppress_b = 0u;
	cycles((dizzy_suppressed != 0u) ? 70 : 68);
	if (dizzy_suppressed == 0u)
	{
		const uint16_t life = opponent->life;
		cycles((int16_t)life < 0 ? 22 : 20);
		if ((int16_t)life >= 0)
		{
			cycles(18);
			player_methods(opponent).stun_points_accumulate(pointer_to(effect_object), player, sound_id, threshold_table);
		}
	}
	cycles(16);
	return sound_id;
}

/* Spawns the hit effect (a class-0x08 object of type 0x20, variant variant) at player_2's place + d4, d5, facing
   as this player; nothing when no object is free. 'offset_x' the x offset from player_2's place (the original's D4).
   'offset_y' the y offset from player_2's place (the original's D5). */
void player_methods::hit_effect(uint8_t variant, uint16_t offset_x, uint16_t offset_y, ram_ptr<struct player> player_2, uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	cycles(18);
	bool none_free = false;
	obj8_alloc(new_free_sp, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_HIT_EFFECT_20;
		object->variant = variant;
		object->pos_x = player_2->pos_x;
		object->pos_y = player_2->pos_y;
		object->pos_x += offset_x;
		object->pos_y += offset_y;
		object->owner = address_of(player_2);
		object->facing = player->facing;
		cycles(148);
	}
	cycles(16);
	p_object = object;
}

/* Adds the hit's stun points (0x0A, with the jitter) and 0x64 to the dizzy timeout, and past the threshold of
   player_2's dizzy threshold index (0x07F1C6; the index steps on) dizzies the player. A player already dizzy is
   dizzied again. 'stun_word' the player's stun points after, in the low word (the original's D1). 'threshold_table'
   the stun thresholds table (the original's A0). */
void player_methods::stun_points_accumulate(ram_ptr<struct object> object, ram_ptr<struct player> player_2, uint32_t &stun_word, uint32_t &threshold_table)
{
	uint16_t stun_points = (uint16_t)stun_word;

	const uint8_t dizzy_flag = player->dizzy_flag;
	cycles((dizzy_flag != 0u) ? 22 : 24);
	if (dizzy_flag != 0u)
		make_dizzy(player);
	else
	{
		stun_increment = 0xAu;
		player->dizzy_timeout += 0x64u;
		cycles(56);
		dizzy_jitter_accum_p1(object, player_2);
		player->stun_points += stun_increment;
		stun_points = player->stun_points;
		threshold_table = stun_points_accumulate_data_ADDRESS;
		const uint16_t threshold = TABLE16(stun_points_accumulate_data, player_2->dizzy_threshold_index);
		cycles((stun_points < threshold) ? 96 : 94);
		if (threshold <= stun_points)
		{
			player_2->dizzy_threshold_index += 2u;
			player_2->dizzy_threshold_index &= 0x1Eu;
			cycles(36);
			make_dizzy(player);
		}
	}
	cycles(16);
	set_low_word(stun_word, stun_points);
}

/* Puts both players at fixed places on the screen: player 1 at screen x + 0x68 facing right, player 2 at + 0x118
   facing left, both at screen y + 0x28; and each one's body span by its character (Akuma's 0x10) from 0x502A.
   (Player 1's previous position snapshot is written with player 2's place over his own, as the original does.) */
void players_place_on_screen(void)
{
	players[0]->pos_x = screen_x;
	players[0]->pos_y = screen_y;
	players[1]->pos_x = screen_x;
	players[1]->pos_y = screen_y;
	players[0]->pos_x += 0x68u;
	players[0]->pos_y += 0x28u;
	players[1]->pos_x += 0x118u;
	players[1]->pos_y += 0x28u;
	players[0]->facing = FACING_RIGHT;
	players[0]->facing_latch = 1u;
	players[1]->facing = FACING_LEFT;
	players[1]->facing_latch = 0u;
	players[0]->prev_pos_x_snapshot = (players[0]->prev_pos_x_snapshot & 0xFFFFu) | ((players[0]->pos_x & 0xFFFFu) << 16u);
	players[0]->prev_pos_y_snapshot = (players[0]->prev_pos_y_snapshot & 0xFFFFu) | ((players[0]->pos_y & 0xFFFFu) << 16u);
	players[0]->prev_pos_x_snapshot = (players[0]->prev_pos_x_snapshot & 0xFFFFu) | ((players[1]->pos_x & 0xFFFFu) << 16u);
	players[0]->prev_pos_y_snapshot = (players[0]->prev_pos_y_snapshot & 0xFFFFu) | ((players[1]->pos_y & 0xFFFFu) << 16u);
	const uint32_t body_spans = 0x502Au;
	uint8_t character = players[0]->character;
	const uint8_t p1_akuma = players[0]->char_akuma;
	cycles((p1_akuma == 0u) ? 346 : 344);
	if (p1_akuma != 0u)
	{
		character = 0x10u;
		cycles(4);
	}
	players[0]->body_span = (int8_t)DATA8(body_spans + (int16_t)(int8_t)character);
	character = players[1]->character;
	const uint8_t p2_akuma = players[1]->char_akuma;
	cycles((p2_akuma == 0u) ? 68 : 66);
	if (p2_akuma != 0u)
	{
		character = 0x10u;
		cycles(4);
	}
	players[1]->body_span = (int8_t)DATA8(body_spans + (int16_t)(int8_t)character);
	cycles(50);
}

/* At a match's start (both players' dispatchers' first arm, after player_match_init): spawns the player's class-0x08
   object of type 0x8F (its list 0xC, 0xE when the slot 0x300 on has its obj_work_81 set). Over the link only while
   net_link_flag_b is set. */
void player_methods::spawn_obj_type_8f(ram_ptr<struct object> object)
{
	bool spawn = true;
	const uint8_t link_active = net_link_active;
	cycles((link_active == 0u) ? 22 : 20);
	if (link_active != 0u)
	{
		const uint8_t link_flag = net_link_flag_b;
		cycles((link_flag == 0u) ? 22 : 20);
		spawn = link_flag != 0u;
	}
	if (spawn)
	{
		cycles(18);
		uint32_t ignored = 0;
		bool none_free = false;
		obj8_alloc(ignored, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = 0x8Fu;
			object->owner = address_of(player);
			object->spawn_param = player->index;
			object->list_index = 0xCu;
			const uint8_t obj_work = OBJECT(address_of(object) + 0x300u)->obj_work_81;
			cycles((obj_work == 0u) ? 102 : 100);
			if (obj_work != 0u)
			{
				object->list_index = 0xEu;
				cycles(16);
			}
		}
	}
	cycles(16);
}

/* A player's setup at a match's start: on screen, its hitboxes and throwable box by its character (Akuma 0x10, as
   the computer 0x23; a human old character + 0x11), Claw's attack records, the life 1 over the link's no-damage
   and in the ending's fight, Honda's follower and Dee Jay's two helpers, and the defence ramp. 'box_offset'
   character index, then the throwable box offset (the original's D1). */
void player_match_init(ram_ptr<struct player> player, uint32_t &box_offset, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	player->obj_status = 1u;
	player->onscreen = 1u;
	uint16_t hitbox_index = player->character;
	set_low_byte(box_offset, hitbox_index);
	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma == 0u) ? 74 : 72);
	if (char_akuma == 0u)
	{
		const uint8_t human_controlled = player->human_controlled;
		cycles((human_controlled == 0u) ? 22 : 20);
		if (human_controlled != 0u)
		{
			const uint8_t char_old = player->char_old;
			cycles((char_old == 0u) ? 22 : 20);
			if (char_old != 0u)
			{
				hitbox_index = (uint8_t)(hitbox_index + 0x11u);
				set_low_byte(box_offset, box_offset + 0x11u);
				cycles(16);
			}
		}
	}
	else
	{
		hitbox_index = 0x10u;
		box_offset = 0x10u;
		const uint8_t human_controlled = player->human_controlled;
		cycles((human_controlled != 0u) ? 30 : 28);
		if (human_controlled == 0u)
		{
			hitbox_index = 0x23u;
			cycles(14);
		}
	}
	set_low_word(box_offset, box_offset << 2);
	player->hitbox_ptr = claw_weapon_roll_data[hitbox_index & 0x3FFFu];
	const uint32_t throwable_box = 0x7F7BAu + (int16_t)box_offset;
	player->throwable_box = (player->throwable_box & 0xFFFFu) | ((DATA16(throwable_box) & 0xFFFFu) << 16u);
	player->throwable_box = (player->throwable_box & 0xFFFF0000u) | (DATA16(throwable_box + 2u) & 0xFFFFu);
	player->claw_flag = 0u;
	const uint8_t character = player->character;
	cycles((character != CHAR_CLAW) ? 160 : 158);
	if (character == CHAR_CLAW)
	{
		player->attack_record_table_ptr = 0xB8EECu;
		player->claw_flag = 1u;
		cycles(40);
	}
	const uint8_t no_damage = linked_no_damage;
	cycles((no_damage != 0u) ? 22 : 20);
	if (no_damage != 0u)
	{
		player->life = 1u;
		player->life_backup = 1u;
		cycles(32);
	}
	else
	{
		const uint8_t in_ending = ending_fight;
		cycles((in_ending == 0u) ? 22 : 20);
		if (in_ending != 0u)
		{
			player->life = 1u;
			player->life_backup = 1u;
			cycles(32);
		}
	}
	uint32_t ignored = 0;
	bool none_free = false;
	const uint8_t character_2 = player->character;
	cycles((character_2 != CHAR_HONDA) ? 26 : 24);
	if (character_2 == CHAR_HONDA)
	{
		cycles(18);
		obj8_alloc(ignored, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_PLAYER_FOLLOWER_4F;
			object->owner = address_of(player);
			cycles(44);
		}
	}
	const uint8_t character_3 = player->character;
	cycles((character_3 != CHAR_DEEJAY) ? 26 : 24);
	if (character_3 == CHAR_DEEJAY)
	{
		cycles(18);
		obj8_alloc(ignored, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_HELPER_OBJ_69;
			object->variant = 0u;
			const uint32_t owner_long = address_of(player);
			object->owner = (uint16_t)(owner_long >> 16u);
			object->owner_low = (uint16_t)owner_long;
			cycles(82);
			obj8_alloc(ignored, object.address, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				object->active = 1u;
				object->obj_type = OBJ_HELPER_OBJ_69;
				object->variant = 1u;
				const uint32_t owner_long_2 = address_of(player);
				object->owner = (uint16_t)(owner_long_2 >> 16u);
				object->owner_low = (uint16_t)owner_long_2;
				cycles(64);
			}
		}
	}
	uint16_t ramp_index = player->character;
	const uint8_t char_akuma_2 = player->char_akuma;
	cycles((char_akuma_2 == 0u) ? 38 : 36);
	if (char_akuma_2 == 0u)
	{
		const uint8_t human_controlled = player->human_controlled;
		cycles((human_controlled == 0u) ? 22 : 20);
		if (human_controlled != 0u)
		{
			const uint8_t char_old = player->char_old;
			cycles((char_old == 0u) ? 22 : 20);
			if (char_old != 0u)
			{
				ramp_index = (uint8_t)(ramp_index + 0x11u);
				cycles(8);
			}
		}
	}
	else
	{
		ramp_index = 0x10u;
		cycles(14);
	}
	player->defence_ramp_ptr = 0x24E1F4u + (uint16_t)((uint32_t)ramp_index << 5);
	cycles(72);
	p_object = object;
}

/* Places the held player at its holder's offset for the holder's held pose (by the holder's character, Akuma's
   0x10, and the held one's), its facing and the two players' draw order by the offset's flags, and sets its held
   animation (set_animation with 0x3E). 'anim_group' the started animation's group (the original's D1).
   'loader_facing' the facing the animation loader leaves (the original's D2). 'anim_loader' the animation loader
   entry (the original's A4). */
void player_methods::held_player_place(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	const ram_ptr<struct player> holder = pointer_to((int16_t)player->opponent);
	uint16_t char_offset = holder->character;
	const uint8_t holder_akuma = holder->char_akuma;
	cycles((holder_akuma == 0u) ? 46 : 44);
	if (holder_akuma != 0u)
	{
		char_offset = 0x10u;
		cycles(8);
	}
	char_offset = (uint16_t)((int8_t)char_offset * 2u * 2u);
	uint32_t offset = TABLE32(held_player_place_data, (uint32_t)(int16_t)char_offset);
	set_low_byte(char_offset, player->character);
	char_offset = (uint16_t)(char_offset * 2u);
	offset = offset + (int16_t)mem_read16(offset + (int16_t)char_offset) + (int16_t)(((char_offset & ~0xFFu) | ANIM_RECORD(holder->anim_ptr)->held_pose) << 3);
	uint16_t offset_x = mem_read16(offset);
	const uint8_t holder_facing = holder->facing;
	cycles((holder_facing == FACING_LEFT) ? 170 : 168);
	if (holder_facing != FACING_LEFT)
	{
		offset_x = (uint16_t)(0u - offset_x);
		cycles(4);
	}
	player->pos_x = offset_x + holder->pos_x;
	player->pos_y = mem_read16(offset + 2u) + holder->pos_y;
	const uint8_t flags = (uint8_t)mem_read16(offset + 4u);
	player_draw_order = (flags & 1u) ^ player->index ^ 1u;
	uint32_t facing = (uint8_t)flags & 0x20u;
	facing = facing >> 5;
	facing = facing ^ holder->facing;
	player->facing = facing;
	uint32_t anim_index = mem_read16(offset + 6u);
	anim_group = 0x3Eu;
	cycles(198);
	uint32_t ignored = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, facing, ignored, anim_loader, negative);
	set_low_word(loader_facing, facing);
}
