/**
 *    Name:        players/thrown_ko.cpp
 *    Description: the players' knockdowns, throws and knock-outs: the knockdown bodies of hit reactions 0x1C,
 *                 0x1E, 0x3A and 0x3E, the thrown bodies, the win, lose and draw falls, the KO states and
 *                 their flight (the KO record), the stun's recovery, the hit's commit and take (Claw's weapon
 *                 roll), the block predicate, the state setters and per-character calls the players' state
 *                 machines share, and the computer's player by its phase (its start, its fight, its state)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
/* The substates of the knockdown and thrown bodies (each body's own table: hit_body_3e_substate,
   thrown_body_00_substate, ...): the launch, the flight until the KO record ends, then the down timer,
   recovery roll and final the hit bodies share (player_states.cpp). */
enum knockdown_substate : uint16_t
{
	KNOCKDOWN_LAUNCH = 0,
	KNOCKDOWN_FLIGHT = 2,
	KNOCKDOWN_DOWN_TIMER = 4,
	KNOCKDOWN_RECOVERY_ROLL = 6,
	KNOCKDOWN_FINAL = 8,
};

/* The substates of thrown body 0x10 (thrown_body_10_substate), which flies by its own speeds. */
enum thrown_10_substate : uint16_t
{
	THROWN_10_LAUNCH = 0,
	THROWN_10_FLIGHT = 2,
	THROWN_10_LAND = 4,
	THROWN_10_DOWN = 6,
	THROWN_10_GET_UP = 8,
	THROWN_10_DOWN_TIMER = 10,
	THROWN_10_RECOVERY_ROLL = 12,
	THROWN_10_FINAL = 14,
};

/* The win, lose and draw poses (winlose_pose, player_arm_winlose_table): each of the first three waits
   out the KO in its fall (substates below), the fourth is the character's own pose. */
enum winlose_pose : uint16_t
{
	WINLOSE_WIN = 0,
	WINLOSE_LOSE = 2,
	WINLOSE_DRAW = 4,
	WINLOSE_CHARACTER_POSE = 6,
};

/* The falls' substates (winlose_fall_dispatch_a/b/c_table): a wait of 5 frames, a wait of 0x28 frames
   armed once the KO effect is gone, then the pose (the lose and draw falls set animation 0x3C at the end
   of the second wait). */
enum winlose_fall_substate : uint16_t
{
	FALL_WAIT_START = 0,
	FALL_WAIT = 2,
	FALL_KO_WAIT_START = 4,
	FALL_KO_WAIT = 6,
	FALL_POSE = 8,
};

/* The KO phase's states (player_ko_dispatch_table, set from player_ko_enter_data by the hit reaction):
   the flights differ in their motions and animations, the stagger waits 0x3C frames before its flight. */
enum ko_state : uint16_t
{
	KO_FLIGHT = 0,
	KO_COLLAPSE = 2,
	KO_FLIGHT_SPIN = 4,	/* ko_record_kind 1 */
	KO_STAGGER = 6,
	KO_FLIGHT_HIGH = 8,
	KO_FLIGHT_BACK = 10,
	KO_FLIGHT_SPIN_LOW = 12,	/* ko_record_kind 2 */
	KO_FLIGHT_LOW = 14,
};

/* The substates of the KO states' flights (ko_arm_0_table, ko_arm_8_table, ...; KO_STAGGER has two more
   in front of them, KO_COLLAPSE its own two). */
enum ko_substate : uint16_t
{
	KO_LAUNCH = 0,
	KO_LANDING = 2,
	KO_DOWN = 4,
	KO_STAGGER_START = 0,
	KO_STAGGER_LAUNCH = 2,
	KO_STAGGER_ASCENT = 4,
	KO_STAGGER_LANDING = 6,
	KO_STAGGER_DOWN = 8,
	KO_COLLAPSE_START = 0,
	KO_COLLAPSE_DOWN = 2,
};

/* The steps of a body's flight (state_variant: ko_record_step_table for the knockdowns and KOs,
   thrown_body_dispatch_table for the thrown bodies): the start, the hit freeze, the first flight and its
   slide along the floor, the second flight, its landing and the skid to a stop. */
enum flight_step : uint16_t
{
	FLIGHT_START = 0,
	FLIGHT_HITFREEZE = 2,
	FLIGHT_FIRST = 4,
	FLIGHT_SECOND = 6,
	FLIGHT_LAND = 8,
	FLIGHT_SKID = 10,
};

/* The computer's stunned stand (cpu_neutral_stand_dispatch_table). */
enum stun_step : uint16_t
{
	STUN_START = 0,
	STUN_WAIT = 2,
};

/* The knockback sequence (one signed byte of push a frame) the knockdown bodies follow. */
constexpr uint32_t KNOCKDOWN_KNOCKBACK_SEQUENCE = 0x7926Au;

/* One of a knockdown's three motions in the player's knock_motion block: its horizontal speed, its
   vertical speed and horizontal acceleration as one long (vel_y in the high word), its gravity. */
struct knock_motion
{
	uint16_t vel_x;
	uint32_t vel_y_accel_x;
	uint16_t accel_y;
};

/* The three motions: the first flight (after the hit freeze), the second (after the bounce's timer) and
   the slide after its landing. They are given for an attacker facing right and mirrored otherwise. */
struct knock_motions
{
	knock_motion first, second, slide;
};

/* Hit reactions 0x1C's and 0x3E's knockdown, and its mirror for 0x1E. */
const knock_motions KNOCKDOWN_UP = {{0x200u, 0x6000000u, 0x48u}, {0x280u, 0x2800000u, 0x48u}, {0x100u, 0x14u, 0u}};
const knock_motions KNOCKDOWN_UP_BACK = {{0xFE00u, 0x6000000u, 0x48u}, {0xFD80u, 0x2800000u, 0x48u}, {0xFF00u, 0xFFECu, 0u}};
/* The KO flights' motions (KO_FLIGHT, KO_STAGGER, KO_FLIGHT_HIGH; KO_FLIGHT_BACK is their mirror). */
const knock_motions KO_FLIGHT_MOTIONS = {{0x300u, 0x7000000u, 0x48u}, {0x280u, 0x3000000u, 0x48u}, {0x100u, 0x14u, 0u}};
/* A low thrown flight (thrown body 0x02, the KO_FLIGHT_LOW state). */
const knock_motions THROWN_LOW_MOTIONS = {{0x200u, 0x6000000u, 0x58u}, {0x280u, 0x2800000u, 0x48u}, {0x100u, 0x14u, 0u}};

/* Writes the three motions to the knock_motion block, in the original's order. */
void set_knock_motions(ram_ptr<struct player> player, const knock_motions &motions)
{
	player->knock_motion_0_vel_x = motions.first.vel_x;
	player->knock_motion_0_vel_y_accel_x = motions.first.vel_y_accel_x;
	player->knock_motion_0_accel_y = motions.first.accel_y;
	player->knock_motion_1_vel_x = motions.second.vel_x;
	player->knock_motion_1_vel_y_accel_x = motions.second.vel_y_accel_x;
	player->knock_motion_1_accel_y = motions.second.accel_y;
	player->knock_motion_2_vel_x = motions.slide.vel_x;
	player->knock_motion_2_vel_y_accel_x = motions.slide.vel_y_accel_x;
	player->knock_motion_2_accel_y = motions.slide.accel_y;
}

/* Takes one of the knock motions as the player's speeds (vel_x, accel_x, vel_y, accel_y in that order). */
void take_knock_motion(ram_ptr<struct player> player, uint16_t vel_x, uint32_t vel_y_accel_x, uint16_t accel_y)
{
	player->vel_x = vel_x;
	player->accel_x = (uint16_t)vel_y_accel_x;
	player->vel_y = (uint16_t)(vel_y_accel_x >> 16u);
	player->accel_y = accel_y;
}

/* Sets the speed selector's high byte, its frame timer, keeping its low byte. */
void set_speed_timer(ram_ptr<struct player> player, uint32_t frames)
{
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | (frames << 8u);
}

/* Counts the speed selector's high byte down; returns its value before (1: the timer ran out). */
uint8_t speed_timer_count_down(ram_ptr<struct player> player)
{
	const uint8_t timer = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((timer - 1u & 0xFFu) << 8u);
	return timer;
}

/* Counts the hit freeze down; true while it ran (the body waits this frame). */
bool hitfreeze_wait(ram_ptr<struct player> player)
{
	const uint8_t hitfreeze_counter = player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 22 : 20);
	if (hitfreeze_counter != 0u)
	{
		player->hitfreeze_counter--;
		cycles(32);
		return true;
	}
	return false;
}

/* A dizzy player's dizziness becomes the pending suppression (it is not dizzy again on its next hit). */
void dizzy_to_suppress(ram_ptr<struct player> player)
{
	const uint8_t dizzy_flag = player->dizzy_flag;
	cycles((dizzy_flag == 0u) ? 22 : 20);
	if (dizzy_flag != 0u)
	{
		player->dizzy_suppress_pending = 1u;
		player->dizzy_flag = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Enters the KO phase in the given state, the player's fields and its KO and dizzy flags cleared (charge:
   the cycles before the clear, which differ by the caller). */
void ko_phase_enter(ram_ptr<struct player> player, uint8_t state, uint32_t charge)
{
	player->state_phase += 2u;
	player->state = state;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(charge);
	player_methods(player).player_field_clear();
	player->ko_record_kind = 0u;
	player->dizzy_suppress_pending = 0u;
	player->dizzy_suppress_b_pending = 0u;
}

/* True when the player is against a wall or cornered (the wall first). */
bool against_wall_or_corner(ram_ptr<struct player> player)
{
	const uint8_t wall_contact = player->wall_contact;
	cycles((wall_contact != 0u) ? 22 : 20);
	if (wall_contact != 0u)
		return true;
	const uint8_t cornered_flag = player->cornered_flag;
	cycles((cornered_flag == 0u) ? 22 : 20);
	return cornered_flag != 0u;
}

/* Stops a flying body at the wall, once: the character's sound, a stop of 0xC frames, no horizontal
   speed and no rise. False when it had been stopped already. 'sound_id' handed back as the character's sound request
   leaves it (the original's D1). */
bool wall_stop(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t stopped = player->knockback_walk_flag;
	cycles((stopped != 0u) ? 22 : 20);
	if (stopped != 0u)
		return false;
	cycles(18);
	sound_id = player_methods(player).player_sound_by_character(sound_pan, third, kept_pointer);
	player->knockback_walk_timer = 0xCu;
	player->vel_x = 0;
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y < 0 ? 54 : 52);
	if ((int16_t)vel_y >= 0)
	{
		player->vel_y = 0;
		cycles(16);
	}
	return true;
}

/* The character's KO sound, first half: saves the registers and picks the character's pair of sound ids
   (thrown_wall_resolve_character_data, its halves swapped for player 2). */
uint32_t ko_sound_pick(ram_ptr<struct player> player, uint32_t frame_word, uint32_t loader_facing, uint32_t sound_third, uint32_t anim_loader)
{
	cycles(18);
	sound_req_save(frame_word, loader_facing, sound_third, 0u, anim_loader);
	uint32_t sound_ids = thrown_wall_resolve_character_data[player->character];
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 74 : 72);
	if (index != PLAYER_1)
	{
		sound_ids = (sound_ids << 16) | (sound_ids >> 16);
		cycles(4);
	}
	return sound_ids;
}

/* The character's KO sound, second half: requests it with the pan its caller chose and restores the
   registers. 'sound_id' handed back as the sound ids, then as the request's restore leaves it (the original's D1).
   'kept_pan' the caller's pan word, restored around the request (the original's D2). 'third' its low word 0x120 for
   the request, then restored (the original's D3). 'kept_pointer' the caller's A4, restored around the request (the
   original's A4). */
void ko_sound_post(uint32_t sound_ids, uint32_t sound_pan, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	set_low_word(third, 0x120u);
	cycles(26);
	sound_req_post(sound_ids, sound_pan, third, kept_pointer);
	cycles(10);
	sound_id = sound_ids;
	third = 0u;	/* (the decompiled register's value; sound_request_restore restores it) */
	uint32_t ignored = 0;
	sound_request_restore(sound_id, kept_pan, third, ignored, kept_pointer);
}

using body_step = void (player_methods::*)(uint32_t &, uint32_t &, uint32_t &, uint32_t &, uint32_t &);

/* The knockdown and thrown bodies' substate step, by the body's own table: its launch and its flight,
   then the down timer, recovery roll and final they share. 'frame_word' frame word: the substate's jump offset, then
   the animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan
   take (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the
   original's D3). 'kept_word' leftover word threaded on to the stand and recovery handlers (the original's D4).
   'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the win
   quote's opponent and sound request's kept pointer) (the original's A4). */
