/**
 *    Name:        characters/ken.cpp
 *    Description: Ken's own code: the object of his stage his module runs, the commands of his special
 *                 moves (Hadouken, Tatsumaki Senpukyaku, Shoryuken, Shoryureppa and the three Crazy Kicks),
 *                 his attack starts, his normals and throws, the special moves themselves, his win pose and
 *                 the CPU's Ken (its jump throw, normals, knee bash, Hadouken, Shoryuken, Tatsumaki,
 *                 Shoryureppa and Crazy Kicks)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    22-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* An object of Ken's stage (obj6 type 1) by its state (the table at 0x0779D0): its start, its run, and
   its end (stage_piece_free). 'unused_word' unused (its caller passes 0) (the original's D0). 'step_word' the state
   table word, then what the init and run hand back (the original's D1). 'kept_pointer' pointer the run leaves (the
   spawned piece) (the original's A4). */
void ken::stage_obj6_1(uint32_t unused_word, ram_ptr<struct object> object, uint32_t &step_word, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;
	set_low_word(step_word, ken_stage_obj6_1_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case STAGE_OBJ_START:
		step_word = stage_obj6_1_init(step_word, object);
		return;
	case STAGE_OBJ_RUN:
		stage_obj6_1_run(object, step_word, kept_pan, third, overlap, kept_pointer);
		return;
	case STAGE_OBJ_FREE:
	case STAGE_OBJ_FREE_2:
		stage_piece_free(object);
		return;
	default:
		invalid_jump(ken_stage_obj6_1_table_ADDRESS + (int16_t)step_word);
	}
}

/* Its start: facing its step index, its hit box, and an animation of its table picked at random.
   'rng_taps' the rng's tap word, handed back as rng leaves it (the original's D1). */
uint32_t ken::stage_obj6_1_init(uint32_t rng_taps, ram_ptr<struct object> object)
{
	object->state += 2u;
	object->facing = object->step_index;
	object->life = 0u;
	object->hitbox_ptr = 0x77B9Eu;
	cycles(94);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	const uint32_t anim_index = ken_stage_obj6_1_init_data[random & 0xFu];
	cycles(40);
	anim::install(anim_index, rom_pointer(ken_stage_obj6_1_init_anim_table_ADDRESS), object);
	return rng_taps;
}

/* Its run, by its substate (the table at 0x077A22): waiting to be hit, then its two pieces; then, while it
   is active and on the screen (its screen position within 0x40 of the view's edges), its class's step. 'step_word'
   the run word, handed back as the class step leaves it (the original's D1). 'kept_pointer' pointer the pieces'
   spawn leaves (the original's A4). */
void ken::stage_obj6_1_run(ram_ptr<struct object> object, uint32_t &step_word, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &kept_pointer)
{
	const uint8_t substate = object->substate;
	set_low_word(step_word, ken_stage_obj6_1_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case STAGE_OBJ_WAIT:
		stage_obj6_1_wait(object, step_word, kept_pan, third, overlap, kept_pointer);
		break;
	case STAGE_OBJ_BREAK:
		kept_pointer = address_of(stage_obj6_1_break(pointer_to(kept_pointer), object));
		break;
	default:
		invalid_jump(ken_stage_obj6_1_state_2_table_ADDRESS + (int16_t)step_word);
	}
	cycles(10);
	cycles((object->active == 0u) ? 22 : 24);
	if (object->active != 0u)
	{
		object->onscreen = 0u;
		cycles(34);
		uint32_t position = 0, view = 0;
		object_methods(object).obj_screen_coords(position, step_word, view);
		position = (uint16_t)(position - mem_read16(view + 6u) + 0x40u);
		cycles((position > 0x240u) ? 38 : 40);
		if (position <= 0x240u)
		{
			set_low_word(step_word, step_word - mem_read16(view + 0xAu));
			set_low_word(step_word, step_word + 0x40u);
			cycles((uint16_t)step_word > 0x1C0u ? 38 : 40);
			if ((uint16_t)step_word <= 0x1C0u)
			{
				object->onscreen++;
				cycles(26);
				step_word = object_methods(object).obj_class_dispatch(step_word);
				return;
			}
		}
	}
	obj_class_dispatch_table_idle();
}

/* Its wait: its contact test, moving on once its life goes negative (it was hit). */
void ken::stage_obj6_1_wait(ram_ptr<struct object> object, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &third, uint32_t &overlap, uint32_t &kept_pointer)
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

/* Its break, once its hit freeze is over: it ends, and two pieces of it (OBJ_STAGE_OBJ_1C variants 5 and
   6, 0x10 to its left, the first 0x28 higher) start where there is room for them (obj8_alloc). Hands back
   the last object obj8_alloc gave ('piece' as it came in where none was free). */
ram_ptr<struct object> ken::stage_obj6_1_break(ram_ptr<struct object> piece, ram_ptr<struct object> object)
{
	cycles((object->hitfreeze_counter == 0u) ? 22 : 20);
	if (object->hitfreeze_counter != 0u)
	{
		object->hitfreeze_counter--;
		cycles(32);
		return piece;
	}
	object->state += 2u;
	cycles(34);
	bool none_free = false;
	uint32_t ignored = 0;
	obj8_alloc(ignored, piece.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		piece->active = 1u;
		piece->obj_type = OBJ_STAGE_OBJ_1C;
		piece->variant = 5u;
		piece->spawn_param = 0u;
		piece->step_index = object->step_index;
		piece->unk0e = object->unk0e;
		piece->pos_x = object->pos_x;
		piece->pos_y = object->pos_y;
		piece->pos_x -= 0x10u;
		piece->pos_y += 0x28u;
		cycles(202);
		obj8_alloc(ignored, piece.address, none_free);
		cycles(none_free ? 10 : 12);
		if (!none_free)
		{
			piece->active = 1u;
			piece->obj_type = OBJ_STAGE_OBJ_1C;
			piece->variant = 6u;
			piece->spawn_param = 0u;
			piece->step_index = object->step_index;
			piece->unk0e = object->unk0e;
			piece->pos_x = object->pos_x;
			piece->pos_y = object->pos_y;
			piece->pos_x -= 0x10u;
			cycles(164);
		}
	}
	cycles(16);
	return piece;
}

/* The I bank's attack start (char_dispatch_i_predicate's row for Ken, at 0x08516E; it sits in the Guile
   module's span; as ryu::input_edge_i): on an attack button's edge, a standing normal by the action phase
   (ken_stand_punch_pick for a punch, _b for a kick), counted in attacks_started. p_zero set
   where there was no edge, else clear. 'picked_strength' the attack's picked strength, then the dispatch entry (the
   original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request
   (the original's A4). */
void ken::input_edge_i(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	/* (the original's tail at 0x085BA8) */
	const uint8_t curr_input = (uint8_t)player->curr_input;
	player->action_mode = ACTION_STAND;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, ken_super_tail_table[action_phase / 2u]);
	cycles(76);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		ken_stand_punch_pick(curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	case ATTACK_KICK:
		ken_stand_kick_pick(curr_input, player, picked_strength, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
		break;
	default:
		invalid_jump(ken_super_tail_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles(36);
}

/* The J bank's attack start (char_dispatch_j_call's row for Ken): on an attack button's edge, a crouching
   normal, its step half its strength, with its sound; a light one may be repeated on its button (0x10 for
   a punch, 0x100 for a kick: normal_plain_animate). p_zero set where there was no edge, else
   clear. A copy of ryu::input_edge_j (the same C, at its own addresses). 'picked_strength' the attack's picked
   strength, then the sound's first word (the original's D1). 'sound_pan' the sound request's pan, kept across it
   (the original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void ken::input_edge_j(uint32_t &picked_strength, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	bool negative = false, overflow = false;
	uint32_t decoded = 0;

	cycles(18);
	attack_edge_decode(decoded, picked_strength, p_zero, negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		return;
	}
	player->action_mode = ACTION_CROUCH;
	my.light_attack = 0u;
	cycles((player->action_anim_sel != STRENGTH_LIGHT) ? 54 : 52);
	if (player->action_anim_sel == STRENGTH_LIGHT)
	{
		my.light_attack = 1u;
		my.attack_button_high = 0u;
		my.attack_button_low = 0x10u;
		cycles((player->action_phase == ATTACK_PUNCH) ? 54 : 52);
		if (player->action_phase != ATTACK_PUNCH)
		{
			my.attack_button_high = 1u;
			my.attack_button_low = 0u;
			cycles(16);
		}
	}
	/* (the strength into the low byte of what attack_edge_decode left in D0, the word halved: bit 8 of D0
	   goes into the step's top bit) */
	const uint32_t step = (uint16_t)((decoded & ~0xFFu) | player->action_anim_sel) >> 1;
	player->action_step = step;
	my.far_action_step = step;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	cycles(78);
	sound_req_variant((uint8_t)step, player, picked_strength, sound_pan, third, kept_pointer);
	attacks_started++;
	cycles(36);
}

/* The K bank's attack start (char_dispatch_k_predicate's row for Ken): on an attack button's edge, a
   jumping normal by the action phase (jump_punch, jump_kick), counted in attacks_started; a kick that
   became a throw (plain_jump_attack) puts the player in the normal attack's state. p_zero set where there
   was no edge, else clear; p_negative set for the throw, else clear. 'picked_strength' the attack's picked
   strength, then the dispatch entry (the original's D1). 'third' the sound request's third longword (the
   original's D3). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void ken::input_edge_k(uint32_t &picked_strength, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	bool overflow = false;
	uint32_t ignored = 0;

	cycles(18);
	attack_edge_decode(ignored, picked_strength, p_zero, p_negative);
	cycles((!p_zero) ? 10 : 12);
	if (p_zero)
	{
		cycles(20);
		p_negative = false;
		return;
	}
	my.plain_jump_attack = 0u;
	my.light_attack = 0u;
	player->action_mode = ACTION_JUMP;
	const uint8_t curr_input = (uint8_t)player->curr_input;
	const uint16_t action_phase = player->action_phase;
	set_low_word(picked_strength, ken_input_edge_k_table[action_phase / 2u]);
	cycles(112);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		anim_loader = jump_punch(picked_strength, loader_facing, third, anim_record);
		break;
	case ATTACK_KICK:
		jump_kick(curr_input, picked_strength, loader_facing, third, throw_reach, anim_record, anim_loader);
		break;
	default:
		invalid_jump(ken_input_edge_k_table_ADDRESS + (int16_t)picked_strength);
	}
	attacks_started++;
	cycles((my.plain_jump_attack == 0u) ? 38 : 36);
	if (my.plain_jump_attack == 0u)
	{
		cycles(28);
		p_negative = false;
		return;
	}
	player->state = PLAYER_NORMAL_ATTACK;
	cycles(40);
	p_negative = true;
}

/* Runs the commands of his special moves, each a machine of its own, every frame (char_dispatch_h_reaction's
   row for Ken, at 0x085192; as ryu::motion_driver), the reversal latch cleared first: the Tatsumaki's, the
   Shoryureppa's, the Shoryuken's, the Hadouken's, the third and the first Crazy Kick's commands, and then the
   second Crazy Kick's (forward, down-forward, down, then a kick: reversal id CRAZY_KICK_2), whose machine the
   original has at the driver's end. 'motion_word' the motion word the last motion leaves, then the second Crazy
   Kick's step's table entry and its button, handed back (the original's D1). */
uint32_t ken::motion_driver(uint32_t motion_word)
{
	uint32_t ignored = 0;

	player->reversal_commit_latch = 0u;
	cycles(34);
	motion_word = tatsumaki_motion(motion_word);
	cycles(18);
	motion_word = shoryureppa_motion(motion_word);
	cycles(18);
	motion_word = shoryuken_motion(motion_word);
	cycles(18);
	motion_word = hadouken_motion(motion_word);
	cycles(18);
	motion_word = crazy_kick_3_motion(motion_word);
	cycles(18);
	motion_word = crazy_kick_1_motion(motion_word);
	cycles(10);
	const uint8_t step = my.crazy_kick_2_motion_step;
	set_low_word(motion_word, ken_motion_driver_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.crazy_kick_2_motion_step, my.crazy_kick_2_motion_window, FORWARD, ken_crazy_kick_2_motion_windows, 0u, true, motion_word);
		return motion_word;
	case 2:
		motion_direction(my.crazy_kick_2_motion_step, my.crazy_kick_2_motion_window, DOWN_FORWARD, ken_crazy_kick_2_motion_windows, 0u, false, motion_word);
		return motion_word;
	case 4:    /* down, and a kick */
		if (!motion_direction_button(my.crazy_kick_2_motion_step, my.crazy_kick_2_motion_window, DOWN, KICKS, motion_word, ignored))
			return motion_word;
		return crazy_kick_ready(my.crazy_kick_2_motion_step, my.crazy_kick_2_motion_window, CRAZY_KICK_2, motion_word);
	case 6:    /* a kick */
		if (!motion_button(my.crazy_kick_2_motion_step, my.crazy_kick_2_motion_window, KICKS, 24u, motion_word, ignored))
			return motion_word;
		return crazy_kick_ready(my.crazy_kick_2_motion_step, my.crazy_kick_2_motion_window, CRAZY_KICK_2, motion_word);
	default:
		invalid_jump(ken_motion_driver_table_ADDRESS + (int16_t)motion_word);
	}
}

/* A reversal (char_dispatch_e_reversal_entry's row for Ken, at 0x0851B2; as ryu::reversal_entry_e): the
   special move a command published (reversal_id, at reversal_strength), where action_hold_plain releases the
   current action (action_hold for the Shoryureppa), goes ahead as the command would have made it. p_zero clear
   where it went ahead, else set. 'committed' 1 once the move is committed, 0 when none went ahead (the original's
   D0). 'scratch' the hold test's answer, then the special's jump offset (the original's D1). 'strength_table' left
   at the computer strength table by the difficulty event (the original's A0). */
void ken::reversal_entry_e(uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	bool released = p_zero;    /* (the hold test's zero flag: set where the action may be released) */

	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag == 0u)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	const uint8_t reversal_id = player->reversal_id;
	cycles((reversal_id != SHORYUREPPA) ? 26 : 24);
	cycles(18);
	if (reversal_id != SHORYUREPPA)
		scratch = action_hold_plain(released);
	else
		scratch = action_hold(player, released);
	cycles((!released) ? 10 : 8);
	if (!released)
	{
		committed = 0u;
		cycles(20);
		p_zero = true;
		return;
	}
	if (reversal_id == SHORYUREPPA)
	{
		/* (straight to the Shoryureppa's entry: special_id is not set to it here) */
		cycles(10);
		my.shoryureppa_strength = player->reversal_strength;
		cycles(20);
		special_commit(my.shoryureppa_motion_step, 0u, committed, scratch, strength_table, p_zero);
		return;
	}
	const uint8_t special_id = player->reversal_id;
	my.special_id = special_id;
	scratch = ken_reversal_entry_e_table[special_id / 2u];
	cycles(64);
	switch (special_id)
	{
	case CRAZY_KICK_1:
		special_commit(my.crazy_kick_1_motion_step, 6u, committed, scratch, strength_table, p_zero);
		return;
	case CRAZY_KICK_2:
		special_commit(my.crazy_kick_2_motion_step, 6u, committed, scratch, strength_table, p_zero);
		return;
	case CRAZY_KICK_3:
		special_commit(my.crazy_kick_3_motion_step, 6u, committed, scratch, strength_table, p_zero);
		return;
	case TATSUMAKI:
		my.tatsumaki_strength = player->reversal_strength;
		my.tatsumaki_in_air = 0u;
		cycles(36);
		special_commit(my.tatsumaki_motion_step, 6u, committed, scratch, strength_table, p_zero);
		return;
	case SHORYUKEN:
		my.shoryuken_strength = player->reversal_strength;
		cycles(20);
		special_commit(my.shoryuken_motion_step, 8u, committed, scratch, strength_table, p_zero);
		return;
	case SHORYUREPPA:
		my.shoryureppa_strength = player->reversal_strength;
		cycles(20);
		special_commit(my.shoryureppa_motion_step, 0u, committed, scratch, strength_table, p_zero);
		return;
	case HADOUKEN:
		my.hadouken_strength = player->reversal_strength;
		cycles(20);
		special_commit(my.hadouken_motion_step, 2u, committed, scratch, strength_table, p_zero);
		return;
	default:
		invalid_jump(ken_reversal_entry_e_table_ADDRESS + (int16_t)scratch);
	}
}

/* A motion's window, counted down at each of its steps after the first: where it runs out (it was 1) the
   motion starts over (its step 0). Hands back true then. 'open_cycles' what the test charges where it goes
   on: 24, 28 at the last step of the third Crazy Kick and of the Shoryureppa. */
bool ken::motion_window_out(uint8_t &step, uint8_t &window, uint32_t open_cycles)
{
	const uint8_t left = window;
	window = left - 1u;
	cycles((left == 1u) ? 26 : open_cycles);
	if (left == 1u)
	{
		step = 0u;
		cycles(32);
		return true;
	}
	return false;
}

/* A direction step of a motion (all but its first within its window): with the stick at 'direction'
   (curr_input_facing's low four bits: BACK, FORWARD, DOWN, DOWN_BACK, DOWN_FORWARD) the motion
   moves on, with a new window from 'windows' at random, plus 'bonus'; on another direction its first step
   starts over, the others wait. 'rng_taps' the random number's taps as rng leaves them (the original's D1). */
void ken::motion_direction(uint8_t &step, uint8_t &window, uint8_t direction, const uint8_t *windows, uint8_t bonus, bool first, uint32_t &rng_taps)
{
	if (!first && motion_window_out(step, window, 24u))
		return;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		if (first)
		{
			step = 0u;
			cycles(32);
		}
		else
			cycles(16);
		return;
	}
	step += 2u;
	cycles(26);
	cycles(18);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	window = windows[random & 0x1Fu];
	if (bonus != 0u)
	{
		window += bonus;
		cycles(62);
	}
	else
		cycles(46);
}

/* Whether a motion's button ('button' in D1's low word) is newly pressed (input_edge) or else newly
   released (input_newly_released), the buttons in p_buttons. At the motion's last step ('last') the
   original tests the release the other way (10 cycles where none was released, 8 where one was). 'button_word' the
   motion's button, in its low word (the original's D1). */
bool ken::motion_button_in(uint16_t button, bool last, uint32_t &button_word, uint32_t &p_buttons)
{
	bool zero = false;

	input_edge((uint16_t)button_word, p_buttons, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
		return true;
	set_low_word(button_word, button);
	cycles(26);
	input_newly_released((uint16_t)button_word, p_buttons, zero);
	if (last)
		cycles(zero ? 10 : 8);
	else
		cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(16);
		return false;
	}
	return true;
}

/* A motion's last direction with its button: within its window, the stick at 'direction' moves the motion
   on (a window of 0xC for its last step) and its button, pressed or released, completes it now. Hands back
   true then, with the buttons in p_buttons. 'button_word' the motion's button, in its low word (the
   original's D1). */
bool ken::motion_direction_button(uint8_t &step, uint8_t &window, uint8_t direction, uint16_t button, uint32_t &button_word, uint32_t &p_buttons)
{
	if (motion_window_out(step, window, 24u))
		return false;
	const uint16_t stick = player->curr_input_facing & 0xFu;
	cycles((stick != direction) ? 38 : 36);
	if (stick != direction)
	{
		cycles(16);
		return false;
	}
	step += 2u;
	window = 0xCu;
	set_low_word(button_word, button);
	cycles(58);
	return motion_button_in(button, false, button_word, p_buttons);
}

/* A motion's last step: within its window, its button pressed or released completes it. Hands back true
   then, with the buttons in p_buttons. 'open_cycles' as motion_window_out's. 'button_word' the motion's
   button, in its low word (the original's D1). */
