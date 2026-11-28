/**
 *    Name:        players/player_common.cpp
 *    Description: the players' shared state: gates, super meter, facing, floor, input edges, holds, the reversal latch
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the players' small shared routines: whether the computer
 *    plays Akuma, whether a player may react, the super meter's add, whether a projectile may start, the computer's
 *    block when the human attacks, the facing latches, the floor and screen edge clamps, the walk and friction
 *    steps, the input edges and the button decode, the return to neutral, and the test of whether an action is
 *    held (where the reversal latch is set). The game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
/* The answer "keep the action" of the action hold tests: hands back 1 (the original's D1) and clears the zero
   flag. */
uint32_t hold_keep(bool &p_zero)
{
	p_zero = false;
	cycles(20);
	return 1u;
}
}

/* Whether the computer plays Akuma: d0 = 0 and the zero flag set when the side not driven by a human (player 1
   looked at first) has char_akuma set, d0 = 1 and the zero flag clear otherwise. 'answer' 0 when the computer plays
   Akuma, else 1 (the original's D0). */
uint32_t cpu_akuma_gate(bool &p_zero)
{
	const uint8_t p1_human = players[0]->human_controlled;
	cycles((p1_human != 0u) ? 22 : 20);
	if (p1_human == 0u)
	{
		const uint8_t p1_akuma = players[0]->char_akuma;
		cycles((p1_akuma != 0u) ? 22 : 20);
		if (p1_akuma != 0u)
		{
			p_zero = true;
			cycles(20);
			return 0u;
		}
	}
	const uint8_t p2_human = players[1]->human_controlled;
	cycles((p2_human != 0u) ? 22 : 20);
	if (p2_human == 0u)
	{
		/* (charged the other way round from player 1's test, as the original's branch is) */
		const uint8_t p2_akuma = players[1]->char_akuma;
		cycles((p2_akuma == 0u) ? 22 : 20);
		if (p2_akuma != 0u)
		{
			p_zero = true;
			cycles(20);
			return 0u;
		}
	}
	p_zero = false;
	cycles(20);
	return 1u;
}

/* Whether the player may react (the zero flag the original hands back): never for the old characters, and over
   the link only while net_link_flag_b is set. */
bool player_methods::reaction_gate(void)
{
	const uint8_t char_old = player->char_old;
	cycles((char_old != 0u) ? 22 : 20);
	if (char_old != 0u)
	{
		cycles(20);
		return false;
	}
	const uint8_t link_active = net_link_active;
	cycles((link_active == 0u) ? 22 : 20);
	if (link_active != 0u)
	{
		const uint8_t link_flag = net_link_flag_b;
		cycles((link_flag == 0u) ? 22 : 20);
		if (link_flag == 0u)
		{
			cycles(20);
			return false;
		}
	}
	cycles(20);
	return true;
}

/* Adds meter_amount to the player's super meter and clamps it to 0x30 (full). */
void player_methods::super_meter_add(uint8_t meter_amount)
{
	player->special_meter += meter_amount;
	const uint8_t meter = player->special_meter;
	cycles((meter < 0x31u) ? 42 : 40);
	if (meter >= 0x31u)
	{
		player->special_meter = 0x30u;
		cycles(16);
	}
	cycles(16);
}

/* owned_object_busy_test for the move the player's action_phase names (in 'move_word's low byte). 'move_word' low
   word gets the move tested (the original's D1). */
void player_methods::owned_object_probe(uint32_t &move_word, bool &p_zero)
{
	uint32_t move = move_word;
	set_low_byte(move, player->action_phase);
	cycles(12);
	owned_object_busy_test(move, p_zero);
	set_low_word(move_word, move);
}

/* Sets the zero flag when the character cannot start the projectile move d1: Akuma for any move but 0, or while
   both his owned objects are in use; the others when the move's bit in their table (0x0040C2) is clear, or while
   their owned object is in use. 'move_word' low word: the projectile move (halved for most characters) (the
   original's D1). */