void knockdown_body_step(const uint16_t *table, uint32_t table_address, body_step launch, body_step flight, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case KNOCKDOWN_LAUNCH:
		(player_methods(p_player).*launch)(frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case KNOCKDOWN_FLIGHT:
		(player_methods(p_player).*flight)(frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case KNOCKDOWN_DOWN_TIMER:
		player_methods(p_player).hit_shared_floored(frame_word, loader_facing, anim_loader, anim_record);
		return;
	case KNOCKDOWN_RECOVERY_ROLL:
		hit_shared_recovery_roll(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case KNOCKDOWN_FINAL:
		hit_shared_final(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The launch of hit reactions 0x1C and 0x1E (0x079926 and 0x0799B6, the same code but for the motions
   and the animation): the win quote, the knockback sequence, no speed, then the first frame of the
   tumble (a dizzy player's mash objects first). 'anim_loader' the animation loader entry (also the sound request's
   kept pointer) (also the win quote's opponent and the mash objects' last) (the original's A4). */
void up_knockdown_launch(ram_ptr<struct player> player, const knock_motions &motions, uint16_t flight_anim, uint32_t &push_word, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &knockback_cursor, uint32_t &anim_loader)
{
	player_methods self(player);
	uint32_t ignored = 0;

	player->substate += 2u;
	cycles(34);
	self.pick_win_quote(ignored, anim_loader);
	player->state_variant = 0u;
	player->knockback_sequence_ptr = KNOCKDOWN_KNOCKBACK_SEQUENCE;
	set_knock_motions(player, motions);
	player->knockdown_flight_anim_base = 0u;
	player->knockdown_flight_anim = flight_anim;
	player->vel_x = 0;
	const uint8_t dizzy_flag = player->dizzy_flag;
	cycles((dizzy_flag == 0u) ? 302 : 304);
	if (dizzy_flag != 0u)
	{
		cycles(18);
		self.dizzy_mash_objects_spawn(push_word, loader_facing, knockback_cursor, anim_loader);
		cycles(10);
	}
	self.ko_tumble_land_step(push_word, loader_facing, kept_third, knockback_cursor, anim_loader);
}

/* The thrown bodies' launch: their motions, wall flag (a wall's bounce spawns the impact object) and
   flight animation. */
void thrown_launch(ram_ptr<struct player> player, const knock_motions &motions, uint8_t wall_flag, uint16_t flight_anim)
{
	player->substate += 2u;
	player->state_variant = 0u;
	set_knock_motions(player, motions);
	player->thrown_wall_flag = wall_flag;
	player->knockdown_flight_anim = flight_anim;
}

/* The win and lose falls' end of each frame: a human player above the floor is put in the plain jump
   (and falls), the computer's stays where it is. 'frame_word' low word handed back as the plain jump's animation
   group when it falls (the original's D1). */
void fall_jump_if_airborne(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 20);
	if (human_controlled != 0u)
	{
		bool on_floor = false;

		cycles(18);
		player_methods(player).pos_y_floor_clamp(on_floor);
		cycles((!on_floor) ? 10 : 12);
		if (!on_floor)
		{
			anim_loader = player_methods(player).set_state_jump_plain(frame_word, loader_facing, anim_record);
			return;
		}
	}
	cycles(16);
}

/* The falls' first wait: 5 frames (0x079B0E in the win fall, 0x079BD0 in the lose fall, the same code). 'frame_word'
   low word handed back as the plain jump's animation group when it falls (the original's D1). */
void fall_wait_start(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	set_speed_timer(player, 5u);
	cycles(42);
	fall_jump_if_airborne(player, frame_word, loader_facing, anim_record, anim_loader);
}

/* The falls' waits: counts the timer down and steps on when it runs out. The original has this code four
   times (the win fall's two waits, the lose fall's and the draw fall's first); the lose fall's copy
   branches short, so its last frame costs expired_cycles = 24 where the others' cost 28. 'frame_word' low word
   handed back as the plain jump's animation group when it falls (the original's D1). */
void fall_wait(ram_ptr<struct player> player, uint32_t expired_cycles, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t timer = speed_timer_count_down(player);
	cycles((timer != 1u) ? 26 : expired_cycles);
	if (timer == 1u)
	{
		player->substate += 2u;
		cycles(26);
	}
	fall_jump_if_airborne(player, frame_word, loader_facing, anim_record, anim_loader);
}

/* The falls' second wait, armed at 0x28 frames once the KO effect is gone (the win, lose and draw falls
   have it each; the lose fall's branches short: armed_cycles = 20 where the others' are 24). 'frame_word' low word
   handed back as the plain jump's animation group when it falls (the original's D1). */
void fall_ko_wait_start(ram_ptr<struct player> player, uint32_t armed_cycles, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t effect_on = ko_effect_spawned;
	cycles((effect_on != 0u) ? 22 : armed_cycles);
	if (effect_on == 0u)
	{
		player->substate += 2u;
		set_speed_timer(player, 0x28u);
		cycles(42);
	}
	fall_jump_if_airborne(player, frame_word, loader_facing, anim_record, anim_loader);
}

/* The lose and draw falls' second wait: at its end the knockdown latch and animation 0x3C (the lose
   fall's copy branches short: expired_cycles 24, the draw fall's 28). 'frame_word' low word handed back as the
   animation group (0x3C, or the plain jump's) (the original's D1). */
void fall_lose_pose_wait(uint8_t anim_index, ram_ptr<struct player> player, uint32_t expired_cycles, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t timer = speed_timer_count_down(player);
	cycles((timer != 1u) ? 26 : expired_cycles);
	if (timer == 1u)
	{
		player->substate += 2u;
		player->knockdown_latch = 1u;
		uint32_t anim_group = 0x3Cu;
		cycles(50);
		anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
		set_low_word(frame_word, anim_group);
		return;
	}
	fall_jump_if_airborne(player, frame_word, loader_facing, anim_record, anim_loader);
}

using ko_launch = void (player_methods::*)(uint32_t &, uint32_t &, uint32_t &, uint32_t &);

/* The KO flights' substate step, by the state's table (ko_arm_0_table, ko_arm_8_table, ko_arm_a_table,
   ko_arm_e_table, the same code): the launch, the landing until the KO record ends, then the animation
   alone. 'frame_word' frame word: the substate's jump offset, then the animation's frame word (the original's D1).
   'loader_facing' facing word the animation loader and sound pan take (the original's D2). 'sound_third' third word
   of the sound request, threaded through the flight (the original's D3). 'anim_loader' the animation loader entry
   (also the win quote's opponent and sound request's kept pointer) (the original's A4). */
void ko_flight_step(ram_ptr<struct player> player, const uint16_t *table, uint32_t table_address, ko_launch launch, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	const uint16_t substate = player->substate;
	set_low_word(frame_word, table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case KO_LAUNCH:
		(player_methods(player).*launch)(frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_LANDING:
		player_methods(player).ko_landing_wait(frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_DOWN:
		frame_word = anim::advance_ret(frame_word, player);
		return;
	default:
		invalid_jump(table_address + (int16_t)frame_word);
	}
}

/* The KO flights' launch (KO_FLIGHT, KO_FLIGHT_HIGH and KO_FLIGHT_BACK): the win quote, the KO sound,
   the motions and the flight's animation. 'frame_word' the animation's frame word, handed to the KO sound (the
   original's D1). 'loader_facing' facing word the animation loader and sound pan take (the original's D2).
   'sound_third' third word of the sound request, threaded through the KO sound (the original's D3). 'anim_loader'
   the animation loader entry (also the sound request's kept pointer) (also the win quote's opponent) (the original's
   A4). */
void ko_flight_launch(ram_ptr<struct player> player, const knock_motions &motions, uint16_t flight_anim, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	player_methods self(player);
	uint32_t ignored = 0;

	player->substate += 2u;
	cycles(34);
	self.pick_win_quote(ignored, anim_loader);
	player->state_variant = 0u;
	cycles(34);
	self.ko_sound(frame_word, loader_facing, sound_third, anim_loader);
	set_knock_motions(player, motions);
	player->knockdown_flight_anim_base = 0u;
	player->knockdown_flight_anim = flight_anim;
}

/* Takes the deferred damage when the thrown body hits the wall, and posts its life-bar effect for the
   other side unless it is the final round. 'other_side' the other side, for the effect (the original's D1).
   'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'spawn_ring' the spawn request ring
   (the original's A4). */
void wall_deferred_damage(ram_ptr<struct player> player, uint32_t &other_side, uint32_t &spawn_cursor, uint32_t &spawn_ring)
{
	const uint16_t deferred_damage = player->deferred_damage;
	cycles((deferred_damage == 0u) ? 22 : 20);
	if (deferred_damage != 0u)
	{
		player->deferred_damage = 0u;
		player->life -= deferred_damage;
		player->life_backup -= deferred_damage;
		const uint16_t deferred_damage_spawn = player->deferred_damage_spawn;
		const uint8_t final_round = final_round_reached;
		cycles((final_round != 0u) ? 82 : 80);
		if (final_round == 0u)
		{
			other_side = player->index ^ 1u;
			cycles(42);
			spawn_request_post(deferred_damage_spawn, (uint16_t)other_side, spawn_cursor, spawn_ring);
		}
	}
}

/* The character's row in the per-character tables: its number, 0x10 for Akuma, 0x11 on for the old
   versions (akuma_cycles: Akuma's branch, which the original's copies charge differently). */
uint8_t character_row(ram_ptr<struct player> player, uint32_t akuma_cycles)
{
	uint8_t row = player->character;
	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma == 0u) ? 34 : 32);
	if (char_akuma == 0u)
	{
		const uint8_t char_old = player->char_old;
		cycles((char_old == 0u) ? 22 : 20);
		if (char_old != 0u)
		{
			row += 0x11u;
			cycles(8);
		}
	}
	else
	{
		row = 0x10u;
		cycles(akuma_cycles);
	}
	return row;
}
}

/* Hit reaction 0x1C's launch (0x079926): the up knockdown, forward, animation 0x32. 'anim_loader' the animation
   loader entry (also the sound request's kept pointer) (also the win quote's opponent) (the original's A4). */
void player_methods::hit_body_1c_launch(uint32_t &push_word, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &knockback_cursor, uint32_t &anim_loader)
{
	up_knockdown_launch(player, KNOCKDOWN_UP, 0x32u, push_word, loader_facing, kept_third, knockback_cursor, anim_loader);
}

/* The high-launch knockdown body, shared by hit reactions 0x3E, 0x44 and 0x48. */
void hit_body_3e(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(hit_body_3e_substate, hit_body_3e_substate_ADDRESS, &player_methods::hit_body_3e_launch, &player_methods::ko_tumble_land_step, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Hit reactions 0x3E's, 0x44's and 0x48's launch: the up knockdown with the flight animation's second
   set (0x48: KO record kind 3 and animation 0x26), no speed, then the first frame of the tumble. 'frame_word' frame
   word: the substate's jump offset, then the animation's frame word (the original's D1). 'loader_facing' facing word
   the animation loader and sound pan take (the original's D2). 'sound_third' third word of the sound request,
   threaded through the flight (the original's D3). 'anim_record' the animation record (the original's A0).
   'anim_loader' the animation loader entry (also the win quote's opponent and sound request's kept pointer) (the
   original's A4). */
void player_methods::hit_body_3e_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->state_variant = 0u;
	player->knockback_sequence_ptr = KNOCKDOWN_KNOCKBACK_SEQUENCE;
	set_knock_motions(player, KNOCKDOWN_UP);
	player->knockdown_flight_anim_base = 4u;
	player->knockdown_flight_anim = 0x32u;
	const uint8_t hit_reaction = player->hit_reaction;
	cycles((hit_reaction != 0x48u) ? 306 : 304);
	if (hit_reaction == 0x48u)
	{
		player->knockdown_flight_anim_base = 0u;
		player->ko_record_kind = 3u;
		player->knockdown_flight_anim = 0x26u;
		cycles(48);
	}
	player->vel_x = 0;
	const uint8_t dizzy_flag = player->dizzy_flag;
	cycles((dizzy_flag == 0u) ? 38 : 40);
	if (dizzy_flag != 0u)
	{
		cycles(18);
		dizzy_mash_objects_spawn(frame_word, loader_facing, anim_record, anim_loader);
		cycles(10);
	}
	ko_tumble_land_step(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The up knockdown backward, for hit reaction 0x1E (its table hit_body_1e_substate). */
void hit_body_1e(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(hit_body_1e_substate, hit_body_1e_substate_ADDRESS, &player_methods::hit_body_1e_launch, &player_methods::ko_tumble_land_step, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Hit reaction 0x1E's launch (0x0799B6): the up knockdown mirrored, animation 0x34. 'frame_word' frame word: the
   substate's jump offset, then the animation's frame word (the original's D1). 'loader_facing' facing word the
   animation loader and sound pan take (the original's D2). 'sound_third' third word of the sound request, threaded
   through the flight (the original's D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the
   animation loader entry (also the win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::hit_body_1e_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	up_knockdown_launch(player, KNOCKDOWN_UP_BACK, 0x34u, frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The soft-falling knockdown body, shared by hit reactions 0x3A and 0x3C (its table hit_body_3a_substate). */
void hit_body_3a(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(hit_body_3a_substate, hit_body_3a_substate_ADDRESS, &player_methods::hit_body_3a_launch, &player_methods::hit_body_3a_land, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Hit reactions 0x3A's and 0x3C's launch (0x079A46): the win quote, the knockback sequence, the soft
   knockdown's motions and animation 0x26 (0x3A: KO record kind 1), then its first frame of flight (a
   dizzy player's mash objects first). 'frame_word' frame word: the substate's jump offset, then the animation's
   frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take (the
   original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's D3).
   'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the win
   quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::hit_body_3a_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	cycles(34);
	pick_win_quote(ignored, anim_loader);
	player->state_variant = 0u;
	player->knockback_sequence_ptr = KNOCKDOWN_KNOCKBACK_SEQUENCE;
	set_knock_motions(player, {{0x420u, 0x5000000u, 0x48u}, {0x380u, 0x2800000u, 0x48u}, {0x200u, 0x28u, 0u}});
	player->knockdown_flight_anim_base = 0u;
	player->knockdown_flight_anim = 0x26u;
	const uint8_t hit_reaction = player->hit_reaction;
	cycles((hit_reaction != 0x3Au) ? 290 : 288);
	if (hit_reaction == 0x3Au)
	{
		player->ko_record_kind = 1u;
		cycles(16);
	}
	const uint8_t dizzy_flag = player->dizzy_flag;
	cycles((dizzy_flag == 0u) ? 22 : 20);
	if (dizzy_flag != 0u)
	{
		cycles(18);
		dizzy_mash_objects_spawn(frame_word, loader_facing, anim_record, anim_loader);
	}
	hit_body_3a_land(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The soft knockdown's flight (0x079AC4): the KO record's step and the knockback sequence while it runs
   (ko_record_done is set while it runs), then the down timer of 0x0A frames. 'frame_word' frame word: the substate's
   jump offset, then the animation's frame word (the original's D1). 'loader_facing' facing word the animation loader
   and sound pan take (the original's D2). 'sound_third' third word of the sound request, threaded through the flight
   (the original's D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader
   entry (also the win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::hit_body_3a_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	ko_record_step(player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
	const uint8_t ko_record_running = player->ko_record_done;
	cycles((ko_record_running != 0u) ? 22 : 20);
	if (ko_record_running != 0u)
	{
		cycles(10);
		tumble_follower(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	player->ko_record_kind = 0u;
	set_speed_timer(player, 0x0Au);
	cycles(58);
	dizzy_to_suppress(player);
}

/* The human state table's win/lose arm, shared by the win state 0x10 and the lose state 0x12. 'frame_word' low word:
   the pose's jump offset, then the animation's frame word (the original's D1). 'sound_third' third word of the sound
   request, threaded through the win poses (the original's D3). */
void player_arm_winlose(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t pose = player->winlose_pose;
	set_low_word(frame_word, player_arm_winlose_table[pose / 2u]);
	cycles(40);
	switch (pose)
	{
	case WINLOSE_WIN:
		winlose_fall_dispatch_a(player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	case WINLOSE_LOSE:
		winlose_fall_dispatch_b(player, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case WINLOSE_DRAW:
		winlose_fall_dispatch_c(player, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case WINLOSE_CHARACTER_POSE:
		anim_record = player_methods(player).winlose_character_pose(frame_word, loader_facing, sound_third, anim_loader);
		return;
	default:
		invalid_jump(player_arm_winlose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The winner's fall (0x079B04): the two waits, then the character's win pose. 'frame_word' low word: the substate's
   jump offset, then the animation's frame word (the original's D1). 'sound_third' third word of the sound request,
   threaded through the win pose (the original's D3). */
void winlose_fall_dispatch_a(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t substate = player->substate;
	set_low_word(frame_word, winlose_fall_dispatch_a_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case FALL_WAIT_START:
		fall_wait_start(player, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case FALL_WAIT:
		fall_wait(player, 28u, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case FALL_KO_WAIT_START:
		fall_ko_wait_start(player, 24u, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case FALL_KO_WAIT:
		fall_wait(player, 28u, frame_word, loader_facing, anim_record, anim_loader);
		return;
	case FALL_POSE:
		anim_record = player_methods(player).winlose_character_pose(frame_word, loader_facing, sound_third, anim_loader);
		return;
	default:
		invalid_jump(winlose_fall_dispatch_a_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The win or lose pose by character (char_dispatch_g_substate5, Akuma's row 0x10): reached from
   player_arm_winlose's pose 6 and the win fall's pose, the win state 0x10 and the lose state 0x12. The character's
   row offset (row times 4) is handed on to its pose (the original's D0); returns the pose handler's address, the
   animation record (the original's A0). 'frame_word' the animation's frame word, handed on to the character's pose
   (the original's D1). 'loader_facing' facing word the animation loader and sound pan take (the original's D2).
   'sound_third' third word of the sound request, threaded through the character's pose (the original's D3).
   'anim_loader' the animation loader entry (also the sound request's kept pointer) (the original's A4). */
uint32_t player_methods::winlose_character_pose(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	uint32_t row_offset = player->character;
	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma == 0u) ? 34 : 32);
	if (char_akuma != 0u)
	{
		row_offset = 0x10u;
		cycles(4);
	}
	row_offset = (uint16_t)((uint32_t)row_offset << 2);
	uint32_t anim_record = PROGRAM32(char_dispatch_g_substate5_ADDRESS + row_offset);
	cycles(36);
	switch (anim_record)
	{
	case ryu_win_pose_ADDRESS:
		ryu(player).win_pose(row_offset, frame_word, loader_facing, anim_record, anim_loader);
		return anim_record;
	case honda_win_pose_ADDRESS:
		honda_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case blanka_win_pose_ADDRESS:
		blanka_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case guile_win_pose_ADDRESS:
		guile_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case ken_win_pose_ADDRESS:
		ken(player).win_pose(row_offset, frame_word, loader_facing, anim_record, anim_loader);
		return anim_record;
	case chun_win_pose_ADDRESS:
		chun(player).win_pose(row_offset, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case zangief_win_pose_ADDRESS:
		zangief(player).win_pose(row_offset, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case dhalsim_win_pose_ADDRESS:
		dhalsim(player).win_pose(row_offset, frame_word, loader_facing, anim_record, anim_loader);
		return anim_record;
	case cammy_win_pose_ADDRESS:
		cammy_win_pose(row_offset, player, frame_word, loader_facing, anim_record, anim_loader);
		return anim_record;
	case hawk_win_pose_ADDRESS:
		hawk_win_pose(row_offset, player, frame_word, loader_facing, anim_record, anim_loader);
		return anim_record;
	case fei_win_pose_ADDRESS:
		fei(player).win_pose(row_offset, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case deejay_win_pose_ADDRESS:
		deejay_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case akuma_win_pose_ADDRESS:
		akuma_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case dictator_win_pose_ADDRESS:
		dictator_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case sagat_win_pose_ADDRESS:
		sagat_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case boxer_win_pose_ADDRESS:
		boxer_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	case claw_win_pose_ADDRESS:
		claw_win_pose(row_offset, player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return anim_record;
	default:
		invalid_jump(anim_record);
	}
	return anim_record;
}

/* The loser's fall (0x079BC6): the two waits, the lose pose's animation 0x3C, then its animation. 'frame_word' low
   word: the substate's jump offset, then the animation's frame word (the original's D1). 'anim_record' the animation
   record (the original's A0). */
void winlose_fall_dispatch_b(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t substate = player->substate;
	uint32_t frame_low = winlose_fall_dispatch_b_table[substate / 2u];
	cycles(40);
	switch (substate)
	{
	case FALL_WAIT_START:
		fall_wait_start(player, frame_low, loader_facing, anim_record, anim_loader);
		break;
	case FALL_WAIT:
		fall_wait(player, 24u, frame_low, loader_facing, anim_record, anim_loader);
		break;
	case FALL_KO_WAIT_START:
		fall_ko_wait_start(player, 20u, frame_low, loader_facing, anim_record, anim_loader);
		break;
	case FALL_KO_WAIT:
		fall_lose_pose_wait((uint8_t)substate, player, 24u, frame_low, loader_facing, anim_record, anim_loader);
		break;
	case FALL_POSE:
		{ uint32_t scratch = 0; anim::advance_keep_frame_word(player, frame_low, anim_record); }	/* (the original has its own copy) */
		break;
	default:
		invalid_jump(winlose_fall_dispatch_b_table_ADDRESS + (int16_t)frame_low);
	}
	set_low_word(frame_word, frame_low);
}

/* The draw's fall (0x079C22): the two waits, the lose pose's animation 0x3C, then nothing. 'frame_word' low word:
   the substate's jump offset, then the animation's frame word (the original's D1). */
void winlose_fall_dispatch_c(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t substate = player->substate;
	uint32_t frame_low = winlose_fall_dispatch_c_table[substate / 2u];
	cycles(40);
	switch (substate)
	{
	case FALL_WAIT_START:
		player_methods(player).winlose_fall_timer_set();
		break;
	case FALL_WAIT:
		fall_wait(player, 28u, frame_low, loader_facing, anim_record, anim_loader);
		break;
	case FALL_KO_WAIT_START:
		fall_ko_wait_start(player, 24u, frame_low, loader_facing, anim_record, anim_loader);
		break;
	case FALL_KO_WAIT:
		fall_lose_pose_wait((uint8_t)substate, player, 28u, frame_low, loader_facing, anim_record, anim_loader);
		break;
	case FALL_POSE:
		cycles(16);	/* (0x079C78: a bare return) */
		break;
	default:
		invalid_jump(winlose_fall_dispatch_c_table_ADDRESS + (int16_t)frame_low);
	}
	set_low_word(frame_word, frame_low);
}

/* The draw fall's first wait (0x079C2C): 5 frames, without the win and lose falls' jump of a human
   player above the floor. */
void player_methods::winlose_fall_timer_set(void)
{
	player->substate += 2u;
	set_speed_timer(player, 5u);
	cycles(48);
}

/* The human state table's thrown arm, entered when the state is PLAYER_THROWN: the thrown body by the
   throw's major reaction. 'frame_word' low word: the thrown body's jump offset, then the animation's frame word (the
   original's D1). */
void player_arm_thrown(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t hit_reaction_major = p_player->hit_reaction_major;
	set_low_word(frame_word, player_arm_thrown_table[hit_reaction_major / 2u]);
	cycles(40);
	switch (hit_reaction_major)
	{
	case 0:
		thrown_body_00(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case 2:
		thrown_body_02(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case 4:
		thrown_body_04(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case 6:
		thrown_body_06(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case 8:
		thrown_body_08(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case 0xA:
		thrown_body_0a(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case 0xC:
		thrown_body_0c(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case 0xE:
		thrown_body_0e(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	case 0x10:
		thrown_body_10(frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(player_arm_thrown_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The thrown body's KO sound (0x079D9C's and thrown body 0x10's, when the throw knocks out): the
   character's sound panned 0x42020, 0x30020 by the attacker's facing; the backward throw (major reaction
   0x0A) pans the other way. 'frame_word' handed back as the sound ids, then as the request's restore leaves it (the
   original's D1). 'loader_facing' facing word the animation loader and sound pan take, saved around the sound
   request (the original's D2). 'sound_third' third word of the sound request, threaded through the sound request
   (the original's D3). 'anim_loader' the animation loader entry (also the sound request's kept pointer) (the
   original's A4). */
void player_methods::thrown_ko_sound(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	const uint32_t sound_ids = ko_sound_pick(player, frame_word, loader_facing, sound_third, anim_loader);
	uint32_t sound_pan = 0x42020u;
	const uint8_t hit_reaction_major = player->hit_reaction_major;
	cycles((hit_reaction_major != 0xAu) ? 38 : 36);
	if (hit_reaction_major != 0xAu)
	{
		const uint8_t hit_attacker_facing = player->hit_attacker_facing;
		cycles((hit_attacker_facing == 0u) ? 22 : 20);
		if (hit_attacker_facing != 0u)
		{
			sound_pan = 0x30020u;
			cycles(12);
		}
	}
	else
	{
		const uint8_t hit_attacker_facing = player->hit_attacker_facing;
		cycles((hit_attacker_facing != 0u) ? 22 : 20);
		if (hit_attacker_facing == 0u)
		{
			cycles(10);
			sound_pan = 0x30020u;
			cycles(12);
		}
	}
	ko_sound_post(sound_ids, sound_pan, frame_word, loader_facing, sound_third, anim_loader);
}

/* The generic thrown body, for major reaction 0x00. */
void thrown_body_00(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(thrown_body_00_substate, thrown_body_00_substate_ADDRESS, &player_methods::thrown_body_00_launch, &player_methods::thrown_body_flight, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Thrown body 0x00's launch, at once (no hit freeze). 'frame_word' frame word: the substate's jump offset, then the
   animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take
   (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's
   D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the
   win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_00_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	thrown_launch(player, {{0x380u, 0x3800000u, 0x48u}, {0x280u, 0x2800000u, 0x48u}, {0x100u, 0x14u, 0u}}, 0u, 0x30u);
	cycles(256);
	thrown_landing(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The thrown bodies' first frame after the launch (0x079D9C): a throw that knocks out (life below zero)
   sounds the KO; then the flight's first step, except for a dizzy player, whose mash objects spawn in
   its place this frame. 'anim_loader' the animation loader entry (also the sound request's kept pointer) (also the
   mash objects' last) (the original's A4). */
void player_methods::thrown_landing(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t life = player->life;
	cycles((int16_t)life >= 0 ? 22 : 20);
	if ((int16_t)life < 0)
	{
		cycles(18);
		thrown_ko_sound(frame_word, loader_facing, sound_third, anim_loader);
	}
	const uint8_t dizzy_flag = player->dizzy_flag;
	cycles((dizzy_flag == 0u) ? 22 : 20);
	if (dizzy_flag == 0u)
	{
		thrown_body_flight(frame_word, loader_facing, sound_third, anim_record, anim_loader);
		return;
	}
	cycles(10);
	dizzy_mash_objects_spawn(frame_word, loader_facing, anim_record, anim_loader);
}

/* The thrown bodies' flight (0x079DAA): its step (thrown_body_dispatch) while it runs, then the down
   timer of 0x0A frames; a throw that knocked out enters the KO phase's collapse instead. 'frame_word' frame word:
   the substate's jump offset, then the animation's frame word (the original's D1). 'loader_facing' facing word the
   animation loader and sound pan take (the original's D2). 'sound_third' third word of the sound request, threaded
   through the flight (the original's D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the
   animation loader entry (also the win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_flight(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	thrown_body_dispatch(player, frame_word, loader_facing, sound_third, anim_record, anim_loader);
	const uint8_t flight_running = player->ko_record_done;
	cycles((flight_running != 0u) ? 22 : 20);
	if (flight_running != 0u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	set_speed_timer(player, 0x0Au);
	const uint16_t life = player->life;
	cycles((int16_t)life >= 0 ? 54 : 52);
	if ((int16_t)life < 0)
	{
		ko_phase_enter(player, KO_COLLAPSE, 78);
		cycles(36);
		cycles(16);
		return;
	}
	cycles(10);
	dizzy_to_suppress(player);
}

/* The thrown body for major reaction 0x02, a forward launch. */
void thrown_body_02(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(thrown_body_02_substate, thrown_body_02_substate_ADDRESS, &player_methods::thrown_body_02_launch, &player_methods::thrown_body_flight, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Thrown body 0x02's launch after the hit freeze. 'frame_word' frame word: the substate's jump offset, then the
   animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take
   (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's
   D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the
   win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_02_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	if (hitfreeze_wait(player))
		return;
	thrown_launch(player, THROWN_LOW_MOTIONS, 0u, 0x36u);
	cycles(266);
	thrown_landing(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The thrown body for major reaction 0x04, a sideways launch. */
void thrown_body_04(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(thrown_body_04_substate, thrown_body_04_substate_ADDRESS, &player_methods::thrown_body_04_launch, &player_methods::thrown_body_flight, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Thrown body 0x04's launch after the hit freeze. 'frame_word' frame word: the substate's jump offset, then the
   animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take
   (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's
   D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the
   win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_04_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	if (hitfreeze_wait(player))
		return;
	thrown_launch(player, {{0x400u, 0x4000000u, 0x58u}, {0x180u, 0x1800000u, 0x48u}, {0x100u, 0x14u, 0u}}, 0u, 0x30u);
	cycles(266);
	thrown_landing(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The thrown body for major reaction 0x06, an upward-forward launch. */
void thrown_body_06(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(thrown_body_06_substate, thrown_body_06_substate_ADDRESS, &player_methods::thrown_body_06_launch, &player_methods::thrown_body_flight, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Thrown body 0x06's launch after the hit freeze. 'frame_word' frame word: the substate's jump offset, then the
   animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take
   (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's
   D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the
   win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_06_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	if (hitfreeze_wait(player))
		return;
	thrown_launch(player, {{0x300u, 0x6000000u, 0x58u}, {0x280u, 0x2800000u, 0x48u}, {0x100u, 0x14u, 0u}}, 0u, 0x36u);
	cycles(266);
	thrown_landing(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The thrown body for major reaction 0x08, a slam downward that bounces (its wall flag spawns the
   impact object at the landing). */
void thrown_body_08(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(thrown_body_08_substate, thrown_body_08_substate_ADDRESS, &player_methods::thrown_body_08_launch, &player_methods::thrown_body_flight, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Thrown body 0x08's launch, at once (no hit freeze). 'frame_word' frame word: the substate's jump offset, then the
   animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take
   (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's
   D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the
   win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_08_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	thrown_launch(player, {{0x380u, 0xFA000000u, 0x80u}, {0x280u, 0x4000000u, 0x48u}, {0x100u, 0x14u, 0u}}, 1u, 0x30u);
	cycles(266);
	thrown_landing(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The thrown body for major reaction 0x0A, a backward launch (higher, with its own animation, for
   character 7). */
void thrown_body_0a(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(thrown_body_0a_substate, thrown_body_0a_substate_ADDRESS, &player_methods::thrown_body_0a_launch, &player_methods::thrown_body_flight, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Thrown body 0x0A's launch after the hit freeze; character 7 flies at 0x760 up in place of 0x600 and
   with animation 0x52. 'frame_word' frame word: the substate's jump offset, then the animation's frame word (the
   original's D1). 'loader_facing' facing word the animation loader and sound pan take (the original's D2).
   'sound_third' third word of the sound request, threaded through the flight (the original's D3). 'anim_record' the
   animation record (the original's A0). 'anim_loader' the animation loader entry (also the win quote's opponent and
   sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_0a_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	if (hitfreeze_wait(player))
		return;
	player->substate += 2u;
	player->state_variant = 0u;
	player->knock_motion_0_vel_x = 0xFE00u;
	player->knock_motion_0_vel_y_accel_x = 0x6000000u;
	cycles((player->character != 7u) ? 106 : 104);
	if (player->character == 7u)
	{
		player->knock_motion_0_vel_y_accel_x = (player->knock_motion_0_vel_y_accel_x & 0xFFFFu) | 0x7600000u;
		cycles(16);
	}
	player->knock_motion_0_accel_y = 0x58u;
	player->knock_motion_1_vel_x = 0xFD80u;
	player->knock_motion_1_vel_y_accel_x = 0x2800000u;
	player->knock_motion_1_accel_y = 0x48u;
	player->knock_motion_2_vel_x = 0xFF00u;
	player->knock_motion_2_vel_y_accel_x = 0xFFECu;
	player->knock_motion_2_accel_y = 0u;
	player->thrown_wall_flag = 0u;
	player->knockdown_flight_anim = 0x30u;
	cycles((player->character != 7u) ? 202 : 204);
	if (player->character == 7u)
	{
		player->knockdown_flight_anim = 0x52u;
		cycles(26);
	}
	thrown_landing(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The thrown body for major reaction 0x0C, a low fast launch forward. */
void thrown_body_0c(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(thrown_body_0c_substate, thrown_body_0c_substate_ADDRESS, &player_methods::thrown_body_0c_launch, &player_methods::thrown_body_flight, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Thrown body 0x0C's launch after the hit freeze. 'frame_word' frame word: the substate's jump offset, then the
   animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take
   (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's
   D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the
   win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_0c_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	if (hitfreeze_wait(player))
		return;
	thrown_launch(player, {{0x700u, 0x1000000u, 0x58u}, {0x580u, 0x1800000u, 0x48u}, {0x180u, 0x14u, 0u}}, 0u, 0x30u);
	cycles(266);
	thrown_landing(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The thrown body for major reaction 0x0E, a high forward launch. */
void thrown_body_0e(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	knockdown_body_step(thrown_body_0e_substate, thrown_body_0e_substate_ADDRESS, &player_methods::thrown_body_0e_launch, &player_methods::thrown_body_flight, frame_word, loader_facing, sound_third, kept_word, anim_record, anim_loader, p_player);
}

/* Thrown body 0x0E's launch after the hit freeze. 'frame_word' frame word: the substate's jump offset, then the
   animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take
   (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's
   D3). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the
   win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::thrown_body_0e_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	if (hitfreeze_wait(player))
		return;
	thrown_launch(player, {{0x280u, 0x8800000u, 0x58u}, {0x280u, 0x2800000u, 0x48u}, {0x100u, 0x14u, 0u}}, 0u, 0x36u);
	cycles(266);
	thrown_landing(frame_word, loader_facing, sound_third, anim_record, anim_loader);
}

/* The thrown body for major reaction 0x10, the only one that flies by its own speeds (not the knock
   motions and the flight's steps): a fall with gravity to the floor, the down timer and the get-up. 'frame_word' low
   word: the substate's jump offset, then the animation's frame word (the original's D1). 'anim_record' the animation
   record (the original's A0). */
void thrown_body_10(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, thrown_body_10_substate[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case THROWN_10_LAUNCH:
		player_methods(p_player).thrown_body_10_launch();
		return;
	case THROWN_10_FLIGHT:
		player_methods(p_player).thrown_body_10_flight(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case THROWN_10_LAND:
		player_methods(p_player).thrown_body_10_land(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case THROWN_10_DOWN:
		player_methods(p_player).thrown_body_10_down_wait(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case THROWN_10_GET_UP:
		player_methods(p_player).thrown_body_10_get_up();
		return;
	case THROWN_10_DOWN_TIMER:
		player_methods(p_player).hit_shared_floored(frame_word, loader_facing, anim_loader, anim_record);
		return;
	case THROWN_10_RECOVERY_ROLL:
		hit_shared_recovery_roll(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case THROWN_10_FINAL:
		hit_shared_final(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(thrown_body_10_substate_ADDRESS + (int16_t)frame_word);
	}
}

/* Thrown body 0x10's launch after the hit freeze: 0x280 forward and up with gravity 0x48, mirrored when
   the attacker faced left. */
void player_methods::thrown_body_10_launch(void)
{
	if (hitfreeze_wait(player))
		return;
	player->substate += 2u;
	player->state_variant = 0u;
	player->vel_x = 0x280;
	player->vel_y = 0x280;
	player->accel_x = 0;
	player->accel_y = 0x48;
	player->thrown_wall_flag = 0u;
	const uint8_t hit_attacker_facing = player->hit_attacker_facing;
	cycles((hit_attacker_facing != FACING_LEFT) ? 134 : 132);
	if (hit_attacker_facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* Thrown body 0x10's fall: friction, and once falling, the floor: animation 0x26's fifth set (4). 'frame_word' low
   word handed back as the ground gap, or the animation group 0x26 on landing (the original's D1). */
void player_methods::thrown_body_10_flight(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t ground_gap = frame_word;

	cycles(18);
	apply_friction(player);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		uint32_t ignored = 0;
		bool airborne = false;

		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, ground_gap, airborne); }
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			bool negative = false;

			player->substate += 2u;
			uint32_t anim_group = 0x26u;
			uint32_t anim_index = 4u;
			cycles(42);
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			set_low_word(frame_word, anim_group);
			return;
		}
	}
	cycles(16);
	set_low_word(frame_word, ground_gap);
}

/* Thrown body 0x10 on the floor: a throw that knocks out sounds the KO; once the life bar has caught up
   with the life (life_backup), the down timer of 0x12 frames and animation 0x26's set 5. 'frame_word' low word the
   animation group 0x26 once the life bar caught up (the original's D1). 'life_word' low word handed back as the life
   (the original's D3). */
void player_methods::thrown_body_10_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &life_word, uint32_t &anim_record, uint32_t &anim_loader)
{
	set_low_word(life_word, player->life);
	cycles((int16_t)player->life >= 0 ? 22 : 20);
	if ((int16_t)player->life < 0)
	{
		cycles(18);
		thrown_ko_sound(frame_word, loader_facing, life_word, anim_loader);
	}
	const uint16_t life_backup = player->life_backup;
	cycles((uint16_t)life_word == life_backup ? 22 : 20);
	if ((uint16_t)life_word == life_backup)
		cycles(16);
	else
	{
		bool negative = false;

		player->substate += 2u;
		player->life_backup = life_word;
		set_speed_timer(player, 0x12u);
		set_low_word(frame_word, 0x26u);
		uint32_t anim_index = 5u;
		cycles(70);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
	}
}

/* Thrown body 0x10 down: when the timer runs out, the get-up's timer of 0x14 frames and animation 0x26's
   set 4 (a dizzy player's mash objects spawn). 'frame_word' set to the animation group 0x26 when the timer runs out
   (the original's D1). 'anim_loader' the animation loader entry (also the sound request's kept pointer) (also the
   mash objects' last) (the original's A4). */
void player_methods::thrown_body_10_down_wait(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t timer = speed_timer_count_down(player);
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		bool negative = false;

		player->substate += 2u;
		set_speed_timer(player, 0x14u);
		frame_word = 0x26u;
		uint32_t anim_index = 4u;
		cycles(66);
		set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
		const uint8_t dizzy_flag = player->dizzy_flag;
		cycles((dizzy_flag == 0u) ? 22 : 20);
		if (dizzy_flag != 0u)
		{
			cycles(10);
			dizzy_mash_objects_spawn(frame_word, loader_facing, anim_record, anim_loader);
			return;
		}
	}
	cycles(16);
}

/* Thrown body 0x10's get-up: when the timer runs out, the down timer of 0x0A frames; a throw that knocked
   out enters the KO phase's collapse instead. */
void player_methods::thrown_body_10_get_up(void)
{
	const uint8_t timer = speed_timer_count_down(player);
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	player->substate += 2u;
	set_speed_timer(player, 0x0Au);
	const uint16_t life = player->life;
	cycles((int16_t)life >= 0 ? 54 : 56);
	if ((int16_t)life >= 0)
	{
		dizzy_to_suppress(player);
		return;
	}
	ko_phase_enter(player, KO_COLLAPSE, 78);
	cycles(52);
}

/* The KO phase's state step, arm 2 of both the human and the computer's player dispatches. 'frame_word' low word:
   the KO state's jump offset, then the animation's frame word (the original's D1). */
void player_ko_dispatch(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	const uint16_t state = player->state;
	set_low_word(frame_word, player_ko_dispatch_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case KO_FLIGHT:
	case KO_FLIGHT_SPIN:
	case KO_FLIGHT_SPIN_LOW:
		ko_flight_step(player, ko_arm_0_table, ko_arm_0_table_ADDRESS, &player_methods::ko_0_launch, frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_COLLAPSE:
		player_methods(player).ko_collapse_step(frame_word, anim_loader);
		return;
	case KO_STAGGER:
		player_methods(player).ko_stagger_step(frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_FLIGHT_HIGH:
		ko_flight_step(player, ko_arm_8_table, ko_arm_8_table_ADDRESS, &player_methods::ko_8_launch, frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_FLIGHT_BACK:
		ko_flight_step(player, ko_arm_a_table, ko_arm_a_table_ADDRESS, &player_methods::ko_a_launch, frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_FLIGHT_LOW:
		ko_flight_step(player, ko_arm_e_table, ko_arm_e_table_ADDRESS, &player_methods::ko_e_launch, frame_word, loader_facing, sound_third, anim_loader);
		return;
	default:
		invalid_jump(player_ko_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The character's KO sound, panned 0x42020 (0x30020 when the attacker faced right). 'frame_word' handed back as the
   sound ids, then as the request's restore leaves it (the original's D1). 'loader_facing' facing word the animation
   loader and sound pan take, saved around the sound request (the original's D2). 'sound_third' third word of the
   sound request, threaded through the sound request (the original's D3). 'anim_loader' the animation loader entry
   (also the sound request's kept pointer) (the original's A4). */
void player_methods::ko_sound(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	const uint32_t sound_ids = ko_sound_pick(player, frame_word, loader_facing, sound_third, anim_loader);
	uint32_t sound_pan = 0x42020u;
	const uint8_t hit_attacker_facing = player->hit_attacker_facing;
	cycles((hit_attacker_facing == 0u) ? 34 : 32);
	if (hit_attacker_facing != 0u)
	{
		sound_pan = 0x30020u;
		cycles(12);
	}
	ko_sound_post(sound_ids, sound_pan, frame_word, loader_facing, sound_third, anim_loader);
}

/* The launch of the KO states 0, 4 and 0x0C (0x07A2F8): the KO flight, animation 0x26; state 4 flies
   with the KO record's kind 1, state 0x0C with kind 2. 'frame_word' frame word: the substate's jump offset, then the
   animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan take
   (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the original's
   D3). 'anim_loader' the animation loader entry (also the win quote's opponent and sound request's kept pointer)
   (the original's A4). */
void player_methods::ko_0_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	ko_flight_launch(player, KO_FLIGHT_MOTIONS, 0x26u, frame_word, loader_facing, sound_third, anim_loader);
	cycles((player->state == KO_FLIGHT) ? 246 : 244);
	if (player->state != KO_FLIGHT)
	{
		player->ko_record_kind = 1u;
		cycles((player->state != KO_FLIGHT_SPIN_LOW) ? 42 : 40);
		if (player->state == KO_FLIGHT_SPIN_LOW)
		{
			player->ko_record_kind = 2u;
			cycles(16);
		}
	}
	ko_landing_wait(frame_word, loader_facing, sound_third, anim_loader);
}

/* The KO flights' landing (0x07A372): the KO record's step while it runs, then the knockdown latched. 'frame_word'
   the animation's frame word, handed to the KO record's step (the original's D1). 'loader_facing' facing word the
   animation loader and sound pan take (the original's D2). 'sound_third' third word of the sound request, threaded
   through the KO record's step (the original's D3). 'anim_loader' the animation loader entry (also the sound
   request's kept pointer) (the original's A4). */
void player_methods::ko_landing_wait(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	ko_record_step(player, frame_word, loader_facing, sound_third, ignored, anim_loader);
	const uint8_t ko_record_running = player->ko_record_done;
	cycles((ko_record_running != 0u) ? 22 : 20);
	if (ko_record_running == 0u)
	{
		player->substate += 2u;
		player->knockdown_latch = 1u;
		cycles(32);
	}
	cycles(16);
}

/* The KO collapse (state 2): the win quote and the knockdown latched, then the animation alone. 'frame_word' low
   word: the substate's jump offset, then the animation's frame word (the original's D1). */
void player_methods::ko_collapse_step(uint32_t &frame_word, uint32_t &opponent_addr)
{
	const uint16_t substate = player->substate;
	uint32_t frame_low = ko_arm_2_table[substate / 2u];
	cycles(40);
	switch (substate)
	{
	case KO_COLLAPSE_START:
		ko_collapse_start(frame_low, opponent_addr);
		break;
	case KO_COLLAPSE_DOWN:
		frame_low = anim::advance_ret(frame_low, player);	/* (the original has its own copy) */
		break;
	default:
		invalid_jump(ko_arm_2_table_ADDRESS + (int16_t)frame_low);
	}
	set_low_word(frame_word, frame_low);
}

/* The collapse's start: the win quote, the knockdown latched, and the animation's first step. 'frame_word' low word:
   the frame word of the record left (the original's D1). 'opponent_addr' the opponent, when the win quote looked it
   up (the original's A4). */
void player_methods::ko_collapse_start(uint32_t &frame_word, uint32_t &opponent_addr)
{
	uint32_t ignored = 0;

	player->substate += 2u;
	cycles(34);
	pick_win_quote(ignored, opponent_addr);
	player->knockdown_latch = 1u;
	cycles(16);
	set_low_word(frame_word, anim::advance_ret(frame_word, player));	/* (the original has its own copy) */
}

/* The KO stagger (state 6): animation 0x2E for 0x3C frames, then the KO flight. 'frame_word' low word: the
   substate's jump offset, then the animation's frame word (the original's D1). 'sound_third' third word of the sound
   request, threaded through the stagger (the original's D3). */
void player_methods::ko_stagger_step(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	const uint16_t substate = player->substate;
	set_low_word(frame_word, ko_arm_6_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case KO_STAGGER_START:
		anim_loader = ko_stagger_start(frame_word, loader_facing, sound_third);
		return;
	case KO_STAGGER_LAUNCH:
		ko_stagger_launch(frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_STAGGER_ASCENT:
		ko_stagger_ascent(frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_STAGGER_LANDING:
		ko_landing_wait(frame_word, loader_facing, sound_third, anim_loader);
		return;
	case KO_STAGGER_DOWN:
		frame_word = anim::advance_ret(frame_word, player);
		return;
	default:
		invalid_jump(ko_arm_6_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The stagger's start: the win quote, the timer of 0x3C frames, animation 0x2E (by the index the win
   quote's pick leaves in D0) and the KO sound. 'frame_word' low word the animation group 0x2E, then the KO sound's
   (the original's D1). 'sound_third' third word of the sound request, threaded through the KO sound (the original's
   D3). */
uint32_t player_methods::ko_stagger_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third)
{
	uint32_t anim_index = 0, ignored = 0, ignored_2 = 0;

	player->substate += 2u;
	cycles(34);
	pick_win_quote(anim_index, ignored);
	set_speed_timer(player, 0x3Cu);
	player->knockdown_flight_anim_base = 0u;
	set_low_word(frame_word, 0x2Eu);
	cycles(58);
	uint32_t anim_loader = set_animation_reset(anim_index, player, frame_word, loader_facing, ignored_2);
	cycles(10);
	ko_sound(frame_word, loader_facing, sound_third, anim_loader);
	return anim_loader;
}

/* The stagger's animation until the timer runs out, then the KO flight's motions and the KO record's
   first step at once, and animation 0x2E again. 'frame_word' the animation's frame word; low word the animation
   group 0x2E when the timer runs out (the original's D1). 'sound_third' third word of the sound request, threaded
   through the KO record's step (the original's D3). */
void player_methods::ko_stagger_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	const uint8_t timer = speed_timer_count_down(player);
	cycles((timer == 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(10);
		anim::advance(player, frame_word, ignored);
		return;
	}
	player->substate += 2u;
	player->state_variant = 0u;
	set_knock_motions(player, KO_FLIGHT_MOTIONS);
	player->knockdown_flight_anim = 0x26u;
	player->vel_y = 0;
	player->hitfreeze_counter = 0u;
	cycles(290);
	const uint32_t anim_index = ko_record_step(player, frame_word, loader_facing, sound_third, ignored, anim_loader);
	player->substate += 2u;
	set_low_word(frame_word, 0x2Eu);
	cycles(34);
	anim_loader = set_animation_reset(anim_index, player, frame_word, loader_facing, ignored);
}

/* The stagger's flight up: the KO record's step; once falling, animation 0x26. 'frame_word' the animation's frame
   word; low word the animation group 0x26 once falling (the original's D1). 'sound_third' third word of the sound
   request, threaded through the KO record's step (the original's D3). */
void player_methods::ko_stagger_ascent(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	uint32_t ignored = 0;

	cycles(18);
	ko_record_step(player, frame_word, loader_facing, sound_third, ignored, anim_loader);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y >= 0)
	{
		cycles(16);
		return;
	}
	bool negative = false;
	player->substate += 2u;
	set_low_word(frame_word, 0x26u);
	uint32_t anim_index = 0u;
	cycles(38);
	set_animation(player, anim_index, frame_word, loader_facing, ignored, anim_loader, negative);
}

/* The launch of KO state 8: the KO flight, animation 0x32. 'frame_word' frame word: the substate's jump offset, then
   the animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and sound pan
   take (the original's D2). 'sound_third' third word of the sound request, threaded through the flight (the
   original's D3). 'anim_loader' the animation loader entry (also the win quote's opponent and sound request's kept
   pointer) (the original's A4). */
void player_methods::ko_8_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	ko_flight_launch(player, KO_FLIGHT_MOTIONS, 0x32u, frame_word, loader_facing, sound_third, anim_loader);
	cycles(234);
	ko_landing_wait(frame_word, loader_facing, sound_third, anim_loader);
}

/* The launch of KO state 0x0A: the KO flight backward, animation 0x34. 'frame_word' frame word: the substate's jump
   offset, then the animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and
   sound pan take (the original's D2). 'sound_third' third word of the sound request, threaded through the flight
   (the original's D3). 'anim_loader' the animation loader entry (also the win quote's opponent and sound request's
   kept pointer) (the original's A4). */
void player_methods::ko_a_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	ko_flight_launch(player, {{0xFD00u, 0x7000000u, 0x48u}, {0xFD80u, 0x3000000u, 0x48u}, {0xFF00u, 0xFFECu, 0u}}, 0x34u, frame_word, loader_facing, sound_third, anim_loader);
	cycles(234);
	ko_landing_wait(frame_word, loader_facing, sound_third, anim_loader);
}

/* The launch of KO state 0x0E: the KO sound (no win quote), the low flight, animation 0x36. 'frame_word' frame word:
   the substate's jump offset, then the animation's frame word (the original's D1). 'loader_facing' facing word the
   animation loader and sound pan take (the original's D2). 'sound_third' third word of the sound request, threaded
   through the flight (the original's D3). 'anim_loader' the animation loader entry (also the win quote's opponent
   and sound request's kept pointer) (the original's A4). */
void player_methods::ko_e_launch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->state_variant = 0u;
	cycles(50);
	ko_sound(frame_word, loader_facing, sound_third, anim_loader);
	set_knock_motions(player, THROWN_LOW_MOTIONS);
	player->thrown_wall_flag = 0u;
	player->knockdown_flight_anim_base = 0u;
	player->knockdown_flight_anim = 0x36u;
	cycles(250);
	ko_landing_wait(frame_word, loader_facing, sound_third, anim_loader);
}

/* The knockdowns' knockback sequence, a frame's step (the "tumble follower"): while the flight's first
   steps run and the push is not the other way, takes the sequence's next signed byte (a negative one
   ends it: nothing, and the pointer stays); against the wall or the corner on the side it pushes to, the
   opponent is pushed back by it in place of the player. p_player is the original's A register: the
   sequence's pointer, then the opponent when it is pushed. 'push_word' the push taken from the sequence (the
   original's D1). */
void tumble_follower(ram_ptr<struct player> player_2, uint32_t &push_word, ram_ref<struct player> p_player)
{
	const uint8_t knockback_dir_flag = player_2->knockback_dir_flag;
	cycles((knockback_dir_flag != 0u) ? 22 : 20);
	if (knockback_dir_flag != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t state_variant = player_2->state_variant;
	cycles((state_variant < FLIGHT_FIRST) ? 26 : 24);
	if (state_variant < FLIGHT_FIRST)
	{
		cycles(16);
		return;
	}
	ram_ptr<struct player> cursor = pointer_to(player_2->knockback_sequence_ptr);
	set_low_byte(push_word, mem_read8(address_of(cursor)));
	const uint16_t step = (int8_t)push_word;
	set_low_word(push_word, step);
	cursor = pointer_to(address_of(cursor) + 1u);
	cycles((int16_t)step >= 0 ? 38 : 36);
	if ((int16_t)step < 0)
	{
		push_word = 0u;
		cursor = pointer_to(address_of(cursor) - 1u);
		cycles(12);
	}
	player_2->knockback_sequence_ptr = address_of(cursor);
	const uint8_t cornered_flag = player_2->cornered_flag;
	uint8_t wall_side = cornered_flag;
	cycles((cornered_flag != 0u) ? 38 : 36);
	if (cornered_flag == 0u)
	{
		const uint8_t wall_contact = player_2->wall_contact;
		wall_side = wall_contact;
		cycles((wall_contact == 0u) ? 22 : 20);
		if (wall_contact == 0u)
		{
			cycles(16);
			p_player = cursor;
			return;
		}
	}
	uint8_t push_side = 1u;
	const uint16_t vel_x_mirror = player_2->vel_x_mirror;
	cycles((int16_t)vel_x_mirror < 0 ? 26 : 24);
	if ((int16_t)vel_x_mirror >= 0)
	{
		set_low_word(push_word, 0u - push_word);
		push_side = 2u;
		cycles(8);
	}
	cycles((wall_side != push_side) ? 14 : 12);
	if (wall_side != push_side)
	{
		cycles(16);
		p_player = cursor;
		return;
	}
	cursor = pointer_to((int16_t)player_2->opponent);
	cursor->pos_x += push_word;
	cycles(28);
	cycles(16);
	p_player = cursor;
}

/* A dizzy player's mash: picks the stars' variant from the table at 0x07A65E (0x07A67E on the first
   dizziness) and the destun meter from its row at 0x07A69E, both at random, and spawns three objects
   of kind 0x6A (steps 0, 0x15 and 0x2A) with it. 'rng_taps' cleared, then handed back as the random roll leaves it
   (the original's D1). 'last_step' handed back as the third object's step, 0x2A (the original's D2). 'meter_row'
   handed back as the destun meters' row address (the original's A0). 'p_object' the caller's A4, handed to the
   objects' spawn (the original's A4). */
void player_methods::dizzy_mash_objects_spawn(uint32_t &rng_taps, uint32_t &last_step, uint32_t &meter_row, uint32_t &p_object)
{
	bool zero = false;
	uint32_t ignored = 0;

	rng_taps = 0;

	uint32_t table = thrown_ko_dizzy_mash_objects_spawn_data_ADDRESS;
	const uint8_t dizzy_count = player->dizzy_count;
	cycles((dizzy_count != 1u) ? 34 : 32);
	if (dizzy_count == 1u)
	{
		table = dizzy_mash_objects_spawn_data_2_ADDRESS;
		cycles(8);
	}
	cycles(18);
	const uint32_t pick = rng(ignored, zero) & 0x1Fu;
	const uint16_t row = DATA8(table + pick);
	const uint8_t variant = (uint8_t)row;
	uint32_t meters = 0x7A69Eu + (uint16_t)((uint32_t)row << 6);
	cycles(82);
	const uint32_t roll = rng(rng_taps, zero);
	player->destun_meter = DATA16(meters + (roll & 0x3Eu));
	cycles(42);
	player->dizzy_suppress_b_pending = 1u;
	cycles(38);
	spawn_dizzy_obj_6a(0u, variant, (uint16_t)address_of(player), meters, p_object);
	cycles(22);
	spawn_dizzy_obj_6a(0x15u, variant, (uint16_t)address_of(player), meters, p_object);
	last_step = 0x2Au;
	cycles(4);
	spawn_dizzy_obj_6a((uint8_t)last_step, variant, (uint16_t)address_of(player), meters, p_object);
	meter_row = meters;
}

/* The computer's stunned stand (0x07A79E), run at the end of the knockdown's final. 'frame_word' low word: the
   stand's jump offset, then the animation's frame word (the original's D1). 'loader_facing' facing word the
   animation loader and sound pan take (also the mash mask) (the original's D2). 'anim_record' the animation record
   (the original's A0). 'anim_loader' the animation loader entry (also the sound request's kept pointer) (the
   original's A4). */
void cpu_neutral_stand_dispatch(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t step = player->state_variant;
	set_low_word(frame_word, cpu_neutral_stand_dispatch_table[step / 2u]);
	cycles(40);
	switch (step)
	{
	case STUN_START:
		anim_loader = player_methods(player).cpu_neutral_stun_start((uint8_t)step, frame_word, loader_facing, anim_record);
		return;
	case STUN_WAIT:
		player_methods(player).cpu_neutral_stun_step(frame_word, loader_facing, anim_record, anim_loader);
		return;
	default:
		invalid_jump(cpu_neutral_stand_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the stunned stand: the dizzy suppression pending, no mash, animation 0x2A. 'frame_word' low word handed
   back as the animation group 0x2A (the original's D1). */
uint32_t player_methods::cpu_neutral_stun_start(uint8_t anim_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->state_variant += 2u;
	player->dizzy_suppress_pending = 1u;
	player->dizzy_mash = 0u;
	uint32_t anim_group = 0x2Au;
	cycles(66);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The stunned stand: a player above the floor jumps (falls); otherwise the destun meter counts down,
   and the mash (3 presses on) takes the animation's frames left off it; at its end the stun is over. 'frame_word'
   the animation's frame word (also the mash probe's random taps) (the original's D1). 'anim_record' the animation
   record (also the mash probe's mask table) (the original's A0). 'anim_loader' the animation loader entry (also the
   sound request's kept pointer) (cleared when it falls) (the original's A4). */
void player_methods::cpu_neutral_stun_step(uint32_t &frame_word, uint32_t &mash_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool on_floor = false;

	cycles(18);
	pos_y_floor_clamp(on_floor);
	cycles((!on_floor) ? 10 : 12);
	if (!on_floor)
	{
		anim_loader = 0u;	/* (the decompiled register's value at the jump) */
		anim_loader = set_state_jump_plain(frame_word, mash_mask, anim_record);
		return;
	}
	const auto recover = [&]()
	{
		player->dizzy_suppress_pending = 0u;
		player->dizzy_suppress_b_pending = 0u;
		player->state_variant = 0u;
		cycles(58);
		anim::advance(player, frame_word, anim_record);
	};
	const uint16_t destun_meter = player->destun_meter;
	player->destun_meter = destun_meter - 1u;
	cycles((destun_meter != 1u) ? 26 : 24);
	if (destun_meter == 1u)
	{
		recover();
		return;
	}
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(18);
	cpu_neutral_input_probe(frame_word, mash_mask, anim_record);
	const uint8_t dizzy_mash = player->dizzy_mash;
	cycles((dizzy_mash < 3u) ? 26 : 24);
	if (dizzy_mash >= 3u)
	{
		player->dizzy_mash = 0u;
		const uint16_t anim_frames_left = player->anim_frames_left;
		player->anim_frames_left = 1u;
		const uint16_t meter = player->destun_meter;
		const uint16_t meter_left = meter - anim_frames_left;
		const bool negative = meter_left >> 15;
		player->destun_meter = meter_left;
		cycles((meter == anim_frames_left) ? 70 : 68);
		if (meter != anim_frames_left)
		{
			cycles(negative ? 10 : 8);
			if (!negative)
			{
				cycles(10);
				anim::advance(player, frame_word, anim_record);
				return;
			}
		}
		recover();
		return;
	}
	cycles(16);
}

/* The stunned stand's mash, once a frame (0x07A7E6): the computer's at random by its strength level
   (the character's step, Akuma's row 0x10, of cpu_neutral_input_probe_data); a human's 2 for a new
   direction pressed from neutral and 1 for a new button. 'rng_taps' the random taps, or 1 when the stick was neutral
   (the original's D1). 'mash_mask' the strength level's mask, or the buttons pressed (the original's D2).
   'mask_table' the strength level masks' table (the original's A0). */
void player_methods::cpu_neutral_input_probe(uint32_t &rng_taps, uint32_t &mash_mask, uint32_t &mask_table)
{
	const uint8_t human_controlled = player->human_controlled;
	cycles((human_controlled == 0u) ? 22 : 20);
	if (human_controlled == 0u)
	{
		bool zero = false;

		mask_table = cpu_neutral_input_probe_strength_level_data_ADDRESS;
		mash_mask = TABLE32(cpu_neutral_input_probe_strength_level_data, (uint32_t)(int16_t)((uint32_t)player->strength_level << 2));
		cycles(70);
		const uint32_t random = rng(rng_taps, zero);
		const uint32_t bit = shl32(1u, (int)(random & 0x1Fu));
		cycles((mash_mask & bit) == 0u ? 24 : 22);
		if ((mash_mask & bit) == 0u)
		{
			cycles(16);
			return;
		}
		uint16_t row = player->character;
		const uint8_t char_akuma = player->char_akuma;
		cycles((char_akuma == 0u) ? 38 : 36);
		if (char_akuma != 0u)
		{
			row = 0x10u;
			cycles(4);
		}
		player->dizzy_mash += cpu_neutral_input_probe_data[row];
		cycles(30);
		cycles(16);
		return;
	}
	rng_taps = 0u;
	const uint16_t held_direction = player->prev_input & 0xFu;
	cycles((held_direction != 0u) ? 34 : 32);
	if (held_direction == 0u)
	{
		rng_taps = 1u;
		cycles(4);
	}
	const uint16_t pressed = ~player->prev_input & player->curr_input;
	set_low_word(mash_mask, pressed);
	cycles((rng_taps == 0u) ? 46 : 44);
	if (rng_taps != 0u)
	{
		const uint16_t direction = pressed & 0xFu;
		cycles((direction == 0u) ? 18 : 16);
		if (direction != 0u)
		{
			player->dizzy_mash += 2u;
			cycles(16);
		}
	}
	const uint16_t buttons = mash_mask & 0x770u;
	set_low_word(mash_mask, buttons);
	cycles((buttons == 0u) ? 18 : 16);
	if (buttons == 0u)
	{
		cycles(16);
		return;
	}
	player->dizzy_mash++;
	cycles(16);
	cycles(16);
}

/* The KO record's step (0x07A88E), the knockdowns' and KOs' flight, by its step in state_variant. 'anim_index' set
   to the record's step, then the animation index the step leaves (the original's D0). 'frame_word' low word: the
   record step's jump offset, then the animation's frame word (the original's D1). 'loader_facing' facing word the
   animation loader and sound pan take (the original's D2). 'sound_third' third word of the sound request, threaded
   through the record's slide (the original's D3). 'anim_record' the animation record (the original's A0).
   'anim_loader' the animation loader entry (also the sound request's kept pointer) (the original's A4). */
uint32_t ko_record_step(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t anim_index = player->state_variant;
	set_low_word(frame_word, ko_record_step_table[anim_index / 2u]);
	cycles(44);
	switch (anim_index)
	{
	case FLIGHT_START:
		player_methods(player).ko_record_launch(anim_index, frame_word, loader_facing, anim_record, anim_loader);
		return anim_index;
	case FLIGHT_HITFREEZE:
		player_methods(player).ko_record_hitfreeze();
		return anim_index;
	case FLIGHT_FIRST:
		player_methods(player).ko_record_slide(anim_index, frame_word, loader_facing, sound_third, anim_loader, anim_record);
		return anim_index;
	case FLIGHT_SECOND:
		player_methods(player).ko_record_flight_start(anim_index, frame_word, loader_facing, anim_loader, anim_record);
		return anim_index;
	case FLIGHT_LAND:
		anim_index = player_methods(player).ko_record_land(frame_word, loader_facing, anim_loader, anim_record);
		return anim_index;
	case FLIGHT_SKID:
		anim_index = player_methods(player).ko_record_skid_stop(frame_word, loader_facing, anim_record);
		return anim_index;
	default:
		invalid_jump(ko_record_step_table_ADDRESS + (int16_t)frame_word);
	}
	return anim_index;
}

/* Starts the KO record: it runs (ko_record_done), no knockback walk, 0x10 up and in the air; the
   flight's animation by the record's kind: 0 the body's own (knockdown_flight_anim, its base set),
   1 animation 0x2C's set 3, 3 its set 6, otherwise its set 4. 'anim_index' handed back as the flight animation's
   index (the original's D0). 'frame_word' low word handed back as the flight animation's group (the original's D1). */
void player_methods::ko_record_launch(uint32_t &anim_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool negative = false;
	uint32_t anim_group = 0;

	player->state_variant += 2u;
	player->ko_record_done = 1u;
	player->knockback_walk_flag = 0u;
	player->knockback_walk_timer = 0u;
	player->pos_y += 0x10u;
	player->air_state = 0xFFu;
	cycles((player->ko_record_kind != 0u) ? 122 : 120);
	if (player->ko_record_kind == 0u)
	{
		anim_group = player->knockdown_flight_anim;
		anim_index = player->knockdown_flight_anim_base;
		cycles(38);
	}
	else
	{
		cycles((player->ko_record_kind != 1u) ? 26 : 24);
		if (player->ko_record_kind == 1u)
			anim_index = 3u;
		else
		{
			cycles((player->ko_record_kind == 3u) ? 26 : 24);
			anim_index = (player->ko_record_kind == 3u) ? 6u : 4u;
		}
		anim_group = 0x2Cu;
		cycles(22);
	}
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
}

/* Waits out the hit freeze, then takes the first motion (mirrored when the attacker faced left); the
   speed timer cleared and the horizontal speed kept in vel_x_mirror. */
void player_methods::ko_record_hitfreeze(void)
{
	const uint8_t hitfreeze_counter = player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 22 : 20);
	if (hitfreeze_counter != 0u)
	{
		const uint8_t frames = player->hitfreeze_counter;
		player->hitfreeze_counter = frames - 1u;
		cycles((frames != 1u) ? 26 : 24);
		if (frames != 1u)
		{
			player->vel_x_mirror = player->vel_x;
			cycles(36);
			return;
		}
	}
	player->state_variant += 2u;
	player->speed_select_timer &= 0xFFu;
	take_knock_motion(player, player->knock_motion_0_vel_x, player->knock_motion_0_vel_y_accel_x, player->knock_motion_0_accel_y);
	const uint8_t hit_attacker_facing = player->hit_attacker_facing;
	cycles((hit_attacker_facing != FACING_LEFT) ? 134 : 132);
	if (hit_attacker_facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_x_mirror = player->vel_x;
	cycles(36);
}

/* The KO record's first flight with friction, stopped once at the wall or the corner (the character's
   sound, 0xC frames); at the floor, the landing's dust (object 0x35), the sound, a timer of 4 frames
   and the flight animation's next set. 'anim_index' the friction's result and floor clamp's word, then the landing
   animation's index (the original's D0). 'frame_word' the animation's frame word (also the floor clamp's ground gap)
   (the original's D1). 'loader_facing' facing word the animation loader and sound pan take (the original's D2).
   'anim_loader' the animation loader entry (also the sound request's kept pointer) (the landing's dust object once
   landed) (the original's A4). */
void player_methods::ko_record_slide(uint32_t &anim_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	bool airborne = false, negative = false;

	const uint8_t stop_timer = player->knockback_walk_timer;
	cycles((stop_timer == 0u) ? 22 : 20);
	if (stop_timer != 0u)
	{
		player->knockback_walk_flag = 1u;
		const uint8_t frames = player->knockback_walk_timer;
		player->knockback_walk_timer = frames - 1u;
		cycles((frames != 1u) ? 42 : 44);
		if (frames != 1u)
		{
			cycles(10);
			anim::advance(player, frame_word, p_anim_record);
			return;
		}
	}
	cycles(18);
	anim_index = apply_friction(player);
	if (against_wall_or_corner(player))
		wall_stop(player, frame_word, loader_facing, third, anim_loader);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		cycles(18);
		floor_clamp(player, anim_index, frame_word, airborne);
		cycles(airborne ? 10 : 8);
		if (airborne)
		{
			cycles(10);
			anim::advance(player, frame_word, p_anim_record);
			return;
		}
		player->state_variant += 2u;
		cycles(36);
		anim_loader = address_of(object_methods(pointer_to(anim_loader)).hit_spark_spawn_at_player(player));
		cycles(18);
		frame_word = player_sound_by_character(loader_facing, third, anim_loader);
		set_speed_timer(player, 4u);
		player->air_state = 0u;
		set_low_word(frame_word, player->knockdown_flight_anim);
		anim_index = (uint8_t)(1u + player->knockdown_flight_anim_base);
		cycles(70);
		set_animation(player, anim_index, frame_word, loader_facing, p_anim_record, anim_loader, negative);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, p_anim_record);
}

/* The KO record on the floor until the timer runs out, then the second motion (mirrored when the attacker
   faced left), in the air, and the flight animation's next set. 'anim_index' handed back as the next flight
   animation's index (the original's D0). 'frame_word' low word handed back as the animation's frame word or group
   (the original's D1). 'loader_facing' low byte handed back as the animation loader leaves it (the original's D2). */
void player_methods::ko_record_flight_start(uint32_t &anim_index, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	uint32_t frame_low = frame_word;
	uint32_t facing_low = loader_facing;

	const uint8_t timer = speed_timer_count_down(player);
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(10);
		anim::advance(player, frame_low, p_anim_record);
	}
	else
	{
		bool negative = false;

		player->state_variant += 2u;
		take_knock_motion(player, player->knock_motion_1_vel_x, player->knock_motion_1_vel_y_accel_x, player->knock_motion_1_accel_y);
		const uint8_t hit_attacker_facing = player->hit_attacker_facing;
		cycles((hit_attacker_facing != FACING_LEFT) ? 118 : 116);
		if (hit_attacker_facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
		player->air_state = 1u;
		anim_index = (uint8_t)(2u + player->knockdown_flight_anim_base);
		frame_low = player->knockdown_flight_anim;
		cycles(54);
		set_animation(player, anim_index, frame_low, facing_low, p_anim_record, anim_loader, negative);
	}
	set_low_word(frame_word, frame_low);
	set_low_byte(loader_facing, facing_low);
}

/* The KO record's second flight with friction (no horizontal speed at the wall or the corner); at the
   floor, the slide's motion (mirrored when the attacker faced left) and the flight animation's next
   set. 'anim_index' the floor clamp's word, then the slide animation's index (the original's D0). 'frame_word'
   handed to the floor clamp; low word handed back as the animation's frame word or group (the original's D1).
   'loader_facing' low byte handed back as the animation loader leaves it (the original's D2). */
uint32_t player_methods::ko_record_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	uint32_t anim_index = 0;
	uint32_t facing_low = loader_facing;
	uint32_t frame_low = 0;
	bool airborne = false;

	cycles(18);
	apply_friction(player);
	if (against_wall_or_corner(player))
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles(18);
	floor_clamp(player, anim_index, frame_low, airborne);
	cycles(airborne ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_low, p_anim_record);
	}
	else
	{
		bool negative = false;

		player->state_variant += 2u;
		take_knock_motion(player, player->knock_motion_2_vel_x, player->knock_motion_2_vel_y_accel_x, player->knock_motion_2_accel_y);
		player->air_state = 0u;
		const uint8_t hit_attacker_facing = player->hit_attacker_facing;
		cycles((hit_attacker_facing != FACING_LEFT) ? 134 : 132);
		if (hit_attacker_facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		anim_index = (uint8_t)(3u + player->knockdown_flight_anim_base);
		frame_low = player->knockdown_flight_anim;
		cycles(38);
		set_animation(player, anim_index, frame_low, facing_low, p_anim_record, anim_loader, negative);
	}
	set_low_word(frame_word, frame_low);
	set_low_byte(loader_facing, facing_low);
	return anim_index;
}

/* The slide's friction until it stops (or at the wall or the corner), then the flight's end: the KO
   record no longer runs. The thrown bodies' last step (0x07AC56) is the same code. 'frame_word' low word handed back
   as the animation's frame word (the original's D1). 'loader_facing' low byte handed back as the friction's kept
   sign (the original's D2). */
uint32_t player_methods::ko_record_skid_stop(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &p_anim_record)
{
	uint32_t shifted_vel = 0;
	uint32_t frame_low = frame_word;
	uint32_t kept_sign = 0;
	bool stopped = false;

	cycles(18);
	shifted_vel = apply_friction_x_stop(frame_low, kept_sign, stopped);
	cycles(stopped ? 10 : 8);
	if (!stopped)
	{
		const uint8_t wall_contact = player->wall_contact;
		cycles((wall_contact != 0u) ? 22 : 20);
		if (wall_contact == 0u)
		{
			const uint8_t cornered_flag = player->cornered_flag;
			cycles((cornered_flag != 0u) ? 22 : 20);
			if (cornered_flag == 0u)
			{
				cycles(10);
				anim::advance(player, frame_low, p_anim_record);
				set_low_word(frame_word, frame_low);
				set_low_byte(loader_facing, kept_sign);
				return shifted_vel;
			}
		}
	}
	player->state_variant = 0u;
	player->ko_record_done = 0u;
	cycles(42);
	anim::advance(player, frame_low, p_anim_record);
	set_low_word(frame_word, frame_low);
	set_low_byte(loader_facing, kept_sign);
	return shifted_vel;
}

/* The thrown bodies' flight (0x07AA8C), by its step in state_variant. 'frame_word' the step table word, then the
   frame word the flight steps leave (the original's D1). 'anim_record' the animation record (the original's A0). */
void thrown_body_dispatch(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t step = player->state_variant;
	set_low_word(frame_word, thrown_body_dispatch_table[step / 2u]);
	cycles(44);
	switch (step)
	{
	case FLIGHT_START:
		anim_loader = player_methods(player).thrown_body_start(frame_word, loader_facing, anim_record);
		return;
	case FLIGHT_HITFREEZE:
		player_methods(player).thrown_body_freeze_wait();
		return;
	case FLIGHT_FIRST:
		player_methods(player).thrown_body_wall_bounce(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case FLIGHT_SECOND:
		player_methods(player).thrown_body_rise(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case FLIGHT_LAND:
		player_methods(player).thrown_body_fall_land(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case FLIGHT_SKID:
	{
		uint32_t ignored = 0;
		ignored = player_methods(player).ko_record_skid_stop(frame_word, loader_facing, anim_record);	/* (the original has its own copy) */
		return;
	}
	default:
		invalid_jump(thrown_body_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the thrown body's flight: it runs (ko_record_done), no knockback walk, air state 0xFE, the
   flight animation's first set. 'frame_word' low word handed back as the flight animation's group (the original's
   D1). */
uint32_t player_methods::thrown_body_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	bool negative = false;

	player->state_variant += 2u;
	player->ko_record_done = 1u;
	player->knockback_walk_flag = 0u;
	player->knockback_walk_timer = 0u;
	player->air_state = 0xFEu;
	uint32_t anim_index = 0u;
	uint32_t anim_group = player->knockdown_flight_anim;
	cycles(106);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* Waits out the hit freeze, then takes the first motion (mirrored when the attacker faced left). */
void player_methods::thrown_body_freeze_wait(void)
{
	const uint8_t hitfreeze_counter = player->hitfreeze_counter;
	cycles((hitfreeze_counter == 0u) ? 22 : 20);
	if (hitfreeze_counter != 0u)
	{
		const uint8_t frames = player->hitfreeze_counter;
		player->hitfreeze_counter = frames - 1u;
		cycles((frames != 1u) ? 26 : 24);
		if (frames != 1u)
		{
			cycles(16);
			return;
		}
	}
	player->state_variant += 2u;
	take_knock_motion(player, player->knock_motion_0_vel_x, player->knock_motion_0_vel_y_accel_x, player->knock_motion_0_accel_y);
	const uint8_t hit_attacker_facing = player->hit_attacker_facing;
	cycles((hit_attacker_facing != FACING_LEFT) ? 118 : 116);
	if (hit_attacker_facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	cycles(16);
}

/* The thrown body's first flight with friction, stopped once at the wall or the corner (the character's
   sound, 0xC frames, and the deferred damage taken); at the floor, the deferred damage taken, the
   landing's dust (object 0x35), the sound, the bounce's impact (object 0x36) when the throw has its wall
   flag, a timer of 4 frames and the flight animation's set 1. 'frame_word' the animation's frame word; set to the
   flight animation's group on landing (the original's D1). 'loader_facing' facing word the animation loader and
   sound pan take (also the spawn ring's write cursor) (the original's D2). 'anim_record' the animation record (the
   original's A0). 'anim_loader' the animation loader entry (also the sound request's kept pointer) (also the spawn
   ring and the landing's objects) (the original's A4). */
void player_methods::thrown_body_wall_bounce(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t work = frame_word;

	const uint8_t stop_timer = player->knockback_walk_timer;
	cycles((stop_timer == 0u) ? 22 : 20);
	if (stop_timer != 0u)
	{
		player->knockback_walk_flag = 1u;
		player->knockback_walk_timer--;
		cycles(48);
		return;
	}
	cycles(18);
	apply_friction(player);
	if (against_wall_or_corner(player) && wall_stop(player, work, loader_facing, third, anim_loader))
		wall_deferred_damage(player, work, loader_facing, anim_loader);
	const uint16_t vel_y = player->vel_y;
	cycles((int16_t)vel_y >= 0 ? 22 : 20);
	if ((int16_t)vel_y < 0)
	{
		uint32_t ignored = 0;
		bool airborne = false;

		cycles(18);
		{ uint32_t scratch = 0; floor_clamp(player, ignored, work, airborne); }
		cycles(airborne ? 10 : 8);
		if (!airborne)
		{
			bool negative = false;
			uint32_t ignored_2 = 0;

			const uint16_t deferred_damage = player->deferred_damage;
			cycles((deferred_damage == 0u) ? 22 : 20);
			if (deferred_damage != 0u)
			{
				player->deferred_damage = 0u;
				player->life -= deferred_damage;
				player->life_backup -= deferred_damage;
				const uint8_t final_round = final_round_reached;
				cycles((final_round != 0u) ? 70 : 68);
				if (final_round == 0u)
				{
					const uint16_t deferred_damage_spawn = player->deferred_damage_spawn;
					const uint16_t other_side = player->index ^ 1u;
					cycles(54);
					spawn_request_post(deferred_damage_spawn, other_side, loader_facing, anim_loader);
				}
			}
			player->state_variant += 2u;
			cycles(36);
			anim_loader = address_of(object_methods(pointer_to(anim_loader)).hit_spark_spawn_at_player(player));
			cycles(18);
			uint32_t sound_word = player_sound_by_character(loader_facing, third, anim_loader);
			const uint8_t thrown_wall_flag = player->thrown_wall_flag;
			cycles((thrown_wall_flag == 0u) ? 22 : 20);
			if (thrown_wall_flag != 0u)
			{
				cycles(20);
				camera_shake_spawn_8_frames(ignored_2, anim_loader);
			}
			set_speed_timer(player, 4u);
			player->air_state = 0u;
			uint32_t anim_index = 1u;
			set_low_word(sound_word, player->knockdown_flight_anim);
			cycles(58);
			frame_word = sound_word;
			set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(10);
	frame_word = work;
	anim::advance(player, frame_word, anim_record);
}

/* The thrown body on the floor until the timer runs out, then the second motion (mirrored when the
   attacker faced left), in the air, and the flight animation's set 2. 'frame_word' low word handed back as the
   animation's frame word or group (the original's D1). 'loader_facing' low byte handed back as the animation loader
   leaves it (the original's D2). 'anim_record' the animation record (the original's A0). */
void player_methods::thrown_body_rise(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t frame_low = frame_word;
	uint32_t facing_low = loader_facing;

	const uint8_t timer = speed_timer_count_down(player);
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(10);
		anim::advance(player, frame_low, anim_record);
	}
	else
	{
		bool negative = false;

		player->state_variant += 2u;
		take_knock_motion(player, player->knock_motion_1_vel_x, player->knock_motion_1_vel_y_accel_x, player->knock_motion_1_accel_y);
		const uint8_t hit_attacker_facing = player->hit_attacker_facing;
		cycles((hit_attacker_facing != FACING_LEFT) ? 118 : 116);
		if (hit_attacker_facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			cycles(16);
		}
		player->air_state = 1u;
		uint32_t anim_index = 2u;
		frame_low = player->knockdown_flight_anim;
		cycles(42);
		set_animation(player, anim_index, frame_low, facing_low, anim_record, anim_loader, negative);
	}
	set_low_word(frame_word, frame_low);
	set_low_byte(loader_facing, facing_low);
}

/* The thrown body's second flight with friction (no horizontal speed at the wall or the corner); at the
   floor, the slide's motion (mirrored when the attacker faced left) and the flight animation's set 3. 'frame_word'
   low word handed back as the animation's frame word or group (the original's D1). 'loader_facing' low byte handed
   back as the animation loader leaves it (the original's D2). 'anim_record' the animation record (the original's
   A0). */
void player_methods::thrown_body_fall_land(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t facing_low = loader_facing;
	uint32_t frame_low = 0, ignored = 0;
	bool airborne = false;

	cycles(18);
	apply_friction(player);
	if (against_wall_or_corner(player))
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles(18);
	{ uint32_t scratch = 0; floor_clamp(player, ignored, frame_low, airborne); }
	cycles(airborne ? 10 : 8);
	if (airborne)
	{
		cycles(10);
		anim::advance(player, frame_low, anim_record);
	}
	else
	{
		bool negative = false;

		player->state_variant += 2u;
		take_knock_motion(player, player->knock_motion_2_vel_x, player->knock_motion_2_vel_y_accel_x, player->knock_motion_2_accel_y);
		player->air_state = 0u;
		const uint8_t hit_attacker_facing = player->hit_attacker_facing;
		cycles((hit_attacker_facing != FACING_LEFT) ? 134 : 132);
		if (hit_attacker_facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		uint32_t anim_index = 3u;
		frame_low = player->knockdown_flight_anim;
		cycles(26);
		set_animation(player, anim_index, frame_low, facing_low, anim_record, anim_loader, negative);
	}
	set_low_word(frame_word, frame_low);
	set_low_byte(loader_facing, facing_low);
}

namespace
{
/* The player's phases (state_phase, player_dispatch_cpu_table and the human's dispatch): the start of the
   match, the fight, the KO. */
enum player_phase : uint16_t
{
	PHASE_START = 0,
	PHASE_FIGHT = 2,
	PHASE_KO = 4,
};

/* Enters the normal attack state (its reaction pair loaded): the state machines' answer to an attack
   button. */
void start_normal_attack(ram_ptr<struct player> player)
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
}

/* The hit's commit (0x07AC78), the players' state machines' continuation in the fight: a hit that landed
   is taken (hit_reaction_take) unless it knocked out; otherwise a life the hit changed (life against
   life_backup) is counted (the first hit of the match gives the opponent its win quote 2), its deferred
   damage taken and posted for the opponent, and taken; a hit that knocks out (life below zero) enters
   the KO unless the player is being thrown. 'other_side' the other side's index, for the deferred damage's life-bar
   effect (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'life_word' low word: the player's life after the hit (the original's D3). 'kept_word' leftover word threaded on
   to the hit's take (the original's D4). 'spawn_ring' the spawn request ring (the original's A4). */
void hit_reaction_body(uint32_t &other_side, uint32_t &spawn_cursor, uint32_t &life_word, uint32_t &kept_word, uint32_t &spawn_ring, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	const uint8_t state_phase = player->state_phase;
	cycles((state_phase != PHASE_FIGHT) ? 26 : 24);
	if (state_phase != PHASE_FIGHT)
	{
		cycles(16);
		return;
	}
	const uint8_t hit_landed = player->hit_landed;
	cycles((hit_landed != 0u) ? 22 : 24);
	if (hit_landed != 0u)
	{
		const uint16_t life = player->life;
		set_low_word(life_word, life);
		cycles((int16_t)life >= 0 ? 22 : 24);
		if ((int16_t)life >= 0)
		{
			p_player = player;
			hit_reaction_take(other_side, spawn_cursor, life_word, kept_word, spawn_ring, p_player);
			return;
		}
	}
	else
	{
		const uint16_t life = player->life;
		set_low_word(life_word, life);
		cycles((int16_t)life < 0 ? 22 : 24);
		if ((int16_t)life >= 0)
		{
			const uint16_t life_backup = player->life_backup;
			cycles((uint16_t)life_word != life_backup ? 22 : 20);
			if ((uint16_t)life_word == life_backup)
			{
				cycles(16);
				return;
			}
			cycles(18);
			player_methods(player).pos_override_commit();
			const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
			const uint8_t first_attack = first_attack_done;
			first_attack_done = 1u;
			cycles((first_attack != 0u) ? 54 : 52);
			if (first_attack == 0u)
			{
				opponent->win_quote = 2u;
				opponent->win_quote_sub = 0u;
				cycles(32);
			}
			player->hits_taken++;
			player->hit_side_toggle ^= 1u;
			cycles((player->deferred_damage == 0u) ? 58 : 56);
			if (player->deferred_damage == 0u)
			{
				p_player = player;
				hit_reaction_take(other_side, spawn_cursor, life_word, kept_word, spawn_ring, p_player);
				return;
			}
			const uint8_t final_round = final_round_reached;
			cycles((final_round != 0u) ? 34 : 32);
			if (final_round == 0u)
			{
				const uint16_t deferred_damage_spawn = opponent->deferred_damage_spawn;
				other_side = opponent->index;
				cycles(46);
				spawn_request_post(deferred_damage_spawn, (uint16_t)other_side, spawn_cursor, spawn_ring);
			}
			const uint16_t deferred_damage = player->deferred_damage;
			player->deferred_damage = 0u;
			const uint16_t life_left = life_word - deferred_damage;
			set_low_word(life_word, life_left);
			cycles((int16_t)life_left >= 0 ? 42 : 40);
			if ((int16_t)life_left >= 0)
			{
				p_player = player;
				hit_reaction_take(other_side, spawn_cursor, life_word, kept_word, spawn_ring, p_player);
				return;
			}
			life_word = life_word | 0xFFFFu;
			player->life = 0xFFFFu;
			cycles(34);
		}
	}
	cycles((player->state == PLAYER_THROWN) ? 26 : 28);
	if (player->state == PLAYER_THROWN)
	{
		cycles(16);
		return;
	}
	const uint8_t winner = round_winner;
	cycles((int8_t)winner < 0 ? 22 : 20);
	if ((int8_t)winner < 0)
	{
		player_methods(player).player_ko_enter(other_side, spawn_cursor, life_word, spawn_ring);
		p_player = player;
		return;
	}
	const uint8_t index = player->index;
	cycles(12);
	p_player = player;
	round_over_hit(index, other_side, spawn_cursor, life_word, kept_word, spawn_ring, p_player);
}

/* Takes the pending hit with the life in D3: its reaction, strength, hit box, influences and stun attack;
   a random recovery direction when a dizzy suppression was pending, otherwise the stun's count
   (dizzy_accumulate); then the hit state (throw_state_c for reactions 0x16 and 0x20), Claw's weapon
   roll and the hit's first step. 'life_word' the life the hit leaves, handed on to the hit's first step (the
   original's D3). 'kept_word' leftover word handed on to the hit's first step (the original's D4). 'spawn_ring' the
   caller's spawn request ring, handed on to the claw roll and the hit's first step (the original's A4). */
void hit_reaction_take(uint32_t &rng_taps, uint32_t &loader_facing, uint32_t &life_word, uint32_t &kept_word, uint32_t &spawn_ring, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	uint32_t ignored = 0;

	player->nudged = 0u;
	player->ko_record_kind = 0u;
	player->life_backup = life_word;
	player->life = life_word;
	cycles(74);
	player_methods(player).player_field_clear();
	player->hit_reaction = player->hit_reaction_pending;
	player->hit_strength = player->hit_strength_pending;
	player->hit_box_flag = player->hit_box_flag_pending;
	player->hit_influence_b = player->hit_influence_b_pending;
	player->hit_influence_a = player->hit_influence_a_pending;
	player->knockback_dir_flag = player->knockback_dir_flag_pending;
	player->stun_attack_id = player->stun_attack_id_pending;
	const uint8_t suppress = player->dizzy_suppress_pending | player->dizzy_suppress_b_pending;
	player->dizzy_suppress_pending = 0u;
	player->dizzy_suppress_b_pending = 0u;
	cycles((suppress != 0u) ? 210 : 212);
	if (suppress != 0u)
	{
		bool zero = false;

		cycles(18);
		const uint32_t random = rng(rng_taps, zero);
		player->recovery_dir = hit_shared_final_recovery_dir[(random & 0x1Eu) / 2u];
		cycles(48);
	}
	else
	{
		cycles(20);
		dizzy_accumulate(player);
	}
	player->state = PLAYER_HIT;
	player->substate = 0u;
	player->state_variant = 0u;
	player->throw_state_c = 0u;
	player->hit_landed = 0u;
	const uint8_t dizzy_flag = player->dizzy_flag;
	cycles((dizzy_flag != 0u) ? 102 : 100);
	if (dizzy_flag == 0u)
	{
		cycles((player->hit_reaction == 0x20u) ? 26 : 24);
		if (player->hit_reaction != 0x20u)
		{
			cycles((player->hit_reaction == 0x16u) ? 26 : 24);
			if (player->hit_reaction == 0x16u)
			{
				player->throw_state_c = 1u;
				cycles(16);
			}
			else
				cycles(10);
		}
		else
		{
			player->throw_state_c = 1u;
			cycles(16);
		}
	}
	cycles(18);
	player_methods(player).claw_weapon_roll(rng_taps, loader_facing, spawn_ring);
	cycles(14);
	p_player = player;
	player_arm_hit(rng_taps, loader_facing, life_word, kept_word, ignored, spawn_ring, p_player);
}

/* Commits the body offset (+0x2AA, mirrored when facing left) into pos_x once, when body_offset_on is
   set. */
void player_methods::pos_override_commit(void)
{
	const uint8_t body_offset_on = player->body_offset_on;
	cycles((body_offset_on == 0u) ? 22 : 20);
	if (body_offset_on == 0u)
	{
		cycles(16);
		return;
	}
	uint16_t offset = player->body_offset_x;
	const uint8_t facing = player->facing;
	cycles((facing != FACING_LEFT) ? 34 : 32);
	if (facing == FACING_LEFT)
	{
		offset = (uint16_t)(0u - offset);
		cycles(4);
	}
	player->pos_x += offset;
	player->body_offset_on = 0u;
	cycles(32);
	cycles(16);
}

/* The hit's commit once the round is over (0x07AE00): a player whose bit round_winner does not hold
   enters the KO; the other takes the hit at life 0, its deferred damage cleared (and posted for the
   opponent unless it is the final round). 'other_side' the opponent's side for the deferred damage's effect, handed
   on to the KO or the hit (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor, handed on to
   the KO or the hit (the original's D2). 'life_word' set to the life 0 the hit is taken at (the original's D3).
   'kept_word' leftover word handed on to the hit (the original's D4). */
void round_over_hit(uint8_t index, uint32_t &other_side, uint32_t &spawn_cursor, uint32_t &life_word, uint32_t &kept_word, uint32_t &ring_base, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;	/* (hit_reaction_take hands it back) */

	const uint8_t winner = round_winner;
	const uint8_t player_bit = shl32(1u, (int)(index & 7u));
	cycles((winner & player_bit) == 0u ? 22 : 20);
	if ((winner & player_bit) == 0u)
		player_methods(player).player_ko_enter(other_side, spawn_cursor, life_word, ring_base);
	else
	{
		const uint16_t deferred_damage = player->deferred_damage;
		player->deferred_damage = 0u;
		cycles((deferred_damage == 0u) ? 42 : 40);
		if (deferred_damage != 0u)
		{
			const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
			const uint8_t final_round = final_round_reached;
			cycles((final_round != 0u) ? 34 : 32);
			if (final_round == 0u)
			{
				const uint16_t deferred_damage_spawn = player->deferred_damage_spawn;
				other_side = opponent->index;
				cycles(46);
				spawn_request_post(deferred_damage_spawn, (uint16_t)other_side, spawn_cursor, ring_base);
			}
		}
		life_word = 0u;
		cycles(14);
		hit_reaction_take(other_side, spawn_cursor, life_word, kept_word, ring_base, player);
	}
	p_player = player;
}

/* Enters the KO phase in the state the hit's pending reaction gives (player_ko_enter_data), and runs
   its first step. 'frame_word' low word: the KO state's jump offset, then the animation's frame word (the original's
   D1). */
void player_methods::player_ko_enter(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &anim_loader)
{
	ko_phase_enter(player, KO_FLIGHT, 74);	/* (the state is overwritten below) */
	player->state = player_ko_enter_data[player->hit_reaction_pending >> 1];
	cycles(92);
	player_ko_dispatch(player, frame_word, loader_facing, sound_third, anim_loader);
}

/* Claw's weapon roll on a hit (0x07AE8C): while he wears it, the eighth hit on gives a random chance
   (the bits of 0xDFDF) to lose it: the claw drop object (0x28, at his place 0x50 up; obj_work_82 1 for
   the old Claw played by a human), its sound for the other side unless it is the final round, and his
   hit box without the claw (claw_weapon_roll_data, +0x84 or +0x88). 'rng_taps' the random taps, then the roll's mask
   0xDFDF, then the other side (the original's D1). 'p_object' the caller's A4, the claw drop object once
   allocated (the original's A4). */
void player_methods::claw_weapon_roll(uint32_t &rng_taps, uint32_t &new_cursor, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;

	const uint8_t claw_flag = player->claw_flag;
	cycles((claw_flag == 0u) ? 22 : 24);
	if (claw_flag != 0u)
	{
		const uint8_t claw_hits = player->claw_hits;
		cycles((claw_hits >= 8u) ? 26 : 24);
		if (claw_hits >= 8u)
		{
			bool zero = false;

			cycles(18);
			const uint32_t random = rng(rng_taps, zero);
			set_low_word(rng_taps, 0xDFDFu);
			const uint32_t bit = shl32(1u, (int)(random & 0xFu));
			cycles((rng_taps & bit) != 0u ? 32 : 34);
			if ((rng_taps & bit) == 0u)
			{
				uint32_t ignored = 0;

				player->claw_flag = 0u;
				cycles(34);
				obj8_alloc(ignored, object.address, zero);
				cycles(zero ? 10 : 8);
				if (!zero)
				{
					object->active = 1u;
					object->obj_type = OBJ_CLAW_DROP_28;
					object->owner = address_of(player);
					object->pos_x = player->pos_x;
					object->pos_y = player->pos_y;
					object->pos_y += 0x50u;
					object->facing = player->facing;
					object->obj_work_82 &= 0xFFu;
					const uint8_t human_controlled = player->human_controlled;
					cycles((human_controlled == 0u) ? 162 : 160);
					if (human_controlled != 0u)
					{
						const uint8_t char_old = player->char_old;
						cycles((char_old == 0u) ? 22 : 20);
						if (char_old != 0u)
						{
							object->obj_work_82 = (object->obj_work_82 & 0xFFu) | 0x100u;
							cycles(16);
						}
					}
					const uint8_t final_round = final_round_reached;
					cycles((final_round != 0u) ? 22 : 20);
					if (final_round == 0u)
					{
						rng_taps = player->index ^ 1u;
						cycles(50);
						spawn_request_post(0x2012u, (uint16_t)rng_taps, new_cursor, object.address);
					}
				}
				uint16_t hitbox = 0x84u;
				const uint8_t human_controlled = player->human_controlled;
				cycles((human_controlled == 0u) ? 42 : 40);
				if (human_controlled != 0u)
				{
					const uint8_t char_old = player->char_old;
					cycles((char_old == 0u) ? 22 : 20);
					if (char_old != 0u)
					{
						hitbox = 0x88u;
						cycles(8);
					}
				}
				player->hitbox_ptr = DATA32(claw_weapon_roll_data_ADDRESS + hitbox);
				cycles(30);
			}
		}
		else
		{
			player->claw_hits++;
			cycles(26);
		}
	}
	cycles(16);
	p_object = object;
}

/* "Does the player want to block": an incoming threat (the opponent's projectile in range, or the
   opponent attacking within 0xE0) and the stick held backward (or, with the debug switches, a nudge in
   progress); an opponent's reach box that answers the input decides first. Returns true in p_zero for
   no. 'block_anim_index' handed back 1 when the player wants to block, else 0 (the original's D0). 'input_word' low
   word handed back as the input read (the original's D1). 'loader_facing' low word handed back as the reach probe
   leaves it (the original's D2). */
void state_pred_a(ram_ptr<struct player> player, uint32_t &block_anim_index, uint32_t &input_word, uint32_t &loader_facing, uint32_t &cleared, ram_ref<struct player> p_player_2, bool &p_zero)
{
	uint16_t input = (uint16_t)input_word;
	uint32_t distance_word = loader_facing;
	block_anim_index = 0;
	const auto finish = [&]()
	{
		set_low_word(input_word, input);
		set_low_word(loader_facing, distance_word);
	};

	cycles(18);
	player_methods(player).opponent_within_x_range(p_player_2, p_zero);
	cycles((!p_zero) ? 10 : 8);
	if (p_zero)
	{
		p_player_2 = pointer_to((int16_t)player->opponent);
		cycles((p_player_2->attack_flag == 0u) ? 34 : 36);
		if (p_player_2->attack_flag == 0u)
		{
			p_zero = true;
			block_anim_index = 0u;
			cycles(20);
			finish();
			return;
		}
		const uint16_t x_gap = player->x_gap;
		cycles((x_gap > 0xE0u) ? 26 : 28);
		if (x_gap > 0xE0u)
		{
			p_zero = true;
			block_anim_index = 0u;
			cycles(20);
			finish();
			return;
		}
	}
	const uint8_t debug_on = debug_mode;
	cycles((debug_on == 0u) ? 22 : 20);
	if (debug_on != 0u)
	{
		const uint8_t switches = debug_switches_b;
		cycles((switches & 4u) != 0u ? 26 : 24);
		if ((switches & 4u) == 0u)
		{
			const uint8_t switches_2 = debug_switches_b;
			cycles((switches_2 & 0x40u) == 0u ? 26 : 24);
			if ((switches_2 & 0x40u) != 0u)
			{
				const uint8_t nudge_timer = player->nudge_timer;
				cycles((nudge_timer == 0u) ? 22 : 20);
				if (nudge_timer != 0u)
				{
					p_zero = false;
					block_anim_index = 1u;
					cycles(20);
					finish();
					return;
				}
			}
		}
	}
	input = player->curr_input;
	set_low_word(block_anim_index, input);
	p_player_2 = pointer_to((int16_t)player->opponent);
	const uint8_t reach_override_on = p_player_2->reach_override_on;
	cycles((reach_override_on == 0u) ? 50 : 48);
	if (reach_override_on != 0u)
	{
		cycles(20);
		player_methods(p_player_2).reach_probe((uint8_t)input, player, distance_word, cleared, p_zero);
		cycles(p_zero ? 10 : 8);
		if (!p_zero)
		{
			cycles(16);
			finish();
			return;
		}
	}
	/* The stick's left and right swapped when facing right: bit 0 is then backward. */
	const uint8_t facing = player->facing;
	cycles((facing == 0u) ? 22 : 20);
	if (facing != 0u)
	{
		block_anim_index = 0u;
		cycles((input & 1u) == 0u ? 24 : 22);
		if ((input & 1u) != 0u)
		{
			block_anim_index = block_anim_index | 2u;
			cycles(8);
		}
		cycles((input & 2u) == 0u ? 20 : 18);
		if ((input & 2u) != 0u)
		{
			block_anim_index = block_anim_index | 1u;
			cycles(8);
		}
	}
	const uint16_t backward = block_anim_index & 1u;
	cycles((backward == 0u) ? 18 : 16);
	p_zero = backward == 0u;
	block_anim_index = (backward == 0u) ? 0u : 1u;
	cycles(20);
	finish();
}

/* "Is the opponent's projectile in range": its first owned object (+0x1D4), else its second, within
   0x70 or 0xE0 by the side it is on and its facing. Returns true in p_zero for no
   (or no object); p_player_2 is left at the object. */
void player_methods::opponent_within_x_range(ram_ref<struct player> p_player_2, bool &p_zero)
{
	uint16_t object = mem_read16((int16_t)player->opponent + 0x1D4u);
	cycles((object != 0u) ? 34 : 32);
	if (object == 0u)
	{
		p_player_2 = pointer_to((int16_t)player->opponent);
		object = p_player_2->owned_object2_ptr;
		cycles((object == 0u) ? 34 : 32);
		if (object == 0u)
		{
			cycles(20);
			p_zero = true;
			return;
		}
	}
	p_player_2 = pointer_to((int16_t)object);
	uint16_t gap = mem_read16(address_of(p_player_2) + 6u) - player->pos_x;
	uint16_t limit = 0;
	cycles((int16_t)gap >= 0 ? 38 : 36);
	if ((int16_t)gap >= 0)
	{
		const uint8_t object_facing = mem_read8(address_of(p_player_2) + 0x12u);
		cycles((object_facing != 0u) ? 22 : 20);
		limit = (object_facing != 0u) ? 0x70u : 0xE0u;
	}
	else
	{
		gap = (uint16_t)(0u - gap);
		const uint8_t object_facing = mem_read8(address_of(p_player_2) + 0x12u);
		cycles((object_facing == 0u) ? 26 : 24);
		if (object_facing == 0u)
			limit = 0x70u;
		else
		{
			cycles(10);
			limit = 0xE0u;
		}
	}
	cycles((gap > limit) ? 18 : 16);
	cycles(20);
	p_zero = gap > limit;
}

/* Two one-test predicates back to back, each its own `bsr.w` target, returning in the zero flag: true
   when facing_latch is the facing... */
bool player_methods::state_pred_bank(void)
{
	const bool same_facing = (uint8_t)(player->facing_latch - player->facing) == 0u;
	cycles(40);
	return same_facing;
}

/* ... and true when stick_up_forced is set or up (bit 3) is not held. */
bool player_methods::lib_stick_bit3(void)
{
	const uint8_t stick_up_forced = player->stick_up_forced;
	cycles((stick_up_forced != 0u) ? 22 : 20);
	if (stick_up_forced != 0u)
	{
		cycles(20);
		return true;
	}
	const bool up_released = (player->curr_input & 8u) == 0u;
	cycles(38);
	return up_released;
}

/* "Am I on the floor": at or below 0x28, puts pos_y on it and returns true (p_zero, D0 0); above it
   returns false (D0 1). 'airborne' 0 on the floor, 1 above it (the original's D0). */
uint32_t player_methods::pos_y_floor_clamp(bool &p_zero)
{
	uint32_t airborne = 0;
	const uint16_t pos_y = player->pos_y;
	cycles((pos_y <= 0x28u) ? 26 : 24);
	if (pos_y <= 0x28u)
	{
		player->pos_y = 0x28;
		airborne = 0u;
		cycles(36);
		p_zero = true;
		return airborne;
	}
	airborne = 1u;
	cycles(20);
	p_zero = false;
	return airborne;
}

/* True while the round has no winner. */
bool set_state_win_lose(void)
{
	const bool none = round_winner == 0u;
	cycles(28);
	return none;
}

/* Puts the player in its round's end: a draw (round_winner negative) the lose state with the draw's
   pose, a player whose bit round_winner holds the win state, the other the lose state; its fields
   cleared and the pose's animation set. 'anim_group' low word: the animation group the started state sets (the
   original's D1). 'loader_facing' facing word the animation loader and sound pan take (the original's D2).
   'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the win
   quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::set_state_win_lose_body(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t facing_low = loader_facing;
	uint8_t pose = 0;
	uint32_t state = 0;

	cycles(18);
	player_field_clear();
	player->dizzy_suppress_pending = 0u;
	player->dizzy_suppress_b_pending = 0u;
	player->winlose_pose = 0u;
	const uint8_t winner = round_winner;
	cycles((int8_t)winner < 0 ? 70 : 68);
	if ((int8_t)winner < 0)
	{
		pose = WINLOSE_DRAW;
		state = PLAYER_LOSE;
		cycles(8);
	}
	else
	{
		const uint8_t winners = round_winner;
		const uint8_t player_bit = shl32(1u, (int)(player->index & 7u));
		cycles((winners & player_bit) == 0u ? 34 : 32);
		if ((winners & player_bit) == 0u)
		{
			pose = WINLOSE_LOSE;
			state = PLAYER_LOSE;
			cycles(18);
		}
		else
		{
			pose = WINLOSE_WIN;
			state = PLAYER_WIN;
			cycles(18);
		}
	}
	player->state = state;
	player->winlose_pose = pose;
	player->substate = 0u;
	player->state_variant = 0u;
	anim_group = 2u;
	cycles(74);
	anim_loader = set_animation_reset(pose, player, anim_group, facing_low, anim_record);
	set_low_byte(loader_facing, facing_low);
}

/* Runs the character's motion driver (char_dispatch_h_reaction, by its row), unless the opponent's
   +0x1FA is set. 'scratch' handed on to the character's motion driver and back as it leaves it (the original's D1). */
void player_methods::char_dispatch_h_call(uint32_t &scratch, uint32_t &sound_pan, uint32_t &third, uint32_t &kicks, uint32_t &kept_pointer)
{
	const uint8_t opponent_1fa = mem_read8((int16_t)player->opponent + 0x1FAu);
	cycles((opponent_1fa == 0u) ? 34 : 32);
	if (opponent_1fa != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t row = character_row(player, 18u);
	uint32_t driver = PROGRAM32(char_dispatch_h_reaction_ADDRESS + (int16_t)((uint32_t)(int8_t)row << 2));
	cycles(44);
	switch (driver)
	{
	case ryu_motion_driver_ADDRESS:
		scratch = ryu(player).motion_driver(scratch);
		return;
	case honda_motion_driver_ADDRESS:
		honda(player).motion_driver(driver, scratch, sound_pan, third, kicks, kept_pointer);
		return;
	case blanka_motion_driver_ADDRESS:
		blanka(player).motion_driver(scratch, sound_pan);
		return;
	case guile_motion_driver_ADDRESS:
		scratch = guile(player).motion_driver(scratch);
		return;
	case ken_motion_driver_ADDRESS:
		scratch = ken(player).motion_driver(scratch);
		return;
	case chun_motion_driver_ADDRESS:
		chun(player).motion_driver(scratch, sound_pan);
		return;
	case zangief_motion_driver_ADDRESS:
		zangief(player).motion_driver(driver, scratch, sound_pan, third, kicks, kept_pointer);
		return;
	case dhalsim_motion_driver_ADDRESS:
		dhalsim(player).motion_driver(scratch, kicks);
		return;
	case dictator_motion_driver_ADDRESS:
		scratch = dictator(player).motion_driver(scratch);
		return;
	case sagat_motion_driver_ADDRESS:
		scratch = sagat(player).motion_driver(scratch);
		return;
	case boxer_motion_driver_ADDRESS:
		scratch = boxer(player).motion_driver(scratch);
		return;
	case claw_motion_driver_ADDRESS:
		scratch = claw(player).motion_driver(scratch);
		return;
	case cammy_motion_driver_ADDRESS:
		scratch = cammy(player).motion_driver(scratch);
		return;
	case hawk_motion_driver_ADDRESS:
		hawk(player).motion_driver(driver, scratch, sound_pan, third, kicks, kept_pointer);
		return;
	case fei_motion_driver_ADDRESS:
		scratch = fei(player).motion_driver(scratch);
		return;
	case deejay_motion_driver_ADDRESS:
		scratch = deejay(player).motion_driver(scratch);
		return;
	case old_ryu_ken_motion_driver_ADDRESS:
		scratch = old_ryu_ken(player).motion_driver(scratch);
		return;
	case old_honda_motion_driver_ADDRESS:
		old_honda(player).motion_driver(scratch, sound_pan);
		return;
	case old_blanka_motion_driver_ADDRESS:
		old_blanka(player).motion_driver(scratch, sound_pan);
		return;
	case old_guile_motion_driver_ADDRESS:
		scratch = old_guile(player).motion_driver(scratch);
		return;
	case old_chun_motion_driver_ADDRESS:
		old_chun(player).motion_driver(scratch, sound_pan);
		return;
	case old_zangief_motion_driver_ADDRESS:
		old_zangief(player).motion_driver(driver, scratch, sound_pan, third, kicks, kept_pointer);
		return;
	case old_dhalsim_motion_driver_ADDRESS:
		old_dhalsim(player).motion_driver(scratch, kicks);
		return;
	case old_dictator_motion_driver_ADDRESS:
		scratch = old_dictator(player).motion_driver(scratch);
		return;
	case old_sagat_motion_driver_ADDRESS:
		scratch = old_sagat(player).motion_driver(scratch);
		return;
	case old_boxer_motion_driver_ADDRESS:
		scratch = old_boxer(player).motion_driver(scratch);
		return;
	case old_claw_motion_driver_ADDRESS:
		scratch = old_claw(player).motion_driver(scratch);
		return;
	case old_cammy_motion_driver_ADDRESS:
		scratch = old_cammy(player).motion_driver(scratch);
		return;
	case old_hawk_motion_driver_ADDRESS:
		old_hawk(player).motion_driver(driver, scratch, sound_pan, third, kicks, kept_pointer);
		return;
	case old_fei_motion_driver_ADDRESS:
		scratch = old_fei(player).motion_driver(scratch);
		return;
	case old_deejay_motion_driver_ADDRESS:
		scratch = old_deejay(player).motion_driver(scratch);
		return;
	case akuma_motion_driver_ADDRESS:
		scratch = akuma(player).motion_driver(scratch, kicks);
		return;
	default:
		invalid_jump(driver);
	}
}

/* Runs the character's attack check (char_dispatch_i_predicate, by its row); its answer in p_zero. 'anim_group' low
   word: the animation group the started state sets (the original's D1). 'loader_facing' facing word the animation
   loader and sound pan take (the original's D2). 'frames_left' the animation's frames left, threaded to the attack
   checks (the original's D3). 'kept_word' leftover word the character's attack checks keep (the original's D4).
   'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader entry (also the win
   quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::char_dispatch_i_call(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero)
{
	uint32_t kept_copy = kept_word;

	const uint8_t row = character_row(player, 18u);
	uint32_t check = PROGRAM32(char_dispatch_i_predicate_ADDRESS + (int16_t)((uint32_t)(int8_t)row << 2));
	cycles(44);
	switch (check)
	{
	case ryu_input_edge_i_ADDRESS:
		ryu(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case honda_input_edge_i_ADDRESS:
		honda(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case blanka_input_edge_i_ADDRESS:
		blanka(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case guile_input_edge_i_ADDRESS:
		guile(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case ken_input_edge_i_ADDRESS:
		ken(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case chun_input_edge_i_ADDRESS:
		chun(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case zangief_input_edge_i_ADDRESS:
		zangief(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case dhalsim_input_edge_i_ADDRESS:
		dhalsim(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case dictator_input_edge_i_ADDRESS:
		dictator(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case sagat_input_edge_i_ADDRESS:
		sagat(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case boxer_input_edge_i_ADDRESS:
		boxer(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case claw_input_edge_i_ADDRESS:
		claw(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case cammy_input_edge_i_ADDRESS:
		cammy(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case hawk_input_edge_i_ADDRESS:
		hawk(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case fei_input_edge_i_ADDRESS:
		fei(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case deejay_input_edge_i_ADDRESS:
		deejay(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_ryu_ken_input_edge_i_ADDRESS:
		old_ryu_ken(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_honda_input_edge_i_ADDRESS:
		old_honda(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_blanka_input_edge_i_ADDRESS:
		old_blanka(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_guile_input_edge_i_ADDRESS:
		old_guile(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_chun_input_edge_i_ADDRESS:
		old_chun(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_zangief_input_edge_i_ADDRESS:
		old_zangief(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_dhalsim_input_edge_i_ADDRESS:
		old_dhalsim(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_dictator_input_edge_i_ADDRESS:
		old_dictator(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_sagat_input_edge_i_ADDRESS:
		old_sagat(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_boxer_input_edge_i_ADDRESS:
		old_boxer(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_claw_input_edge_i_ADDRESS:
		old_claw(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_cammy_input_edge_i_ADDRESS:
		old_cammy(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_hawk_input_edge_i_ADDRESS:
		old_hawk(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_fei_input_edge_i_ADDRESS:
		old_fei(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_deejay_input_edge_i_ADDRESS:
		old_deejay(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case akuma_input_edge_i_ADDRESS:
		akuma(player).input_edge_i(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	default:
		invalid_jump(check);
	}
	set_low_word(kept_word, kept_copy);
	anim_record = check;
}

/* Runs the character's second attack check (char_dispatch_j_predicate, by its row); its answer in
   p_zero. 'anim_group' low word: the animation group the started state sets (the original's D1). 'loader_facing'
   facing word the animation loader and sound pan take (the original's D2). 'frames_left' the animation's frames
   left, threaded to the attack checks (the original's D3). 'kept_word' leftover word the character's attack checks
   keep (the original's D4). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation
   loader entry (also the win quote's opponent and sound request's kept pointer) (the original's A4). */
void char_dispatch_j_call(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero)
{
	uint32_t kept_copy = kept_word;

	const uint8_t row = character_row(player, 14u);
	uint32_t check = PROGRAM32(char_dispatch_j_predicate_ADDRESS + (int16_t)((uint32_t)(int8_t)row << 2));
	cycles(44);
	switch (check)
	{
	case ryu_input_edge_j_ADDRESS:
		ryu(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case honda_input_edge_j_ADDRESS:
		player_methods(player).honda_input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case blanka_input_edge_j_ADDRESS:
		blanka(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case guile_input_edge_j_ADDRESS:
		guile(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case ken_input_edge_j_ADDRESS:
		ken(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case chun_input_edge_j_ADDRESS:
		chun(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case zangief_input_edge_j_ADDRESS:
		zangief(player).input_edge_j(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case dhalsim_input_edge_j_ADDRESS:
		dhalsim(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case dictator_input_edge_j_ADDRESS:
		dictator(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case sagat_input_edge_j_ADDRESS:
		sagat(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case boxer_input_edge_j_ADDRESS:
		boxer(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case claw_input_edge_j_ADDRESS:
		claw(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case cammy_input_edge_j_ADDRESS:
		cammy(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case hawk_input_edge_j_ADDRESS:
		hawk(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case fei_input_edge_j_ADDRESS:
		fei(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case deejay_input_edge_j_ADDRESS:
		deejay(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_ryu_ken_input_edge_j_ADDRESS:
		old_ryu_ken(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_honda_input_edge_j_ADDRESS:
		old_honda(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_blanka_input_edge_j_ADDRESS:
		old_blanka(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_guile_input_edge_j_ADDRESS:
		old_guile(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_chun_input_edge_j_ADDRESS:
		old_chun(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_zangief_input_edge_j_ADDRESS:
		old_zangief(player).input_edge_j(anim_group, loader_facing, frames_left, kept_copy, check, anim_loader, p_zero);
		break;
	case old_dhalsim_input_edge_j_ADDRESS:
		old_dhalsim(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_dictator_input_edge_j_ADDRESS:
		old_dictator(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_sagat_input_edge_j_ADDRESS:
		old_sagat(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_boxer_input_edge_j_ADDRESS:
		old_boxer(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_claw_input_edge_j_ADDRESS:
		old_claw(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_cammy_input_edge_j_ADDRESS:
		old_cammy(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_hawk_input_edge_j_ADDRESS:
		old_hawk(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_fei_input_edge_j_ADDRESS:
		old_fei(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case old_deejay_input_edge_j_ADDRESS:
		old_deejay(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	case akuma_input_edge_j_ADDRESS:
		akuma(player).input_edge_j(anim_group, loader_facing, frames_left, anim_loader, p_zero);
		break;
	default:
		invalid_jump(check);
	}
	set_low_word(kept_word, kept_copy);
	anim_record = check;
}

/* Runs the character's third attack check (char_dispatch_k_predicate, by its row); its answer in p_zero
   and p_negative. 'frame_slot' handed on to the character's attack check (the original's D1). 'loader_facing' facing
   word the animation loader and sound pan take (the original's D2). 'frames_left' the animation's frames left,
   threaded to the attack check (the original's D3). 'kept_word' leftover word the attack check keeps (the original's
   D4). 'anim_record' handed back as the attack check's address (the original's A0). 'anim_loader' the animation
   loader entry (also the sound request's kept pointer) (the original's A4). */
void player_methods::char_dispatch_k_call(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, bool &p_zero, bool &p_negative)
{
	const uint8_t row = character_row(player, 14u);
	uint32_t check = PROGRAM32(char_dispatch_k_predicate_ADDRESS + (int16_t)((uint32_t)(int8_t)row << 2));
	cycles(44);
	switch (check)
	{
	case ryu_input_edge_k_ADDRESS:
		ryu(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case honda_input_edge_k_ADDRESS:
		honda(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case blanka_input_edge_k_ADDRESS:
		blanka(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case guile_input_edge_k_ADDRESS:
		guile(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case ken_input_edge_k_ADDRESS:
		ken(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case chun_input_edge_k_ADDRESS:
		chun(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case zangief_input_edge_k_ADDRESS:
		zangief(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case dhalsim_input_edge_k_ADDRESS:
		dhalsim(player).input_edge_k(frame_slot, loader_facing, check, anim_loader, p_zero, p_negative);
		break;
	case dictator_input_edge_k_ADDRESS:
		dictator(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case sagat_input_edge_k_ADDRESS:
		sagat(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case boxer_input_edge_k_ADDRESS:
		boxer(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case claw_input_edge_k_ADDRESS:
		claw(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case cammy_input_edge_k_ADDRESS:
		cammy(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case hawk_input_edge_k_ADDRESS:
		hawk(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case fei_input_edge_k_ADDRESS:
		fei(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case deejay_input_edge_k_ADDRESS:
		deejay(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_ryu_ken_input_edge_k_ADDRESS:
		old_ryu_ken(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_honda_input_edge_k_ADDRESS:
		old_honda(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_blanka_input_edge_k_ADDRESS:
		old_blanka(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_guile_input_edge_k_ADDRESS:
		old_guile(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case old_chun_input_edge_k_ADDRESS:
		old_chun(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case old_zangief_input_edge_k_ADDRESS:
		old_zangief(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case old_dhalsim_input_edge_k_ADDRESS:
		old_dhalsim(player).input_edge_k(frame_slot, loader_facing, check, anim_loader, p_zero, p_negative);
		break;
	case old_dictator_input_edge_k_ADDRESS:
		old_dictator(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_sagat_input_edge_k_ADDRESS:
		old_sagat(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_boxer_input_edge_k_ADDRESS:
		old_boxer(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_claw_input_edge_k_ADDRESS:
		old_claw(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case old_cammy_input_edge_k_ADDRESS:
		old_cammy(player).input_edge_k(frame_slot, loader_facing, frames_left, kept_word, check, anim_loader, p_zero, p_negative);
		break;
	case old_hawk_input_edge_k_ADDRESS:
		old_hawk(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_fei_input_edge_k_ADDRESS:
		old_fei(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case old_deejay_input_edge_k_ADDRESS:
		old_deejay(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	case akuma_input_edge_k_ADDRESS:
		akuma(player).input_edge_k(frame_slot, loader_facing, frames_left, check, anim_loader, p_zero, p_negative);
		break;
	default:
		invalid_jump(check);
	}
	anim_record = check;
}

/* The first of a bank of a predicate and four state setters (the targets of the `bsr.w` / `bne.w` pairs
   in state_decide_chain and the state handlers at 0x0783xx-0x078Dxx): true (p_zero) when down (bit 2)
   is not held; the input in D0. 'input_word' low word: the current input (the original's D0). */
void player_methods::state_setter_bank(uint32_t &input_word, bool &p_zero)
{
	const uint16_t curr_input = player->curr_input;
	const bool down_released = (curr_input & 4u) == 0u;
	cycles(38);
	set_low_word(input_word, curr_input);
	p_zero = down_released;
}

/* Enters the jump state's fall (substate 2), with no speed but gravity 0x48, in the air, animation 0x10.
   'frame_word' low word handed back as the animation group 0x10 (the original's D1). */
uint32_t player_methods::set_state_jump_plain(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record)
{
	player->state = PLAYER_JUMPING;
	player->substate = 2u;
	player->state_variant = 0u;
	player->block_timer = 0u;
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0x48;
	player->air_state = 1u;
	uint32_t anim_group = 0x10u;
	cycles(146);
	const uint32_t anim_loader = set_animation_reset(0u, player, anim_group, loader_facing, anim_record);
	set_low_word(frame_word, anim_group);
	return anim_loader;
}

/* The standing player's decisions: with down held, a normal attack (the character's second check), a
   crouching block (state_pred_a) or the crouch (PLAYER_LANDING's substate 2); otherwise a normal attack
   (its first check), the jump with up held, the walk or stand by the stick (human_neutral_stand), the
   stand turned (PLAYER_LANDING) or the standing block. 'anim_group' low word: the animation group the started state
   sets (the original's D1). 'loader_facing' facing word the animation loader and sound pan take (the original's D2).
   'frames_left' the animation's frames left, threaded to the attack checks (the original's D3). 'kept_word' leftover
   word the character's attack checks keep (the original's D4). 'anim_record' the animation record (the original's
   A0). 'anim_loader' the animation loader entry (also the win quote's opponent and sound request's kept pointer)
   (the original's A4). */
void state_decide_chain(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;
	bool zero = false;
	uint32_t block_anim_index = 0, ignored = 0, ignored_2 = 0;

	player->facing = player->facing_latch;
	cycles(38);
	player_methods(player).state_setter_bank(ignored, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		player->facing = player->facing_latch;
		cycles(38);
		char_dispatch_j_call(player, anim_group, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
		cycles((!zero) ? 10 : 12);
		if (zero)
		{
			player->throw_refused = 0u;
			cycles(34);
			state_pred_a(player, block_anim_index, anim_group, loader_facing, frames_left, ignored_2, zero);
			cycles((!zero) ? 10 : 12);
			if (!zero)
			{
				player->state = PLAYER_BLOCKING;
				player->substate = 4u;
				player->state_variant = 0u;
				player->block_timer = 0u;
				set_low_word(anim_group, 0x16u);
				cycles(82);
				anim_loader = set_animation_reset(block_anim_index, player, anim_group, loader_facing, anim_record);
				p_player = player;
				return;
			}
			player->state = PLAYER_LANDING;
			player->substate = 2u;
			player->state_variant = 0u;
			set_low_word(anim_group, 0xEu);
			cycles(66);
			anim_loader = set_animation_reset(block_anim_index, player, anim_group, loader_facing, anim_record);
			p_player = player;
			return;
		}
		start_normal_attack(player);
		p_player = player;
		return;
	}
	cycles(18);
	player_methods(player).char_dispatch_i_call(anim_group, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		start_normal_attack(player);
		p_player = player;
		return;
	}
	player->throw_refused = 0u;
	cycles(34);
	zero = player_methods(player).lib_stick_bit3();
	cycles((!zero) ? 10 : 12);
	if (!zero)
	{
		player_methods(player).set_state_jump_directional(anim_group, loader_facing, anim_record, anim_loader);
		p_player = player;
		return;
	}
	cycles(18);
	state_pred_a(player, block_anim_index, anim_group, loader_facing, frames_left, ignored_2, zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		const uint16_t horizontal = player->curr_input & 3u;
		cycles((horizontal != 0u) ? 30 : 32);
		if (horizontal != 0u)
		{
			p_player = player;
			human_neutral_stand(anim_group, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
			return;
		}
		player->state = PLAYER_LANDING;
		player->substate = 0u;
		player->state_variant = 0u;
		set_low_word(anim_group, 0xCu);
		cycles(66);
		anim_loader = set_animation_reset((uint8_t)horizontal, player, anim_group, loader_facing, anim_record);
		p_player = player;
		return;
	}
	player->state = PLAYER_BLOCKING;
	player->substate = 0u;
	player->state_variant = 0u;
	player->block_timer = 0u;
	set_low_word(anim_group, 0x12u);
	cycles(82);
	anim_loader = set_animation_reset(block_anim_index, player, anim_group, loader_facing, anim_record);
	p_player = player;
}

/* The crouching player's decisions: a normal attack (the character's second check), the crouching
   block (state_pred_a) or the crouch (animation 4). 'anim_group' low word: the animation group the started state
   sets (the original's D1). 'loader_facing' facing word the animation loader and sound pan take (the original's D2).
   'frames_left' the animation's frames left, threaded to the attack checks (the original's D3). 'kept_word' leftover
   word the character's attack checks keep (the original's D4). 'anim_record' the animation record (the original's
   A0). 'anim_loader' the animation loader entry (also the win quote's opponent and sound request's kept pointer)
   (the original's A4). */
void player_methods::stand_crouch_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t block_anim_index = 0, ignored = 0;

	cycles(18);
	char_dispatch_j_call(player, anim_group, loader_facing, frames_left, kept_word, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 12);
	if (zero)
	{
		cycles(18);
		state_pred_a(player, block_anim_index, anim_group, loader_facing, frames_left, ignored, zero);
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			player->state = PLAYER_BLOCKING;
			player->substate = 4u;
			player->state_variant = 0u;
			player->block_timer = 0u;
			set_low_word(anim_group, 0x16u);
			cycles(82);
			anim_loader = set_animation_reset(block_anim_index, player, anim_group, loader_facing, anim_record);
			return;
		}
		player->state = PLAYER_CROUCHING;
		player->substate = 0u;
		player->state_variant = 0u;
		set_low_word(anim_group, 4u);
		cycles(68);
		anim_loader = set_animation_reset(block_anim_index, player, anim_group, loader_facing, anim_record);
		return;
	}
	start_normal_attack(player);
}

/* Enters the jump with the character's launch speeds for the stick's direction (the table at 0x07B4F2,
   0x20 bytes a row, 8 a direction), mirrored when facing right, and animation 8. 'started_group' low word: the
   animation group the jump started (the original's D1). 'loader_facing' facing word the animation loader and sound
   pan take (the original's D2). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation
   loader entry (also the win quote's opponent and sound request's kept pointer) (the original's A4). */
void player_methods::set_state_jump_directional(uint32_t &started_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t facing_low = loader_facing;

	player->state = PLAYER_JUMPING;
	player->substate = 0u;
	player->state_variant = 0u;
	player->block_timer = 0u;
	cycles(82);
	step_select_from_input();
	const uint8_t row = character_row(player, 14u);
	uint32_t speeds = 0x7B4F2u + (int16_t)((uint32_t)(int8_t)row << 5);
	uint16_t direction = (uint16_t)((uint32_t)(int8_t)(player->step_index ^ player->facing) << 3);
	player->vel_x = DATA16(speeds + (int16_t)direction);
	player->accel_x = DATA16(speeds + 2u + (int16_t)direction);
	player->vel_y = DATA16(speeds + 4u + (int16_t)direction);
	player->accel_y = DATA16(speeds + 6u + (int16_t)direction);
	const uint8_t facing = player->facing;
	cycles((facing == FACING_LEFT) ? 194 : 192);
	if (facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	uint32_t anim_group = 8u;
	cycles(18);
	anim_loader = set_animation_prologue(direction, player, anim_group, facing_low, speeds);
	set_low_word(started_group, anim_group);
	set_low_byte(loader_facing, facing_low);
	anim_record = speeds;
}

/* The computer's player, by its phase: the start, the fight, the KO. 'frame_word' low word: the phase's jump
   offset, then the animation's frame word (the original's D1). 'kept_word' leftover word handed on to the fight (the original's D4). 'anim_loader' the animation
   loader entry (also the sound request's kept pointer) (the original's A4). */
void player_dispatch_cpu(uint8_t ai_probe_result, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &kept_word, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t state_phase = p_player->state_phase;
	set_low_word(frame_word, player_dispatch_cpu_table[state_phase / 2u]);
	cycles(40);
	switch (state_phase)
	{
	case PHASE_START:
		player_methods(p_player).cpu_player_start(frame_word, loader_facing, anim_loader);
		return;
	case PHASE_FIGHT:
		cpu_state_machine_head(ai_probe_result, frame_word, loader_facing, sound_third, kept_word, anim_loader, p_player);
		return;
	case PHASE_KO:
		player_methods(p_player).cpu_state_ko(frame_word, loader_facing, sound_third, anim_loader);
		return;
	default:
		invalid_jump(player_dispatch_cpu_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Starts the computer's player for the match: its init, object 0x8F, reach box, AI script and its
   limits by character (0x24EAE8), animation 2. 'frame_word' handed to the match init and script install; low word
   the animation group 2 (the original's D1). 'loader_facing' low byte handed back as the animation loader leaves it
   (the original's D2). 'anim_loader' the animation loader entry (also the sound request's kept pointer) (the match
   init's object) (the original's A4). */
void player_methods::cpu_player_start(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	uint32_t facing_low = loader_facing;

	player->state_phase += 2u;
	cycles(34);
	player_match_init(player, frame_word, anim_loader);
	cycles(18);
	spawn_obj_type_8f(pointer_to(anim_loader));
	cycles(18);
	ai(player).reach_box_copy();
	player->ai_mode = 2u;
	cycles(34);
	uint32_t anim_record = ai(player).script_install(frame_word);	/* (the animation reset's A0 below) */
	player->step_index = 2u;
	player->step_index_anim = 2u;
	cycles(46);
	ai(player).round_state_selector();
	const uint16_t row = (uint16_t)((uint32_t)player->character << 2);
	const uint32_t limits = 0x24EAE8u + row;
	player->ai_y_gap_limit = DATA16(limits);
	player->ai_y_position_limit = DATA16(limits + 2u);
	set_low_word(frame_word, 2u);
	cycles(108);
	anim_loader = set_animation_reset(row, player, frame_word, facing_low, anim_record);
	set_low_byte(loader_facing, facing_low);
}

namespace
{
/* The intro of character 8 played by the computer in the first round (cpu_state_machine_head_table, by
   cpu_state.state_step). */
enum cpu_intro_step : uint16_t
{
	INTRO_ANIM_START = 0,
	INTRO_OBJECT_STEP = 2,
	INTRO_OBJECT_SOUND = 4,
};

/* Akuma's entrance played by the computer in the first round (cpu_state_machine_head_entrance_step_table,
   by cpu_state.entrance_step). */
enum cpu_entrance_step : uint16_t
{
	ENTRANCE_SPAWN_PAIR = 0,
	ENTRANCE_TIMER = 2,
	ENTRANCE_WALK = 4,
	ENTRANCE_SPAWN_OBJECT = 6,
	ENTRANCE_TIMER_RESET = 8,
	ENTRANCE_ANIM = 10,
};

/* The computer's stand (cpu_stand_substate_dispatch_table). */
enum cpu_stand_substate : uint16_t
{
	CPU_STAND_ENTER = 0,
	CPU_STAND_DECIDE = 2,
};

/* Runs the AI script's phase body (cpu_state_machine_head_ai_script_phase_table, by ai_script_phase). 'frame_word'
   handed on to the phase body (the original's D1). 'pick_scratch' handed on to the phase body (the original's D2).
   'limit_scratch' handed on to the phase body (the original's D3). 'operand_scratch' handed on to the phase body
   (the original's D4). 'work_pointer' handed on to the phase body (the original's A0). */
void ai_script_phase_run(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &pick_scratch, uint32_t &limit_scratch, uint32_t &operand_scratch, uint32_t &work_pointer)
{
	const uint32_t body = PROGRAM32(cpu_state_machine_head_ai_script_phase_table_ADDRESS + (uint16_t)(player->ai_script_phase * 2u));
	cycles(54);
	switch (body)
	{
	case ai_phase1_body_ADDRESS:
		ai(player).phase1_body(frame_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		break;
	case ai_phase2_body_ADDRESS:
		ai(player).phase2_body(frame_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		break;
	case ai_phase3_body_ADDRESS:
		ai(player).phase3_body(frame_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		break;
	case ai_phase4_body_ADDRESS:
		ai(player).phase4_body(frame_word, pick_scratch, limit_scratch, operand_scratch, work_pointer);
		break;
	default:
		invalid_jump(body);
	}
}
}

/* The computer's player in the fight (0x07BB22): character 8's intro or Akuma's entrance in the first
   round; otherwise, unless the players are frozen or the opponent's +0x1FA is set, the frame's tick, a
   held throw's placement, the AI's gates and its script's phase (not while hit or thrown), the state's
   step until the AI stops asking for another decision, and the hit's commit. 'frame_word' low word: the step's jump
   offset, then the animation's frame word (the original's D1). 'loader_facing' facing word the animation loader and
   sound pan take (the original's D2). 'frames_left' the animation's frames left (also the sound's third word),
   threaded to the state's step (the original's D3). 'kept_word' leftover word threaded to the AI and the state's
   step (the original's D4). 'p_object' the caller's A4 (the original's A4). */
void cpu_state_machine_head(uint8_t ai_probe_result, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, ram_ref<struct object> p_object, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> player = p_player;
	bool fight = false;
	uint32_t anim_record = 0, ignored = 0;

	const uint8_t char_akuma = player->char_akuma;
	cycles((char_akuma == 0u) ? 22 : 20);
	if (char_akuma == 0u)
	{
		const uint16_t round = match_round;
		cycles((round != 0u) ? 22 : 20);
		if (round == 0u)
		{
			const uint8_t character = player->character;
			cycles((character != 8u) ? 26 : 24);
			if (character == 8u)
			{
				const uint8_t intro_phase = round_intro_phase;
				cycles((intro_phase == 0u) ? 22 : 20);
				if (intro_phase != 0u)
				{
					cycles(12);
					const uint16_t step = player->cpu_state.state_step;
					set_low_word(frame_word, cpu_state_machine_head_table[step / 2u]);
					cycles(40);
					switch (step)
					{
					case INTRO_ANIM_START:
						player_methods(player).dictator_cpu_entrance_start(frame_word, loader_facing, p_object.address);
						p_player = player;
						return;
					case INTRO_OBJECT_STEP:
						player_methods(player).dictator_cpu_entrance_step(frame_word, loader_facing, frames_left, p_object.address);
						p_player = player;
						return;
					case INTRO_OBJECT_SOUND:
						player_methods(player).dictator_cpu_entrance_effect(frame_word, loader_facing, frames_left, p_object);
						p_player = player;
						return;
					default:
						invalid_jump(cpu_state_machine_head_table_ADDRESS + (int16_t)frame_word);
					}
				}
			}
		}
		fight = true;
	}
	else
	{
		const uint8_t intro_phase = round_intro_phase;
		cycles((intro_phase == 0u) ? 22 : 20);
		fight = intro_phase == 0u;
		if (!fight)
		{
			cycles(12);
			const uint16_t round = match_round;
			cycles((round != 0u) ? 22 : 20);
			if (round == 0u)
			{
				const uint16_t entrance_step = player->cpu_state.entrance_step;
				set_low_word(frame_word, cpu_state_machine_head_entrance_step_table[entrance_step / 2u]);
				cycles(40);
				switch (entrance_step)
				{
				case ENTRANCE_SPAWN_PAIR:
					p_object = player_methods(player).akuma_cpu_entrance_spawn_pair(p_object);
					p_player = player;
					return;
				case ENTRANCE_TIMER:
					player_methods(player).akuma_cpu_entrance_timer();
					p_player = player;
					return;
				case ENTRANCE_WALK:
					akuma_cpu_entrance_walk(player, frame_word, loader_facing, frames_left, p_object.address);
					p_player = player;
					return;
				case ENTRANCE_SPAWN_OBJECT:
					player_methods(player).akuma_cpu_entrance_effect(frame_word, loader_facing, p_object);
					p_player = player;
					return;
				case ENTRANCE_TIMER_RESET:
					player_methods(player).akuma_cpu_entrance_cue(frame_word, loader_facing, p_object.address);
					p_player = player;
					return;
				case ENTRANCE_ANIM:
					frame_word = obj_anim_advance_keep_frame_word(frame_word, player);    /* (the original has its own copy) */
					p_player = player;
					return;
				default:
					invalid_jump(cpu_state_machine_head_entrance_step_table_ADDRESS + (int16_t)frame_word);
				}
			}
			/* Past the first round, Akuma's entrance is its object alone. */
			bool none_free = false;
			cycles(18);
			obj8_alloc(ignored, p_object.address, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				p_object->active = 1u;
				p_object->obj_type = OBJ_CPU_ENTRANCE_6D;
				p_object->owner = address_of(player);
				p_object->pos_x = player->pos_x;
				p_object->pos_y = player->pos_y;
				p_object->facing = player->facing;
				p_object->obj_work_80 = 0u;
				p_object->variant = 1u;
				player->cpu_state.entrance_object = address_of(p_object);
				cycles(148);
			}
			round_intro_phase = 0u;
			cycles(32);
		}
	}
	if (fight)
	{
		const uint8_t frozen = players_frozen;
		cycles((frozen == 0u) ? 22 : 20);
		if (frozen != 0u)
		{
			cycles(10);
			anim::advance(player, frame_word, ignored);
			p_player = player;
			return;
		}
		const uint8_t opponent_1fa = mem_read8((int16_t)player->opponent + 0x1FAu);
		cycles((opponent_1fa != 0u) ? 34 : 36);
		if (opponent_1fa == 0u)
		{
			player->ai_threat_answered = 0u;
			player->ai_request_answered = 0u;
			player->ai_request_answer_blocked = 0u;
			cycles(68);
			player_methods(player).player_frame_tick();
			const uint8_t throw_flag = player->throw_flag;
			cycles((int8_t)throw_flag >= 0 ? 22 : 20);
			if ((int8_t)throw_flag < 0)
			{
				cycles(18);
				loader_facing = player_methods(player).poll_throw_soften(loader_facing);
				cycles(10);
				player_methods(player).held_player_place(frame_word, loader_facing, p_object.address);
				p_player = player;
				return;
			}
			ai_reaction_observe(player);    /* (a port's reaction delay: game/ai_reaction.h) */
			cycles(18);
			ai(player).phase_1_timer(frame_word, loader_facing);
			cycles(18);
			anim_record = ai(player).request_checks_run(loader_facing, frames_left, kept_word);
			cycles(18);
			ai(player).threat_latch_update(ai_probe_result, frame_word, loader_facing, kept_word, anim_record);
			cycles((player->state == PLAYER_HIT) ? 26 : 24);
			if (player->state != PLAYER_HIT)
			{
				cycles((player->state == PLAYER_THROWN) ? 26 : 24);
				if (player->state != PLAYER_THROWN)
					ai_script_phase_run(player, frame_word, loader_facing, frames_left, kept_word, anim_record);
			}
			for (;;)
			{
				player->ai_decision_loop_flag = 0u;
				cycles(34);
				cpu_state_dispatch(frame_word, loader_facing, frames_left, kept_word, anim_record, p_object.address, player);
				const uint8_t decide_again = player->ai_decision_loop_flag;
				cycles((decide_again != 0u) ? 22 : 20);
				if (decide_again == 0u)
					break;
				ai_script_phase_run(player, frame_word, loader_facing, frames_left, kept_word, anim_record);
			}
			cycles(12);
			p_player = player;
			hit_reaction_body(frame_word, loader_facing, frames_left, kept_word, p_object.address, p_player);
			return;
		}
		cycles(16);
	}
}

/* The computer player's state (0x07BC64): stand, crouch, jump, walk, block, normals, specials, hit, win,
   lose, thrown. 'frame_word' frame word: the state's jump offset, then the animation's frame word (the original's
   D1). 'loader_facing' facing word the animation loader and sound pan take (the original's D2). 'frames_left' the
   animation's frames left, threaded to the attack checks (the original's D3). 'kept_word' leftover word threaded on
   to the state arms (the original's D4). 'anim_record' the animation record (the original's A0). 'anim_loader' the
   animation loader entry (also the win quote's opponent and sound request's kept pointer) (the original's A4). */
void cpu_state_dispatch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &kept_word, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t state = p_player->state;
	set_low_word(frame_word, cpu_state_dispatch_table[state / 2u]);
	cycles(44);
	switch (state)
	{
	case PLAYER_STANDING:
		cpu_stand_substate_dispatch(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	case PLAYER_CROUCHING:
		cpu_crouch_substate_dispatch(frame_word, loader_facing, kept_word, anim_record, anim_loader, frames_left, p_player);
		return;
	case PLAYER_JUMPING:
		cpu_jump_substate_dispatch(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	case PLAYER_LANDING:
		cpu_walk_substate_dispatch(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	case PLAYER_BLOCKING:
		cpu_block_substate_dispatch(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player);
		return;
	case PLAYER_NORMAL_ATTACK:
		anim_record = cpu_state_normal(frame_word, loader_facing, frames_left, kept_word, anim_loader, p_player);
		return;
	case PLAYER_SPECIAL_MOVE:
		cpu_state_special();
		return;
	case PLAYER_HIT:
		cpu_state_hit(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player.address);
		return;
	case PLAYER_WIN:
		player_methods(p_player).cpu_state_win(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case PLAYER_LOSE:
		player_methods(p_player).cpu_state_lose(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case PLAYER_THROWN:
		cpu_state_thrown(frame_word, loader_facing, frames_left, kept_word, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(cpu_state_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The computer's stand (0x07BC86): its entry, then its decisions. 'frame_word' low word: the substate's jump offset,
   then the animation's frame word (the original's D1). 'anim_record' the animation record (the original's A0). */
void cpu_stand_substate_dispatch(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = p_player->substate;
	set_low_word(frame_word, cpu_stand_substate_dispatch_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case CPU_STAND_ENTER:
		cpu_stand_enter(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_STAND_DECIDE:
		cpu_stand_decide(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cpu_stand_substate_dispatch_table_ADDRESS + (int16_t)frame_word);
	}
}
