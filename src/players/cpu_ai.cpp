/**
 *    Name:        players/cpu_ai.cpp
 *    Description: the computer player's state machines: stand, crouch, jump, walk, block, and its neutral poses
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the computer player's states: its stand, crouch, jump,
 *    walk and block machines, where each frame asks the AI's predicates in order (the round won, the facing, the
 *    attack commit, the answers to a request or a threat, the attack, the defence, the block) and the first that
 *    says yes acts; the neutral poses it returns to and the checks that pick them, the reset of its script at a new
 *    phase, the per-character air actions and normal attack engines it enters, its states that are the human
 *    side's (hit, win, lose, thrown, KO), and a few of the AI's probes (reach, jump-in, threat, projectile). The
 *    game's 68000 program, decompiled into C++ and maintained by hand.
 */
#include "game.h"

namespace
{
/* The values of the player's neutral_pose (+0x127), the entry of cpu_neutral_pose_dispatch's table: what the
   checks of cpu_stand_checks and cpu_neutral_pose_producer found. */
enum : uint8_t
{
	POSE_STAND = 0,           /* cpu_neutral_stand */
	POSE_ROUND_RESULT = 2,    /* ai::round_result_setter */
	POSE_FACING = 4,          /* ai::shared_decision_a */
	POSE_ATTACK_COMMIT = 6,   /* ai::shared_decision_c */
	POSE_JUMP_DECISION = 8,   /* ai::jump_decision_body */
	POSE_CROUCH = 0xA         /* cpu_neutral_crouch_enter */
};

/* The computer's crouch, jump, walk (its land state) and block substates. */
enum : uint8_t { CROUCH_HOLD = 0, CROUCH_RISE = 2 };
enum : uint8_t { JUMP_TAKEOFF = 0, JUMP_AIRBORNE = 2, JUMP_DECIDE = 4, JUMP_WALL_CLING = 6, JUMP_FLIGHT = 8 };
enum : uint8_t { WALK_COMMIT_DECIDE = 0, WALK_DECIDE = 2 };
enum : uint8_t { BLOCK_STANDING = 0, BLOCK_STANDING_RELEASE = 2, BLOCK_CROUCHING = 4, BLOCK_CROUCHING_RELEASE = 6 };

/* The first two of the AI's answers, which every one of the computer's machines asks in turn: a pending request's
   answer (ai::request_answer_apply) and a threat's (ai::threat_answer_apply). True when one of them acted; the answer
   (the D0 they hand back) is left in 'answer'. The original has these steps inline in each machine. 'frame_word'
   handed to the answer arms (the original's D1). */
bool answer_request_or_threat(ram_ptr<struct player> player, uint32_t &answer, uint32_t &frame_word, uint32_t &part_left, uint32_t &script_record)
{
	bool none = false;
	ai(player).request_answer(answer, none);
	cycles((!none) ? 10 : 12);
	if (!none)
	{
		ai(player).request_answer_apply((uint8_t)answer, frame_word, script_record);
		return true;
	}
	cycles(18);
	ai(player).threat_answer(answer, none);
	cycles((!none) ? 10 : 12);
	if (!none)
	{
		ai(player).threat_answer_apply((uint8_t)answer, frame_word, part_left, script_record);
		return true;
	}
	return false;
}

/* The AI's answers in order, as the computer's machines ask them after their own first checks: the request's, the
   threat's, an attack (ai::attack_state_setter; ai::attack_state_enter_mode_2 once the attack is committed), a
   jump by the defence (ai::jump_decision_body; not once committed) and a block (ai::block_state_setter). True when
   one of them acted. The original has the ladder inline in each machine. 'frame_word' handed to the answers (the
   original's D1). 'loader_facing' the facing the loader leaves, handed to the answers (the original's D2). */
bool answer_ladder(ram_ptr<struct player> player, bool committed, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t answer = 0;
	if (answer_request_or_threat(player, answer, frame_word, loader_facing, anim_record))
		return true;
	cycles(18);
	const bool no_attack = ai(player).attack_active_predicate();
	cycles((!no_attack) ? 10 : 12);
	if (!no_attack)
	{
		if (committed)
			ai(player).attack_state_enter_mode_2();
		else
			ai(player).attack_state_setter();
		return true;
	}
	if (!committed)
	{
		cycles(18);
		const bool no_defense = ai(player).defense_predicate();
		cycles((!no_defense) ? 10 : 12);
		if (!no_defense)
		{
			ai(player).jump_decision_body(frame_word, loader_facing, anim_record, anim_loader);
			return true;
		}
	}
	cycles(18);
	const bool no_block = ai(player).attack_flag_predicate();
	cycles((!no_block) ? 10 : 12);
	if (!no_block)
	{
		ai(player).block_state_setter((uint8_t)answer, frame_word, loader_facing, anim_record, anim_loader);
		return true;
	}
	return false;
}

/* cpu_jump_airborne's air attack: the attack flags up and the jump state's substate 0, then (out of the hit
   freeze) the friction and the animation's step. 'frame_word' the frame word the animation advance leaves (the
   original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void air_attack_start(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &anim_record)
{
	player->attack_flag = 1u;
	player->cpu_attack_flag = 1u;
	player->substate = JUMP_TAKEOFF;
	player->state_variant = 0u;
	const uint8_t hitfreeze_counter = player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 86 : 84);
	if (hitfreeze_counter == 0u)
	{
		cycles(18);
		apply_friction(player);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
	}
	else
		cycles(16);
}

/* cpu_jump_airborne's special in the air (the character's action head said so): the attack flags up, the jump
   state's substate 8 (cpu_jump_flight), and the jump's count. 'frame_word' the frame word the jump step leaves (the
   original's D1). 'loader_facing' the facing the loader leaves (the original's D2). 'scratch' the jump step leftover
   (the original's D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's
   address (the original's A4). */
void air_special_start(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &scratch, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->attack_flag = 1u;
	player->cpu_attack_flag = 1u;
	player->substate = JUMP_FLIGHT;
	cycles(48);
	ai(player).cpu_jump_count(frame_word, loader_facing, scratch, anim_loader, anim_record);
}
}

/* The computer's stand, its substate 0 (the first frame; the human's is player_arm_stand, 0x07830E): the player's
   fields cleared, its walk velocities by its character (Akuma's row 0x10, an old character's the next), its
   standing animation, then the stand's decisions at once. 'group_word' the animation group word the standing
   animation leaves (the original's D1). 'anim_record' the walk velocity table, then the animation record (the
   original's A0). */