void player_methods::owned_object_busy_test(uint32_t &move_word, bool &p_zero)
{
	uint16_t move = (uint16_t)move_word;

	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma != 0u) ? 38 : 36);
	if (char_akuma != 0u)
	{
		cycles((uint8_t)move != 0u ? 14 : 12);
		if ((uint8_t)move != 0u)
		{
			p_zero = true;
			cycles(4);
			cycles(16);
		}
		else
		{
			const uint16_t owned_object = player->owned_object_ptr;
			p_zero = owned_object == 0u;
			cycles((owned_object != 0u) ? 22 : 24);
			if (owned_object != 0u)
				cycles(16);
			else
			{
				const uint16_t owned_object2 = player->owned_object2_ptr;
				p_zero = owned_object2 == 0u;
				cycles((owned_object2 != 0u) ? 22 : 24);
				if (owned_object2 != 0u)
					cycles(16);
				else
				{
					p_zero = true;
					cycles(20);
				}
			}
		}
	}
	else
	{
		const uint32_t move_bits = owned_object_busy_test_data[player->character];
		move = (uint16_t)move >> 1;
		const uint32_t move_bit = shl32(1u, (int)(move & 0x1Fu));
		cycles((move_bits & move_bit) == 0u ? 38 : 36);
		if ((move_bits & move_bit) == 0u)
		{
			p_zero = true;
			cycles(4);
			cycles(16);
		}
		else
		{
			p_zero = player->owned_object_ptr == 0u;
			cycles(28);
		}
	}
	set_low_word(move_word, move);
}

/* The computer's block when a human attacks it: when player_2 (the acting player) is driven by a human and it is
   not his turn in the step order, his opponent (the computer) standing, crouching or landing, and state_pred_a
   lets it, starts the opponent's block by the table at 0x00412A. A6 (p_player_2) is left on the opponent when
   state_pred_a says no, as the original leaves it. 'group_out' state mask, then the block animation group; low word
   handed back (the original's D1). 'loader_facing' loader facing; low word handed back (the original's D2). */
void opponent_block_check(uint32_t &group_out, uint32_t &loader_facing, uint32_t &cleared, uint32_t &anim_loader, ram_ref<struct player> p_player, ram_ref<struct player> p_player_2)
{
	uint32_t group_word = group_out;
	uint32_t facing = loader_facing;
	ram_ptr<struct player> opponent = p_player;
	ram_ptr<struct player> player_2 = p_player_2;

	const uint8_t index_plus_1 = (uint8_t)(player_2->index + 1u);
	const uint8_t step_order = player_step_order;
	cycles((index_plus_1 == step_order) ? 38 : 36);
	if (index_plus_1 != step_order)
	{
		opponent = pointer_to((int16_t)player_2->opponent);
		const uint8_t human_controlled = player_2->human_controlled;
		cycles((human_controlled == 0u) ? 34 : 32);
		if (human_controlled != 0u)
		{
			/* the states the block may start from: a clear bit (standing, crouching, landing) */
			set_low_word(group_word, 0xFFF4u);
			const uint32_t state_bit = shl32(1u, (int)((opponent->state >> 1) & 0x1Fu));
			cycles((group_word & state_bit) != 0u ? 48 : 46);
			if ((group_word & state_bit) == 0u)
			{
				opponent_saved = address_of(player_2);
				player_2 = opponent;
				cycles(40);
				uint32_t ignored = 0;
				bool refused = false;
				state_pred_a(player_2, ignored, group_word, facing, cleared, opponent, refused);
				cycles(refused ? 10 : 8);
				if (!refused)
				{
					const uint16_t state = player_2->state;
					const uint16_t table_offset = opponent_block_check_table[state / 2u];
					cycles(52);
					switch (state)
					{
					case PLAYER_STANDING:
					case PLAYER_JUMPING:
						anim_loader = player_methods(player_2).opponent_block_standing_start((uint8_t)state, group_word, facing, opponent.address);
						break;
					case PLAYER_CROUCHING:
						anim_loader = player_methods(player_2).opponent_block_from_crouch_state((uint8_t)state, group_word, facing, opponent.address);
						break;
					case PLAYER_LANDING:
						anim_loader = player_methods(player_2).opponent_block_from_land_state((uint8_t)state, group_word, facing, opponent.address);
						break;
					default:
						invalid_jump(opponent_block_check_table_ADDRESS + (int16_t)table_offset);
					}
					player_2 = pointer_to(opponent_saved);
					cycles(16);
				}
			}
		}
	}
	cycles(16);
	set_low_word(group_out, group_word);
	set_low_word(loader_facing, facing);
	p_player = opponent;
	p_player_2 = player_2;
}

