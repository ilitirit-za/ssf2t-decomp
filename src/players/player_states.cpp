/**
 *    Name:        players/player_states.cpp
 *    Description: the players' states: the frame's player step (who steps first, the gaps between the players,
 *                 the human and CPU dispatch), the neutral stand and crouch, jumps and landings, blocks, the
 *                 normals' and specials' arming, the hit reactions' bodies (the default nudge, knock-downs,
 *                 launches and tumbles, the time on the floor, recovery rolls) and the reversal entries' dispatch;
 *                 with them the announcement overlay's objects and the stage pieces of Blanka's, Ken's and
 *                 M. Bison's stages
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"
#include "game/reversal.h"

/* Points the object's animation pointer at 'animation' plus 24 bytes per frame of its anim_frame byte (the original
   adds frame * 16 and frame * 8); hands back 'frame_offset' with frame * 8 in its low word, as the original leaves
   it. 'animation' the animation's frames, 24 bytes each (the original's A0). 'frame_offset' low word gets the frame
   offset, returned (the original's D1). */
uint32_t obj_anim_ptr_from_frame(uint32_t frame_offset, uint32_t animation, ram_ptr<struct object> object)
{
	const uint16_t frame = object->anim_frame & 0xFFu;

	set_low_word(frame_offset, frame);
	set_low_word(frame_offset, frame_offset << 3);
	object->anim_ptr = animation + (uint16_t)(((uint32_t)frame << 4) + frame_offset);
	cycles(98);
	return frame_offset;
}

/* Fills scroll 1's column 1, then steps every active object of the 16 announcement overlay objects (at
   0xFF9DA2) by its type: the stage objects of Blanka's, Ken's, M. Bison's and Guile's stages. 'step_word' word the
   stage objects' steps leave (the original's D1). 'kept_pan' pan word the column fill and stage objects leave (the
   original's D2). 'kept_pointer' pointer the stage objects' steps leave (the original's A4). */
void overlay_announce_obj6(uint32_t &step_word, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &kept_pointer)
{
	cycles(22);
	scroll1_column_fill(1u, step_word, kept_pan);
	ram_ptr<struct object> object = pointer_to(0xFFFF9DA2u);
	uint16_t left = 0xFu;
	cycles(16);
	do
	{
		cycles((object->active == 0u) ? 22 : 20);
		if (object->active != 0u)
		{
			const uint32_t handler = obj6_type_table[object->obj_type];
			cycles(64);
			switch (handler)
			{
			case blanka_stage_obj6_0_ADDRESS:
				step_word = blanka::stage_obj6_0(step_word, object);
				break;
			case ken_stage_obj6_1_ADDRESS:
				ken::stage_obj6_1(0u, object, step_word, kept_pan, third, overlap, kept_pointer);
				break;
			case dictator_stage_obj6_3_ADDRESS:
				dictator::stage_obj6_3(object, step_word, kept_pan, third, overlap, kept_pointer);
				break;
			case guile_stage_obj6_7_ADDRESS:
				guile::stage_obj6_7(object, step_word, kept_pan, third, overlap, kept_pointer);
				break;
			default:
				invalid_jump(handler);
			}
		}
		left--;
		object = object + 1;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* A piece of Blanka's stage's set-up (blanka::stage_obj6_0's STAGE_PIECE_INIT): moves to the next state and
   installs the object's animation. */
void stage_piece_init(ram_ptr<struct object> object)
{
	object->state += 2u;
	cycles(34);
	anim::install_resolved(rom_pointer(obj6_type_0_init_anim_record_ADDRESS), object);
}

/* Frees the stage object (obj6_free): Blanka's and Ken's stage pieces' last state. */
void stage_piece_free(ram_ptr<struct object> object)
{
	cycles(10);
	obj6_free(object);
}

/* A piece of M. Bison's stage's contact state (dictator::stage_obj6_3's STAGE_PIECE_SPAWN): runs the object's
   contact test and, if its life has gone negative, moves it to its next state and allocates one contact effect
   (type 0x18) with the parent's variant; then culls the object if it is off the screen.
   p_object hands back the effect allocated (or what obj8_alloc left there). 'kept_id' contact word, then the cull
   service result (the original's D1). */
void stage_piece_contact_effect(ram_ptr<struct object> parent, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> effect = p_object;

	cycles(20);
	contact_test(parent, kept_id, kept_pan, third, overlap, effect.address);
	cycles((int16_t)parent->life >= 0 ? 22 : 20);
	if ((int16_t)parent->life < 0)
	{
		parent->state += 2u;
		cycles(34);
		uint32_t ignored = 0;
		bool none_free = false;
		obj8_alloc(ignored, effect.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			effect->active = 1u;
			effect->obj_type = OBJ_CONTACT_EFFECT_18;
			effect->variant = parent->variant;
			cycles(52);
		}
	}
	cycles(10);
	kept_id = object_methods(parent).obj_cull_service(kept_id);
	p_object = effect;
}

/* Counts a timer byte or word down by one unless it is already zero (the original's tst / beq / subq). */
template <typename T> static void tick_down(T &timer)
{
	cycles((timer == 0u) ? 22 : 20);
	if (timer != 0u)
	{
		timer--;
		cycles(16);
	}
}

/* Where no damage is taken (the linked game's option, the ending's fight), puts the life back to its backup with
   bit 0 flipped if it has changed; the computer's players also clear 0xFF8DF2 then. */
static void life_restore_from_backup(ram_ptr<struct player> player, bool clear_8df2)
{
	cycles((player->life_backup == player->life) ? 34 : 32);
	if (player->life_backup != player->life)
	{
		player->life = player->life_backup ^ 1u;
		if (clear_8df2)
		{
			unread_8df2 = 0u;
			cycles(46);
		}
		else
		{
			cycles(20);
		}
	}
}

/* The per-player, per-frame tick: counts the player's timers down (the throw states, block, re-hit delay,
   dizziness, recovery direction and nudge), keeps the life where no damage is taken and clears the stun points
   when the dizziness runs out. */
void player_methods::player_frame_tick(void)
{
	cycles((player->human_controlled != 0u) ? 22 : 20);
	if (player->human_controlled != 0u)
	{
		tick_down(player->throw_state_b);
		cycles((linked_no_damage == 0u) ? 22 : 20);
		if (linked_no_damage != 0u)
		{
			life_restore_from_backup(player, false);
		}
	}
	else
	{
		cycles((ending_fight != 0u) ? 22 : 20);
		if (ending_fight != 0u)
		{
			life_restore_from_backup(player, true);
		}
		else
		{
			cycles((linked_no_damage == 0u) ? 22 : 20);
			if (linked_no_damage != 0u)
			{
				life_restore_from_backup(player, true);
			}
		}
	}
	tick_down(player->block_timer);
	tick_down(player->rehit_delay);
	tick_down(player->throw_state_a);
	cycles((player->dizzy_timeout == 0u) ? 22 : 20);
	if (player->dizzy_timeout == 0u)
	{
		player->stun_points = 0u;
		cycles(16);
	}
	else
	{
		const uint16_t dizzy_timeout = player->dizzy_timeout;
		player->dizzy_timeout = dizzy_timeout - 1u;
		cycles((dizzy_timeout != 1u) ? 26 : 24);
		if (dizzy_timeout == 1u)
		{
			player->stun_points = 0u;
			cycles(16);
		}
	}
	/* The original has this tail twice: after the dizziness ran out and after the other paths. */
	tick_down(player->recovery_dir);
	tick_down(player->nudge_timer);
	cycles(16);
}

/* The per-frame gameplay step driver: fills scroll 1's column 0, keeps both players' last two positions and
   each one's opponent's vertical direction (1 when its y snapshot grew, 0xFF when it shrank, 0 when it stayed),
   counts the throw lockouts down and steps both players. During a throw hold the two step in the order the throw left
   (stepped_first, stepped_second); otherwise the order is random, and a player whose step starts a throw makes
   both step again, the thrower first. When neither threw, the players' priority, gaps, deltas and push boxes are
   worked out (unless the post-hit freeze runs). 'work' opponent vertical direction, then priority and gap words (the
   original's D1). 'gap_flags' column fill count, then the x gap flags (the original's D2). 'last_ring' spawn ring
   cursor threaded through the steps (the original's A4). */
uint32_t player_step_driver(uint32_t &gap_flags, uint32_t &p2_speed, uint32_t &push_depth, uint32_t &last_ring)
{
	uint32_t work = 0;
	uint32_t ignored = 0;

	cycles(26);
	{ uint32_t scratch = 0; scroll1_column_fill(0u, ignored, gap_flags); }
	players[0]->prev2_pos_y_snapshot = players[0]->prev_pos_y_snapshot;
	players[1]->prev2_pos_y_snapshot = players[1]->prev_pos_y_snapshot;
	players[0]->prev_pos_x_snapshot = (((uint32_t)(uint16_t)players[0]->pos_x << 16u) | players[0]->pos_x_frac);
	players[0]->prev_pos_y_snapshot = (((uint32_t)(uint16_t)players[0]->pos_y << 16u) | players[0]->pos_y_frac);
	players[1]->prev_pos_x_snapshot = (((uint32_t)(uint16_t)players[1]->pos_x << 16u) | players[1]->pos_x_frac);
	players[1]->prev_pos_y_snapshot = (((uint32_t)(uint16_t)players[1]->pos_y << 16u) | players[1]->pos_y_frac);

	/* Player 1's vertical direction, for player 2. */
	players[1]->opponent_y_dir = 0u;
	cycles((players[0]->prev_pos_y_snapshot == players[0]->prev2_pos_y_snapshot) ? 232 : 230);
	if (players[0]->prev_pos_y_snapshot != players[0]->prev2_pos_y_snapshot)
	{
		uint8_t y_dir = 1u;
		const bool lower = players[0]->prev_pos_y_snapshot < players[0]->prev2_pos_y_snapshot;
		cycles(!lower ? 10 : 8);
		if (lower)
		{
			y_dir = 0xFFu;
			cycles(4);
		}
		players[1]->opponent_y_dir = y_dir;
		cycles(12);
	}

	/* Player 2's, for player 1: the original works it out in D1, which the calls below receive. */
	players[0]->opponent_y_dir = 0u;
	work = 1u;
	cycles((players[1]->prev_pos_y_snapshot == players[1]->prev2_pos_y_snapshot) ? 64 : 62);
	if (players[1]->prev_pos_y_snapshot != players[1]->prev2_pos_y_snapshot)
	{
		const bool lower = players[1]->prev_pos_y_snapshot < players[1]->prev2_pos_y_snapshot;
		cycles(!lower ? 10 : 8);
		if (lower)
		{
			work = 0xFFFFFFFFu;
			cycles(4);
		}
		players[0]->opponent_y_dir = work;
		cycles(12);
	}
	cycles(18);
	player_ground_charge_gate();
	tick_down(players[0]->throw_lockout);
	tick_down(players[1]->throw_lockout);

	ram_ptr<struct player> player;
	cycles((throw_hold_mask != 0u) ? 22 : 24);
	if (throw_hold_mask != 0u)
	{
		player = pointer_to((int16_t)stepped_first);
		cycles(30);
		player_step_dispatch(work, gap_flags, p2_speed, push_depth, last_ring, player);
		player = pointer_to((int16_t)stepped_second);
		cycles(22);
		player_step_dispatch(work, gap_flags, p2_speed, push_depth, last_ring, player);
		return work;
	}

	/* Player 1 (0xFF844E) first, or player 2 (0xFF884E) on half of the random numbers. */
	uint16_t first = 0x844Eu, second = 0x884Eu;
	player_step_order = 1u;
	cycles(50);
	bool zero = false;
	const uint32_t random = rng(ignored, zero);
	work = 0x55555555u;
	const uint32_t random_bit = shl32(1u, (int)(random & 0x1Fu));
	cycles((0x55555555u & random_bit) == 0u ? 36 : 34);
	if ((0x55555555u & random_bit) != 0u)
	{
		first = 0x884Eu;
		second = 0x844Eu;
		player_step_order = 2u;
		cycles(22);
	}
	stepping_player_a = first;
	stepping_player_b = second;

	player = pointer_to((int16_t)stepping_player_a);
	cycles(54);
	player_step_dispatch(work, gap_flags, p2_speed, push_depth, last_ring, player);
	cycles((player->throw_flag != 0u) ? 22 : 20);
	if (player->throw_flag != 0u)
	{
		stepped_first = (int16_t)stepping_player_a;
		player = pointer_to((int16_t)stepped_first);
		cycles(42);
		player_step_dispatch(work, gap_flags, p2_speed, push_depth, last_ring, player);
		stepped_second = (int16_t)stepping_player_b;
		player = pointer_to((int16_t)stepped_second);
		cycles(34);
		player_step_dispatch(work, gap_flags, p2_speed, push_depth, last_ring, player);
		return work;
	}
	player = pointer_to((int16_t)stepping_player_b);
	cycles(30);
	player_step_dispatch(work, gap_flags, p2_speed, push_depth, last_ring, player);
	cycles((player->throw_flag != 0u) ? 22 : 20);
	if (player->throw_flag == 0u)
	{
		collision_push_flag = 0u;
		cycles((post_hit_timer == 0u) ? 38 : 36);
		if (post_hit_timer != 0u)
		{
			post_hit_timer--;
			cycles(32);
			return work;
		}
		cycles(18);
		work = player_priority_compare(work);
		cycles(18);
		gap_flags = player_x_gap_flags();
		cycles(18);
		player_move_deltas();
		cycles(20);
		pushbox_separation_body(work, gap_flags, p2_speed, push_depth, last_ring);
		cycles(10);
		work = player_gaps(work);
		return work;
	}
	stepped_first = (int16_t)stepping_player_b;
	player = pointer_to((int16_t)stepped_first);
	cycles(42);
	player_step_dispatch(work, gap_flags, p2_speed, push_depth, last_ring, player);
	stepped_second = (int16_t)stepping_player_a;
	player = pointer_to((int16_t)stepped_second);
	cycles(34);
	player_step_dispatch(work, gap_flags, p2_speed, push_depth, last_ring, player);
	return work;
}

/* The per-player step: the ONE place that decides whether this player is stepped by the HUMAN dispatcher
   or the CPU dispatcher (after the AI's frame update), then keeps the player within the screen's edges and
   probes its animation record (player_record_probe, 0x0043F4). 'frame_word' frame slot word threaded through the
   step (the original's D1). 'loader_facing' loader facing threaded through the step (the original's D2).
   'anim_loader' animation loader threaded through the step (the original's A4). */
void player_step_dispatch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((player->human_controlled == 0u) ? 22 : 20);
	if (player->human_controlled == 0u)
	{
		cycles(18);
		const uint32_t ai_probe_result = ai(player).frame_update(frame_word, loader_facing);
		cycles(24);
		player_dispatch_cpu((uint8_t)ai_probe_result, frame_word, loader_facing, sound_third, kept_word, anim_loader, player);
	}
	else
	{
		cycles(24);
		player_dispatch_human(frame_word, loader_facing, sound_third, kept_word, anim_loader, player);
	}
	cycles(18);
	screen_edge_clamp(player, frame_word, loader_facing, sound_third, anim_loader);
	cycles(10);
	player_methods(player).player_record_probe();
	p_player = player;
}

/* Clears the record probe's latch; then, if the player is shown, is a claw-flagged one and its animation
   record's y adjust byte is neither 0 nor 0xFF, latches it and copies that entry (8 bytes) of the player's
   attack record table: its dx, dy and data pointer. */
void player_methods::player_record_probe(void)
{
	player->record_probe_latch = 0u;
	cycles((player->obj_status == 0u) ? 38 : 36);
	if (player->obj_status != 0u)
	{
		cycles((player->claw_flag == 0u) ? 22 : 20);
		if (player->claw_flag != 0u)
		{
			const rom_ptr<struct anim_record> anim_record = rom_pointer(player->anim_ptr);
			const uint8_t entry = (uint8_t)anim_record->y_adjust;
			cycles((entry == 0u) ? 42 : 40);
			if (entry != 0u)
			{
				cycles((entry == 0xFFu) ? 26 : 24);
				if (entry != 0xFFu)
				{
					player->record_probe_latch = 1u;
					const uint32_t record = player->attack_record_table_ptr + (uint16_t)((uint32_t)entry << 3);
					player->record_dx = mem_read16(record);
					player->record_dy = mem_read16(record + 2u);
					player->record_data_ptr = mem_read32(record + 4u);
					cycles(124);
				}
			}
		}
	}
	cycles(16);
}

/* The P1/P2 draw-order decision (player_draw_order): with the priority override, 1 unless player 1 is Guile;
   otherwise 0, or 1 when both are shown and player 2's animation record has the higher priority, equal priorities
   keeping the last order (draw_order_shadow). Hands back 'priority_word' with player 2's priority in its low byte
   when it was read. 'priority_word' low byte gets player 2 priority, returned (the original's D1). */
uint32_t player_priority_compare(uint32_t priority_word)
{
	cycles((priority_override != 0u) ? 22 : 24);
	if (priority_override != 0u)
	{
		player_draw_order = 0u;
		cycles((players[0]->character == CHAR_GUILE) ? 42 : 40);
		if (players[0]->character != CHAR_GUILE)
		{
			player_draw_order = 1u;
			cycles(16);
		}
		cycles(16);
		return priority_word;
	}
	player_draw_order = 0u;
	cycles((players[0]->obj_status == 0u) ? 38 : 36);
	if (players[0]->obj_status == 0u)
	{
		draw_order_shadow = player_draw_order;
		cycles(36);
		return priority_word;
	}
	const uint8_t priority_1 = ANIM_RECORD(players[0]->anim_ptr)->priority;
	cycles((players[1]->obj_status == 0u) ? 50 : 48);
	if (players[1]->obj_status == 0u)
	{
		draw_order_shadow = player_draw_order;
		cycles(36);
		return priority_word;
	}
	set_low_byte(priority_word, ANIM_RECORD(players[1]->anim_ptr)->priority);
	const uint8_t priority_2 = (uint8_t)priority_word;
	cycles((priority_1 == priority_2) ? 42 : 40);
	if (priority_1 == priority_2)
	{
		player_draw_order = draw_order_shadow;
		cycles(36);
		return priority_word;
	}
	cycles(priority_2 <= priority_1 ? 10 : 8);
	if (priority_2 > priority_1)
	{
		player_draw_order = 1u;
		cycles(16);
	}
	draw_order_shadow = player_draw_order;
	cycles(36);
	return priority_word;
}

/* Updates the two facing latches from the players' x separation, with a +/-0x18 dead zone: outside it, player 1's
   latch is 1 and player 2's 0 when player 2 is to the right, the reverse when to the left; inside it the latches
   stay. Hands back 1 when player 2 is to the left of player 1, else 0 (the original's D2). */
uint32_t player_x_gap_flags(void)
{
	uint32_t p2_left = 0u;
	const uint16_t gap = players[1]->pos_x - players[0]->pos_x;
	cycles((int16_t)gap >= 0 ? 38 : 36);
	if ((int16_t)gap < 0)
	{
		p2_left = 1u;
		cycles(4);
	}
	const uint16_t biased = gap + 0x18u;
	cycles((biased <= 0x30u) ? 26 : 24);
	if (biased > 0x30u)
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
	return p2_left;
}

/* Computes each player's per-frame movement delta from the position snapshots the driver took at the top of
   the frame. */
void player_move_deltas(void)
{
	cycles(26);
	player_methods(pointer_to(0xFFFF844Eu)).player_move_deltas_body();
	cycles(8);
	player_methods(pointer_to(0xFFFF884Eu)).player_move_deltas_body();
}

/* One player's movement delta: the position (whole and fraction) less its snapshot, in x and y. */
void player_methods::player_move_deltas_body(void)
{
	player->move_delta_x = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) - player->prev_pos_x_snapshot;
	player->move_delta_y = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) - player->prev_pos_y_snapshot;
	cycles(116);
}