void cpu_stand_enter(uint32_t &group_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	player->air_state = 0u;
	player->cpu_special_active = 0u;
	cycles(64);
	player_methods(player).player_field_clear();
	uint16_t row = player->character;
	anim_record = cpu_ai_cpu_stand_enter_data_ADDRESS;
	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma == 0u) ? 46 : 44);
	if (char_akuma == 0u)
	{
		const uint8_t char_old = player->char_old;
		cycles((char_old == 0u) ? 22 : 20);
		if (char_old != 0u)
		{
			row = (uint8_t)(row + 1u);
			cycles(4);
		}
	}
	else
	{
		row = 0x10u;
		cycles(18);
	}
	row = (uint16_t)((uint32_t)row << 4);
	player->walk_velocity_ptr = anim_record + row;
	group_word &= ~0xFFFFu;
	cycles(68);
	/* (the row's offset goes as the animation index: the original's D0) */
	anim_loader = set_animation_prologue(row, player, group_word, loader_facing, anim_record);
	p_player = player;
	cpu_stand_decide(group_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer's stand, its substate 2 (the human's is the standing body, 0x07834C): the step index from the AI's
   decision flags, then the round's result, the facing, the attack commit and the answer ladder in order; when
   none acts, the walk: the animation by the step when it changed, its step and the walk's move. 'frame_word' the
   step index, then the frame word the walk leaves (the original's D1). 'loader_facing' the facing latch, then the
   facing the loader leaves (the original's D2). 'anim_record' the animation record (the original's A0). */
void cpu_stand_decide(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	player->step_index = player->ai_decision_flags;
	cycles(38);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
		ai(player).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
	else
	{
		cycles(18);
		no = ai(player).facing_vs_latch_predicate();
		cycles((!no) ? 10 : 12);
		if (!no)
			ai::shared_decision_a(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, player);
		else
		{
			cycles(18);
			no = ai(player).attack_commit_predicate();
			cycles((!no) ? 10 : 12);
			if (!no)
				ai(player).shared_decision_c(frame_word, loader_facing, anim_record, anim_loader);
			else
			{
				cycles(18);
				if (!answer_ladder(player, false, frame_word, loader_facing, anim_record, anim_loader))
				{
					set_low_byte(frame_word, player->step_index_anim);
					const uint8_t step_changed = player->step_index ^ frame_word;
					cycles((step_changed == 0u) ? 38 : 36);
					uint32_t ignored = 0;
					if (step_changed != 0u)
					{
						player->step_index_anim = player->step_index;
						frame_word &= ~0xFFFFu;
						cycles(46);
						anim_loader = set_animation_prologue(step_changed, player, frame_word, loader_facing, ignored);
					}
					cycles(18);
					anim::advance(player, frame_word, ignored);
					cycles(10);
					anim_record = player_methods(player).step_velocity_integrate(loader_facing);
				}
			}
		}
	}
	p_player = player;
}

/* The reset at a new phase of the computer's script: its AI timers and flags cleared, then by the low nibble of
   the phase's byte (at the player's offset from 0x07BD36's table): the script's progress reset, the phase logic
   (cpu_script_phase_logic) or the reset probe. */
uint32_t player_methods::cpu_script_phase_reset(uint32_t frame_word)
{
	player->ai_timer_ready = 0u;
	player->ai_timer_count = 0u;
	player->ai_timer_cooldown = 0u;
	player->ai_attack_active = 0u;
	player->ai_defense_flag = 0u;
	player->ai_attack_go = 0u;
	player->ai_attack_flag = 0u;
	player->cpu_special_active = 0u;
	player->ai_answer_taken = 0u;
	player->ai_decision_flags |= 2u;
	uint32_t offset = frame_word;
	set_low_word(offset, cpu_script_phase_reset_data[player->ai_script_phase / 2u]);
	const uint8_t phase_byte = mem_read8(address_of(player) + (int16_t)offset);
	set_low_word(offset, cpu_script_phase_reset_table[(phase_byte & 0xFu) / 2u]);
	cycles(212);
	switch (phase_byte & 0xFu)
	{
	case 0:
		ai(player).script_progress_reset();
		return offset;
	case 2:
		return cpu_script_phase_logic(offset, phase_byte, player);
	case 4:
		return ai(player).phase_reset_probe(offset, phase_byte);
	default:
		invalid_jump(cpu_script_phase_reset_table_ADDRESS + (int16_t)offset);
	}
}

/* The phase logic of cpu_script_phase_reset (and of ai::phase_reset_probe): the script's stage cleared; in the
   phase 6, and in the phase 4 unless the player was nudged with its record 3's header flag set, the saved phase back
   (cpu_script_phase_restore); in the others by the phase byte's high nibble: the record's place back, the phase 2's
   start, the phase's end or the phase probe. 'jump_word' handed on, then the jump word from the table (the
   original's D1). 'phase_byte' the phase's byte, its high nibble choosing the logic (the original's D6). */
uint32_t cpu_script_phase_logic(uint32_t jump_word, uint8_t phase_byte, ram_ptr<struct player> player)
{
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	const uint8_t phase = player->ai_script_phase;
	cycles((phase == 6u) ? 58 : 60);
	if (phase == 6u)
		return player_methods(player).cpu_script_phase_restore(jump_word);
	const uint8_t phase_again = player->ai_script_phase;
	cycles((phase_again != 4u) ? 26 : 24);
	if (phase_again == 4u)
	{
		const uint8_t nudged = player->nudged;
		cycles((nudged == 0u) ? 22 : 24);
		if (nudged != 0u)
		{
			const uint8_t record3_flag = player->ai_record3_header_flag;
			cycles((record3_flag == 0u) ? 22 : 24);
			if (record3_flag != 0u)
			{
				cycles(16);
				return jump_word;
			}
		}
		return player_methods(player).cpu_script_phase_restore(jump_word);
	}
	const uint8_t high_nibble = (phase_byte & 0xF0u) >> 4;
	set_low_word(jump_word, cpu_script_phase_logic_table[high_nibble / 2u]);
	cycles(50);
	switch (high_nibble)
	{
	case 0:
		ai(player).record_pc_restore();
		return jump_word;
	case 2:
		return ai(player).script_begin_phase_2(jump_word);
	case 4:
		return ai(player).script_phase_end(jump_word);
	case 6:
		return ai(player).phase_a_probe(jump_word);
	default:
		invalid_jump(cpu_script_phase_logic_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Puts the script's saved phase back (0x07BE5A, reached only from cpu_script_phase_logic's phase tests): the
   decision's scratch restored, the script's stage and the AI's flags cleared, and the phase's script installed.
   'script_word' the jump word handed through the script install (the original's D1). */
uint32_t player_methods::cpu_script_phase_restore(uint32_t script_word)
{
	player->ai_script_phase = player->ai_script_phase_saved;
	cycles(38);
	ai(player).checks_restore();
	player->ai_script_stage = 0u;
	player->ai_script_substage = 0u;
	player->ai_script_pending = 0u;
	player->ai_answer_taken = 0u;
	player->ai_attack_active = 0u;
	player->ai_attack_flag = 0u;
	player->ai_defense_flag = 0u;
	player->ai_decision_flags |= 2u;
	cycles(142);
	ai(player).script_install(script_word);
	return script_word;
}

/* The computer back to standing, with the AI's decision loop flagged and its retry flags cleared (the longer twin
   of cpu_neutral_stand, 0x07BE9C): the facing latches, the standing step, the fields cleared, the push boxes;
   the stand's machine at once when the slot probe finds nothing. 'push_flags' the cornered or wall flags the push
   leaves (the original's D1). 'push_amount' the facing latch, then the push the separation leaves (the original's
   D2). 'anim_record' the animation record (the original's A0). */
void cpu_neutral_stand_long(uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	player->ai_decision_loop_flag = 1u;
	cycles(34);
	uint32_t ignored = 0;
	push_amount = player_facing_latch_update(ignored);
	player->step_index |= 2u;
	player->step_index_anim = player->step_index;
	cycles(60);
	player_methods(player).player_field_clear();
	player->state = PLAYER_STANDING;
	player->ai_retry_flags &= 0xFFu;
	player->ai_retry_flags &= 0xFF00u;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(72);
	pushbox_separation(push_flags, push_amount, push_scratch, overlap_flag, anim_loader, player.address);
	cycles(18);
	bool nothing = false;
	anim_record = ai(player).hit_check_answer(push_flags, push_amount, nothing);
	cycles((!nothing) ? 10 : 8);
	if (!nothing)
		cycles(16);
	else
	{
		cycles(14);
		cpu_stand_substate_dispatch(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, player);
	}
	p_player = player;
}

/* The computer back to standing (return_to_neutral's arm for a standing computer): the facing latches, the
   standing step, the fields cleared, the push boxes, and the stand's machine at once. 'push_flags' the cornered or
   wall flags the push leaves (the original's D1). 'push_amount' the facing latch, then the push the separation
   leaves (the original's D2). 'push_scratch' the push separation leftover (the original's D3). 'overlap_flag'
   whether the push boxes overlapped (the original's D4). 'anim_record' the animation record (the original's A0).
   'anim_loader' the animation loader's address (the original's A4). */
void cpu_neutral_stand(uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	uint32_t ignored = 0;
	push_amount = player_facing_latch_update(ignored);
	player->step_index |= 2u;
	player->step_index_anim = player->step_index;
	cycles(64);
	player_methods(player).player_field_clear();
	player->state = PLAYER_STANDING;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(44);
	pushbox_separation(push_flags, push_amount, push_scratch, overlap_flag, anim_loader, player.address);
	cycles(14);
	p_player = player;
	cpu_stand_substate_dispatch(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer back to crouching, with the AI's decision loop flagged and its retry flags cleared (the longer twin
   of cpu_neutral_crouch, 0x07BF0A): the facing latches, the fields cleared, the crouch's animation, the push
   boxes; the crouch's machine at once when the slot probe finds nothing. 'group_word' the animation group word, then
   the push's flags (the original's D1). 'loader_facing' the facing the loader leaves, then the push (the original's
   D2). 'overlap_flag' whether the push boxes overlapped (the original's D4). 'anim_record' the animation record (the
   original's A0). */
void cpu_neutral_crouch_long(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_frames_left, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	player->ai_decision_loop_flag = 1u;
	cycles(34);
	uint32_t ignored = 0;
	loader_facing = player_facing_latch_update(ignored);
	player->state = PLAYER_CROUCHING;
	cycles(40);
	player_methods(player).player_field_clear();
	player->substate = 0u;
	player->state_variant = 0u;
	player->ai_retry_flags &= 0xFFu;
	player->ai_retry_flags &= 0xFF00u;
	set_low_word(group_word, 4u);
	uint32_t anim_index = 2u;
	cycles(78);
	uint32_t ignored_record = 0;
	bool negative = false;
	set_animation(player, anim_index, group_word, loader_facing, ignored_record, anim_loader, negative);
	cycles(20);
	pushbox_separation(group_word, loader_facing, anim_frames_left, overlap_flag, anim_loader, player.address);
	cycles(18);
	bool nothing = false;
	anim_record = ai(player).hit_check_answer(group_word, loader_facing, nothing);
	cycles((!nothing) ? 10 : 8);
	if (!nothing)
		cycles(16);
	else
	{
		cycles(14);
		cpu_crouch_substate_dispatch(group_word, loader_facing, overlap_flag, anim_record, anim_loader, anim_frames_left, player);
	}
	p_player = player;
}

/* The computer back to crouching (return_to_neutral's arm for a crouching computer): the facing latches, the
   fields cleared, the crouch's animation, the push boxes, and the crouch's machine at once. 'group_word' low word:
   the animation's group, then the push's flags (the original's D1). 'loader_facing' the facing the loader leaves,
   then the push (the original's D2). 'push_scratch' the push separation leftover (the original's D3). 'overlap_flag'
   whether the push boxes overlapped (the original's D4). 'anim_record' the animation record (the original's A0).
   'anim_loader' the animation loader's address (the original's A4). */
void cpu_neutral_crouch(uint32_t &group_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	uint32_t ignored = 0;
	loader_facing = player_facing_latch_update(ignored);
	player->state = PLAYER_CROUCHING;
	cycles(40);
	player_methods(player).player_field_clear();
	player->substate = 0u;
	player->state_variant = 0u;
	set_low_word(group_word, 4u);
	uint32_t anim_index = 2u;
	cycles(54);
	bool negative = false;
	set_animation(player, anim_index, group_word, loader_facing, anim_record, anim_loader, negative);
	cycles(20);
	pushbox_separation(group_word, loader_facing, push_scratch, overlap_flag, anim_loader, player.address);
	cycles(14);
	p_player = player;
	cpu_crouch_substate_dispatch(group_word, loader_facing, overlap_flag, anim_record, anim_loader, push_scratch, p_player);
}

/* cpu_neutral_crouch entering the crouch at its substate 2 (CROUCH_RISE) with the animation group 6. 'group_word'
   the animation group word, then the push's flags (the original's D1). 'loader_facing' the facing the loader leaves,
   then the push (the original's D2). 'overlap_flag' whether the push boxes overlapped (the original's D4). */
void cpu_neutral_crouch_enter(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_frames_left, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	uint32_t ignored = 0;
	loader_facing = player_facing_latch_update(ignored);
	player->state = PLAYER_CROUCHING;
	player->substate = CROUCH_RISE;
	cycles(56);
	player_methods(player).player_field_clear();
	player->state_variant = 0u;
	set_low_word(group_word, 6u);
	cycles(38);
	anim_loader = set_animation_reset(0u, player, group_word, loader_facing, anim_record);
	cycles(20);
	pushbox_separation(group_word, loader_facing, anim_frames_left, overlap_flag, anim_loader, player.address);
	cycles(14);
	p_player = player;
	cpu_crouch_substate_dispatch(group_word, loader_facing, overlap_flag, anim_record, anim_loader, anim_frames_left, p_player);
}

/* The computer into its block, with the AI's decision loop flagged and its retry flags cleared: the facing latches,
   the block's substate by its animation's stance (crouching: BLOCK_CROUCHING), and the slot probe. 'frame_word'
   handed to the slot probe (the original's D1). 'loader_facing' the facing latch, then handed to the slot probe (the
   original's D2). 'anim_record' handed to the slot probe (the original's A0). */
void cpu_neutral_block(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->ai_decision_loop_flag = 1u;
	cycles(34);
	uint32_t ignored = 0;
	loader_facing = player_facing_latch_update(ignored);
	player->state = PLAYER_BLOCKING;
	player->substate = BLOCK_STANDING;
	player->ai_retry_flags &= 0xFFu;
	player->ai_retry_flags &= 0xFF00u;
	const uint8_t crouching = ANIM_RECORD(player->anim_ptr)->stance;
	cycles((crouching == 0u) ? 102 : 100);
	if (crouching != 0u)
	{
		player->substate = BLOCK_CROUCHING;
		cycles(16);
	}
	cycles(18);
	bool nothing = false;
	anim_record = ai(player).hit_check_answer(frame_word, loader_facing, nothing);
	cycles(16);
}

/* cpu_neutral_block without the AI's part: the facing latches and the block's substate by the stance. */
void player_methods::cpu_neutral_block_minimal(void)
{
	cycles(18);
	uint32_t ignored = 0;
	player_facing_latch_update(ignored);
	player->state = PLAYER_BLOCKING;
	player->substate = BLOCK_STANDING;
	const uint8_t crouching = ANIM_RECORD(player->anim_ptr)->stance;
	cycles((crouching == 0u) ? 70 : 68);
	if (crouching != 0u)
	{
		player->substate = BLOCK_CROUCHING;
		cycles(16);
	}
	cycles(16);
}

/* The computer's jump, with the AI's decision loop flagged and its retry flags cleared: the facing latches, the
   fields cleared, the jump state's substate 4 (cpu_jump_decide) for 7 frames, the jump's sound and animation, the
   push boxes; the jump's machine at once when the slot probe finds nothing. 'group_word' the animation group word, then
   the push's flags (the original's D1). 'loader_facing' the facing the loader leaves, then the push (the original's
   D2). 'overlap_flag' whether the push boxes overlapped (the original's D4). 'anim_record' the animation record (the
   original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void cpu_neutral_jump(uint32_t &group_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	player->ai_decision_loop_flag = 1u;
	cycles(34);
	uint32_t gap = 0;
	loader_facing = player_facing_latch_update(gap);
	cycles(20);
	player_methods(player).player_field_clear();
	player->ai_retry_flags &= 0xFFu;
	player->ai_retry_flags &= 0xFF00u;
	player->state = PLAYER_JUMPING;
	player->substate = JUMP_DECIDE;
	player->state_variant = 0u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x700u;
	player->air_state = 0u;
	player->cpu_special_active = 0u;
	cycles(146);
	sound_req_pair(player, group_word, loader_facing, third, anim_loader);
	set_low_word(group_word, 0xAu);
	cycles(26);
	/* (the facing's gap goes as the animation index: the original's D0) */
	uint32_t ignored = 0;
	anim_loader = set_animation_reset(gap, player, group_word, loader_facing, ignored);
	cycles(20);
	pushbox_separation(group_word, loader_facing, third, overlap_flag, anim_loader, player.address);
	cycles(18);
	bool nothing = false;
	anim_record = ai(player).hit_check_answer(group_word, loader_facing, nothing);
	cycles((!nothing) ? 10 : 12);
	if (!nothing)
		cycles(16);
	else
	{
		cycles(14);
		cpu_jump_substate_dispatch(group_word, loader_facing, third, overlap_flag, anim_record, anim_loader, player);
	}
	p_player = player;
}

/* cpu_neutral_jump without the AI's part (the one the characters' neutral picks use): the jump's machine at once.
   'group_word' low word: the animation's group, then the push's flags (the original's D1). 'loader_facing' the
   facing the loader leaves, then the push (the original's D2). 'push_scratch' the push separation leftover (the
   original's D3). 'overlap_flag' whether the push boxes overlapped (the original's D4). 'anim_record' the animation
   record (the original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void cpu_neutral_jump_plain(uint32_t &group_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	uint32_t gap = 0;
	loader_facing = player_facing_latch_update(gap);
	cycles(20);
	player_methods(player).player_field_clear();
	player->state = PLAYER_JUMPING;
	player->substate = JUMP_DECIDE;
	player->state_variant = 0u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x700u;
	player->air_state = 0u;
	player->cpu_special_active = 0u;
	cycles(114);
	sound_req_pair(player, group_word, loader_facing, push_scratch, anim_loader);
	set_low_word(group_word, 0xAu);
	cycles(26);
	/* (the facing's gap goes as the animation index: the original's D0) */
	anim_loader = set_animation_reset(gap, player, group_word, loader_facing, anim_record);
	cycles(20);
	pushbox_separation(group_word, loader_facing, push_scratch, overlap_flag, anim_loader, player.address);
	cycles(14);
	p_player = player;
	cpu_jump_substate_dispatch(group_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The computer into a jump already falling (substate 2, cpu_jump_airborne): no velocity, the gravity 0x48, in the
   air, the animation group 0x10. 'group_word' low word: the animation group 0x10 (the original's D1). */
uint32_t player_methods::cpu_neutral_jump_fall(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	cycles(10);
	player->state = PLAYER_JUMPING;
	player->substate = JUMP_AIRBORNE;
	player->state_variant = 0u;
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0x48;
	player->air_state = 1u;
	uint32_t anim_group = 0x10u;
	cycles(134);
	const uint32_t anim_loader = set_animation_reset(0u, player, anim_group, loader_facing, anim_record);
	set_low_word(group_word, anim_group);
	return anim_loader;
}

/* cpu_stand_checks for a crouching computer: the neutral pose (+0x127) by the first check that says yes, d0 = 1 to
   take it (the zero flag clear): the round won (POSE_ROUND_RESULT), the defence (POSE_JUMP_DECISION), no attack
   commit (POSE_CROUCH), or the script running with the opponent standing (POSE_CROUCH with the attack committed);
   else d0 = 0 (the zero flag set). The facing's predicate is asked (POSE_FACING) and its answer not looked at.
   'take' 1 to take the pose, 0 not (the original's D0). */
uint32_t player_methods::cpu_neutral_pose_producer(uint32_t &p_anim_record, bool &p_zero)
{
	uint32_t take = 0;
	player->neutral_pose = POSE_ROUND_RESULT;
	cycles(34);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
	{
		p_zero = false;
		take = 1u;
		cycles(20);
		return take;
	}
	player->neutral_pose = POSE_FACING;
	cycles(34);
	ai(player).facing_vs_latch_predicate();
	cycles(10);
	player->neutral_pose = POSE_JUMP_DECISION;
	cycles(34);
	no = ai(player).defense_predicate();
	cycles((!no) ? 10 : 8);
	if (!no)
	{
		p_zero = false;
		take = 1u;
		cycles(20);
		return take;
	}
	player->neutral_pose = POSE_CROUCH;
	cycles(34);
	const bool not_committed = ai(player).attack_commit_predicate();
	cycles(not_committed ? 10 : 8);
	if (not_committed)
	{
		p_zero = false;
		take = 1u;
		cycles(20);
		return take;
	}
	const uint8_t script_running = player->ai_script_running;
	cycles((script_running == 0u) ? 22 : 20);
	if (script_running == 0u)
	{
		p_zero = true;
		take = 0u;
		cycles(20);
		return take;
	}
	p_anim_record = player->anim_ptr;
	const uint8_t crouching = ANIM_RECORD(p_anim_record)->stance;
	cycles((crouching != 0u) ? 50 : 48);
	if (crouching != 0u)
	{
		p_zero = true;
		take = 0u;
		cycles(20);
		return take;
	}
	player->ai_attack_commit = 1u;
	cycles(16);
	p_zero = false;
	take = 1u;
	cycles(20);
	return take;
}

/* The computer's checks on a frame it may leave its neutral: crouching, cpu_neutral_pose_producer's; standing, the
   neutral pose (+0x127) by the first check that says yes, d0 = 1 to take it (the zero flag clear): the round won
   (POSE_ROUND_RESULT), the facing (POSE_FACING), the attack commit (POSE_ATTACK_COMMIT; with the script running
   and the opponent's animation byte +0x12 set, the attack committed instead), the defence (POSE_JUMP_DECISION);
   else d0 = 0 (the zero flag set). 'take' 1 to take the pose, 0 not (the original's D0). */
void player_methods::cpu_stand_checks(uint32_t &take, uint32_t &p_anim_record, bool &p_zero)
{
	p_anim_record = player->anim_ptr;
	const uint8_t crouching = ANIM_RECORD(p_anim_record)->stance;
	cycles((crouching != 0u) ? 38 : 36);
	if (crouching != 0u)
	{
		take = cpu_neutral_pose_producer(p_anim_record, p_zero);
		return;
	}
	player->neutral_pose = POSE_ROUND_RESULT;
	cycles(34);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 8);
	if (!no)
	{
		p_zero = false;
		take = 1u;
		cycles(20);
		return;
	}
	player->neutral_pose = POSE_FACING;
	cycles(34);
	no = ai(player).facing_vs_latch_predicate();
	cycles((!no) ? 10 : 8);
	if (!no)
	{
		p_zero = false;
		take = 1u;
		cycles(20);
		return;
	}
	player->neutral_pose = POSE_ATTACK_COMMIT;
	cycles(34);
	no = ai(player).attack_commit_predicate();
	cycles((!no) ? 10 : 8);
	if (!no)
	{
		p_zero = false;
		take = 1u;
		cycles(20);
		return;
	}
	const uint8_t script_running = player->ai_script_running;
	cycles((script_running == 0u) ? 22 : 20);
	if (script_running != 0u)
	{
		p_anim_record = mem_read32((int16_t)player->opponent + 0x1Au);
		const uint8_t opponent_anim_12 = mem_read8(p_anim_record + 0x12u);
		cycles((opponent_anim_12 != 0u) ? 50 : 48);
		if (opponent_anim_12 != 0u)
		{
			player->ai_attack_commit = 1u;
			cycles(16);
			p_zero = false;
			take = 1u;
			cycles(20);
			return;
		}
	}
	player->neutral_pose = POSE_JUMP_DECISION;
	cycles(34);
	no = ai(player).defense_predicate();
	cycles((!no) ? 10 : 8);
	if (!no)
	{
		p_zero = false;
		take = 1u;
		cycles(20);
		return;
	}
	cycles(10);
	p_zero = true;
	take = 0u;
	cycles(20);
}

/* Takes the neutral pose cpu_stand_checks found (+0x127), by the table at 0x07C150. 'frame_word' the jump word from
   the table, then the frame word the handler leaves (the original's D1). 'loader_facing' the facing latch, then the
   facing the loader leaves (the original's D2). 'push_scratch' the push separation leftover (the original's D3). */
void cpu_neutral_pose_dispatch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t pose = p_player->neutral_pose;
	set_low_word(frame_word, cpu_neutral_pose_dispatch_table[pose / 2u]);
	cycles(44);
	switch (pose)
	{
	case POSE_STAND:
		cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case POSE_CROUCH:
		cpu_neutral_crouch_enter(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case POSE_ROUND_RESULT:
		ai(p_player).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case POSE_FACING:
		ai::shared_decision_a(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case POSE_ATTACK_COMMIT:
		ai(p_player).shared_decision_c(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case POSE_JUMP_DECISION:
		ai(p_player).jump_decision_body(frame_word, loader_facing, anim_record, anim_loader);
		return;
	default:
		invalid_jump(cpu_neutral_pose_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouch (state 2): its substate's handler by the table at 0x07C168. 'frame_word' the jump word from
   the table, then the frame word the handler leaves (the original's D1). 'anim_record' the animation record (the
   original's A0). */
void cpu_crouch_substate_dispatch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &anim_frames_left, ram_ref<struct player> p_player)
{
	const uint8_t substate = p_player->substate;
	set_low_word(frame_word, cpu_crouch_substate_dispatch_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case CROUCH_HOLD:
		cpu_crouch_hold(frame_word, loader_facing, overlap_flag, anim_record, anim_loader, anim_frames_left, p_player);
		return;
	case CROUCH_RISE:
		cpu_crouch_rise(frame_word, loader_facing, overlap_flag, anim_record, anim_loader, anim_frames_left, p_player);
		return;
	default:
		invalid_jump(cpu_crouch_substate_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's crouch, its substate 0 (CROUCH_HOLD): the animation's step, then the round's result, the facing,
   the attack commit (committed: cpu_crouch_hold_committed) and the answer ladder in order; when none acts and the
   animation is off its frame 2, the crouch's substate 2 with its animation group 6 at the same frame. 'frame_word'
   the frame word the animation step leaves (low word) (the original's D1). 'anim_record' the animation record (the
   original's A0). 'anim_frames_left' low word: the animation's frames left, kept across the animation's change (the
   original's D3). */
void cpu_crouch_hold(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &anim_frames_left, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
		ai(player).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
	else
	{
		cycles(18);
		no = ai(player).facing_vs_latch_predicate();
		cycles((!no) ? 10 : 12);
		if (!no)
			ai::shared_decision_a(frame_word, loader_facing, anim_frames_left, overlap_flag, anim_record, anim_loader, player);
		else
		{
			cycles(18);
			no = ai(player).attack_commit_predicate();
			cycles((!no) ? 10 : 8);
			if (!no)
				player_methods(player).cpu_crouch_hold_committed(frame_word, loader_facing, anim_record, anim_loader);
			else
			{
				cycles(18);
				if (!answer_ladder(player, false, frame_word, loader_facing, anim_record, anim_loader))
				{
					const uint8_t frame = (uint8_t)player->anim_frame;
					cycles((frame == 2u) ? 26 : 28);
					if (frame != 2u)
					{
						player->substate += 2u;
						uint32_t anim_index = (uint8_t)player->anim_frame;
						set_low_word(anim_frames_left, player->anim_frames_left);
						set_low_word(frame_word, 6u);
						cycles(66);
						bool negative = false;
						set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
						player->anim_frames_left = anim_frames_left;
						cycles(12);
					}
					cycles(16);
				}
			}
		}
	}
	p_player = player;
}

/* cpu_crouch_hold with the attack committed: the committed answer ladder. (d1's low word only is handed back.)
   'frame_word' handed to the answer ladder (low word) (the original's D1). 'loader_facing' handed to the answer
   ladder (the original's D2). */
void player_methods::cpu_crouch_hold_committed(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	if (!answer_ladder(player, true, frame_word, loader_facing, anim_record, anim_loader))
		cycles(16);
}

/* The computer's crouch, its substate 2 (CROUCH_RISE): the animation's step, then the round's result, the facing,
   the attack commit (not committed: cpu_crouch_rise_uncommitted) and the committed answer ladder in order; when none
   acts, the crouch's substate 0 with its animation group 4 at the same frame (unless the byte at facing's offset is
   2, which it is not: the original's test). 'frame_word' the frame word the animation step leaves (low word) (the
   original's D1). 'loader_facing' the facing latch, then the facing the loader leaves (the original's D2).
   'anim_record' the animation record (the original's A0). 'anim_frames_left' low word: the animation's frames left,
   kept across the animation's change (the original's D3). */
void cpu_crouch_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &anim_frames_left, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
		ai(player).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
	else
	{
		cycles(18);
		no = ai(player).facing_vs_latch_predicate();
		cycles((!no) ? 10 : 12);
		if (!no)
			ai::shared_decision_a(frame_word, loader_facing, anim_frames_left, overlap_flag, anim_record, anim_loader, player);
		else
		{
			cycles(18);
			no = ai(player).attack_commit_predicate();
			cycles(no ? 10 : 8);
			if (no)
				cpu_crouch_rise_uncommitted(frame_word, loader_facing, anim_frames_left, overlap_flag, anim_record, anim_loader, player);
			else
			{
				cycles(18);
				if (!answer_ladder(player, true, frame_word, loader_facing, anim_record, anim_loader))
				{
					const uint8_t facing = player->facing;
					cycles((facing == 2u) ? 26 : 24);
					if (facing != 2u)
					{
						player->substate = CROUCH_HOLD;
						uint32_t anim_index = (uint8_t)player->anim_frame;
						set_low_word(frame_word, 4u);
						set_low_word(anim_frames_left, player->anim_frames_left);
						cycles(66);
						bool negative = false;
						set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
						player->anim_frames_left = anim_frames_left;
						cycles(12);
					}
					cycles(16);
				}
			}
		}
	}
	p_player = player;
}

/* cpu_crouch_rise with the attack not committed: the answer ladder, and back to standing when the animation has
   ended (its frame negative). */
void cpu_crouch_rise_uncommitted(uint32_t &push_flags, uint32_t &push_amount, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	if (answer_ladder(p_player, false, push_flags, push_amount, anim_record, anim_loader))
		return;
	const uint16_t frame = p_player->anim_frame;
	cycles((int16_t)frame < 0 ? 22 : 24);
	if ((int16_t)frame < 0)
	{
		cpu_neutral_stand(push_flags, push_amount, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(16);
}

/* The computer's jump (state 4): its substate's handler by the table at 0x07C28E. 'frame_word' the jump word from
   the table, then the frame word the handler leaves (the original's D1). 'push_scratch' the push separation leftover
   (the original's D3). 'anim_record' the animation record (the original's A0). */
void cpu_jump_substate_dispatch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, cpu_jump_substate_dispatch_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case JUMP_TAKEOFF:
		player_methods(p_player).cpu_jump_takeoff(frame_word, anim_record);
		return;
	case JUMP_AIRBORNE:
		cpu_jump_airborne(p_player, frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record);
		return;
	case JUMP_DECIDE:
		cpu_jump_decide(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case JUMP_WALL_CLING:
		player_methods(p_player).cpu_jump_wall_cling((uint8_t)substate, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case JUMP_FLIGHT:
		player_methods(p_player).cpu_jump_flight(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	default:
		invalid_jump(cpu_jump_substate_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's jump, its substate 0: the animation's step, and on its first frame the jump goes airborne
   (substate 2). 'frame_word' low word: the frame word of the record left (the original's D1). 'anim_record' the
   animation record gone on to (the original's A0). */
void player_methods::cpu_jump_takeoff(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame != 0u) ? 22 : 20);
	if (frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		player->cpu_special_active = 0u;
		cycles(48);
	}
	cycles(16);
}

/* The computer's jump, its substate 2 (in the air): without the AI's go the jump's count; else an air attack or
   special when one fits: Akuma's pending air special (the range check b, no action phase), Hawk's (the range
   check a); against an opponent at or above 0x38 within the high x gap limit, or on its way down below its y
   limit within the ground x and y gap limits, the character's air action (a special: substate 8; else an air
   attack); Dhalsim's throw try by the height check. Otherwise the jump's count. 'frame_word' the frame word the
   animation step leaves (low word) (the original's D1). 'scratch' the jump step leftover (the original's D3).
   'overlap_flag' whether the push boxes overlapped; low word the action setup leftover (the original's D4).
   'opponent' the animation record, left on the opponent once the gaps are looked at (the original's A0). */
void cpu_jump_airborne(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &scratch, uint32_t &overlap_flag, uint32_t &anim_loader, ram_ref<struct player> opponent)
{
	uint32_t leftover_word = overlap_flag;
	const auto jump_count = [&]() {
		ai(player).cpu_jump_count(frame_word, loader_facing, scratch, anim_loader, opponent.address);
		set_low_word(overlap_flag, leftover_word);
	};

	const uint8_t attack_go = player->ai_attack_go;
	cycles((attack_go == 0u) ? 22 : 24);
	if (attack_go == 0u)
	{
		jump_count();
		return;
	}
	bool out_of_range = false;
	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma == 0u) ? 22 : 20);
	if (char_akuma != 0u)
	{
		const uint8_t air_special = player->cpu_air_special_pending;
		cycles((air_special == 0u) ? 22 : 20);
		if (air_special != 0u)
		{
			const uint8_t action_phase = player->action_phase;
			cycles((action_phase != 0u) ? 22 : 20);
			if (action_phase == 0u)
			{
				cycles(20);
				player_methods(player).akuma_cpu_air_hadouken_try(frame_word, out_of_range);
				cycles((!out_of_range) ? 10 : 8);
				if (!out_of_range)
				{
					air_attack_start(player, frame_word, opponent.address);
					set_low_word(overlap_flag, leftover_word);
					return;
				}
			}
		}
	}
	const uint8_t character = player->character;
	cycles((character != CHAR_HAWK) ? 26 : 24);
	if (character == CHAR_HAWK)
	{
		const uint8_t air_special = player->cpu_air_special_pending;
		cycles((air_special == 0u) ? 22 : 20);
		if (air_special != 0u)
		{
			cycles(20);
			player_methods(player).hawk_cpu_condor_dive_try(frame_word, out_of_range);
			cycles((!out_of_range) ? 10 : 8);
			if (!out_of_range)
			{
				air_attack_start(player, frame_word, opponent.address);
				set_low_word(overlap_flag, leftover_word);
				return;
			}
			cycles(10);
			jump_count();
			return;
		}
	}
	opponent = pointer_to((int16_t)player->opponent);
	bool in_reach = false;
	const uint16_t opponent_y = opponent->pos_y;
	cycles((opponent_y >= 0x38u) ? 38 : 36);
	if (opponent_y >= 0x38u)
	{
		const uint16_t limit = player->ai_x_gap_limit_high;
		const uint16_t x_gap = player->x_gap;
		cycles((limit < x_gap) ? 34 : 32);
		if (x_gap <= limit)
		{
			cycles(18);
			in_reach = true;
		}
	}
	else
	{
		const uint16_t vel_y = player->vel_y;
		cycles((int16_t)vel_y < 0 ? 22 : 20);
		bool low_enough = (int16_t)vel_y < 0;
		if (!low_enough)
		{
			const uint16_t y_limit = player->ai_y_position_limit;
			const uint16_t pos_y = player->pos_y;
			cycles((pos_y < y_limit) ? 34 : 36);
			low_enough = y_limit <= pos_y;
		}
		if (low_enough)
		{
			const uint16_t x_limit = player->ai_x_gap_limit_ground;
			const uint16_t x_gap = player->x_gap;
			cycles((x_limit < x_gap) ? 34 : 32);
			if (x_gap <= x_limit)
			{
				const uint16_t y_limit = player->ai_y_gap_limit;
				const uint16_t y_gap = player->y_gap;
				cycles((y_limit < y_gap) ? 34 : 32);
				if (y_gap <= y_limit)
				{
					cycles(10);
					cycles(18);
					in_reach = true;
				}
			}
		}
	}
	if (in_reach)
	{
		bool no_special = false;
		player_methods(player).cpu_air_action_dispatch(frame_word, loader_facing, scratch, leftover_word, opponent.address, anim_loader, no_special);
		cycles((!no_special) ? 10 : 8);
		if (!no_special)
			air_special_start(player, frame_word, loader_facing, scratch, opponent.address, anim_loader);
		else
			air_attack_start(player, frame_word, opponent.address);
		set_low_word(overlap_flag, leftover_word);
		return;
	}
	const uint8_t character_again = player->character;
	cycles((character_again != CHAR_DHALSIM) ? 26 : 24);
	if (character_again != CHAR_DHALSIM)
	{
		jump_count();
		return;
	}
	const uint8_t throw_try = player->throw_try;
	cycles((throw_try == 0u) ? 22 : 20);
	if (throw_try == 0u)
	{
		jump_count();
		return;
	}
	cycles(20);
	bool in_height = false;
	player_methods(player).dhalsim_cpu_drill_height_check(frame_word, loader_facing, scratch, opponent.address, anim_loader, in_height);
	cycles(in_height ? 10 : 8);
	if (in_height)
	{
		air_attack_start(player, frame_word, opponent.address);
		set_low_word(overlap_flag, leftover_word);
		return;
	}
	cycles(10);
	jump_count();
}

/* The computer's jump, its substate 4 (cpu_neutral_jump's): the round's result, the facing, then the attack commit:
   committed, the committed answer ladder (the jump's timer byte cleared before it and before the attack), and
   else the attack's decision (ai::shared_decision_c); not committed, the answer ladder, and else the jump's timer
   (at most 7) counted down, back to standing when it runs out. 'frame_word' handed to the answers (the original's
   D1). 'loader_facing' the facing latch, then the facing the loader leaves (the original's D2). 'anim_record' the
   animation record (the original's A0). */
void cpu_jump_decide(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
		ai(player).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
	else
	{
		cycles(18);
		no = ai(player).facing_vs_latch_predicate();
		cycles((!no) ? 10 : 12);
		if (!no)
			ai::shared_decision_a(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, player);
		else
		{
			cycles(18);
			no = ai(player).attack_commit_predicate();
			cycles((!no) ? 10 : 8);
			if (!no)
			{
				/* (the committed ladder with the timer's clears in its steps: not answer_ladder) */
				player->speed_select_timer &= 0xFFu;
				cycles(34);
				uint32_t answer = 0;
				bool none = false;
				ai(player).request_answer(answer, none);
				cycles((!none) ? 10 : 12);
				if (!none)
					ai(player).request_answer_apply((uint8_t)answer, frame_word, anim_record);
				else
				{
					cycles(18);
					ai(player).threat_answer(answer, none);
					cycles((!none) ? 10 : 12);
					if (!none)
						ai(player).threat_answer_apply((uint8_t)answer, frame_word, loader_facing, anim_record);
					else
					{
						player->speed_select_timer &= 0xFFu;
						cycles(34);
						no = ai(player).attack_active_predicate();
						cycles((!no) ? 10 : 12);
						if (!no)
							ai(player).attack_state_enter_mode_2();
						else
						{
							cycles(18);
							no = ai(player).attack_flag_predicate();
							cycles((!no) ? 10 : 12);
							if (!no)
								ai(player).block_state_setter((uint8_t)answer, frame_word, loader_facing, anim_record, anim_loader);
							else
							{
								cycles(10);
								ai(player).shared_decision_c(frame_word, loader_facing, anim_record, anim_loader);
							}
						}
					}
				}
			}
			else
			{
				cycles(18);
				if (!answer_ladder(player, false, frame_word, loader_facing, anim_record, anim_loader))
				{
					const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
					cycles((timer < 8u) ? 26 : 24);
					if (timer >= 8u)
					{
						player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x700u;
						cycles(16);
					}
					const uint8_t timer_before = (uint8_t)(player->speed_select_timer >> 8u);
					player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer_before - 1u & 0xFFu) << 8u);
					cycles((timer_before == 1u) ? 26 : 28);
					if (timer_before == 1u)
						cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, player);
					else
						cycles(16);
				}
			}
		}
	}
	p_player = player;
}

/* The computer's jump, its substate 6 (on a wall): when the cling's frames run out it jumps off the other way
   (substate 2, velocity 0x400 by 0x600, the facing turned), Chun-Li with the animation group 0x4E, the others
   0x52. 'group_word' low word: the animation group the jump off leaves (the original's D1). */
void player_methods::cpu_jump_wall_cling(uint8_t anim_index, uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t anim_group = group_word;

	const uint8_t frames = player->wall_cling_frames;
	player->wall_cling_frames = frames - 1u;
	cycles((frames != 1u) ? 26 : 24);
	if (frames != 1u)
		cycles(16);
	else
	{
		player->substate = JUMP_AIRBORNE;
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
		const uint8_t character = player->character;
		cycles((character == CHAR_CHUN) ? 34 : 32);
		if (character != CHAR_CHUN)
		{
			anim_group = 0x52u;
			cycles(8);
		}
		cycles(10);
		anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	}
	set_low_word(group_word, anim_group);
}

/* The computer's jump, its substate 8 (after an air special): the hit freeze counted down, then the jump's count.
   'frame_word' the frame word the jump count leaves (the original's D1). 'loader_facing' the facing latch, then the
   facing the loader leaves (the original's D2). 'anim_loader' the animation loader's address (the original's A4). */
void player_methods::cpu_jump_flight(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t hitfreeze_counter = player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 22 : 20);
	if (hitfreeze_counter == 0u)
	{
		cycles(10);
		ai(player).cpu_jump_count(frame_word, loader_facing, third, anim_loader, anim_record);
		return;
	}
	player->hitfreeze_counter--;
	cycles(32);
}

/* The character's air action for cpu_jump_airborne (0x07C526): its handler by the character (Akuma's 0x10) from
   the table at char_dispatch_d_action; the negative flag it hands back says no special. 'group_word' low word: the
   animation's group the action leaves (the original's D1). 'loader_facing' the facing the loader leaves (the
   original's D2). 'scratch' the action setup leftover (the original's D3). 'leftover_word' low word: the action
   setup leftover (the original's D4). 'action_handler' the character's air action handler address (the original's
   A0). 'anim_loader' the animation loader's address (the original's A4). */
void player_methods::cpu_air_action_dispatch(uint32_t &group_word, uint32_t &loader_facing, uint32_t &scratch, uint32_t &leftover_word, uint32_t &action_handler, uint32_t &anim_loader, bool &p_negative)
{
	uint32_t setup_leftover = leftover_word;

	uint16_t char_x4 = player->character;
	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma == 0u) ? 38 : 36);
	if (char_akuma != 0u)
	{
		char_x4 = 0x10u;
		cycles(4);
	}
	char_x4 = (uint16_t)((uint32_t)char_x4 << 2);
	uint32_t handler = PROGRAM32(char_dispatch_d_action_ADDRESS + char_x4);
	cycles(36);
	switch (handler)
	{
	case ryu_cpu_jump_attack_start_ADDRESS:
		ryu_cpu_jump_attack_start(group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case honda_cpu_jump_attack_start_ADDRESS:
		honda_cpu_jump_attack_start(group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case blanka_cpu_jump_attack_start_ADDRESS:
		blanka_cpu_jump_attack_start(group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case guile_cpu_jump_attack_start_ADDRESS:
		guile_cpu_jump_attack_start(player, group_word, loader_facing, scratch, setup_leftover, handler, anim_loader, p_negative);
		break;
	case ken_cpu_jump_attack_start_ADDRESS:
		ken_cpu_jump_attack_start(group_word, loader_facing, scratch, setup_leftover, handler, anim_loader, p_negative);
		break;
	case chun_cpu_jump_attack_ADDRESS:
		chun(player).cpu_jump_attack(group_word, loader_facing, scratch, setup_leftover, handler, anim_loader, p_negative);
		break;
	case zangief_cpu_jump_attack_start_ADDRESS:
		zangief_cpu_jump_attack_start(player, group_word, loader_facing, scratch, setup_leftover, handler, anim_loader, p_negative);
		break;
	case dhalsim_cpu_jump_attack_start_ADDRESS:
		dhalsim_cpu_jump_attack_start((uint8_t)char_x4, group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case dictator_cpu_jump_attack_start_ADDRESS:
		dictator_cpu_jump_attack_start(group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case sagat_cpu_jump_attack_start_ADDRESS:
		sagat_cpu_jump_attack_start(group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case boxer_cpu_jump_attack_start_ADDRESS:
		boxer_cpu_jump_attack_start(player, group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case claw_cpu_jump_attack_start_ADDRESS:
		claw_cpu_jump_attack_start(group_word, loader_facing, scratch, setup_leftover, handler, anim_loader, p_negative);
		break;
	case cammy_cpu_jump_attack_start_ADDRESS:
		cammy_cpu_jump_attack_start(group_word, loader_facing, scratch, setup_leftover, handler, anim_loader, p_negative);
		break;
	case hawk_cpu_jump_attack_start_ADDRESS:
		hawk_cpu_jump_attack_start(player, group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case fei_cpu_jump_attack_start_ADDRESS:
		fei_cpu_jump_attack_start(group_word, loader_facing, scratch, setup_leftover, handler, anim_loader, p_negative);
		break;
	case deejay_cpu_jump_attack_start_ADDRESS:
		deejay_cpu_jump_attack_start(char_x4, player, group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	case akuma_cpu_jump_attack_start_ADDRESS:
		akuma_cpu_jump_attack_start(group_word, loader_facing, scratch, handler, anim_loader, p_negative);
		break;
	default:
		invalid_jump(handler);
	}
	set_low_word(leftover_word, setup_leftover);
	action_handler = handler;
}

/* The computer's land state (state 6), its walk: its substate's handler by the table at 0x07C58E. 'frame_word' the
   jump word from the table, then the frame word the handler leaves (the original's D1). 'loader_facing' the facing
   latch, then the facing the loader leaves (the original's D2). 'anim_record' the animation record (the original's
   A0). */
void cpu_walk_substate_dispatch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t substate = p_player->substate;
	set_low_word(frame_word, cpu_walk_substate_dispatch_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case WALK_COMMIT_DECIDE:
		cpu_walk_commit_decide(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case WALK_DECIDE:
		cpu_walk_decide(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cpu_walk_substate_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's walk, its substate 0: the animation's step, the round's result, then the attack commit:
   committed, on to the substate 2 and the committed answer ladder, else back to crouching when the animation
   has ended or its animation group 0xE at the same frame; not committed, standing unless the decision flags' bit
   1 is set, the answer ladder, and back to standing when the animation has ended. 'frame_word' the frame word the
   animation step leaves (low word) (the original's D1). 'loader_facing' the facing latch, then the facing the loader
   leaves (the original's D2). 'anim_record' the animation record (the original's A0). */
void cpu_walk_commit_decide(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	cycles(18);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
	{
		ai(p_player).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles(18);
	no = ai(p_player).attack_commit_predicate();
	cycles((!no) ? 10 : 8);
	if (!no)
	{
		p_player->substate += 2u;
		cycles(34);
		if (answer_ladder(p_player, true, frame_word, loader_facing, anim_record, anim_loader))
			return;
		const uint16_t frame = p_player->anim_frame;
		cycles((int16_t)frame < 0 ? 22 : 24);
		if ((int16_t)frame < 0)
		{
			cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
		uint32_t anim_index = (uint8_t)p_player->anim_frame;
		const uint16_t frames_left = p_player->anim_frames_left;
		set_low_word(frame_word, 0xEu);
		cycles(50);
		bool negative = false;
		set_animation(p_player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		p_player->anim_frames_left = frames_left;
		cycles(28);
		return;
	}
	const uint8_t decision_flags = p_player->ai_decision_flags;
	cycles((decision_flags & 2u) == 0u ? 26 : 28);
	if ((decision_flags & 2u) == 0u)
	{
		cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(18);
	if (answer_ladder(p_player, false, frame_word, loader_facing, anim_record, anim_loader))
		return;
	const uint16_t frame = p_player->anim_frame;
	cycles((int16_t)frame < 0 ? 22 : 24);
	if ((int16_t)frame < 0)
	{
		cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(16);
}

/* The computer's walk, its substate 2: the animation's step, the round's result, then the attack commit: not
   committed, the answer ladder, then back to standing when the animation has ended, else back to the substate 0
   with its animation group 0xC at the same frame; committed, the committed answer ladder and back to crouching
   when the animation has ended. 'frame_word' the frame word the animation step leaves (low word) (the original's
   D1). 'loader_facing' the facing latch, then the facing the loader leaves (the original's D2). 'anim_record' the
   animation record (the original's A0). */
void cpu_walk_decide(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, anim_record);
	cycles(18);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
	{
		ai(p_player).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles(18);
	no = ai(p_player).attack_commit_predicate();
	cycles(no ? 10 : 8);
	if (no)
	{
		cycles(18);
		if (answer_ladder(p_player, false, frame_word, loader_facing, anim_record, anim_loader))
			return;
		const uint16_t frame = p_player->anim_frame;
		cycles((int16_t)frame < 0 ? 22 : 24);
		if ((int16_t)frame < 0)
		{
			cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
		p_player->substate = WALK_COMMIT_DECIDE;
		const uint16_t frames_left = p_player->anim_frames_left;
		uint32_t anim_index = (uint8_t)p_player->anim_frame;
		set_low_word(frame_word, 0xCu);
		cycles(66);
		bool negative = false;
		set_animation(p_player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		p_player->anim_frames_left = frames_left;
		cycles(28);
		return;
	}
	cycles(18);
	if (answer_ladder(p_player, true, frame_word, loader_facing, anim_record, anim_loader))
		return;
	const uint16_t frame = p_player->anim_frame;
	cycles((int16_t)frame < 0 ? 22 : 24);
	if ((int16_t)frame < 0)
	{
		cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(16);
}

/* The computer's block (state 8): its substate's handler by the table at 0x07C6B4. 'frame_word' the jump word from
   the table, then the frame word the handler leaves (the original's D1). 'loader_facing' the facing latch, then the
   facing the loader leaves (the original's D2). 'anim_record' the animation record (the original's A0). */
void cpu_block_substate_dispatch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t substate = p_player->substate;
	set_low_word(frame_word, cpu_block_substate_dispatch_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case BLOCK_STANDING:
		cpu_block_standing(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player.address);
		return;
	case BLOCK_STANDING_RELEASE:
		cpu_block_standing_release(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case BLOCK_CROUCHING:
		cpu_block_crouching(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player.address);
		return;
	case BLOCK_CROUCHING_RELEASE:
		cpu_block_crouching_release(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cpu_block_substate_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's standing block, its substate 0: the round's result, the facing, the animation's step, the
   request's and the threat's answers; then without a block wanted the block stance by the script
   (cpu_block_stance_set), with the script's opcode 1 the block's animation 0x16, else the block's decision. (The
   player is read from A6 at each use, as the original reads it.) 'frame_word' the frame word the animation step
   leaves (low word) (the original's D1). 'loader_facing' the facing latch, then the facing the loader leaves (the
   original's D2). 'push_scratch' the push separation leftover (the original's D3). 'anim_record' the animation
   record (the original's A0). 'anim_loader' the animation loader's address (the original's A4). 'player_address' the
   player's address, read at each use (the original's A6). */
void cpu_block_standing(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &player_address)
{
	const auto player = [&]() { return ram_ptr<struct player>(pointer_to(player_address)); };

	cycles(18);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
	{
		ai(player()).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles(18);
	no = ai(player()).facing_vs_latch_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
	{
		ai::shared_decision_a(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, player_address);
		return;
	}
	cycles(18);
	anim::advance(player(), frame_word, anim_record);
	cycles(18);
	uint32_t answer = 0;
	if (answer_request_or_threat(player(), answer, frame_word, loader_facing, anim_record))
		return;
	cycles(18);
	no = ai(player()).attack_flag_predicate();
	cycles(no ? 10 : 8);
	if (no)
	{
		anim_loader = cpu_block_stance_set(player(), frame_word, loader_facing, push_scratch, anim_record);
		return;
	}
	cycles(18);
	no = ai(player()).opcode_eq_one_predicate();
	cycles((!no) ? 10 : 8);
	if (!no)
	{
		ai(player()).block_crouching(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	}
	cycles(10);
	ai(player()).block_decision_cpu_block(frame_word, loader_facing, anim_record, anim_loader);
}

/* Sets the computer's block stance by its script (with the opcode 1 the substate 6 with the animation group 0x18
   and the block's decision; else the substate 2 with 0x14 and the computer's block decision), each at the
   animation's frame. 'group_word' low word: the animation group set (the original's D1). 'loader_facing' the facing
   latch, then the facing the loader leaves (the original's D2). 'frames_word' low word: the animation's frames left
   (the original's D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader's
   address (the original's A4). */
uint32_t cpu_block_stance_set(ram_ptr<struct player> player, uint32_t &group_word, uint32_t &loader_facing, uint32_t &frames_word, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	uint16_t frames_left = 0;
	uint32_t anim_group = 0;

	cycles(18);
	const bool not_opcode_1 = ai(player).opcode_eq_one_predicate();
	cycles((!not_opcode_1) ? 10 : 8);
	bool negative = false;
	if (!not_opcode_1)
	{
		player->substate = BLOCK_CROUCHING_RELEASE;
		uint32_t anim_index = (uint8_t)player->anim_frame;
		anim_group = 0x18u;
		frames_left = player->anim_frames_left;
		cycles(66);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		player->anim_frames_left = frames_left;
		cycles(12);
		ai(player).block_decision(anim_group, loader_facing, anim_record, anim_loader);
	}
	else
	{
		player->substate = BLOCK_STANDING_RELEASE;
		uint32_t anim_index = (uint8_t)player->anim_frame;
		frames_left = player->anim_frames_left;
		anim_group = 0x14u;
		cycles(66);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
		player->anim_frames_left = frames_left;
		cycles(22);
		ai(player).block_decision_cpu_block(anim_group, loader_facing, anim_record, anim_loader);
	}
	set_low_word(group_word, anim_group);
	set_low_word(frames_word, frames_left);
	return anim_loader;
}

/* The computer's block, its substate 2: the animation's step and back to standing when it has ended; else the
   request's and the threat's answers, a block wanted (ai::block_by_opcode), with the script's opcode 1 the
   substate 6 with the animation group 0x18 at the same frame and the block's decision, else the computer's block
   decision. 'frame_word' the frame word the animation step leaves (low word) (the original's D1). 'loader_facing'
   the facing latch, then the facing the loader leaves (the original's D2). 'anim_frames_left' the push separation
   leftover, then the animation's frames left (low word) (the original's D3). 'anim_record' the animation record (the
   original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void cpu_block_standing_release(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_frames_left, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint16_t frame = player->anim_frame;
	cycles((int16_t)frame < 0 ? 22 : 24);
	if ((int16_t)frame < 0)
		cpu_neutral_stand(frame_word, loader_facing, anim_frames_left, overlap_flag, anim_record, anim_loader, player);
	else
	{
		cycles(18);
		uint32_t answer = 0;
		if (!answer_request_or_threat(player, answer, frame_word, loader_facing, anim_record))
		{
			cycles(18);
			bool no = ai(player).attack_flag_predicate();
			cycles((!no) ? 10 : 12);
			if (!no)
				ai(player).block_by_opcode(frame_word, loader_facing, anim_frames_left, anim_record, anim_loader);
			else
			{
				cycles(18);
				no = ai(player).opcode_eq_one_predicate();
				cycles((!no) ? 10 : 8);
				if (!no)
				{
					player->substate = BLOCK_CROUCHING_RELEASE;
					uint32_t anim_index = (uint8_t)player->anim_frame;
					set_low_word(frame_word, 0x18u);
					set_low_word(anim_frames_left, player->anim_frames_left);
					cycles(66);
					bool negative = false;
					set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
					player->anim_frames_left = anim_frames_left;
					cycles(12);
					ai(player).block_decision(frame_word, loader_facing, anim_record, anim_loader);
				}
				else
				{
					cycles(10);
					ai(player).block_decision_cpu_block(frame_word, loader_facing, anim_record, anim_loader);
				}
			}
		}
	}
	p_player = player;
}

/* The computer's crouching block, its substate 4: as cpu_block_standing, with the script's opcode 1 the block's
   animation 0x12, else the block's decision. (The player is read from A6 at each use, as the original reads it.)
   'frame_word' the frame word the animation step leaves (low word) (the original's D1). 'loader_facing' the facing
   latch, then the facing the loader leaves (the original's D2). 'anim_record' the animation record (the original's
   A0). 'player_address' the player's address, read at each use (the original's A6). */
void cpu_block_crouching(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &player_address)
{
	const auto player = [&]() { return ram_ptr<struct player>(pointer_to(player_address)); };

	cycles(18);
	bool no = ai::round_winner_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
	{
		ai(player()).round_result_setter(frame_word, loader_facing, anim_record, anim_loader);
		return;
	}
	cycles(18);
	no = ai(player()).facing_vs_latch_predicate();
	cycles((!no) ? 10 : 12);
	if (!no)
	{
		ai::shared_decision_a(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, player_address);
		return;
	}
	cycles(18);
	anim::advance(player(), frame_word, anim_record);
	cycles(18);
	uint32_t answer = 0;
	if (answer_request_or_threat(player(), answer, frame_word, loader_facing, anim_record))
		return;
	cycles(18);
	no = ai(player()).attack_flag_predicate();
	cycles(no ? 10 : 12);
	if (no)
	{
		anim_loader = cpu_block_stance_set(player(), frame_word, loader_facing, push_scratch, anim_record);
		return;
	}
	cycles(18);
	no = ai(player()).opcode_eq_one_predicate();
	cycles(no ? 10 : 12);
	if (no)
	{
		ai(player()).block_standing(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	}
	cycles(10);
	ai(player()).block_decision(frame_word, loader_facing, anim_record, anim_loader);
}

/* The computer's block, its substate 6: the animation's step and back to crouching when it has ended; else the
   request's and the threat's answers, a block wanted (ai::block_by_opcode), without the script's opcode 1 the
   substate 2 with the animation group 0x14 at the same frame and the computer's block decision, else the block's
   decision. 'frame_word' the frame word the animation step leaves (low word) (the original's D1). 'loader_facing'
   the facing latch, then the facing the loader leaves (the original's D2). 'anim_frames_left' the push separation
   leftover, then the animation's frames left (low word) (the original's D3). 'anim_record' the animation record (the
   original's A0). 'anim_loader' the animation loader's address (the original's A4). */
void cpu_block_crouching_release(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_frames_left, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;

	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const uint16_t frame = player->anim_frame;
	cycles((int16_t)frame < 0 ? 22 : 24);
	if ((int16_t)frame < 0)
		cpu_neutral_crouch(frame_word, loader_facing, anim_frames_left, overlap_flag, anim_record, anim_loader, player);
	else
	{
		cycles(18);
		uint32_t answer = 0;
		if (!answer_request_or_threat(player, answer, frame_word, loader_facing, anim_record))
		{
			cycles(18);
			bool no = ai(player).attack_flag_predicate();
			cycles((!no) ? 10 : 12);
			if (!no)
				ai(player).block_by_opcode(frame_word, loader_facing, anim_frames_left, anim_record, anim_loader);
			else
			{
				cycles(18);
				no = ai(player).opcode_eq_one_predicate();
				cycles(no ? 10 : 12);
				if (no)
				{
					player->substate = BLOCK_STANDING_RELEASE;
					uint32_t anim_index = (uint8_t)player->anim_frame;
					set_low_word(anim_frames_left, player->anim_frames_left);
					set_low_word(frame_word, 0x14u);
					cycles(66);
					bool negative = false;
					set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
					player->anim_frames_left = anim_frames_left;
					cycles(22);
					ai(player).block_decision_cpu_block(frame_word, loader_facing, anim_record, anim_loader);
				}
				else
				{
					cycles(10);
					ai(player).block_decision(frame_word, loader_facing, anim_record, anim_loader);
				}
			}
		}
	}
	p_player = player;
}

/* The computer's normal attack (state 0x0A): the character's own action engine (Akuma's 0x10) from the table at
   char_dispatch_l_action. 'loader_facing' the facing latch, then the facing the loader leaves (the original's D2).
   'frames_left' handed to the character's action engine (the original's D3). 'throw_reach' handed to the character's
   action engine (the original's D4). 'anim_loader' the animation loader's address (the original's A4). Returns the
   character's action engine address (the original's A0). */
uint32_t cpu_state_normal(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint16_t char_x4 = p_player->character;
	const uint8_t char_akuma = p_player->char_akuma;
	cycles((char_akuma == 0u) ? 34 : 32);
	if (char_akuma != 0u)
	{
		char_x4 = 0x10u;
		cycles(4);
	}
	char_x4 = (uint16_t)((uint32_t)(int8_t)char_x4 << 2);
	uint32_t action_handler = PROGRAM32(char_dispatch_l_action_ADDRESS + (int16_t)char_x4);
	cycles(40);
	switch (action_handler)
	{
	case ryu_cpu_hitfreeze_gate_ADDRESS:
		ryu::cpu_hitfreeze_gate(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case honda_cpu_dispatch_ADDRESS:
		honda::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case blanka_cpu_dispatch_ADDRESS:
		blanka::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case guile_cpu_dispatch_ADDRESS:
		guile::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case ken_cpu_hitfreeze_gate_ADDRESS:
		ken::cpu_hitfreeze_gate(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case chun_cpu_dispatch_ADDRESS:
		chun::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case zangief_cpu_dispatch_ADDRESS:
		zangief::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case dhalsim_cpu_dispatch_ADDRESS:
		dhalsim::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case dictator_cpu_dispatch_ADDRESS:
		dictator::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case sagat_cpu_dispatch_ADDRESS:
		sagat::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case boxer_cpu_dispatch_ADDRESS:
		boxer::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case claw_cpu_dispatch_ADDRESS:
		claw::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case cammy_cpu_hitfreeze_gate_ADDRESS:
		cammy::cpu_hitfreeze_gate(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case hawk_cpu_hitfreeze_gate_ADDRESS:
		hawk::cpu_hitfreeze_gate(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case fei_cpu_hitfreeze_gate_ADDRESS:
		fei::cpu_hitfreeze_gate(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case deejay_cpu_dispatch_ADDRESS:
		deejay::cpu_dispatch(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	case akuma_cpu_hitfreeze_gate_ADDRESS:
		akuma::cpu_hitfreeze_gate(char_x4, frame_word, loader_facing, frames_left, throw_reach, action_handler, anim_loader, p_player);
		return action_handler;
	default:
		invalid_jump(action_handler);
	}
	return action_handler;
}

/* The computer's special move state (0x0C): a bare return (the hit, win, lose and thrown states go to the human
   side's handlers, below). */
void cpu_state_special(void)
{
	cycles(16);
}

/* The computer's hit state (0x0E of cpu_state_dispatch's table at 0x07BC64): the human side's. 'frame_word' handed
   to the hit state (the original's D1). 'frames_left' handed to the hit state (the original's D3). 'kept_word'
   handed to the hit state (the original's D4). */
void cpu_state_hit(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_player)
{
	cycles(12);
	player_arm_hit(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
}

/* The computer's win state (0x10 of cpu_state_dispatch's table): the human side's. 'frame_word' handed to the win or
   lose state (the original's D1). 'frames_left' handed to the win or lose state (the original's D3). */
void player_methods::cpu_state_win(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(12);
	player_arm_winlose(player, frame_word, loader_facing, frames_left, anim_record, anim_loader);
}

/* The computer's lose state (0x12 of cpu_state_dispatch's table): the human side's. 'frame_word' handed to the win
   or lose state (the original's D1). 'frames_left' handed to the win or lose state (the original's D3). */
void player_methods::cpu_state_lose(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(12);
	player_arm_winlose(player, frame_word, loader_facing, frames_left, anim_record, anim_loader);
}

/* The computer's thrown state (0x14 of cpu_state_dispatch's table): the human side's. 'frame_word' handed to the
   thrown state (the original's D1). */
void cpu_state_thrown(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_player)
{
	cycles(12);
	player_arm_thrown(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* The computer player's KO state: player_ko_dispatch. 'frame_word' handed to the KO state (the original's D1). */
void player_methods::cpu_state_ko(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	cycles(12);
	player_ko_dispatch(player, frame_word, loader_facing, sound_third, anim_loader);
}

/* Whether the opponent is within reach behind the player with the direction away held (for state_pred_a): the zero
   flag clear when the opponent is on the side the player faces away from (facing left: to its right; facing
   right: to its left within its reach_override) and the input's direction bit for that side (2 or 1) is held; set
   otherwise, with d3 = 0. d2's low word is left with the distance. 'distance_word' low word: the distance (the
   original's D2). 'cleared' 0 when the probe fails (the original's D3). */
void player_methods::reach_probe(uint8_t curr_input, ram_ptr<struct player> player_2, uint32_t &distance_word, uint32_t &cleared, bool &p_zero)
{
	uint16_t distance = 0;

	const uint16_t pos_x = (uint16_t)player->pos_x;
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 34 : 32);
	if (facing == FACING_LEFT)
	{
		const uint16_t gap = pos_x - player_2->pos_x;
		distance = gap;
		cycles((int16_t)gap >= 0 ? 22 : 20);
		if ((int16_t)gap < 0)
		{
			const uint16_t before = distance;
			distance = (uint16_t)(0u - before);
			cycles((before <= 0u) ? 26 : 24);
			if (before <= 0u)
			{
				p_zero = true;
				cleared = 0u;
				cycles(20);
			}
			else
			{
				p_zero = (curr_input & 2u) == 0u;
				cycles(26);
			}
			set_low_word(distance_word, distance);
			return;
		}
	}
	else
	{
		const uint16_t gap = pos_x - player_2->pos_x;
		distance = gap;
		cycles((int16_t)gap < 0 ? 22 : 20);
		if ((int16_t)gap >= 0)
		{
			const uint16_t reach = player->reach_override;
			cycles((reach <= distance) ? 22 : 20);
			if (distance < reach)
			{
				p_zero = (curr_input & 1u) == 0u;
				cycles(26);
				set_low_word(distance_word, distance);
				return;
			}
		}
	}
	p_zero = true;
	cleared = 0u;
	cycles(20);
	set_low_word(distance_word, distance);
}

/* The AI's action bytes 3 to 7 (0x07D0D2; nothing in src/ calls it): the bit 'bit_index' set in the action byte,
   then ai::jump_attack_dispatch. 'ai_script_byte' the action byte, the bit set in it (the original's D0). 'work'
   handed to the dispatch (the original's D1). 'bit_index' the bit to set (low 5 bits), handed on (the original's
   D4). 'work_pointer' handed to the dispatch (the original's A0). */
void player_methods::jump_attack_bit_dispatch(uint16_t ai_script_byte, uint32_t work, uint32_t bit_index, uint32_t work_pointer)
{
	cycles((bit_index & 0x1Fu) > 0xFu ? 2 : 0);
	ai_script_byte |= shl32(1u, (int)(bit_index & 0x1Fu));
	cycles(34);
	uint32_t ignored = 0, ignored_2 = 0;
	ai(player).jump_attack_dispatch(ai_script_byte, work, ignored, ignored_2, bit_index, work_pointer);
}

/* The AI's jump-in check: with the check on and not yet taken, and the opponent's dizziness pending or the opponent
   dizzy, a strength roll at the rank 4: lost, the check taken for the retry's jitter (the zero flag set); won, the
   request 4 pending (the zero flag clear). A0 (p_player) is left on the opponent. 'roll_mask' the strength roll's
   mask (the original's D2). */
void jump_in_check(ram_ptr<struct player> player_2, uint32_t &roll_mask, ram_ref<struct player> p_player, bool &p_zero)
{
	const uint8_t check_on = player_2->ai_jump_in_check_on;
	cycles((check_on == 0u) ? 22 : 20);
	if (check_on == 0u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	const uint8_t taken = player_2->ai_jump_in_check_taken;
	cycles((taken != 0u) ? 22 : 20);
	if (taken != 0u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	p_player = pointer_to((int16_t)player_2->opponent);
	const uint8_t dizzy_suppress_pending = p_player->dizzy_suppress_pending;
	cycles((dizzy_suppress_pending != 0u) ? 34 : 32);
	if (dizzy_suppress_pending == 0u)
	{
		const uint8_t dizzy_suppress_b_pending = p_player->dizzy_suppress_b_pending;
		cycles((dizzy_suppress_b_pending != 0u) ? 22 : 20);
		if (dizzy_suppress_b_pending == 0u)
		{
			const uint8_t dizzy_flag = p_player->dizzy_flag;
			cycles((dizzy_flag == 0u) ? 22 : 20);
			if (dizzy_flag == 0u)
			{
				p_zero = true;
				cycles(20);
				return;
			}
		}
	}
	uint8_t rank = 4u;
	cycles(26);
	uint32_t ignored = 0;
	bool lost = p_zero;
	ai(player_2).strength_roll(rank, ignored, roll_mask, p_player.address, lost);
	cycles(lost ? 10 : 8);
	if (lost)
	{
		cycles(18);
		const uint32_t jitter = ai::retry_jitter();
		player_2->ai_jump_in_check_taken = jitter;
		cycles(12);
		p_zero = true;
		cycles(20);
		return;
	}
	player_2->ai_request_pending |= 1u;
	player_2->ai_request_check = 4u;
	p_zero = false;
	cycles(56);
}

/* The AI's pick of a threat to answer: the opponent's projectile (its +0x1D4, else +0x2AE) when that object is in
   its state 2 and on its way, at the rank of its animation (0xFE: the object's own +0x23) when within reach; else
   the opponent's attack (its cpu_attack_flag or attack_flag) at its animation's rank when within reach and the
   reach probe allows it. The zero flag is clear with the rank in ai_reach_rank; A0 (p_player) is left on the
   object or the opponent. 'front_side' 1 at or right of the front edge, 0 left, as the reach test leaves it (the
   original's D1). 'front_x' the front edge's x, as the reach test leaves it (the original's D4). */
void threat_pick(ram_ptr<struct player> player_2, uint32_t &front_side, uint32_t &front_x, uint32_t &p_ai_reach_rank, ram_ref<struct player> p_player, bool &p_zero)
{
	bool zero = p_zero;

	uint16_t projectile = mem_read16((int16_t)player_2->opponent + 0x1D4u);
	cycles((projectile != 0u) ? 34 : 32);
	bool has_projectile = projectile != 0u;
	int slot = 0;
	if (!has_projectile)
	{
		projectile = mem_read16((int16_t)player_2->opponent + 0x2AEu);
		cycles((projectile == 0u) ? 34 : 32);
		has_projectile = projectile != 0u;
		slot = 1;
	}
	/* (a port's reaction delay: a projectile, and below an attack, seen only once it has lasted) */
	const struct game_ai_seen_state &seen = ai_seen(player_2);
	if (has_projectile && ai_reaction_taken(seen.projectile_since[slot]))
	{
		p_player = pointer_to((int16_t)projectile);
		const uint8_t state = mem_read8(address_of(p_player) + 2u);
		cycles((state != 2u) ? 30 : 28);
		if (state == 2u)
		{
			const uint16_t life = mem_read16(address_of(p_player) + 0x2Au);
			cycles((int16_t)life < 0 ? 22 : 20);
			if ((int16_t)life >= 0)
			{
				set_low_byte(p_ai_reach_rank, mem_read8(mem_read32(address_of(p_player) + 0x1Au) + 0x17u));
				cycles((uint8_t)p_ai_reach_rank != 0xFEu ? 46 : 44);
				if ((uint8_t)p_ai_reach_rank == 0xFEu)
				{
					set_low_byte(p_ai_reach_rank, mem_read8(address_of(p_player) + 0x23u));
					cycles(12);
				}
				cycles(18);
				ai(p_player).reach((uint8_t)p_ai_reach_rank, player_2, front_side, front_x, zero);
				cycles((!zero) ? 10 : 8);
				if (!zero)
				{
					player_2->ai_reach_rank = p_ai_reach_rank;
					cycles(32);
					p_zero = false;
					return;
				}
			}
		}
	}
	p_player = pointer_to((int16_t)player_2->opponent);
	const uint8_t cpu_attack_flag = p_player->cpu_attack_flag;
	cycles((cpu_attack_flag != 0u) ? 34 : 32);
	if (cpu_attack_flag == 0u)
	{
		const uint8_t attack_flag = p_player->attack_flag;
		cycles((attack_flag == 0u) ? 22 : 20);
		if (attack_flag == 0u)
		{
			cycles(20);
			p_zero = true;
			return;
		}
	}
	const uint8_t rank = ANIM_RECORD(p_player->anim_ptr)->ai_reach_rank;
	set_low_byte(p_ai_reach_rank, rank);
	cycles((int8_t)rank < 0 ? 38 : 36);
	if ((int8_t)rank < 0 || !ai_reaction_taken(seen.attack_since))
	{
		cycles(20);
		p_zero = true;
		return;
	}
	cycles(18);
	ai(p_player).reach((uint8_t)p_ai_reach_rank, player_2, front_side, front_x, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(20);
		p_zero = true;
		return;
	}
	cycles(18);
	player_methods(p_player).ai_reach_probe(player_2, p_ai_reach_rank, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(20);
		p_zero = true;
		return;
	}
	player_2->ai_reach_rank = p_ai_reach_rank;
	cycles(32);
	p_zero = false;
}

/* The AI's reach probe on this player's (the opponent's) action d6: for the actions 6 and 0x18 in the air, near
   either side of the screen (under 0x60 or from 0x120 on), moving toward that side and within the x gap of the
   computer's (player_2's) reach data (its +0x2E, by its character; Akuma's 0x10), the action becomes 0x17. The
   zero flag is always clear. 'probed_action' the opponent's action, 0x17 when it becomes so (the original's D6). */
void player_methods::ai_reach_probe(ram_ptr<struct player> player_2, uint32_t &probed_action, bool &p_zero)
{
	const uint32_t action = probed_action;

	cycles((uint8_t)action == 6u ? 18 : 16);
	if ((uint8_t)action != 6u)
	{
		cycles((uint8_t)action != 0x18u ? 18 : 20);
		if ((uint8_t)action != 0x18u)
		{
			p_zero = false;
			cycles(20);
			return;
		}
	}
	const uint8_t air_state = player->air_state;
	cycles((air_state == 0u) ? 22 : 24);
	if (air_state == 0u)
	{
		p_zero = false;
		cycles(20);
		return;
	}
	uint8_t character = player_2->character;
	const uint8_t char_akuma = player_2->char_akuma;
	cycles((char_akuma == 0u) ? 34 : 32);
	if (char_akuma != 0u)
	{
		character = 0x10u;
		cycles(8);
	}
	const uint16_t reach_x_gap = mem_read16(TABLE32(ai_reach_data, (uint32_t)(int16_t)((uint32_t)(int8_t)character << 2)) + 0x2Eu);
	const uint16_t screen_pos = (uint16_t)(player->pos_x - screen_x);
	cycles((screen_pos < 0x60u) ? 98 : 96);
	if (screen_pos < 0x60u)
	{
		const uint16_t vel_x = player->vel_x;
		cycles((int16_t)vel_x >= 0 ? 22 : 20);
		if ((int16_t)vel_x >= 0)
		{
			p_zero = false;
			cycles(20);
			return;
		}
		const uint16_t x_gap = player->x_gap;
		cycles((reach_x_gap < x_gap) ? 22 : 20);
		if (reach_x_gap < x_gap)
		{
			p_zero = false;
			cycles(20);
			return;
		}
		cycles(4);
		p_zero = false;
		cycles(20);
		probed_action = 0x17u;
		return;
	}
	cycles((screen_pos < 0x120u) ? 18 : 16);
	if (screen_pos < 0x120u)
	{
		p_zero = false;
		cycles(20);
		return;
	}
	const uint16_t vel_x = player->vel_x;
	cycles((int16_t)vel_x < 0 ? 22 : 20);
	if ((int16_t)vel_x < 0)
	{
		p_zero = false;
		cycles(20);
		return;
	}
	const uint16_t x_gap = player->x_gap;
	cycles((reach_x_gap < x_gap) ? 22 : 20);
	if (reach_x_gap < x_gap)
	{
		p_zero = false;
		cycles(20);
		return;
	}
	cycles(14);
	p_zero = false;
	cycles(20);
	probed_action = 0x17u;
}

/* Whether the computer fires its projectile now: with a request and its timer running, by a random bit of its
   strength level's chances (0x7DEB6): the timer counted down, the opponent's last hit id cleared and the zero flag
   clear; else the zero flag set (the request cleared when there was none or the timer had run out). 'draw_word' low
   word: the random draw's taps (the original's D1). 'chance_mask' the strength level's chance bits (the original's
   D2). 'work_pointer' left on the chances, then on the opponent. */
void player_methods::ai_projectile_gate(uint32_t &draw_word, uint32_t &chance_mask, ram_ref<struct player> work_pointer, bool &p_zero)
{
	const uint8_t request = player->ai_projectile_request;
	cycles((request == 0u) ? 22 : 20);
	if (request == 0u)
	{
		player->ai_projectile_request = 0u;
		cycles(16);
		p_zero = true;
		cycles(20);
		return;
	}
	const uint8_t timer = player->ai_projectile_timer;
	cycles((timer == 0u) ? 22 : 20);
	if (timer == 0u)
	{
		player->ai_projectile_request = 0u;
		cycles(16);
		p_zero = true;
		cycles(20);
		return;
	}
	work_pointer = pointer_to(0x7DEB6u + (int16_t)((uint32_t)player->strength_level << 2));
	chance_mask = DATA32(address_of(work_pointer));
	cycles(68);
	uint32_t random = 0, taps_word = 0;
	bool ignored_zero = p_zero;
	random = rng(taps_word, ignored_zero);
	const uint32_t drawn_bit = shl32(1u, (int)(random & 0x1Fu));
	cycles((chance_mask & drawn_bit) == 0u ? 24 : 22);
	if ((chance_mask & drawn_bit) == 0u)
	{
		cycles(20);
		set_low_word(draw_word, taps_word);
		p_zero = true;
		return;
	}
	player->ai_projectile_timer--;
	work_pointer = pointer_to((int16_t)player->opponent);
	work_pointer->hit_id_last = 0u;
	cycles(64);
	set_low_word(draw_word, taps_word);
	p_zero = false;
}