/* Puts the player in the standing block (substate 0) with its animation (group 0x12). 'group_out' the started
   animation's group (the original's D1). 'loader_facing' the facing the animation loader leaves (the original's D2).
   'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (the original's
   A4). */
uint32_t player_methods::opponent_block_standing_start(uint8_t anim_index, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t facing = loader_facing;

	player->state = PLAYER_BLOCKING;
	player->substate = 0u;
	player->state_variant = 0u;
	player->block_timer = 0u;
	uint32_t anim_group = 0x12u;
	cycles(82);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, facing, anim_record);
	set_low_word(group_out, anim_group);
	set_low_byte(loader_facing, facing);
	return anim_loader;
}

/* Puts the player in the crouching block (substate 4, animation group 0x16); standing up (substate set), the
   standing block. 'group_out' the started animation's group (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader'
   the animation loader entry (the original's A4). */
uint32_t player_methods::opponent_block_from_crouch_state(uint8_t anim_index, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	uint32_t facing = loader_facing;
	uint32_t anim_group = 0;

	const uint8_t substate = player->substate;
	cycles((substate != 0u) ? 22 : 20);
	if (substate != 0u)
		anim_loader = opponent_block_standing_start(anim_index, anim_group, facing, anim_record);
	else
	{
		player->state = PLAYER_BLOCKING;
		player->substate = 4u;
		player->state_variant = 0u;
		player->block_timer = 0u;
		anim_group = 0x16u;
		cycles(82);
		anim_loader = set_animation_reset(anim_index, player, anim_group, facing, anim_record);
	}
	set_low_word(group_out, anim_group);
	set_low_byte(loader_facing, facing);
	return anim_loader;
}

/* From a landing: in its first substate the standing block, later the crouching block (substate 4, animation
   group 0x16). 'group_out' the started animation's group (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader'
   the animation loader entry (the original's A4). */
uint32_t player_methods::opponent_block_from_land_state(uint8_t anim_index, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	uint32_t facing = loader_facing;
	uint32_t anim_group = 0;

	const uint8_t substate = player->substate;
	cycles((substate == 0u) ? 22 : 20);
	if (substate == 0u)
		anim_loader = opponent_block_standing_start(anim_index, anim_group, facing, anim_record);
	else
	{
		cycles(10);
		player->state = PLAYER_BLOCKING;
		player->substate = 4u;
		player->state_variant = 0u;
		player->block_timer = 0u;
		anim_group = 0x16u;
		cycles(82);
		anim_loader = set_animation_reset(anim_index, player, anim_group, facing, anim_record);
	}
	set_low_word(group_out, anim_group);
	set_low_byte(loader_facing, facing);
	return anim_loader;
}

/* Sets both players' facing latches from their x separation (player 1 faces right when player 2 is to his right),
   left as they were within 0x18 of each other, the dead zone of player_x_gap_flags (0x780FC). 'biased_gap' low
   word: the gap plus 0x18 (the original's D0). Hands back 1 when player 2 is to the left, else 0 (the original's
   D2). */