/* Recomputes the two inter-player gaps the AI reads: the vertical gap |P2.pos_y - P1.pos_y| written to both
   players' y_gap, and each player's horizontal gap (player_x_gap_body). Hands back the original's D1: the
   body span of player 1, read last. 'gap_word' low word gets the y gap, then the body span, returned (the original's
   D1). */
uint32_t player_gaps(uint32_t gap_word)
{
	set_low_word(gap_word, (uint16_t)players[1]->pos_y);
	const uint16_t gap = gap_word - players[0]->pos_y;
	set_low_word(gap_word, gap);
	cycles((int16_t)gap >= 0 ? 34 : 32);
	if ((int16_t)gap < 0)
	{
		set_low_word(gap_word, 0u - gap_word);
		cycles(4);
	}
	players[0]->y_gap = gap_word;
	players[1]->y_gap = gap_word;
	cycles(58);
	gap_word = player_methods(pointer_to(0xFFFF844Eu)).player_x_gap_body(gap_word, pointer_to(0xFFFF884Eu));
	cycles(16);
	return player_methods(pointer_to(0xFFFF884Eu)).player_x_gap_body(gap_word, pointer_to(0xFFFF844Eu));
}

/* The player's horizontal gap to the opponent: |opponent.pos_x - pos_x| less the opponent's body span, not below 0.
   Hands back 'span_word' with the opponent's body span in its low word. 'span_word' low word gets the opponent body
   span, returned (the original's D1). */
uint32_t player_methods::player_x_gap_body(uint32_t span_word, ram_ptr<struct player> opponent)
{
	set_low_word(span_word, opponent->body_span);
	uint16_t distance = opponent->pos_x - player->pos_x;
	cycles((int16_t)distance >= 0 ? 46 : 44);
	if ((int16_t)distance < 0)
	{
		distance = (uint16_t)(0u - distance);
		cycles(4);
	}
	uint16_t x_gap = distance - (uint16_t)span_word;
	cycles((int16_t)x_gap >= 0 ? 14 : 12);
	if ((int16_t)x_gap < 0)
	{
		x_gap = 0u;
		cycles(4);
	}
	player->x_gap = x_gap;
	cycles(28);
	return span_word;
}

/* The grounded charge countdown, for each player (player_charge_gate_body). */
void player_ground_charge_gate(void)
{
	cycles(26);
	player_methods(pointer_to(0xFFFF844Eu)).player_charge_gate_body();
	cycles(8);
	player_methods(pointer_to(0xFFFF884Eu)).player_charge_gate_body();
}

/* The per-player grounded charge countdown: while the player stands on the ground (pos_y 0x28) with the stick
   at rest, held down (bit 2), or held sideways only against a wall or in a corner, the countdown runs down each
   frame; running out sets charge_ready_flag, and an empty countdown draws a fresh one from the 16-byte table at
   0x078256 by rng. Off the ground, up (bit 3) or sideways in the open clear both. */
void player_methods::player_charge_gate_body(void)
{
	const auto clear = [this]()
	{
		player->charge_ready_flag = 0u;
		player->charge_countdown = 0u;
		cycles(48);
	};

	cycles((player->pos_y != 0x28u) ? 26 : 24);
	if (player->pos_y != 0x28u)
	{
		clear();
		return;
	}
	const uint8_t stick = player->curr_input & 0xFu;
	cycles((stick == 0u) ? 30 : 28);
	if (stick != 0u)
	{
		cycles((stick & 4u) != 0u ? 20 : 18);
		if ((stick & 4u) == 0u)
		{
			cycles((stick & 8u) != 0u ? 20 : 18);
			if ((stick & 8u) != 0u)
			{
				clear();
				return;
			}
			cycles(((stick & 3u) == 0u) ? 18 : 16);
			if ((stick & 3u) != 0u)
			{
				const uint8_t against = player->wall_contact | player->cornered_flag;
				cycles((against == 0u) ? 34 : 32);
				if (against == 0u)
				{
					clear();
					return;
				}
			}
		}
	}
	bool draw = false;
	cycles((player->charge_countdown == 0u) ? 22 : 20);
	if (player->charge_countdown == 0u)
	{
		draw = true;
	}
	else
	{
		const uint8_t countdown = player->charge_countdown;
		player->charge_countdown = countdown - 1u;
		cycles((countdown != 1u) ? 26 : 24);
		if (countdown == 1u)
		{
			player->charge_ready_flag = 1u;
			cycles(16);
			draw = true;
		}
	}
	if (draw)
	{
		cycles(18);
		uint32_t ignored = 0;
		bool zero = false;
		const uint32_t random = rng(ignored, zero);
		player->charge_countdown = player_charge_gate_body_data[random & 0xFu];
		cycles(30);
	}
	/* The original has this return twice: after the countdown ran out and after the other paths. */
	cycles(16);
}

namespace
{
/* The player's phases (state_phase, +0x02): player_dispatch_human_table's entries. */
namespace phase { enum : uint8_t { ENTER = 0, PLAY = 2, KO = 4 }; }

/* The standing state's substates: player_arm_stand_table's entries. */
namespace stand_sub { enum : uint8_t { ENTER = 0, FRAME = 2 }; }
}

/* The HUMAN side's three-arm dispatcher, on the player's phase byte +0x02: the match's first frame, play and
   the KO. 'frame_word' phase jump offset, then the frame slot handed on (the original's D1). */
