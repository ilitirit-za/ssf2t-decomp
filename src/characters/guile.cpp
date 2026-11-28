/**
 *    Name:        characters/guile.cpp
 *    Description: Guile's own code: the breakable piece of his stage, his attack starts, his special moves'
 *                 commands, strengths and commits (Sonic Boom, Flash Kick and the Double Somersault Kick), his
 *                 normals and throws, his special moves' states, his final win pose, and the computer's play
 *                 of them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The breakable piece of his stage (class 0x06, type 7: the table at 0x077978 reaches it): runs it by its
   state (table 0x077C62). 'work' the dispatch entry, then what the piece's states and culling leave (the original's D1). 'third' the contact test's third word,
   the debris count on the way (the original's D3). 'kept_pointer' the contact test's kept value, the last debris on
   the way (the original's A4). */
void guile::stage_obj6_7(ram_ptr<struct object> object, uint32_t &work, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &kept_pointer)
{
	const uint8_t state = object->state;
	set_low_word(work, guile_stage_obj6_7_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case STAGE_PIECE_INIT:
		stage_obj6_7_init(object);
		return;
	case STAGE_PIECE_RUN:
		stage_obj6_7_run(object, work, kept_pan, third, overlap, kept_pointer);
		return;
	case STAGE_PIECE_FREE:
	case STAGE_PIECE_FREE_AGAIN:
		stage_obj6_7_free(object);
		return;
	default:
		invalid_jump(guile_stage_obj6_7_table_ADDRESS + (int16_t)work);
	}
}

/* The piece's start: on to its run, facing as its step index says, its life 0, its hit box (0x077E54)
   and its animation. */
void guile::stage_obj6_7_init(ram_ptr<struct object> object)
{
	object->state += 2u;
	object->facing = object->step_index;
	object->life = 0u;
	object->hitbox_ptr = 0x77E54u;
	object->list_index = 0u;
	cycles(110);
	anim::install_resolved(rom_pointer(guile_stage_obj6_7_init_anim_record_ADDRESS), object);
}

/* The piece's run by its substate (table 0x077C9E): standing, breaking, then broken (its animation);
   then its culling. 'work' the dispatch entry, then what the piece's states and culling leave (the original's D1).
   'third' the contact test's third word, the debris count on the way (the original's D3). 'kept_pointer' the contact
   test's kept value, the last debris on the way (the original's A4). */
void guile::stage_obj6_7_run(ram_ptr<struct object> object, uint32_t &work, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &kept_pointer)
{
	const uint8_t substate = object->substate;
	set_low_word(work, guile_stage_obj6_7_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case PIECE_STAND:
		stage_obj6_7_stand(object, work, kept_pan, third, overlap, kept_pointer);
		break;
	case PIECE_BREAK:
		stage_obj6_7_break(object, work, third, kept_pointer);
		break;
	case PIECE_BROKEN:
		work = obj_anim_advance_keep_frame_word(work, object);    /* (the original has its own copy) */
		break;
	default:
		invalid_jump(guile_stage_obj6_7_state_2_table_ADDRESS + (int16_t)work);
	}
	cycles(10);
	work = object_methods(object).obj_cull_service(work);
}

/* Standing: tests the hits on it (contact_test); with its life spent (below zero) it breaks. (A copy of
   ken::stage_obj6_1_wait, at its own addresses.) */
void guile::stage_obj6_7_stand(ram_ptr<struct object> object, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &kept_pointer)
{
	cycles(20);
	contact_test(object, kept_id, kept_pan, third, overlap, kept_pointer);
	cycles((int16_t)object->life >= 0 ? 22 : 20);
	if ((int16_t)object->life < 0)
	{
		object->substate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Breaking: counts its hit freeze down; then, on to broken, throws 20 pieces of debris (OBJ_STAGE_OBJ_1C,
   each of a random variant from the table at 0x077CB6, at its position with pos_y 0x2D more) while
   objects are free, and starts its broken animation. The variant, the count and the last debris are left
   in p_variant, p_count and p_debris (D1, D3, A4). */
void guile::stage_obj6_7_break(ram_ptr<struct object> piece, uint32_t &p_variant, uint32_t &p_count, ram_ref<struct object> p_debris)
{
	uint32_t variant = p_variant;
	uint16_t count = (uint16_t)p_count;
	ram_ptr<struct object> debris = p_debris;

	cycles((piece->hitfreeze_counter == 0u) ? 22 : 20);
	if (piece->hitfreeze_counter != 0u)
	{
		piece->hitfreeze_counter--;
		cycles(32);
		return;
	}
	piece->substate += 2u;
	count = 0x13u;
	cycles(24);
	do
	{
		bool none_free = false;
		uint32_t ignored = 0;
		cycles(18);
		obj8_alloc(ignored, debris.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
			break;
		debris->active = 1u;
		debris->obj_type = OBJ_STAGE_OBJ_1C;
		cycles(54);
		bool zero = false;
		const uint32_t random = rng(variant, zero);
		set_low_byte(variant, guile_stage_obj6_7_state_2_sub_2_data[random & 0xFu]);
		debris->variant = variant;
		debris->unk0e = piece->unk0e;
		debris->pos_x = piece->pos_x;
		debris->pos_y = piece->pos_y;
		debris->pos_y += 0x2Du;
		count--;
		cycles((count != 0xFFFFu) ? 124 : 128);
	} while (count != 0xFFFFu);
	cycles(18);
	anim::install_resolved(rom_pointer(guile_stage_obj6_7_spawn_anim_record_ADDRESS), piece);
	set_low_word(p_variant, variant);
	set_low_word(p_count, count);
	p_debris = debris;
}

/* The piece's end: frees it. */
void guile::stage_obj6_7_free(ram_ptr<struct object> object)
{
	cycles(10);
	obj6_free(object);
}

/* The I bank's attack start: on an attack button's edge, the standing normal's pick (stand_attack). p_zero set
   where there was no edge, else as the pick leaves it. */
void guile::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(16);
		return;
	}
	stand_attack(picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
}

/* The J bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_CROUCH
   and picks the crouching punch or kick by the action phase (0x08423C). p_zero set where there was no edge,
   else as the pick leaves it. 'picked_strength' the attack edge's picked strength, its low word the dispatch's on the
   way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's
   third longword (the original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void guile::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(16);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_CROUCH;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, guile_input_edge_j_table[action_phase / 2u]);
	cycles(88);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		crouch_punch_pick(picked_strength, sound_pan, third, kept_pointer, p_zero);
		return;
	case ATTACK_KICK:
		crouch_kick_pick(picked_strength, sound_pan, third, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(guile_input_edge_j_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The K bank's attack start: on an attack button's edge, counts the attack, sets action mode ACTION_JUMP and
   picks the jumping punch or kick by the action phase. p_zero set and p_negative clear where there was no
   edge, else as the pick leaves them. 'picked_strength' the attack edge's picked strength, its low word the dispatch's on the way
   (the original's D1). 'third' the sound request's third longword (the original's D3). 'throw_reach' the air throw's
   reach word (the original's D4). */
void guile::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(16);
		return;
	}
	attacks_started++;
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, guile_input_edge_k_table[action_phase / 2u]);
	cycles(88);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		jump_punch_pick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader, p_zero, p_negative);
		break;
	case ATTACK_KICK:
		jump_kick_pick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader, p_zero, p_negative);
		break;
	default:
		invalid_jump(guile_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The Sonic Boom's fields and constants (charge_move). */
guile::charge_move guile::sonic_boom_move(void)
{
	return { SONIC_BOOM, my.sonic_boom_motion_step, my.sonic_boom_strength, my.sonic_boom_strength_pending,
		my.sonic_boom_press_timer, my.sonic_boom_strength_limit, 7u };
}

/* The Flash Kick's. */
guile::charge_move guile::flash_kick_move(void)
{
	return { FLASH_KICK, my.flash_kick_motion_step, my.flash_kick_strength, my.flash_kick_strength_pending,
		my.flash_kick_press_timer, my.flash_kick_strength_limit, 8u };
}

/* Clears the reversal latch and steps each special move's command by the input: the Sonic Boom's, the
   Double Somersault Kick's, and the Flash Kick's (by its step, table 0x083F4E: a down charge, let go, up and
   a kick). 'motion_word' the motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t guile::motion_driver(uint32_t motion_word)
{
	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = sonic_boom_motion(motion_word);
	cycles(18);
	motion_word = double_somersault_motion(motion_word);
	cycles(10);
	const uint8_t step = my.flash_kick_motion_step;
	set_low_word(motion_word, guile_flash_kick_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case FLASH_ARM:
		flash_kick_arm();
		return motion_word;
	case FLASH_CHARGE:
		flash_kick_charge();
		return motion_word;
	case FLASH_LET_GO:
		return flash_kick_let_go(motion_word);
	case FLASH_UP:
		return flash_kick_up(motion_word);
	case FLASH_BUTTON:
		return flash_kick_button(motion_word);
	default:
		invalid_jump(guile_flash_kick_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* With the super gauge's gate open (reaction_gate), steps the Double Somersault Kick's command by its
   step (table 0x083C1C): a down charge, let go, forward, back, then up and a kick. 'motion_word' the
   motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t guile::double_somersault_motion(uint32_t motion_word)
{
	cycles(18);
	const bool open = reaction_gate();
	cycles((!open) ? 10 : 8);
	if (!open)
	{
		cycles(16);
		return motion_word;
	}
	const uint8_t step = my.double_somersault_motion_step;
	set_low_word(motion_word, guile_double_somersault_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case SUPER_ARM:
		super_arm();
		return motion_word;
	case SUPER_CHARGE:
		super_charge();
		return motion_word;
	case SUPER_LET_GO:
		super_let_go();
		return motion_word;
	case SUPER_FORWARD:
		super_direction(FORWARD);
		return motion_word;
	case SUPER_BACK:
		super_direction(BACK);
		return motion_word;
	case SUPER_UP_KICK:
		return super_up_kick(motion_word);
	case SUPER_KICK:
		return super_kick(motion_word);
	default:
		invalid_jump(guile_double_somersault_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Double Somersault Kick's start: on to the charge, with its time (0x0981E2). */
void guile::super_arm(void)
{
	my.double_somersault_motion_step += 2u;
	my.double_somersault_charge_timer = guile_double_somersault_charge_time;
	cycles(64);
}

/* Its charge: down held without forward counts the charge time down, and at its end the command moves on
   (and runs the let-go's test at once); anything else restarts the time. */
void guile::super_charge(void)
{
	const uint8_t stick = (uint8_t)player->curr_input_facing;
	cycles((stick & FORWARD) != 0u ? 32 : 30);
	if ((stick & FORWARD) != 0u)
	{
		my.double_somersault_charge_timer = guile_double_somersault_charge_time;
		cycles(48);
		return;
	}
	cycles(((stick & DOWN) == 0u) ? 18 : 16);
	if ((stick & DOWN) == 0u)
	{
		my.double_somersault_charge_timer = guile_double_somersault_charge_time;
		cycles(48);
		return;
	}
	const uint8_t timer = my.double_somersault_charge_timer;
	my.double_somersault_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	my.double_somersault_motion_step += 2u;
	cycles(16);
	super_let_go();
}

/* Letting go of its charge: forward, or down let go, moves the command on with a random window (the table
   at 0x083D3E); down still held without forward restarts the charge time. */
void guile::super_let_go(void)
{
	const uint8_t stick = (uint8_t)player->curr_input_facing;
	cycles((stick & FORWARD) != 0u ? 32 : 30);
	if ((stick & FORWARD) == 0u)
	{
		cycles(((stick & DOWN) == 0u) ? 18 : 16);
		if ((stick & DOWN) != 0u)
		{
			cycles(10);
			my.double_somersault_charge_timer = guile_double_somersault_charge_time;
			cycles(48);
			return;
		}
	}
	my.double_somersault_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.double_somersault_charge_window = guile_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* Counts a command's window down; at its end the command starts over (true). */
bool guile::window_out(uint8_t &step, uint8_t &window)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		step = 0u;
		cycles(32);
		return true;
	}
	return false;
}

/* Forward, then back (direction, a bit of the stick): within the window (else the command starts over)
   the direction moves the command on with a new random window. */
void guile::super_direction(uint8_t direction)
{
	if (window_out(my.double_somersault_motion_step, my.double_somersault_charge_window))
		return;
	cycles(((player->curr_input_facing & direction) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & direction) == 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	my.double_somersault_motion_step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	my.double_somersault_charge_window = guile_charge_windows[random & 0x1Fu];
	cycles(46);
}

/* Up within the window: the command moves on to the kick, with 0xA frames for it, and a kick pressed or
   let go at once picks the strength. 'motion_word' the motion's work word (dispatch entry, tested
   buttons), handed back (the original's D1). */
uint32_t guile::super_up_kick(uint32_t motion_word)
{
	if (window_out(my.double_somersault_motion_step, my.double_somersault_charge_window))
		return motion_word;
	cycles(((player->curr_input_facing & UP) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & UP) == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.double_somersault_motion_step += 2u;
	my.double_somersault_button_window = 0xAu;
	set_low_word(motion_word, KICKS);
	cycles(58);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return double_somersault_strength_pick((uint16_t)pressed);
}

/* The kick within its window (else the command starts over): pressed or let go, it picks the strength.
   'motion_word' the motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t guile::super_kick(uint32_t motion_word)
{
	if (window_out(my.double_somersault_motion_step, my.double_somersault_button_window))
		return motion_word;
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return double_somersault_strength_pick((uint16_t)pressed);
}

/* Picks the Double Somersault Kick's strength (0, 1 or 2) by the kicks in pressed (LIGHT_KICK, MEDIUM_KICK,
   else the heavy) and records it as the reversal's unless one is latched; with the button still held commits
   the move, else with the reversal flag set latches the reversal. Hands back action_hold's D1 (the commit's
   scratch where it commits). */
uint32_t guile::double_somersault_strength_pick(uint16_t pressed)
{
	uint8_t strength = 0u;
	cycles((pressed & LIGHT_KICK) != 0u ? 24 : 22);
	if ((pressed & LIGHT_KICK) == 0u)
	{
		strength = 1u;
		cycles((pressed & MEDIUM_KICK) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_KICK) == 0u)
		{
			strength = 2u;
			cycles(4);
		}
	}
	my.double_somersault_strength_pending = strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = DOUBLE_SOMERSAULT;
		player->reversal_strength = my.double_somersault_strength_pending;
		cycles(36);
	}

	bool released = false;
	cycles(18);
	uint32_t result = action_hold(player, released);
	cycles((!released) ? 10 : 8);
	if (released)
	{
		my.special_id = DOUBLE_SOMERSAULT;
		my.double_somersault_strength = my.double_somersault_strength_pending;
		cycles(46);
		uint32_t ignored = 0;
		double_somersault_commit(result, ignored, released);
		return result;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		cycles((player->reversal_flag == 0u) ? 22 : 20);
		if (player->reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			cycles(16);
		}
	}
	cycles(16);
	return result;
}

/* Commits the Double Somersault Kick: the special move state, its substate and variant cleared, the attack
   flag set and counted, the difficulty event. Hands back 1 (committed, the original's D0), p_zero clear.
   (It clears the Flash Kick's command step and leaves its own: so the original has it.) 'scratch' the
   difficulty range's scratch word (the original's D1). 'strength_table' the difficulty range's scratch
   pointer (the original's A0). */
uint32_t guile::double_somersault_commit(uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	player->state = PLAYER_SPECIAL_MOVE;
	player->substate = 0u;
	player->state_variant = 0u;
	my.flash_kick_motion_step = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	cycles(114);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	cycles(20);
	p_zero = false;
	return 1u;
}