uint32_t player_facing_latch_update(uint32_t &biased_gap)
{
	uint32_t p2_left = 0u;
	const uint16_t gap = players[1]->pos_x - players[0]->pos_x;
	cycles((int16_t)gap >= 0 ? 38 : 36);
	if ((int16_t)gap < 0)
	{
		p2_left = 1u;
		cycles(4);
	}
	const uint16_t gap_biased = gap + 0x18u;
	cycles((gap_biased <= 0x30u) ? 26 : 24);
	if (gap_biased > 0x30u)
	{
		players[0]->facing_latch = 1u;
		players[1]->facing_latch = 0u;
		cycles((p2_left == 0u) ? 46 : 44);
		if (p2_left != 0u)
		{
			players[0]->facing_latch = 0u;
			players[1]->facing_latch = 1u;
			cycles(32);
		}
	}
	cycles(16);
	set_low_word(biased_gap, gap_biased);
	return p2_left;
}

/* Puts an actor below the stage's ground line back on it: 'clamped' = 1 and the zero flag clear when it had to, 'clamped' = 0
   and the zero flag set when the actor was on or above the line. The ground gap (y - ground) is handed back.
   'clamped' 1 when the actor was put on the ground, 0 when not (the original's D0). 'spare_word' unused word slot
   (the original's D1). */
void floor_clamp(ram_ptr<struct actor> actor, uint32_t &clamped, uint32_t &p_ground_gap, bool &p_zero)
{
	const uint16_t ground_y = stage_ground_y;
	const uint16_t pos_y = actor->pos_y;
	const uint16_t ground_gap = (uint16_t)(pos_y - ground_y);
	cycles((int16_t)ground_y <= (int16_t)pos_y ? 34 : 32);
	if ((int16_t)ground_y <= (int16_t)pos_y)
	{
		p_zero = true;
		clamped = 0u;
		cycles(20);
		set_low_word(p_ground_gap, ground_gap);
		return;
	}
	actor->pos_y = stage_ground_y;
	p_zero = false;
	clamped = 1u;
	cycles(40);
	set_low_word(p_ground_gap, ground_gap);
}

/* Sets the walk's step index from the input's two horizontal bits: bit 0 step 1, bit 1 step 0, neither ORs in 2
   (standing). */
void player_methods::step_select_from_input(void)
{
	const uint8_t input = (uint8_t)player->curr_input;
	cycles((input & 1u) == 0u ? 32 : 30);
	if ((input & 1u) != 0u)
	{
		player->step_index = 1u;
		cycles(32);
		return;
	}
	cycles((input & 2u) == 0u ? 20 : 18);
	if ((input & 2u) == 0u)
	{
		player->step_index |= 2u;
		cycles(36);
		return;
	}
	player->step_index = 0u;
	cycles(32);
}

/* Moves the player by the walk velocity of its step (x mirrored when facing right), from the table its
   walk_velocity_ptr points at (an x and a y word per step and facing), in 8.8 added to its 16.16 position.
   'facing_byte' low byte: the facing (the original's D2). Hands back the address of the step's y velocity (the
   original's A0). */
uint32_t player_methods::step_velocity_integrate(uint32_t &facing_byte)
{
	const uint8_t facing = player->facing;
	uint32_t velocity = player->walk_velocity_ptr + (int16_t)((int8_t)(player->step_index ^ facing) * 2u * 2u);
	uint16_t vel_x = mem_read16(velocity);
	const uint8_t facing_again = player->facing;
	velocity += 2u;
	cycles((facing_again == FACING_LEFT) ? 98 : 96);
	if (facing_again != FACING_LEFT)
	{
		vel_x = (uint16_t)(0u - vel_x);
		cycles(4);
	}
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)(int16_t)vel_x << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	const uint32_t pos_y_long = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) + ((uint32_t)(int16_t)mem_read16(velocity) << 8);
	player->pos_y = (uint16_t)(pos_y_long >> 16u);
	player->pos_y_frac = (uint16_t)pos_y_long;
	cycles(128);
	set_low_byte(facing_byte, facing);
	return velocity;
}