bool ken::motion_button(uint8_t &step, uint8_t &window, uint16_t button, uint32_t open_cycles, uint32_t &button_word, uint32_t &p_buttons)
{
	if (motion_window_out(step, window, open_cycles))
		return false;
	set_low_word(button_word, button);
	cycles(26);
	return motion_button_in(button, true, button_word, p_buttons);
}

/* The strength of the button in 'buttons': light for 'light', medium for 'medium', else heavy. */
uint32_t ken::strength_from_buttons(uint16_t buttons, uint16_t light, uint16_t medium)
{
	cycles((buttons & light) != 0u ? 24 : 22);
	if ((buttons & light) != 0u)
		return STRENGTH_LIGHT;
	cycles((buttons & medium) != 0u ? 24 : 22);
	if ((buttons & medium) != 0u)
		return STRENGTH_MEDIUM;
	cycles(4);
	return STRENGTH_HEAVY;
}

/* A completed command's reversal and its button: notes the strength (p_strength) in 'pending', publishes
   the move as the reversal (reversal_id 'id', unless the reversal latch is set), and hands back whether
   action_hold_plain releases the current action (action_hold for the Shoryureppa, 'super'): the move goes
   ahead then. 'p_strength' the strength, then the hold test's answer (the original's D1). */
bool ken::reversal_publish_held(uint8_t &pending, uint8_t id, bool super, uint32_t &p_strength)
{
	bool released = false;

	pending = p_strength;
	cycles((player->reversal_commit_latch != 0u) ? 34 : 32);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = id;
		player->reversal_strength = p_strength;
		cycles(28);
	}
	cycles(18);
	if (super)
		p_strength = action_hold(player, released);
	else
		p_strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	return released;
}

/* Where a completed command's button is not held so: a pending reversal (reversal_flag) sets the reversal
   latch, unless it is set already. */
void ken::reversal_latch_arm(void)
{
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
}

/* Commits a special move: the special-move state, its command's motion over ('motion_step'), substate and
   variant cleared, an attack started (attacks_started), 'meter' into the super meter (none for the
   Shoryureppa, 0) and the difficulty's event. p_zero clear: the move went ahead. The original's seven
   copies (the Crazy Kicks', the Tatsumaki's, the Shoryuken's, the Shoryureppa's and the Hadouken's,
   special_move_commit_meter_b). 'committed' 1 once the move is committed (the original's D0). 'scratch' a
   scratch word the difficulty event keeps the low word of (the original's D1). 'strength_table' left at the
   computer strength table by the difficulty event (the original's A0). */
void ken::special_commit(uint8_t &motion_step, uint8_t meter, uint32_t &committed, uint32_t &scratch, uint32_t &strength_table, bool &p_zero)
{
	uint32_t ignored = 0;

	player->state = PLAYER_SPECIAL_MOVE;
	motion_step = 0u;
	player->substate = 0u;
	player->state_variant = 0u;
	player->attack_flag = 1u;
	attacks_started++;
	if (meter != 0u)
	{
		cycles(118);
		super_meter_add(meter);
		cycles(18);
	}
	else
		cycles(114);
	difficulty_event(ignored, scratch, strength_table);
	committed = 1u;
	cycles(20);
	p_zero = false;
}

/* A Crazy Kick's command completed ('id', its motion 'motion_step' with 'window' left): with 2 or more of
   its window left, published as the reversal (its strength left as it was), it goes ahead where
   action_hold_plain releases the current action (6 into the super meter), else the reversal latch is armed.
   'motion_word' the motion's working word, handed back, or the hold test's answer, or the scratch word the
   difficulty event leaves (the original's D1). */