void player_dispatch_human(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t state_phase = p_player->state_phase;

	set_low_word(frame_word, player_dispatch_human_table[state_phase / 2u]);
	cycles(40);
	switch (state_phase)
	{
	case phase::ENTER:
		player_methods(p_player).player_state_enter(frame_word, loader_facing, anim_loader);
		return;
	case phase::PLAY:
		player_step_arm(frame_word, loader_facing, sound_third, kept_word, anim_loader, p_player);
		return;
	case phase::KO:
		player_ko_dispatch(p_player, frame_word, loader_facing, sound_third, anim_loader);
		return;
	default:
		invalid_jump(player_dispatch_human_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The player's first frame of the match: moves to the play phase, sets the player up for the match
   (player_match_init), spawns its type-0x8F object and starts animation group 2 at step 2. Only the low byte of
   loader_facing comes back changed, as in the original. 'anim_group' box offset, then the animation group word (the
   original's D1). 'loader_facing' loader facing; low byte handed back (the original's D2). 'anim_loader' spawned
   object, then the animation loader (the original's A4). */
void player_methods::player_state_enter(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	player->state_phase += 2u;
	cycles(34);
	player_match_init(player, anim_group, anim_loader);
	cycles(18);
	spawn_obj_type_8f(pointer_to(anim_loader));
	player->step_index = 2u;
	player->step_index_anim = 2u;
	set_low_word(anim_group, 2u);
	cycles(46);
	uint32_t facing = loader_facing, ignored = 0;
	anim_loader = set_animation_reset(2u, player, anim_group, facing, ignored);
	set_low_byte(loader_facing, facing);
}

/* The play phase's step: runs the character's per-frame hook; while the players are frozen only advances the
   animation, and while the opponent's byte +0x1FA is set does nothing. Otherwise ticks the player's timers, places
   a held player (throw_flag negative), or steps the player's state and then its hit reaction. 'frame_word' frame
   slot word handed on (the original's D1). 'loader_facing' loader facing handed on (the original's D2).
   'sound_third' third sound word / frames left handed on (the original's D3). 'anim_loader' animation loader handed
   on (the original's A4). */
void player_step_arm(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	player->reversal_flag = 0u;
	cycles(34);
	player_methods(player).char_dispatch_h_call(frame_word, loader_facing, sound_third, kept_word, anim_loader);
	cycles((players_frozen == 0u) ? 22 : 20);
	if (players_frozen != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint8_t opponent_hold = mem_read8((int16_t)player->opponent + 0x1FAu);
	cycles((opponent_hold != 0u) ? 34 : 32);
	if (opponent_hold != 0u)
	{
		cycles(16);
		return;
	}
	cycles(20);
	player_methods(player).player_frame_tick();
	cycles((int8_t)player->throw_flag >= 0 ? 22 : 20);
	if ((int8_t)player->throw_flag < 0)
	{
		cycles(18);
		loader_facing = player_methods(player).poll_throw_soften(loader_facing);
		cycles(12);
		player_methods(player).held_player_place(frame_word, loader_facing, anim_loader);
		p_player = player;
		return;
	}
	const uint32_t state = player->state;
	set_low_word(frame_word, player_step_arm_table[state / 2u]);
	cycles(52);
	switch (state)
	{
	case PLAYER_STANDING:
		player_arm_stand((uint16_t)state, frame_word, loader_facing, sound_third, kept_word, ignored, anim_loader, player);
		break;
	case PLAYER_CROUCHING:
		player_arm_crouch(frame_word, loader_facing, kept_word, ignored, anim_loader, sound_third, player);
		break;
	case PLAYER_JUMPING:
		player_arm_jump(frame_word, loader_facing, sound_third, kept_word, ignored, anim_loader, player);
		break;
	case PLAYER_LANDING:
		player_arm_land(frame_word, loader_facing, sound_third, kept_word, anim_loader, player);
		break;
	case PLAYER_BLOCKING:
		player_arm_block(frame_word, loader_facing, sound_third, kept_word, anim_loader, player);
		break;
	case PLAYER_NORMAL_ATTACK:
		player_arm_normal(frame_word, loader_facing, sound_third, kept_word, anim_loader, player);
		break;
	case PLAYER_SPECIAL_MOVE:
		ignored = player_arm_special(frame_word, loader_facing, sound_third, kept_word, anim_loader, player);
		break;
	case PLAYER_HIT:
		player_arm_hit(frame_word, loader_facing, sound_third, kept_word, ignored, anim_loader, player);
		break;
	case PLAYER_WIN:
	case PLAYER_LOSE:
		player_arm_winlose(player, frame_word, loader_facing, sound_third, ignored, anim_loader);
		break;
	case PLAYER_THROWN:
		player_arm_thrown(frame_word, loader_facing, sound_third, kept_word, ignored, anim_loader, player);
		break;
	default:
		invalid_jump(player_step_arm_table_ADDRESS + (int16_t)frame_word);
	}
	cycles(10);
	p_player = player;
	hit_reaction_body(frame_word, loader_facing, sound_third, kept_word, anim_loader, p_player);
}

/* The human state table's standing arm, entered when the state byte +0x03 is 0: by the substate, its entry or
   its frame. 'state' the state (0), or what the reversal's dispatch left, whose high byte the original merges into
   the table's index (the original's D0). 'frame_word' substate jump offset,
   then the frame slot handed on (the original's D1). 'frames_left' frames left handed on (the original's D3).
   'anim_record' animation record handed on (the original's A0). */
void player_arm_stand(uint16_t state, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const int16_t substate = (int16_t)((state & ~0xFFu) | p_player->substate);

	set_low_word(frame_word, player_arm_stand_table[substate / 2]);
	cycles(40);
	switch (substate)
	{
	case stand_sub::ENTER:
		stand_enter(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	case stand_sub::FRAME:
		anim_record = stand_frame(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
		return;
	default:
		invalid_jump(player_arm_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Enters the standing state: clears the air state and the move fields, points the walk velocities at the
   character's 16 bytes of the table at cpu_ai_cpu_stand_enter_data (Akuma's at 0x10, the old characters' at
   0x11 on), sets the animation from that offset (as the original passes it) and runs the stand's first frame.
   'frame_word' frame slot word; low word cleared for the animation (the original's D1). 'frames_left' frames left
   handed on (the original's D3). 'anim_record' walk velocity table, handed on as the animation record (the
   original's A0). */
void stand_enter(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	player_methods(player).player_field_clear();
	anim_record = cpu_ai_cpu_stand_enter_data_ADDRESS;
	uint16_t character = player->character;
	cycles((player->char_akuma == 0u) ? 42 : 40);
	if (player->char_akuma == 0u)
	{
		cycles((player->char_old == 0u) ? 22 : 20);
		if (player->char_old != 0u)
		{
			character = (uint8_t)(character + 0x11u);
			cycles(8);
		}
	}
	else
	{
		character = 0x10u;
		cycles(18);
	}
	const uint16_t offset = (uint16_t)((uint32_t)character << 4);
	player->walk_velocity_ptr = anim_record + offset;
	set_low_word(frame_word, 0u);
	cycles(68);
	uint32_t ignored = 0;
	anim_loader = set_animation_prologue(offset, player, frame_word, loader_facing, ignored);
	p_player = player;
	anim_record = stand_frame(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
}

/* The debug select's reload after a change of character or portrait: loads both portraits, brightens both
   palette banks, sets the player up for the match again and starts animation group 2 at step 2. 'loader_facing'
   portrait load word, then the loader facing (the original's D2). 'palette' palette rows address, then the animation
   record (the original's A0). 'anim_loader' spawned object, then the animation loader (the original's A4). */
static void stand_debug_reload(ram_ptr<struct player> player, uint32_t &count, uint32_t &loader_facing, uint32_t &palette, uint32_t &anim_loader)
{
	cycles(20);
	player_colours_load(count, loader_facing);
	palette = GFX_RAM_900020;
	cycles(30);
	palette_rows_full_bright(palette);
	palette = 0x900200u;
	cycles(30);
	palette_rows_full_bright(palette);
	cycles(14);
	cycles(18);
	player_match_init(player, count, anim_loader);
	cycles(18);
	player_methods(player).spawn_obj_type_8f(pointer_to(anim_loader));
	player->step_index = 2u;
	player->step_index_anim = 2u;
	set_low_word(count, 2u);
	cycles(46);
	anim_loader = set_animation_reset(2u, player, count, loader_facing, palette);
}

/* Starts a normal attack (the state's attack arm takes it from substate 0) and loads the player's reaction
   pair. */
static void normal_attack_start(ram_ptr<struct player> player)
{
	player->state = PLAYER_NORMAL_ATTACK;
	player->block_timer = 0u;
	player->throw_refused = 0u;
	player->attack_flag = 1u;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(108);
	player_methods(player).player_reaction_pair_load();
}

/* Starts blocking: standing (substate 0, animation 0x12) or crouching (substate 4, animation 0x16), with the
   animation index the caller's D0 holds. 'anim_group' the started animation's group (the original's D1).
   'loader_facing' the facing the animation loader leaves (the original's D2). 'anim_record' the animation record
   (the original's A0). 'anim_loader' the animation loader entry (the original's A4). */
static uint32_t block_start(ram_ptr<struct player> player, bool crouching, uint32_t anim_index, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->state = PLAYER_BLOCKING;
	player->substate = crouching ? 4u : 0u;
	player->state_variant = 0u;
	player->block_timer = 0u;
	set_low_word(anim_group, crouching ? 0x16u : 0x12u);
	cycles(82);
	return set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
}

/* The standing player's decisions, the first that holds taken: the round's win or loss, the state predicates'
   bank, the stand-to-crouch setters, the character's own (a normal attack), an up stick (a directional jump),
   blocking, a jump off the floor; else the walk: a new step restarts the step's animation, which advances, and
   the walk's velocity moves the player. 'loader_facing' loader facing handed on (the original's D2). 'frames_left'
   frames left handed on (the original's D3). 'anim_record' animation record handed on (the original's A0).
   'anim_loader' animation loader handed on (the original's A4). */
static void stand_decide(ram_ptr<struct player> &player, uint32_t &count, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t anim_index = 0, ignored = 0, ignored_2 = 0;

	cycles(18);
	bool zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(count, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles(18);
	zero = player_methods(player).state_pred_bank();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		state_decide_chain(count, loader_facing, frames_left, kept_word, anim_record, anim_loader, player);
		return;
	}
	cycles(18);
	player_methods(player).state_setter_bank(ignored, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).stand_crouch_start(count, loader_facing, frames_left, kept_word, anim_record, anim_loader);
		return;
	}
	cycles(18);
	player_methods(player).char_dispatch_i_call(count, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		normal_attack_start(player);
		return;
	}
	cycles(18);
	zero = player_methods(player).lib_stick_bit3();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_jump_directional(count, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles(18);
	state_pred_a(player, anim_index, count, loader_facing, frames_left, ignored_2, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = block_start(player, false, anim_index, count, loader_facing, anim_record);
		return;
	}
	cycles(18);
	ignored = player_methods(player).pos_y_floor_clamp(zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = player_methods(player).set_state_jump_plain(count, loader_facing, anim_record);
		return;
	}
	set_low_byte(count, player->step_index_anim);
	const uint8_t step_changed = player->step_index ^ count;
	cycles((step_changed == 0u) ? 38 : 36);
	if (step_changed != 0u)
	{
		player->step_index_anim = player->step_index;
		set_low_word(count, 0u);
		cycles(46);
		anim_loader = set_animation_prologue(step_changed, player, count, loader_facing, ignored_2);
	}
	cycles(18);
	anim::advance(player, count, ignored_2);
	cycles(10);
	anim_record = player_methods(player).step_velocity_integrate(loader_facing);
}

/* The standing state's frame: picks the step from the stick; in debug mode with debug switch 0x10, a press of
   buttons 0x30 cycles the portrait and Start the character (the 16 characters, then Akuma), clearing the player's
   bytes +0x80 to +0xFF, and the player is set up again; otherwise the stand's decisions run (stand_decide).
   'frame_word' frame slot word; the debug clear count (the original's D1). 'loader_facing' loader facing handed on
   (the original's D2). 'frames_left' frames left handed on (the original's D3). 'anim_record' debug clear cursor,
   then the animation record handed on (the original's A0). 'anim_loader' animation loader handed on (the original's
   A4). */
uint32_t stand_frame(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t anim_record = 0;
	uint32_t count = frame_word;
	ram_ptr<struct player> player = p_player;
	bool decide = true;

	cycles(18);
	player_methods(player).step_select_from_input();
	cycles((debug_mode == 0u) ? 22 : 20);
	if (debug_mode != 0u)
	{
		cycles((debug_switches_a & 0x10u) == 0u ? 26 : 24);
		if ((debug_switches_a & 0x10u) != 0u)
		{
			const uint16_t pressed = ~player->prev_input & player->curr_input;
			cycles((pressed != 0x30u) ? 46 : 44);
			if (pressed != 0x30u)
			{
				cycles(18);
				bool no_start = false;
				player_methods(player).start_press_probe(count, no_start);
				cycles((!no_start) ? 10 : 8);
				decide = no_start;
				if (!no_start)
				{
					cycles((player->char_akuma == 0u) ? 22 : 20);
					if (player->char_akuma == 0u)
					{
						player->character++;
						const uint8_t character = player->character & 0xFu;
						player->character = character;
						cycles((character != 0u) ? 46 : 44);
						if (character == 0u)
						{
							player->char_akuma = 1u;
							cycles(16);
						}
					}
					else
					{
						player->char_akuma = 0u;
						cycles(26);
					}
					anim_record = address_of(player) + 0x80u;
					set_low_word(count, 0x1Fu);
					cycles(20);
					uint16_t left = 0;
					do
					{
						mem_write32(anim_record, 0u);
						left = count - 1u;
						set_low_word(count, left);
						anim_record += 4u;
						cycles((left != 0xFFFFu) ? 22 : 26);
					} while (left != 0xFFFFu);
					stand_debug_reload(player, count, loader_facing, anim_record, anim_loader);
				}
			}
			else
			{
				player->colour++;
				player->colour &= 7u;
				cycles(46);
				stand_debug_reload(player, count, loader_facing, anim_record, anim_loader);
				decide = false;
			}
		}
	}
	if (decide)
	{
		stand_decide(player, count, loader_facing, frames_left, kept_word, anim_record, anim_loader);
	}
	frame_word = count;
	p_player = player;
	return anim_record;
}

/* Whether the player pressed its Start button (0x10 for player 1, 0x20 for player 2) on this frame: start_press's
   low byte holds the press, p_zero is set when there is none. 'start_press' low byte: the Start press (the original's
   D1). */
void player_methods::start_press_probe(uint32_t &start_press, bool &p_zero)
{
	uint8_t start_button = 0x10u;
	cycles((player->index == 0u) ? 30 : 28);
	if (player->index != 0u)
	{
		start_button = 0x20u;
		cycles(8);
	}
	const uint8_t pressed = start_button & ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u);
	cycles(48);
	set_low_byte(start_press, pressed);
	p_zero = pressed == 0u;
}

/* Sets the brightness of 0x100 colours from 'palette' to full (0xF000 in each word). 'palette' the first of the 0x100
   colours (the original's A0). */
void palette_rows_full_bright(uint32_t palette)
{
	uint16_t left = 7u;
	cycles(8);
	do
	{
		for (int pair = 0; pair < 8; pair++)
		{
			const uint32_t colours = io_read32(palette) | 0xF000F000u;
			io_write16(palette + 2u, colours);
			io_write16(palette, colours >> 16);
			palette += 4u;
		}
		left--;
		cycles((left != 0xFFFFu) ? 234 : 238);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* The shared per-player flag-cluster reset: the CPU's attack flag and the action bytes. */
void player_methods::player_field_clear(void)
{
	player->cpu_attack_flag = 0u;
	cycles(16);
	action_bytes_clear();
}

/* Clears the action's bytes: the attack flag, the reach and reaction overrides, both hit freezes, the hit
   influence given, the body offset and the sprite trails. */
void player_methods::action_bytes_clear(void)
{
	player->attack_flag = 0u;
	player->reach_override_on = 0u;
	player->reaction_override_on = 0u;
	player->hitfreeze_self = 0u;
	player->hitfreeze_target = 0u;
	player->hit_influence_b_given = 0u;
	player->body_offset_on = 0u;
	player->sprite_trails = 0u;
	cycles(144);
}

/* The human side's standing neutral-pose establisher -- the "standing, human" arm of the return_to_neutral
   dispatch. A CPU player is handed to cpu_neutral_stand_long. A human one faces its latch, picks its step from
   the stick and is put in the standing state; a pending wake-up first tries the character's reversal (to the
   special move's arm if it takes), then the standing arm runs. 'frame_word' the animation's frame word the state's
   handlers advance and leave (the original's D1). 'loader_facing' the facing the animation loader leaves (the
   original's D2). 'frames_left' the animation's frames left the crouch arm keeps, scratch elsewhere (the original's
   D3). 'throw_reach' the throw checks' reach in the low word, scratch elsewhere (the original's D4). 'anim_record'
   the animation record (the original's A0). 'anim_loader' the animation loader entry (the original's A4). */
void human_neutral_stand(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	player->special_cancel = 0u;
	player->special_cancel_b = 0u;
	cycles((player->human_controlled == 0u) ? 54 : 52);
	if (player->human_controlled == 0u)
	{
		player->draw_offset_x = 0u;
		cycles(34);
		player_methods(player).pick_win_quote(ignored, anim_loader);
		cycles(20);
		frame_word = player_methods(player).cpu_script_phase_reset(frame_word);
		cycles(12);
		p_player = player;
		cpu_neutral_stand_long(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	loader_facing = player_facing_latch_update(ignored);
	player->draw_offset_x = 0u;
	cycles(34);
	player_methods(player).step_select_from_input();
	player->step_index |= 2u;
	player->step_index_anim = player->step_index;
	cycles(58);
	player_methods(player).player_field_clear();
	/* The original's D0: the reversal's dispatch may leave it changed, and the standing arm takes it. */
	uint32_t reversal_taken = 0u;
	player->state = PLAYER_STANDING;
	player->substate = 0u;
	player->state_variant = 0u;
	set_low_byte(frame_word, player->wakeup_pending);
	player->wakeup_pending = 0u;
	cycles((uint8_t)frame_word == 0u ? 70 : 68);
	if ((uint8_t)frame_word != 0u)
	{
		cycles(18);
		player_methods(player).pick_win_quote(ignored, anim_loader);
		cycles(18);
		uint32_t ignored_2 = 0;
		bool no_reversal = false;
		reversal_taken = player_methods(player).reversal_entry_dispatch(frame_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, no_reversal);
		cycles((!no_reversal) ? 10 : 12);
		if (!no_reversal)
		{
			p_player = player;
			anim_record = player_arm_special(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	p_player = player;
	player_arm_stand((uint16_t)reversal_taken, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The human side's crouching neutral-pose establisher -- the "crouching, human" arm of the return_to_neutral
   dispatch and the crouch twin of human_neutral_stand (0x0784A6). A CPU player is handed to
   cpu_neutral_crouch_long. A human one faces its latch and is put in the crouching state; a pending wake-up
   first tries the character's reversal, then animation 4 starts and the crouching arm runs. 'frame_word' the
   animation's frame word the state's handlers advance and leave (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'frames_left' the animation's frames left the crouch arm keeps,
   scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low word, scratch elsewhere
   (the original's D4). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader
   entry (the original's A4). */
uint32_t human_neutral_crouch(uint32_t &frame_word, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t loader_facing = 0;
	uint32_t work = frame_word;
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0, ignored_2 = 0;

	player->special_cancel = 0u;
	player->special_cancel_b = 0u;
	cycles((player->human_controlled == 0u) ? 54 : 52);
	if (player->human_controlled == 0u)
	{
		cycles(18);
		uint32_t ignored_3 = 0;
		player_methods(player).pick_win_quote(ignored, ignored_3);
		player->draw_offset_x = 0u;
		cycles(36);
		work = player_methods(player).cpu_script_phase_reset(work);
		cycles(12);
		frame_word = work;
		p_player = player;
		cpu_neutral_crouch_long(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return loader_facing;
	}
	cycles(18);
	loader_facing = player_facing_latch_update(ignored);
	player->draw_offset_x = 0u;
	player->state = PLAYER_CROUCHING;
	cycles(50);
	player_methods(player).player_field_clear();
	player->substate = 0u;
	player->state_variant = 0u;
	set_low_byte(work, player->wakeup_pending);
	player->wakeup_pending = 0u;
	cycles((uint8_t)work == 0u ? 70 : 68);
	if ((uint8_t)work != 0u)
	{
		cycles(18);
		player_methods(player).pick_win_quote(ignored, anim_loader);
		cycles(18);
		bool no_reversal = false;
		ignored = player_methods(player).reversal_entry_dispatch(work, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, no_reversal);
		cycles((!no_reversal) ? 10 : 12);
		if (!no_reversal)
		{
			frame_word = work;
			p_player = player;
			anim_record = player_arm_special(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return loader_facing;
		}
	}
	set_low_word(work, 4u);
	uint32_t anim_index = 2u;
	cycles(30);
	bool negative = false;
	set_animation(player, anim_index, work, loader_facing, ignored_2, anim_loader, negative);
	cycles(14);
	frame_word = work;
	p_player = player;
	player_arm_crouch(frame_word, loader_facing, throw_reach, anim_record, anim_loader, frames_left, p_player);
	return loader_facing;
}

/* Puts the player in the crouch state (2, substate 2) with its move fields cleared and its animation 6, and runs
   the crouching arm. 'anim_group' crouch animation group word (the original's D1). 'loader_facing' loader facing
   handed on (the original's D2). */
void player_crouch_enter(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	loader_facing = player_facing_latch_update(ignored);
	player->special_cancel = 0u;
	player->special_cancel_b = 0u;
	player->draw_offset_x = 0u;
	player->state = PLAYER_CROUCHING;
	player->substate = 2u;
	player->cpu_attack_flag = 0u;
	player->state_variant = 0u;
	player->wakeup_pending = 0u;
	set_low_word(anim_group, 6u);
	cycles(146);
	anim_loader = set_animation_reset(0u, player, anim_group, loader_facing, ignored_2);
	cycles(14);
	p_player = player;
	player_arm_crouch(anim_group, loader_facing, kept_word, ignored_2, anim_loader, anim_frames_left, p_player);
}

/* Puts the player back in the neutral jump state (4, substate 4): a CPU player through cpu_neutral_jump, a human
   one by clearing its move fields, requesting its sounds and, after a pending wake-up's reversal try, setting
   animation 0xA and running the jumping arm. 'frame_word' the animation's frame word the state's handlers advance
   and leave (the original's D1). 'loader_facing' the facing the animation loader leaves (the original's D2).
   'frames_left' the animation's frames left the crouch arm keeps, scratch elsewhere (the original's D3).
   'throw_reach' the throw checks' reach in the low word, scratch elsewhere (the original's D4). 'anim_record' the
   animation record (the original's A0). 'anim_loader' the animation loader entry (the original's A4). */
void player_return_to_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t wakeup_word = frame_word;
	ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	player->special_cancel = 0u;
	player->special_cancel_b = 0u;
	cycles((player->human_controlled == 0u) ? 54 : 52);
	if (player->human_controlled == 0u)
	{
		player->draw_offset_x = 0u;
		cycles(34);
		player_methods(player).pick_win_quote(ignored, anim_loader);
		cycles(20);
		wakeup_word = player_methods(player).cpu_script_phase_reset(wakeup_word);
		cycles(12);
		frame_word = wakeup_word;
		p_player = player;
		cpu_neutral_jump(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	/* The original's D0, which the latch update and the reversal's dispatch leave and the animation takes. */
	uint32_t reversal_taken = 0;
	loader_facing = player_facing_latch_update(reversal_taken);
	player->draw_offset_x = 0u;
	cycles(34);
	player_methods(player).player_field_clear();
	player->state = PLAYER_JUMPING;
	player->substate = 4u;
	player->state_variant = 0u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x700u;
	player->air_state = 0u;
	cycles(98);
	sound_req_pair(player, wakeup_word, loader_facing, frames_left, anim_loader);
	set_low_byte(wakeup_word, player->wakeup_pending);
	player->wakeup_pending = 0u;
	cycles((uint8_t)wakeup_word == 0u ? 42 : 40);
	if ((uint8_t)wakeup_word != 0u)
	{
		cycles(18);
		player_methods(player).pick_win_quote(ignored, anim_loader);
		cycles(18);
		uint32_t ignored_2 = 0;
		bool no_reversal = false;
		reversal_taken = player_methods(player).reversal_entry_dispatch(wakeup_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, no_reversal);
		cycles((!no_reversal) ? 10 : 12);
		if (!no_reversal)
		{
			frame_word = wakeup_word;
			p_player = player;
			anim_record = player_arm_special(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
			return;
		}
	}
	set_low_word(wakeup_word, 0xAu);
	cycles(26);
	anim_loader = set_animation_reset(reversal_taken, player, wakeup_word, loader_facing, anim_record);
	cycles(14);
	frame_word = wakeup_word;
	p_player = player;
	player_arm_jump(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The shared "clear and go airborne" entry into the plain (falling) jump state: clears the special cancels and the
   draw offset; only anim_group's low word and loader_facing's low byte come back changed. 'anim_group' the started
   animation's group (the original's D1). 'loader_facing' the facing the animation loader leaves (the original's D2).
   'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (the original's
   A4). */
void player_methods::jump_plain_clear_entry(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t facing = loader_facing;
	uint32_t group_word = 0;

	player->special_cancel = 0u;
	player->special_cancel_b = 0u;
	player->draw_offset_x = 0u;
	cycles(58);
	anim_loader = set_state_jump_plain(group_word, facing, anim_record);
	set_low_word(anim_group, group_word);
	set_low_byte(loader_facing, facing);
}

/* The reversal entries' dispatch, on a wake-up: (a port's Training Mode may first put a reversal in the record) runs
   the character's reversal check from the table at char_dispatch_e_reversal_entry (Akuma's entry 0x10, the old
   characters' 0x11 on). When it takes (p_zero clear), the player faces its latch, its win quote is set to 4 and it
   hands back 1; else what the check left (0 before it). Only throw_reach's low word comes back changed.
   'reversal_taken' 1 when a reversal was put in, else 0 (the original's D0). 'wakeup_word' the wake-up flag in the
   low byte, then what the character's check leaves (the original's D1). 'loader_facing' the facing the animation
   loader leaves (the original's D2). 'frames_left' the animation's frames left, scratch for the checks (the
   original's D3). 'throw_reach' the throw checks' reach in the low word (the original's D4). 'check_handler' the
   character's reversal check's address (the original's A0). 'anim_loader' the animation loader entry (the original's
   A4). */
uint32_t player_methods::reversal_entry_dispatch(uint32_t &wakeup_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &check_handler, uint32_t &anim_loader, bool &p_zero)
{
	uint32_t reach_word = throw_reach;

	/* (a port's reversal, game/reversal.h: put in the record as the move's command would have put it) */
	if (game_reversal_hook)
	{
		uint8_t hooked_id = 0, hooked_strength = 0;

		if (game_reversal_hook((player.address & 0xFFFFFFu) == PLAYER_ADDRESS(1u) ? 1 : 0, &hooked_id,
			&hooked_strength))
		{
			player->reversal_flag = 1u;
			player->reversal_commit_latch = 1u;
			player->reversal_id = hooked_id;
			player->reversal_strength = hooked_strength;
		}
	}

	uint8_t slot = player->character;
	cycles((player->char_akuma == 0u) ? 34 : 32);
	if (player->char_akuma == 0u)
	{
		cycles((player->char_old == 0u) ? 22 : 20);
		if (player->char_old != 0u)
		{
			slot += 0x11u;
			cycles(8);
		}
	}
	else
	{
		slot = 0x10u;
		cycles(14);
	}
	uint32_t handler = PROGRAM32(char_dispatch_e_reversal_entry_ADDRESS + (int16_t)((uint32_t)(int8_t)slot << 2));
	uint32_t reversal_taken = 0u;
	cycles(52);
	switch (handler)
	{
	case ryu_reversal_entry_e_ADDRESS:
		ryu(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case honda_reversal_entry_e_ADDRESS:
		honda(player).reversal_entry_e(reversal_taken, wakeup_word, loader_facing, frames_left, reach_word, handler, anim_loader, p_zero);
		break;
	case blanka_reversal_entry_e_ADDRESS:
		reversal_taken = blanka(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case guile_reversal_entry_e_ADDRESS:
		guile(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case ken_reversal_entry_e_ADDRESS:
		ken(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case chun_reversal_entry_e_ADDRESS:
		reversal_taken = chun(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case zangief_reversal_entry_e_ADDRESS:
		zangief(player).reversal_entry_e(reversal_taken, wakeup_word, loader_facing, frames_left, reach_word, handler, anim_loader, p_zero);
		break;
	case dhalsim_reversal_entry_e_ADDRESS:
		dhalsim(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case dictator_reversal_entry_e_ADDRESS:
		dictator(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case sagat_reversal_entry_e_ADDRESS:
		sagat(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case boxer_reversal_check_ADDRESS:
		boxer(player).reversal_check(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case claw_reversal_entry_e_ADDRESS:
		reversal_taken = claw(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case cammy_reversal_entry_e_ADDRESS:
		reversal_taken = cammy(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case hawk_reversal_entry_e_ADDRESS:
		hawk(player).reversal_entry_e(reversal_taken, wakeup_word, loader_facing, frames_left, reach_word, handler, anim_loader, p_zero);
		break;
	case fei_reversal_entry_e_ADDRESS:
		reversal_taken = fei(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case deejay_reversal_entry_e_ADDRESS:
		deejay(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case old_ryu_ken_reversal_entry_e_ADDRESS:
		old_ryu_ken(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case old_honda_reversal_entry_e_ADDRESS:
		reversal_taken = old_honda(player).reversal_entry_e(wakeup_word, p_zero);
		break;
	case old_blanka_reversal_entry_e_ADDRESS:
		reversal_taken = old_blanka(player).reversal_entry_e(wakeup_word, p_zero);
		break;
	case old_guile_reversal_entry_e_ADDRESS:
		reversal_taken = old_guile(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case old_chun_reversal_entry_e_ADDRESS:
		reversal_taken = old_chun(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case old_zangief_reversal_entry_e_ADDRESS:
		old_zangief(player).reversal_entry_e(reversal_taken, wakeup_word, loader_facing, frames_left, reach_word, handler, anim_loader, p_zero);
		break;
	case old_dhalsim_reversal_entry_e_ADDRESS:
		old_dhalsim(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case old_dictator_reversal_entry_e_ADDRESS:
		reversal_taken = old_dictator(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case old_sagat_reversal_entry_e_ADDRESS:
		old_sagat(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case old_boxer_reversal_check_ADDRESS:
		old_boxer(player).reversal_check(reversal_taken, wakeup_word, handler, p_zero);
		break;
	case old_claw_reversal_entry_e_ADDRESS:
		reversal_taken = old_claw(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case old_cammy_reversal_entry_e_ADDRESS:
		reversal_taken = old_cammy(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case old_hawk_reversal_entry_e_ADDRESS:
		reversal_taken = old_hawk(player).reversal_entry_e(wakeup_word, loader_facing, frames_left, reach_word, handler, anim_loader, p_zero);
		break;
	case old_fei_reversal_entry_e_ADDRESS:
		reversal_taken = old_fei(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case old_deejay_reversal_entry_e_ADDRESS:
		reversal_taken = old_deejay(player).reversal_entry_e(wakeup_word, handler, p_zero);
		break;
	case akuma_reversal_entry_e_ADDRESS:
		akuma(player).reversal_entry_e(reversal_taken, wakeup_word, handler, p_zero);
		break;
	default:
		invalid_jump(handler);
	}
	cycles(p_zero ? 10 : 8);
	if (!p_zero)
	{
		player->facing = player->facing_latch;
		player->win_quote = 4u;
		player->win_quote_sub = 0u;
		reversal_taken = 1u;
		cycles(56);
	}
	cycles(16);
	set_low_word(throw_reach, reach_word);
	check_handler = handler;
	return reversal_taken;
}

/* At a KO, give the WINNER a victory line chosen from the LOSER's state: after a combo, quote 1 with the combo's
   length less one and the big hits counted; when this player is KO'd (life negative) by a class-bit-6 hit and the
   opponent still stands, quote 5. Clears the player's combo and big hit counts. p_player_2 hands back the opponent
   when it was looked up; combo_byte's low byte the combo counter less one. 'combo_byte' low byte: the combo counter
   less one (the original's D0). */
void player_methods::pick_win_quote(uint32_t &combo_byte, ram_ref<struct player> p_player_2)
{
	ram_ptr<struct player> opponent = p_player_2;

	const uint8_t combo_counter = player->combo_counter;
	const uint8_t combo_less_one = (uint8_t)(combo_counter - 1u);
	cycles((combo_counter == 0u) ? 26 : 24);
	if (combo_counter != 0u)
	{
		opponent = pointer_to((int16_t)player->opponent);
		opponent->win_quote = 1u;
		opponent->win_quote_sub = combo_less_one;
		opponent->big_hit_count_won = player->big_hit_count;
		player->combo_counter = 0u;
		player->big_hit_count = 0u;
		cycles(108);
		set_low_byte(combo_byte, combo_less_one);
		p_player_2 = opponent;
		return;
	}
	cycles((int16_t)player->life >= 0 ? 22 : 20);
	if ((int16_t)player->life < 0)
	{
		opponent = pointer_to((int16_t)player->opponent);
		cycles((int16_t)opponent->life < 0 ? 34 : 32);
		if ((int16_t)opponent->life >= 0)
		{
			cycles((player->ko_by_class_bit6 == 0u) ? 22 : 20);
			if (player->ko_by_class_bit6 != 0u)
			{
				opponent->win_quote = 5u;
				opponent->win_quote_sub = 0u;
				cycles(32);
			}
		}
	}
	player->combo_counter = 0u;
	player->big_hit_count = 0u;
	cycles(48);
	set_low_byte(combo_byte, combo_less_one);
	p_player_2 = opponent;
}

/* The standing frame's checks in order, noting each in neutral_pose (+0x127): the round's win or loss (2), the
   floor (0xC), the state predicates' bank (4); then in an action mode an up stick (8) and the stand-to-crouch
   setters (0xA), or else the setters (6) and an up stick (8). Hands back the original's zero flag: set only when
   the action mode's setters take, or when neither the setters nor an up stick do. */
bool player_methods::player_stand_checks(void)
{
	const auto done = [](bool result)
	{
		cycles(20);
		return result;
	};
	uint32_t ignored = 0;

	player->neutral_pose = 2u;
	cycles(34);
	bool zero = set_state_win_lose();
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		return done(false);
	}
	player->neutral_pose = 0xCu;
	cycles(34);
	pos_y_floor_clamp(zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		return done(false);
	}
	player->neutral_pose = 4u;
	cycles(34);
	zero = state_pred_bank();
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		return done(false);
	}
	cycles((player->action_mode != 0u) ? 22 : 20);
	if (player->action_mode != 0u)
	{
		player->neutral_pose = 8u;
		cycles(34);
		zero = lib_stick_bit3();
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			return done(false);
		}
		player->neutral_pose = 0xAu;
		cycles(34);
		state_setter_bank(ignored, zero);
		cycles((!zero) ? 10 : 8);
		return done(!zero);
	}
	player->neutral_pose = 6u;
	cycles(34);
	state_setter_bank(ignored, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		player->neutral_pose = 8u;
		cycles(34);
		zero = lib_stick_bit3();
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(10);
			return done(true);
		}
	}
	return done(false);
}

namespace
{
/* The crouching state's substates: player_arm_crouch_table's entries. */
namespace crouch_sub { enum : uint8_t { HOLD = 0, RISE = 2 }; }
}

/* The human state table's crouching arm, entered when the state byte +0x03 is 2: holding the crouch or rising
   from it. 'frame_word' substate jump offset, then the frame slot handed on (the original's D1). 'anim_record'
   animation record handed on (the original's A0). */
void player_arm_crouch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_anim_frames_left, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, player_arm_crouch_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case crouch_sub::HOLD:
		human_crouch_hold(frame_word, loader_facing, kept_word, anim_record, anim_loader, p_anim_frames_left, p_player);
		return;
	case crouch_sub::RISE:
		human_crouch_rise(frame_word, loader_facing, kept_word, anim_record, anim_loader, p_anim_frames_left, p_player);
		return;
	default:
		invalid_jump(player_arm_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouch held: advances the animation; leaves for a fall off the floor, the round's end, the state bank's chain;
   when the setters' bank (state_setter_bank) takes, the character's crouching attack (j) or a crouching block; else
   the character's attack (i), an up stick's jump or a standing block. With nothing taken, a crouch not yet at frame
   2 moves to the rise (animation 6 from the frame reached, keeping its frames left). 'frame_word' frame slot, then
   the animation group word handed on (the original's D1). 'anim_record' animation record handed on (the original's
   A0). */
void human_crouch_hold(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_anim_frames_left, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t block_anim_index = 0, ignored = 0, ignored_2 = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(18);
	ignored_2 = player_methods(player).pos_y_floor_clamp(zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = player_methods(player).set_state_jump_plain(frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	cycles(18);
	zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	zero = player_methods(player).state_pred_bank();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		p_player = player;
		state_decide_chain(frame_word, loader_facing, p_anim_frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	player_methods(player).state_setter_bank(ignored_2, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(18);
		char_dispatch_j_call(player, frame_word, loader_facing, p_anim_frames_left, kept_word, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			normal_attack_start(player);
			p_player = player;
			return;
		}
		cycles(18);
		state_pred_a(player, block_anim_index, frame_word, loader_facing, p_anim_frames_left, anim_record, zero);
		cycles((!zero) ? 10 : 12);
		if (zero)
		{
			cycles(16);
			return;
		}
		anim_loader = block_start(player, true, block_anim_index, frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	cycles(18);
	player_methods(player).char_dispatch_i_call(frame_word, loader_facing, p_anim_frames_left, kept_word, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		normal_attack_start(player);
		p_player = player;
		return;
	}
	cycles(18);
	zero = player_methods(player).lib_stick_bit3();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_jump_directional(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	state_pred_a(player, block_anim_index, frame_word, loader_facing, p_anim_frames_left, anim_record, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = block_start(player, false, block_anim_index, frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 2u) ? 26 : 28);
	if (frame != 2u)
	{
		player->substate += 2u;
		uint32_t anim_index = (uint8_t)player->anim_frame;
		set_low_word(p_anim_frames_left, player->anim_frames_left);
		set_low_word(frame_word, 6u);
		cycles(66);
		bool negative = false;
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		player->anim_frames_left = p_anim_frames_left;
		cycles(12);
	}
	cycles(16);
}

/* The rise from the crouch: advances the animation; leaves for a fall off the floor, the round's end, the state
   bank's chain; when the setters' bank does not take, the character's attack (i), an up stick's jump or a
   standing block, and the stand once the animation's frame goes negative; when it takes, the character's
   crouching attack (j) or a crouching block, and back to the hold (animation 4 from the frame reached) unless
   facing is 2. 'frame_word' frame slot, then the animation group word handed on (the original's D1). 'kept_word'
   word kept across the checks, handed on (the original's D4). 'anim_record' animation record handed on (the
   original's A0). */
void human_crouch_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_anim_frames_left, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t block_anim_index = 0, ignored = 0, ignored_2 = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(18);
	ignored_2 = player_methods(player).pos_y_floor_clamp(zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = player_methods(player).set_state_jump_plain(frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	cycles(18);
	zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	zero = player_methods(player).state_pred_bank();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		p_player = player;
		state_decide_chain(frame_word, loader_facing, p_anim_frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	player_methods(player).state_setter_bank(ignored_2, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(18);
		player_methods(player).char_dispatch_i_call(frame_word, loader_facing, p_anim_frames_left, kept_word, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			normal_attack_start(player);
			p_player = player;
			return;
		}
		cycles(18);
		zero = player_methods(player).lib_stick_bit3();
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			player_methods(player).set_state_jump_directional(frame_word, loader_facing, anim_record, anim_loader);
			p_player = player;
			return;
		}
		cycles(18);
		state_pred_a(player, block_anim_index, frame_word, loader_facing, p_anim_frames_left, anim_record, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			anim_loader = block_start(player, false, block_anim_index, frame_word, loader_facing, anim_record);
			p_player = player;
			return;
		}
		cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
		if ((int16_t)player->anim_frame < 0)
		{
			p_player = player;
			human_neutral_stand(frame_word, loader_facing, p_anim_frames_left, kept_word, anim_record, anim_loader, p_player);
			return;
		}
		cycles(16);
		return;
	}
	cycles(18);
	char_dispatch_j_call(player, frame_word, loader_facing, p_anim_frames_left, kept_word, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		normal_attack_start(player);
		p_player = player;
		return;
	}
	cycles(18);
	state_pred_a(player, block_anim_index, frame_word, loader_facing, p_anim_frames_left, anim_record, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = block_start(player, true, block_anim_index, frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	cycles((player->facing == 2u) ? 26 : 24);
	if (player->facing != 2u)
	{
		player->substate = 0u;
		uint32_t anim_index = (uint8_t)player->anim_frame;
		set_low_word(frame_word, 4u);
		set_low_word(p_anim_frames_left, player->anim_frames_left);
		cycles(66);
		bool negative = false;
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		player->anim_frames_left = p_anim_frames_left;
		cycles(12);
	}
	cycles(16);
}

namespace
{
/* The jumping state's substates: player_arm_jump_table's entries. */
namespace jump_sub { enum : uint8_t { TAKEOFF = 0, AIRBORNE = 2, LANDING = 4, HOLD = 6, WALL_CLING = 8 }; }
}

/* The human state table's jumping arm, entered when the state byte +0x03 is 4: the take-off, the flight, the
   flight after an air attack, the landing and Chun-Li's and Vega's wall cling. 'frame_word' substate jump offset,
   then the frame slot handed on (the original's D1). 'frames_left' frames left handed on (the original's D3). */
void player_arm_jump(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, player_arm_jump_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case jump_sub::TAKEOFF:
		player_methods(p_player).human_jump_takeoff(frame_word, anim_record);
		return;
	case jump_sub::AIRBORNE:
		human_jump_airborne(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	case jump_sub::HOLD:
		jump_hold(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	case jump_sub::LANDING:
		human_jump_landing(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	case jump_sub::WALL_CLING:
		player_methods(p_player).human_jump_wall_cling((uint8_t)substate, frame_word, loader_facing, anim_record, anim_loader);
		return;
	default:
		invalid_jump(player_arm_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The jump's take-off: advances the animation and, at its frame 0, goes airborne (the flight's substate, the air
   state and the CPU's attack flag set). Only frame_word's low word comes back changed. 'frame_word' low word: the
   frame word of the record left (the original's D1). 'anim_record' the animation record gone on to (the original's
   A0). */
void player_methods::human_jump_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		player->cpu_attack_flag = 1u;
		cycles(48);
	}
	cycles(16);
}

/* The jump's flight: the character's air attack check (char_dispatch_k_call). None (zero): the flight goes on
   (human_jump_flight). A negative result starts the attack in place: the reaction pair loaded, the attack flags set,
   then either a frame of hit freeze counted down or friction and the animation. Otherwise the attack moves to the
   flight's hold (substate 6). 'frame_word' frame slot handed on (the original's D1). 'loader_facing' loader facing
   handed on (the original's D2). 'frames_left' frames left handed on (the original's D3). 'anim_loader' animation
   loader handed on (the original's A4). */
void human_jump_airborne(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool zero = false, negative = false;

	cycles(18);
	player_methods(player).char_dispatch_k_call(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero, negative);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_player = player;
		human_jump_flight(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(negative ? 10 : 12);
	if (negative)
	{
		cycles(20);
		player_methods(player).player_reaction_pair_load();
		player->attack_flag = 1u;
		player->cpu_attack_flag = 1u;
		player->substate = 0u;
		player->state_variant = 0u;
		cycles((player->hitfreeze_counter == 0u) ? 86 : 84);
		if (player->hitfreeze_counter == 0u)
		{
			cycles(18);
			apply_friction(player);
			cycles(10);
			anim::advance(player, frame_word, anim_record);
			p_player = player;
			return;
		}
		player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	player->substate = 6u;
	player->attack_flag = 1u;
	player->cpu_attack_flag = 1u;
	cycles(68);
	player_methods(player).player_reaction_pair_load();
	p_player = player;
	jump_hold(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
}

/* The flight after an air attack: a frame of hit freeze is counted down; otherwise the special cancel window
   counts down and the flight goes on (human_jump_flight). 'frame_word' frame slot handed on (the original's D1).
   'loader_facing' loader facing handed on (the original's D2). 'frames_left' frames left handed on (the original's
   D3). 'anim_record' animation record handed on (the original's A0). 'anim_loader' animation loader handed on (the
   original's A4). */
void jump_hold(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	tick_down(p_player->special_cancel);
	human_jump_flight(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
}

/* The flight's frame: counts the second special cancel window down and applies friction. Falling onto the floor
   lands: the move fields cleared, the landing substate (4) with its animation 0xA and sounds, then the round's
   end or the state bank's chain (throw_refused set while it runs). In the air, Chun-Li and Vega (unless the round
   is won, a wall jump's frames run, they are below 0x68 or not moving across) cling to a wall or corner they touch
   while holding toward it: the cling substate (8) for 6 frames, animation 0x4C (Chun-Li) or 0x50. Otherwise the
   animation advances. 'frame_word' frame slot, then the landing or jump animation group (the original's D1).
   'loader_facing' loader facing; also the input word for the toward test (the original's D2). 'frames_left' frames
   left, also the third sound word (the original's D3). 'anim_record' animation record handed on (the original's A0).
   'anim_loader' animation loader handed on (the original's A4). */
void human_jump_flight(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	const auto advance = [&]()
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
	};

	tick_down(player->special_cancel_b);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		uint32_t anim_index = 0;
		bool zero = false;
		{ uint32_t scratch = 0; floor_clamp(player, anim_index, frame_word, zero); }
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			cycles(18);
			player_methods(player).player_field_clear();
			player->substate = 4u;
			player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x700u;
			player->air_state = 0u;
			cycles(66);
			sound_req_pair(player, frame_word, loader_facing, frames_left, anim_loader);
			set_low_word(frame_word, 0xAu);
			cycles(26);
			anim_loader = set_animation_reset(anim_index, player, frame_word, loader_facing, anim_record);
			cycles(18);
			zero = set_state_win_lose();
			cycles((!zero) ? 10 : 12);
			if (!zero)
			{
				player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
				p_player = player;
				return;
			}
			player->throw_refused = 1u;
			cycles(34);
			zero = player_methods(player).state_pred_bank();
			cycles((!zero) ? 10 : 12);
			if (!zero)
			{
				p_player = player;
				state_decide_chain(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
				return;
			}
			player->throw_refused = 0u;
			cycles(32);
			return;
		}
	}
	cycles((player->character == CHAR_CLAW) ? 26 : 24);
	if (player->character != CHAR_CLAW)
	{
		cycles((player->character != CHAR_CHUN) ? 26 : 28);
		if (player->character != CHAR_CHUN)
		{
			advance();
			return;
		}
	}
	cycles((round_winner != 0u) ? 22 : 24);
	if (round_winner != 0u)
	{
		advance();
		return;
	}
	cycles((player->wall_jump_frames == 0u) ? 22 : 20);
	if (player->wall_jump_frames != 0u)
	{
		player->wall_jump_frames--;
		cycles(26);
		advance();
		return;
	}
	cycles(((uint16_t)player->pos_y < 0x68u) ? 26 : 24);
	if ((uint16_t)player->pos_y < 0x68u)
	{
		advance();
		return;
	}
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x == 0u)
	{
		advance();
		return;
	}
	/* The side touched (1 or 2), less one: the stick's bit toward it, and the facing away from it. */
	uint8_t side = player->wall_contact;
	cycles((side != 0u) ? 22 : 20);
	if (side == 0u)
	{
		side = player->cornered_flag;
		cycles((side == 0u) ? 22 : 20);
		if (side == 0u)
		{
			advance();
			return;
		}
	}
	side--;
	set_low_word(loader_facing, player->curr_input);
	const uint32_t toward = shl32(1u, (int)(side & 0x1Fu));
	cycles((loader_facing & toward) == 0u ? 32 : 30);
	if ((loader_facing & toward) == 0u)
	{
		advance();
		return;
	}
	player->facing = side;
	player->substate = 8u;
	player->wall_cling_frames = 6u;
	cycles(62);
	player_methods(player).action_bytes_clear();
	player->special_cancel = 0u;
	player->special_cancel_b = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, loader_facing, frames_left, anim_loader);
	set_low_word(frame_word, 0x4Cu);
	cycles((player->character == CHAR_CHUN) ? 34 : 32);
	if (player->character != CHAR_CHUN)
	{
		set_low_word(frame_word, 0x50u);
		cycles(8);
	}
	cycles(10);
	anim_loader = set_animation_reset(side, player, frame_word, loader_facing, anim_record);
	p_player = player;
}

/* The jump's landing: leaves for the round's end or the state bank's chain; when the setters' bank takes, clears
   the landing count and takes the character's crouching attack (j), a crouching block or the crouch; else the
   character's attack (i), an up stick's jump or a standing block. With nothing taken, the landing's count (the
   high byte of speed_select_timer, 7 at the landing) runs down, and at its end the player stands. 'frame_word' frame
   slot, then the animation group word handed on (the original's D1). 'frames_left' frames left handed on (the
   original's D3). 'kept_word' word kept across the checks, handed on (the original's D4). 'anim_record' animation
   record handed on (the original's A0). */
void human_jump_landing(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	bool zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	zero = player_methods(player).state_pred_bank();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		p_player = player;
		state_decide_chain(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	uint32_t ignored = 0;
	player_methods(player).state_setter_bank(ignored, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		player->speed_select_timer &= 0xFFu;
		cycles(34);
		char_dispatch_j_call(player, frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			normal_attack_start(player);
			p_player = player;
			return;
		}
		cycles(18);
		uint32_t anim_index = 0, ignored_2 = 0;
		state_pred_a(player, anim_index, frame_word, loader_facing, frames_left, ignored_2, zero);
		cycles((!zero) ? 10 : 12);
		if (zero)
		{
			cycles(10);
			player_methods(player).stand_crouch_start(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader);
			p_player = player;
			return;
		}
		anim_loader = block_start(player, true, anim_index, frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	cycles(18);
	player_methods(player).char_dispatch_i_call(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		normal_attack_start(player);
		p_player = player;
		return;
	}
	cycles(18);
	zero = player_methods(player).lib_stick_bit3();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_jump_directional(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	uint32_t anim_index = 0;
	state_pred_a(player, anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = block_start(player, false, anim_index, frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	const uint8_t landing_left = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((landing_left - 1u & 0xFFu) << 8u);
	cycles((landing_left == 1u) ? 26 : 28);
	if (landing_left == 1u)
	{
		p_player = player;
		human_neutral_stand(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(16);
}

/* Clinging to the wall (wall_cling_frames counted down), then the wall jump: substate 2 again with its velocity
   and acceleration away from the wall, the facing turned, 9 frames of wall jump, animation 0x4E (Chun-Li) or 0x52
   from anim_index. Only 'anim_group's low word and 'loader_facing's low byte come back changed. 'anim_group' wall
   jump animation group word (the original's D1). */
void player_methods::human_jump_wall_cling(uint8_t anim_index, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t cling_frames = player->wall_cling_frames;
	player->wall_cling_frames = cling_frames - 1u;
	cycles((cling_frames != 1u) ? 26 : 24);
	if (cling_frames != 1u)
	{
		cycles(16);
	}
	else
	{
		player->substate = 2u;
		player->vel_x = 0x400;
		player->vel_y = 0x600;
		player->accel_x = 5;
		player->accel_y = 0x48;
		player->wall_jump_frames = 9u;
		const uint8_t facing = player->facing ^ 1u;
		player->facing = facing;
		cycles((facing != FACING_LEFT) ? 126 : 124);
		if (facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		anim_group = 0x4Eu;
		cycles((player->character == CHAR_CHUN) ? 34 : 32);
		if (player->character != CHAR_CHUN)
		{
			anim_group = 0x52u;
			cycles(8);
		}
		cycles(10);
		anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	}
}

namespace
{
/* The landing state's substates: player_arm_land_table's entries. */
namespace land_sub { enum : uint8_t { LANDING = 0, RECOVER = 2 }; }

/* The blocking state's substates: player_arm_block_table's entries. */
namespace block_sub { enum : uint8_t { STANDING = 0, STANDING_RELEASE = 2, CROUCHING = 4, CROUCHING_RELEASE = 6 }; }
}

/* The human state table's landing arm, entered when the state byte +0x03 is 6: the landing and its recovery.
   'frame_word' substate jump offset, then the frame slot handed on (the original's D1). 'frames_left' frames left
   handed on (the original's D3). 'kept_word' word kept across the checks, handed on (the original's D4). */
void player_arm_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, player_arm_land_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case land_sub::LANDING:
		human_landing(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
		return;
	case land_sub::RECOVER:
		human_landing_recover(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
		return;
	default:
		invalid_jump(player_arm_land_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The landing: advances the animation; leaves for the round's end; when the setters' bank takes, moves to the
   recovery and takes the character's crouching attack (j) or a crouching block, else the crouch once the frame
   goes negative or animation 0xE from the frame reached (keeping its frames left). Otherwise a sideways stick
   stands, or the character's attack (i), an up stick's jump, a standing block, the stand once the frame goes
   negative. 'frame_word' frame slot, then the animation group word handed on (the original's D1). 'frames_left'
   frames left handed on (the original's D3). 'kept_word' word kept across the checks, handed on (the original's D4). */
void human_landing(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	/* The original's A0: the animation record anim::advance leaves, which every call below receives. */
	uint32_t anim_record = 0;
	uint32_t block_anim_index = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	bool zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	uint32_t ignored = 0;
	player_methods(player).state_setter_bank(ignored, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		player->substate += 2u;
		cycles(34);
		char_dispatch_j_call(player, frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			normal_attack_start(player);
			p_player = player;
			return;
		}
		cycles(18);
		state_pred_a(player, block_anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			anim_loader = block_start(player, true, block_anim_index, frame_word, loader_facing, anim_record);
			p_player = player;
			return;
		}
		cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
		if ((int16_t)player->anim_frame < 0)
		{
			p_player = player;
			loader_facing = human_neutral_crouch(frame_word, frames_left, kept_word, anim_record, anim_loader, p_player);
			return;
		}
		uint32_t anim_index = (uint8_t)player->anim_frame;
		const uint16_t anim_frames_left = player->anim_frames_left;
		set_low_word(frame_word, 0xEu);
		cycles(50);
		bool negative = false;
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		player->anim_frames_left = anim_frames_left;
		cycles(28);
		return;
	}
	cycles((player->curr_input & 3u) != 0u ? 30 : 32);
	if ((player->curr_input & 3u) != 0u)
	{
		p_player = player;
		human_neutral_stand(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	player_methods(player).char_dispatch_i_call(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		normal_attack_start(player);
		p_player = player;
		return;
	}
	cycles(18);
	zero = player_methods(player).lib_stick_bit3();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_jump_directional(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	state_pred_a(player, block_anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = block_start(player, false, block_anim_index, frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		p_player = player;
		human_neutral_stand(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(16);
}

/* The landing's recovery: advances the animation; leaves for the round's end; when the setters' bank does not
   take, the character's attack (i), an up stick's jump or a standing block, else the stand once the frame goes
   negative or back to the landing with animation 0xC from the frame reached (keeping its frames left); when it
   takes, the character's crouching attack (j), a crouching block or the crouch once the frame goes negative.
   'frame_word' frame slot, then the animation group word handed on (the original's D1). 'frames_left' frames left
   handed on (the original's D3). 'kept_word' word kept across the checks, handed on (the original's D4). */
void human_landing_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	/* The original's A0: the animation record anim::advance leaves, which every call below receives. */
	uint32_t anim_record = 0;
	uint32_t block_anim_index = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	bool zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	uint32_t ignored = 0;
	player_methods(player).state_setter_bank(ignored, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(18);
		player_methods(player).char_dispatch_i_call(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			normal_attack_start(player);
			p_player = player;
			return;
		}
		cycles(18);
		zero = player_methods(player).lib_stick_bit3();
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			player_methods(player).set_state_jump_directional(frame_word, loader_facing, anim_record, anim_loader);
			p_player = player;
			return;
		}
		cycles(18);
		state_pred_a(player, block_anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			anim_loader = block_start(player, true, block_anim_index, frame_word, loader_facing, anim_record);
			p_player = player;
			return;
		}
		cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
		if ((int16_t)player->anim_frame < 0)
		{
			p_player = player;
			human_neutral_stand(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
			return;
		}
		player->substate = 0u;
		const uint16_t anim_frames_left = player->anim_frames_left;
		uint32_t anim_index = (uint8_t)player->anim_frame;
		set_low_word(frame_word, 0xCu);
		cycles(66);
		bool negative = false;
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		player->anim_frames_left = anim_frames_left;
		cycles(28);
		return;
	}
	cycles(18);
	char_dispatch_j_call(player, frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		normal_attack_start(player);
		p_player = player;
		return;
	}
	cycles(18);
	state_pred_a(player, block_anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = block_start(player, true, block_anim_index, frame_word, loader_facing, anim_record);
		p_player = player;
		return;
	}
	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		p_player = player;
		loader_facing = human_neutral_crouch(frame_word, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(16);
}

/* The human state table's blocking arm, entered when the state byte +0x03 is 8: standing or crouching, held or
   released. 'frame_word' substate jump offset, then the frame slot handed on (the original's D1). 'frames_left'
   frames left handed on (the original's D3). */
void player_arm_block(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, player_arm_block_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case block_sub::STANDING:
		human_block_standing(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
		return;
	case block_sub::STANDING_RELEASE:
		human_block_standing_release(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
		return;
	case block_sub::CROUCHING:
		human_block_crouching(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
		return;
	case block_sub::CROUCHING_RELEASE:
		human_block_crouching_release(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
		return;
	default:
		invalid_jump(player_arm_block_table_ADDRESS + (int16_t)frame_word);
	}
}

/* From a block: the character's attack, by its crouching bank (char_dispatch_j_call) when crouching or its
   standing bank (char_dispatch_i_call), else an up stick's jump. The original has it twice (human_block_arm_j and
   human_block_arm_i), differing only in the bank. Only 'kept_word's low word comes back changed. 'frame_word'
   frame slot, then the animation group word handed on (the original's D1). */
static void block_attack_or_jump(ram_ptr<struct player> player, bool crouching, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t anim_record = 0;

	cycles(18);
	if (crouching)
	{
		char_dispatch_j_call(player, frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
	}
	else
	{
		player_methods(player).char_dispatch_i_call(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
	}
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		normal_attack_start(player);
	}
	else
	{
		cycles(18);
		zero = player_methods(player).lib_stick_bit3();
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			player_methods(player).set_state_jump_directional(frame_word, loader_facing, anim_record, anim_loader);
		}
		else
		{
			cycles(16);
		}
	}
}

/* Changes the block's stance (substate 0, 2, 4 or 6: standing or crouching, held or released) to animation
   0x12 plus the substate, from the frame reached and keeping its frames left, then tries the stance's attack or
   jump (block_attack_or_jump). The original's tail takes 12 cycles into the crouching release, 22 into the others.
   'anim_entry' the bank entry the loader left (the original's A0). 'anim_group' block animation group word (the
   original's D1). 'frames_left' frames left, kept across the new animation (the original's D3). */
static uint32_t block_stance_change(ram_ptr<struct player> player, uint8_t substate, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word)
{
	uint32_t anim_entry = 0;
	uint32_t anim_loader = 0;
	player->substate = substate;
	uint32_t anim_index = (uint8_t)player->anim_frame;
	set_low_word(frames_left, player->anim_frames_left);
	set_low_word(anim_group, 0x12u + substate);
	cycles(66);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_entry, anim_loader, negative);
	player->anim_frames_left = frames_left;
	cycles((substate == block_sub::CROUCHING_RELEASE) ? 12 : 22);
	block_attack_or_jump(player, substate >= block_sub::CROUCHING, anim_group, loader_facing, frames_left, kept_word, anim_loader);
	return anim_loader;
}

/* Changes the block's stance by the setters' bank: crouching when it takes, else standing; held or released
   as asked (the original's human_block_stance_set_a and human_block_stance_switch). 'frame_word' frame slot handed
   on (the original's D1). 'frames_left' frames left handed on (the original's D3). */
static uint32_t block_stance_by_setters(ram_ptr<struct player> player, bool release, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word)
{
	uint32_t ignored = 0;
	bool zero = false;

	cycles(18);
	player_methods(player).state_setter_bank(ignored, zero);
	cycles((!zero) ? 10 : 8);
	const uint8_t stance = (!zero) ? block_sub::CROUCHING : block_sub::STANDING;
	return block_stance_change(player, stance + (release ? 2u : 0u), frame_word, loader_facing, frames_left, kept_word);
}

/* The standing block held: leaves for the round's end; when the state bank's chain takes, sets the block timer
   and the block's kind (1, or 2 when the setters' bank takes too) and runs the chain. Otherwise advances the
   animation: blocking no longer (state_pred_a zero) releases the block; the setters' bank taking crouches it;
   else the standing attack or jump. 'frame_word' frame slot, then the animation group word handed on (the original's
   D1). 'frames_left' frames left handed on (the original's D3). */
void human_block_standing(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	/* The original's A0 (the animation record anim::advance leaves) and a scratch D0. */
	uint32_t anim_record = 0, anim_index = 0;

	cycles(18);
	bool zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	zero = player_methods(player).state_pred_bank();
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(20);
		player_methods(player).player_block_timer_set();
		player->block_kind = 1u;
		cycles(34);
		player_methods(player).state_setter_bank(anim_index, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->block_kind = 2u;
			cycles(16);
		}
		cycles(10);
		p_player = player;
		state_decide_chain(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	state_pred_a(player, anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		anim_loader = block_stance_by_setters(player, true, frame_word, loader_facing, frames_left, kept_word);
		p_player = player;
		return;
	}
	cycles(18);
	player_methods(player).state_setter_bank(anim_index, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(10);
		block_attack_or_jump(player, false, frame_word, loader_facing, frames_left, kept_word, anim_loader);
		p_player = player;
		return;
	}
	anim_loader = block_stance_change(player, block_sub::CROUCHING, frame_word, loader_facing, frames_left, kept_word);
	p_player = player;
}

/* The standing block released: advances the animation and stands when its frame goes negative; blocking again
   (state_pred_a clear) takes the block back by the setters' bank; else the standing attack or jump, or with the
   setters' bank taking the crouching release. 'frame_word' frame slot, then the animation group word handed on (the
   original's D1). 'frames_left' frames left handed on (the original's D3). 'kept_word' word kept across the checks,
   handed on (the original's D4). */
void human_block_standing_release(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	/* The original's A0 (the animation record anim::advance leaves) and a scratch D0. */
	uint32_t anim_record = 0, anim_index = 0;
	bool zero = false;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		p_player = player;
		human_neutral_stand(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	state_pred_a(player, anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = block_stance_by_setters(player, false, frame_word, loader_facing, frames_left, kept_word);
		p_player = player;
		return;
	}
	cycles(18);
	player_methods(player).state_setter_bank(anim_index, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(10);
		block_attack_or_jump(player, false, frame_word, loader_facing, frames_left, kept_word, anim_loader);
		p_player = player;
		return;
	}
	anim_loader = block_stance_change(player, block_sub::CROUCHING_RELEASE, frame_word, loader_facing, frames_left, kept_word);
	p_player = player;
}

/* The crouching block held: as the standing one (human_block_standing), with the crouching attack or jump, and
   the setters' bank no longer taking standing the block up. 'frame_word' frame slot, then the animation group word
   handed on (the original's D1). 'frames_left' frames left handed on (the original's D3). */
void human_block_crouching(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	/* The original's A0 (the animation record anim::advance leaves) and a scratch D0. */
	uint32_t anim_record = 0, anim_index = 0;

	cycles(18);
	bool zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	zero = player_methods(player).state_pred_bank();
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(20);
		player_methods(player).player_block_timer_set();
		player->block_kind = 1u;
		cycles(34);
		player_methods(player).state_setter_bank(anim_index, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->block_kind = 2u;
			cycles(16);
		}
		cycles(10);
		p_player = player;
		state_decide_chain(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	state_pred_a(player, anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		anim_loader = block_stance_by_setters(player, true, frame_word, loader_facing, frames_left, kept_word);
		p_player = player;
		return;
	}
	cycles(18);
	player_methods(player).state_setter_bank(anim_index, zero);
	cycles(zero ? 10 : 12);
	if (!zero)
	{
		cycles(10);
		block_attack_or_jump(player, true, frame_word, loader_facing, frames_left, kept_word, anim_loader);
		p_player = player;
		return;
	}
	anim_loader = block_stance_change(player, block_sub::STANDING, frame_word, loader_facing, frames_left, kept_word);
	p_player = player;
}

/* The crouching block released: as the standing one (human_block_standing_release), crouching when the frame goes
   negative, with the crouching attack or jump, and the setters' bank no longer taking the standing release.
   'frame_word' frame slot, then the animation group word handed on (the original's D1). 'frames_left' frames left
   handed on (the original's D3). 'kept_word' word kept across the checks, handed on (the original's D4). */
void human_block_crouching_release(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	/* The original's A0 (the animation record anim::advance leaves) and a scratch D0. */
	uint32_t anim_record = 0, anim_index = 0;
	bool zero = false;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((int16_t)player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)player->anim_frame < 0)
	{
		p_player = player;
		loader_facing = human_neutral_crouch(frame_word, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	state_pred_a(player, anim_index, frame_word, loader_facing, frames_left, anim_record, zero);
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		anim_loader = block_stance_by_setters(player, false, frame_word, loader_facing, frames_left, kept_word);
		p_player = player;
		return;
	}
	cycles(18);
	player_methods(player).state_setter_bank(anim_index, zero);
	cycles(zero ? 10 : 12);
	if (!zero)
	{
		cycles(10);
		block_attack_or_jump(player, true, frame_word, loader_facing, frames_left, kept_word, anim_loader);
		p_player = player;
		return;
	}
	anim_loader = block_stance_change(player, block_sub::STANDING_RELEASE, frame_word, loader_facing, frames_left, kept_word);
	p_player = player;
}

/* The human state table's normal-move body, entered when the state byte +0x03 is 0x0A. Unlike the +0x04
   dispatcher arms, this is a body: outside hit freeze it drops both cancel windows during a throw and counts the
   first down; it counts the second down, sets the attack flag and runs the character's normal action module
   from the table at char_dispatch_c_action (Akuma's entry 0x10, the old characters' 0x11 on), which receives the
   entry's offset. 'frame_word' frame slot word handed to the action module (the original's D1). 'loader_facing'
   loader facing handed to the action module (the original's D2). 'frames_left' frames left handed to the action
   module (the original's D3). 'throw_reach' throw reach handed to the action module (the original's D4). */
void player_arm_normal(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter != 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		cycles((p_player->throw_flag == 0u) ? 22 : 20);
		if (p_player->throw_flag != 0u)
		{
			p_player->special_cancel = 0u;
			p_player->special_cancel_b = 0u;
			cycles(32);
		}
		tick_down(p_player->special_cancel);
	}
	tick_down(p_player->special_cancel_b);
	p_player->attack_flag = 1u;
	uint32_t char_x4 = p_player->character;
	cycles((p_player->char_akuma == 0u) ? 50 : 48);
	if (p_player->char_akuma == 0u)
	{
		cycles((p_player->char_old == 0u) ? 22 : 20);
		if (p_player->char_old != 0u)
		{
			char_x4 = (uint8_t)(char_x4 + 0x11u);
			cycles(8);
		}
	}
	else
	{
		char_x4 = 0x10u;
		cycles(18);
	}
	/* The slot's offset in the table: the modules receive it in D0. */
	char_x4 = (uint16_t)(int8_t)char_x4;
	char_x4 = (uint16_t)(char_x4 << 2);
	const uint32_t handler = PROGRAM32(char_dispatch_c_action_ADDRESS + (int16_t)char_x4);
	cycles(40);
	switch (handler)
	{
	case ryu_normal_state_ADDRESS:
		ryu::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case honda_normal_state_ADDRESS:
		honda::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case blanka_normal_state_ADDRESS:
		blanka::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case guile_normal_state_ADDRESS:
		guile::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ken_normal_state_ADDRESS:
		ken::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case chun_normal_state_ADDRESS:
		chun::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case zangief_normal_state_ADDRESS:
		zangief::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case dhalsim_normal_state_ADDRESS:
		dhalsim::normal_state(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case dictator_normal_state_ADDRESS:
		dictator::normal_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case sagat_normal_state_ADDRESS:
		sagat::normal_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case boxer_normal_step_alt_ADDRESS:
		boxer::normal_step_alt((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case claw_normal_state_ADDRESS:
		claw::normal_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case cammy_normal_state_ADDRESS:
		cammy::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case hawk_normal_state_ADDRESS:
		hawk::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case fei_normal_state_ADDRESS:
		fei::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case deejay_normal_state_ADDRESS:
		deejay::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_ryu_normal_state_ADDRESS:
		old_ryu::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_honda_normal_state_ADDRESS:
		old_honda::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_blanka_normal_state_ADDRESS:
		old_blanka::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_guile_normal_state_ADDRESS:
		old_guile::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_chun_normal_state_ADDRESS:
		old_chun::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_zangief_normal_state_ADDRESS:
		old_zangief::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_dhalsim_normal_state_ADDRESS:
		old_dhalsim::normal_state(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_dictator_normal_state_ADDRESS:
		old_dictator::normal_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_sagat_normal_state_ADDRESS:
		old_sagat::normal_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_boxer_normal_step_alt_ADDRESS:
		old_boxer::normal_step_alt((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_claw_normal_state_ADDRESS:
		old_claw::normal_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_cammy_normal_state_ADDRESS:
		old_cammy::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_hawk_normal_state_ADDRESS:
		old_hawk::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_fei_normal_state_ADDRESS:
		old_fei::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case old_deejay_normal_state_ADDRESS:
		old_deejay::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case akuma_normal_state_ADDRESS:
		akuma::normal_state((uint16_t)char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(handler);
	}
}

/* The human state table's special-move body, entered when the state byte +0x03 is 0x0C. Like the normal body it
   is not a dispatcher: it clears the two cancel windows and the block timer, then runs the character's special
   move state from the table at char_dispatch_f_reversal_state (Akuma's entry 0x10, the old characters' 0x11 on),
   which receives the entry's offset; A0 hands back the entry. 'frame_word' frame slot word handed to the special
   state (the original's D1). 'frames_left' frames left handed to the special state (the original's D3).
   'state_handler' special state handler address, handed on as the record (the original's A0). */
uint32_t player_arm_special(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	p_player->special_cancel = 0u;
	p_player->special_cancel_b = 0u;
	p_player->block_timer = 0u;
	uint16_t char_x4 = p_player->character;
	cycles((p_player->char_akuma == 0u) ? 82 : 80);
	if (p_player->char_akuma == 0u)
	{
		cycles((p_player->char_old == 0u) ? 22 : 20);
		if (p_player->char_old != 0u)
		{
			char_x4 = (uint8_t)(char_x4 + 0x11u);
			cycles(8);
		}
	}
	else
	{
		char_x4 = 0x10u;
		cycles(14);
	}
	/* The slot's offset in the table: the states receive it in D0. */
	char_x4 = (uint16_t)((uint32_t)(int8_t)char_x4 << 2);
	uint32_t state_handler = PROGRAM32(char_dispatch_f_reversal_state_ADDRESS + (int16_t)char_x4);
	cycles(40);
	switch (state_handler)
	{
	case ryu_special_move_state_ADDRESS:
		ryu::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case honda_special_move_state_ADDRESS:
		honda::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case blanka_special_move_state_ADDRESS:
		blanka::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case guile_special_move_state_ADDRESS:
		guile::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case ken_special_move_state_ADDRESS:
		ken::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case chun_special_move_state_ADDRESS:
		chun::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case zangief_special_move_state_ADDRESS:
		zangief::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case dhalsim_special_move_state_ADDRESS:
		dhalsim::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case dictator_special_move_state_ADDRESS:
		dictator::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case sagat_special_move_state_ADDRESS:
		sagat::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case boxer_special_move_state_ADDRESS:
		boxer::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case claw_special_move_state_ADDRESS:
		claw::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case cammy_special_move_state_ADDRESS:
		cammy::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case hawk_special_move_state_ADDRESS:
		hawk::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case fei_special_move_state_ADDRESS:
		fei::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case deejay_special_move_state_ADDRESS:
		deejay::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_ryu_special_move_state_ADDRESS:
		old_ryu::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_honda_special_move_state_ADDRESS:
		old_honda::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_blanka_special_move_state_ADDRESS:
		old_blanka::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_guile_special_move_state_ADDRESS:
		old_guile::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_chun_special_move_state_ADDRESS:
		old_chun::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_zangief_special_move_state_ADDRESS:
		old_zangief::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_dhalsim_special_move_state_ADDRESS:
		old_dhalsim::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_dictator_special_move_state_ADDRESS:
		old_dictator::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_sagat_special_move_state_ADDRESS:
		old_sagat::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_boxer_special_move_state_ADDRESS:
		old_boxer::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_claw_special_move_state_ADDRESS:
		old_claw::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_cammy_special_move_state_ADDRESS:
		old_cammy::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_hawk_special_move_state_ADDRESS:
		old_hawk::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_fei_special_move_state_ADDRESS:
		old_fei::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case old_deejay_special_move_state_ADDRESS:
		old_deejay::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	case akuma_special_move_state_ADDRESS:
		akuma::special_move_state(char_x4, frame_word, loader_facing, frames_left, throw_reach, state_handler, anim_loader, p_player);
		return state_handler;
	default:
		invalid_jump(state_handler);
	}
	return state_handler;
}

/* The human state table's hit-reaction arm, entered when the state byte +0x03 is 0x0E. It dispatches on the
   live hit-reaction id +0x55 through player_arm_hit_table, a 38-entry self-relative word table, to the
   reactions' bodies; 22 of its entries lead to the default body. 'frame_word' reaction jump offset, then the frame
   slot handed on (the original's D1). 'frames_left' frames left handed on (the original's D3). 'throw_reach' throw
   reach handed on (the original's D4). */
void player_arm_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t hit_reaction = p_player->hit_reaction;
	set_low_word(frame_word, player_arm_hit_table[hit_reaction / 2u]);
	cycles(40);
	switch (hit_reaction)
	{
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
	case 12:
	case 20:
	case 22:
	case 32:
	case 36:
	case 40:
	case 42:
	case 44:
	case 48:
	case 50:
	case 54:
	case 56:
	case 64:
	case 66:
	case 70:
	case 74:
		hit_reaction_body_default(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case 14:
		hit_body_0e(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case 16:
		hit_body_10(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case 18:
	case 24:
	case 34:
		hit_body_12(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case 26:
		hit_body_1a(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case 28:
	case 38:
	case 46:
	case 52:
		hit_body_1c(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case 62:
	case 68:
	case 72:
		hit_body_3e(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case 30:
		hit_body_1e(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case 58:
	case 60:
		hit_body_3a(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(player_arm_hit_table_ADDRESS + (int16_t)frame_word);
	}
}

namespace
{
/* The default hit reaction's substates: hit_reaction_body_default_substate's entries. */
namespace hit_default_sub { enum : uint8_t { START = 0, NUDGE = 2 }; }
}

/* The hit-reaction default body, the target of the "no special reaction" entries of player_arm_hit_table
   (0x078F5A): its start, then the nudge along the knock-back path. 'frame_word' substate jump offset, then the frame
   slot handed on (the original's D1). 'throw_reach' throw reach handed on (the original's D4). 'anim_record'
   animation record handed on (the original's A0). 'anim_loader' animation loader handed on (the original's A4). */
void hit_reaction_body_default(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, hit_reaction_body_default_substate[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case hit_default_sub::START:
		player_methods(p_player).hit_reaction_default_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case hit_default_sub::NUDGE:
		anim_record = hit_reaction_default_nudge(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(hit_reaction_body_default_substate_ADDRESS + (int16_t)frame_word);
	}
}

/* The default hit reaction's start: moves to the nudge; the hit's strength (hit_influence_a less one in place of
   it, when given), the shake sequence, the knock-back sequence by the strength (hit_influence_b less one in
   place of it, when given) from the table at player_states_hit_reaction_default_start_data, the facing turned
   to the attacker. The reactions 0x2A, 0x46 and 0x32 take animation 1 of group 0x2C, 0x36 animation 5 and 0x30
   animation 2; the others the strength's animation of the group the table at
   hit_reaction_default_start_spawn_param gives by the reaction (by the side toggle for 0x2C, 0x38, 0x40, 0x42
   and 0x16). Each spawns its hit spark; a heavy hit (strength 2) of reaction 0 spawns a hit effect (type 0x23,
   variant 0) on a random side, one of reaction 2 maybe (by the 32-byte table at
   hit_reaction_body_default_substate_arm_0_data) one of variant 2. 'anim_group' hands back the group (or rng's
   scratch after it); 'loader_facing', 'anim_record' and 'p_object' what the calls leave. 'anim_group' animation
   group word, then the random taps and spark count (the original's D1). 'anim_record' animation record left, out
   (the original's A0). 'p_object' the object set_animation and the spawns leave (the original's A4). */
void player_methods::hit_reaction_default_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	/* (the original's A4, which set_animation and the spark's spawn leave: not the caller's) */
	ram_ptr<struct object> object;
	bool negative = false;

	player->substate += 2u;
	uint8_t strength = player->hit_strength;
	cycles((player->hit_influence_a == 0u) ? 50 : 48);
	if (player->hit_influence_a != 0u)
	{
		strength = (uint8_t)(player->hit_influence_a - 1u);
		cycles(8);
	}
	player->hit_strength = strength;
	player->shake_sequence_ptr = 0x79238u;
	player->draw_offset_x = 0u;
	uint32_t record = player_states_hit_reaction_default_start_data_ADDRESS;
	uint16_t index = player->hit_strength;
	cycles((player->hit_influence_b == 0u) ? 94 : 92);
	if (player->hit_influence_b != 0u)
	{
		index = (uint8_t)((int8_t)player->hit_influence_b - 1u);
		cycles(12);
	}
	player->knockback_sequence_ptr = record + (int16_t)DATA16(record + (uint16_t)(index * 2u));
	index = (uint16_t)(int8_t)player->hit_reaction;
	player->facing = player->hit_attacker_facing;
	player->facing ^= 1u;

	/* The reactions whose group goes by the side toggle. */
	const uint8_t reaction = player->hit_reaction;
	cycles((reaction == 0x2Cu) ? 128 : 126);
	bool by_side = reaction == 0x2Cu;
	if (!by_side)
	{
		cycles((reaction == 0x38u) ? 26 : 24);
		by_side = reaction == 0x38u;
	}
	if (!by_side)
	{
		cycles((reaction == 0x40u) ? 26 : 24);
		by_side = reaction == 0x40u;
	}
	if (!by_side)
	{
		cycles((reaction == 0x42u) ? 26 : 24);
		by_side = reaction == 0x42u;
	}
	if (!by_side)
	{
		cycles((reaction != 0x16u) ? 26 : 24);
		by_side = reaction == 0x16u;
	}
	if (by_side)
	{
		index = (uint16_t)((uint16_t)(int8_t)player->hit_side_toggle * 2u);
		cycles(28);
	}

	/* The reactions with an animation of group 0x2C of their own. */
	int fixed_anim = -1;
	cycles((reaction == 0x2Au) ? 26 : 24);
	if (reaction == 0x2Au)
	{
		fixed_anim = 1;
	}
	if (fixed_anim < 0)
	{
		cycles((reaction == 0x46u) ? 26 : 24);
		if (reaction == 0x46u)
		{
			fixed_anim = 1;
		}
	}
	if (fixed_anim < 0)
	{
		cycles((reaction == 0x32u) ? 26 : 24);
		if (reaction == 0x32u)
		{
			fixed_anim = 1;
		}
	}
	if (fixed_anim < 0)
	{
		cycles((reaction == 0x36u) ? 26 : 24);
		if (reaction == 0x36u)
		{
			fixed_anim = 5;
		}
	}
	if (fixed_anim < 0)
	{
		cycles((reaction != 0x30u) ? 26 : 24);
		if (reaction == 0x30u)
		{
			fixed_anim = 2;
		}
	}

	/* The original's D1: the animation group, then rng's scratch. */
	anim_group = 0;
	if (fixed_anim >= 0)
	{
		anim_group = 0x2Cu;
		uint32_t anim_index = (uint32_t)fixed_anim;
		cycles(30);
		set_animation(player, anim_index, anim_group, loader_facing, record, object.address, negative);
		cycles(20);
		hit_spark_spawn(player, record, object);
		cycles(10);
		cycles(16);
	}
	else
	{
		anim_group = hit_reaction_default_start_spawn_param[(int16_t)index / 2];
		uint32_t anim_index = player->hit_strength;
		cycles(44);
		set_animation(player, anim_index, anim_group, loader_facing, record, object.address, negative);
		cycles(20);
		hit_spark_spawn(player, record, object);
		cycles((player->hit_strength != 2u) ? 26 : 24);
		if (player->hit_strength == 2u)
		{
			bool zero = false;
			cycles((player->hit_reaction == 0u) ? 22 : 20);
			if (player->hit_reaction == 0u)
			{
				cycles(12);
				cycles(18);
				obj8_alloc(record, object.address, zero);
				cycles(zero ? 10 : 8);
				if (!zero)
				{
					object->variant = 0u;
					object->active = 1u;
					object->obj_type = OBJ_HIT_EFFECT_23;
					cycles(66);
					const uint32_t random = rng(anim_group, zero);
					object->spawn_param = random & 1u;
					object->owner = address_of(player);
					object->obj_work_93 = player->index;
					cycles(52);
				}
			}
			else
			{
				cycles((player->hit_reaction != 2u) ? 26 : 24);
				if (player->hit_reaction == 2u)
				{
					cycles(12);
					cycles(18);
					const uint32_t random = rng(anim_group, zero);
					const uint8_t count = hit_reaction_body_default_substate_arm_0_data[random & 0x1Fu];
					set_low_byte(anim_group, count);
					cycles((count == 0u) ? 32 : 34);
					if (count != 0u)
					{
						cycles(18);
						obj8_alloc(record, object.address, zero);
						cycles(zero ? 10 : 8);
						if (!zero)
						{
							object->variant = 2u;
							set_low_byte(anim_group, anim_group - 1u);
							object->spawn_param = anim_group;
							object->active = 1u;
							object->obj_type = OBJ_HIT_EFFECT_23;
							object->owner = address_of(player);
							object->obj_work_93 = player->index;
							cycles(96);
						}
					}
				}
			}
		}
		cycles(16);
	}
	anim_record = record;
	p_object = object;
}

/* The default hit reaction's nudge: shakes the player by the shake sequence (signed bytes added to the draw
   offset, until 0x11), counts the hit freeze down, then steps the knock-back sequence (a signed byte a frame,
   toward the attacker's facing). A negative byte ends it: (in debug mode with debug switch 0x40 and not 4, the
   nudge timer is set to 0x2D) a wake-up is pending and the player recovers: hit during an attack's frames, to a
   block (the CPU's through cpu_neutral_block) with the wake-up's reversal try and, on half of the random numbers,
   the character's attack by the stance; else to the crouch or the stand (a CPU player's stand after reaction
   0x20 marking the nudge active). A step's move goes to the opponent instead when the player is against the
   corner or wall on that side, and moving off the floor falls. A0 hands back what the original's A0 holds.
   'frame_word' frame slot, then the animation group word handed on (the original's D1). 'loader_facing' loader
   facing handed on (the original's D2). 'throw_reach' throw reach handed on (the original's D4). 'anim_record' shake
   sequence pointer, then the animation record, out (the original's A0). 'anim_loader' animation loader handed on
   (the original's A4). */
uint32_t hit_reaction_default_nudge(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t anim_record = 0;
	ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;

	/* The original's A0: the shake sequence's pointer, then the animation record's. */
	uint32_t cursor = player->shake_sequence_ptr;
	const uint8_t shake = mem_read8(cursor);
	cycles((shake == 0x11u) ? 42 : 40);
	if (shake != 0x11u)
	{
		player->draw_offset_x += (int8_t)shake;
		cursor = cursor + 1u;
		player->shake_sequence_ptr = cursor;
		cycles(44);
	}
	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter != 0u)
	{
		player->hitfreeze_counter--;
		cycles(32);
		anim_record = cursor;
		return anim_record;
	}
	uint32_t knockback = player->knockback_sequence_ptr;
	const uint8_t step = mem_read8(knockback);
	knockback++;
	cycles((int8_t)step < 0 ? 34 : 32);
	if ((int8_t)step < 0)
	{
		cycles((debug_mode == 0u) ? 22 : 20);
		if (debug_mode != 0u)
		{
			cycles((debug_switches_b & 4u) != 0u ? 26 : 24);
			if ((debug_switches_b & 4u) == 0u)
			{
				cycles((debug_switches_b & 0x40u) == 0u ? 26 : 24);
				if ((debug_switches_b & 0x40u) != 0u)
				{
					player->nudge_timer = 0x2Du;
					cycles(16);
				}
			}
		}
		player->wakeup_pending = 1u;
		player->throw_state_c = 0u;
		player->draw_offset_x = 0u;
		cursor = player->anim_ptr;
		player->ai_request_hit = 2u;
		cycles((ANIM_RECORD(cursor)->attack_flags != 0u) ? 102 : 104);
		if (ANIM_RECORD(cursor)->attack_flags != 0u)
		{
			player->special_cancel = 0u;
			player->special_cancel_b = 0u;
			cycles((player->human_controlled == 0u) ? 54 : 52);
			if (player->human_controlled == 0u)
			{
				player->draw_offset_x = 0u;
				cycles(34);
				player_methods(player).pick_win_quote(ignored, anim_loader);
				player->nudged = 1u;
				cycles(36);
				frame_word = player_methods(player).cpu_script_phase_reset(frame_word);
				cycles(12);
				anim_record = 0u;
				cpu_neutral_block(player, frame_word, loader_facing, anim_record);
				p_player = player;
				return anim_record;
			}
			cycles(18);
			loader_facing = player_facing_latch_update(ignored);
			player->draw_offset_x = 0u;
			player->state = PLAYER_BLOCKING;
			player->substate = 0u;
			cycles((ANIM_RECORD(player->anim_ptr)->stance == 0u) ? 86 : 84);
			if (ANIM_RECORD(player->anim_ptr)->stance != 0u)
			{
				player->substate = 4u;
				cycles(16);
			}
			set_low_byte(frame_word, player->wakeup_pending);
			player->wakeup_pending = 0u;
			cycles((uint8_t)frame_word == 0u ? 42 : 40);
			if ((uint8_t)frame_word != 0u)
			{
				cycles(18);
				player_methods(player).pick_win_quote(ignored, anim_loader);
				cycles(18);
				player_methods(player).reversal_entry_dispatch(frame_word, loader_facing, frames_left, throw_reach, cursor, anim_loader, zero);
				cycles((!zero) ? 10 : 12);
				if (!zero)
				{
					p_player = player;
					anim_record = player_arm_special(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
					return anim_record;
				}
			}
			cycles(18);
			uint32_t ignored_2 = 0;
			const uint32_t random = rng(ignored_2, zero);
			frame_word = 0x55555555u;
			const uint32_t random_bit = shl32(1u, (int)(random & 0x1Fu));
			cycles((0x55555555u & random_bit) == 0u ? 36 : 34);
			if ((0x55555555u & random_bit) == 0u)
			{
				cycles(16);
				anim_record = cursor;
				return anim_record;
			}
			cycles((ANIM_RECORD(player->anim_ptr)->stance == 0u) ? 38 : 36);
			if (ANIM_RECORD(player->anim_ptr)->stance == 0u)
			{
				cycles(18);
				player_methods(player).char_dispatch_i_call(frame_word, loader_facing, frames_left, throw_reach, cursor, anim_loader, zero);
			}
			else
			{
				cycles(18);
				char_dispatch_j_call(player, frame_word, loader_facing, frames_left, throw_reach, cursor, anim_loader, zero);
			}
			cycles((!zero) ? 10 : 12);
			if (zero)
			{
				cycles(16);
				anim_record = cursor;
				return anim_record;
			}
			normal_attack_start(player);
			anim_record = cursor;
			p_player = player;
			return anim_record;
		}
		cycles((ANIM_RECORD(cursor)->stance == 0u) ? 22 : 20);
		if (ANIM_RECORD(cursor)->stance != 0u)
		{
			player->ai_request_hit = 1u;
			cycles(26);
			anim_record = 0u;
			p_player = player;
			loader_facing = human_neutral_crouch(frame_word, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return anim_record;
		}
		player->nudge_active = 0u;
		cycles((player->human_controlled != 0u) ? 38 : 36);
		if (player->human_controlled == 0u)
		{
			cycles((player->hit_reaction != 0x20u) ? 26 : 24);
			if (player->hit_reaction == 0x20u)
			{
				player->nudge_active = 1u;
				cycles(16);
			}
		}
		player->ai_request_hit = 1u;
		cycles(26);
		anim_record = 0u;
		p_player = player;
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return anim_record;
	}
	player->knockback_sequence_ptr = knockback;
	/* The step, toward the attacker's facing; frame_word's low byte the side (1 or 2) a wall or corner would block
	   it on. */
	uint16_t dx = (uint16_t)(int8_t)step;
	set_low_byte(frame_word, 2u);
	cycles((player->hit_attacker_facing != FACING_LEFT) ? 50 : 48);
	if (player->hit_attacker_facing == FACING_LEFT)
	{
		dx = (uint16_t)(0u - dx);
		set_low_byte(frame_word, 1u);
		cycles(12);
	}
	bool move_self = true;
	cycles((player->knockback_dir_flag != 0u) ? 22 : 20);
	if (player->knockback_dir_flag == 0u)
	{
		cycles((uint8_t)frame_word == player->cornered_flag ? 22 : 20);
		move_self = false;
		if ((uint8_t)frame_word != player->cornered_flag)
		{
			cycles((uint8_t)frame_word == player->wall_contact ? 22 : 20);
			move_self = (uint8_t)frame_word != player->wall_contact;
		}
	}
	if (move_self)
	{
		/* (the original has this twice: with knockback_dir_flag set, and with no corner or wall in the way) */
		player->pos_x += dx;
		cycles(34);
		const uint32_t anim_index = player_methods(player).pos_y_floor_clamp(zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			anim_record = 0u;
			anim_loader = player_methods(player).set_state_jump_plain(frame_word, loader_facing, anim_record);
			p_player = player;
			return anim_record;
		}
		cycles(18);
		player_methods(player).nudge_reaction_animation((uint8_t)anim_index, frame_word, loader_facing, knockback, anim_loader);
		cycles(10);
		anim_record = knockback;
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return anim_record;
	}
	dx = (uint16_t)(0u - dx);
	ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	opponent->pos_x += dx;
	cycles(50);
	player_methods(player).nudge_reaction_animation((uint8_t)dx, frame_word, loader_facing, opponent.address, anim_loader);
	cycles(10);
	anim::advance(player, frame_word, opponent.address);
	anim_record = address_of(opponent);
	p_player = player;
	return anim_record;
}

/* The nudge's animation, for the hit reactions 6 and 8 only: a CPU player selects animation anim_index
   (anim::select_by_id_a), a human one sets animation 0x1E, or 0x20 when the setters' bank takes. Only 'anim_group's
   low word and 'loader_facing's low byte come back changed. 'anim_group' the started animation's group (the
   original's D1). 'loader_facing' the facing the animation loader leaves (the original's D2). 'anim_record' the
   animation record (the original's A0). 'anim_loader' the animation loader entry (the original's A4). */
void player_methods::nudge_reaction_animation(uint8_t anim_index, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t group_word = anim_group;
	uint32_t facing = loader_facing;

	cycles((player->hit_reaction == 6u) ? 26 : 24);
	if (player->hit_reaction != 6u)
	{
		cycles((player->hit_reaction != 8u) ? 26 : 24);
		if (player->hit_reaction != 8u)
		{
			cycles(16);
			set_low_word(anim_group, group_word);
			set_low_byte(loader_facing, facing);
			return;
		}
	}
	cycles((player->human_controlled == 0u) ? 22 : 20);
	if (player->human_controlled == 0u)
	{
		cycles(12);
		anim_record = anim::select_by_id_a(anim_index, player, group_word, facing, anim_loader);
		set_low_word(anim_group, group_word);
		set_low_byte(loader_facing, facing);
		return;
	}
	group_word = 0x1Eu;
	cycles(26);
	uint32_t bank_anim_index = 0;
	bool zero = false;
	state_setter_bank(bank_anim_index, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		group_word = 0x20u;
		cycles(8);
	}
	cycles(10);
	anim_loader = set_animation_reset(bank_anim_index, player, group_word, facing, anim_record);
	set_low_word(anim_group, group_word);
	set_low_byte(loader_facing, facing);
}

namespace
{
/* The knock-down hit bodies' substates (hit_body_0e_substate's entries; the other bodies' tables share the last
   three): the start, the launch, the flight, the time on the floor, the recovery roll and the final. */
namespace knockdown_sub { enum : uint8_t { START = 0, LAUNCH = 2, FLIGHT = 4, FLOORED = 6, RECOVERY = 8, FINAL = 10 }; }
}

/* The hit-reaction body for dispatch id 0x0E, the hard knockdown: the first distinct body after the default.
   'frame_word' substate jump offset, then the frame slot handed on (the original's D1). 'frames_left' frames left
   handed on (the original's D3). 'anim_record' animation record handed on (the original's A0). */
void hit_body_0e(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, hit_body_0e_substate[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case knockdown_sub::START:
		anim_loader = player_methods(p_player).hit_body_0e_start(frame_word, loader_facing, anim_record);
		return;
	case knockdown_sub::LAUNCH:
		player_methods(p_player).hit_body_0e_launch(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case knockdown_sub::FLIGHT:
		hit_body_0e_flight(p_player, frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case knockdown_sub::FLOORED:
		player_methods(p_player).hit_shared_floored(frame_word, loader_facing, anim_loader, anim_record);
		return;
	case knockdown_sub::RECOVERY:
		hit_shared_recovery_roll(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case knockdown_sub::FINAL:
		hit_shared_final(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hit_body_0e_substate_ADDRESS + (int16_t)frame_word);
	}
}

/* The hard knockdown's start: the facing turned to the attacker, Fei Long's special wake-up flagged, the win
   quote picked, animation 0 of group 0x24. Only 'group_out's low word and 'loader_facing's low byte come back
   changed. 'group_out' low word gets the knockdown animation group (the original's D1). */
uint32_t player_methods::hit_body_0e_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	player->facing = player->hit_attacker_facing;
	player->facing ^= 1u;
	cycles((player->character != CHAR_FEI) ? 82 : 80);
	if (player->character == CHAR_FEI)
	{
		player->special_wake_flag = 1u;
		cycles(16);
	}
	cycles(18);
	uint32_t ignored = 0, ignored_2 = 0;
	pick_win_quote(ignored, ignored_2);
	uint32_t anim_index = 0u, anim_group = 0x24u;
	cycles(22);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The hard knockdown's launch, after the hit freeze: airborne up and back (away from the facing), the knock-back
   sequence at 0x07926A; a dizzy player's mash objects are spawned. 'rng_taps' random call taps word for the dizzy
   mash (the original's D1). 'loader_facing' loader facing; the last spawn step when dizzy (the original's D2).
   'anim_record' animation record; the destun meter row when dizzy (the original's A0). */
void player_methods::hit_body_0e_launch(uint32_t &rng_taps, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &object)
{
	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter != 0u)
	{
		player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	player->substate += 2u;
	player->knockback_walk_flag = 0u;
	player->knockback_walk_timer = 0u;
	player->air_state = 0xFFu;
	player->vel_x = 0x200;
	player->vel_y = 0x5C0;
	player->accel_x = 0;
	player->accel_y = 0x48;
	cycles((player->facing == FACING_LEFT) ? 150 : 148);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_x_mirror = player->vel_x;
	player->knockback_sequence_ptr = 0x7926Au;
	cycles((player->dizzy_flag == 0u) ? 66 : 64);
	if (player->dizzy_flag == 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	rng_taps = 0;
	dizzy_mash_objects_spawn(rng_taps, loader_facing, anim_record, object);
}

/* The hard knockdown's flight. A bounce off a corner or wall holds the player there (knockback_walk_timer, 12
   frames, with the character's sound; no more rising). With friction, landing moves on to the time on the floor
   (10 frames, animation 1 of group 0x24, a dizzy player's dizziness put off). In the air the knock-back
   sequence's bytes (to a negative one, which stays) push the opponent away when the player is against the
   corner or wall it flies toward, unless knockback_dir_flag. A0 hands back the original's A0. 'frame_word' sound
   word, ground gap, then the animation group word (the original's D1). 'sound_pan' sound pan, also the loader facing
   (the original's D2). 'anim_record' animation record handed on (the original's A0). 'anim_loader' animation loader
   / kept pointer for the sounds (the original's A4). */
void hit_body_0e_flight(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->knockback_walk_timer == 0u) ? 22 : 20);
	if (player->knockback_walk_timer != 0u)
	{
		player->knockback_walk_flag = 1u;
		const uint8_t walk_timer = player->knockback_walk_timer;
		player->knockback_walk_timer = walk_timer - 1u;
		cycles((walk_timer != 1u) ? 42 : 40);
		if (walk_timer != 1u)
		{
			cycles(16);
			return;
		}
	}
	cycles(18);
	apply_friction(player);
	/* The side (1 or 2) of the corner, else of the wall, touched. */
	uint8_t side = player->cornered_flag;
	cycles((side != 0u) ? 22 : 20);
	bool against = side != 0u;
	if (!against)
	{
		side = player->wall_contact;
		cycles((side == 0u) ? 22 : 20);
		against = side != 0u;
	}
	if (against)
	{
		/* (the original has this twice: for the corner and for the wall) */
		cycles((player->knockback_walk_flag != 0u) ? 22 : 20);
		if (player->knockback_walk_flag == 0u)
		{
			cycles(18);
			frame_word = player_methods(player).player_sound_by_character(sound_pan, third, anim_loader);
			player->knockback_walk_timer = 0xCu;
			player->vel_x = 0;
			cycles((int16_t)player->vel_y < 0 ? 54 : 52);
			if ((int16_t)player->vel_y >= 0)
			{
				player->vel_y = 0;
				cycles(16);
			}
		}
	}
	cycles(18);
	uint32_t ignored = 0;
	bool zero = false;
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player->substate += 2u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xA00u;
		player->air_state = 0u;
		cycles(66);
		sound_req_pair(player, frame_word, sound_pan, third, anim_loader);
		uint32_t anim_index = 1u;
		set_low_word(frame_word, 0x24u);
		cycles(30);
		bool negative = false;
		set_animation(player, anim_index, frame_word, sound_pan, anim_record, anim_loader, negative);
		cycles((player->dizzy_flag == 0u) ? 22 : 20);
		if (player->dizzy_flag != 0u)
		{
			player->dizzy_suppress_pending = 1u;
			player->dizzy_flag = 0u;
			cycles(32);
		}
		cycles(16);
		return;
	}
	anim_record = player->knockback_sequence_ptr;
	set_low_byte(frame_word, mem_read8(anim_record));
	const uint16_t push = (int8_t)frame_word;
	set_low_word(frame_word, push);
	anim_record = anim_record + 1u;
	cycles((int16_t)push >= 0 ? 38 : 36);
	if ((int16_t)push < 0)
	{
		frame_word = 0u;
		anim_record = anim_record - 1u;
		cycles(12);
	}
	player->knockback_sequence_ptr = anim_record;
	cycles((player->knockback_dir_flag != 0u) ? 38 : 36);
	if (player->knockback_dir_flag != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	uint8_t toward = 1u;
	cycles((int16_t)player->vel_x_mirror < 0 ? 26 : 24);
	if ((int16_t)player->vel_x_mirror >= 0)
	{
		set_low_word(frame_word, 0u - frame_word);
		toward = 2u;
		cycles(8);
	}
	cycles((side != toward) ? 14 : 12);
	if (side == toward)
	{
		anim_record = (int16_t)player->opponent;
		const ram_ptr<struct player> opponent = pointer_to(anim_record);
		opponent->pos_x += frame_word;
		cycles(28);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Requests the sound the table at 0x07944A holds for the player's character, row 0x10 for Akuma. 'sound_id'
   character sound word handed on (the original's D1). */
uint32_t player_methods::player_sound_by_character(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;
	uint16_t row = player->character;
	cycles((player->char_akuma == 0u) ? 38 : 36);
	if (player->char_akuma != 0u)
	{
		row = 0x10u;
		cycles(4);
	}
	sound_id = player_sound_by_character_data[row & 0x3FFFu];
	cycles(38);
	sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* The shared knockdown countdown handler that the hit bodies' last substates enter (body 0x0E via a forward
   entry; bodies 0x12/0x1A/0x1C/0x3E/0x1E/0x3A and the thrown bodies via backward entries of their sub-tables):
   the time on the floor (the high byte of speed_select_timer) runs down with the animation, then the recovery
   starts (animation 0 of group 0x28, or 1 for a special wake-up). 'frame_word' frame slot, then the getting-up
   animation group (the original's D1). 'anim_record' the animation record (the original's A0). */
void player_methods::hit_shared_floored(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_loader, uint32_t &anim_record)
{
	const uint8_t floored_left = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((floored_left - 1u & 0xFFu) << 8u);
	cycles((floored_left != 1u) ? 26 : 24);
	if (floored_left != 1u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		player->substate += 2u;
		uint32_t anim_index = 0u;
		cycles((player->special_wake_flag == 0u) ? 42 : 40);
		if (player->special_wake_flag != 0u)
		{
			player->special_wake_flag = 0u;
			anim_index = 1u;
			cycles(20);
		}
		frame_word = 0x28u;
		cycles(18);
		bool negative = false;
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	}
}

/* The shared recovery-roll handler that the knockdown bodies' last-but-one substates enter: advances the
   animation and, past its frame 0, draws the throw protection (throw_state_a) from the 32-byte table at
   hit_shared_recovery_roll_data; without a pending dizziness the player stands with a wake-up pending, else
   moves on to the final substate. 'frame_word' frame slot, then the random taps word (the original's D1).
   'anim_record' animation record, then the roll table address (the original's A0). */
void hit_shared_recovery_roll(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(18);
		bool zero = false;
		const uint32_t random = rng(frame_word, zero);
		anim_record = hit_shared_recovery_roll_data_ADDRESS;
		player->throw_state_a = hit_shared_recovery_roll_data[random & 0x1Fu];
		const uint8_t dizzy_pending = player->dizzy_suppress_pending | player->dizzy_suppress_b_pending;
		cycles((dizzy_pending == 0u) ? 72 : 70);
		if (dizzy_pending == 0u)
		{
			player->juggle_count = 0u;
			player->throw_state_c = 0u;
			player->nudge_active = 0u;
			player->wakeup_pending = 1u;
			player->ai_request_hit = 0u;
			cycles(90);
			p_player = player;
			human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
		player->substate += 2u;
		player->state_variant = 0u;
		player->throw_state_a = 0u;
		player->throw_state_c = 0u;
		player->nudge_active = 0u;
		cycles(80);
	}
	cycles(16);
}

/* The shared final knockdown handler, the last member of the tail trio that every hit body's sub-table reaches:
   the round's end, or the dizziness's end (the CPU's stand dispatch for the characters, the dizzy fields cleared
   for Akuma); with no dizziness pending, a recovery direction drawn from hit_shared_final_recovery_dir, win quote
   3 and the stand with a wake-up pending. 'frame_word' frame slot, then the random taps word (the original's D1). */
void hit_shared_final(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	bool zero = set_state_win_lose();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, anim_record, anim_loader);
	}
	else
	{
		cycles((player->char_akuma == 0u) ? 22 : 20);
		if (player->char_akuma == 0u)
		{
			cycles(18);
			cpu_neutral_stand_dispatch(player, frame_word, loader_facing, anim_record, anim_loader);
		}
		else
		{
			player->dizzy_mash = 0u;
			player->dizzy_suppress_pending = 0u;
			player->dizzy_suppress_b_pending = 0u;
			player->state_variant = 0u;
			cycles(74);
		}
		const uint8_t dizzy_pending = player->dizzy_suppress_pending | player->dizzy_suppress_b_pending;
		cycles((dizzy_pending != 0u) ? 34 : 32);
		if (dizzy_pending != 0u)
		{
			cycles(16);
		}
		else
		{
			cycles(18);
			const uint32_t random = rng(frame_word, zero);
			player->recovery_dir = hit_shared_final_recovery_dir[(random & 0x1Eu) / 2u];
			player->win_quote = 3u;
			player->win_quote_sub = 0u;
			player->juggle_count = 0u;
			player->throw_state_c = 0u;
			player->nudge_active = 0u;
			player->wakeup_pending = 1u;
			player->ai_request_hit = 0u;
			cycles(160);
			human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
		}
	}
	p_player = player;
}

namespace
{
/* The sweep's substates: hit_body_10_substate's entries. */
namespace sweep_sub { enum : uint8_t { START = 0, LAUNCH = 2, FLIGHT = 4 }; }
}

/* The hit-reaction body for dispatch id 0x10, the leg-sweep hit: the shortest hit body. 'frame_word' substate jump
   offset, then the frame slot handed on (the original's D1). */
void hit_body_10(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, hit_body_10_substate[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case sweep_sub::START:
		anim_loader = player_methods(p_player).hit_body_10_start(frame_word, loader_facing, anim_record);
		return;
	case sweep_sub::LAUNCH:
		player_methods(p_player).hit_body_10_launch();
		return;
	case sweep_sub::FLIGHT:
		hit_body_10_flight(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hit_body_10_substate_ADDRESS + (int16_t)frame_word);
	}
}

/* The sweep's start: the win quote picked, the facing turned to the attacker, animation 0 of group 0x2C. Only
   'group_out's low word and 'loader_facing's low byte come back changed. 'group_out' low word gets the sweep
   animation group (the original's D1). */
uint32_t player_methods::hit_body_10_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	cycles(34);
	uint32_t ignored = 0, ignored_2 = 0;
	pick_win_quote(ignored, ignored_2);
	player->state_variant = 0u;
	player->facing = player->hit_attacker_facing;
	player->facing ^= 1u;
	uint32_t anim_index = 0u, anim_group = 0x2Cu;
	cycles(78);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The sweep's launch, after the hit freeze: as the hard knockdown's (hit_body_0e_launch), 0x10 higher and
   without the dizzy mash. */
void player_methods::hit_body_10_launch(void)
{
	cycles((player->hitfreeze_counter == 0u) ? 22 : 20);
	if (player->hitfreeze_counter != 0u)
	{
		player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	player->substate += 2u;
	player->knockback_walk_flag = 0u;
	player->knockback_walk_timer = 0u;
	player->air_state = 0xFFu;
	player->vel_x = 0x200;
	player->vel_y = 0x5C0;
	player->accel_x = 0;
	player->accel_y = 0x48;
	cycles((player->facing == FACING_LEFT) ? 150 : 148);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_x_mirror = player->vel_x;
	player->knockback_sequence_ptr = 0x7926Au;
	player->pos_y += 0x10u;
	cycles(80);
}

/* The sweep's flight: as the hard knockdown's (hit_body_0e_flight), without the bounce's sound; falling onto the
   floor draws the throw protection from hit_shared_recovery_roll_data and returns to neutral with a wake-up
   pending. A0 hands back the original's A0. 'frame_word' frame slot, then the knockback push (the original's D1).
   'anim_record' animation record / knockback cursor (the original's A0). */
void hit_body_10_flight(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((player->knockback_walk_timer == 0u) ? 22 : 20);
	if (player->knockback_walk_timer != 0u)
	{
		player->knockback_walk_flag = 1u;
		const uint8_t walk_timer = player->knockback_walk_timer;
		player->knockback_walk_timer = walk_timer - 1u;
		cycles((walk_timer != 1u) ? 42 : 40);
		if (walk_timer != 1u)
		{
			cycles(16);
			p_player = player;
			return;
		}
	}
	cycles(18);
	apply_friction(player);
	/* The side (1 or 2) of the corner, else of the wall, touched. */
	uint8_t side = player->cornered_flag;
	cycles((side != 0u) ? 22 : 20);
	bool against = side != 0u;
	if (!against)
	{
		side = player->wall_contact;
		cycles((side == 0u) ? 22 : 20);
		against = side != 0u;
	}
	if (against)
	{
		/* (the original has this twice: for the corner and for the wall) */
		cycles((player->knockback_walk_flag != 0u) ? 22 : 20);
		if (player->knockback_walk_flag == 0u)
		{
			player->knockback_walk_timer = 0xCu;
			player->vel_x = 0;
			cycles((int16_t)player->vel_y < 0 ? 54 : 52);
			if ((int16_t)player->vel_y >= 0)
			{
				player->vel_y = 0;
				cycles(16);
			}
		}
	}
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		uint32_t ignored = 0;
		bool zero = false;
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			cycles(18);
			const uint32_t random = rng(frame_word, zero);
			player->throw_state_a = hit_shared_recovery_roll_data[random & 0x1Fu];
			player->throw_state_c = 0u;
			player->nudge_active = 0u;
			player->wakeup_pending = 1u;
			player->ai_request_hit = 0u;
			cycles(112);
			p_player = player;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	anim_record = player->knockback_sequence_ptr;
	set_low_byte(frame_word, mem_read8(anim_record));
	const uint16_t push = (int8_t)frame_word;
	set_low_word(frame_word, push);
	anim_record = anim_record + 1u;
	cycles((int16_t)push >= 0 ? 38 : 36);
	if ((int16_t)push < 0)
	{
		frame_word = 0u;
		anim_record = anim_record - 1u;
		cycles(12);
	}
	player->knockback_sequence_ptr = anim_record;
	cycles((player->knockback_dir_flag != 0u) ? 38 : 36);
	if (player->knockback_dir_flag != 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	uint8_t toward = 1u;
	cycles((int16_t)player->vel_x_mirror < 0 ? 26 : 24);
	if ((int16_t)player->vel_x_mirror >= 0)
	{
		set_low_word(frame_word, 0u - frame_word);
		toward = 2u;
		cycles(8);
	}
	cycles((side != toward) ? 14 : 12);
	if (side == toward)
	{
		anim_record = (int16_t)player->opponent;
		const ram_ptr<struct player> opponent = pointer_to(anim_record);
		opponent->pos_x += frame_word;
		cycles(28);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

namespace
{
/* The tumbling knock-downs' substates (hit_body_12_substate's and hit_body_1c_substate's entries). */
namespace tumble_sub { enum : uint8_t { LAUNCH = 0, TUMBLE = 2, FLOORED = 4, RECOVERY = 6, FINAL = 8 }; }

/* The long tumble's substates (hit_body_1a_substate's entries). */
namespace long_tumble_sub { enum : uint8_t { START = 0, LAUNCH = 2, ASCENT = 4, LAND = 6, FLOORED = 8, RECOVERY = 10, FINAL = 12 }; }
}

/* The upward-launch knockdown body, shared by dispatch ids 0x12, 0x18 and 0x22. 'frame_word' substate jump offset,
   then the push word handed on (the original's D1). 'frames_left' frames left handed on (the original's D3).
   'anim_record' animation record / knockback cursor handed on (the original's A0). */
void hit_body_12(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, hit_body_12_substate[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case tumble_sub::FLOORED:
		player_methods(p_player).hit_shared_floored(frame_word, loader_facing, anim_loader, anim_record);
		return;
	case tumble_sub::RECOVERY:
		hit_shared_recovery_roll(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case tumble_sub::FINAL:
		hit_shared_final(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case tumble_sub::LAUNCH:
		player_methods(p_player).hit_body_12_launch(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case tumble_sub::TUMBLE:
		player_methods(p_player).ko_tumble_land_step(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	default:
		invalid_jump(hit_body_12_substate_ADDRESS + (int16_t)frame_word);
	}
}

/* The upward launch: the win quote picked, the knock-back sequence at 0x07926A, the three knock motions and the
   flight's animation 0x26; the KO record's kind 1 for reaction 0x18, 2 for 0x22; a dizzy player's mash objects
   spawned; then the tumble's first step. 'anim_loader' animation loader / spawned object (the original's A4). */
void player_methods::hit_body_12_launch(uint32_t &push_word, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &knockback_cursor, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(34);
	uint32_t ignored = 0;
	pick_win_quote(ignored, anim_loader);
	player->state_variant = 0u;
	player->knockback_sequence_ptr = 0x7926Au;
	player->knock_motion_0_vel_x = 0x200u;
	player->knock_motion_0_vel_y_accel_x = 0x5000000u;
	player->knock_motion_0_accel_y = 0x48u;
	player->knock_motion_1_vel_x = 0x280u;
	player->knock_motion_1_vel_y_accel_x = 0x2800000u;
	player->knock_motion_1_accel_y = 0x48u;
	player->knock_motion_2_vel_x = 0x100u;
	player->knock_motion_2_vel_y_accel_x = 0x14u;
	player->knock_motion_2_accel_y = 0u;
	player->knockdown_flight_anim_base = 0u;
	player->knockdown_flight_anim = 0x26u;
	cycles((player->hit_reaction != 0x18u) ? 290 : 288);
	if (player->hit_reaction == 0x18u)
	{
		player->ko_record_kind = 1u;
		cycles(16);
	}
	cycles((player->dizzy_flag == 0u) ? 22 : 20);
	if (player->dizzy_flag != 0u)
	{
		cycles(18);
		dizzy_mash_objects_spawn(push_word, loader_facing, knockback_cursor, anim_loader);
	}
	cycles((player->hit_reaction != 0x22u) ? 26 : 24);
	if (player->hit_reaction == 0x22u)
	{
		player->ko_record_kind = 2u;
		cycles(16);
	}
	ko_tumble_land_step(push_word, loader_facing, kept_third, knockback_cursor, anim_loader);
}

/* Steps the KO record and, while it runs, follows the tumble; once it is done the player is on the floor (10
   frames, the record's kind cleared, a dizzy player's dizziness put off). 'push_word' the record step's dispatch
   word, then the knockback push (the original's D1). 'loader_facing' the facing the animation loader leaves (the
   original's D2). 'kept_third' scratch the record's slide step may change (the original's D3). 'knockback_cursor'
   the knockback sequence's pointer (the original's A0). 'anim_loader' the animation loader entry (the original's
   A4). */
void player_methods::ko_tumble_land_step(uint32_t &push_word, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &knockback_cursor, uint32_t &anim_loader)
{
	cycles(18);
	ko_record_step(player, push_word, loader_facing, kept_third, knockback_cursor, anim_loader);
	cycles((player->ko_record_done != 0u) ? 22 : 20);
	if (player->ko_record_done != 0u)
	{
		cycles(10);
		tumble_follower(player, push_word, knockback_cursor);
		return;
	}
	player->substate += 2u;
	player->ko_record_kind = 0u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xA00u;
	cycles(58);
	cycles((player->dizzy_flag == 0u) ? 22 : 20);
	if (player->dizzy_flag != 0u)
	{
		player->dizzy_suppress_pending = 1u;
		player->dizzy_flag = 0u;
		cycles(32);
	}
	cycles(16);
}

/* The long-tumble knockdown body for dispatch id 0x1A: the start arms a 60-frame timer and plays the 0x2E
   knockdown animation; the launch counts it, then the ascent, the landing and the shared tail. 'frame_word' substate
   jump offset, then the push word handed on (the original's D1). 'anim_record' animation record handed on (the
   original's A0). */
void hit_body_1a(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, hit_body_1a_substate[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case long_tumble_sub::FLOORED:
		player_methods(p_player).hit_shared_floored(frame_word, loader_facing, anim_loader, anim_record);
		return;
	case long_tumble_sub::RECOVERY:
		hit_shared_recovery_roll(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case long_tumble_sub::FINAL:
		hit_shared_final(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case long_tumble_sub::START:
		anim_loader = player_methods(p_player).hit_body_1a_start(frame_word, loader_facing, anim_record);
		return;
	case long_tumble_sub::LAUNCH:
		player_methods(p_player).hit_body_1a_launch(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case long_tumble_sub::ASCENT:
		player_methods(p_player).hit_body_1a_ascent(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case long_tumble_sub::LAND:
		player_methods(p_player).hit_body_1a_land(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	default:
		invalid_jump(hit_body_1a_substate_ADDRESS + (int16_t)frame_word);
	}
}

/* The long tumble's start: the win quote picked (what it leaves in the original's D0 the animation index), the
   60-frame timer, animation group 0x2E. Only 'group_out's low word and 'loader_facing's low byte come back changed.
   'group_out' low word gets the tumble animation group (the original's D1). */
uint32_t player_methods::hit_body_1a_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	cycles(34);
	uint32_t anim_index = 0, ignored = 0;
	pick_win_quote(anim_index, ignored);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x3C00u;
	uint32_t anim_group = 0x2Eu;
	cycles(34);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The long tumble's launch: while the timer runs the animation advances; then the knock-back sequence, the three
   knock motions (a higher first one than the upward launch's) and the flight's animation 0x26, the KO record's
   first step, the ascent with animation group 0x2E, a dizzy player's mash objects, and the tumble followed.
   'push_word' frame slot, then the animation group and push word (the original's D1). 'frames_left' frames left
   handed on (the original's D3). 'anim_record' animation record handed on (the original's A0). 'anim_loader'
   animation loader / spawned object (the original's A4). */
void player_methods::hit_body_1a_launch(uint32_t &push_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer - 1u & 0xFFu) << 8u);
	cycles((timer == 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(10);
		anim::advance(player, push_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->state_variant = 0u;
	player->knockback_sequence_ptr = 0x7926Au;
	player->knock_motion_0_vel_x = 0x200u;
	player->knock_motion_0_vel_y_accel_x = 0x6000000u;
	player->knock_motion_0_accel_y = 0x48u;
	player->knock_motion_1_vel_x = 0x280u;
	player->knock_motion_1_vel_y_accel_x = 0x2800000u;
	player->knock_motion_1_accel_y = 0x48u;
	player->knock_motion_2_vel_x = 0x100u;
	player->knock_motion_2_vel_y_accel_x = 0x14u;
	player->knock_motion_2_accel_y = 0u;
	player->knockdown_flight_anim_base = 0u;
	player->knockdown_flight_anim = 0x26u;
	player->vel_x = 0;
	player->vel_y = 0;
	player->hitfreeze_counter = 0u;
	cycles(346);
	uint32_t ignored = 0;
	const uint32_t anim_index = ko_record_step(player, push_word, loader_facing, frames_left, ignored, anim_loader);
	player->substate += 2u;
	set_low_word(push_word, 0x2Eu);
	cycles(42);
	anim_loader = set_animation_reset(anim_index, player, push_word, loader_facing, anim_record);
	cycles((player->dizzy_flag == 0u) ? 22 : 20);
	if (player->dizzy_flag != 0u)
	{
		cycles(18);
		dizzy_mash_objects_spawn(push_word, loader_facing, anim_record, anim_loader);
	}
	cycles(10);
	tumble_follower(player, push_word, anim_record);
}

/* The long tumble's ascent: steps the KO record; once falling, the landing with animation 0 of group 0x26; the
   tumble followed. 'push_word' animation group and push word (the original's D1). 'frames_left' frames left handed
   on (the original's D3). 'anim_record' animation record handed on (the original's A0). */
void player_methods::hit_body_1a_ascent(uint32_t &push_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	ko_record_step(player, push_word, loader_facing, frames_left, anim_record, anim_loader);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		player->substate += 2u;
		set_low_word(push_word, 0x26u);
		uint32_t anim_index = 0u;
		cycles(46);
		bool negative = false;
		set_animation(player, anim_index, push_word, loader_facing, anim_record, anim_loader, negative);
	}
	cycles(10);
	tumble_follower(player, push_word, anim_record);
}

/* The long tumble's landing: as ko_tumble_land_step, keeping the KO record's kind. 'loader_facing' loader facing
   handed on (the original's D2). 'frames_left' frames left handed on (the original's D3). 'anim_record' animation
   record handed on (the original's A0). 'anim_loader' animation loader handed on (the original's A4). */
void player_methods::hit_body_1a_land(uint32_t &push_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	ko_record_step(player, push_word, loader_facing, frames_left, anim_record, anim_loader);
	cycles((player->ko_record_done != 0u) ? 22 : 20);
	if (player->ko_record_done != 0u)
	{
		cycles(10);
		tumble_follower(player, push_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0xA00u;
	cycles(42);
	cycles((player->dizzy_flag == 0u) ? 22 : 20);
	if (player->dizzy_flag != 0u)
	{
		player->dizzy_suppress_pending = 1u;
		player->dizzy_flag = 0u;
		cycles(32);
	}
	cycles(16);
}

/* The straight-down knockdown body, shared by dispatch ids 0x1C, 0x26, 0x2E and 0x34. 'frame_word' substate jump
   offset, then the push word handed on (the original's D1). 'frames_left' frames left handed on (the original's D3).
   'anim_record' animation record / knockback cursor handed on (the original's A0). */
void hit_body_1c(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;

	set_low_word(frame_word, hit_body_1c_substate[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case tumble_sub::FLOORED:
		player_methods(p_player).hit_shared_floored(frame_word, loader_facing, anim_loader, anim_record);
		return;
	case tumble_sub::RECOVERY:
		hit_shared_recovery_roll(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case tumble_sub::FINAL:
		hit_shared_final(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case tumble_sub::TUMBLE:
		player_methods(p_player).ko_tumble_land_step(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case tumble_sub::LAUNCH:
		player_methods(p_player).hit_body_1c_launch(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	default:
		invalid_jump(hit_body_1c_substate_ADDRESS + (int16_t)frame_word);
	}
}