/* Slows the player's x velocity by its accel_x, stopping it where that would carry it past zero, and moves it by
   the velocity. The zero flag is set when the velocity is 0. Hands back the velocity shifted left 8 (the original's
   D0). 'positive_mask' low byte: 0xFF when the velocity was positive (the original's D1). 'kept_sign' low byte: 0
   when it stopped (the original's D2). */
uint32_t player_methods::apply_friction_x_stop(uint32_t &positive_mask, uint32_t &kept_sign, bool &p_zero)
{
	const uint16_t vel_x_before = player->vel_x;
	const bool was_negative = vel_x_before >> 15;
	cycles((!was_negative) ? 2 : 0);
	const uint8_t was_positive_mask = !was_negative ? 0xFFu : 0u;
	const uint16_t slowed = vel_x_before - player->accel_x;
	const bool now_negative = slowed >> 15;
	uint32_t vel_x = slowed;
	cycles(now_negative ? 2 : 0);
	const uint8_t sign_kept = (now_negative ? 0xFFu : 0u) ^ was_positive_mask;
	cycles((sign_kept != 0u) ? 46 : 44);
	if (sign_kept == 0u)
	{
		vel_x = 0u;
		cycles(4);
	}
	player->vel_x = vel_x;
	vel_x = (uint32_t)(int16_t)vel_x << 8;
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + vel_x;
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	p_zero = (uint16_t)player->vel_x == 0u;
	cycles(92);
	set_low_byte(positive_mask, was_positive_mask);
	set_low_byte(kept_sign, sign_kept);
	return vel_x;
}

/* Keeps player_2 within the screen's edges (body_span in from either, measured at its body offset when it has
   one): on an edge it sets cornered_flag (1 left, 2 right) and puts it back, and moves the opponent it holds in a
   throw by as much. A6 (p_player) is left on that opponent. 'edge_word' low word gets the right-edge span or push
   (the original's D1). 'body_word' body x in; low word gets the body x (the original's D2). 'body_shift' body offset
   from the position, out (the original's D3). */
void screen_edge_clamp(ram_ptr<struct player> player_2, uint32_t &edge_word, uint32_t &body_word, uint32_t &body_shift, ram_ref<struct player> p_player)
{
	uint16_t edge_span = (uint16_t)edge_word;
	uint16_t body_x = (uint16_t)body_word;
	uint32_t body_offset = body_shift;
	ram_ptr<struct player> opponent = p_player;

	const uint8_t edge_clamp_off = player_2->edge_clamp_off;
	cycles((edge_clamp_off != 0u) ? 22 : 24);
	if (edge_clamp_off == 0u)
	{
		player_2->cornered_flag = 0u;
		const uint8_t screen_clamp_off = player_2->screen_clamp_off;
		cycles((screen_clamp_off != 0u) ? 38 : 40);
		if (screen_clamp_off == 0u)
		{
			const uint16_t left_edge = (uint16_t)(screen_x + player_2->body_span);
			body_x = (uint16_t)player_2->pos_x;
			body_offset = 0u;
			const uint8_t body_offset_on = player_2->body_offset_on;
			cycles((body_offset_on == 0u) ? 62 : 60);
			if (body_offset_on != 0u)
			{
				body_x = player_2->body_offset_x;
				const uint8_t facing = player_2->facing;
				cycles((facing != FACING_LEFT) ? 34 : 32);
				if (facing == FACING_LEFT)
				{
					body_x = (uint16_t)(0u - body_x);
					cycles(4);
				}
				body_offset = body_x;
				body_x += player_2->pos_x;
				cycles(16);
			}
			cycles((int16_t)left_edge < (int16_t)body_x ? 14 : 12);
			if ((int16_t)body_x <= (int16_t)left_edge)
			{
				player_2->cornered_flag = 1u;
				const uint16_t moved = (uint16_t)(left_edge - player_2->pos_x);
				player_2->pos_x = left_edge;
				player_2->pos_x -= body_offset;
				const uint8_t throw_flag = player_2->throw_flag;
				cycles((throw_flag == 0u) ? 82 : 80);
				if (throw_flag != 0u)
				{
					opponent = pointer_to((int16_t)player_2->opponent);
					opponent->pos_x += moved;
					cycles(28);
				}
			}
			edge_span = (uint16_t)(0x180u - player_2->body_span);
			const uint16_t right_edge = (uint16_t)(screen_x + edge_span);
			cycles((int16_t)body_x < (int16_t)right_edge ? 50 : 48);
			if ((int16_t)right_edge <= (int16_t)body_x)
			{
				player_2->cornered_flag = 2u;
				edge_span = (uint16_t)(right_edge - player_2->pos_x);
				player_2->pos_x = right_edge;
				player_2->pos_x -= body_offset;
				const uint8_t throw_flag = player_2->throw_flag;
				cycles((throw_flag == 0u) ? 82 : 80);
				if (throw_flag != 0u)
				{
					opponent = pointer_to((int16_t)player_2->opponent);
					opponent->pos_x += edge_span;
					cycles(28);
				}
			}
		}
	}
	cycles(16);
	set_low_word(edge_word, edge_span);
	set_low_word(body_word, body_x);
	body_shift = body_offset;
	p_player = opponent;
}