/* Steps the Sonic Boom's command by its step (table 0x083D9A): a back charge, let go, forward and a punch.
   'motion_word' the motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t guile::sonic_boom_motion(uint32_t motion_word)
{
	const uint8_t step = my.sonic_boom_motion_step;
	set_low_word(motion_word, guile_sonic_boom_motion_table[step / 2u]);
	cycles(40);
	switch (step)
	{
	case BOOM_ARM:
		sonic_boom_arm();
		return motion_word;
	case BOOM_CHARGE:
		sonic_boom_charge();
		return motion_word;
	case BOOM_LET_GO:
		sonic_boom_let_go();
		return motion_word;
	case BOOM_FORWARD:
		return sonic_boom_forward(motion_word);
	case BOOM_PUNCH:
		return guile_sonic_boom_button(motion_word);    /* (a punch pressed or let go, else the press window's step) */
	default:
		invalid_jump(guile_sonic_boom_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Sonic Boom's start: on to the charge, with its time (guile_sonic_boom_charge_time), its window, press
   timer and strength limit cleared. */
void guile::sonic_boom_arm(void)
{
	my.sonic_boom_motion_step += 2u;
	my.sonic_boom_charge_timer = guile_sonic_boom_charge_time;
	my.sonic_boom_motion_window = 0u;
	my.sonic_boom_press_timer = 0u;
	my.sonic_boom_strength_limit = 0u;
	cycles(100);
}

/* Its charge: back held counts the charge time down, and at its end the command moves on; back let go
   restarts it (the window, press timer and strength limit cleared). */
void guile::sonic_boom_charge(void)
{
	cycles(((player->curr_input_facing & BACK) == 0u) ? 30 : 28);
	if ((player->curr_input_facing & BACK) == 0u)
	{
		my.sonic_boom_charge_timer = guile_sonic_boom_charge_time;
		my.sonic_boom_motion_window = 0u;
		my.sonic_boom_press_timer = 0u;
		my.sonic_boom_strength_limit = 0u;
		cycles(80);
		return;
	}
	const uint8_t timer = my.sonic_boom_charge_timer;
	my.sonic_boom_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.sonic_boom_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Letting go of back: the command moves on with a random window (guile_sonic_boom_motion_windows). */
void guile::sonic_boom_let_go(void)
{
	const uint8_t stick = (uint8_t)(player->curr_input_facing & 0xFu);
	cycles((stick & BACK) != 0u ? 40 : 38);
	if ((stick & BACK) == 0u)
	{
		my.sonic_boom_motion_step += 2u;
		cycles(34);
		bool zero = false;
		uint32_t ignored = 0;
		const uint32_t random = rng(ignored, zero);
		my.sonic_boom_motion_window = guile_sonic_boom_motion_windows[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
}

/* Forward (the stick at forward alone) within the window (else the command starts over): the command moves
   on to the punch, its press window opened (8 frames, the strength limit 6), and a punch pressed or let go
   at once picks the strength. 'motion_word' the motion's work word (dispatch entry, tested buttons), handed
   back (the original's D1). */
uint32_t guile::sonic_boom_forward(uint32_t motion_word)
{
	const uint8_t window = my.sonic_boom_motion_window;
	my.sonic_boom_motion_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.sonic_boom_motion_step = 0u;
		cycles(16);
		cycles(16);
		return motion_word;
	}
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != FORWARD) ? 38 : 36);
	if (stick != FORWARD)
	{
		cycles(16);
		return motion_word;
	}
	my.sonic_boom_motion_step += 2u;
	my.sonic_boom_press_timer = 8u;
	my.sonic_boom_strength_limit = 6u;
	set_low_word(motion_word, PUNCHES);
	cycles(74);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 12);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return sonic_boom_strength_pick((uint8_t)pressed);
}

/* Picks the Sonic Boom's strength (0, 1 or 2) by the punches in pressed (LIGHT_PUNCH, MEDIUM_PUNCH, else
   the heavy). A strength the
   press window no longer allows (its limit below twice the strength plus 2), or his projectile still out,
   only steps the press window; else records it as the reversal's and commits the move with the button
   still held, or latches the reversal with its flag set and steps the press window. Hands back D1 (twice
   the strength plus 2, then action_hold_plain's). */
uint32_t guile::sonic_boom_strength_pick(uint8_t pressed)
{
	uint32_t strength_word = 0u;
	cycles((pressed & LIGHT_PUNCH) != 0u ? 24 : 22);
	if ((pressed & LIGHT_PUNCH) == 0u)
	{
		strength_word = 1u;
		cycles((pressed & MEDIUM_PUNCH) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_PUNCH) == 0u)
		{
			strength_word = 2u;
			cycles(4);
		}
	}
	my.sonic_boom_strength_pending = strength_word;
	strength_word = (uint8_t)(strength_word * 2u);
	strength_word = (uint8_t)(strength_word + 2u);
	cycles((my.sonic_boom_strength_limit < strength_word) ? 42 : 40);
	if (my.sonic_boom_strength_limit < strength_word)
	{
		sonic_boom_press_window_step();
		return strength_word;
	}
	cycles((player->owned_object_ptr != 0u) ? 22 : 20);
	if (player->owned_object_ptr != 0u)
	{
		sonic_boom_press_window_step();
		return strength_word;
	}
	player->reversal_id = SONIC_BOOM;
	player->reversal_strength = my.sonic_boom_strength_pending;
	cycles(54);
	bool released = false;
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		uint32_t ignored = 0;
		charge_commit(sonic_boom_move(), strength_word, ignored);
		return strength_word;
	}
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	sonic_boom_press_window_step();
	return strength_word;
}

/* The Sonic Boom's press window step (charge_press_window). (The original's is a copy of
   blanka::rolling_attack_press_window_step, at its own addresses.) */
void guile::sonic_boom_press_window_step(void)
{
	charge_press_window(sonic_boom_move());
}

/* A charge move's press window (the Sonic Boom's, the Flash Kick's): counts its timer down; at its end
   lowers the strength limit by 2, and with none left the command starts over, else the timer restarts at
   2. */
void guile::charge_press_window(const charge_move &move)
{
	const uint8_t timer = move.press_timer;
	move.press_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	const uint8_t limit = move.strength_limit;
	move.strength_limit = limit - 2u;
	cycles((limit == 2u) ? 26 : 24);
	if (limit == 2u)
	{
		move.step = 0u;
		cycles(32);
		return;
	}
	move.press_timer = 2u;
	cycles(16);
	cycles(16);
}

/* A charge move from the reversal (reversal_entry_e's table at 0x083F3C): commits it at the reversal's
   strength, p_zero clear. 'committed' set to 1 by the commit (the original's D0). 'scratch' the difficulty
   event's scratch word, its low word handed back (the original's D1). */