uint32_t ken::crazy_kick_ready(uint8_t &motion_step, uint8_t window, uint8_t id, uint32_t motion_word)
{
	cycles((window < 2u) ? 30 : 28);
	if (window < 2u)
	{
		cycles(16);
		return motion_word;
	}
	cycles((player->reversal_commit_latch != 0u) ? 22 : 20);
	if (player->reversal_commit_latch == 0u)
	{
		player->reversal_id = id;
		cycles(16);
	}
	cycles(18);
	bool released = false;
	motion_word = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (!released)
	{
		reversal_latch_arm();
		return motion_word;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = id;
	cycles(26);
	special_commit(motion_step, 6u, committed, motion_word, strength_table, zero);
	return motion_word;
}

/* The first Crazy Kick's command (down, down-forward, forward, then a kick: reversal id 8), run by
   motion_driver. 'motion_word' the motion's working word: the step's table entry, then the button tested,
   handed back (the original's D1). */
uint32_t ken::crazy_kick_1_motion(uint32_t motion_word)
{
	const uint8_t step = my.crazy_kick_1_motion_step;
	uint32_t ignored = 0, ignored_buttons = 0;

	set_low_word(motion_word, ken_crazy_kick_1_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.crazy_kick_1_motion_step, my.crazy_kick_1_motion_window, DOWN, ken_crazy_kick_1_motion_windows, 0u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.crazy_kick_1_motion_step, my.crazy_kick_1_motion_window, DOWN_FORWARD, ken_crazy_kick_1_motion_windows, 0u, false, ignored);
		return motion_word;
	case 4:    /* forward, and a kick */
		if (!motion_direction_button(my.crazy_kick_1_motion_step, my.crazy_kick_1_motion_window, FORWARD, KICKS, motion_word, ignored_buttons))
			return motion_word;
		return crazy_kick_ready(my.crazy_kick_1_motion_step, my.crazy_kick_1_motion_window, CRAZY_KICK_1, motion_word);
	case 6:    /* a kick */
		if (!motion_button(my.crazy_kick_1_motion_step, my.crazy_kick_1_motion_window, KICKS, 24u, motion_word, ignored_buttons))
			return motion_word;
		return crazy_kick_ready(my.crazy_kick_1_motion_step, my.crazy_kick_1_motion_window, CRAZY_KICK_1, motion_word);
	default:
		invalid_jump(ken_crazy_kick_1_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The third Crazy Kick's command (back, down-back, down, down-forward, forward, then a kick: reversal id
   0xC), run by motion_driver. 'motion_word' the motion's working word: the step's table entry, then the
   button tested, handed back (the original's D1). */
uint32_t ken::crazy_kick_3_motion(uint32_t motion_word)
{
	const uint8_t step = my.crazy_kick_3_motion_step;
	uint32_t ignored = 0, ignored_buttons = 0;

	set_low_word(motion_word, ken_crazy_kick_3_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.crazy_kick_3_motion_step, my.crazy_kick_3_motion_window, BACK, ken_crazy_kick_3_motion_windows, 0u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.crazy_kick_3_motion_step, my.crazy_kick_3_motion_window, DOWN_BACK, ken_crazy_kick_3_motion_windows, 0u, false, ignored);
		return motion_word;
	case 4:
		motion_direction(my.crazy_kick_3_motion_step, my.crazy_kick_3_motion_window, DOWN, ken_crazy_kick_3_motion_windows, 0u, false, ignored);
		return motion_word;
	case 6:
		motion_direction(my.crazy_kick_3_motion_step, my.crazy_kick_3_motion_window, DOWN_FORWARD, ken_crazy_kick_3_motion_windows, 0u, false, ignored);
		return motion_word;
	case 8:    /* forward, and a kick */
		if (!motion_direction_button(my.crazy_kick_3_motion_step, my.crazy_kick_3_motion_window, FORWARD, KICKS, motion_word, ignored_buttons))
			return motion_word;
		return crazy_kick_ready(my.crazy_kick_3_motion_step, my.crazy_kick_3_motion_window, CRAZY_KICK_3, motion_word);
	case 10:    /* a kick */
		if (!motion_button(my.crazy_kick_3_motion_step, my.crazy_kick_3_motion_window, KICKS, 28u, motion_word, ignored_buttons))
			return motion_word;
		return crazy_kick_ready(my.crazy_kick_3_motion_step, my.crazy_kick_3_motion_window, CRAZY_KICK_3, motion_word);
	default:
		invalid_jump(ken_crazy_kick_3_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Tatsumaki Senpukyaku's command (down, down-back, back, then a kick: reversal id 2), the first
   motion_driver runs. 'motion_word' the motion's working word: the step's table entry, then the button
   tested (the original's D1). */
uint32_t ken::tatsumaki_motion(uint32_t motion_word)
{
	const uint8_t step = my.tatsumaki_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, ken_tatsumaki_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.tatsumaki_motion_step, my.tatsumaki_motion_window, DOWN, ken_button_mash_poll_windows, 0u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.tatsumaki_motion_step, my.tatsumaki_motion_window, DOWN_BACK, ken_button_mash_poll_windows, 0u, false, ignored);
		return motion_word;
	case 4:    /* back, and a kick */
		if (!motion_direction_button(my.tatsumaki_motion_step, my.tatsumaki_motion_window, BACK, KICKS, motion_word, buttons))
			return motion_word;
		return tatsumaki_strength_pick((uint16_t)buttons);
	case 6:    /* a kick */
		if (!motion_button(my.tatsumaki_motion_step, my.tatsumaki_motion_window, KICKS, 24u, motion_word, buttons))
			return motion_word;
		return tatsumaki_strength_pick((uint16_t)buttons);
	default:
		invalid_jump(ken_tatsumaki_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Tatsumaki's command completed: its strength by the kick (light, medium, else heavy), soon enough for
   it (the window left at least its table's entry for the strength). In the air it goes ahead where
   action_hold_mode0_human releases the current action (at any height: Ryu's wants 0x38 or more); on the
   ground it is published as the reversal and goes ahead where action_hold_plain releases it, else the
   reversal latch is armed. Hands back the strength, the hold test's answer, or the scratch word the
   difficulty event leaves (the original's D1). */
uint32_t ken::tatsumaki_strength_pick(uint16_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_KICK, MEDIUM_KICK);
	const uint8_t needed = (uint8_t)ken_tatsumaki_strength_pick_data[strength / 2u];
	cycles((my.tatsumaki_motion_window < needed) ? 36 : 34);
	if (my.tatsumaki_motion_window < needed)
	{
		cycles(16);
		return strength;
	}

	/* the move goes ahead, from the air or the ground (the original's two copies) */
	const auto commit = [&](uint8_t in_air)
	{
		uint32_t committed = 0, strength_table = 0;
		bool zero = false;
		my.tatsumaki_in_air = in_air;
		my.special_id = TATSUMAKI;
		my.tatsumaki_strength = my.tatsumaki_strength_pending;
		cycles(62);
		special_commit(my.tatsumaki_motion_step, 6u, committed, strength, strength_table, zero);
	};

	bool released = false;
	my.tatsumaki_strength_pending = strength;
	cycles((player->air_state != 0u) ? 34 : 32);
	if (player->air_state != 0u)
	{
		cycles(18);
		strength = action_hold_mode0_human(released);
		cycles(released ? 10 : 8);
		if (!released)
		{
			cycles(16);
			return strength;
		}
		commit(1u);
		return strength;
	}

	/* (published whatever the reversal latch, which the others test) */
	player->reversal_id = TATSUMAKI;
	player->reversal_strength = strength;
	cycles(46);
	strength = action_hold_plain(released);
	cycles(released ? 10 : 8);
	if (released)
	{
		commit(0u);
		return strength;
	}
	/* (and the latch armed on a pending reversal whether it is set already or not) */
	cycles((player->reversal_flag == 0u) ? 22 : 20);
	if (player->reversal_flag != 0u)
	{
		player->reversal_commit_latch = 1u;
		cycles(16);
	}
	cycles(16);
	return strength;
}

/* The Shoryuken's command (forward, down, down-forward, then a punch: reversal id 4), the third
   motion_driver runs. 'motion_word' the motion's working word: the step's table entry, then the button
   tested (the original's D1). */
uint32_t ken::shoryuken_motion(uint32_t motion_word)
{
	const uint8_t step = my.shoryuken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, ken_shoryuken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.shoryuken_motion_step, my.shoryuken_motion_window, FORWARD, ken_dir_seq_poll_windows, 0u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.shoryuken_motion_step, my.shoryuken_motion_window, DOWN, ken_dir_seq_poll_windows, 0u, false, ignored);
		return motion_word;
	case 4:    /* down-forward, and a punch */
		if (!motion_direction_button(my.shoryuken_motion_step, my.shoryuken_motion_window, DOWN_FORWARD, PUNCHES, motion_word, buttons))
			return motion_word;
		return shoryuken_strength_pick((uint8_t)buttons);
	case 6:    /* a punch */
		if (!motion_button(my.shoryuken_motion_step, my.shoryuken_motion_window, PUNCHES, 24u, motion_word, buttons))
			return motion_word;
		return shoryuken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(ken_shoryuken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Shoryuken's command completed: its strength by the punch (light, medium, else heavy), soon enough for
   it; published as the reversal, it goes ahead where action_hold_plain releases the current action (8 into
   the super meter), else the reversal latch is armed. Hands back the strength, the hold test's answer, or
   the scratch word the difficulty event leaves (the original's D1). */
uint32_t ken::shoryuken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)ken_shoryuken_strength_pick_data[strength / 2u];
	cycles((my.shoryuken_motion_window < needed) ? 36 : 34);
	if (my.shoryuken_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	if (!reversal_publish_held(my.shoryuken_strength_pending, SHORYUKEN, false, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = SHORYUKEN;
	my.shoryuken_strength = my.shoryuken_strength_pending;
	cycles(46);
	special_commit(my.shoryuken_motion_step, 8u, committed, strength, strength_table, zero);
	return strength;
}

/* The Shoryureppa's command (down, down-forward, forward, down, down-forward, then a punch: reversal id
   6), the second motion_driver runs, while reaction_gate lets it. Its windows are 8 longer. 'motion_word'
   the motion's working word: the step's table entry, then the button tested (the original's D1). */
uint32_t ken::shoryureppa_motion(uint32_t motion_word)
{
	cycles(18);
	const bool open = reaction_gate();
	cycles((!open) ? 10 : 12);
	if (!open)
	{
		cycles(16);
		return motion_word;
	}
	const uint8_t step = my.shoryureppa_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, ken_shoryureppa_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.shoryureppa_motion_step, my.shoryureppa_motion_window, DOWN, ken_grab_poll_windows, 8u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.shoryureppa_motion_step, my.shoryureppa_motion_window, DOWN_FORWARD, ken_grab_poll_windows, 8u, false, ignored);
		return motion_word;
	case 4:
		motion_direction(my.shoryureppa_motion_step, my.shoryureppa_motion_window, FORWARD, ken_grab_poll_windows, 8u, false, ignored);
		return motion_word;
	case 6:
		motion_direction(my.shoryureppa_motion_step, my.shoryureppa_motion_window, DOWN, ken_grab_poll_windows, 8u, false, ignored);
		return motion_word;
	case 8:    /* down-forward, and a punch */
		if (!motion_direction_button(my.shoryureppa_motion_step, my.shoryureppa_motion_window, DOWN_FORWARD, PUNCHES, motion_word, buttons))
			return motion_word;
		return shoryureppa_strength_pick((uint8_t)buttons);
	case 10:    /* a punch */
		if (!motion_button(my.shoryureppa_motion_step, my.shoryureppa_motion_window, PUNCHES, 28u, motion_word, buttons))
			return motion_word;
		return shoryureppa_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(ken_shoryureppa_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Shoryureppa's command completed: its strength by the punch (light, medium, else heavy), with 2 or
   more of its window left; published as the reversal, it goes ahead where action_hold releases the current
   action (nothing into the super meter), else the reversal latch is armed. Hands back the strength, the
   hold test's answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t ken::shoryureppa_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	cycles((my.shoryureppa_motion_window < 2u) ? 30 : 28);
	if (my.shoryureppa_motion_window < 2u)
	{
		cycles(16);
		return strength;
	}
	if (!reversal_publish_held(my.shoryureppa_strength_pending, SHORYUREPPA, true, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = SHORYUREPPA;
	my.shoryureppa_strength = my.shoryureppa_strength_pending;
	cycles(46);
	special_commit(my.shoryureppa_motion_step, 0u, committed, strength, strength_table, zero);
	return strength;
}

/* The Hadouken's command (down, down-forward, forward, then a punch: reversal id 0), the fourth
   motion_driver runs. 'motion_word' the motion's working word: the step's table entry, then the button
   tested (the original's D1). */
uint32_t ken::hadouken_motion(uint32_t motion_word)
{
	const uint8_t step = my.hadouken_motion_step;
	uint32_t buttons = 0, ignored = 0;

	set_low_word(motion_word, ken_hadouken_motion_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.hadouken_motion_step, my.hadouken_motion_window, DOWN, ken_move_windows, 0u, true, ignored);
		return motion_word;
	case 2:
		motion_direction(my.hadouken_motion_step, my.hadouken_motion_window, DOWN_FORWARD, ken_move_windows, 0u, false, ignored);
		return motion_word;
	case 4:    /* forward, and a punch */
		if (!motion_direction_button(my.hadouken_motion_step, my.hadouken_motion_window, FORWARD, PUNCHES, motion_word, buttons))
			return motion_word;
		return hadouken_strength_pick((uint8_t)buttons);
	case 6:    /* a punch */
		if (!motion_button(my.hadouken_motion_step, my.hadouken_motion_window, PUNCHES, 24u, motion_word, buttons))
			return motion_word;
		return hadouken_strength_pick((uint8_t)buttons);
	default:
		invalid_jump(ken_hadouken_motion_table_ADDRESS + (int16_t)motion_word);
	}
}

/* The Hadouken's command completed: its strength by the punch (light, medium, else heavy), soon enough for
   it and with no fireball of his out; published as the reversal, it goes ahead where action_hold_plain
   releases the current action (2 into the super meter), else the reversal latch is armed. Hands back the
   strength, the hold test's answer, or the scratch word the difficulty event leaves (the original's D1). */
uint32_t ken::hadouken_strength_pick(uint8_t buttons)
{
	uint32_t strength = strength_from_buttons(buttons, LIGHT_PUNCH, MEDIUM_PUNCH);
	const uint8_t needed = (uint8_t)ken_hadouken_strength_pick_data[strength / 2u];
	cycles((my.hadouken_motion_window < needed) ? 36 : 34);
	if (my.hadouken_motion_window < needed)
	{
		cycles(16);
		return strength;
	}
	cycles((player->owned_object_ptr != 0u) ? 22 : 20);
	if (player->owned_object_ptr != 0u)
	{
		cycles(16);
		return strength;
	}
	if (!reversal_publish_held(my.hadouken_strength_pending, HADOUKEN, false, strength))
	{
		reversal_latch_arm();
		return strength;
	}
	uint32_t committed = 0, strength_table = 0;
	bool zero = false;
	my.special_id = HADOUKEN;
	my.hadouken_strength = my.hadouken_strength_pending;
	cycles(46);
	special_commit(my.hadouken_motion_step, 2u, committed, strength, strength_table, zero);
	return strength;
}

/* A standing light punch (entry 0 of ken_stand_punch_pick's table at 0x085BDE; Ryu has the same,
   ryu::action_anim_sel_ryu_a_light): step 1, step 0 nearer than 0x19 (and then not to be repeated), with its
   sound; repeated on the light punch from 0x19 on. 'sound_id' the sound request's first word, kept across it (the
   original's D1). 'sound_pan' the sound request's pan, kept across it (the original's D2). 'third' the sound
   request's third longword (the original's D3). 'kept_pointer' the caller's pointer kept across the sound request
   (the original's A4). */
void ken::action_anim_sel_ken_a_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	my.attack_button_high = 0u;
	my.attack_button_low = LIGHT_PUNCH;
	my.far_action_step = 1u;
	my.far_range_high = 0u;
	my.far_range_low = 0x19u;
	player->action_step = 1u;
	cycles((player->x_gap >= 0x19u) ? 106 : 104);
	if (player->x_gap < 0x19u)
	{
		my.light_attack = 0u;
		player->action_step = 0u;
		cycles(32);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A normal's step by the distance to the opponent: 'first', or 'other' where the gap is 'range' or more
   ('other_when_far') or else below it; with its sound (as ryu::normal_step_by_gap). 'sound_id' the sound request's
   first word, kept across it (the original's D1). 'sound_pan' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). */
void ken::normal_step_by_gap(uint8_t first, uint8_t other, uint16_t range, bool other_when_far, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	player->action_step = first;
	const bool other_step = other_when_far ? (player->x_gap >= range) : (player->x_gap < range);
	cycles(other_step ? 40 : 42);
	if (other_step)
	{
		player->action_step = other;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium or heavy punch (entries 2 and 4 of ken_stand_punch_pick's table: the
   original's two copies, but for their numbers; as ryu::punch_normal_pick, without the forward punches): its
   button noted ('button'); with left or right held (curr_input bits 0 and 1), a throw where
   throw_attempt_grounded makes one (step 6); otherwise step 'far_step', the one before it nearer than 'range',
   with its sound ('sound_variant'). 'curr_input' the stick and buttons as the caller read them. */
void ken::punch_normal_pick(uint8_t curr_input, uint16_t button, uint8_t far_step, uint16_t range, uint8_t sound_variant, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = button >> 8;
	my.attack_button_low = button;
	my.far_action_step = far_step;
	my.far_range_high = 0u;
	my.far_range_low = range;
	const uint16_t way = curr_input & 3u;
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		uint32_t throw_move = 0u;
		bool no_throw = false;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->action_step = STEP_THROW;
			cycles(32);
			return;
		}
	}
	normal_step_by_gap(far_step, far_step - 1u, range, false, sound_variant, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium punch (entry 2 of ken_stand_punch_pick's table): steps 3 and 2 by 0x1F. */
void ken::action_anim_sel_ken_a_medium(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_normal_pick(curr_input, MEDIUM_PUNCH, 3u, 0x1Fu, 1u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* A standing heavy punch (entry 4 of ken_stand_punch_pick's table): steps 5 and 4 by 0x29. (Its
   button is noted as the heavy kick's: unread, a heavy normal not being repeated.) */
void ken::action_anim_sel_ken_a_heavy(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	punch_normal_pick(curr_input, HEAVY_KICK, 5u, 0x29u, 2u, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer);
}

/* A standing light kick (entry 0 of ken_stand_kick_pick's table at 0x085CB2; Ryu has the same,
   ryu::action_anim_sel_ryu_b_light): step 0, step 1 unless the gap is 0, with its sound; repeated on the light
   kick at any gap. 'sound_id' the sound request's first word, kept across it (the original's D1). 'sound_pan' the
   sound request's pan, kept across it (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'kept_pointer' the caller's pointer kept across the sound request (the original's A4). */
void ken::action_anim_sel_ken_b_light(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.light_attack = 1u;
	my.attack_button_high = LIGHT_KICK >> 8;
	my.attack_button_low = 0u;
	my.far_action_step = 1u;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	player->action_step = 0u;
	cycles((player->x_gap == 0u) ? 106 : 104);
	if (player->x_gap != 0u)
	{
		player->action_step = 1u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(0u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A standing medium kick (entry 2 of ken_stand_kick_pick's table; as ryu::action_anim_sel_ryu_b_medium,
   but for the knee bash): with left or right held (curr_input bits 0 and 1), the knee bash (step 7, set before
   throw_attempt_grounded tries) where throw_attempt_grounded makes a throw; otherwise step 2, step 3 from 0x21 on,
   with its sound. 'curr_input' the stick and buttons as the caller read them. */
void ken::action_anim_sel_ken_b_medium(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = MEDIUM_KICK >> 8;
	my.attack_button_low = 0u;
	my.far_action_step = 3u;
	my.far_range_high = 0u;
	my.far_range_low = 0u;
	const uint16_t way = curr_input & 3u;
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		uint32_t throw_move = 3u;
		bool no_throw = false;
		player->action_step = STEP_KNEE_BASH;
		cycles(38);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			cycles(16);
			return;
		}
	}
	normal_step_by_gap(2u, 3u, 0x21u, true, 1u, sound_id, sound_pan, third, kept_pointer);
}

/* A standing heavy kick (entry 4 of ken_stand_kick_pick's table): with left or right held (curr_input
   bits 0 and 1), a throw where throw_attempt_grounded makes one (step 6); otherwise step 5 at any gap, its body
   offset on, with its sound. (Its far range is noted as 0x28, unread.) 'curr_input' the stick and buttons as the
   caller read them. */
void ken::action_anim_sel_ken_b_heavy(uint8_t curr_input, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &saved_pointer, uint32_t &kept_pointer)
{
	my.light_attack = 0u;
	my.attack_button_high = HEAVY_KICK >> 8;
	my.attack_button_low = 0u;
	my.far_action_step = 5u;
	my.far_range_high = 0u;
	my.far_range_low = 0x28u;
	const uint16_t way = curr_input & 3u;
	cycles((way == 0u) ? 82 : 80);
	if (way != 0u)
	{
		uint32_t throw_move = 1u;
		bool no_throw = false;
		cycles(22);
		throw_attempt_grounded(throw_move, sound_id, sound_pan, third, throw_reach, saved_pointer, kept_pointer, no_throw);
		cycles(no_throw ? 10 : 8);
		if (!no_throw)
		{
			player->action_step = STEP_THROW;
			cycles(32);
			return;
		}
	}
	player->action_step = 5u;
	player->body_offset_on = 1u;
	player->body_offset_x = 0u;
	cycles(62);
	sound_req_variant(2u, player, sound_id, sound_pan, third, kept_pointer);
}

/* A jumping punch (entry 0 of input_edge_k's table at 0x085DF8): its step the strength (the next one for
   a jump with a way), animation 0x48, and its sound. 'anim_group' the animation group handed to set_animation, the
   sound request's first word after (the original's D1). 'third' the sound request's third longword (the original's
   D3). Hands back the animation loader entry set_animation leaves (the original's A4). */
uint32_t ken::jump_punch(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	player->action_step = player->action_anim_sel;
	cycles((player->vel_x == 0) ? 42 : 40);
	if (player->vel_x != 0)
	{
		player->action_step++;
		cycles(16);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x48u);
	cycles(38);
	uint32_t anim_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	/* (the sound's variant: the strength into the low byte of what set_animation left, the word halved) */
	const uint8_t sound_variant = (uint8_t)((uint16_t)((anim_index & ~0xFFu) | player->action_anim_sel) >> 1);
	cycles(30);
	sound_req_variant(sound_variant, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* A jumping kick (entry 2 of input_edge_k's table) by its strength (the table at 0x085E3A), then its
   animation (group 0x4A). A4 what set_animation leaves there (the step's sound takes the caller's). 'anim_group' the
   animation group, left in its low word (the original's D1). 'third' the sound request's third longword (the
   original's D3). 'throw_reach' the throw reach the throw helpers leave (the original's D4). 'anim_loader' the
   animation loader entry set_animation leaves (the original's A4). */
void ken::jump_kick(uint8_t curr_input, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint32_t kept_pointer = anim_loader;
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, ken_jump_kick_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		jump_kick_step(0u, 0u, kept_pointer, anim_group, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		jump_kick_strong(2u, 1u, curr_input, anim_record, kept_pointer, anim_group, loader_facing, third, throw_reach);
		break;
	case STRENGTH_HEAVY:
		jump_kick_strong(4u, 2u, curr_input, anim_record, kept_pointer, anim_group, loader_facing, third, throw_reach);
		break;
	default:
		invalid_jump(ken_jump_kick_table_ADDRESS + (int16_t)anim_group);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(anim_group, 0x4Au);
	cycles(30);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* A jumping kick's step: 'step', the next one for a jump with a way, with its sound ('sound_variant'). The
   light kick, and the medium and heavy ones' plain kick (the original's seven copies). 'kept_pointer' the caller's
   pointer kept across the sound request (the original's A4). 'sound_id' the sound request's first word, kept across
   it (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'third' the sound request's third longword (the original's D3). */
void ken::jump_kick_step(uint8_t step, uint8_t sound_variant, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third)
{
	player->action_step = step;
	cycles((player->vel_x == 0) ? 38 : 36);
	if (player->vel_x != 0)
	{
		player->action_step = step + 1u;
		cycles(16);
	}
	cycles(14);
	sound_req_variant(sound_variant, player, sound_id, loader_facing, third, kept_pointer);
}

/* A jumping medium or heavy kick (the original's two copies, but for their numbers): low in the jump
   (air_height_check) or with no way held, the plain kick (jump_kick_step at 'step'); else a throw where
   throw_attempt_air_ok makes one (step 6, plain_jump_attack), else the plain kick. 'curr_input' the stick and
   buttons as the caller read them (bits 0 to 2: right, left, down). 'anim_record' the caller's animation record,
   kept (the original's A0). 'kept_pointer' the caller's pointer kept across the sound request (the original's
   A4). 'sound_id' the sound request's first word, kept across it (the original's D1). 'loader_facing' the facing
   byte the animation loader leaves, the sound pan on the way (the original's D2). 'third' the sound request's third
   longword (the original's D3). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void ken::jump_kick_strong(uint8_t step, uint8_t sound_variant, uint8_t curr_input, uint32_t anim_record, uint32_t kept_pointer, uint32_t &sound_id, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach)
{
	cycles(18);
	const bool low = air_height_check();
	cycles(low ? 10 : 8);
	if (!low)
	{
		const uint16_t way = curr_input & 7u;
		cycles((way == 0u) ? 18 : 16);
		if (way != 0u)
		{
			uint32_t throw_move = 2u;
			bool no_throw = false, negative = false;
			cycles(22);
			sound_id = throw_attempt_air_ok(throw_move, loader_facing, third, throw_reach, anim_record, kept_pointer, no_throw, negative);
			cycles(no_throw ? 10 : 8);
			if (!no_throw)
			{
				my.plain_jump_attack = 1u;
				player->action_step = STEP_THROW;
				cycles(48);
				return;
			}
		}
	}
	jump_kick_step(step, sound_variant, kept_pointer, sound_id, loader_facing, third);
}

/* Whether the player is low in his jump: pos_y less 0x28 (unsigned: below 0x28 is high) below 0x30 while
   he falls (vel_y negative), below 0x38 while he rises. */
bool ken::air_height_check(void)
{
	const uint16_t height = (uint16_t)(player->pos_y - 0x28u);
	cycles(player->vel_y < 0 ? 42 : 40);
	if (player->vel_y < 0)
	{
		cycles((height >= 0x30u) ? 18 : 16);
		cycles(20);
		return height < 0x30u;
	}
	cycles((height < 0x38u) ? 18 : 16);
	cycles(20);
	return height < 0x38u;
}

/* The normal attack's state (char_dispatch_c_action row 4, the dc.l at 0x078E28; as ryu::normal_state, but for
   the jump): while the hit freeze lasts, counts it down; otherwise runs the normal by the action mode: standing
   (normal_stand), crouching (normal_crouch), jumping (the jumping kick's throw, jump_throw).
   'state_index' the register whose high byte the table index keeps (the original's D0). 'frame_word' the frame
   word the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw
   reach the throw helpers leave (the original's D4). */
void ken::normal_state(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t action_mode = (uint16_t)((state_index & ~0xFFu) | p_player->action_mode);
	set_low_word(frame_word, ken_normal_state_table[(int16_t)action_mode / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)action_mode)
	{
	case ACTION_STAND:
		normal_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_CROUCH:
		normal_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ACTION_JUMP:
		jump_throw(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_normal_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The jumping kick's throw (input_edge_k's plain_jump_attack), by its substate (the table at 0x085F18):
   its start, the air until the throw or the landing, the fall after the throw, the slide and the throw
   on landing, and the end. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'frames_left' the third register the helpers below leave (the original's D3). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). 'anim_loader' the animation loader entry, handed back
   (the original's A4). */
void ken::jump_throw(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_jump_throw_table[(int16_t)substate / 2]);
	cycles(40);
	uint32_t anim_record = 0;
	switch (substate)
	{
	case JUMP_THROW_START:
		ken(p_player).jump_throw_start();
		return;
	case JUMP_THROW_AIR:
		ken(p_player).jump_throw_air(frame_word, loader_facing, frames_left, throw_reach, anim_loader);
		return;
	case JUMP_THROW_FALL:
		jump_throw_fall(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case JUMP_THROW_SLIDE:
		ken(p_player).jump_throw_slide(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case JUMP_THROW_GROUND:
		ken(p_player).jump_throw_ground(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case JUMP_THROW_END:
		anim::advance_or_return_neutral_b(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_jump_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The throw's start: 8 frames of hit freeze, facing the way the player moves (if he does). */
void ken::jump_throw_start(void)
{
	player->substate += 2u;
	player->hitfreeze_counter = 8u;
	cycles((player->vel_x == 0) ? 54 : 52);
	if (player->vel_x == 0)
	{
		cycles(16);
		return;
	}
	cycles(player->vel_x < 0 ? 22 : 20);
	if (player->vel_x < 0)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	else
	{
		player->facing = FACING_LEFT;
		cycles(26);
	}
	cycles(16);
}

/* The throw in the air (with friction): while he rises or is above the ground, jump_throw_air_frame (the throw
   at an animation frame whose low byte is negative, else the animation); on landing, its sound and dust, then the
   slide (at a frame of 0), the throw on the ground (at a negative one), else it animates. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). 'effect_object' the landing dust's object, the sound request's kept
   pointer on the way (the original's A4). */
void ken::jump_throw_air(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &effect_object)
{
	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		jump_throw_air_frame(frame_word, frame_word, sound_pan, third, damage, effect_object);
		return;
	}
	cycles(18);
	uint32_t clamped = 0, spare_word = 0;
	bool above_ground = false;
	floor_clamp(player, clamped, frame_word, above_ground);
	cycles(above_ground ? 10 : 8);
	if (above_ground)
	{
		jump_throw_air_frame(frame_word, frame_word, sound_pan, third, damage, effect_object);
		return;
	}
	player->air_state = 0u;
	cycles(34);
	sound_req_pair(player, frame_word, sound_pan, third, effect_object);
	cycles(20);
	uint32_t anim_record = 0;
	camera_shake_spawn_8_frames(anim_record, effect_object);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		player->substate = JUMP_THROW_SLIDE;
		player->vel_x = 0x400;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		cycles((player->facing == FACING_LEFT) ? 102 : 100);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((int8_t)frame >= 0 ? 10 : 12);
	if ((int8_t)frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	/* (the original's own copy of ken_throw_hit, with A0 a local of its own) */
	uint32_t threshold_table = 0;
	frame_word = ken_throw_hit(sound_pan, third, damage, threshold_table, effect_object);
}

/* The throw in the air at the animation's frame: at one whose low byte is negative, its sound, the player
   turned round, the hit on the opponent (hit_apply, reaction 0xB) and animation 7 of group 0x4A; else it
   animates (D1 'frame_word'). The original's two copies. 'anim_group' the frame word the advance leaves, or the
   animation group started (the original's D1). 'loader_facing' the sound's pan, then the hit class, then the facing
   the loader leaves (the original's D2). 'third' the sound request's third longword (the original's D3).
   'anim_loader' the hit's effect object, then the animation loader entry (the original's A4). */
void ken::jump_throw_air_frame(uint32_t frame_word, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_loader)
{
	uint32_t anim_record = 0;
	cycles((int8_t)(uint8_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int8_t)(uint8_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim_group = frame_word;
		anim::advance(player, anim_group, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t facing = 0x13E0068u;    /* (the sound, then the facing in its low byte) */
	set_low_word(third, 0x80u);
	cycles(54);
	sound_req_object_panned(address_of(player), facing, loader_facing, third, anim_loader);
	set_low_byte(facing, player->facing);
	facing = facing ^ 1u;
	player->facing = facing;
	player->facing_latch = facing;
	loader_facing = 0xBu;
	cycles(70);
	hit_apply(0u, facing, loader_facing, damage, anim_record, anim_loader);
	set_low_word(facing, 0x4Au);
	uint32_t anim_index = 7u;
	cycles(26);
	anim_group = facing;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The fall after the throw in the air (with friction): on landing, its sound and back to neutral; else it
   animates. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'frames_left' the third register the helpers below leave (the original's D3). 'anim_loader' the animation loader
   entry, handed back (the original's A4). */
void ken::jump_throw_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t anim_record = 0;

	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		uint32_t clamped = 0, spare_word = 0;
		bool above_ground = false;
		floor_clamp(player, clamped, frame_word, above_ground);
		cycles(above_ground ? 10 : 8);
		if (!above_ground)
		{
			player->air_state = 0u;
			cycles(34);
			sound_req_pair(player, frame_word, loader_facing, frames_left, anim_loader);
			cycles(12);
			p_player = player;
			return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* The slide on landing (with friction): at an animation frame whose low byte is negative, the throw on the
   ground (ken_throw_hit); else it animates. The player's and the CPU's (the original's two copies,
   their A0 a local of the first's, A0 for the CPU's: the first's own copy of ken_throw_hit has one
   of its own, as fresh). 'loader_facing' the sound pan, then the hit class (the original's D2). 'third' the sound
   request's third longword (the original's D3). */
void ken::jump_throw_slide(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(18);
	apply_friction(player);
	const bool unmarked = (int8_t)(uint8_t)player->anim_frame >= 0;
	cycles(unmarked ? 22 : 20);
	if (unmarked)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	cycles(10);
	frame_slot = ken_throw_hit(loader_facing, third, damage, anim_record, effect_object);
}

/* The throw on the ground: at the animation's end, animation 8 of group 0x4A; else it animates. The
   player's and the CPU's (the original's two copies, as jump_throw_slide's). 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation record
   the advance goes on to (the original's A0). */
void ken::jump_throw_ground(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const bool running = (int16_t)player->anim_frame >= 0;
	cycles(running ? 22 : 20);
	if (running)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	frame_word = 0x4Au;
	uint32_t anim_index = 8u;
	bool negative = false;
	cycles(42);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* A standing normal by its action phase (the table at 0x086058; as ryu::normal_stand): a punch or a kick.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void ken::normal_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, ken_normal_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)action_phase)
	{
	case ATTACK_PUNCH:
		normal_stand_punch(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		normal_stand_kick(action_phase, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_normal_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing punch by its action step (the table at 0x08606A; as ryu::normal_stand_punch, without the forward
   punches): steps 0 to 5 the plain normals, 6 the throw. 'frame_word' the frame word the animation advance leaves,
   the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave (the
   original's D4). */
void ken::normal_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, ken_normal_stand_punch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 2 * STEP_THROW:
		throw_step(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
	case 10:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_normal_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A standing kick by its action step (the table at 0x086086; ryu::normal_stand_kick has no step 5 or 7): steps 0 to
   4 the plain normals, 5 the stepping heavy kick, 6 the throw, 7 the knee bash (the forward medium kick's throw).
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void ken::normal_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_phase & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, ken_normal_stand_kick_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 2 * STEP_KNEE_BASH:
		knee_bash(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_THROW:
		kick_throw(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 2 * STEP_STEP_KICK:
		step_kick(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 0:
	case 2:
	case 4:
	case 6:
	case 8:
		normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_normal_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A crouching normal by its action step (the table at 0x0860A4, steps 0 to 2; as ryu::normal_crouch): each a plain
   normal. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'throw_reach' the throw reach the throw helpers leave (the original's D4). */
void ken::normal_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t step_x2 = (uint16_t)(((action_mode & ~0xFFu) | p_player->action_step) * 2u);
	set_low_word(frame_word, ken_normal_crouch_table[(int16_t)step_x2 / 2]);
	cycles(44);
	switch ((uint32_t)(int16_t)step_x2)
	{
	case 0:
	case 2:
	case 4:
		break;
	default:
		invalid_jump(ken_normal_crouch_table_ADDRESS + (int16_t)frame_word);
	}
	normal_plain(step_x2, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
}

/* The punch throw, step 6 (entry 0xC of normal_stand_punch's table; as ryu::throw_step), by its substate (the
   table at 0x0860B6): its start, its hit, and the turn back to neutral. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'frames_left' the third register the helpers below leave (the original's D3). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). 'anim_loader' the animation loader entry, handed back
   (the original's A4). */
void ken::throw_step(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t anim_record = 0;

	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_throw_step_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case THROW_START:
		anim_loader = ken(p_player).throw_start(frame_word, loader_facing);
		return;
	case THROW_HIT:
		ken(p_player).throw_hit(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case THROW_END:
		player_flip_and_return_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_throw_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The punch throw's start (as ryu::throw_start): turned around unless back is held, its animation (group 0x40,
   0x42 for a kick, by the step). 'group_out' the animation group started, in its low word (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's
   A4). */
uint32_t ken::throw_start(uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 46 : 44);
	if (back == 0u)
	{
		player->facing_latch ^= 1u;
		player->facing ^= 1u;
		cycles(40);
	}
	uint32_t anim_group = 0x40u;
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase != ATTACK_PUNCH)
	{
		anim_group = 0x42u;
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(22);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* A throw's hit: at an animation frame whose low byte is negative, its sound (the frame's low byte
   cleared); at another set one, the hit on the opponent (hit_apply, reaction 0xB toward him); animates.
   The punch throw's (as ryu::throw_hit, but for its sound), and the CPU's medium and heavy punch throws' (the original's two copies, their A0 a
   local of the first's, A0 for the CPU's). 'frame_word' the frame word the advance leaves, the sound id and the
   facing on the way (the original's D1). 'hit_class' the sound's pan, then the hit class (the original's D2).
   'third' the sound request's third longword (the original's D3). 'anim_record' the animation record the advance
   goes on to (the original's A0). 'effect_object' the hit's effect object, the sound request's kept pointer on the
   way (the original's A4). */
void ken::throw_hit(uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	const bool marked = (int8_t)frame < 0;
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
		frame_word = 0x13E0068u;
		set_low_word(third, 0x80u);
		cycles(38);
		sound_req_by_facing(player, frame_word, hit_class, third, effect_object);
		player->anim_frame &= 0xFF00u;
		cycles(16);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	hit_class = 0xBu;
	cycles(62);
	hit_apply(0u, frame_word, hit_class, damage, anim_record, effect_object);
	cycles(10);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The knee bash, step 7 (the table at 0x086148, by its substate): its start, then its hits while the
   buttons are mashed. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'frames_left' the third register the helpers below leave (the original's D3). 'throw_reach' the
   throw reach the throw helpers leave (the original's D4). 'anim_loader' the animation loader entry, handed back
   (the original's A4). */
void ken::knee_bash(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_knee_bash_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KNEE_BASH_START:
		anim_loader = knee_bash_start(frame_word, loader_facing, frames_left, throw_reach, p_player);
		return;
	case KNEE_BASH_MASH:
		knee_bash_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_knee_bash_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The knee bash's start: its animation (group 0x42), a timer of 0x78 (speed_select_timer's high byte),
   the opponent's mash armed (0x30) and his own (0xC); then its first frame. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'frames_left' the third register the
   helpers below leave (the original's D3). 'throw_reach' the throw reach the throw helpers leave (the original's
   D4). 'anim_loader' the animation loader entry, handed back (the original's A4). */
uint32_t ken::knee_bash_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, ram_ref<struct player> p_player)
{
	uint32_t anim_loader = 0;
	uint32_t work = frame_word;
	const ram_ptr<struct player> player = p_player;
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	set_low_word(work, 0x42u);
	uint32_t anim_index = player->action_step;
	cycles(54);
	set_animation(player, anim_index, work, loader_facing, ignored, ignored_2, negative);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x7800u;
	cycles(42);
	player_methods(player).mash_arm_opponent(0x30u);
	set_low_word(work, 7u);
	cycles(34);
	anim_loader = player_methods(player).mash_timer(0xCu, work);
	frame_word = work;
	p_player = player;
	knee_bash_mash(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
	return anim_loader;
}

/* The knee bash's frames: when its timer runs out or the opponent mashes free (mash_tick_opponent), the
   opponent is let go (hit_apply_reaction) and the player goes back to neutral; his own mash
   (mash_tick_self) speeds the animation; at a frame whose low byte is set, a hit (hit_apply_ko, 0x43), back
   to neutral where it ends the throw; else it animates. 'frame_word' the frame word the animation advance leaves,
   the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves,
   the sound pan on the way (the original's D2). 'frames_left' the third register the helpers below leave (the
   original's D3). 'throw_reach' the throw reach the throw helpers leave (the original's D4). 'anim_loader' the
   animation loader entry, handed back (the original's A4). */
void ken::knee_bash_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t ignored = 0;
	/* the opponent let go, and back to neutral */
	const auto let_go = [&] {
		set_low_byte(frame_word, player->facing);
		cycles(30);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
	};

	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer - 1u & 0xFFu) << 8u);
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		let_go();
		return;
	}
	cycles(18);
	mash_tick_opponent(player, frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		let_go();
		return;
	}
	cycles(18);
	player_methods(player).mash_tick_self(frame_word, loader_facing, frames_left, ignored, anim_loader, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->anim_frames_left = 1u;
		cycles(16);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	player->anim_frame &= 0xFF00u;
	set_low_word(loader_facing, 0xAu);
	frames_left = 2u;
	set_low_word(throw_reach, 0xFFCDu);
	cycles((player->facing == FACING_LEFT) ? 62 : 60);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(throw_reach, 0u - throw_reach);
		cycles(4);
	}
	uint16_t hit = 0x43u;
	uint32_t ko_sounds = 0x111004Du;
	cycles(38);
	frame_word = player_methods(player).hit_apply_ko(hit, ko_sounds, loader_facing, throw_reach, ignored, frames_left, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, ignored);
	p_player = player;
}

/* The kick throw, step 6 (the table at 0x0861D8, by its substate): its leap, the wait for its frame, the
   hit in the air, the landing and the turn back to neutral. 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers leave
   (the original's D4). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ken::kick_throw(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t anim_record = 0;

	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_kick_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KICK_THROW_START:
		ken(p_player).kick_throw_start(frame_word, loader_facing, anim_loader);
		return;
	case KICK_THROW_WAIT:
		frame_word = anim::advance_step_at_frame_zero_keep_frame_word(frame_word, p_player);
		return;
	case KICK_THROW_HIT:
		ken(p_player).throw_hit_land(0xBu, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader);
		return;
	case KICK_THROW_LAND:
		{ uint32_t scratch = 0, scratch_2 = 0; ken(p_player).throw_land(frame_word, anim_record, anim_loader); }
		return;
	case KICK_THROW_END:
		player_flip_and_return_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_kick_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The kick throw's leap: turned around unless back is held, forward at 0x480 and up at 0x200 (falling by
   0x20), its animation (group 0x42). 'anim_group' the animation group started (the original's D1). 'loader_facing'
   the low byte the animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the
   original's A4). */
void ken::kick_throw_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	player->substate += 2u;
	const uint16_t back = player->curr_input_facing & BACK;
	cycles((back != 0u) ? 46 : 44);
	if (back == 0u)
	{
		player->facing_latch ^= 1u;
		player->facing ^= 1u;
		cycles(40);
	}
	player->vel_x = 0x480;
	player->accel_x = 0;
	cycles((player->facing == FACING_LEFT) ? 54 : 52);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0x200;
	player->accel_y = 0x20;
	uint32_t anim_index = player->action_step;
	anim_group = 0x42u;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(58);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
}

/* The H2 bank's kick throw leap (character_shared's): the same as kick_throw_start (the original's copy
   at its own addresses). 'anim_group' the animation group started (the original's D1). 'loader_facing' the low byte
   the animation's loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's
   A4). */
void ken::kick_throw_start_h2(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	kick_throw_start(anim_group, loader_facing, anim_loader);
}

/* A throw's hit in the air (moving, landing where it falls): at an animation frame whose low byte is
   negative, its sound (the frame's low byte cleared); at another set one, the hit on the opponent
   (hit_apply, reaction 'hit_reaction' toward him); animates. The kick throw's (0xB) and the CPU's heavy
   kick throw's (0xD) (the original's two copies, their A0 a local of the first's, A0 for the CPU's, and
   their moves ken_integrate_motion and move_integrate_ad28_c, the same C). 'frame_word' the frame word the advance
   leaves, the sound id and the facing on the way (the original's D1). 'hit_class' the sound's pan, then the hit
   class (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void ken::throw_hit_land(uint32_t hit_reaction, uint32_t &frame_word, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	ken_integrate_motion();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_word, zero); }    /* (its result untested) */
	}
	const uint8_t frame = (uint8_t)player->anim_frame;
	const bool marked = (int8_t)frame < 0;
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
		frame_word = 0x13E0068u;
		set_low_word(third, 0x80u);
		cycles(54);
		sound_req_object_panned(address_of(player), frame_word, hit_class, third, effect_object);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	set_low_byte(frame_word, player->facing);
	frame_word ^= 1u;
	hit_class = hit_reaction;
	cycles(62);
	hit_apply(0u, frame_word, hit_class, damage, anim_record, effect_object);
	cycles(10);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* A throw's landing: moving, on the ground it moves on, with a camera shake (camera_shake_spawn_8_frames). The kick
   throw's and the CPU's heavy kick throw's (the original's two copies, as throw_hit_land's).
   p_ground_gap what floor_clamp leaves in D1's low word. 'spare_word' a register passed through untouched (the
   original's D1). 'spare_pointer' a pointer passed through untouched (the original's A4). */
void ken::throw_land(uint32_t &p_ground_gap, uint32_t &new_free_sp, uint32_t &p_object)
{
	uint32_t ground_gap = p_ground_gap;
	bool zero = false;
	uint32_t ignored = 0;

	cycles(18);
	ken_integrate_motion();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			cycles(36);
			camera_shake_spawn_8_frames(new_free_sp, p_object);
		}
	}
	cycles(16);
	set_low_word(p_ground_gap, ground_gap);
}

/* The stepping heavy kick, step 5 (STEP_STEP_KICK; the table at 0x0862BE, by its substate): a plain normal's
   start, then its animation with the body's offset. 'frame_word' the frame word the animation advance leaves, the
   dispatch entry on the way (the original's D1). */
void ken::step_kick(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_step_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_ANIMATE:
		step_kick_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case NORMAL_START:
		anim_loader = ken(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	default:
		invalid_jump(ken_step_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The stepping heavy kick's animation: the body offset by each frame's low byte; at its end the player
   0x2B forward and back to neutral. 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). */
void ken::step_kick_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		uint16_t step = 0x2Bu;
		cycles((player->facing != FACING_LEFT) ? 30 : 28);
		if (player->facing == FACING_LEFT)
		{
			step = (uint16_t)(0u - step);
			cycles(4);
		}
		player->pos_x += step;
		cycles(26);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(18);
	anim::advance(player, frame_word, ignored);
	player->body_offset_x += (int8_t)(uint8_t)player->anim_frame;
	cycles(48);
}

/* A plain normal by its substate (the table at 0x0862F8): its start and its animation. 'frame_word' the frame word
   the animation advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the
   throw helpers leave (the original's D4). */
void ken::normal_plain(uint16_t step_x2, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((step_x2 & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_normal_plain_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case NORMAL_START:
		anim_loader = ken(p_player).normal_plain_start(substate, frame_word, loader_facing);
		return;
	case NORMAL_ANIMATE:
		normal_plain_animate(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_normal_plain_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A plain normal's start: its animation group by the action mode and phase (the table at 0x08631E), noted
   in normal_anim_group, at its step. A copy of ryu::normal_plain_start (the same C, at its own addresses).
   'state_index' the register whose high byte the table index keeps (the original's D0). 'group_out' hands back the
   animation group in its low word (the original's D1). 'loader_facing' the loader's facing byte (low byte) (the
   original's D2). Returns the animation loader's address (the original's A4). */
uint32_t ken::normal_plain_start(uint16_t state_index, uint32_t &group_out, uint32_t &loader_facing)
{
	player->substate += 2u;
	const uint16_t group_index = (uint16_t)((state_index & ~0xFFu) | (uint8_t)(player->action_mode * 2u + player->action_phase));
	uint32_t anim_group = ken_action_phase_animation_start_b_normal_anim_group[(int16_t)group_index / 2];
	my.normal_anim_group = anim_group;
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(104);
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* A plain normal's animation: at its end back to neutral; at a frame whose low byte is set, a light one
   whose button (attack_button_high and _low) is newly pressed starts again where player_stand_checks lets it
   (counted, the opponent's byte 0x4A cleared, its sound, the far step from far_range on), or else the player goes
   to his neutral pose's handler (for a light kick, the punches taken out of the input); else it animates. A copy of
   ryu::normal_plain_animate (the same C, at its own addresses). 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). 'throw_reach' the throw reach the throw helpers
   leave (the original's D4). */
void ken::normal_plain_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool negative = false;
	uint32_t ignored = 0;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		cycles(10);
		p_player = player;
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles((player->ken.light_attack == 0u) ? 22 : 20);
	if (player->ken.light_attack == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input & (((uint32_t)player->ken.attack_button_high << 8u) | player->ken.attack_button_low);
	cycles((pressed == 0u) ? 50 : 48);
	if (pressed == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		p_player = player;
		return;
	}
	cycles(20);
	const bool allowed = player_methods(player).player_stand_checks();
	cycles(allowed ? 10 : 8);
	if (allowed)
	{
		attacks_started++;
		mem_write8((int16_t)player->opponent + 0x4Au, 0u);
		const uint8_t sound_variant = player->action_anim_sel >> 1;
		cycles(82);
		sound_req_variant(sound_variant, player, frame_word, loader_facing, frames_left, anim_loader);
		set_low_word(frame_word, player->ken.normal_anim_group);
		const uint16_t far_range = (((uint32_t)player->ken.far_range_high << 8u) | player->ken.far_range_low);
		cycles((player->x_gap < far_range) ? 46 : 44);
		if (far_range <= player->x_gap)
		{
			player->action_step = player->ken.far_action_step;
			cycles(20);
		}
		uint32_t anim_index = player->action_step;
		cycles(30);
		set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
		player->anim_frames_left++;
		cycles(32);
		return;
	}
	const uint16_t button = (((uint32_t)player->ken.attack_button_high << 8u) | player->ken.attack_button_low);
	cycles((button != LIGHT_KICK) ? 26 : 24);
	if (button == LIGHT_KICK)
	{
		player->curr_input &= KICKS | 0xFu;    /* (the stick and the kicks kept) */
		cycles(30);
	}
	cycles(12);
	const uint8_t pose = player->neutral_pose;
	set_low_word(frame_word, neutral_handlers[pose / 2u]);
	cycles(44);
	switch (pose)
	{
	case 0:
		p_player = player;
		human_neutral_stand(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 2:
		player_methods(player).set_state_win_lose_body(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	case 4:
		p_player = player;
		state_decide_chain(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader, p_player);
		return;
	case 6:
		player_methods(player).stand_crouch_start(frame_word, loader_facing, frames_left, throw_reach, ignored, anim_loader);
		p_player = player;
		return;
	case 8:
		player_methods(player).set_state_jump_directional(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	case 10:
		p_player = player;
		player_crouch_enter(frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_player);
		return;
	case 12:
		player_methods(player).jump_plain_clear_entry(frame_word, loader_facing, ignored, anim_loader);
		p_player = player;
		return;
	default:
		invalid_jump(neutral_handlers_ADDRESS + (int16_t)frame_word);
	}
}

/* The special-move state (0x0C), entered from player_arm_special: the move by its special_id (the three
   Crazy Kicks one code); while the hit freeze lasts, it counts it down. 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). */
void ken::special_move_state(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		p_player->hitfreeze_counter--;
		cycles(32);
		return;
	}
	const uint16_t special_id = (uint16_t)((char_x4 & ~0xFFu) | p_player->ken.special_id);
	set_low_word(frame_word, ken_special_move_state_table[(int16_t)special_id / 2]);
	cycles(40);
	switch (special_id)
	{
	case CRAZY_KICK_1:
	case CRAZY_KICK_2:
	case CRAZY_KICK_3:
		crazy_kick(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case HADOUKEN:
		hadouken(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SHORYUKEN:
		shoryuken(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case SHORYUREPPA:
		shoryureppa(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case TATSUMAKI:
		tatsumaki(special_id, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_special_move_state_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A Crazy Kick (the table at 0x0863D8, by its substate): its start, its kick (where another Crazy Kick's
   command may chain on), its recovery, and the end of the kick held. 'frame_word' the frame word the animation
   advance leaves, the dispatch entry on the way (the original's D1). */
void ken::crazy_kick(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_crazy_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CRAZY_KICK_START:
		ken(p_player).crazy_kick_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case CRAZY_KICK_KICK:
		ken(p_player).crazy_kick_chain(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case CRAZY_KICK_RECOVER:
		anim::advance_or_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);    /* (the original has its own copy) */
		return;
	case CRAZY_KICK_HELD_END:
		crazy_kick_end(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_crazy_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A Crazy Kick's start: the follow-up commands cleared, its body offset on, its animation (group 0x56,
   the kick's own: special_id less 8, halved) and its sound. 'anim_group' the animation group, the sound request's
   first word after (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound
   request's third longword (the original's D3). */
void ken::crazy_kick_start(uint32_t &anim_group, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	player->substate += 2u;
	my.crazy_kick_1_chain_step = 0u;
	my.crazy_kick_2_chain_step = 0u;
	my.crazy_kick_3_chain_step = 0u;
	my.crazy_kick_next = 0u;
	my.crazy_kick_held = 0u;
	player->body_offset_on = 1u;
	player->body_offset_x = 0u;
	uint32_t kick = (uint8_t)(my.special_id - 8u) >> 1;
	set_low_word(anim_group, 0x56u);
	cycles(182);
	set_animation(player, kick, anim_group, ignored, anim_record, anim_loader, negative);
	sound_pan = 0u;
	cycles(14);
	sound_req_variant((uint8_t)kick, player, anim_group, sound_pan, third, anim_loader);
}

/* A Crazy Kick's kick: animates, running the follow-up commands (crazy_kick_chains) until one completes
   (crazy_kick_next); at frames whose high byte is marked, a kick held (crazy_kick_held) at mark 2 ends it
   with its held animation (3 on); the body offset by each frame's low byte; at its end the player moved
   by the kick's distance (ken_crazy_kick_chain_data), and the next Crazy Kick started where a command
   completed, else the recovery (animation 6 on). 'frame_word' the frame word the advance leaves, then the kick mark
   and the distance moved (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound
   pan on the way (the original's D2). 'third' the sound request's third longword (the original's D3). 'anim_record'
   the animation record the advance goes on to (the original's A0). */
void ken::crazy_kick_chain(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((my.crazy_kick_next != 0u) ? 22 : 20);
	if (my.crazy_kick_next == 0u)
	{
		cycles(18);
		frame_word = crazy_kick_chains(frame_word);
	}
	const uint8_t mark = (player->anim_frame >> 8u) & 0x7Fu;
	set_low_byte(frame_word, mark);
	cycles((mark == 0u) ? 30 : 28);
	if (mark != 0u)
	{
		cycles((my.crazy_kick_held != 0u) ? 22 : 20);
		if (my.crazy_kick_held == 0u)
		{
			const uint32_t kicks = player->curr_input & KICKS;
			cycles((kicks == 0u) ? 38 : 40);
			if (kicks == 0u)
			{
				player->body_offset_x += (int8_t)(uint8_t)player->anim_frame;
				cycles(48);
				return;
			}
			my.crazy_kick_held = 1u;
			cycles(16);
		}
		cycles((mark != 2u) ? 18 : 16);
		if (mark == 2u)
		{
			cycles((my.crazy_kick_held == 0u) ? 22 : 20);
			if (my.crazy_kick_held != 0u)
			{
				player->substate = CRAZY_KICK_HELD_END;
				uint32_t anim_index = (uint8_t)(((uint8_t)(my.special_id - 8u) >> 1) + 3u);
				set_low_word(frame_word, 0x56u);
				cycles(74);
				set_animation(player, anim_index, frame_word, ignored, anim_record, anim_loader, negative);
				loader_facing = 0u;
				cycles(14);
				sound_req_variant((uint8_t)anim_index, player, frame_word, loader_facing, third, anim_loader);
				return;
			}
		}
	}
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		player->body_offset_x += (int8_t)(uint8_t)player->anim_frame;
		cycles(48);
		return;
	}
	set_low_word(frame_word, ken_crazy_kick_chain_data[(int16_t)(my.special_id - 8u) / 2]);
	cycles((player->facing != FACING_LEFT) ? 60 : 58);
	if (player->facing == FACING_LEFT)
	{
		set_low_word(frame_word, 0u - frame_word);
		cycles(4);
	}
	player->pos_x += frame_word;
	player->body_offset_x = 0u;
	cycles((my.crazy_kick_next == 0u) ? 54 : 52);
	if (my.crazy_kick_next == 0u)
	{
		player->substate += 2u;
		uint32_t anim_index = (uint8_t)(((uint8_t)(my.special_id - 8u) >> 1) + 6u);
		set_low_word(frame_word, 0x56u);
		cycles(66);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		return;
	}
	my.special_id = my.crazy_kick_next;
	player->substate = CRAZY_KICK_START;
	cycles(52);
}

/* The end of a Crazy Kick held: at the animation's end the player moved by its distance
   (crazy_kick_end_data) and back to neutral; else it animates. 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). */
void ken::crazy_kick_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		set_low_word(frame_word, ken_crazy_kick_end_data[(int16_t)(player->ken.special_id - 8u) / 2]);
		cycles((player->facing != FACING_LEFT) ? 60 : 58);
		if (player->facing == FACING_LEFT)
		{
			set_low_word(frame_word, 0u - frame_word);
			cycles(4);
		}
		player->pos_x += frame_word;
		cycles(26);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, player);
	}
	p_player = player;
}

/* The follow-up commands during a Crazy Kick (each completed one notes its Crazy Kick in crazy_kick_next):
   the first's (down, down-forward, forward, a kick: crazy_kick_1_chain), the second's (forward,
   down-forward, down, a kick: crazy_kick_2_chain) and the third's (back, down-back, down, down-forward,
   forward, a kick, here). Hands back D1 as the third's leaves it. */
uint32_t ken::crazy_kick_chains(uint32_t frame_word)
{
	uint32_t dispatch_word = frame_word;
	uint32_t ignored = 0;

	cycles(18);
	crazy_kick_1_chain();
	cycles(18);
	crazy_kick_2_chain();
	cycles(10);
	const uint8_t step = my.crazy_kick_3_chain_step;
	set_low_word(dispatch_word, ken_crazy_kick_3_chain_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.crazy_kick_3_chain_step, my.crazy_kick_3_chain_window, BACK, ken_crazy_kick_3_chain_windows, 0u, true, dispatch_word);
		return dispatch_word;
	case 2:
		motion_direction(my.crazy_kick_3_chain_step, my.crazy_kick_3_chain_window, DOWN_BACK, ken_crazy_kick_3_chain_windows, 0u, false, dispatch_word);
		return dispatch_word;
	case 4:
		motion_direction(my.crazy_kick_3_chain_step, my.crazy_kick_3_chain_window, DOWN, ken_crazy_kick_3_chain_windows, 0u, false, dispatch_word);
		return dispatch_word;
	case 6:
		motion_direction(my.crazy_kick_3_chain_step, my.crazy_kick_3_chain_window, DOWN_FORWARD, ken_crazy_kick_3_chain_windows, 0u, false, dispatch_word);
		return dispatch_word;
	case 8:
		if (motion_direction_button(my.crazy_kick_3_chain_step, my.crazy_kick_3_chain_window, FORWARD, KICKS, dispatch_word, ignored))
		{
			my.crazy_kick_next = CRAZY_KICK_3;
			cycles(32);
		}
		return dispatch_word;
	case 10:
		if (motion_button(my.crazy_kick_3_chain_step, my.crazy_kick_3_chain_window, KICKS, 28u, dispatch_word, ignored))
		{
			my.crazy_kick_next = CRAZY_KICK_3;
			cycles(16);
			cycles(16);
		}
		return dispatch_word;
	default:
		invalid_jump(ken_crazy_kick_3_chain_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The first Crazy Kick's follow-up command (down, down-forward, forward, then a kick), by its step (the
   table at 0x086530). */
void ken::crazy_kick_1_chain(void)
{
	uint32_t button = 0, ignored = 0, ignored_2 = 0;

	const uint8_t step = my.crazy_kick_1_chain_step;
	const uint16_t offset = ken_crazy_kick_1_chain_table[step / 2u];
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.crazy_kick_1_chain_step, my.crazy_kick_1_chain_window, DOWN, ken_crazy_kick_1_chain_windows, 0u, true, ignored);
		return;
	case 2:
		motion_direction(my.crazy_kick_1_chain_step, my.crazy_kick_1_chain_window, DOWN_FORWARD, ken_crazy_kick_1_chain_windows, 0u, false, ignored);
		return;
	case 4:
		if (motion_direction_button(my.crazy_kick_1_chain_step, my.crazy_kick_1_chain_window, FORWARD, KICKS, button, ignored_2))
		{
			my.crazy_kick_next = CRAZY_KICK_1;
			cycles(32);
		}
		return;
	case 6:
		if (motion_button(my.crazy_kick_1_chain_step, my.crazy_kick_1_chain_window, KICKS, 24u, button, ignored_2))
		{
			my.crazy_kick_next = CRAZY_KICK_1;
			cycles(16);
			cycles(16);
		}
		return;
	default:
		invalid_jump(ken_crazy_kick_1_chain_table_ADDRESS + (int16_t)offset);
	}
}

/* The second Crazy Kick's follow-up command (forward, down-forward, down, then a kick), by its step (the
   table at 0x086606). */
void ken::crazy_kick_2_chain(void)
{
	uint32_t button = 0, ignored = 0, ignored_2 = 0;

	const uint8_t step = my.crazy_kick_2_chain_step;
	const uint16_t offset = ken_crazy_kick_2_chain_table[step / 2u];
	cycles(44);
	switch (step)
	{
	case 0:
		motion_direction(my.crazy_kick_2_chain_step, my.crazy_kick_2_chain_window, FORWARD, ken_crazy_kick_2_chain_windows, 0u, true, ignored);
		return;
	case 2:
		motion_direction(my.crazy_kick_2_chain_step, my.crazy_kick_2_chain_window, DOWN_FORWARD, ken_crazy_kick_2_chain_windows, 0u, false, ignored);
		return;
	case 4:
		if (motion_direction_button(my.crazy_kick_2_chain_step, my.crazy_kick_2_chain_window, DOWN, KICKS, button, ignored_2))
		{
			my.crazy_kick_next = CRAZY_KICK_2;
			cycles(32);
		}
		return;
	case 6:
		if (motion_button(my.crazy_kick_2_chain_step, my.crazy_kick_2_chain_window, KICKS, 24u, button, ignored_2))
		{
			my.crazy_kick_next = CRAZY_KICK_2;
			cycles(16);
			cycles(16);
		}
		return;
	default:
		invalid_jump(ken_crazy_kick_2_chain_table_ADDRESS + (int16_t)offset);
	}
}

/* A move's voice: sound 'sound_p1' for player 1 ('sound_p2' for player 2), panned by his facing, with
   'third' (sound_req_post) for the object 'kept_pointer'. Between the original's sound_req_save and
   sound_request_restore, the same in its four places (the CPU's fireball has its own, its test 4 cycles
   shorter). */
void ken::voice_post(uint16_t sound_p1, uint16_t sound_p2, uint32_t third, uint32_t kept_pointer)
{
	uint16_t sound_id = sound_p1;
	cycles((player->index == PLAYER_1) ? 34 : 32);
	if (player->index != PLAYER_1)
	{
		sound_id = sound_p2;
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
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
}

/* The Hadouken by its substate (the table at 0x0867F2): its start, its fireball and its recovery. 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_loader' the
   animation loader entry, the fireball's object on the way (the original's A4). */
void ken::hadouken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case HADOUKEN_START:
		ken(p_player).hadouken_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case HADOUKEN_FIREBALL:
		ken(p_player).hadouken_projectile(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case HADOUKEN_RECOVER:
		hadouken_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Hadouken's start: its animation (group 0x4C) by its strength (3 further for a special_id other than
   the Hadouken's, which never comes here). 'anim_group' the animation group handed to set_animation (the original's
   D1). */
void ken::hadouken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;

	player->substate += 2u;
	uint32_t anim_index = my.hadouken_strength >> 1;
	cycles((my.special_id == HADOUKEN) ? 58 : 56);
	if (my.special_id != HADOUKEN)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	anim_group = 0x4Cu;
	cycles(14);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Hadouken's fireball: animates until the animation's end, then moves on and launches it (type 0x00,
   of his Hadouken's strength, owned by him) where there is room for it (obj4_alloc), with its voice;
   either way the recovery's time (ken_player_anim_timer_load). 'frame_word' the frame word the animation advance
   leaves, the sound request's first word kept across it (the original's D1). 'loader_facing' the sound pan kept,
   then the special id in its low byte (the original's D2). 'anim_record' the animation record, then the recovery's
   timer record ken_player_anim_timer_load hands back (the original's A0). 'p_object' the fireball where one was
   allocated (the original's A4). */
void ken::hadouken_projectile(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_object = object;
		return;
	}
	player->substate += 2u;
	uint32_t free_list_top = 0;
	bool none_free = false;
	cycles(34);
	obj4_alloc(free_list_top, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_HADOUKEN_00;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		object->variant = my.hadouken_strength;
		cycles(154);
		sound_req_save(frame_word, loader_facing, third, 0u, address_of(object));
		voice_post(0x66u, 0x13Cu, 0x1500078u, address_of(object));
		uint32_t ignored = 0;
		cycles(18);
		sound_request_restore(frame_word, loader_facing, third, ignored, object.address);
	}
	set_low_byte(loader_facing, my.special_id);
	cycles(32);
	anim_record = ken_player_anim_timer_load();
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = object;
}

/* The Hadouken's recovery: animates while its time (speed_select_timer's high byte) counts down, then
   back to neutral. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'loader_facing' the facing byte the animation loader leaves, cleared for the return to neutral
   (the original's D2). */
void ken::hadouken_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t left = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | (((left - 1u) & 0xFFu) << 8u);
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	loader_facing = 0u;
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Shoryuken by its substate (the table at 0x0868AC): its start, the lift-off, the rise, the fall to
   the floor, the landing and its end. The heavy one trails images of him (spawn_player_trail_50). 'frame_word' the
   frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void ken::shoryuken(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_shoryuken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHORYUKEN_START:
		shoryuken_start(frame_word, loader_facing, frames_left, anim_record, anim_loader, p_player);
		return;
	case SHORYUKEN_LIFT_OFF:
		ken(p_player).shoryuken_takeoff(frame_word, anim_record, anim_loader);
		return;
	case SHORYUKEN_RISE:
		ken(p_player).shoryuken_rise(frame_word, anim_record, anim_loader);
		return;
	case SHORYUKEN_FALL:
		ken(p_player).shoryuken_fall(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHORYUKEN_LANDED:
		anim::high_byte_advance_or_substate_step(p_player, frame_word, anim_record);
		return;
	case SHORYUKEN_END:
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(ken_shoryuken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shoryuken's start: its voice, its motion by its strength (the four tables) and its animation (group
   0x4E); the heavy one may start the opponent's block (opponent_block_check). 'anim_group' the animation group, the
   sound request's first word kept across it (the original's D1). 'loader_facing' the facing byte the animation
   loader leaves, the sound pan on the way (the original's D2). 'third' the sound request's third longword (the
   original's D3). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the
   animation loader entry, handed back (the original's A4). */
void ken::shoryuken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool negative = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	player->substate += 2u;
	cycles(34);
	sound_req_save(anim_group, loader_facing, third, 0u, anim_loader);
	third = 0x1800054u;
	ken(player).voice_post(0x65u, 0x13Bu, third, anim_loader);
	cycles(18);
	sound_request_restore(ignored, loader_facing, third, ignored_2, ignored_3);
	const uint16_t strength_x4 = (uint16_t)((uint32_t)player->ken.shoryuken_strength << 2);
	player->vel_x = ken_shoryuken_start_data[strength_x4 / 2u];
	player->accel_x = ken_shoryuken_start_accel_x[strength_x4 / 2u];
	player->vel_y = ken_shoryuken_start_vel_y[strength_x4 / 2u];
	player->accel_y = ken_shoryuken_start_accel_y[strength_x4 / 2u];
	uint32_t anim_index = ((strength_x4 & ~0xFFu) | player->ken.shoryuken_strength) >> 1;
	anim_group = 0x4Eu;
	cycles(164);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles((player->ken.shoryuken_strength != STRENGTH_HEAVY) ? 26 : 24);
	if (player->ken.shoryuken_strength != STRENGTH_HEAVY)
	{
		cycles(16);
		return;
	}
	cycles(10);
	p_player = player;
	opponent_block_check(anim_group, loader_facing, third, anim_loader, anim_record, p_player);
}

/* The heavy Shoryuken's trail of images (spawn_player_trail_50), after the animation's advance. 'trail_object' the
   trail image spawned, the animation loader entry on the way in (the original's A4). */
void ken::shoryuken_trail(uint32_t &new_free_sp, uint32_t &trail_object)
{
	cycles((my.shoryuken_strength != STRENGTH_HEAVY) ? 26 : 24);
	if (my.shoryuken_strength != STRENGTH_HEAVY)
	{
		cycles(16);
		return;
	}
	cycles(12);
	spawn_player_trail_50(player, new_free_sp, trail_object);
}

/* The Shoryuken's lift-off: in the air from the animation's frame of 0; animates; its trail. 'anim_loader' the
   animation loader entry, the trail's object on the way out (the original's A4). */
void ken::shoryuken_takeoff(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(10);
	shoryuken_trail(anim_record, anim_loader);
}

/* The Shoryuken's rise: moving (ken_integrate_motion; facing left with its x motion turned for it) until its
   x speed goes negative, then straight up from there; animates; its trail. 'anim_loader' the animation loader entry,
   the trail's object on the way out (the original's A4). */
void ken::shoryuken_rise(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(player->vel_x < 0 ? 22 : 20);
	if (player->vel_x < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		player->substate += 2u;
		cycles(66);
	}
	else
	{
		cycles((player->facing == FACING_LEFT) ? 22 : 20);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(50);
			ken_integrate_motion();
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		else
		{
			cycles(18);
			ken_integrate_motion();
			cycles(10);
		}
		cycles(18);
	}
	anim::advance(player, frame_slot, anim_record);
	cycles(10);
	shoryuken_trail(anim_record, anim_loader);
}

/* The Shoryuken's fall: moving, and falling, until it is on the floor (floor_clamp), then landed with its
   sound and its landing's animation (3 on, by its strength); else it animates, with its trail. 'frame_word' the
   floor gap floor_clamp leaves, the sound's first word, then the animation group or the frame word (the original's
   D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader
   entry, handed back (the original's A4). */
void ken::shoryuken_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	ken_integrate_motion();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool airborne = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, airborne);
		cycles(!airborne ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			player->air_state = 0u;
			cycles(50);
			sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
			uint32_t anim_index = (uint8_t)((my.shoryuken_strength >> 1) + 3u);
			bool negative = false;
			frame_word = 0x4Eu;
			cycles(46);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(10);
	shoryuken_trail(anim_record, anim_loader);
}

/* The Shoryureppa by its substate (the table at 0x086A0A): its start (the super's effect), the wait for
   the button's release, then two Shoryuken: each lift-off, rise and fall, the second from the first's
   landing, its landing and its end. 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way
   (the original's D2). 'frames_left' the third register the helpers below leave (the original's D3). 'anim_record'
   the animation record the advance goes on to (the original's A0). */
void ken::shoryureppa(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_shoryureppa_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHORYUREPPA_START:
		ken(p_player).shoryureppa_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHORYUREPPA_RELEASE:
		ken(p_player).shoryureppa_release(frame_word, loader_facing, frames_left, anim_loader);
		return;
	case SHORYUREPPA_LIFT_OFF:
		rising_move_lift_off(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case SHORYUREPPA_RISE:
		ken(p_player).shoryureppa_rise(frame_word, anim_record);
		return;
	case SHORYUREPPA_FALL:
		ken(p_player).shoryureppa_fall(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case SHORYUREPPA_SECOND:
		ken(p_player).shoryureppa_second(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SHORYUREPPA_SECOND_LIFT_OFF:
		rising_move_lift_off(p_player, frame_word, anim_record);
		return;
	case SHORYUREPPA_SECOND_RISE:
		ken(p_player).shoryureppa_second_rise(frame_word, anim_record);
		return;
	case SHORYUREPPA_SECOND_FALL:
		ken(p_player).shoryureppa_second_fall(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SHORYUREPPA_LANDED:
		anim::high_byte_advance_or_substate_step(p_player, frame_word, anim_record);    /* (the original has its own copy) */
		return;
	case SHORYUREPPA_END:
		cycles(10);
		return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(ken_shoryureppa_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shoryureppa's start: 8 frames of his own hit freeze and 0xA of the target's, its motion (0x800
   forward, 0x400 up), locked, the super's effect (super_effect_start) and its animation (6 of group 0x4E).
   The player's and the CPU's (the original's two copies). 'anim_group' the super effect's sound word, then the
   animation group (the original's D1). */
void ken::shoryureppa_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->hitfreeze_self = 8u;
	player->hitfreeze_target = 0xAu;
	player->vel_x = 0x800;
	player->vel_y = 0x400;
	player->accel_x = 0x80;
	player->accel_y = 0xA0;
	player->action_lock = 1u;
	cycles(148);
	super_effect_start(player, anim_group, loader_facing, third, anim_loader);
	uint32_t anim_index = 6u;
	bool negative = false;
	anim_group = 0x4Eu;
	cycles(18);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Shoryureppa's wait: once the hold gate opens, unlocked, his trails on, and its voice. The player's
   and the CPU's (the original's two copies). 'kept_pointer' the caller's pointer kept across the sound request (the
   original's A4). */
void ken::shoryureppa_release(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate == 0u)
	{
		player->substate += 2u;
		player->action_lock = 0u;
		player->sprite_trails = 1u;
		cycles(66);
		sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
		voice_post(0x65u, 0x13Bu, 0x1800054u, kept_pointer);
		uint32_t ignored = 0;
		cycles(18);
		sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
	}
	cycles(16);
}

/* A Shoryureppa's first rise: moving (facing left with its x motion turned for it) until its x speed goes
   negative, then straight up from there; animates. The player's and the CPU's (the original's two copies,
   their moves ken_integrate_motion and move_integrate_ad28_c, the same C). 'frame_word' the frame word of the record
   the advance left (the original's D1). 'anim_record' the animation record the advance went on to (the original's
   A0). */
void ken::shoryureppa_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(player->vel_x < 0 ? 22 : 20);
	if (player->vel_x < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		player->substate += 2u;
		cycles(58);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(50);
		ken_integrate_motion();
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	else
	{
		cycles(18);
		ken_integrate_motion();
		cycles(10);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* A Shoryureppa's first fall: moving until it is on the floor (floor_clamp), then landed with its sound
   and the second Shoryuken's jump (0xC00 forward, 0xA00 up) and animation (9 of group 0x4E); else it
   animates. The player's and the CPU's (the original's two copies, as shoryureppa_rise's). 'frame_word' the floor
   gap floor_clamp leaves, the sound's first word, then the animation group or the frame word (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader
   entry, handed back (the original's A4). */
void ken::shoryureppa_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	ken_integrate_motion();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	uint32_t ignored = 0, scratch = 0;
	bool airborne = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles(!airborne ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	cycles(50);
	sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
	player->vel_x = 0xC00;
	player->vel_y = 0xA00;
	player->accel_x = 0x78;
	player->accel_y = 0x60;
	uint32_t anim_index = 9u;
	bool negative = false;
	frame_word = 0x4Eu;
	cycles(82);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The Shoryureppa's second start: at the animation's end (its high byte negative), the second
   Shoryuken's animation (7 of group 0x4E); else it animates. The player's and the CPU's (the original's
   two copies). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the
   animation loader entry set_animation leaves (the original's A4). */
void ken::shoryureppa_second(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int8_t)(uint8_t)(player->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(uint8_t)(player->anim_frame >> 8u) >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t anim_index = 7u;
	uint32_t new_loader = 0;
	bool negative = false;
	frame_word = 0x4Eu;
	cycles(34);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	anim_loader = new_loader;
}

/* The Shoryureppa's second rise, as its first (shoryureppa_rise; the original charges its turned branch's
   last two counts as one). 'frame_word' the frame word of the record the advance left (the original's D1).
   'anim_record' the animation record the advance went on to (the original's A0). */
void ken::shoryureppa_second_rise(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(player->vel_x < 0 ? 22 : 20);
	if (player->vel_x < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		player->substate += 2u;
		cycles(58);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		cycles(18);
		ken_integrate_motion();
		cycles(10);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(50);
	ken_integrate_motion();
	player->vel_x = 0u - player->vel_x;
	player->accel_x = 0u - player->accel_x;
	cycles(42);
	anim::advance(player, frame_word, anim_record);
}

/* The Shoryureppa's second fall: moving until it is on the floor (floor_clamp), then landed (animation 8
   of group 0x4E, no sound); else it animates. 'frame_word' the floor gap floor_clamp leaves, then the frame word
   the animation advance leaves or the animation group (the original's D1). 'anim_record' the animation record the
   advance goes on to (the original's A0). 'anim_loader' the animation loader entry set_animation leaves (the
   original's A4). */
void ken::shoryureppa_second_fall(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	ken_integrate_motion();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	uint32_t ignored = 0, scratch = 0;
	bool airborne = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles(!airborne ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->air_state = 0u;
	uint32_t anim_index = 8u;
	uint32_t new_loader = 0;
	bool negative = false;
	frame_word = 0x4Eu;
	cycles(50);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	anim_loader = new_loader;
}

/* The Tatsumaki Senpukyaku by its substate: in the air (the table at 0x086BEC: its start, the spin until it
   lands, the recovery), or from the ground (the table at 0x086D10: its start, the rise, the spin, the
   landing). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's
   D1). 'frames_left' the third register the helpers below leave (the original's D3). 'anim_record' the animation
   record the advance goes on to (the original's A0). */
void ken::tatsumaki(uint16_t special_id, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->ken.tatsumaki_in_air == 0u) ? 22 : 24);
	if (p_player->ken.tatsumaki_in_air != 0u)
	{
		const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
		set_low_word(frame_word, ken_tatsumaki_table[(int16_t)substate / 2]);
		cycles(40);
		switch (substate)
		{
		case AIR_TATSUMAKI_START:
			frame_word = air_tatsumaki_start(substate, loader_facing, frames_left, anim_record, anim_loader, p_player);
			return;
		case AIR_TATSUMAKI_SPIN:
			ken(p_player).air_tatsumaki_spin(p_player->ken.tatsumaki_descending, p_player->ken.tatsumaki_frames, frame_word, loader_facing, frames_left, anim_record, anim_loader);
			return;
		case AIR_TATSUMAKI_RECOVER:
			air_tatsumaki_recover(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(ken_tatsumaki_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t substate = (uint16_t)((special_id & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_tatsumaki_substate_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case TATSUMAKI_START:
		ken(p_player).tatsumaki_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case TATSUMAKI_RISE:
		ken(p_player).tatsumaki_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case TATSUMAKI_SPIN:
		ken(p_player).tatsumaki_spin(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case TATSUMAKI_LAND:
		tatsumaki_land(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_tatsumaki_substate_table_ADDRESS + (int16_t)frame_word);
	}
}

/* An air Tatsumaki's push: 'push' forward (backward facing left), turned where he already moves the
   other way. Hands back the push, as a word. The air Tatsumaki's start and the CPU's (the original's two
   copies). */
uint32_t ken::air_tatsumaki_push(uint32_t push)
{
	cycles((player->facing != FACING_LEFT) ? 60 : 58);
	if (player->facing != FACING_LEFT)
	{
		cycles((player->vel_x == 0) ? 22 : 20);
		if (player->vel_x != 0)
		{
			cycles((player->vel_x >= 0) ? 10 : 8);
			if (player->vel_x < 0)
			{
				push = (uint16_t)(0u - push);
				cycles(4);
			}
		}
	}
	else
	{
		push = (uint16_t)(0u - push);
		cycles((player->vel_x == 0) ? 26 : 24);
		if (player->vel_x != 0)
		{
			cycles((player->vel_x < 0) ? 10 : 8);
			if (player->vel_x >= 0)
			{
				push = (uint16_t)(0u - push);
				cycles(14);
			}
		}
	}
	return push;
}

/* The air Tatsumaki's start: rising, and from 0x50 up, it falls slower (0x20); falling, no push, else its
   push by its strength (air_tatsumaki_push); its spins by its strength (speed_select_timer's high byte:
   half the strength, 2 more), friction, its voice, its animation (group 0x50) and the opponent's state's
   step. 'strength_index' the register whose high byte the substate keeps, then the strength (the original's D0).
   'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the animation loader
   entry, handed back (the original's A4). Hands back the animation group, as opponent_block_check leaves it (the
   original's D1). */
uint32_t ken::air_tatsumaki_start(uint16_t strength_index, uint32_t &loader_facing, uint32_t &cleared, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	player->ken.tatsumaki_frames = 0u;
	player->ken.tatsumaki_descending = 0u;
	cycles(player->vel_y < 0 ? 70 : 68);
	if (player->vel_y >= 0)
	{
		cycles(((uint16_t)player->pos_y < 0x50u) ? 26 : 24);
		if ((uint16_t)player->pos_y >= 0x50u)
		{
			player->accel_y = 0x20;
			cycles(16);
		}
	}
	uint32_t push = 0u;
	cycles(player->vel_y < 0 ? 26 : 24);
	if (player->vel_y >= 0)
	{
		strength_index = player->ken.tatsumaki_strength;
		push = ken(player).air_tatsumaki_push(TABLE16(ken_tatsumaki_start_data, strength_index));
	}
	player->vel_x += push;
	const uint16_t strength = (uint16_t)((strength_index & ~0xFFu) | player->ken.tatsumaki_strength);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((((uint8_t)strength >> 1) + 2u & 0xFFu) << 8u);
	cycles(74);
	apply_friction(player);
	cycles(18);
	ken(player).tatsumaki_voice(strength, anim_loader, loader_facing, cleared);
	uint32_t anim_index = (uint8_t)((player->ken.tatsumaki_strength >> 1) + 5u);
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	uint32_t group_word = anim_group;
	p_player = player;
	opponent_block_check(group_word, loader_facing, cleared, anim_loader, anim_record, p_player);
	return group_word;
}

/* An air Tatsumaki's spin until it lands: on the floor (floor_clamp), it lands (the throw lockout at
   random, animation 9 of group 0x50, its sound); else it animates, and at each animation's end its spin's
   sound, and with its spins counted out (speed_select_timer's high byte, below 0) it descends (falling at
   0x50, animation 8); the frames counted. The air Tatsumaki's and the CPU's (the original's two copies,
   but for their fields: 'descending', 'frames'). 'frame_word' the floor gap, the sound's first word, the animation
   group, then the frame word (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the
   sound pan on the way (the original's D2). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ken::air_tatsumaki_spin(uint8_t &descending, uint8_t &frames, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool airborne = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, airborne);
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			player->air_state = 0u;
			cycles(50);
			uint32_t rng_taps = 0;
			bool zero = false;
			const uint32_t random = rng(rng_taps, zero);
			player->throw_lockout = throw_lockout_frames[random & 0xFu];
			frame_word = 0x50u;
			uint32_t anim_index = 9u;
			bool negative = false;
			cycles(68);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			cycles(10);
			sound_req_pair(player, frame_word, loader_facing, third, anim_loader);
			return;
		}
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((descending != 0u) ? 22 : 20);
	if (descending == 0u)
	{
		cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
		if ((int16_t)player->anim_frame < 0)
		{
			frame_word = 0x1040048u;
			cycles(30);
			sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
			const uint8_t spins_left = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
			player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins_left & 0xFFu) << 8u);
			cycles((int8_t)spins_left >= 0 ? 26 : 24);
			if ((int8_t)spins_left < 0)
			{
				player->accel_y = 0x50;
				descending = 1u;
				uint32_t anim_index = 8u;
				bool negative = false;
				frame_word = 0x50u;
				cycles(50);
				set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
				return;
			}
		}
	}
	frames++;
	cycles(32);
}

/* The air Tatsumaki's recovery: its sound while it spun fewer than 0x1A frames; animates, back to neutral
   at the animation's end. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way
   (the original's D1). */
void ken::air_tatsumaki_recover(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int8_t)p_player->ken.tatsumaki_frames >= 0x1A ? 26 : 24);
	if ((int8_t)p_player->ken.tatsumaki_frames < 0x1A)
	{
		cycles(18);
		sound_req_by_player_index(p_player, frame_word, loader_facing, frames_left, anim_loader);
	}
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Tatsumaki's start from the ground: its voice, its spins by its strength (speed_select_timer's high
   byte: half the strength, 2 more), its push forward by its strength (the table), its jump (0x400 up,
   falling at 0x60, in the air) and its animation (0 of group 0x50). 'anim_group' the voice's strength, then the
   animation group (the original's D1). 'third' the sound request's third longword (the original's D3). 'anim_loader'
   the animation loader entry, handed back (the original's A4). */
void ken::tatsumaki_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(34);
	tatsumaki_voice(anim_group, anim_loader, loader_facing, third);
	const uint8_t strength = my.tatsumaki_strength;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((strength >> 1) + 2u & 0xFFu) << 8u);
	player->vel_x = ken_tatsumaki_start_b_vel_x[(int16_t)(int8_t)strength / 2];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 104 : 102);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0x400;
	player->accel_y = 0x60;
	player->pos_y_frac = 0u;
	player->air_state = 1u;
	uint32_t anim_index = 0u;
	bool negative = false;
	anim_group = 0x50u;
	cycles(82);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Tatsumaki's rise: moving until it falls (its y speed negative), then the spin's animation (2 further
   by its strength, group 0x50). 'frame_word' the frame word the animation advance leaves, or the spin's animation
   group (the original's D1). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry set_animation leaves (the original's A4). */
void ken::tatsumaki_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	ken_integrate_motion();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t anim_index = (uint8_t)((my.tatsumaki_strength >> 1) + 2u);
	uint32_t new_loader = 0;
	bool negative = false;
	frame_word = 0x50u;
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	anim_loader = new_loader;
}

/* The Tatsumaki's landing: moving until it is on the floor (floor_clamp), animating; there, on the
   ground, the throw lockout at random, and back to neutral. 'frame_word' the floor gap, the random taps, then the
   frame word (the original's D1). 'loader_facing' the facing byte the animation loader leaves, cleared for the
   return to neutral (the original's D2). 'anim_record' the animation record the advance goes on to (the original's
   A0). */
void ken::tatsumaki_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	player_methods(player).ken_integrate_motion();
	uint32_t ignored = 0, scratch = 0;
	bool airborne = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles((!airborne) ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->air_state = 0u;
	bool zero = false;
	cycles(34);
	const uint32_t random = rng(frame_word, zero);
	player->throw_lockout = throw_lockout_frames[random & 0xFu];
	cycles(54);
	loader_facing = 0u;
	p_player = player;
	player_return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
}

/* The Tatsumaki's voice: sound 0x67 (0x13D for player 2), panned by his facing, between a save and a
   restore of the sound registers. 'strength' the sound request's first word, saved (the original's D1).
   'kept_pointer' the caller's pointer, saved (the original's A4). 'third' the sound request's third longword, left
   at the voice's (the original's D3). */
void ken::tatsumaki_voice(uint32_t strength, uint32_t kept_pointer, uint32_t &sound_pan, uint32_t &third)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	cycles(18);
	sound_req_save(strength, sound_pan, third, 0u, kept_pointer);
	const uint32_t voice_third = 0x180004Cu;
	voice_post(0x67u, 0x13Du, voice_third, kept_pointer);
	cycles(10);
	third = voice_third;
	sound_request_restore(ignored, sound_pan, third, ignored_2, ignored_3);
}

/* His win pose (char_dispatch_g_substate5 row 4, the dc.l $00086E1A) by its state variant (the table at
   0x086E26): its start, then its animation and, after the final fight's last round, the walk to the
   final win's object, its pose and the idle. 'state_index' the register whose high byte the table index keeps (the
   original's D0). 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the
   animation loader entry, handed back (the original's A4). */
void ken::win_pose(uint16_t state_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t state_variant = (uint16_t)((state_index & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, ken_substate5_table[state_variant / 2u]);
	cycles(40);
	switch (state_variant)
	{
	case WIN_POSE_START:
		win_pose_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case WIN_POSE_ANIMATE:
		win_pose_animate(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case WIN_POSE_FINAL:
		win_pose_final(frame_word, loader_facing, anim_loader, anim_record);
		return;
	case WIN_POSE_WALK:
		frame_word = win_pose_walk(anim_record);
		return;
	case WIN_POSE_IDLE:
		cycles(16);
		return;
	default:
		invalid_jump(ken_substate5_table_ADDRESS + (int16_t)frame_word);
	}
}

/* One of his two win poses at random: animation 1 where the bit of 'mask' a random number picks is set,
   else 0. */
uint32_t ken::win_pose_pick(uint32_t mask)
{
	uint32_t rng_taps = 0;
	bool zero = false;

	cycles(18);
	const uint32_t random = rng(rng_taps, zero);
	const uint32_t bit = shl32(1u, (int)((uint8_t)random & 0xFu));
	cycles((mask & bit) == 0u ? 32 : 30);
	if ((mask & bit) != 0u)
	{
		cycles(4);
		return 1u;
	}
	return 0u;
}

/* The win pose's start, once the slowdown is over: the knockdown latched, facing as latched, the win pose
   begun, and its animation (group 0x52) at random by a mask of the rounds won (0x1082 for his first, else
   0xEF7D); in the linked game by 0x5555, or the first where linked_pose_forced. A copy of ryu::win_pose_start
   but for that pose (the same C, at its own addresses). 'anim_group' the animation group handed to set_animation
   (the original's D1). 'pose_mask' the win poses' mask, then the facing byte the animation loader leaves (the
   original's D2). */
void ken::win_pose_start(uint32_t &anim_group, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((slowdown != 0u) ? 22 : 20);
	if (slowdown != 0u)
	{
		cycles(16);
		return;
	}
	player->state_variant += 2u;
	player->knockdown_latch = 1u;
	player->facing = player->facing_latch;
	win_pose_begun = 1u;
	set_low_word(pose_mask, 0x5555u);
	uint32_t anim_index = 0u;
	cycles((net_link_active == 0u) ? 98 : 96);
	if (net_link_active == 0u)
	{
		set_low_word(pose_mask, 0x1082u);
		cycles((player->rounds_won == 1u) ? 34 : 32);
		if (player->rounds_won != 1u)
		{
			set_low_word(pose_mask, 0xEF7Du);
			cycles(8);
		}
		anim_index = win_pose_pick(pose_mask);
	}
	else
	{
		cycles((linked_pose_forced == 0u) ? 22 : 20);
		if (linked_pose_forced == 0u)
			anim_index = win_pose_pick(pose_mask);
		else
		{
			anim_index = 0u;
			cycles(14);
		}
	}
	anim_group = 0x52u;
	bool negative = false;
	cycles(14);
	set_animation(player, anim_index, anim_group, pose_mask, anim_record, anim_loader, negative);
}

/* The win pose's animation; after his second round won in the final fight, at the scene's cue 2, the final
   win's object (OBJ_PLAYER_EFFECT_25, variant 9: its address kept in cpu_threat_object's high word) where
   there is room for it, the player turned toward the screen's 0xC0 and animation 0 of group 0x54. 'anim_word' the
   advance's frame word, or the group of the animation started (the original's D1). 'loader_facing' the low byte the
   animation's loader leaves (the original's D2). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'effect' the final win's object, then the animation loader entry set_animation leaves (the
   original's A4). */
void ken::win_pose_animate(uint32_t &anim_word, uint32_t &loader_facing, uint32_t &anim_record, ram_ref<struct object> effect)
{
	cycles((player->rounds_won != 2u) ? 26 : 24);
	if (player->rounds_won != 2u)
	{
		cycles(10);
		anim::advance(player, anim_word, anim_record);
		return;
	}
	cycles((ladder_final_fight == 0u) ? 22 : 20);
	if (ladder_final_fight == 0u)
	{
		cycles(10);
		anim::advance(player, anim_word, anim_record);
		return;
	}
	cycles((scene_cue == 2u) ? 26 : 24);
	if (scene_cue != 2u)
	{
		cycles(10);
		anim::advance(player, anim_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	uint32_t new_free_sp = 0;
	bool none_free = false;
	cycles(34);
	obj8_alloc(new_free_sp, effect.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		effect->active = 1u;
		effect->obj_type = OBJ_PLAYER_EFFECT_25;
		effect->variant = 9u;
		my.cpu_threat_object = (my.cpu_threat_object & 0xFFFFu) | ((address_of(effect) & 0xFFFFu) << 16u);
		cycles(60);
	}
	const uint16_t centre = (uint16_t)(screen_x + 0xC0u);
	player->facing = FACING_LEFT;
	player->facing_latch = 0u;
	const uint16_t pos_x = player->pos_x;
	cycles((centre < pos_x) ? 74 : 72);
	if (pos_x <= centre)
	{
		player->facing = FACING_RIGHT;
		player->facing_latch = 1u;
		cycles(32);
	}
	uint32_t anim_index = 0u;
	bool negative = false;
	anim_word = 0x54u;
	cycles(18);
	set_animation(player, anim_index, anim_word, loader_facing, anim_record, effect.address, negative);
}

/* The final win's pose (WIN_POSE_FINAL): at the animation's end, the walk's animation (0 of group 0); else it
   animates. 'frame_word' the frame word the animation advance leaves, or the group started, the dispatch entry on
   the way (the original's D1). 'anim_loader' the animation loader entry set_animation leaves (the original's A4).
   'anim_record' the animation record the advance or set_animation leaves (the original's A0). */
void ken::win_pose_final(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_loader, uint32_t &anim_record)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->state_variant += 2u;
	uint32_t anim_index = 0u;
	uint32_t new_loader = 0;
	bool negative = false;
	frame_word = 0u;
	cycles(34);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, new_loader, negative);
	anim_loader = new_loader;
}

/* The walk to the final win's object (WIN_POSE_WALK): 2 a frame his way until within 0x30 of it, then the idle;
   else it animates. 'walk_step' the walk's step across, then the advance's frame word (the original's D1).
   'anim_record' the animation record the advance went on to (the original's A0). */
uint32_t ken::win_pose_walk(uint32_t &anim_record)
{
	uint32_t walk_step = 2u;
	cycles((player->facing != FACING_LEFT) ? 26 : 24);
	if (player->facing == FACING_LEFT)
	{
		walk_step = (uint16_t)(0u - walk_step);
		cycles(4);
	}
	player->pos_x += walk_step;
	const uint16_t gap = (uint16_t)(mem_read16((int16_t)(uint16_t)(my.cpu_threat_object >> 16u) + 6u) - player->pos_x + 0x30u);
	cycles((gap < 0x60u) ? 78 : 76);
	if (gap < 0x60u)
	{
		player->state_variant += 2u;
		cycles(16);
		cycles(16);    /* (the idle's) */
		return walk_step;
	}
	cycles(10);
	anim::advance(player, walk_step, anim_record);
	return walk_step;
}

/* The CPU's Ken's moves (cpu_ai's row for him): while the hit freeze lasts it counts it down, a hit landed
   (cpu_hit_landed); else ken_cpu_attack. */
void ken::cpu_hitfreeze_gate(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter == 0u)
	{
		ken_cpu_attack(char_x4, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	p_player->hitfreeze_counter--;
	p_player->ken.cpu_hit_landed = 1u;
	cycles(48);
}

/* The CPU's jumping kick's throw (entry 4 of ken_cpu_attack's table at 0x0AC442), by its
   substate (the table at 0x0AC454): as the player's (jump_throw), the neutral picked by the CPU at its
   end. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). */
void ken::cpu_jump_throw(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_jump_throw_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case JUMP_THROW_START:
		anim_loader = ken(p_player).cpu_jump_throw_start(frame_word, loader_facing, anim_record);
		return;
	case JUMP_THROW_AIR:
		ken(p_player).cpu_jump_throw_air(frame_word, loader_facing, third, damage, anim_record, anim_loader);
		return;
	case JUMP_THROW_FALL:
		cpu_jump_throw_fall(frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case JUMP_THROW_SLIDE:
		ken(p_player).jump_throw_slide(frame_word, loader_facing, third, damage, anim_record, anim_loader);
		return;
	case JUMP_THROW_GROUND:
		ken(p_player).jump_throw_ground(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case JUMP_THROW_END:
		cpu_jump_throw_end(frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_jump_throw_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's throw's start: its special on, 8 frames of hit freeze, facing the way he moves (if he does),
   and its animation (6 of group 0x4A). 'group_out' the animation group started, in its low word (the original's D1). */
uint32_t ken::cpu_jump_throw_start(uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->substate += 2u;
	player->cpu_special_active = 1u;
	player->hitfreeze_counter = 8u;
	cycles((player->vel_x == 0) ? 70 : 68);
	if (player->vel_x != 0)
	{
		cycles(player->vel_x < 0 ? 22 : 20);
		if (player->vel_x < 0)
		{
			player->facing = FACING_RIGHT;
			cycles(16);
		}
		else
		{
			player->facing = FACING_LEFT;
			cycles(26);
		}
	}
	uint32_t anim_group = 0x4Au;
	uint32_t anim_index = 6u;
	uint32_t anim_loader = 0;
	bool negative = false;
	cycles(26);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(group_out, anim_group);
	return anim_loader;
}

/* The CPU's throw in the air, as the player's (jump_throw_air), its A0 A0 but for the hit's. 'frame_word' the frame
   word the animation advance leaves, the dispatch entry on the way (the original's D1). 'anim_record' the animation
   record the advance goes on to (the original's A0). 'effect_object' the landing dust's object, the sound request's
   kept pointer on the way (the original's A4). */
void ken::cpu_jump_throw_air(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &effect_object)
{
	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cpu_jump_throw_air_frame(frame_word, frame_word, sound_pan, third, damage, anim_record, effect_object);
		return;
	}
	uint32_t ignored = 0;
	uint32_t scratch = 0;
	bool zero = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cpu_jump_throw_air_frame(frame_word, frame_word, sound_pan, third, damage, anim_record, effect_object);
		return;
	}
	player->air_state = 0u;
	cycles(34);
	sound_req_pair(player, frame_word, sound_pan, third, effect_object);
	cycles(20);
	camera_shake_spawn_8_frames(anim_record, effect_object);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		player->substate = JUMP_THROW_SLIDE;
		player->vel_x = 0x400;
		player->vel_y = 0;
		player->accel_x = 0;
		player->accel_y = 0;
		cycles((player->facing == FACING_LEFT) ? 102 : 100);
		if (player->facing != FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	cycles((int8_t)frame >= 0 ? 10 : 12);
	if ((int8_t)frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	frame_word = ken_throw_hit(sound_pan, third, damage, anim_record, effect_object);
}

/* The CPU's throw in the air at the animation's frame, as the player's (jump_throw_air_frame), its A0
   A0 but for the hit's (a local). The original's two copies. 'frame_word' the frame word handed to the animation
   advance (the original's D1). 'anim_group' the frame word the advance leaves, or the animation group started (the
   original's D1). 'loader_facing' the sound's pan, then the hit class, then the facing the loader leaves (the
   original's D2). 'third' the sound request's third longword (the original's D3). 'anim_record' the animation record
   the advance goes on to (the original's A0). 'anim_loader' the hit's effect object, then the animation loader entry
   (the original's A4). */
void ken::cpu_jump_throw_air_frame(uint32_t frame_word, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int8_t)(uint8_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int8_t)(uint8_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim_group = frame_word;
		anim::advance(player, anim_group, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t facing = 0x13E0068u;    /* (the sound, then the facing in its low byte) */
	set_low_word(third, 0x80u);
	cycles(54);
	sound_req_object_panned(address_of(player), facing, loader_facing, third, anim_loader);
	set_low_byte(facing, player->facing);
	facing ^= 1u;
	player->facing = facing;
	player->facing_latch = facing;
	loader_facing = 0xBu;
	uint32_t threshold_table = 0;
	cycles(70);
	hit_apply(0u, facing, loader_facing, damage, threshold_table, anim_loader);
	set_low_word(facing, 0x4Au);
	uint32_t anim_index = 7u;
	bool negative = false;
	cycles(26);
	anim_group = facing;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The CPU's fall after the throw in the air (with friction): on landing, his defence and special off, its
   sound and the neutral picked by the CPU (cpu_neutral_pick); else it animates. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). */
void ken::cpu_jump_throw_fall(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	apply_friction(player);
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	uint32_t ignored = 0;
	uint32_t scratch = 0;
	bool zero = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->air_state = 0u;
	player->ai_defense_flag = 0u;
	player->cpu_special_active = 0u;
	cycles(66);
	sound_req_pair(player, frame_word, sound_pan, third, kept_pointer);
	cycles(10);
	p_player = player;
	cpu_neutral_pick(frame_word, sound_pan, third, overlap_flag, kept_pointer, anim_record, p_player);
}

/* The CPU's throw's end: at the animation's end, his defence and special off and the neutral picked by
   the CPU; else it animates. 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way
   (the original's D2). */
void ken::cpu_jump_throw_end(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
		return;
	}
	p_player->ai_defense_flag = 0u;
	p_player->cpu_special_active = 0u;
	cycles(42);
	loader_facing = 0u;
	cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The CPU's standing punch (entry 0 of ken_cpu_stand's table at 0x0AC5B0) by its strength (the
   table at 0x0AC5C0): light, medium or heavy. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). */
void ken::cpu_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, ken_cpu_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_punch_light(strength, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_punch_strong(strength, ken_cpu_kick_heavy_table, ken_cpu_kick_heavy_table_ADDRESS, 2u, 0x1Fu, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_punch_strong(strength, ken_cpu_punch_strong_table, ken_cpu_punch_strong_table_ADDRESS, 4u, 0x29u, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's light punch by its substate (the table at 0x0AC5D2): its start (cpu_light_punch_start)
   and the plain normal's animation (ken_cpu_normal_animate). 'frame_word' the frame word the animation advance
   leaves, the dispatch entry on the way (the original's D1). 'sound_third' the sound request's third longword (the
   original's D3). 'hit_offset_x' the hit effect's x offset handed to the hit helpers (the original's D4). */
void ken::cpu_punch_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_punch_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = cpu_light_punch_start(p_player, frame_word, loader_facing, sound_third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		ken_cpu_normal_animate(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_punch_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's medium or heavy punch by its substate (its table, at 0x0AC63C or 0x0AC710: the original's two
   copies, but for their numbers): its start (cpu_punch_start at 'near_step' by 'range'), the plain
   normal's animation, and the throw: its turn (player_turn_flip_start), its hit (throw_hit) and the turn
   back to the CPU's neutral. 'frame_word' the frame word the animation advance leaves (the dispatch table's entry on
   the way) (the original's D1). 'loader_facing' the facing set_animation's loader leaves, the sound request's pan on
   the way (the original's D2). 'sound_third' the sound request's third longword (the original's D3). 'hit_offset_x'
   the hit effect's x offset handed to the hit helpers (the original's D4). 'anim_record' the animation record the
   animation advance leaves (the original's A0). 'anim_loader' the animation loader entry set_animation leaves, the
   sound request's kept value on the way (the original's A4). */
void ken::cpu_punch_strong(uint16_t strength, const uint16_t *table, uint32_t table_address, uint8_t near_step, uint16_t range, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		ken(p_player).cpu_punch_start(near_step, range, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		ken_cpu_normal_animate(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case CPU_THROW_TURN:
		anim_loader = player_turn_flip_start(p_player, frame_word, loader_facing, anim_record);
		return;
	case CPU_THROW_HIT:
		ken(p_player).throw_hit(frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader);
		return;
	case CPU_THROW_END:
		cpu_flip_and_pick(frame_word, loader_facing, sound_third, hit_offset_x, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The CPU's medium or heavy punch's start: where he tries a throw (throw_try) and throw_attempt_grounded
   makes one, the throw (STEP_THROW, its turn); else step 'near_step', the next one from 'range' on, its
   animation (group 0x40) and its sound. The original's two copies, but for their numbers. 'anim_group' the animation
   group, the sound request's first word on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record the
   advance goes on to (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ken::cpu_punch_start(uint8_t near_step, uint16_t range, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		uint32_t throw_move = 0u;
		bool zero = false;
		cycles(22);
		throw_attempt_grounded(throw_move, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate = CPU_THROW_TURN;
			player->action_step = STEP_THROW;
			cycles(42);
			anim_loader = player_turn_flip_start(player, anim_group, loader_facing, anim_record);
			return;
		}
	}
	player->substate += 2u;
	player->action_step = near_step;
	cycles((player->x_gap < range) ? 58 : 56);
	if (player->x_gap >= range)
	{
		player->action_step = near_step + 1u;
		cycles(16);
	}
	set_low_word(anim_group, 0x40u);
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(1u, player, anim_group, loader_facing, third, anim_loader);
}

/* The end of the CPU's throws: at the animation's end, turned round, the neutral picked by the CPU
   (cpu_neutral_pick); else it animates. The punches' and the heavy kick's (the original's two copies). 'frame_word'
   the frame word the advance leaves, the turned facing on the way (the original's D1). 'loader_facing' the facing
   byte the animation loader leaves, the sound pan on the way (the original's D2). */
void ken::cpu_flip_and_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		set_low_byte(frame_word, player->facing);
		frame_word ^= 1u;
		player->facing = frame_word;
		player->facing_latch = frame_word;
		cycles(58);
		cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, player);
	}
	p_player = player;
}

/* The CPU's standing kick (entry 2 of ken_cpu_stand's table) by its strength (the table at
   0x0AC76E): light, medium or heavy. 'frame_word' the frame word the animation advance leaves, the dispatch entry on
   the way (the original's D1). */
void ken::cpu_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, ken_cpu_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		cpu_kick_light(strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		cpu_kick_medium(strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		cpu_kick_heavy(strength, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's light kick by its substate (its table): its start (cpu_light_kick_start) and the plain
   normal's animation. 'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the
   original's D1). 'third' the sound request's third longword (the original's D3). 'throw_reach' the throw reach the
   throw helpers leave (the original's D4). */
void ken::cpu_kick_light(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_kick_light_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		anim_loader = cpu_light_kick_start(p_player, frame_word, loader_facing, third, anim_record);
		return;
	case CPU_NORMAL_ANIMATE:
		ken_cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_kick_light_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's medium kick by its substate (the table at 0x0AC7B8): its start, the plain normal's animation,
   and the knee bash's start and frames. 'frame_word' the frame word the animation advance leaves, the dispatch entry
   on the way (the original's D1). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ken::cpu_kick_medium(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_kick_medium_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		cpu_kick_medium_start(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_NORMAL_ANIMATE:
		ken_cpu_normal_animate(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_KNEE_BASH_START:
		anim_loader = cpu_knee_bash_start(frame_word, loader_facing, third, throw_reach, anim_record, p_player);
		return;
	case CPU_KNEE_BASH_MASH:
		cpu_knee_bash_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_kick_medium_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's medium kick's start: where he tries a throw (throw_try) and throw_attempt_grounded makes one,
   the knee bash (STEP_KNEE_BASH); else step 2, 3 at any gap, its animation (group 0x42) and its sound. 'anim_group' the
   animation group, the sound request's first word on the way (the original's D1). 'loader_facing' the facing byte
   the animation loader leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record the
   advance goes on to (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ken::cpu_kick_medium_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		uint32_t throw_move = 3u;
		bool zero = false;
		cycles(22);
		player_methods(player).throw_attempt_grounded(throw_move, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate = CPU_KNEE_BASH_START;
			player->action_step = STEP_KNEE_BASH;
			cycles(42);
			p_player = player;
			anim_loader = cpu_knee_bash_start(anim_group, loader_facing, third, throw_reach, anim_record, p_player);
			return;
		}
	}
	player->substate += 2u;
	player->action_step = 2u;
	cycles((player->x_gap == 0u) ? 54 : 52);
	if (player->x_gap != 0u)
	{
		player->action_step = 3u;
		cycles(16);
	}
	set_low_word(anim_group, 0x42u);
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(38);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(1u, player, anim_group, loader_facing, third, anim_loader);
	p_player = player;
}

/* The CPU's knee bash's start, as the player's (knee_bash_start), but with the animation record set_animation
   leaves kept in 'anim_record'. 'frame_word' the animation group, then the mash count, then the frame word the
   advance leaves (the original's D1). 'third' the sound request's third longword (the original's D3). 'throw_reach'
   the throw reach the throw helpers leave (the original's D4). Hands back the animation loader entry (the
   original's A4). */
uint32_t ken::cpu_knee_bash_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	set_low_word(frame_word, 0x42u);
	uint32_t anim_index = player->action_step;
	uint32_t ignored = 0;
	bool negative = false;
	cycles(54);
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, ignored, negative);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x7800u;
	cycles(42);
	player_methods(player).mash_arm_opponent(0x30u);
	set_low_word(frame_word, 7u);
	cycles(34);
	uint32_t anim_loader = 0;
	anim_loader = player_methods(player).mash_timer(0xCu, frame_word);
	p_player = player;
	cpu_knee_bash_mash(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
	return anim_loader;
}

/* The CPU's knee bash's frames, as the player's (knee_bash_mash), but with the animation record kept in
   'anim_record', and the neutral picked by the CPU (cpu_neutral_pick) at its end. 'frame_word' the frame word the
   animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound pan on the way (the original's D2). 'push_scratch' the push scratch the CPU
   helpers leave (the original's D3). 'overlap_flag' the push overlap flag the CPU helpers leave (the original's D4).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void ken::cpu_knee_bash_mash(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	/* the opponent let go, and the CPU's neutral */
	const auto let_go = [&] {
		set_low_byte(frame_word, player->facing);
		cycles(30);
		player_methods(player).hit_apply_reaction((uint8_t)frame_word);
		cycles(10);
		p_player = player;
		cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
	};

	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer - 1u & 0xFFu) << 8u);
	cycles((timer == 1u) ? 26 : 24);
	if (timer == 1u)
	{
		let_go();
		return;
	}
	cycles(18);
	mash_tick_opponent(player, frame_word, loader_facing, push_scratch, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		let_go();
		return;
	}
	cycles(18);
	player_methods(player).mash_tick_self(frame_word, loader_facing, push_scratch, anim_record, anim_loader, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		player->anim_frames_left = 1u;
		cycles(16);
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->anim_frame &= 0xFF00u;
	set_low_word(loader_facing, 0xAu);
	push_scratch = 2u;
	set_low_word(overlap_flag, 0xFFCDu);
	cycles((player->facing == FACING_LEFT) ? 62 : 60);
	if (player->facing != FACING_LEFT)
	{
		set_low_word(overlap_flag, 0u - overlap_flag);
		cycles(4);
	}
	uint16_t hit = 0x43u;
	uint32_t ko_sounds = 0x111004Du;
	cycles(38);
	frame_word = player_methods(player).hit_apply_ko(hit, ko_sounds, loader_facing, overlap_flag, anim_record, push_scratch, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(10);
		p_player = player;
		cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_player = player;
}

/* The CPU's heavy kick by its substate (the table at 0x0AC956): its start, the stepping kick's animation,
   and the kick throw: its leap (cpu_leap), the wait for its frame (anim::advance_step_at_frame_zero), its hit in
   the air (throw_hit_land, reaction 0xD), its landing (throw_land) and the turn back to the CPU's neutral.
   'frame_word' the frame word the animation advance leaves, the dispatch entry on the way (the original's D1).
   'overlap_flag' the push overlap flag the CPU helpers leave (the original's D4). 'anim_record' the animation record
   the advance goes on to (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's
   A4). */
void ken::cpu_kick_heavy(uint16_t strength, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((strength & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_stand_action_stand_kick_heavy_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_NORMAL_START:
		ken(p_player).cpu_kick_heavy_start(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_NORMAL_ANIMATE:
		cpu_step_kick_animate(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_KICK_THROW_START:
		ken(p_player).cpu_leap(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_WAIT:
		anim::advance_step_at_frame_zero(p_player, frame_word, anim_record);
		return;
	case CPU_KICK_THROW_HIT:
		ken(p_player).throw_hit_land(0xDu, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_LAND:
		ken(p_player).throw_land(frame_word, anim_record, anim_loader);
		return;
	case CPU_KICK_THROW_END:
		cpu_flip_and_pick(frame_word, loader_facing, third, overlap_flag, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(ken_stand_action_stand_kick_heavy_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's kick throw's leap (Ryu's cpu_leap): turned (from facing_saved), 0x480 forward and 0x200 up, falling
   at 0x20, its animation (group 0x42). 'anim_group' the animation group handed to set_animation (the original's
   D1). */
void ken::cpu_leap(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->facing = player->facing_saved;
	player->facing ^= 1u;
	player->vel_x = 0x480;
	player->accel_x = 0;
	cycles((player->facing == FACING_LEFT) ? 110 : 108);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0x200;
	player->accel_y = 0x20;
	uint32_t anim_index = player->action_step;
	bool negative = false;
	anim_group = 0x42u;
	cycles(58);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The CPU's heavy kick's start: where he tries a throw (throw_try) and throw_attempt_grounded makes one,
   the kick throw (STEP_THROW, its leap); else the stepping kick (STEP_STEP_KICK, its body offset on at 0), its
   animation (group 0x42) and its sound. 'anim_group' the animation group, the sound request's first word on the way
   (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'anim_record' the animation record the advance goes on to (the original's A0). 'anim_loader' the
   animation loader entry, handed back (the original's A4). */
void ken::cpu_kick_heavy_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		uint32_t throw_move = 1u;
		bool zero = false;
		cycles(22);
		throw_attempt_grounded(throw_move, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate = CPU_KICK_THROW_START;
			player->action_step = STEP_THROW;
			cycles(42);
			cpu_leap(anim_group, loader_facing, anim_record, anim_loader);
			return;
		}
	}
	player->substate += 2u;
	player->action_step = STEP_STEP_KICK;
	player->body_offset_on = 1u;
	player->body_offset_x = 0u;
	set_low_word(anim_group, 0x42u);
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(102);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
}

/* The CPU's stepping kick's animation, as the player's (step_kick_animate), the neutral picked by the CPU
   (cpu_neutral_pick) at its end. 'loader_facing' the facing byte the animation loader leaves, the sound pan on the
   way (the original's D2). */
void ken::cpu_step_kick_animate(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		uint16_t step = 0x2Bu;
		cycles((player->facing != FACING_LEFT) ? 30 : 28);
		if (player->facing == FACING_LEFT)
		{
			step = (uint16_t)(0u - step);
			cycles(4);
		}
		player->pos_x += step;
		cycles(26);
		p_player = player;
		cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
		return;
	}
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	player->body_offset_x += (int8_t)(uint8_t)player->anim_frame;
	cycles(48);
}

/* The CPU's crouching normal's start (the table at 0x0AC9DE; Ryu's cpu_crouch_start): its step half its strength,
   with its sound, its animation (group 0x44, 0x46 for a kick), and animates. 'frame_word' the step, the sound
   request's first word, then the frame word the advance leaves (the original's D1). 'third' the sound request's
   third longword (the original's D3). 'anim_record' the animation record the advance goes on to (the original's
   A0). */
void ken::cpu_crouch_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	set_low_byte(frame_word, player->action_anim_sel >> 1);
	player->action_step = frame_word;
	cycles(74);
	sound_req_variant((uint8_t)frame_word, player, frame_word, loader_facing, third, anim_loader);
	uint32_t anim_group = 0x44u;
	cycles((player->action_phase == 0u) ? 26 : 24);
	if (player->action_phase != 0u)
	{
		anim_group = 0x46u;
		cycles(4);
	}
	uint32_t anim_index = player->action_step;
	bool negative = false;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	frame_word = anim_group;
	anim::advance(player, frame_word, anim_record);
}

/* The CPU's Shoryureppa (entry 0xA of ken_cpu_attack's table at 0x0ACB24) by its substate (the
   table at 0x0ACB3C): as the player's (shoryureppa, its first Shoryuken's code the same), the second
   Shoryuken trailing images of him (spawn_player_trail_50), the neutral picked by the CPU at its end. 'frame_word'
   the frame word the animation advance leaves, the dispatch entry on the way (the original's D1). 'loader_facing'
   the facing byte the animation loader leaves, the sound pan on the way (the original's D2). 'anim_record' the
   animation record the advance goes on to (the original's A0). */
void ken::cpu_shoryureppa(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_shoryureppa_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case SHORYUREPPA_START:
		ken(p_player).shoryureppa_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SHORYUREPPA_RELEASE:
		ken(p_player).shoryureppa_release(frame_word, loader_facing, third, anim_loader);
		return;
	case SHORYUREPPA_LIFT_OFF:
		rising_move_lift_off(p_player, frame_word, anim_record);
		return;
	case SHORYUREPPA_RISE:
		ken(p_player).shoryureppa_rise(frame_word, anim_record);
		return;
	case SHORYUREPPA_FALL:
		ken(p_player).shoryureppa_fall(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SHORYUREPPA_SECOND:
		ken(p_player).shoryureppa_second(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SHORYUREPPA_SECOND_LIFT_OFF:
		ken(p_player).cpu_shoryureppa_takeoff(frame_word, anim_record, anim_loader);
		return;
	case SHORYUREPPA_SECOND_RISE:
		ken(p_player).cpu_shoryureppa_rise(frame_word, anim_record, anim_loader);
		return;
	case SHORYUREPPA_SECOND_FALL:
		ken(p_player).cpu_shoryureppa_land(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case SHORYUREPPA_LANDED:
		ken(p_player).cpu_shoryureppa_landed(frame_word, anim_record, anim_loader);
		return;
	case SHORYUREPPA_END:
		cycles(10);
		cpu_neutral_pick(frame_word, loader_facing, third, overlap_flag, anim_loader, anim_record, p_player.address);
		return;
	default:
		invalid_jump(ken_cpu_shoryureppa_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's second Shoryuken's lift-off: in the air from the animation's frame of 0; animates, with its
   trail. 'anim_loader' the animation loader entry, the trail's object on the way out (the original's A4). */
void ken::cpu_shoryureppa_takeoff(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(12);
	spawn_player_trail_50(player, anim_record, anim_loader);
}

/* The CPU's second Shoryuken's rise, as the player's (shoryureppa_second_rise), with its trail. 'anim_loader' the
   animation loader entry, the trail's object on the way out (the original's A4). */
void ken::cpu_shoryureppa_rise(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(player->vel_x < 0 ? 22 : 20);
	if (player->vel_x < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		player->substate += 2u;
		cycles(66);
	}
	else
	{
		cycles((player->facing == FACING_LEFT) ? 22 : 20);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(50);
			move_integrate_ad28_c();
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(50);
		}
		else
		{
			cycles(18);
			move_integrate_ad28_c();
			cycles(10);
			cycles(18);
		}
	}
	anim::advance(player, frame_slot, anim_record);
	cycles(12);
	spawn_player_trail_50(player, anim_record, anim_loader);
}

/* The CPU's second Shoryuken's fall, as the player's (shoryureppa_second_fall), with its trail while it
   falls. 'frame_word' the floor gap floor_clamp leaves, then the frame word the animation advance leaves or the
   animation group (the original's D1). 'anim_record' the animation record the advance goes on to (the original's
   A0). 'anim_loader' the animation loader entry, the trail's object on the way out (the original's A4). */
void ken::cpu_shoryureppa_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	move_integrate_ad28_c();
	cycles(player->vel_y >= 0 ? 22 : 20);
	if (player->vel_y < 0)
	{
		uint32_t ignored = 0, scratch = 0;
		bool airborne = false;
		cycles(18);
		floor_clamp(player, ignored, frame_word, airborne);
		cycles((!airborne) ? 10 : 8);
		if (!airborne)
		{
			player->substate += 2u;
			player->air_state = 0u;
			uint32_t anim_index = 8u;
			bool negative = false;
			frame_word = 0x4Eu;
			cycles(50);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(12);
	spawn_player_trail_50(player, anim_record, anim_loader);
}

/* The CPU's Shoryureppa landed: at the animation's end (its frame word negative) it moves on; else it animates,
   with its trail. 'anim_loader' the animation loader entry, the trail's object on the way out (the original's
   A4). */
void ken::cpu_shoryureppa_landed(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		player->substate += 2u;
		cycles(32);
		return;
	}
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(12);
	spawn_player_trail_50(player, anim_record, anim_loader);
}

/* The CPU's Crazy Kick's kick (entry 2 of ken_cpu_crazy_kick's table at 0x0ACD34): animates; at
   frames whose high byte is marked, a kick held (cpu_crazy_kick_held, from its move's variant) at mark 2
   ends it with its held animation (3 on, by its strength); the body offset by each frame's low byte; at
   its end the player moved by the kick's distance (by its strength) and the neutral picked by the CPU. 'frame_word'
   the frame word the animation advance leaves, then the mark, then the distance (the original's D1). 'anim_record'
   the animation record the advance goes on to (the original's A0). */
void ken::cpu_crazy_kick_run(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	/* the body offset moved by the frame's low byte */
	const auto body_offset_step = [&] {
		player->body_offset_x += (int8_t)(uint8_t)player->anim_frame;
		cycles(48);
		p_player = player;
	};

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	set_low_byte(frame_word, player->anim_frame >> 8u);
	const uint8_t mark = frame_word & 0x7Fu;
	set_low_byte(frame_word, mark);
	cycles((mark == 0u) ? 30 : 28);
	if (mark != 0u)
	{
		cycles((player->ken.cpu_crazy_kick_held != 0u) ? 22 : 20);
		if (player->ken.cpu_crazy_kick_held == 0u)
		{
			cycles((player->cpu_move_variant == 0u) ? 22 : 20);
			if (player->cpu_move_variant == 0u)
			{
				body_offset_step();
				return;
			}
			player->ken.cpu_crazy_kick_held = 1u;
			cycles(16);
		}
		cycles((mark != 2u) ? 18 : 16);
		if (mark == 2u)
		{
			cycles((player->ken.cpu_crazy_kick_held == 0u) ? 22 : 20);
			if (player->ken.cpu_crazy_kick_held != 0u)
			{
				player->substate += 2u;
				uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 3u);
				bool negative = false;
				set_low_word(frame_word, 0x56u);
				cycles(66);
				set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
				cycles(14);
				sound_req_variant(2u, player, frame_word, loader_facing, push_scratch, anim_loader);
				p_player = player;
				return;
			}
		}
	}
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		body_offset_step();
		return;
	}
	set_low_word(frame_word, ken_stand_action_phase_8_sub_2_data[player->action_anim_sel / 2u]);
	cycles((player->facing != FACING_LEFT) ? 52 : 50);
	if (player->facing == FACING_LEFT)
	{
		set_low_word(frame_word, 0u - frame_word);
		cycles(4);
	}
	player->pos_x += frame_word;
	cycles(26);
	p_player = player;
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The end of the CPU's Crazy Kick held (entry 4 of ken_cpu_crazy_kick's table): at the animation's
   end the player moved by its distance (by its strength) and the neutral picked by the CPU; else it
   animates. 'frame_word' the frame word the animation advance leaves, then the distance (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the original's D2). */
void ken::cpu_crazy_kick_held_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
	{
		set_low_word(frame_word, ken_stand_action_phase_8_sub_4_data[player->action_anim_sel / 2u]);
		cycles((player->facing != FACING_LEFT) ? 52 : 50);
		if (player->facing == FACING_LEFT)
		{
			set_low_word(frame_word, 0u - frame_word);
			cycles(4);
		}
		player->pos_x += frame_word;
		cycles(26);
		cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, player);
	}
	p_player = player;
}

/* The CPU's Hadouken's fireball (entry 2 of ken_cpu_hadouken's table at 0x0ACE14): animates until
   the animation's end, then moves on and launches it (type 0x00, of its strength, owned by him) where
   there is room for it (obj4_alloc), with its voice (voice_post's code, its test of the player 4 cycles
   shorter); either way the recovery's time (ken_player_anim_timer_load). 'frame_word' the frame word the animation
   advance leaves, the sound request's first word kept across it (the original's D1). 'loader_facing' the sound pan
   kept, cleared after (the original's D2). 'third' the sound request's third word kept across it (the original's
   D3). 'anim_record' the animation record, then the recovery's timer record ken_player_anim_timer_load hands back (the
   original's A0). 'p_object' the fireball where one was allocated (the original's A4). */
void ken::cpu_hadouken_fireball(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	cycles((int16_t)player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_object = object;
		return;
	}
	player->substate += 2u;
	uint32_t free_list_top = 0;
	bool none_free = false;
	cycles(34);
	obj4_alloc(free_list_top, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = PROJ_HADOUKEN_00;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->variant = player->action_anim_sel;
		object->owner = address_of(player);
		player->owned_object_ptr = address_of(object);
		object->spawn_param = 0u;
		cycles(170);
		sound_req_save(frame_word, loader_facing, third, 0u, address_of(object));
		uint16_t sound_id = 0x66u;
		cycles((player->index == PLAYER_1) ? 30 : 28);
		if (player->index != PLAYER_1)
		{
			sound_id = 0x13Cu;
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
		sound_req_post(sound_id, sound_pan, 0x1500078u, address_of(object));
		uint32_t discarded_pan = 0, ignored = 0;
		cycles(18);
		sound_request_restore(frame_word, discarded_pan, third, ignored, object.address);
	}
	loader_facing = 0u;
	cycles(24);
	anim_record = ken_player_anim_timer_load();
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	p_object = object;
}

/* The CPU's Shoryuken's lift-off (entry 2 of ken_cpu_shoryuken's table at 0x0ACED4): in the air
   from the animation's frame of 0; animates; the heavy one's trail (spawn_player_trail_50). 'anim_loader' the
   animation loader entry, the trail's object on the way out (the original's A4). */
void ken::cpu_shoryuken_takeoff(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(10);
	cycles((player->action_anim_sel != STRENGTH_HEAVY) ? 26 : 24);
	if (player->action_anim_sel != STRENGTH_HEAVY)
	{
		cycles(16);
		return;
	}
	cycles(12);
	spawn_player_trail_50(player, anim_record, anim_loader);
}

/* The CPU's Shoryuken landed (entry 8 of ken_cpu_shoryuken's table): at the animation's end (its
   high byte negative) it moves on, its state variant cleared; else it animates, with the heavy one's
   trail. 'anim_loader' the animation loader entry, the trail's object on the way out (the original's A4). */
void ken::cpu_shoryuken_landed(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int8_t)(uint8_t)(player->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(uint8_t)(player->anim_frame >> 8u) < 0)
	{
		player->substate += 2u;
		player->state_variant = 0u;
		cycles(48);
		return;
	}
	cycles(18);
	anim::advance(player, frame_slot, anim_record);
	cycles(10);
	cycles((player->action_anim_sel != STRENGTH_HEAVY) ? 26 : 24);
	if (player->action_anim_sel != STRENGTH_HEAVY)
	{
		cycles(16);
		return;
	}
	cycles(12);
	spawn_player_trail_50(player, anim_record, anim_loader);
}

/* The CPU's air Tatsumaki's start (entry 0 of ken_cpu_air_tatsumaki's table at 0x0AD03E): 6 into the
   super meter, then as the air Tatsumaki's start (rising from 0x50 up it falls slower, 0x20; its push, spins
   and animation by action_anim_sel, its table's; ken_tatsumaki_voice for its voice). 'third' the sound
   request's third longword (the original's D3). 'anim_record' the animation record the advance goes on to (the
   original's A0). 'anim_loader' the animation loader entry, the caller's pointer kept across the voice (the
   original's A4). Hands back the animation group, as opponent_block_check leaves it (the original's D1). */
uint32_t ken::cpu_tatsumaki_start(uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	cycles(38);
	player_methods(player).super_meter_add(6u);
	player->ken.cpu_tatsumaki_frames = 0u;
	player->ken.cpu_tatsumaki_descending = 0u;
	cycles(player->vel_y < 0 ? 54 : 52);
	if (player->vel_y >= 0)
	{
		cycles(((uint16_t)player->pos_y < 0x50u) ? 26 : 24);
		if ((uint16_t)player->pos_y >= 0x50u)
		{
			player->accel_y = 0x20;
			cycles(16);
		}
	}
	uint32_t push = 0u;
	cycles(player->vel_y < 0 ? 26 : 24);
	if (player->vel_y >= 0)
		push = ken(player).air_tatsumaki_push(TABLE16(ken_cpu_tatsumaki_start_0AD044_data, (uint16_t)player->action_anim_sel));
	player->vel_x += push;
	const uint16_t strength = player->action_anim_sel;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (((strength >> 1) + 2u & 0xFFu) << 8u);
	cycles(86);
	apply_friction(player);
	cycles(18);
	player_methods(player).ken_tatsumaki_voice(strength, anim_loader, loader_facing, third);
	uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 5u);
	uint32_t anim_group = 0x50u;
	bool negative = false;
	cycles(46);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	p_player = player;
	opponent_block_check(anim_group, loader_facing, third, anim_loader, anim_record, p_player);
	return anim_group;
}

/* The CPU's air Tatsumaki's spin until it lands (entry 2 of ken_cpu_air_tatsumaki's table): the player's
   (air_tatsumaki_spin) with its own fields. 'frame_word' the frame word the animation advance leaves, the dispatch
   entry on the way (the original's D1). 'loader_facing' the facing byte the animation loader leaves, the sound pan on
   the way (the original's D2). 'anim_record' the animation record the advance goes on to (the original's A0).
   'anim_loader' the animation loader entry, handed back (the original's A4). */
void ken::cpu_tatsumaki_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	air_tatsumaki_spin(my.cpu_tatsumaki_descending, my.cpu_tatsumaki_frames, frame_word, loader_facing, third, anim_record, anim_loader);
}

/* The CPU's air Tatsumaki's recovery (entry 4 of ken_cpu_air_tatsumaki's table): its sound while it spun
   fewer than 0x1A frames; animates, at the animation's end his defence and special off and the neutral
   picked by the CPU. 'loader_facing' the facing byte the animation loader leaves, the sound pan on the way (the
   original's D2). 'anim_loader' the animation loader entry, handed back (the original's A4). */
void ken::cpu_tatsumaki_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((int8_t)player->ken.cpu_tatsumaki_frames >= 0x1A ? 26 : 24);
	if ((int8_t)player->ken.cpu_tatsumaki_frames < 0x1A)
	{
		cycles(18);
		sound_req_by_player_index(player, frame_slot, loader_facing, push_scratch, anim_loader);
	}
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		p_player = player;
		return;
	}
	player->ai_defense_flag = 0u;
	player->cpu_special_active = 0u;
	cycles(42);
	p_player = player;
	cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The Tatsumaki's spin from the ground (entry 4 of ken_cpu_tatsumaki's table at 0x0AD176, the CPU's,
   and the player's TATSUMAKI_SPIN: the original's two copies): at each animation's end its spin's sound,
   and with its spins counted out (speed_select_timer's high byte, below 0) it moves on (animation 1 of
   group 0x50); else moves forward (its x speed, no y) and animates. 'frame_word' the frame word the animation
   advance leaves, the sound's first word on the way (the original's D1). 'loader_facing' the facing byte the
   animation loader leaves, the sound pan on the way (the original's D2). 'anim_record' the animation record the
   advance goes on to (the original's A0). 'anim_loader' the animation loader entry, handed back (the original's
   A4). */
void ken::tatsumaki_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		frame_word = 0x1040048u;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
		const uint8_t spins_left = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins_left & 0xFFu) << 8u);
		cycles((int8_t)spins_left >= 0 ? 26 : 24);
		if ((int8_t)spins_left < 0)
		{
			player->substate += 2u;
			uint32_t anim_index = 1u;
			bool negative = false;
			frame_word = 0x50u;
			cycles(34);
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)player->vel_x << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	cycles(74);
	anim::advance(player, frame_word, anim_record);
}

/* The CPU's Tatsumaki's landing (entry 6 of ken_cpu_tatsumaki's table): moving until it is on the
   floor (floor_clamp), animating; there, on the ground, the throw lockout at random, and the neutral
   picked by the CPU. 'frame_word' the floor gap, the random taps, then the frame word (the original's D1).
   'loader_facing' the facing byte the animation loader leaves, cleared for the neutral pick (the original's D2).
   'anim_record' the animation record the advance goes on to (the original's A0). */
void ken::cpu_tatsumaki_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles(18);
	player_methods(player).move_integrate_ad28_c();
	uint32_t ignored = 0, scratch = 0;
	bool airborne = false;
	cycles(18);
	floor_clamp(player, ignored, frame_word, airborne);
	cycles((!airborne) ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		p_player = player;
		return;
	}
	player->air_state = 0u;
	bool zero = false;
	cycles(34);
	const uint32_t random = rng(frame_word, zero);
	player->throw_lockout = throw_lockout_frames[random & 0xFu];
	cycles(52);
	loader_facing = 0u;
	p_player = player;
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}