/* The newly pressed attack button: none (the zero flag set), or the action_phase (punch or kick) and the
   action_anim_sel strength (0, 2, 4: light, medium, heavy) of the lowest one, d0 = 1 and the flags clear. 'found' 1
   when a button was newly pressed, else 0 in its low word (the original's D0). 'picked_strength' the strength picked
   (the original's D1). */
void player_methods::attack_edge_decode(uint32_t &found, uint32_t &picked_strength, bool &p_zero, bool &p_negative)
{
	_Bool p_overflow = 0;
	uint32_t strength = picked_strength;

	set_low_word(found, player->prev_input);
	set_low_word(found, (uint16_t)~found);
	found = found & (player->curr_input | 0xFFFF0000u);
	const uint16_t pressed = found & 0x770u;
	p_negative = pressed >> 15;
	p_zero = pressed == 0u;
	p_overflow = false;
	set_low_word(found, pressed);
	cycles((pressed == 0u) ? 46 : 44);
	if (pressed != 0u)
	{
		/* the buttons' bits: punches 4, 5, 6; kicks 8, 9, 10 (shifted out lowest first) */
		player->action_phase = ATTACK_PUNCH;
		strength = STRENGTH_LIGHT;
		bool carry = ((uint16_t)found >> 4) & 1u;
		found = (uint16_t)found >> 5;
		cycles(carry ? 50 : 48);
		if (!carry)
		{
			strength = STRENGTH_MEDIUM;
			carry = found & 1u;
			found = found >> 1;
			cycles(carry ? 22 : 20);
			if (!carry)
			{
				strength = STRENGTH_HEAVY;
				carry = found & 1u;
				found = found >> 1;
				cycles(carry ? 22 : 20);
				if (!carry)
				{
					player->action_phase = ATTACK_KICK;
					found = found >> 1;
					strength = STRENGTH_LIGHT;
					carry = found & 1u;
					found = found >> 1;
					cycles(carry ? 46 : 44);
					if (!carry)
					{
						strength = STRENGTH_MEDIUM;
						carry = found & 1u;
						cycles(carry ? 22 : 20);
						if (!carry)
						{
							strength = STRENGTH_HEAVY;
							cycles(4);
						}
					}
				}
			}
		}
		player->action_anim_sel = strength;
		p_negative = false;
		p_zero = false;
		p_overflow = false;
		found = 1u;
		cycles(16);
	}
	cycles(16);
	picked_strength = strength;
}

/* The buttons of button_mask pressed this frame and not the last (the zero flag set when none). */
void player_methods::input_edge(uint16_t button_mask, uint32_t &p_pressed, bool &p_zero)
{
	const uint16_t pressed = ~player->prev_input & player->curr_input & button_mask;
	p_zero = pressed == 0u;
	cycles(48);
	set_low_word(p_pressed, pressed);
}