void guile::charge_reversal(const charge_move &move, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	move.pending = player->reversal_strength;
	cycles(38);
	charge_commit(move, scratch, strength_table);
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* Commits a charge move (the Sonic Boom, the Flash Kick): the special move state at the strength its button
   picked, its substate and variant cleared, its command over, the attack flag set, its special id, the
   super meter added to, the difficulty event, the attack counted. 'scratch' the difficulty event's scratch, low word
   handed back (the original's D1). 'strength_table' the difficulty event's strength table pointer (the original's
   A0). */
void guile::charge_commit(const charge_move &move, uint32_t &scratch, uint32_t &strength_table)
{
	player->state = PLAYER_SPECIAL_MOVE;
	move.strength = move.pending;
	player->substate = 0u;
	player->state_variant = 0u;
	move.step = 0u;
	player->attack_flag = 1u;
	my.special_id = move.id;
	cycles(138);
	super_meter_add(move.meter);
	cycles(18);
	uint32_t ignored = 0;
	difficulty_event(ignored, scratch, strength_table);
	attacks_started++;
	cycles(36);
}

/* The reversal (char_dispatch_e_reversal_entry): with the reversal flag set and the reversal's button
   held, commits the special move the reversal id names: the Double Somersault Kick (action_hold), or the
   Sonic Boom or the Flash Kick (action_hold_plain; by the table at 0x083F3C), at the reversal's strength.
   p_zero clear where a move committed, else set. 'committed' 1 once a special move commits, else 0 (the
   original's D0). 'scratch' the hold test's word, then the difficulty event's scratch word (the original's
   D1). 'strength_table' the difficulty event's strength table pointer (the original's A0). */
void guile::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		cycles((player->reversal_id != DOUBLE_SOMERSAULT) ? 26 : 24);
		if (player->reversal_id == DOUBLE_SOMERSAULT)
		{
			cycles(18);
			scratch = action_hold(player, p_zero);
			cycles((!p_zero) ? 10 : 8);
			if (p_zero)
			{
				cycles(10);
				my.special_id = DOUBLE_SOMERSAULT;
				my.double_somersault_strength = player->reversal_strength;
				cycles(36);
				committed = double_somersault_commit(scratch, strength_table, p_zero);
				return;
			}
		}
		else
		{
			cycles(18);
			scratch = action_hold_plain(p_zero);
			cycles((!p_zero) ? 10 : 8);
			if (p_zero)
			{
				const uint8_t move = player->reversal_id;
				my.special_id = move;
				scratch = guile_reversal_entry_e_table[move / 2u];
				cycles(64);
				switch (move)
				{
				case SONIC_BOOM:
					charge_reversal(sonic_boom_move(), committed, scratch, strength_table, p_zero);
					return;
				case FLASH_KICK:
					charge_reversal(flash_kick_move(), committed, scratch, strength_table, p_zero);
					return;
				default:
					invalid_jump(guile_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
				}
			}
		}
	}
	committed = 0u;
	cycles(20);
	p_zero = true;
}

/* The Flash Kick's start: on to the charge, with its time (guile_flash_kick_charge_time). */
void guile::flash_kick_arm(void)
{
	my.flash_kick_motion_step += 2u;
	my.flash_kick_charge_timer = guile_flash_kick_charge_time;
	cycles(68);
}

/* Its charge: down held counts the charge time down, and at its end the command moves on; down let go
   restarts it. */
void guile::flash_kick_charge(void)
{
	cycles(((player->curr_input & DOWN) == 0u) ? 30 : 28);
	if ((player->curr_input & DOWN) == 0u)
	{
		my.flash_kick_charge_timer = guile_flash_kick_charge_time;
		cycles(48);
		return;
	}
	const uint8_t timer = my.flash_kick_charge_timer;
	my.flash_kick_charge_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		my.flash_kick_motion_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Letting go of down: the command moves on with a random window (the table at 0x083FA0). Hands back D1
   (rng's). 'motion_word' the motion's work word, rng's taps on the way, handed back (the original's D1). */
uint32_t guile::flash_kick_let_go(uint32_t motion_word)
{
	cycles(((player->curr_input & DOWN) != 0u) ? 30 : 28);
	if ((player->curr_input & DOWN) == 0u)
	{
		my.flash_kick_motion_step += 2u;
		cycles(34);
		bool zero = false;
		const uint32_t random = rng(motion_word, zero);
		my.charge_window = guile_charge_b_release_charge_window[random & 0x1Fu];
		cycles(30);
	}
	cycles(16);
	return motion_word;
}

/* Up within the window (else the command starts over): the command moves on to the kick, its press window
   opened (8 frames, the strength limit 6), and a kick pressed or let go at once picks the strength.
   'motion_word' the motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t guile::flash_kick_up(uint32_t motion_word)
{
	const uint8_t window = my.charge_window;
	my.charge_window = window - 1u;
	cycles((window == 1u) ? 26 : 24);
	if (window == 1u)
	{
		my.flash_kick_motion_step = 0u;
		cycles(16);
		cycles(16);
		return motion_word;
	}
	cycles(((player->curr_input & UP) == 0u) ? 30 : 28);
	if ((player->curr_input & UP) == 0u)
	{
		cycles(16);
		return motion_word;
	}
	my.flash_kick_motion_step += 2u;
	my.flash_kick_press_timer = 8u;
	my.flash_kick_strength_limit = 6u;
	set_low_word(motion_word, KICKS);
	cycles(74);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			cycles(16);
			return motion_word;
		}
	}
	return flash_kick_strength_pick((uint16_t)pressed);
}

/* The kick: pressed or let go, it picks the strength; else the press window's step. 'motion_word' the
   motion's work word (dispatch entry, tested buttons), handed back (the original's D1). */
uint32_t guile::flash_kick_button(uint32_t motion_word)
{
	set_low_word(motion_word, KICKS);
	cycles(26);
	bool zero = false;
	uint32_t pressed = 0;
	input_edge((uint16_t)motion_word, pressed, zero);
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(18);
		input_newly_released((uint16_t)motion_word, pressed, zero);
		cycles(zero ? 10 : 8);
		if (zero)
		{
			charge_press_window(flash_kick_move());
			return motion_word;
		}
	}
	return flash_kick_strength_pick((uint16_t)pressed);
}

/* Picks the Flash Kick's strength (0, 1 or 2) by the kicks in pressed (LIGHT_KICK, MEDIUM_KICK, else the
   heavy). A strength the
   press window no longer allows only steps the press window; else records it as the reversal's unless one
   is latched, and commits the move with the button still held, or latches the reversal with its flag set
   and steps the press window. Hands back D1 (twice the strength plus 2, then action_hold_plain's). */
uint32_t guile::flash_kick_strength_pick(uint16_t pressed)
{
	uint32_t strength_word = 0u;
	cycles((pressed & LIGHT_KICK) != 0u ? 24 : 22);
	if ((pressed & LIGHT_KICK) == 0u)
	{
		strength_word = 1u;
		cycles((pressed & MEDIUM_KICK) != 0u ? 24 : 22);
		if ((pressed & MEDIUM_KICK) == 0u)
		{
			strength_word = 2u;
			cycles(4);
		}
	}
	my.flash_kick_strength_pending = strength_word;
	strength_word = (uint8_t)(strength_word * 2u);
	strength_word = (uint8_t)(strength_word + 2u);
	cycles((my.flash_kick_strength_limit < strength_word) ? 42 : 40);
	if (my.flash_kick_strength_limit < strength_word)
	{
		charge_press_window(flash_kick_move());
		return strength_word;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = FLASH_KICK;
		player->reversal_strength = my.flash_kick_strength_pending;
		cycles(36);
	}
	cycles(18);
	bool released = false;
	strength_word = action_hold_plain(released);
	cycles(released ? 10 : 12);
	if (released)
	{
		uint32_t ignored = 0;
		charge_commit(flash_kick_move(), strength_word, ignored);
		return strength_word;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		cycles((player->reversal_flag == 0u) ? 22 : 20);
		if (player->reversal_flag != 0u)
		{
			player->reversal_commit_latch = 1u;
			cycles(16);
		}
	}
	charge_press_window(flash_kick_move());
	return strength_word;
}

/* The standing normal's pick: counts the attack, sets action mode ACTION_STAND and picks the punch or the
   kick by the action phase. 'picked_strength' the attack edge's picked strength, its low word the dispatch's on the
   way (the original's D1). */
void guile::stand_attack(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	attacks_started++;
	player->action_mode = ACTION_STAND;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, guile_stand_attack_table[action_phase / 2u]);
	cycles(84);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		stand_punch_pick(curr_input, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	case ATTACK_KICK:
		stand_kick_pick(curr_input, picked_strength, sound_pan, third, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(guile_stand_attack_table_ADDRESS + (int16_t)picked_strength);
	}
}

/* The standing punch by its strength (the animation select; table 0x0840D6): the light punch (step 0,
   sound 0), the medium punch or its throw, the heavy punch or its throw. 'sound_id' the sound request's id, its low
   word the dispatch's on the way (the original's D1). */
void guile::stand_punch_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, guile_stand_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		guile_light_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	case MEDIUM:
		stand_medium_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	case HEAVY:
		stand_heavy_punch(curr_input, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(guile_stand_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* A normal's far step, or its near one with the gap to the opponent below reach, and its sound (after
   sound_cycles). 'sound_id' the sound request's id (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the sound
   request keeps (the original's A4). */
void guile::far_or_near_step(uint8_t far_step, uint8_t near_step, uint16_t reach, uint8_t sound_variant, uint32_t sound_cycles, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = far_step;
	cycles((player->x_gap >= reach) ? 42 : 40);
	if (player->x_gap < reach)
	{
		player->action_step = near_step;
		cycles(16);
	}
	cycles(sound_cycles);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing punch's throw: with a direction other than down held (curr_input & 0xB, the stick as read),
   a throw's try (throw_attempt_grounded, kind throw_kind); caught, the throw's action step (throw_step) and
   true. p_zero as the try leaves it. */
bool guile::punch_throw_try(uint8_t curr_input, uint32_t throw_kind, uint8_t throw_step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	_Bool p_zero = 0;
	cycles(((curr_input & 0xBu) == 0u) ? 18 : 16);
	if ((curr_input & 0xBu) == 0u)
		return false;
	cycles(22);
	throw_attempt_grounded(throw_kind, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, p_zero);
	cycles(p_zero ? 10 : 8);
	if (p_zero)
		return false;
	player->action_step = throw_step;
	cycles(36);
	return true;
}

/* The standing medium punch: the medium throw's try (punch_throw_try, kind 0); caught, the medium throw (no
   sound). Else the far (step 3) or near (step 2, the gap below 0x28) medium punch, sound 1. p_zero clear. */
void guile::stand_medium_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	if (!punch_throw_try(curr_input, 0u, MEDIUM_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		far_or_near_step(3u, 2u, 0x28u, 1u, 26, sound_id, sound_pan, third, kept_pointer);
		cycles(20);
	}
	p_zero = false;
}

/* The standing heavy punch: the heavy throw's try (punch_throw_try, kind 1); caught, the heavy throw (no
   sound). Else step 5 with forward held, or the far (step 8) or near (step 4, the gap below 0x2D) heavy punch;
   sound 2. p_zero clear. */
void guile::stand_heavy_punch(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	if (punch_throw_try(curr_input, 1u, HEAVY_THROW, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer))
	{
		p_zero = false;
		return;
	}
	player->action_step = 5u;
	cycles(((player->curr_input_facing & FORWARD) != 0u) ? 46 : 44);
	if ((player->curr_input_facing & FORWARD) == 0u)
	{
		player->action_step = 8u;
		cycles((player->x_gap >= 0x2Du) ? 42 : 40);
		if (player->x_gap < 0x2Du)
		{
			player->action_step = 4u;
			cycles(16);
		}
	}
	cycles(26);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
	cycles(20);
	p_zero = false;
}

/* The standing kick by its strength (table 0x08417A). 'sound_id' the sound request's id, its low word the dispatch's
   on the way (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps (the original's
   A4). */
void guile::stand_kick_pick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, guile_stand_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		stand_light_kick(curr_input, sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	case MEDIUM:
		stand_medium_kick(curr_input, sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	case HEAVY:
		stand_heavy_kick(curr_input, sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	default:
		invalid_jump(guile_stand_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The standing light kick: with a direction other than down held, the hop (no sound); else step 0, sound 0.
   p_zero clear. 'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void guile::stand_light_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(((curr_input & 0xBu) == 0u) ? 18 : 16);
	if ((curr_input & 0xBu) != 0u)
	{
		player->action_step = KICK_HOP;
		cycles(36);
		p_zero = false;
		return;
	}
	guile_light_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);
}

/* The standing medium kick: with a direction other than down held, the slide (forward with forward held,
   else back); else the far (step 2) or near (step 1, the gap below 0x26) medium kick. Sound 1; p_zero
   clear. 'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1). 'sound_pan'
   the sound request's pan (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the value the sound request keeps (the original's A4). */
void guile::stand_medium_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(((curr_input & 0xBu) == 0u) ? 18 : 16);
	if ((curr_input & 0xBu) == 0u)
		far_or_near_step(2u, 1u, 0x26u, 1u, 26, sound_id, sound_pan, third, kept_pointer);
	else
	{
		player->action_step = SLIDE_FORWARD;
		cycles(((player->curr_input_facing & FORWARD) != 0u) ? 46 : 44);
		if ((player->curr_input_facing & FORWARD) == 0u)
		{
			player->action_step = SLIDE_BACK;
			cycles(16);
		}
		cycles(10);
		cycles(26);
		sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
	}
	cycles(20);
	p_zero = false;
}

/* The standing heavy kick: with a direction other than down held and the gap below 0x47, step 6; else the
   far one (the leap) or the near one (step 7, the gap below 0x48). Sound 2; p_zero clear. 'sound_id' the sound
   request's id, its low word the dispatch's on the way (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the sound
   request keeps (the original's A4). */
void guile::stand_heavy_kick(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	cycles(((curr_input & 0xBu) == 0u) ? 18 : 16);
	if ((curr_input & 0xBu) != 0u)
	{
		cycles((player->x_gap >= 0x47u) ? 26 : 24);
		if (player->x_gap < 0x47u)
		{
			player->action_step = 6u;
			cycles(42);
			sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
			cycles(20);
			p_zero = false;
			return;
		}
	}
	far_or_near_step(KICK_LEAP, 7u, 0x48u, 2u, 26, sound_id, sound_pan, third, kept_pointer);
	cycles(20);
	p_zero = false;
}

/* The crouching punch by its strength (table 0x08424C): steps 0, 1 and 2 with sounds 0, 1 and 2. p_zero
   clear. 'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1). 'sound_pan'
   the sound request's pan (the original's D2). 'third' the sound request's third longword (the original's D3).
   'kept_pointer' the value the sound request keeps (the original's A4). */
void guile::crouch_punch_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, guile_crouch_punch_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		guile_light_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);    /* (the original has its own copy) */
		return;
	case MEDIUM:
		guile_medium_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);
		return;
	case HEAVY:
		player->action_step = 2u;
		cycles(42);
		sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
		p_zero = false;
		cycles(20);
		return;
	default:
		invalid_jump(guile_crouch_punch_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The crouching kick by its strength (table 0x084294): steps 0 and 1 with sounds 0 and 1, step 2 with
   none. p_zero clear. 'sound_id' the sound request's id, its low word the dispatch's on the way (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the value the sound request keeps (the original's A4). */
void guile::crouch_kick_pick(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(sound_id, guile_crouch_kick_pick_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case LIGHT:
		guile_light_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);    /* (the original has its own copies */
		return;
	case MEDIUM:
		guile_medium_normal(player, sound_id, sound_pan, third, kept_pointer, p_zero);        /* of these two) */
		return;
	case HEAVY:
		player->action_step = 2u;
		p_zero = false;
		cycles(36);
		return;
	default:
		invalid_jump(guile_crouch_kick_pick_table_ADDRESS + (int16_t)sound_id);
	}
}

/* The jumping punch by its strength (table 0x084320): the light punch, or the medium or heavy punch or the
   air throw. With the air throw the normal attack state (its substate and variant cleared; p_negative
   set); else the jumping punch's animation (group 0x48, by the action step). p_zero clear. 'anim_group' the dispatch
   entry, then the animation group handed to set_animation (the original's D1). 'third' the sound request's third
   longword (the original's D3). 'throw_reach' the air throw's reach word (the original's D4). */
void guile::jump_punch_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	my.plain_punch_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, guile_jump_punch_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		jump_normal_step(0u, 3u, 0u, anim_group, loader_facing, third, anim_loader);
		break;
	case MEDIUM:
		jump_normal_or_throw(1u, 4u, 1u, 2u, AIR_PUNCH_THROW, my.plain_punch_attack, curr_input, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	case HEAVY:
		jump_normal_or_throw(2u, 5u, 2u, 2u, AIR_PUNCH_THROW, my.plain_punch_attack, curr_input, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	default:
		invalid_jump(guile_jump_punch_pick_table_ADDRESS + (int16_t)anim_group);
	}
	cycles((my.plain_punch_attack != 0u) ? 22 : 20);
	if (my.plain_punch_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		player->substate = 0u;
		player->state_variant = 0u;
		p_negative = true;
		cycles(68);
	}
	else
	{
		uint32_t anim_index = player->action_step;
		set_low_word(anim_group, 0x48u);
		cycles(38);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		p_negative = false;
		cycles(20);
	}
	p_zero = false;
}

/* A jumping normal's step: moving_step, or still_step with no speed across, and its sound. 'sound_id' the sound
   request's id (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound request's
   pan (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader' the
   animation loader entry, the sound request's kept value (the original's A4). */
void guile::jump_normal_step(uint8_t moving_step, uint8_t still_step, uint8_t sound_variant, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	player->action_step = moving_step;
	cycles((player->vel_x != 0u) ? 38 : 36);
	if (player->vel_x == 0u)
	{
		player->action_step = still_step;
		cycles(16);
	}
	cycles(18);
	sound_req_variant(sound_variant, player, sound_id, loader_facing, third, anim_loader);
}

/* A jumping medium or heavy normal: near the ground (player_ground_proximity_test), or with neither left,
   right nor down held (curr_input & 7), or the air throw's try (throw_attempt_air_ok, kind throw_kind)
   missing, the jumping normal (jump_normal_step); the try catching, the air throw's step and its flag. 'sound_id'
   the sound request's id, as the throw's try leaves it (the original's D1). 'loader_facing' the sound request's pan,
   or the facing the throw leaves (the original's D2). 'sound_third' the sound request's third longword (the
   original's D3). 'throw_reach' the air throw's reach word (the original's D4). 'anim_record' the animation record
   handed to the air throw's try (the original's A0). */
void guile::jump_normal_or_throw(uint8_t moving_step, uint8_t still_step, uint8_t sound_variant, uint32_t throw_kind, uint8_t throw_step, uint8_t &throw_flag, uint8_t curr_input, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	bool zero = player_ground_proximity_test(player);    /* (the original has its own copy) */
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(((curr_input & 7u) == 0u) ? 18 : 16);
		if ((curr_input & 7u) != 0u)
		{
			uint32_t kind = throw_kind;
			bool negative = false;
			cycles(22);
			sound_id = throw_attempt_air_ok(kind, loader_facing, sound_third, throw_reach, anim_record, kept_pointer, zero, negative);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				player->action_step = throw_step;
				throw_flag = 1u;
				cycles(48);
				return;
			}
		}
	}
	jump_normal_step(moving_step, still_step, sound_variant, sound_id, loader_facing, sound_third, kept_pointer);
}

/* The jumping kick by its strength (table 0x084418), as the punch's: the air throw, or the jumping kick's
   animation (group 0x4A). 'anim_group' the dispatch entry, then the animation group handed to set_animation (the
   original's D1). 'third' the sound request's third longword (the original's D3). 'throw_reach' the air throw's
   reach word (the original's D4). */
void guile::jump_kick_pick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	my.plain_kick_attack = 0u;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, guile_jump_kick_pick_table[strength / 2u]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		jump_normal_step(2u, 0u, 0u, anim_group, loader_facing, third, anim_loader);
		break;
	case MEDIUM:
		jump_normal_or_throw(3u, 1u, 1u, 3u, AIR_KICK_THROW, my.plain_kick_attack, curr_input, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	case HEAVY:
		jump_normal_or_throw(5u, 4u, 2u, 3u, AIR_KICK_THROW, my.plain_kick_attack, curr_input, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	default:
		invalid_jump(guile_jump_kick_pick_table_ADDRESS + (int16_t)anim_group);
	}
	cycles((my.plain_kick_attack != 0u) ? 22 : 20);
	if (my.plain_kick_attack != 0u)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		player->substate = 0u;
		player->state_variant = 0u;
		p_negative = true;
		cycles(76);
	}
	else
	{
		uint32_t anim_index = player->action_step;
		set_low_word(anim_group, 0x4Au);
		cycles(38);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		p_negative = false;
		cycles(20);
	}
	p_zero = false;
}

/* His normals' states (char_dispatch_c_action row 3, 0x0844B0; as ryu::normal_state): during the hit freeze
   counts it down; otherwise runs the normal by its action mode (table 0x0844C8): standing, crouching, or the air
   throws. 'state_index' the word whose high byte the action mode index keeps (the original's D0). 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void guile::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, guile_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch ((int16_t)action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		air_throw(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing normal by its action phase: the punch's or the kick's. 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). */
void guile::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, guile_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch ((int16_t)action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step (table 0x0844EC): the light ones chain, the medium and heavy ones are
   plain, and the two throws. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). */
void guile::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_cpu_punch_run_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * 0:
	case 2 * 1:
		chain_normal_step(step_x2, stand_light_punch_chain(), frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 5:
	case 2 * 8:
		normal_plain(step_x2, guile_normal_plain_4_table, guile_normal_plain_4_table_ADDRESS, stand_animation_40_set, anim::high_byte_advance_or_neutral_b, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);    /* (the original has its own copy of the start) */
		return;
	case 2 * MEDIUM_THROW:
		medium_throw(step_x2, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * HEAVY_THROW:
		heavy_throw(step_x2, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_punch_run_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The chainable light normals (chain_normal): the standing light punch (the chain resets the action
   step), the standing light kick (the punches cleared from the input before the neutral handler), the
   crouching light punch, and the crouching light kick (the chain resets the substate; the punches
   cleared). */
guile::chain_normal guile::stand_light_punch_chain(void)
{
	return { guile_chain_normal_step_table, guile_chain_normal_step_table_ADDRESS, stand_animation_40_set, LIGHT_PUNCH, 0x40u, CHAIN_STEP, false };
}

guile::chain_normal guile::stand_light_kick_chain(void)
{
	return { guile_normal_plain_table, guile_normal_plain_table_ADDRESS, stand_animation_42_set, LIGHT_KICK, 0x42u, CHAIN_KEEP, true };
}

guile::chain_normal guile::crouch_light_punch_chain(void)
{
	return { guile_mode1_step_a_start_table, guile_mode1_step_a_start_table_ADDRESS, stand_animation_44_set, LIGHT_PUNCH, 0x44u, CHAIN_KEEP, false };
}

guile::chain_normal guile::crouch_light_kick_chain(void)
{
	return { guile_mode1_step_b_start_table, guile_mode1_step_b_start_table_ADDRESS, stand_animation_46_set, LIGHT_KICK, 0x46u, CHAIN_SUBSTATE, true };
}

/* A chainable light normal by its substate (kind.table): its animation's start, then its run
   (chain_or_neutral). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound request's pan on the way
   (the original's D2). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void guile::chain_normal_step(uint16_t step_x2, const chain_normal &kind, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, kind.table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		kind.start(p_player, frame_word, loader_facing, anim_loader);
		return;
	case NORMAL_ANIMATE:
		chain_or_neutral(kind, frame_word, loader_facing, frames_left, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(kind.table_address + (int16_t)frame_word);
	}
}

/* A chainable light normal's run: its animation out, back to neutral; else it animates, unless this frame
   allows the chain (the frame byte nonzero) and its button comes newly: then with the stand's checks
   passing the normal starts again (the attack counted, the opponent's byte +0x4A cleared, its animation
   by the action step and sound 0); the checks failing, the neutral handler of his pose (neutral_handlers,
   by the pose). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'throw_reach' the throw reach word handed on to the neutral helpers (the original's D4). */
void guile::chain_or_neutral(const chain_normal &kind, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	const uint16_t pressed = ~p_player->prev_input & p_player->curr_input & kind.button;
	cycles((pressed == 0u) ? 46 : 44);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
		return;
	}
	cycles(20);
	const bool passed = player_methods(p_player).player_stand_checks();
	cycles(passed ? 10 : 8);
	if (passed)
	{
		attacks_started++;
		if (kind.reset == CHAIN_SUBSTATE)
			p_player->substate = 0u;
		mem_write8(AT32(p_player->opponent, -2) + 0x4Au, 0u);
		if (kind.reset == CHAIN_STEP)
			p_player->action_step = 0u;
		uint32_t anim_index = p_player->action_step;
		set_low_word(frame_word, kind.anim_group);
		cycles((kind.reset != CHAIN_KEEP) ? 102 : 86);
		bool negative = false;
		set_animation(p_player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		cycles(18);
		sound_req_variant(0u, p_player, frame_word, loader_facing, frames_left, anim_loader);
		return;
	}
	if (kind.mask_punches)
	{
		p_player->curr_input &= KICKS | 0xFu;    /* (the stick and the kicks kept) */
		cycles(32);
	}
	else
		cycles(12);
	const uint16_t pose = p_player->neutral_pose;
	set_low_word(frame_word, neutral_handlers[pose / 2u]);
	cycles(44);
	switch (pose)
	{
	case 0:
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 2:
		player_methods(p_player).set_state_win_lose_body(frame_word, loader_facing, ignored, anim_loader);
		return;
	case 4:
		state_decide_chain(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(p_player).stand_crouch_start(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader);
		return;
	case 8:
		player_methods(p_player).set_state_jump_directional(frame_word, loader_facing, ignored, anim_loader);
		return;
	case 10:
		player_crouch_enter(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		player_methods(p_player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal by its substate (table): its animation's start (start), then its run (run). 'frame_word' the frame
   word the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the
   facing set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the
   sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit
   helpers (the original's D4). 'anim_loader' the animation loader entry set_animation leaves, the sound request's
   kept value on the way (the original's A4). */
void guile::normal_plain(uint16_t step_x2, const uint16_t *table, uint32_t table_address, normal_start start, normal_run run, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case NORMAL_START:
		start(p_player, frame_word, loader_facing, anim_loader);
		return;
	case NORMAL_ANIMATE:
		run(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The medium throw by its substate (table 0x0845B0): its start, its hit, its end. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'third' the sound request's third
   longword (the original's D3). 'throw_reach' the throw's reach word, the hit's damage on the way (the original's
   D4). */
void guile::medium_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_medium_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case THROW_START:
		anim_loader = guile(p_player).medium_throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
	{
		uint32_t ignored = 0;
		guile(p_player).medium_throw_hit(false, frame_word, loader_facing, third, throw_reach, ignored, anim_loader);
		return;
	}
	case THROW_END:
		medium_throw_end(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_medium_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The medium throw's start: faces left, or right without input bit 0 (curr_input & 1), with its animation
   (group 0x40, by the action step). 'group_out' the animation group started, in its low word (the original's D1).
   'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation
   loader's address (the original's A4). */
uint32_t guile::medium_throw_start(uint32_t &group_out, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	player->facing = FACING_LEFT;
	cycles((player->curr_input & 1u) != 0u ? 64 : 66);
	if ((player->curr_input & 1u) == 0u)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	uint32_t anim_index = player->action_step, anim_group = 0x40u, ignored = 0;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The medium throw's hit, the player's and the computer's (its stage the substate, the computer's the
   state variant): at a frame with its byte set, marked (bit 7) the throw's sound (0x1480072) with the mark
   cleared and the animation advancing; unmarked the next stage and the opponent thrown (hit_apply:
   reaction 0, facing away, 0xB). With the frame byte zero the animation advances. 'frame_word' the frame word the
   advance leaves, the throw's sound id or the side hit from on the way (the original's D1). 'hit_class' the hit's
   class byte, the sound request's pan on the way (the original's D2). 'anim_record' the animation record the advance
   goes on to, the hit's on the way (the original's A0). 'anim_loader' the animation loader entry, the sound's kept
   value, then the hit effect object hit_apply leaves (the original's A4). */
void guile::medium_throw_hit(bool cpu, uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint8_t &stage = cpu ? player->state_variant : player->substate;
	const uint8_t frame = (uint8_t)player->anim_frame;
	const bool marked = frame >> 7;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(marked ? 10 : 8);
	if (marked)
	{
		player->anim_frame &= 0xFF00u;
		frame_word = 0x1480072u;
		cycles(46);
		sound_req_player_saved(player, frame_word, hit_class, third, anim_loader);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	stage += 2u;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	set_low_byte(hit_class, 0xBu);
	cycles(58);
	hit_apply(0u, frame_word, hit_class, damage, anim_record, anim_loader);
}

/* The medium throw's end: its animation out, turned round (the facing latch too) and back to neutral;
   else it animates. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte handed to the neutral helpers, cleared at the end (the original's
   D2). */
void guile::medium_throw_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->facing ^= 1u;
		p_player->facing_latch = p_player->facing;
		cycles(50);
		loader_facing = 0u;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, ignored);
}

/* The heavy throw by its substate (table 0x084634): its start, its slam, its end. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound request's pan on the way (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves, the sound request's
   kept value on the way (the original's A4). */
void guile::heavy_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_heavy_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case THROW_START:
		guile(p_player).heavy_throw_start(frame_word, loader_facing, third, anim_loader);
		return;
	case THROW_HIT:
	{
		uint32_t ignored = 0, scratch = 0;
		heavy_throw_slam(false, p_player, frame_word, loader_facing, third, throw_reach, ignored, anim_loader);
		return;
	}
	case THROW_END:
		heavy_throw_end(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_heavy_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The heavy throw's start: faces left, or right without input bit 1 (curr_input & 2), with its animation
   (group 0x40, by the action step) and the throw's sound (0x1490073). 'sound_id' the throw's sound id the sound
   request takes (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound
   request's pan on the way (the original's D2). 'anim_loader' the animation loader entry set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
void guile::heavy_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->facing = FACING_LEFT;
	cycles((player->curr_input & 2u) != 0u ? 64 : 62);
	if ((player->curr_input & 2u) == 0u)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	uint32_t anim_index = player->action_step, anim_group = 0x40u, ignored = 0;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x1490073u;
	cycles(22);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
}

/* The heavy throw's slam, the player's and the computer's (thrower's stage as medium_throw_hit has it): at
   a frame with its byte set, both players' hit freeze 0xC, the next stage, and the opponent's damage
   (hit_apply_damage: reaction 2, 0xB, 2, D4 -0x80, negated facing right), then object 0x36 once;
   with the frame byte zero the animation advances. p_opponent (A4) is left at the opponent. 'attacker_facing' the
   frame word the advance leaves, or the side the opponent is hit from (the original's D1). 'hit_class' the hit's
   class byte (the original's D2). 'effect_variant' the hit effect's variant byte (the original's D3). 'offset_x' the
   push's x offset (the original's D4). 'anim_record' the animation record the advance or the hit leaves (the
   original's A0). 'spare_word' a register word it leaves as it is (the original's A4). */
void guile::heavy_throw_slam(bool cpu, ram_ptr<struct player> thrower, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, ram_ref<struct player> p_opponent)
{
	cycles(((uint8_t)thrower->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)thrower->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(thrower, attacker_facing, anim_record);
		return;
	}
	thrower->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)thrower->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	(cpu ? thrower->state_variant : thrower->substate) += 2u;
	attacker_facing = thrower->facing;
	set_low_byte(hit_class, 0xBu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFF80u);
	cycles((thrower->facing == 0u) ? 122 : 120);
	if (thrower->facing != 0u)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(38);
	player_methods(thrower).hit_apply_damage(2u, 0u, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, anim_record, p_opponent.address);
	cycles(12);
	camera_shake_spawn_8_frames(anim_record, p_opponent);
}

/* The heavy throw's end: its animation out, the facing latch set and back to neutral; else it animates. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing'
   the facing byte handed to the neutral helpers, cleared at the end (the original's D2). */
void guile::heavy_throw_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->facing_latch = p_player->facing;
		cycles(30);
		loader_facing = 0u;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, ignored);
}

/* A standing kick by its action step (table 0x0846D8): the light one chains, the hop, the far heavy one
   leaps, the slides, the others are plain. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). */
void guile::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * SLIDE_FORWARD:
	case 2 * SLIDE_BACK:
		slide(step_x2, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * KICK_LEAP:
		leap(step_x2, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * KICK_HOP:
		hop(step_x2, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 0:
		chain_normal_step(step_x2, stand_light_kick_chain(), frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 6:
	case 2 * 7:
		normal_plain(step_x2, guile_normal_plain_2_table, guile_normal_plain_2_table_ADDRESS, stand_animation_42_set, anim::high_byte_advance_or_neutral_b, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);    /* (the original has its own copies of both) */
		return;
	default:
		invalid_jump(guile_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide by its substate (table 0x0846FA): its start, its slide, its end. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). */
void guile::slide(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_slide_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SLIDE_START:
	{
		uint32_t ignored = 0;
		anim_loader = guile(p_player).slide_start(false, frame_word, loader_facing, ignored);
		return;
	}
	case SLIDE_MOVE:
		frame_word = guile(p_player).slide_move(frame_word);
		return;
	case SLIDE_END:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(guile_slide_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The slide's start, the player's and the computer's (its stage the substate, the computer's the state
   variant): the forward one (an odd action step) at vel_x 0x300, accel_x 0x18, the back one at -0x300 and
   -0x10 (both negated facing left), with its animation (group 0x42, by the action step). 'group_out' the animation
   group started, left in its low word (the original's D1). */
uint32_t guile::slide_start(bool cpu, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	(cpu ? player->state_variant : player->substate) += 2u;
	cycles((player->action_step & 1u) == 0u ? 42 : 40);
	if ((player->action_step & 1u) == 0u)
	{
		player->vel_x = -0x300;
		player->vel_y = 0;
		player->accel_x = -0x10;
		player->accel_y = 0;
		cycles(64);
	}
	else
	{
		player->vel_x = 0x300;
		player->vel_y = 0;
		player->accel_x = 0x18;
		player->accel_y = 0;
		cycles(74);
	}
	cycles((player->facing != 0u) ? 22 : 20);
	if (player->facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_index = player->action_step, anim_group = 0x42u;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The slide: friction while the frame byte is zero, else on to its end; its animation advances. Hands back
   D1. 'frame_word' the frame word the animation advance leaves, handed back (the original's D1). */
uint32_t guile::slide_move(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		apply_friction(player);
	}
	else
	{
		player->substate += 2u;
		cycles(26);
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	return frame_word;
}

/* The leap (the far standing heavy kick) by its substate (table 0x084782): its start, its landing, its end.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void guile::leap(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_leap_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case LEAP_START:
	{
		uint32_t ignored = 0;
		anim_loader = guile(p_player).leap_start(false, frame_word, loader_facing, ignored);
		return;
	}
	case LEAP_LAND:
		frame_word = guile(p_player).leap_land(frame_word);
		return;
	case LEAP_END:
		advance_or_return_neutral_b_copy(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, p_player);    /* (the original has its own copy) */
		return;
	default:
		invalid_jump(guile_leap_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The leap's start, the player's and the computer's (stage as slide_start has it): its animation (group
   0x42, by the action step), airborne at vel 0x600 and 0x200, accel 0x10 and 0x9C (across negated facing
   left). 'group_out' the animation group started, left in its low word (the original's D1). */
uint32_t guile::leap_start(bool cpu, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	(cpu ? player->state_variant : player->substate) += 2u;
	uint32_t anim_index = player->action_step, anim_group = 0x42u;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	player->air_state = 1u;
	player->vel_x = 0x600;
	player->vel_y = 0x200;
	player->accel_x = 0x10;
	player->accel_y = 0x9C;
	cycles((player->facing != 0u) ? 102 : 100);
	if (player->facing == 0u)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The leap in the air: friction; falling and at the floor (floor_clamp), landed (on to its end, one frame
   left of its animation, which advances). 'frame_word' the floor's gap, then the frame word the advance leaves,
   handed back (the original's D1). */
uint32_t guile::leap_land(uint32_t frame_word)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(16);
		return frame_word;
	}
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(16);
		return frame_word;
	}
	player->substate += 2u;
	player->air_state = 0u;
	player->anim_frames_left = 1u;
	cycles(58);
	uint32_t ignored_2 = 0;
	anim::advance(player, frame_word, ignored_2);
	return frame_word;
}

/* The hop (the standing light kick with a direction) by its substate (table 0x084802): its start, its
   landing, its end (hop_end). 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'third' the sound request's third longword (the original's D3). */
void guile::hop(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_hop_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case HOP_START:
		anim_loader = guile(p_player).hop_start(frame_word, loader_facing);
		return;
	case HOP_LAND:
		guile(p_player).hop_land(frame_word, loader_facing, third, anim_loader);
		return;
	case HOP_END:
		hop_end(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_hop_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The hop's start: vel 0x400 and 0x600 (across negated facing left), accel_y 0x80, airborne, with its
   animation (group 0x42, by the action step). 'group_out' the animation group started, in its low word (the
   original's D1). 'loader_facing' the low byte the animation's loader leaves (the original's D2). 'anim_loader' the
   animation loader's address (the original's A4). */
uint32_t guile::hop_start(uint32_t &group_out, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	uint32_t anim_index = player->action_step, anim_group = 0x42u, ignored = 0;
	player->vel_x = 0x400;
	player->vel_y = 0x600;
	player->accel_x = 0;
	player->accel_y = 0x80;
	cycles((player->facing != FACING_LEFT) ? 122 : 120);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->air_state = 1u;
	cycles(26);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The hop in the air: friction; falling and at the floor, landed: on to its end, the attack flags cleared,
   the landing's sound, 7 frames in the high byte of speed_select_timer, and the landing's animation (group
   0xA reset). Else its animation advances. 'frame_word' the frame word the advance leaves, the floor's gap, the
   sound id and the landing group on the way (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void guile::hop_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	bool above = false;
	uint32_t anim_index = 0;    /* (floor_clamp's D0: the landing animation's index) */
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, anim_index, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	player->attack_flag = 0u;
	player->cpu_attack_flag = 0u;
	cycles(82);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x700u;
	set_low_word(frame_word, 0xAu);
	cycles(34);
	anim_loader = set_animation_reset(anim_index, player, frame_word, loader_facing, ignored);
}

/* The hop's end: counts the high byte of the player's speed_select_timer down and, at its end, returns the
   player to neutral. */
void guile::hop_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t timer = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | (((timer - 1u) & 0xFFu) << 8u);
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	uint32_t ignored = 0;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* A crouching normal by its action phase: the punch's or the kick's (as deejay::normal_crouch). 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). */
void guile::normal_crouch(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t phase = (uint16_t)((mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, guile_normal_crouch_table[(int16_t)phase / 2]);
	cycles(40);
	switch ((int16_t)phase)
	{
	case ATTACK_PUNCH:
		normal_crouch_punch(phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_crouch_kick(phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching punch by its action step (table 0x08494A): the light one chains, the others are plain. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void guile::normal_crouch_punch(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_cpu_crouch_kick_run_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * 0:
		chain_normal_step(step_x2, crouch_light_punch_chain(), frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
		normal_plain(step_x2, guile_mode1_step_a_recover_table, guile_mode1_step_a_recover_table_ADDRESS, stand_animation_44_set, advance_or_return_neutral_b_copy, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);    /* (the original has its own copies of both) */
		return;
	default:
		invalid_jump(guile_cpu_crouch_kick_run_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching kick by its action step (table 0x0849FE): the light one chains, the others are plain (with
   their sounds in their run). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the
   way (the original's D1). */
void guile::normal_crouch_kick(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_cpu_crouch_punch_run_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * 0:
		chain_normal_step(step_x2, crouch_light_kick_chain(), frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
		normal_plain(step_x2, guile_mode1_step_b_recover_table, guile_mode1_step_b_recover_table_ADDRESS, stand_animation_46_set, crouch_kick_animate, frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, p_player);    /* (the original has its own copy of the start) */
		return;
	default:
		invalid_jump(guile_cpu_crouch_punch_run_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The crouching medium and heavy kick's run: sound 1 at a frame byte of 1, sound 2 at one of 2 to 0x80;
   then its animation, or with it out back to neutral. 'frame_word' the frame word the animation advance leaves (the
   dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing set_animation's loader leaves,
   the sound request's pan on the way (the original's D2). 'sound_third' the sound request's third longword (the
   original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void guile::crouch_kick_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	const uint8_t cue = (uint8_t)p_player->anim_frame - 1u;
	const bool first = cue == 0u;
	cycles((int8_t)cue < 0 ? 26 : 24);
	if ((int8_t)cue >= 0)
	{
		cycles(first ? 10 : 8);
		if (first)
		{
			cycles(26);
			sound_req_variant(1u, p_player, frame_word, loader_facing, sound_third, anim_loader);
		}
		else
		{
			cycles(26);
			sound_req_variant(2u, p_player, frame_word, loader_facing, sound_third, anim_loader);
			cycles(10);
		}
	}
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, ignored);
	}
	else
	{
		cycles(10);
		return_to_neutral(frame_word, loader_facing, sound_third, hit_offset_x, ignored, anim_loader, p_player);
	}
}

/* The air throws (action mode ACTION_JUMP, the normal attack state input_edge_k leaves them in) by the
   action step: the punch's, the kick's. 'frame_word' the frame word the animation advance leaves, the dispatch entry
   on the way (the original's D1). */
void guile::air_throw(uint16_t mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_air_throw_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((int16_t)step_x2)
	{
	case 2 * AIR_PUNCH_THROW:
		air_punch_throw(step_x2, frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	case 2 * AIR_KICK_THROW:
		air_kick_throw(step_x2, frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_air_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch's air throw by its substate (table 0x084AE8): its start, its hold, the fall after the throw,
   and the landing with the opponent still held. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   sound request's pan on the way (the original's D2). 'third' the sound request's third longword (the original's
   D3). 'throw_reach' the throw's reach word, the hit's damage on the way (the original's D4). */
void guile::air_punch_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_air_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case AIR_THROW_START:
		guile(p_player).air_punch_throw_start(frame_word, loader_facing, third, anim_loader);
		return;
	case AIR_THROW_HOLD:
		guile(p_player).air_punch_throw_hold(frame_word, loader_facing, throw_reach, anim_loader);
		return;
	case AIR_THROW_FALL:
		air_punch_throw_fall(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	case AIR_THROW_LANDED:
		air_punch_throw_landed(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_air_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch's air throw's start: turned round with a direction other than down held and not forward, hit
   freeze 0xC, the facing latch, its animation (group 0x52, by the action step), the throw's sound
   (0x1480072); friction, and falling at the floor landed (on to its landing, animation group 0x54
   reset). 'sound_id' the throw's sound id, then the floor's gap and the landing group (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the sound request's pan on the way (the original's
   D2). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void guile::air_punch_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	cycles(((player->curr_input_facing & (BACK | FORWARD | UP)) == 0u) ? 46 : 44);
	if ((player->curr_input_facing & (BACK | FORWARD | UP)) != 0u)
	{
		cycles((player->curr_input_facing & FORWARD) != 0u ? 32 : 30);
		if ((player->curr_input_facing & FORWARD) == 0u)
		{
			player->facing ^= 1u;
			cycles(20);
		}
	}
	player->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	uint32_t anim_index = player->action_step, anim_group = 0x52u;
	bool negative = false;
	cycles(74);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	sound_id = 0x1480072u;
	cycles(30);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		uint32_t landing_index = 0;    /* (floor_clamp's D0) */
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, landing_index, sound_id, above); }
		cycles((!above) ? 10 : 12);
		if (!above)
		{
			player->substate = AIR_THROW_LANDED;
			set_low_word(sound_id, 0x54u);
			cycles(34);
			anim_loader = set_animation_reset(landing_index, player, sound_id, loader_facing, ignored);
			return;
		}
	}
	cycles(16);
}

/* The punch's air throw's hold: its animation advances, and at its end the throw (on to the fall;
   hit_apply: reaction 8, his facing, 0xC); friction, and falling at the floor landed (on to its landing,
   animation group 0x54 reset). 'frame_word' the frame word the advance leaves, the side hit from, the floor's gap
   and the landing group on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves,
   the hit's class on the way (the original's D2). 'anim_loader' the animation loader entry, the hit effect object
   hit_apply leaves on the way (the original's A4). */
void guile::air_punch_throw_hold(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		player->substate += 2u;
		set_low_byte(frame_word, player->facing);
		set_low_byte(loader_facing, 0xCu);
		cycles(58);
		hit_apply(8u, frame_word, loader_facing, damage, ignored, anim_loader);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		uint32_t landing_index = 0;    /* (floor_clamp's D0) */
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, landing_index, frame_word, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			player->substate = AIR_THROW_LANDED;
			set_low_word(frame_word, 0x54u);
			cycles(34);
			anim_loader = set_animation_reset(landing_index, player, frame_word, loader_facing, ignored);
			return;
		}
	}
	cycles(16);
}

/* The fall after the punch's air throw: falling at the floor, back to neutral (player_return_to_neutral);
   else friction. 'frame_word' the floor's gap, then what the neutral helpers leave (the original's D1).
   'loader_facing' the facing byte handed to the neutral helpers, cleared on landing (the original's D2). */
void guile::air_punch_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)p_player->vel_y < 0)
	{
		bool above = false;
		uint32_t ignored = 0, ignored_2 = 0;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(p_player, ignored, frame_word, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			cycles(12);
			loader_facing = 0u;
			player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored_2, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	apply_friction(p_player);
}

/* The punch's air throw landed with the opponent held: its animation advances, and at its end the
   opponent let go (hit_apply: reaction 0, his facing, 0xC) and back to neutral. 'frame_word' the frame word the
   advance leaves, the side hit from on the way (the original's D1). 'loader_facing' the facing byte handed to the
   neutral helpers, the hit's class on the way (the original's D2). 'throw_reach' the throw's reach word, the hit's
   damage on the way (the original's D4). 'anim_loader' the animation loader entry, the hit effect object hit_apply
   leaves on the way (the original's A4). */
void guile::air_punch_throw_landed(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(p_player, frame_word, ignored);
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	set_low_byte(frame_word, p_player->facing);
	set_low_byte(loader_facing, 0xCu);
	cycles(42);
	player_methods(p_player).hit_apply(0u, frame_word, loader_facing, throw_reach, ignored, anim_loader);
	cycles(12);
	player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
}

/* The kick's air throw by its substate (table 0x084BC2): its start, the fall, the slam, its end. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_loader' the
   animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void guile::air_kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_air_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case AIR_SLAM_START:
		anim_loader = guile(p_player).air_kick_throw_start(frame_word, loader_facing);
		return;
	case AIR_SLAM_FALL:
		guile(p_player).air_kick_throw_fall(frame_word, loader_facing, third, anim_loader);
		return;
	case AIR_SLAM_HIT:
	{
		uint32_t ignored = 0;
		{ uint32_t scratch = 0; air_kick_throw_slam(p_player, frame_word, loader_facing, third, throw_reach, ignored, anim_loader); }
		return;
	}
	case AIR_SLAM_END:
		anim::advance_then_neutral_on_sign_b(frame_word, loader_facing, third, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_air_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick's air throw's start: turned round with a direction other than down held and not forward, hit
   freeze 0xC, the facing latch, no speed across and none upward, its animation (group 0x52, by the action
   step), friction. 'group_out' the animation group started, in its low word (the original's D1). 'loader_facing' the
   low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the
   original's A4). */
uint32_t guile::air_kick_throw_start(uint32_t &group_out, uint32_t &loader_facing)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	cycles(((player->curr_input_facing & (BACK | FORWARD | UP)) == 0u) ? 46 : 44);
	if ((player->curr_input_facing & (BACK | FORWARD | UP)) != 0u)
	{
		cycles((player->curr_input_facing & FORWARD) != 0u ? 32 : 30);
		if ((player->curr_input_facing & FORWARD) == 0u)
		{
			player->facing ^= 1u;
			cycles(20);
		}
	}
	player->hitfreeze_counter = 0xCu;
	player->facing_latch = player->facing;
	uint32_t anim_group = 0x52u, anim_index = player->action_step, ignored = 0;
	cycles((int16_t)player->vel_y < 0 ? 78 : 76);
	if ((int16_t)player->vel_y >= 0)
	{
		player->vel_y = 0;
		cycles(16);
	}
	player->vel_x = 0;
	cycles(34);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	cycles(10);
	apply_friction(player);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The kick's air throw's fall: its animation advances, friction; at the floor, on to the slam with its
   animation (group 0x56 reset) and the slam's sound (0x1490073). 'frame_word' the frame word the advance leaves, the
   floor's gap and the slam's sound id on the way (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation loader entry
   set_animation leaves, the sound request's kept value on the way (the original's A4). */
void guile::air_kick_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, ignored);
	cycles(18);
	apply_friction(player);
	bool above = false;
	uint32_t landing_index = 0;    /* (floor_clamp's D0) */
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, landing_index, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	uint32_t anim_group = 0x56u;
	cycles(42);
	anim_loader = set_animation_reset(landing_index, player, anim_group, loader_facing, ignored);
	frame_word = 0x1490073u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The kick's air throw's slam, the player's and the computer's: on to its end, both players' hit freeze
   0xC, and the opponent's damage (hit_apply_damage: reaction 0xA, 0x3C, 0xF, 2, D4 -0x10, negated facing
   right), then object 0x36 once. p_opponent (A4) is left at the opponent. 'attacker_facing' the side the opponent is
   hit from (the original's D1). 'hit_class' the hit's class byte (the original's D2). 'effect_variant' the hit
   effect's variant byte (the original's D3). 'offset_x' the push's x offset (the original's D4). 'anim_record' the
   animation record register the hit leaves (the original's A0). 'spare_word' a register word it leaves as it is (the
   original's A4). */
void guile::air_kick_throw_slam(ram_ptr<struct player> thrower, uint32_t &attacker_facing, uint32_t &hit_class, uint32_t &effect_variant, uint32_t &offset_x, uint32_t &anim_record, ram_ref<struct player> p_opponent)
{
	thrower->substate += 2u;
	thrower->hitfreeze_counter = 0xCu;
	p_opponent = pointer_to((int16_t)thrower->opponent);
	p_opponent->hitfreeze_counter = 0xCu;
	attacker_facing = thrower->facing;
	set_low_byte(hit_class, 0xFu);
	set_low_byte(effect_variant, 2u);
	set_low_word(offset_x, 0xFFF0u);
	cycles((thrower->facing == FACING_LEFT) ? 122 : 120);
	if (thrower->facing != FACING_LEFT)
	{
		set_low_word(offset_x, 0u - offset_x);
		cycles(4);
	}
	cycles(38);
	player_methods(thrower).hit_apply_damage(0xAu, 0x3Cu, 0x1180050u, attacker_facing, hit_class, effect_variant, offset_x, anim_record, p_opponent.address);
	cycles(12);
	camera_shake_spawn_8_frames(anim_record, p_opponent);
}

/* His special moves' state (0x084C8A; as ryu::special_move_state): during the hit freeze counts it down; otherwise runs the move by
   its special id (table 0x084CA2). 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'third' the sound request's third longword (the original's D3). 'anim_loader' the
   animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void guile::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->guile.special_id);
	set_low_word(frame_word, guile_special_move_state_table[(int16_t)move / 2]);
	cycles(40);
	switch ((int16_t)move)
	{
	case DOUBLE_SOMERSAULT:
		double_somersault(move, frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SONIC_BOOM:
		sonic_boom(move, frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case FLASH_KICK:
		flash_kick(move, frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Double Somersault Kick by its substate (table 0x084CB4): the states it shares with the
   computer's (somersault_*; the original has its own copies of them), with the player's end. 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach word handed on to the
   neutral helpers (the original's D4). 'anim_loader' the animation loader entry set_animation leaves, the sound
   request's kept value on the way (the original's A4). */
void guile::double_somersault(uint16_t move, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_double_somersault_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SOMERSAULT_START:
		guile(p_player).somersault_start(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case SOMERSAULT_FREEZE:
		guile(p_player).somersault_freeze(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case SOMERSAULT_RISE:
		rising_move_lift_off(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case SOMERSAULT_LAND:
		guile(p_player).somersault_land(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case SOMERSAULT_TAKEOFF:
		guile(p_player).somersault_takeoff(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case SOMERSAULT_LAND_AGAIN:
		guile(p_player).somersault_land(frame_word, sound_pan, third, anim_record, anim_loader);    /* (cpu_somersault_land_again's copy) */
		return;
	case SOMERSAULT_END:
		anim::high_byte_advance_or_neutral(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_double_somersault_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Sonic Boom by its substate (table 0x084DFE): the throw, the recovery. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation
   loader entry, the projectile the launch leaves on the way (the original's A4). */
void guile::sonic_boom(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_sonic_boom_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case SONIC_THROW:
		guile(p_player).sonic_boom_throw(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SONIC_RECOVER:
		sonic_boom_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_sonic_boom_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Sonic Boom's sound: 0x71, 0x147 for player 2, panned by his facing (sound_req_post). */
void guile::sonic_boom_sound(uint32_t kept_pointer)
{
	uint16_t sound_id = 0x71u;
	cycles((player->index == PLAYER_1) ? 34 : 32);
	if (player->index != PLAYER_1)
	{
		sound_id = 0x147u;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	cycles(30);
	sound_req_post(sound_id, sound_pan, 0x14000B0u, kept_pointer);
}

/* The Sonic Boom's throw: its first frame (state variant 0) starts its animation (group 0x4C, by his
   strength) and its sound, between a save and a restore of the sound's registers; then its launch. 'frame_word' the
   animation group, then the frame word the advance leaves (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound request's pan on the way (the original's D2). 'p_object' the projectile
   register the restore and the launch leave (the original's A4). */
void guile::sonic_boom_throw(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> projectile = p_object;

	cycles((player->state_variant != 0u) ? 22 : 20);
	if (player->state_variant == 0u)
	{
		uint32_t new_loader = 0;    /* (the A4 set_animation leaves, for the sound) */
		bool negative = false;
		player->state_variant += 2u;
		uint32_t anim_index = my.sonic_boom_strength;
		set_low_word(frame_word, 0x4Cu);
		cycles(54);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
		cycles(18);
		sound_req_save(frame_word, loader_facing, third, 0u, new_loader);
		sonic_boom_sound(new_loader);
		cycles(18);
		uint32_t ignored = 0;
		sound_request_restore(frame_word, loader_facing, third, ignored, projectile.address);
	}
	sonic_boom_launch(false, frame_word, anim_record, projectile);
	p_object = projectile;
}

/* The Sonic Boom's launch, the player's and the computer's: at a frame with its byte set, spawns the
   projectile (PROJ_SONIC_BOOM_03, his own; its variant twice his strength, the computer's its animation
   select) when one is free, then moves on and picks the recovery time (recovery_pick); its animation
   advances. 'frame_word' the frame word the animation advance leaves (the original's D1). 'anim_record' the recovery
   table's address, then the animation record the advance goes on to (the original's A0). 'p_object' the projectile
   obj4_alloc leaves (the original's A4). */
void guile::sonic_boom_launch(bool cpu, uint32_t &frame_word, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> projectile = p_object;

	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		bool none_free = false;
		uint32_t ignored = 0, ignored_2 = 0;
		cycles(18);
		ignored = obj4_alloc(ignored_2, projectile.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			projectile->active = 1u;
			projectile->obj_type = PROJ_SONIC_BOOM_03;
			projectile->pos_x = player->pos_x;
			projectile->pos_y = player->pos_y;
			projectile->facing = player->facing;
			projectile->variant = cpu ? player->action_anim_sel : my.sonic_boom_strength * 2u;
			projectile->owner = address_of(player);
			player->owned_object_ptr = address_of(projectile);
			cycles(cpu ? 136 : 144);
		}
		player->substate += 2u;
		cycles(36);
		anim_record = recovery_pick();
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = projectile;
}

/* The Sonic Boom's recovery: counts the high byte of speed_select_timer down; past zero, back to neutral,
   else its animation advances. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the
   way (the original's D1). 'loader_facing' the facing byte handed to the neutral helpers, cleared at the end (the
   original's D2). */
void guile::sonic_boom_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t timer = (uint8_t)(p_player->speed_select_timer >> 8u) - 1u;
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((timer & 0xFFu) << 8u);
	cycles((int8_t)timer >= 0 ? 26 : 24);
	if ((int8_t)timer >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Flash Kick by its substate (table 0x084EB4): its start, the rise, the fall, the landing, its end. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing'
   the facing byte the animation loader leaves, the sound request's pan on the way (the original's D2). 'third' the
   sound request's third longword (the original's D3). 'anim_loader' the animation loader entry set_animation leaves,
   the sound request's kept value on the way (the original's A4). */
void guile::flash_kick(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_flash_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch ((int16_t)substate)
	{
	case FLASH_START:
		anim_loader = guile(p_player).flash_kick_start(frame_word, loader_facing, third, anim_record);
		return;
	case FLASH_RISE:
		anim::advance_step_at_frame_nonzero(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case FLASH_FALL:
		guile(p_player).flash_kick_land(frame_word, loader_facing, third, anim_record, anim_loader);    /* (the original has its own copy) */
		return;
	case FLASH_LANDED:
		anim::high_byte_substate_step(p_player, frame_word, anim_record);
		return;
	case FLASH_END:
		flash_kick_end(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(guile_flash_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Flash Kick's start: its speed and accelerations by his strength (vel_x negated facing left), airborne,
   its animation (group 0x4E, by the strength) and sound 2. 'anim_group' the animation group, then the frame word the
   advance leaves (the original's D1). 'third' the sound request's third longword (the original's D3). 'anim_record'
   the animation record the animation advance goes on to (the original's A0). */
uint32_t guile::flash_kick_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	const uint16_t strength_x2 = (uint16_t)((int8_t)my.flash_kick_strength * 2u);
	player->vel_x = guile_flash_kick_start_vel_x[(int16_t)strength_x2 / 2];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 96 : 94);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = guile_flash_kick_start_vel_y[(int16_t)strength_x2 / 2];
	player->accel_y = guile_flash_kick_start_accel_y[(int16_t)strength_x2 / 2];
	player->air_state = 1u;
	uint32_t anim_index = my.flash_kick_strength;
	set_low_word(anim_group, 0x4Eu);
	cycles(98);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(26);
	sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
	cycles(10);
	anim::advance(player, anim_group, anim_record);
	return anim_loader;
}

/* The Flash Kick's fall, the player's and the computer's: friction; falling and at the floor, landed (on,
   the landing's sound); still above, the animation advances while the frame byte is zero. 'frame_word' the frame
   word the advance leaves, the floor's gap and the landing's sound id on the way (the original's D1). */
void guile::flash_kick_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles((!above) ? 10 : 8);
	if (above)
	{
		cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
		if ((uint8_t)player->anim_frame != 0u)
		{
			cycles(16);
			return;
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The Flash Kick's end: back to neutral. */
void guile::flash_kick_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_player)
{
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* His win pose's start (guile_win_pose's entry 0, by the state variant; winner is his
   record): on, the knockdown latch and the win pose's flag set. Having won the match (2 rounds) against
   the computer's Akuma (recorded in his opponent_akuma) or M. Bison in the ladder's final fight, on again to
   his final pose with no animation now. Else a random pose (1 where bit (random & 0xF) of 0x1110, or of
   0xEEEF before the match is won, is clear; in the linked game of 0x5555, or 0 with the pose forced) with
   animation group 0x50. 'group_word' the animation group, left in its low word (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, left in its low byte (the original's
   D2). 'p_opponent' the opponent's record (after 2 rounds won), then the animation record set_animation
   leaves (the original's A0). */
void guile::win_pose_start(ram_ptr<struct player> winner, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader, ram_ref<struct player> p_opponent)
{
	uint32_t pose_mask = group_word;    /* (rng's taps, then the pose's mask and the animation group) */

	winner->state_variant += 2u;
	winner->knockdown_latch = 1u;
	win_pose_begun = 1u;
	cycles((winner->rounds_won != 2u) ? 74 : 72);
	if (winner->rounds_won == 2u)
	{
		p_opponent = pointer_to((int16_t)winner->opponent);
		cycles((p_opponent->human_controlled != 0u) ? 34 : 32);
		if (p_opponent->human_controlled == 0u)
		{
			winner->guile.opponent_akuma = p_opponent->char_akuma;
			cycles((p_opponent->char_akuma != 0u) ? 42 : 40);
			bool boss = p_opponent->char_akuma != 0u;
			if (!boss)
			{
				cycles((p_opponent->character != CHAR_DICTATOR) ? 26 : 24);
				boss = p_opponent->character == CHAR_DICTATOR;
			}
			if (boss)
			{
				cycles((ladder_final_fight == 0u) ? 22 : 20);
				if (ladder_final_fight != 0u)
				{
					winner->state_variant += 2u;
					cycles(32);
					return;
				}
			}
		}
	}
	bool zero = false;
	cycles(18);
	const uint32_t random = rng(pose_mask, zero);
	uint32_t pose_bit = random & 0xFu;    /* (then the facing byte the animation loader leaves) */
	uint32_t anim_index = 0u;
	bool test_bit = true;
	set_low_word(pose_mask, 0x5555u);
	cycles((net_link_active == 0u) ? 46 : 44);
	if (net_link_active == 0u)
	{
		set_low_word(pose_mask, 0x1110u);
		cycles((winner->rounds_won == 2u) ? 34 : 32);
		if (winner->rounds_won != 2u)
		{
			set_low_word(pose_mask, 0xEEEFu);
			cycles(8);
		}
	}
	else
	{
		cycles((linked_pose_forced == 0u) ? 22 : 20);
		if (linked_pose_forced != 0u)
		{
			test_bit = false;
			cycles(14);
		}
	}
	if (test_bit)
	{
		const uint32_t bit = shl32(1u, (int)(pose_bit));
		cycles((pose_mask & bit) != 0u ? 16 : 14);
		if ((pose_mask & bit) == 0u)
		{
			anim_index = 1u;
			cycles(4);
		}
	}
	pose_mask = 0x50u;
	cycles(18);
	bool negative = false;
	set_animation(winner, anim_index, pose_mask, pose_bit, p_opponent.address, anim_loader, negative);
	set_low_word(group_word, pose_mask);
	set_low_byte(loader_facing, pose_bit);
}

/* His final pose (guile_win_pose's entry 4): at the scene's cue 2, its step (table
   0x085028): turning to his target (win_pose_turn), walking up to it (win_pose_walk), then the shared hold.
   'frame_word' the step's entry, then the frame word the advance leaves, in its low word (the original's D1). 'anim_record' the animation record the
   animation advance goes on to (the original's A0). 'anim_loader' the animation loader entry, the pose's effect
   object on the way (the original's A4). */
void guile::win_pose_final(uint16_t variant, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((scene_cue == 2u) ? 26 : 24);
	if (scene_cue != 2u)
	{
		cycles(16);
		return;
	}
	const uint16_t step = (uint16_t)((variant & ~0xFFu) | my.final_pose_step);
	uint32_t step_word = winlose_character_pose_c_state_variant_4_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case FINAL_POSE_TURN:
		anim_loader = win_pose_turn(step_word, loader_facing, anim_record);
		break;
	case FINAL_POSE_WALK:
		anim_record = win_pose_walk(step_word, loader_facing, anim_loader);
		break;
	case FINAL_POSE_HOLD:
		guile_win_pose_hold();
		break;
	default:
		invalid_jump(winlose_character_pose_c_state_variant_4_table_ADDRESS + (int16_t)step_word);
	}
	set_low_word(frame_word, step_word);
}

/* His final pose's turn: faces his target (the opponent, or with the opponent Akuma the scene object the
   opponent's record names), walking (walk_velocity_ptr 0x085072), with animation 0. 'frame_word' the animation
   group, then the frame word the advance leaves (the original's D1). 'anim_record' the animation record the
   animation advance goes on to (the original's A0). */
uint32_t guile::win_pose_turn(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	my.final_pose_step += 2u;
	player->facing = FACING_LEFT;
	ram_ptr<struct player> target = pointer_to((int16_t)player->opponent);
	cycles((my.opponent_akuma == 0u) ? 66 : 64);
	if (my.opponent_akuma != 0u)
	{
		target = pointer_to((int16_t)target->guile.opponent_scene_object);
		cycles(12);
	}
	const uint16_t gap = player->pos_x - mem_read16(address_of(target) + 6u);
	cycles((int16_t)gap >= 0 ? 34 : 32);
	if ((int16_t)gap < 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	player->step_index = player->facing;
	player->walk_velocity_ptr = 0x85072u;
	uint32_t anim_index = 0u;
	frame_word &= ~0xFFu;
	cycles(74);
	bool negative = false;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	return anim_loader;
}

/* His final pose's walk: walks (object_motion) until within 0x30 of his target; then the step's end and
   the pose's effects while objects are free (OBJ_PLAYER_EFFECT_25: variant 0xD at the target, its spawn
   parameter set unless the target's byte +2 is 4, which becomes 6 with the target Akuma's scene object;
   variants 0xB and 0xC on him), 6 lower, with animation group 0x58. 'frame_word' the frame word the advance leaves,
   the animation group on the way (the original's D1). 'anim_record' the walk's record, then the animation record the
   advance goes on to (the original's A0). */
uint32_t guile::win_pose_walk(uint32_t &frame_word, uint32_t &loader_facing, ram_ref<struct object> p_object)
{
	uint32_t anim_record = 0;
	ram_ptr<struct object> effect = p_object;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	object_motion(player, ignored, anim_record);
	ram_ptr<struct player> target = pointer_to((int16_t)player->opponent);
	cycles((my.opponent_akuma == 0u) ? 34 : 32);
	if (my.opponent_akuma != 0u)
	{
		target = pointer_to((int16_t)target->guile.opponent_scene_object);
		cycles(12);
	}
	const uint16_t off = (uint16_t)(player->pos_x - mem_read16(address_of(target) + 6u) + 0x30u);
	cycles((off > 0x60u) ? 50 : 52);
	if (off > 0x60u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_object = effect;
		return anim_record;
	}
	my.final_pose_step += 2u;
	do
	{
		bool none_free = false;
		cycles(34);
		ignored = obj8_alloc(ignored_2, effect.address, none_free);
		cycles(none_free ? 10 : 12);
		if (none_free)
			break;
		effect->active = 1u;
		effect->obj_type = OBJ_PLAYER_EFFECT_25;
		effect->variant = 0xDu;
		effect->list_index = 6u;
		effect->pos_x = player->pos_x;
		effect->pos_y = player->pos_y;
		effect->owner = address_of(target);
		effect->facing = player->facing;
		effect->spawn_param = 0u;
		const uint8_t target_byte = mem_read8(address_of(target) + 2u);
		cycles((target_byte == 4u) ? 178 : 176);
		if (target_byte != 4u)
		{
			effect->spawn_param = 1u;
			cycles(16);
		}
		cycles((my.opponent_akuma == 0u) ? 22 : 20);
		if (my.opponent_akuma != 0u)
		{
			mem_write8(address_of(target) + 2u, 6u);
			cycles(16);
		}
		player_effect_25_armed = 0u;
		cycles(34);
		ignored = obj8_alloc(ignored_2, effect.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
			break;
		effect->active = 1u;
		effect->obj_type = OBJ_PLAYER_EFFECT_25;
		effect->variant = 0xBu;
		effect->list_index = 6u;
		effect->pos_x = 0;
		effect->pos_y = 0;
		effect->owner = address_of(player);
		cycles(126);
		ignored = obj8_alloc(ignored_2, effect.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
			break;
		effect->active = 1u;
		effect->obj_type = OBJ_PLAYER_EFFECT_25;
		effect->variant = 0xCu;
		effect->list_index = 6u;
		effect->pos_x = 0;
		effect->pos_y = 0;
		effect->owner = address_of(player);
		cycles(108);
	} while (false);
	player->pos_y -= 6u;
	uint32_t anim_index = 0u;
	set_low_byte(frame_word, 0x58u);
	cycles(46);
	bool negative = false;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, effect.address, negative);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = effect;
	return anim_record;
}

/* The Sonic Boom's recovery time by his strength (the computer's: half its animation select), from the
   table guile_recovery_pick_data into the high byte of speed_select_timer. Hands back the table's
   address (A0). */
uint32_t guile::recovery_pick(void)
{
	uint16_t strength = my.sonic_boom_strength;
	cycles((player->human_controlled != 0u) ? 38 : 36);
	if (player->human_controlled == 0u)
	{
		strength = player->action_anim_sel >> 1;
		cycles(20);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((guile_recovery_pick_data[strength] & 0xFFu) << 8u);
	cycles(46);
	return guile_recovery_pick_data_ADDRESS;
}

/* The computer's play of him (0x0AB79A): during the hit freeze counts it down (marking a landed hit while
   it lasts); otherwise runs its special move by the action phase (with cpu_move_mode set; table
   0x0AC13E), or its normal by the action mode (table 0x0AB7C2). 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). */
void guile::cpu_dispatch(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t freeze = p_player->hitfreeze_counter;
	cycles((freeze == 0u) ? 22 : 20);
	if (freeze != 0u)
	{
		p_player->hitfreeze_counter = freeze - 1u;
		cycles((freeze == 1u) ? 26 : 24);
		if (freeze != 1u)
		{
			p_player->guile.cpu_hit_landed = 1u;
			cycles(16);
		}
		cycles(16);
		return;
	}
	const uint8_t move_mode = p_player->cpu_move_mode;
	cycles((move_mode != 0u) ? 22 : 24);
	if (move_mode != 0u)
	{
		const uint16_t move = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
		set_low_word(frame_word, guile_cpu_dispatch_table_2[(int16_t)move / 2]);
		cycles(40);
		switch (move)
		{
		case CPU_DOUBLE_SOMERSAULT:
			guile_cpu_double_somersault(move, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		case CPU_SONIC_BOOM:
			cpu_sonic_boom(move, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		case CPU_FLASH_KICK:
			cpu_flash_kick(move, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(guile_cpu_dispatch_table_2_ADDRESS + (int16_t)frame_word);
		}
		return;
	}
	const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, guile_cpu_dispatch_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch (action_mode)
	{
	case ACTION_STAND:
		cpu_stand_normal(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		cpu_crouch_normal(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		cpu_jump(action_mode, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing normal by its action phase (table 0x0AB7D4): the punch's or the kick's. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void guile::cpu_stand_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, guile_cpu_stand_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_punch(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_kick(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_stand_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch by its substate (table 0x0AB7E4): its start, its run. 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the
   facing set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the
   sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit
   helpers (the original's D4). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void guile::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_punch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		guile(p_player).cpu_punch_start(substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		return;
	case CPU_NORMAL_RUN:
		cpu_punch_run(substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing punch's start: on, its step and sound by its strength (table 0x0AB808), its
   animation (group 0x40, by the action step), which advances. A4 is left at set_animation's A4. 'index_word' the
   word whose high byte the strength index keeps (the original's D0). 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation record the
   animation advance goes on to (the original's A0). 'anim_loader' the sound request's kept value, then the animation
   loader entry set_animation leaves (the original's A4). */
void guile::cpu_punch_start(uint16_t index_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	player->substate += 2u;
	const uint16_t strength = (uint16_t)((index_word & ~0xFFu) | player->action_anim_sel);
	set_low_word(frame_word, guile_cpu_punch_start_table[(int16_t)strength / 2]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		action_step_zero_sound_0(kept_pointer, player, frame_word, loader_facing, third);
		break;
	case MEDIUM:
		cpu_punch_medium(anim_record, kept_pointer, frame_word, loader_facing, third, throw_reach);
		break;
	case HEAVY:
		cpu_punch_heavy(anim_record, kept_pointer, frame_word, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(guile_cpu_punch_start_table_ADDRESS + (int16_t)frame_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x40u);
	cycles(38);
	uint32_t new_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	anim_loader = new_loader;
}

/* The computer's standing medium punch: trying a throw (throw_try), the throw's try (throw_attempt_grounded,
   kind 0); caught, the medium throw, facing away from where it faced at the try (facing_saved). Else the
   far (step 3) or near (step 2, the gap below 0x28) medium punch, sound 1. */
void guile::cpu_punch_medium(uint32_t saved_pointer, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		bool zero = false;
		uint32_t throw_move = 0u;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->facing = player->facing_saved;
			player->facing ^= 1u;
			player->action_step = MEDIUM_THROW;
			cycles(72);
			return;
		}
	}
	far_or_near_step(3u, 2u, 0x28u, 1u, 18, sound_id, sound_pan, third, kept_pointer);
}

/* The computer's standing heavy punch: not trying a throw, the far (step 8, the gap 0x2D or more as signed)
   or near (step 4) heavy punch, sound 2. Trying one, the throw's try (kind 1); caught, the heavy throw
   facing where it faced at the try, with the throw's sound (0x1490073); missed, step 5 with sound 2. 'kept_pointer'
   the value the sound request keeps (the original's A4). 'sound_id' the sound request's id, as the sound request
   leaves it (the original's D1). */
void guile::cpu_punch_heavy(uint32_t saved_pointer, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		player->action_step = 4u;
		cycles((int16_t)player->x_gap < 0x2D ? 42 : 40);
		if ((int16_t)player->x_gap >= 0x2D)
		{
			player->action_step = 8u;
			cycles(16);
		}
		cycles(18);
		sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	bool zero = false;
	uint32_t throw_move = 1u;
	cycles(22);
	throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->facing = player->facing_saved;
		player->action_step = HEAVY_THROW;
		sound_id = 0x1490073u;
		cycles(58);
		sound_req_player_saved(player, sound_id, sound_pan, third, kept_pointer);
		return;
	}
	player->action_step = 5u;
	cycles(26);
	cycles(18);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The computer's standing punch's run by its action step (table 0x0AB8B0): the light ones chain, the
   medium and heavy ones are plain, and the two throws. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'push_scratch' the push helpers' scratch word, the sound request's
   third on the way (the original's D3). 'overlap_flag' the push overlap flag the computer's helpers leave (the
   original's D4). 'anim_record' the animation record the animation advance goes on to (the original's A0). */
void guile::cpu_punch_run(uint16_t substate, uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)((uint16_t)((substate & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 2 * 0:
	case 2 * 1:
		cpu_normal_animate(cpu_neutral_stand, cpu_punch, frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 5:
	case 2 * 8:
		cpu_stand_recover(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * MEDIUM_THROW:
		cpu_medium_throw(step_x2, frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * HEAVY_THROW:
		cpu_heavy_throw(step_x2, frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A chainable normal's run, the computer's (its standing punch's and kick's, its crouching kick's): its
   animation out, its attack flags cleared and back to its neutral (neutral); else it animates, unless this
   frame allows the chain (the frame byte nonzero), the projectile gate lets it (ai_projectile_gate) and
   the stand's checks pass (cpu_stand_checks): then the normal starts again (restart, from substate 0); the
   checks failing, the neutral handler of its pose (cpu_neutral_pose_dispatch). 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound request's pan on the way (the original's D2). 'push_scratch' the push helpers'
   scratch word, the sound request's third on the way (the original's D3). 'overlap_flag' the push overlap flag the
   computer's helpers leave (the original's D4). 'anim_record' the animation record the animation advance goes on to
   (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value
   on the way (the original's A4). */
void guile::cpu_normal_animate(cpu_neutral neutral, cpu_restart restart, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		neutral(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	bool zero = false;
	cycles(20);
	player_methods(p_player).ai_projectile_gate(frame_word, loader_facing, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	uint32_t checked = 0;    /* (cpu_stand_checks's D0, the restart's) */
	cycles(20);
	player_methods(p_player).cpu_stand_checks(checked, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_player->substate = CPU_NORMAL_START;
		cycles(26);
		restart((uint16_t)checked, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(12);
	cpu_neutral_pose_dispatch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* A computer's plain standing normal's run: while the frame's high byte is positive its animation
   advances; then its attack flags cleared and back to its standing neutral. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'push_amount' the push amount handed
   to the neutral, cleared at the end (the original's D2). 'anim_record' the animation record the animation advance
   goes on to (the original's A0). */
void guile::cpu_stand_recover(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t frame_high = (uint8_t)(p_player->anim_frame >> 8u);
	cycles((int8_t)frame_high >= 0 ? 22 : 20);
	if ((int8_t)frame_high >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	push_amount = 0u;
	cpu_neutral_stand(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's medium throw by its state variant (table 0x0AB90E): its hit (medium_throw_hit), its end.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'anim_record' the animation record the animation advance goes on to (the original's A0). */
void guile::cpu_medium_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &push_amount, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((step_x2 & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, guile_cpu_medium_throw_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case CPU_THROW_HIT:
		guile(p_player).medium_throw_hit(true, frame_word, push_amount, third, damage, anim_record, anim_loader);
		return;
	case CPU_THROW_END:
		cpu_medium_throw_end(frame_word, push_amount, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_medium_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's medium throw's end: its animation out, the state variant cleared, turned round (the facing
   latch too), its attack flags cleared and back to its standing neutral; else it animates. 'frame_word' the frame
   word the animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation
   record the animation advance goes on to (the original's A0). */
void guile::cpu_medium_throw_end(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->state_variant = 0u;
		p_player->facing ^= 1u;
		p_player->facing_latch = p_player->facing;
		cycles(66);
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_stand(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	}
	else
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
	}
}

/* The computer's heavy throw by its state variant (table 0x0AB96C): its slam (heavy_throw_slam), its end.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'anim_record' the animation record the animation advance goes on to (the original's A0). 'anim_loader' the
   animation loader entry, the opponent the slam leaves on the way (the original's A4). */
void guile::cpu_heavy_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((step_x2 & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, guile_cpu_heavy_throw_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case CPU_THROW_HIT:
		heavy_throw_slam(true, p_player, frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_THROW_END:
		cpu_heavy_throw_end(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_heavy_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's heavy throw's end: its animation out, the state variant cleared, the facing latch set, its
   attack flags cleared and back to its standing neutral; else it animates. 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation record the
   animation advance goes on to (the original's A0). */
void guile::cpu_heavy_throw_end(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->state_variant = 0u;
		p_player->facing_latch = p_player->facing;
		cycles(46);
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_stand(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	}
	else
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
	}
}

/* The computer's standing kick by its substate (table 0x0AB9E0): its start, its run. 'frame_word' the frame word the
   animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the facing
   set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the sound
   request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers
   (the original's D4). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void guile::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		guile(p_player).cpu_kick_start(substate, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_NORMAL_RUN:
		cpu_kick_run(substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing kick's start: on, its step and sound by its strength (table 0x0ABA04), its
   animation (group 0x42, by the action step), which advances. A4 is left at set_animation's A4. 'index_word' the
   word whose high byte the strength index keeps (the original's D0). 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'sound_third' the sound request's third
   longword (the original's D3). 'anim_record' the animation record the animation advance goes on to (the original's
   A0). 'anim_loader' the sound request's kept value, then the animation loader entry set_animation leaves (the
   original's A4). */
void guile::cpu_kick_start(uint16_t index_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	player->substate += 2u;
	const uint16_t strength = (uint16_t)((index_word & ~0xFFu) | player->action_anim_sel);
	set_low_word(frame_word, guile_cpu_kick_start_table[(int16_t)strength / 2]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		cpu_kick_light(kept_pointer, frame_word, loader_facing, sound_third);
		break;
	case MEDIUM:
		cpu_kick_medium(kept_pointer, frame_word, loader_facing, sound_third);
		break;
	case HEAVY:
		cpu_kick_heavy(kept_pointer, frame_word, loader_facing, sound_third);
		break;
	default:
		invalid_jump(guile_cpu_kick_start_table_ADDRESS + (int16_t)frame_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, 0x42u);
	cycles(38);
	uint32_t new_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	anim_loader = new_loader;
}

/* The computer's standing light kick: trying a throw (throw_try), the hop instead (vel 0x400 and 0x600,
   across negated facing left, accel_y 0x80, airborne; the hop's stage, which the computer keeps in the
   Double Somersault Kick's command step, cleared); else step 0. Sound 0. 'kept_pointer' the value the sound request
   keeps (the original's A4). 'sound_id' the sound request's id, as the sound request leaves it (the original's D1).
   'sound_pan' the sound request's pan, as the sound request leaves it (the original's D2). 'third' the sound
   request's third longword (the original's D3). */
void guile::cpu_kick_light(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		player->action_step = 0u;
		cycles(16);
	}
	else
	{
		player->vel_x = 0x400;
		player->vel_y = 0x600;
		player->accel_x = 0;
		player->accel_y = 0x80;
		cycles((player->facing != 0u) ? 86 : 84);
		if (player->facing == 0u)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
		my.double_somersault_motion_step = 0u;
		player->air_state = 1u;
		player->action_step = KICK_HOP;
		cycles(66);
	}
	cycles(18);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* The computer's standing medium kick: without an attack setup (ai_attack_setup) the far (step 2) or near
   (step 1, the gap below 0x26) medium kick; with setup 1 the forward slide, with another the back one.
   Sound 1. 'kept_pointer' the value the sound request keeps (the original's A4). 'sound_id' the sound request's id,
   as the sound request leaves it (the original's D1). 'sound_pan' the sound request's pan, as the sound request
   leaves it (the original's D2). 'third' the sound request's third longword (the original's D3). */
void guile::cpu_kick_medium(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	const uint8_t setup = player->ai_attack_setup;
	cycles((setup == 0u) ? 22 : 20);
	if (setup == 0u)
		far_or_near_step(2u, 1u, 0x26u, 1u, 18, sound_id, sound_pan, third, kept_pointer);
	else
	{
		player->action_step = SLIDE_FORWARD;
		cycles((setup == 1u) ? 30 : 28);
		if (setup != 1u)
		{
			player->action_step = SLIDE_BACK;
			cycles(26);
		}
		cycles(18);
		sound_req_variant(1u, player, sound_id, sound_pan, third, kept_pointer);
	}
}

/* The computer's standing heavy kick: trying a throw (throw_try) with the gap below 0x47, step 6; else the
   far one (the leap) or the near one (step 7, the gap below 0x48). Sound 2. 'kept_pointer' the value the sound
   request keeps (the original's A4). 'sound_id' the sound request's id, as the sound request leaves it (the
   original's D1). 'sound_pan' the sound request's pan, as the sound request leaves it (the original's D2). 'third'
   the sound request's third longword (the original's D3). */
void guile::cpu_kick_heavy(uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		cycles((player->x_gap >= 0x47u) ? 26 : 24);
		if (player->x_gap < 0x47u)
		{
			player->action_step = 6u;
			cycles(34);
			sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
			return;
		}
	}
	far_or_near_step(KICK_LEAP, 7u, 0x48u, 2u, 18, sound_id, sound_pan, third, kept_pointer);
}

/* The computer's standing kick's run by its action step (table 0x0ABAD0): the slides, the leap, the hop,
   the light one chains, the others are plain. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'overlap_flag' the push overlap flag the computer's helpers leave (the
   original's D4). */
void guile::cpu_kick_run(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)((uint16_t)((substate & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_cpu_kick_run_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 2 * SLIDE_FORWARD:
	case 2 * SLIDE_BACK:
		cpu_slide(step_x2, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * KICK_LEAP:
		cpu_leap(step_x2, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * KICK_HOP:
		cpu_hop(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * 0:
		cpu_normal_animate(cpu_neutral_stand, cpu_kick, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
	case 2 * 3:
	case 2 * 4:
	case 2 * 6:
	case 2 * 7:
		cpu_stand_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_kick_run_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's slide by its state variant (table 0x0ABAF2): its start (slide_start), its slide, its end.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void guile::cpu_slide(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &push_overlap, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((step_x2 & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, guile_cpu_leap_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case SLIDE_START:
		anim_loader = guile(p_player).slide_start(true, frame_word, loader_facing, anim_record);
		return;
	case SLIDE_MOVE:
		guile(p_player).cpu_slide_move(frame_word, anim_record);
		return;
	case SLIDE_END:
		cpu_advance_or_pick(frame_word, loader_facing, push_scratch, push_overlap, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_leap_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's slide: friction while the frame byte is zero, else on to its end; its animation
   advances. 'frame_word' the frame word of the record the advance left (the original's D1). 'anim_record' the
   animation record the advance went on to (the original's A0). */
void guile::cpu_slide_move(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(18);
		apply_friction(player);
	}
	else
	{
		player->state_variant += 2u;
		cycles(26);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The end of the computer's slide and leap: its animation, or with it out the computer's neutral pick
   (anim::high_byte_advance_or_cpu_pick_cpu_neutral_pick). (The original has it twice.) 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte
   handed to the neutral pick, cleared at the end (the original's D2). */
void guile::cpu_advance_or_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &push_overlap, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	anim::high_byte_advance_or_cpu_pick_cpu_neutral_pick(frame_word, loader_facing, push_scratch, push_overlap, anim_record, anim_loader, p_player);
}

/* The computer's leap by its state variant (table 0x0ABB7A): its start (leap_start), its landing, its end.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void guile::cpu_leap(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &push_overlap, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t variant = (uint16_t)((step_x2 & ~0xFFu) | p_player->state_variant);
	set_low_word(frame_word, guile_cpu_slide_table[(int16_t)variant / 2]);
	cycles(40);
	switch (variant)
	{
	case LEAP_START:
		anim_loader = guile(p_player).leap_start(true, frame_word, loader_facing, anim_record);
		return;
	case LEAP_LAND:
		guile(p_player).cpu_leap_land(frame_word, anim_record);
		return;
	case LEAP_END:
		cpu_advance_or_pick(frame_word, loader_facing, push_scratch, push_overlap, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_slide_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's leap in the air: friction; falling and at the floor, landed (on to its end, one frame
   left of its animation, which advances). 'frame_word' the floor's gap, then the advance's frame word (the
   original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void guile::cpu_leap_land(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		uint32_t ignored = 0;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
		cycles(above ? 10 : 8);
		if (!above)
		{
			player->state_variant += 2u;
			player->air_state = 0u;
			player->anim_frames_left = 1u;
			cycles(58);
			anim::advance(player, frame_word, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The computer's hop (its stage in the Double Somersault Kick's command step): in the air friction, and
   falling at the floor landed: the stage on, the attack flags cleared, the landing's sound, 7 frames in the
   high byte of speed_select_timer, the landing's animation (group 0xA reset); else its animation advances.
   Landed, it counts that time down, and at its end its attack flags cleared and back to its standing
   neutral. 'frame_word' the frame word the advance leaves, the floor's gap, the sound id and the landing group on
   the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound request's pan
   on the way (the original's D2). 'push_scratch' the push helpers' scratch word, the sound request's third on the
   way (the original's D3). 'anim_record' the animation record the animation advance goes on to (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void guile::cpu_hop(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->guile.double_somersault_motion_step == 0u) ? 22 : 20);
	if (p_player->guile.double_somersault_motion_step != 0u)
	{
		const uint8_t timer = (uint8_t)(p_player->speed_select_timer >> 8u);
		p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | (((timer - 1u) & 0xFFu) << 8u);
		cycles((timer == 1u) ? 26 : 28);
		if (timer == 1u)
		{
			p_player->ai_attack_active = 0u;
			p_player->ai_projectile_request = 0u;
			cycles(44);
			cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		}
		else
			cycles(16);
		return;
	}
	cycles(18);
	apply_friction(p_player);
	cycles((int16_t)p_player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)p_player->vel_y < 0)
	{
		bool above = false;
		uint32_t anim_index = 0;    /* (floor_clamp's D0: the landing animation's index) */
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(p_player, anim_index, frame_word, above); }
		cycles(above ? 10 : 8);
		if (!above)
		{
			p_player->guile.double_somersault_motion_step += 2u;
			p_player->air_state = 0u;
			p_player->attack_flag = 0u;
			p_player->cpu_attack_flag = 0u;
			cycles(82);
			sound_req_pair(p_player, frame_word, loader_facing, push_scratch, anim_loader);
			p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | 0x700u;
			set_low_word(frame_word, 0xAu);
			cycles(34);
			anim_loader = set_animation_reset(anim_index, p_player, frame_word, loader_facing, anim_record);
			return;
		}
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The computer's crouching normal by its action phase (table 0x0ABC84): the punch's or the kick's. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void guile::cpu_crouch_normal(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, guile_cpu_crouch_normal_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_crouch_punch(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_crouch_kick(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_crouch_normal_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching punch by its substate (table 0x0ABC94): its start, its run. 'frame_word' the frame word
   the animation advance leaves (the dispatch table's entry on the way) (the original's D1). 'loader_facing' the
   facing set_animation's loader leaves, the sound request's pan on the way (the original's D2). 'sound_third' the
   sound request's third longword (the original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit
   helpers (the original's D4). 'anim_record' the animation record the animation advance leaves (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void guile::cpu_crouch_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_crouch_punch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		guile(p_player).cpu_crouch_start(false, substate, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case CPU_NORMAL_RUN:
		cpu_crouch_punch_run(substate, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching punch's or kick's start: on, its step and sound by its strength (tables 0x0ABCB8
   and 0x0ABD68), its animation (group 0x44, the kick's 0x46, by the action step), which advances. A4 is
   left at set_animation's A4. 'index_word' the word whose high byte the strength index keeps (the original's D0).
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'sound_third' the sound request's third longword (the original's D3). 'anim_record' the animation record the
   animation advance goes on to (the original's A0). 'anim_loader' the sound request's kept value, then the animation
   loader entry set_animation leaves (the original's A4). */
void guile::cpu_crouch_start(bool kick, uint16_t index_word, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	player->substate += 2u;
	const uint16_t strength = (uint16_t)((index_word & ~0xFFu) | player->action_anim_sel);
	set_low_word(frame_word, (kick ? guile_cpu_crouch_kick_start_table : guile_cpu_crouch_start_table)[(int16_t)strength / 2]);
	cycles(64);
	switch (strength)
	{
	case LIGHT:
		action_step_zero_sound_0(kept_pointer, player, frame_word, loader_facing, sound_third);    /* (the original has its own copies) */
		break;
	case MEDIUM:
		cpu_crouch_step_sound(1u, kept_pointer, frame_word, loader_facing, sound_third);
		break;
	case HEAVY:
		cpu_crouch_step_sound(2u, kept_pointer, frame_word, loader_facing, sound_third);
		break;
	default:
		invalid_jump((kick ? guile_cpu_crouch_kick_start_table_ADDRESS : guile_cpu_crouch_start_table_ADDRESS) + (int16_t)frame_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(frame_word, kick ? 0x46u : 0x44u);
	cycles(38);
	uint32_t new_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	anim_loader = new_loader;
}

/* A computer's crouching medium or heavy normal: its action step, with the sound of the same number. (The
   original has these as copies of boxer_cpu_crouch_start_medium and _heavy, four.) 'kept_pointer' the value the
   sound request keeps (the original's A4). 'sound_id' the sound request's id, as the sound request leaves it (the
   original's D1). 'sound_pan' the sound request's pan, as the sound request leaves it (the original's D2). 'third'
   the sound request's third longword (the original's D3). */
void guile::cpu_crouch_step_sound(uint8_t step, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	player->action_step = step;
	cycles(34);
	sound_req_variant(step, player, sound_id, sound_pan, third, kept_pointer);
}

/* The computer's crouching punch's run by its action step (table 0x0ABCF6): the light one, the others. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the
   animation record the animation advance goes on to (the original's A0). */
void guile::cpu_crouch_punch_run(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((substate & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_normal_crouch_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 2 * 0:
		cpu_crouch_light_punch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
		cpu_crouch_punch_end(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_normal_crouch_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching light punch's run: its animation out, its attack flags cleared and back to its
   crouching neutral; else it animates, unless this frame allows the chain (the frame byte nonzero), the
   projectile gate lets it and the stand's checks pass: then only the substate cleared (the start again next
   frame); the checks failing, the neutral handler of its pose. 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation record the animation
   advance goes on to (the original's A0). */
void guile::cpu_crouch_light_punch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cycles(10);
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	bool zero = false;
	cycles(20);
	player_methods(p_player).ai_projectile_gate(frame_word, loader_facing, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	uint32_t ignored = 0;
	cycles(20);
	player_methods(p_player).cpu_stand_checks(ignored, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	p_player->substate = CPU_NORMAL_START;
	cycles(16);
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* The computer's crouching medium and heavy punch's end: its animation, or with it out its attack flags
   cleared and back to its crouching neutral. (A copy of dictator::cpu_nightmare_recover, at its own
   addresses.) 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte handed to the neutral, cleared at the end (the original's D2).
   'anim_record' the animation record the animation advance goes on to (the original's A0). 'anim_loader' the
   animation loader entry handed to the neutral, cleared at the end (the original's A4). */
void guile::cpu_crouch_punch_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	loader_facing = 0u;
	anim_loader = 0u;
	cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's crouching kick by its substate (table 0x0ABD44): its start, its run. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation
   record the animation advance goes on to (the original's A0). */
void guile::cpu_crouch_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_crouch_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		guile(p_player).cpu_crouch_start(true, substate, frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case CPU_NORMAL_RUN:
		cpu_crouch_kick_run(substate, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching kick's run by its action step (table 0x0ABDA6): the light one chains (into the
   crouching punch's states: so the original has it), the others with their sounds. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation record
   the animation advance goes on to (the original's A0). */
void guile::cpu_crouch_kick_run(uint16_t substate, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((substate & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, guile_normal_crouch_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch (step_x2)
	{
	case 2 * 0:
		cpu_normal_animate(cpu_neutral_crouch, cpu_crouch_punch, frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case 2 * 1:
	case 2 * 2:
		cpu_crouch_kick_end(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_normal_crouch_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouching medium and heavy kick's run: sound 1 at a frame byte of 1, sound 2 at one of 2
   to 0x80; then its animation, or with it out its attack flags cleared and back to its crouching neutral.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'anim_record' the animation record the animation advance goes on to (the original's A0). */
void guile::cpu_crouch_kick_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t cue = (uint8_t)p_player->anim_frame - 1u;
	const bool first = cue == 0u;
	cycles((int8_t)cue < 0 ? 26 : 24);
	if ((int8_t)cue >= 0)
	{
		cycles(first ? 10 : 8);
		if (first)
		{
			cycles(26);
			sound_req_variant(1u, p_player, frame_word, loader_facing, push_scratch, anim_loader);
		}
		else
		{
			cycles(26);
			sound_req_variant(2u, p_player, frame_word, loader_facing, push_scratch, anim_loader);
			cycles(10);
		}
	}
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
	}
	else
	{
		cycles(10);
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	}
}

/* The computer's jumping move by its action phase (table 0x0ABF94): its air throws, the punch's or the
   kick's. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'loader_facing' the facing byte the animation loader leaves, the sound request's pan on the way (the
   original's D2). 'sound_third' the sound request's third longword (the original's D3). */
void guile::cpu_jump(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, guile_cpu_jump_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		cpu_air_punch_throw(action_phase, frame_word, loader_facing, sound_third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		cpu_air_kick_throw(action_phase, frame_word, loader_facing, sound_third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_jump_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's punch air throw by its substate (table 0x0ABFA4): its start, its hold, the fall after the
   throw, the landing with the opponent still held. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   sound request's pan on the way (the original's D2). 'third' the sound request's third longword (the original's
   D3). 'overlap_flag' the overlap flag the neutral takes, the hit's damage on the way (the original's D4). */
void guile::cpu_air_punch_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_air_punch_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_THROW_START:
		guile(p_player).cpu_air_punch_throw_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_THROW_HOLD:
		guile(p_player).cpu_air_punch_throw_hold(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case AIR_THROW_FALL:
		cpu_air_punch_throw_fall(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case AIR_THROW_LANDED:
		cpu_air_punch_throw_landed(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_air_punch_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's punch air throw's start: hit freeze 0xC, facing where it faced at the try (the latch too),
   its animation (group 0x52, by the action step), the throw's sound (0x1480072); friction, and falling at
   the floor landed (on to its landing, the landing's sound, animation group 0x54 reset). 'sound_id' the throw's
   sound id, then the floor's gap and the landing group (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound request's pan on the way (the original's D2). 'anim_loader' the animation
   loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void guile::cpu_air_punch_throw_start(uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	player->facing = player->facing_saved;
	player->facing_latch = player->facing;
	uint32_t anim_index = player->action_step, anim_group = 0x52u;
	bool negative = false;
	cycles(110);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	sound_id = 0x1480072u;
	cycles(30);
	sound_req_player_saved(player, sound_id, loader_facing, third, anim_loader);
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		uint32_t landing_index = 0;    /* (floor_clamp's D0) */
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, landing_index, sound_id, above); }
		cycles((!above) ? 10 : 12);
		if (!above)
		{
			player->substate = AIR_THROW_LANDED;
			player->air_state = 0u;
			cycles(50);
			sound_req_pair(player, sound_id, loader_facing, third, anim_loader);
			set_low_word(sound_id, 0x54u);
			cycles(18);
			anim_loader = set_animation_reset(landing_index, player, sound_id, loader_facing, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The computer's punch air throw's hold: its animation advances, and at its end the throw (on to the fall;
   hit_apply: reaction 8, its facing, 0xF); friction, and falling at the floor landed (on to its landing,
   the landing's sound, animation group 0x54 reset). 'frame_word' the frame word the advance leaves, the side hit
   from, the floor's gap and the landing group on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the hit's class and the sound's pan on the way (the original's D2). 'anim_record' the
   animation record the animation advance goes on to (the original's A0). 'anim_loader' the animation loader entry,
   the hit effect object hit_apply leaves on the way (the original's A4). */
void guile::cpu_air_punch_throw_hold(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		player->substate += 2u;
		set_low_byte(frame_word, player->facing);
		set_low_byte(loader_facing, 0xFu);
		cycles(58);
		hit_apply(8u, frame_word, loader_facing, damage, anim_record, anim_loader);
	}
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		bool above = false;
		uint32_t landing_index = 0;    /* (floor_clamp's D0) */
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, landing_index, frame_word, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			player->substate = AIR_THROW_LANDED;
			player->air_state = 0u;
			cycles(50);
			sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
			set_low_word(frame_word, 0x54u);
			cycles(18);
			anim_loader = set_animation_reset(landing_index, player, frame_word, loader_facing, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The fall after the computer's punch air throw: falling at the floor, its defense flag and attack flags
   cleared and back to its plain jump's neutral; else friction. 'frame_word' the floor's gap, then what the neutral
   leaves (the original's D1). 'loader_facing' the facing byte handed to the neutral, cleared on landing (the
   original's D2). 'anim_record' the animation record handed to the neutral, cleared on landing (the original's A0). */
void guile::cpu_air_punch_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)p_player->vel_y < 0)
	{
		bool above = false;
		uint32_t ignored = 0;
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(p_player, ignored, frame_word, above); }
		cycles((!above) ? 10 : 8);
		if (!above)
		{
			p_player->ai_defense_flag = 0u;
			cycles(26);
			p_player->ai_attack_active = 0u;
			p_player->ai_projectile_request = 0u;
			cycles(44);
			loader_facing = 0u;
			anim_record = 0u;
			cpu_neutral_jump_plain(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	apply_friction(p_player);
}

/* The computer's punch air throw landed with the opponent held: its animation advances, and at its end the
   opponent let go (hit_apply: reaction 0, its facing, 0x20), its defense, special and attack flags cleared
   and back to its standing neutral. 'frame_word' the frame word the advance leaves, the side hit from on the way
   (the original's D1). 'loader_facing' the facing byte handed to the neutral, the hit's class on the way (the
   original's D2). 'overlap_flag' the overlap flag the neutral takes, the hit's damage on the way (the original's
   D4). 'anim_record' the animation record the animation advance goes on to (the original's A0). 'anim_loader' the
   animation loader entry, the hit effect object hit_apply leaves on the way (the original's A4). */
void guile::cpu_air_punch_throw_landed(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	set_low_byte(frame_word, p_player->facing);
	set_low_byte(loader_facing, 0x20u);
	cycles(42);
	player_methods(p_player).hit_apply(0u, frame_word, loader_facing, overlap_flag, anim_record, anim_loader);
	p_player->ai_defense_flag = 0u;
	p_player->cpu_special_active = 0u;
	cycles(42);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's kick air throw by its substate (table 0x0AC07A): its start, the fall, the slam
   (air_kick_throw_slam), its end. 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound request's pan
   on the way (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_loader' the
   animation loader entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void guile::cpu_air_kick_throw(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_air_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case AIR_SLAM_START:
		anim_loader = guile(p_player).cpu_air_kick_throw_start(frame_word, loader_facing, anim_record);
		return;
	case AIR_SLAM_FALL:
		guile(p_player).cpu_air_kick_throw_fall(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case AIR_SLAM_HIT:
		air_kick_throw_slam(p_player, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case AIR_SLAM_END:
		cpu_air_kick_throw_end(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_air_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's kick air throw's start: hit freeze 0xC, no speed across and none upward, its animation
   (group 0x52, by the action step), friction. 'group_out' the animation group started, left in its low word (the
   original's D1). */
uint32_t guile::cpu_air_kick_throw_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	player->hitfreeze_counter = 0xCu;
	uint32_t anim_index = player->action_step, anim_group = 0x52u;
	cycles((int16_t)player->vel_y < 0 ? 74 : 72);
	if ((int16_t)player->vel_y >= 0)
	{
		player->vel_y = 0;
		cycles(16);
	}
	player->vel_x = 0;
	cycles(34);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	apply_friction(player);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The computer's kick air throw's fall: its animation advances, friction; at the floor, on to the slam,
   the landing's sound, its animation (group 0x56 reset) and the slam's sound (0x1490073). 'frame_word' the frame
   word the advance leaves, the floor's gap and the slam's sound id on the way (the original's D1). 'loader_facing'
   the facing byte the animation loader leaves, the sound request's pan on the way (the original's D2). 'anim_record'
   the animation record the animation advance goes on to (the original's A0). 'anim_loader' the animation loader
   entry set_animation leaves, the sound request's kept value on the way (the original's A4). */
void guile::cpu_air_kick_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	apply_friction(player);
	bool above = false;
	uint32_t landing_index = 0;    /* (floor_clamp's D0) */
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, landing_index, frame_word, above); }
	cycles(above ? 10 : 8);
	if (above)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	uint32_t ignored = 0, ignored_2 = 0;
	sound_req_pair(player, ignored, loader_facing, third, ignored_2);
	uint32_t anim_group = 0x56u;
	cycles(26);
	anim_loader = set_animation_reset(landing_index, player, anim_group, loader_facing, anim_record);
	frame_word = 0x1490073u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* The computer's kick air throw's end: its animation advances, and with it out its defense, special and
   attack flags cleared and back to its standing neutral. 'frame_word' the frame word the animation advance leaves,
   the dispatch entry on the way (the original's D1). 'anim_record' the animation record the animation advance goes
   on to (the original's A0). */
void guile::cpu_air_kick_throw_end(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(16);
		return;
	}
	p_player->ai_defense_flag = 0u;
	p_player->cpu_special_active = 0u;
	cycles(42);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The Double Somersault Kick's start (the computer's, guile_cpu_double_somersault, and the player's): on, the hit
   freezes he deals and takes (8, 0xA), vel 0x300 and 0x500, accel_y 0x80 (across negated facing left), the
   action lock, the super's effect, its animation (group 0x4E, 3). 'anim_group' the super effect's scratch, then the
   animation group (the original's D1). 'loader_facing' the super effect's pan, then the facing byte the animation
   loader leaves (the original's D2). */
void guile::somersault_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->hitfreeze_self = 8u;
	player->hitfreeze_target = 0xAu;
	player->vel_x = 0x300;
	player->vel_y = 0x500;
	player->accel_x = 0;
	player->accel_y = 0x80;
	cycles((player->facing != FACING_LEFT) ? 134 : 132);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->action_lock = 1u;
	cycles(36);
	uint32_t ignored = 0;
	super_effect_start(player, anim_group, loader_facing, third, ignored);
	uint32_t anim_index = 3u;
	set_low_word(anim_group, 0x4Eu);
	cycles(26);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Double Somersault Kick's freeze: while the hold gate is set nothing; then on, the action lock off, the
   sprite trails, sound 2, and its animation advances. 'sound_pan' the sound request's pan (the original's D2).
   'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the sound request keeps
   (the original's A4). */
void guile::somersault_freeze(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate != 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	player->action_lock = 0u;
	player->sprite_trails = 1u;
	cycles(74);
	sound_req_variant(2u, player, frame_slot, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Double Somersault Kick's rise (the computer's): rising_move_lift_off. (The original has its own
   copy.) */
void guile::cpu_somersault_rise(uint32_t &frame_slot, uint32_t &anim_record)
{
	rising_move_lift_off(player, frame_slot, anim_record);
}

/* The Double Somersault Kick's landings: friction; falling and at the floor, landed (on, the landing's
   sound, one frame left of its animation, which advances); still above, the animation advances while the
   frame byte is zero. 'frame_word' the frame word the advance leaves, the floor's gap and the landing's sound id on
   the way (the original's D1). */
void guile::somersault_land(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	apply_friction(player);
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	bool above = false;
	uint32_t ignored = 0;
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, above); }
	cycles((!above) ? 10 : 8);
	if (!above)
	{
		player->substate += 2u;
		player->air_state = 0u;
		cycles(50);
		sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
		player->anim_frames_left = 1u;
		cycles(16);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles(16);
}

/* The Double Somersault Kick's second takeoff: at the frame byte zero, on, airborne at vel 0x180 and 0x800,
   accel_y 0x60 (across negated facing left), sound 2; its animation advances. 'sound_pan' the sound request's pan
   (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the value the
   sound request keeps (the original's A4). */
void guile::somersault_takeoff(uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 1u;
	player->vel_x = 0x180;
	player->vel_y = 0x800;
	player->accel_x = 0;
	player->accel_y = 0x60;
	cycles((player->facing != FACING_LEFT) ? 118 : 116);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(26);
	sound_req_variant(2u, player, frame_slot, sound_pan, third, kept_pointer);
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Double Somersault Kick's second landing: the first's (somersault_land). (The original has its own
   copy.) 'frame_word' the frame word the advance leaves, the floor's gap and the landing's sound id on the way (the
   original's D1). */
void guile::cpu_somersault_land_again(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	somersault_land(frame_word, sound_pan, third, anim_record, kept_pointer);
}

/* The computer's Sonic Boom by its substate (table 0x0AC29A): its start, its launch (sonic_boom_launch), its
   recovery. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'anim_loader' the animation loader entry, the projectile the launch leaves on the way (the original's A4). */
void guile::cpu_sonic_boom(uint16_t move, uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_sonic_boom_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_SONIC_START:
		anim_loader = guile(p_player).cpu_sonic_boom_start(frame_word, push_amount, push_scratch, anim_record);
		return;
	case CPU_SONIC_LAUNCH:
		guile(p_player).sonic_boom_launch(true, frame_word, anim_record, anim_loader);
		return;
	case CPU_SONIC_RECOVER:
		cpu_sonic_boom_recover(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_sonic_boom_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Sonic Boom's start: on, 7 to the super meter, its animation (group 0x4C, half its
   animation select) and its sound between a save and a restore of the sound's registers. 'anim_group' the animation
   group, then the restored sound id (the original's D1). 'loader_facing' the facing byte the animation loader
   leaves, the sound request's pan on the way (the original's D2). 'third' the sound request's third longword,
   0x14000B0 after the restore (the original's D3). 'anim_loader' the animation loader entry set_animation leaves,
   the sound request's kept value on the way (the original's A4). */
uint32_t guile::cpu_sonic_boom_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	const uint32_t saved_third = third;

	player->substate += 2u;
	cycles(38);
	super_meter_add(7u);
	uint32_t anim_index = player->action_anim_sel >> 1;
	set_low_word(anim_group, 0x4Cu);
	cycles(46);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(18);
	sound_req_save(anim_group, loader_facing, saved_third, 0u, anim_loader);
	sonic_boom_sound(anim_loader);
	cycles(10);
	anim_group = 0u;             /* (the original's D1 and D3 here: zero, and the post's 0x14000B0) */
	third = 0x14000B0u;
	uint32_t ignored = 0;
	sound_request_restore(anim_group, loader_facing, third, ignored, anim_loader);
	return anim_loader;
}

/* The computer's Sonic Boom's recovery: counts the high byte of speed_select_timer down; past zero, its
   attack flags cleared and back to its standing neutral, else its animation advances. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation
   record the animation advance goes on to (the original's A0). */
void guile::cpu_sonic_boom_recover(uint32_t &frame_word, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t timer = (uint8_t)(p_player->speed_select_timer >> 8u) - 1u;
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((timer & 0xFFu) << 8u);
	cycles((int8_t)timer >= 0 ? 26 : 24);
	if ((int8_t)timer >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
	}
	else
	{
		cycles(10);
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_stand(frame_word, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	}
}

/* The computer's Flash Kick by its substate (table 0x0AC350): its start, the rise, the fall
   (flash_kick_land), the landing, its end. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound
   request's pan on the way (the original's D2). 'third' the sound request's third longword (the original's D3).
   'anim_loader' the animation loader entry set_animation leaves, the sound request's kept value on the way (the
   original's A4). */
void guile::cpu_flash_kick(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_flash_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case FLASH_START:
		anim_loader = guile(p_player).cpu_flash_kick_start(frame_word, loader_facing, third, anim_record);
		return;
	case FLASH_RISE:
		anim::advance_step_at_frame_nonzero(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case FLASH_FALL:
		guile(p_player).flash_kick_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLASH_LANDED:
		anim::high_byte_substate_step(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case FLASH_END:
		cycles(10);
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_stand(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_flash_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's Flash Kick's start: on, 8 to the super meter, its speed and accelerations by its animation
   select (vel_x negated facing left), airborne, its animation (group 0x4E, half the select) and sound 2;
   its animation advances. 'anim_group' the animation group, then the frame word the advance leaves (the original's
   D1). 'third' the sound request's third longword (the original's D3). 'anim_record' the animation record the
   animation advance goes on to (the original's A0). */
uint32_t guile::cpu_flash_kick_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	cycles(38);
	super_meter_add(8u);
	const uint16_t strength = player->action_anim_sel;
	player->vel_x = guile_cpu_flash_kick_start_data[strength / 2u];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 72 : 70);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = guile_cpu_kick_start_vel_y[strength / 2u];
	player->accel_y = guile_cpu_kick_start_accel_y[strength / 2u];
	player->air_state = 1u;
	uint32_t anim_index = strength >> 1;
	set_low_word(anim_group, 0x4Eu);
	cycles(106);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(26);
	sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
	cycles(10);
	anim::advance(player, anim_group, anim_record);
	return anim_loader;
}