/* The buttons of button_mask released this frame (the zero flag set when none). */
void player_methods::input_newly_released(uint16_t button_mask, uint32_t &p_released, bool &p_zero)
{
	const uint16_t released = ~player->curr_input & player->prev_input & button_mask;
	p_zero = released == 0u;
	cycles(48);
	set_low_word(p_released, released);
}

/* The end of an action: the player goes back to its crouching or standing neutral (by its animation's stance),
   the computer's or the human's; the computer's attack and projectile requests are cleared. 'frame_word' the
   animation's frame word the state's handlers advance and leave (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'frames_left' the animation's frames left the crouch arm keeps,
   scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low word, scratch elsewhere
   (the original's D4). 'anim_loader' the animation loader entry (the original's A4). */
void return_to_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &p_anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	p_anim_record = p_player->anim_ptr;
	const uint8_t crouching = ANIM_RECORD(p_anim_record)->stance;
	cycles((crouching != 0u) ? 38 : 36);
	const uint8_t human_controlled = p_player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 20);
	if (human_controlled == 0u)
	{
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		if (crouching != 0u)
			cpu_neutral_crouch(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
		else
			cpu_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
		return;
	}
	cycles(12);
	if (crouching != 0u)
		loader_facing = human_neutral_crouch(frame_word, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
	else
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
}

/* Whether the action may go on (d1 = 1, the zero flag clear) or has finished (d1 = 0, the zero flag set):
   action_hold_gate with the hold mode 1 (the super's: a full meter). Hands back 1 while held, 0 when released
   (the original's D1). */
uint32_t action_hold(ram_ptr<struct player> player, bool &p_zero)
{
	action_hold_mode = 1u;
	cycles(26);
	return player_methods(player).action_hold_gate(p_zero);
}

/* action_hold_gate_ground with the hold mode 0, for a human only (the computer always keeps the action). Hands back
   1 while held, 0 when released (the original's D1). */
uint32_t player_methods::action_hold_mode0_human(bool &p_zero)
{
	action_hold_mode = 0u;
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled == 0u) ? 38 : 40);
	if (human_controlled == 0u)
		return hold_keep(p_zero);
	cycles(10);
	return action_hold_gate_ground(p_zero);
}

/* action_hold with its mode 0 (action_hold_mode), as 0x004532 enters it. Hands back 1 while held, 0 when
   released (the original's D1). */
uint32_t player_methods::action_hold_plain(bool &p_zero)
{
	action_hold_mode = 0u;
	cycles(16);
	return action_hold_gate(p_zero);
}

/* Whether an action is held (d1 = 1, the zero flag clear) or may be released (d1 = 0, the zero flag set): always
   held for the computer; on the ground the ground test, in the air released only by the reversal latch while hit
   (state 0x0E). Training Mode's reversal reads the latch this sets (runtime/include/game/reversal.h). Hands back 1
   while held, 0 when released (the original's D1). */
uint32_t player_methods::action_hold_gate(bool &p_zero)
{
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 24);
	if (human_controlled != 0u)
	{
		const uint8_t air_state = player->air_state;
		cycles((air_state == 0u) ? 22 : 24);
		if (air_state == 0u)
			return action_hold_gate_ground(p_zero);
		const uint8_t state = player->state;
		cycles((state != PLAYER_HIT) ? 26 : 28);
		if (state == PLAYER_HIT)
		{
			cycles(10);
			return reversal_latch(p_zero);
		}
	}
	return hold_keep(p_zero);
}

/* The ground test for holding an action: held during a freeze, after the round is won, in a throw's hold and in a
   special move; hit or thrown (0x0E, 0x14) the reversal latch; a human's normal attack or jump attack needs its
   cancel flag (special_cancel for the hold mode 0, special_cancel_b for 1); the hold mode 1 needs a full meter
   (unless the debug switch lifts it); and nothing is released on the frame the player is hit. Hands back 1 while
   held, 0 when released (the original's D1). */
uint32_t player_methods::action_hold_gate_ground(bool &p_zero)
{
	const uint8_t frozen = players_frozen;
	cycles((frozen != 0u) ? 22 : 24);
	if (frozen != 0u)
		return hold_keep(p_zero);
	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 24);
	if (winner != 0u)
		return hold_keep(p_zero);
	const uint8_t throw_hold = throw_hold_mask;
	cycles((throw_hold != 0u) ? 22 : 24);
	if (throw_hold != 0u)
		return hold_keep(p_zero);
	const uint8_t state = player->state;
	cycles((state == PLAYER_SPECIAL_MOVE) ? 26 : 24);
	if (state == PLAYER_SPECIAL_MOVE)
		return hold_keep(p_zero);
	const uint8_t state_2 = player->state;
	cycles((state_2 == PLAYER_HIT) ? 26 : 24);
	if (state_2 == PLAYER_HIT)
		return reversal_latch(p_zero);
	const uint8_t state_3 = player->state;
	cycles((state_3 == PLAYER_THROWN) ? 26 : 24);
	if (state_3 == PLAYER_THROWN)
		return reversal_latch(p_zero);
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 20);
	if (human_controlled != 0u)
	{
		bool attacking = false;
		const uint8_t state_4 = player->state;
		cycles((state_4 == PLAYER_NORMAL_ATTACK) ? 26 : 24);
		if (state_4 == PLAYER_NORMAL_ATTACK)
			attacking = true;
		else
		{
			const uint8_t state_5 = player->state;
			cycles((state_5 != PLAYER_JUMPING) ? 26 : 24);
			if (state_5 == PLAYER_JUMPING)
			{
				const uint8_t substate = player->substate;
				cycles((substate != 6u) ? 26 : 24);
				attacking = substate == 6u;
			}
		}
		if (attacking)
		{
			const uint8_t mode = action_hold_mode;
			cycles((mode == 0u) ? 22 : 20);
			if (mode == 0u)
			{
				const uint8_t special_cancel = player->special_cancel;
				cycles((special_cancel == 0u) ? 22 : 20);
				if (special_cancel == 0u)
					return hold_keep(p_zero);
			}
			else
			{
				const uint8_t special_cancel_b = player->special_cancel_b;
				cycles((special_cancel_b == 0u) ? 22 : 20);
				if (special_cancel_b == 0u)
					return hold_keep(p_zero);
				cycles(10);
			}
		}
	}
	const uint8_t mode = action_hold_mode;
	cycles((mode == 0u) ? 22 : 20);
	if (mode != 0u)
	{
		const uint8_t debug = debug_mode;
		cycles((debug == 0u) ? 22 : 20);
		bool meter_needed = true;
		if (debug != 0u)
		{
			const uint8_t switches = debug_switches_b;
			cycles((switches & 0x80u) != 0u ? 26 : 24);
			meter_needed = (switches & 0x80u) == 0u;
		}
		if (meter_needed)
		{
			const uint8_t meter = player->special_meter;
			cycles((meter != 0x30u) ? 26 : 28);
			if (meter != 0x30u)
				return hold_keep(p_zero);
		}
	}
	const uint16_t life = player->life;
	const uint16_t life_backup = player->life_backup;
	cycles((life != life_backup) ? 34 : 32);
	if (life != life_backup)
		return hold_keep(p_zero);
	const uint8_t hit_landed = player->hit_landed;
	cycles((hit_landed != 0u) ? 22 : 20);
	if (hit_landed != 0u)
		return hold_keep(p_zero);
	p_zero = true;
	cycles(20);
	return 0u;
}

/* Sets the player's reversal_flag (player+0x169) and answers "held": hands back 1 (the original's D1) and clears
   the zero flag. */
uint32_t player_methods::reversal_latch(bool &p_zero)
{
	player->reversal_flag = 1u;
	p_zero = false;
	cycles(36);
	return 1u;
}
