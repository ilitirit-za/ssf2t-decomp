/**
 *    Name:        players/cpu_characters.cpp
 *    Description: the computer's code per character: Ryu's, Ken's and Akuma's attacks (their normals and
 *                 special moves), the other characters' special moves, jumping attacks, air throw tries,
 *                 throw turns and neutral picks that their own files call; five win poses (Akuma's,
 *                 M. Bison's, Sagat's, Balrog's, Vega's); M. Bison's and Akuma's entrances; the throw boxes
 *                 and the players' shadows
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
/* Akuma's win pose's state variants (akuma_win_pose) */
enum : uint8_t { AKUMA_POSE_START = 0, AKUMA_POSE_ANIMATE = 2, AKUMA_POSE_CUE = 4, AKUMA_POSE_IDLE = 6 };
}

/* Akuma's win pose's last state: nothing more to do. */
static void akuma_pose_idle(void)
{
	cycles(16);
}

/* Akuma's win and lose pose (char_dispatch_g_substate5's row 0x10), by the state variant (the table at
   0x0A915E): its start, the animation, the effect at the scene's cue, and idle. 'index_word' supplies the high byte
   of the state-variant index (the original's D0). 'frame_word' animation frame slot (low word first the dispatch
   offset) (the original's D1). 'loader_facing' the pose mask as the animation loader leaves it (the original's D2).
   'anim_record' animation record (A0) handed through (the original's A0). 'anim_loader' animation loader's address
   (the original's A4). */
void akuma_win_pose(uint16_t index_word, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t state_variant = (uint16_t)((index_word & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, akuma_win_pose_table[state_variant / 2u]);
	cycles(40);
	switch (state_variant)
	{
	case AKUMA_POSE_START:
		akuma_win_pose_start(player, frame_word, loader_facing, third, anim_record, anim_loader, anim_record);
		return;
	case AKUMA_POSE_ANIMATE:
		anim::advance_keep_frame_word(player, frame_word, anim_record);    /* (the original has a copy of it here) */
		return;
	case AKUMA_POSE_CUE:
		player_methods(player).akuma_win_pose_effect(anim_record, anim_loader);
		return;
	case AKUMA_POSE_IDLE:
		akuma_pose_idle();
		return;
	default:
		invalid_jump(akuma_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The pose's start: steps the variant, latches the knockdown and the facing, and says the win pose has
   begun. A human winner of the final fight's second round against Akuma goes to the effect at the
   scene's cue. Otherwise picks the pose (animation group 0x52) by a random bit of a mask: 0x1082 after a
   first round's win, 0xEF7D after the others, 0x5555 in the linked game (where linked_pose_forced forces
   pose 1). Pose 0 comes with the voice 0x171009B, the random pose 1 faces left and has none. 'anim_group' animation
   group 0x52 handed to set_animation (the original's D1). 'pose_mask' random pose mask, then the facing the
   animation loader leaves (the original's D2). 'anim_record' animation record, its storage also the opponent's
   address (p_a0) (the original's A0). 'anim_loader' animation loader's address (the original's A4). 'opponent_ref'
   the opponent's record, kept in the caller's register (the original's A0). */
void akuma_win_pose_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &pose_mask, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> opponent_ref)
{
	bool negative = false;

	player->state_variant += 2u;
	player->knockdown_latch = 1u;
	player->facing = player->facing_latch;
	win_pose_begun = 1u;
	cycles((player->human_controlled == 0u) ? 102 : 100);
	if (player->human_controlled != 0u)
	{
		const uint8_t final_fight = ladder_final_fight;
		cycles((final_fight == 0u) ? 22 : 20);
		if (final_fight != 0u)
		{
			cycles((player->rounds_won != 2u) ? 26 : 24);
			if (player->rounds_won == 2u)
			{
				opponent_ref = pointer_to((int16_t)player->opponent);
				cycles((opponent_ref->char_akuma == 0u) ? 34 : 32);
				if (opponent_ref->char_akuma != 0u)
				{
					player->state_variant = AKUMA_POSE_CUE;
					cycles(32);
					return;
				}
			}
		}
	}

	/* the voice, then the pose's animation */
	auto pose_with_voice = [&](uint32_t pose) {
		uint32_t voice = 0x171009Bu;
		cycles(30);
		sound_req_player_saved(player, voice, pose_mask, third, anim_loader);
		anim_group = 0x52u;
		cycles(14);
		set_animation(player, pose, anim_group, pose_mask, opponent_ref.address, anim_loader, negative);
	};

	set_low_word(pose_mask, 0x5555u);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 30 : 28);
	if (linked == 0u)
	{
		set_low_word(pose_mask, 0x1082u);
		cycles((player->rounds_won == 1u) ? 34 : 32);
		if (player->rounds_won != 1u)
		{
			set_low_word(pose_mask, 0xEF7Du);
			cycles(8);
		}
	}
	else
	{
		const uint8_t forced = linked_pose_forced;
		cycles((forced == 0u) ? 22 : 20);
		if (forced != 0u)
		{
			cycles(14);
			pose_with_voice(1u);
			return;
		}
	}
	cycles(18);
	uint32_t ignored = 0;
	bool zero = false;
	const uint32_t random = rng(ignored, zero);
	const uint32_t bit = shl32(1u, (int)(random & 0xFu));
	cycles((pose_mask & bit) == 0u ? 32 : 30);
	if ((pose_mask & bit) == 0u)
	{
		pose_with_voice(0u);
		return;
	}
	uint32_t pose = 1u;
	player->facing = FACING_LEFT;
	cycles(30);
	anim_group = 0x52u;
	cycles(14);
	set_animation(player, pose, anim_group, pose_mask, opponent_ref.address, anim_loader, negative);
}

/* At the scene's cue 2, steps on to idle and spawns the pose's effect (OBJ_PLAYER_EFFECT_99), owned by
   the player. 'effect_object' spawned effect's address (aliased by p_object) (the original's A4). */
void player_methods::akuma_win_pose_effect(uint32_t &new_free_sp, ram_ref<struct object> p_object)
{
	const uint8_t cue = scene_cue;
	cycles((cue != 2u) ? 26 : 24);
	if (cue == 2u)
	{
		player->state_variant += 2u;
		cycles(34);
		bool none_free = false;
		obj8_alloc(new_free_sp, p_object.address, none_free);
		cycles(none_free ? 10 : 12);
		if (!none_free)
		{
			p_object->active = 1u;
			p_object->obj_type = OBJ_PLAYER_EFFECT_99;
			p_object->owner = address_of(player);
			cycles(44);
		}
	}
	akuma_pose_idle();
}

/* A copy of move_integrate (the same C, at its own addresses): reached from Akuma's code. */
void player_methods::move_integrate_a9220(void)
{
	move_integrate();
}

namespace
{
/* the CPU's Ryu's special moves (action_phase, while cpu_move_mode is set): the Hadouken, the
   Tatsumaki, the Shoryuken, the air Tatsumaki and the Shinku Hadouken */
enum : uint8_t { RYU_CPU_HADOUKEN = 0, RYU_CPU_TATSUMAKI = 2, RYU_CPU_SHORYUKEN = 4, RYU_CPU_AIR_TATSUMAKI = 6, RYU_CPU_SHINKU_HADOUKEN = 8 };
/* a crouching normal's substates (Ryu's, Ken's and Akuma's computer) */
enum : uint8_t { CPU_CROUCH_START = 0, CPU_CROUCH_ANIMATE = 2 };
}

/* The CPU's Ryu's attacks: with cpu_move_mode clear a normal by the action mode (standing or crouching,
   the table at 0x0A9278), else a special move by the action phase (the table at 0x0A97B6). 'frame_word' the action's
   dispatch word, then the frame word its handler leaves (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'frames_left' the animation's frames left the crouch arm keeps,
   scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low word, scratch elsewhere
   (the original's D4). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader
   entry (the original's A4). */
void ryu_cpu_attack(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, ryu_cpu_attack_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_STAND:
			ryu_cpu_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			ryu_cpu_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(ryu_cpu_attack_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, ryu_cpu_attack_table_2[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case RYU_CPU_SHINKU_HADOUKEN:
		ryu_cpu_shinku_hadouken(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case RYU_CPU_HADOUKEN:
		ryu_cpu_hadouken(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case RYU_CPU_SHORYUKEN:
		ryu_cpu_shoryuken(special, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	case RYU_CPU_AIR_TATSUMAKI:
		ryu_cpu_air_tatsumaki(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case RYU_CPU_TATSUMAKI:
		ryu_cpu_tatsumaki(special, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_attack_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Ryu's standing normal by its action phase (the table at 0x0A9288): a punch or a kick. 'frame_word'
   animation frame slot (low word first the dispatch offset) (the original's D1). */
void ryu_cpu_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, ryu_cpu_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		ryu_cpu_stand_punch(action_phase, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		ryu_cpu_stand_kick(action_phase, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Ryu's standing punch by its strength (the table at 0x0A9298). 'frame_word' animation frame slot (low
   word first the dispatch offset) (the original's D1). 'damage' damage word handed through (the original's D4). */
void ryu_cpu_stand_punch(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, ryu_cpu_stand_punch_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		ryu::cpu_punch_light(strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		ryu::cpu_punch_medium(strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		ryu::cpu_punch_heavy(strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_stand_punch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The stand actions' attack dispatchers' signature (ryu_cpu_attack, ken_cpu_attack) */
typedef void (*cpu_attack_dispatch)(uint16_t d0, uint32_t &p_d1, uint32_t &p_d2, uint32_t &p_d3, uint32_t &p_d4, uint32_t &p_a0, uint32_t &p_a4, ram_ref<struct player> p_player);

/* A CPU normal's animation (the original's two copies of it, Ryu's and Ken's): back to neutral when the
   frame's sign is set; the animation's advance at a frame whose low byte is 0 or while the projectile
   gate holds; else the stand checks, which go to the neutral poses or chain into the next attack
   ('next_attack' by the action the checks report). 'frame_word' animation frame slot the advance leaves (the
   original's D1). 'loader_facing' facing the animation loader leaves (the original's D2). 'third' sound request's
   third word, scratch elsewhere (the original's D3). 'throw_reach' throw checks' reach word, scratch elsewhere (the
   original's D4). 'anim_record' animation record (the original's A0). 'anim_loader' animation loader's address (the
   original's A4). */
static void cpu_normal_animate(cpu_attack_dispatch next_attack, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		cpu_neutral_pick(frame_word, loader_facing, third, throw_reach, anim_loader, anim_record, p_player);    /* (Ryu's calls its own copy of it) */
		return;
	}
	cycles(((uint8_t)p_player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)p_player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	cycles(20);
	bool zero = false;
	player_methods(p_player).ai_projectile_gate(frame_word, loader_facing, anim_record, zero);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	p_player->substate = 0u;
	cycles(36);
	uint32_t next = 0;
	player_methods(p_player).cpu_stand_checks(next, anim_record, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(12);
		cpu_neutral_pose_dispatch(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	next_attack((uint16_t)next, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
}

/* The CPU's Ryu's normals' animation (0x0A92D8): cpu_normal_animate, chaining into
   ryu_cpu_attack. 'frame_word' animation frame slot the advance leaves (the original's D1).
   'loader_facing' facing the animation loader leaves (the original's D2). 'third' sound request's third word,
   scratch elsewhere (the original's D3). 'throw_reach' throw checks' reach word, scratch elsewhere (the original's
   D4). 'anim_record' animation record (the original's A0). 'anim_loader' animation loader's address (the original's
   A4). */
void ryu_cpu_normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_normal_animate(ryu_cpu_attack, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
}

/* A throw's hit (the original's two copies of it, the CPU's Ryu's and Akuma's): advances the animation
   at a frame whose low byte is 0; at a frame whose low byte's sign is set requests sound 'sound' with pan
   0x80, clears the low byte and advances; at any other frame steps the substate and applies hit reaction
   0xB from the side opposite its facing, and advances. 'work' frame slot, then the throw sound's word, then the
   facing handed to the hit (the original's D1). 'hit_class' sound pan, then the hit class handed to the hit (the
   original's D2). 'third' sound request's third word (0x80 in its low word) (the original's D3). 'anim_record'
   animation record the advance goes on to (the original's A0). 'anim_loader' animation loader's address (the
   original's A4). */
static void throw_hit_apply(ram_ptr<struct player> player, uint32_t sound, uint32_t &work, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t frame = (uint8_t)player->anim_frame;
	cycles((frame == 0u) ? 22 : 20);
	if (frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	const bool sound_frame = (frame & 0x80u) != 0u;
	cycles(sound_frame ? 10 : 8);
	if (sound_frame)
	{
		work = sound;
		set_low_word(third, 0x80u);
		cycles(38);
		sound_req_by_facing(player, work, hit_class, third, anim_loader);
		player->anim_frame &= 0xFF00u;
		cycles(16);
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	player->substate += 2u;
	work = ((work & ~0xFFu) | player->facing) ^ 1u;
	hit_class = 0xBu;
	cycles(62);
	player_methods(player).hit_apply(0u, work, hit_class, damage, anim_record, anim_loader);
	cycles(10);
	cycles(10);
	anim::advance(player, work, anim_record);
}

/* The CPU's Ryu's throw's hit: throw_hit_apply with sound 0x1390063. 'work' frame slot, then the throw sound's word,
   then the facing handed to the hit (the original's D1). 'hit_class' sound pan, then the hit class handed to the hit
   (the original's D2). 'third' sound request's third word (0x80 in its low word) (the original's D3). 'anim_record'
   animation record the advance goes on to (the original's A0). 'anim_loader' animation loader's address (the
   original's A4). */
void player_methods::ryu_cpu_throw_hit(uint32_t &work, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	throw_hit_apply(player, 0x1390063u, work, hit_class, third, damage, anim_record, anim_loader);
}

/* Advances the animation, or for a frame whose sign is set turns the player round and lets the CPU pick
   a neutral action. 'frame_word' frame slot, the flipped facing in its low byte when turning (the original's D1).
   'loader_facing' facing the animation loader leaves (the original's D2). */
void player_flip_and_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)p_player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(p_player, frame_word, anim_record);
		return;
	}
	frame_word = ((frame_word & ~0xFFu) | p_player->facing) ^ 1u;
	p_player->facing = (uint8_t)frame_word;
	p_player->facing_latch = (uint8_t)frame_word;
	cycles(58);
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);    /* (the original has a copy of it here) */
}

/* The CPU's Ryu's standing kick by its strength (the table at 0x0A94EA). 'frame_word' animation frame slot (low word
   first the dispatch offset) (the original's D1). */
void ryu_cpu_stand_kick(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t strength = (uint16_t)((action_phase & ~0xFFu) | p_player->action_anim_sel);
	set_low_word(frame_word, ryu_cpu_stand_kick_table[(int16_t)strength / 2]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		ryu::cpu_kick_light(strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_MEDIUM:
		ryu::cpu_kick_medium(strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	case STRENGTH_HEAVY:
		ryu::cpu_kick_heavy(strength, frame_word, loader_facing, third, damage, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_stand_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A light kick's start: steps the substate, picks the step 0 (or 1 with the opponent not touching,
   x_gap not 0), starts it in animation group 0x42 and requests sound variant 0. 'anim_group' animation group 0x42 in
   its low word (the original's D1). 'third' sound request's third word (the original's D3). */
uint32_t cpu_light_kick_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	player->action_step = 0u;
	cycles((player->x_gap == 0u) ? 54 : 52);
	if (player->x_gap != 0u)
	{
		player->action_step = 1u;
		cycles(16);
	}
	set_low_word(anim_group, 0x42u);
	uint32_t step = player->action_step;
	cycles(38);
	bool negative = false;
	set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(0u, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The CPU's Ryu's crouching normal by its substate (the table at 0x0A96C8): its start, then the
   animation (ryu_cpu_normal_animate). 'frame_word' animation frame slot (low word first the dispatch offset) (the
   original's D1). 'frames_left' animation's frames left the crouch keeps (the original's D3). 'throw_reach' throw
   checks' reach word (the original's D4). 'anim_record' animation record (the original's A0). */
void ryu_cpu_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_crouch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_CROUCH_ANIMATE:
		ryu_cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_CROUCH_START:
		ryu(p_player).cpu_crouch_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	default:
		invalid_jump(ryu_cpu_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Ryu's jumping attack's start (char_dispatch_d_action's row 0): its step from the strength
   (one more while moving sideways), in animation group 0x48 (0x4A for a kick), with its voice requested
   twice (the original's own repeat). A kick with the air special pending turns, high enough (pos_y 0x38 or more),
   into the air Tatsumaki: the normal attack state's special, and negative set for it. 'anim_group' animation group
   0x48 (0x4A for a kick) in its low word (the original's D1). 'third' sound request's third word (the original's
   D3). */
void player_methods::ryu_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	/* the attack's animation and its voice, twice */
	auto animate = [&]() {
		uint32_t step = player->action_step;
		cycles(30);
		set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		cycles(38);
		sound_req_variant(player->action_anim_sel >> 1, player, anim_group, loader_facing, third, anim_loader);
		cycles(42);
		sound_req_variant(player->action_anim_sel >> 1, player, anim_group, loader_facing, third, anim_loader);
		p_negative = false;
		cycles(20);
	};

	player->action_mode = ACTION_JUMP;
	player->action_step = player->action_anim_sel;
	cycles((player->vel_x == 0u) ? 58 : 56);
	if (player->vel_x != 0u)
	{
		player->action_step++;
		cycles(16);
	}
	set_low_word(anim_group, 0x48u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase == ATTACK_PUNCH)
	{
		animate();
		return;
	}
	cycles((player->cpu_air_special_pending != 0u) ? 22 : 24);
	if (player->cpu_air_special_pending != 0u)
	{
		player->cpu_air_special_pending = 0u;
		cycles((player->pos_y < 0x38u) ? 42 : 40);
		if (player->pos_y < 0x38u)
		{
			set_low_word(anim_group, 0x4Au);
			cycles(8);
			animate();
			return;
		}
		player->cpu_special_active = 1u;
		player->state = PLAYER_NORMAL_ATTACK;
		player->cpu_move_mode = 1u;
		player->action_phase = RYU_CPU_AIR_TATSUMAKI;
		player->substate = 0u;
		player->state_variant = 0u;
		cycles(116);
		p_negative = true;
		return;
	}
	set_low_word(anim_group, 0x4Au);
	cycles(8);
	animate();
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): the CPU Ryu's stand actions'. 'frame_word'
   animation frame slot the neutral pick leaves (the original's D1). 'loader_facing' facing the animation loader
   leaves (the original's D2). */
void cpu_neutral_pick_ryu(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The CPU's Ryu's Shinku Hadouken by its substate (the table at 0x0A97CC): its start, the super's start,
   the wait for the release, the fireball and the end. 'frame_word' animation frame slot (low word first the dispatch
   offset) (the original's D1). 'loader_facing' facing the animation loader leaves, the sound pan on the way (the
   original's D2). 'throw_reach' throw checks' reach word (the original's D4). 'anim_loader' animation loader's
   address (the original's A4). */
void ryu_cpu_shinku_hadouken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_shinku_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ryu::SHINKU_START:
		shinku_hadouken_start((uint8_t)substate, p_player, frame_word, loader_facing, anim_record, anim_loader);    /* (its animation the substate: 0) */
		return;
	case ryu::SHINKU_SUPER_START:
		shinku_hadouken_super_start(p_player, frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ryu::SHINKU_WAIT_RELEASE:
		shinku_hadouken_wait_release(p_player);
		return;
	case ryu::SHINKU_FIREBALL:
		player_methods(p_player).ryu_cpu_shinku_hadouken_fireball(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ryu::SHINKU_END:
		anim::advance_or_cpu_pick(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);    /* (the original has a copy of it here) */
		return;
	default:
		invalid_jump(ryu_cpu_shinku_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shinku Hadouken's start: steps the substate, turns the sprite trails on and starts animation
   'anim_index' of group 0x54, the low byte of D2 kept from it. 'anim_group' animation group 0x54 (the original's
   D1). */
void shinku_hadouken_start(uint8_t anim_index, ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->sprite_trails = 1u;
	anim_group = 0x54u;
	cycles(46);
	anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, anim_record);
}

/* The super's start: advances the animation at a frame whose low byte is 0; else steps the substate,
   locks the actions and starts the super's effect (with A4 0). 'anim_loader' animation loader, cleared for the
   super's effect (the original's A4). */
void shinku_hadouken_super_start(ram_ptr<struct player> player, uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	player->substate += 2u;
	player->action_lock = 1u;
	cycles(44);
	anim_loader = 0u;
	super_effect_start(player, frame_slot, sound_pan, third, anim_loader);
}

/* Waits for the hold gate's release, then steps the substate and unlocks the actions. */
void shinku_hadouken_wait_release(ram_ptr<struct player> player)
{
	cycles((player->hold_gate != 0u) ? 22 : 20);
	if (player->hold_gate == 0u)
	{
		player->substate += 2u;
		player->action_lock = 0u;
		cycles(32);
	}
	cycles(16);
}

/* The Shinku Hadouken's fireball: animates, and at animation frame 2 steps the substate and launches it
   (PROJ_SHINKU_HADOUKEN_08, owned by the player) with its voice. p_object the fireball where one was
   allocated. 'frame_word' animation frame slot, then the voice's word (the original's D1). 'anim_record' animation
   record, then the allocator's free slot (the original's A0). 'fireball_object' launched fireball's address (aliased
   by p_object) (the original's A4). */
void player_methods::ryu_cpu_shinku_hadouken_fireball(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, ram_ref<struct object> p_object)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles(((uint8_t)player->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)player->anim_frame == 2u)
	{
		player->substate += 2u;
		cycles(34);
		bool none_free = false;
		uint32_t ignored = obj4_alloc(anim_record, p_object.address, none_free);
		cycles(none_free ? 10 : 12);
		if (!none_free)
		{
			const ram_ptr<struct object> fireball = p_object;
			fireball->active = 1u;
			fireball->obj_type = PROJ_SHINKU_HADOUKEN_08;
			fireball->pos_x = player->pos_x;
			fireball->pos_y = player->pos_y;
			fireball->facing = player->facing;
			fireball->owner = address_of(player);
			player->owned_object_ptr = address_of(fireball);
			cycles(134);
			sound_req_save(frame_word, sound_pan, third, 0u, address_of(fireball));
			ryu(player).voice_post(0x61u, 0x137u, 0x1500078u, address_of(fireball));
			cycles(18);
			sound_request_restore(frame_word, sound_pan, third, ignored, p_object.address);
		}
	}
	cycles(16);
}

/* The CPU's Ryu's Hadouken by its substate (the table at 0x0A989E): its start, the fireball and the
   recovery. 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1).
   'anim_loader' animation loader's address (the original's A4). */
void ryu_cpu_hadouken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ryu::HADOUKEN_START:
		player_methods(p_player).cpu_hadouken_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ryu::HADOUKEN_FIREBALL:
		player_methods(p_player).ryu_cpu_hadouken_fireball(frame_word, loader_facing, third, anim_record, anim_loader, anim_loader);
		return;
	case ryu::HADOUKEN_RECOVER:
		cpu_hadouken_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Hadouken's start (Ryu's and Ken's): steps the substate, adds 2 to the super meter and starts
   the throw's animation of group 0x4C by the strength (3 more for the Shakunetsu Hadouken,
   cpu_move_variant), the low byte of D2 kept from it. 'anim_group' animation group 0x4C (the original's D1). */
void player_methods::cpu_hadouken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(2u);
	uint32_t anim_index = player->action_anim_sel >> 1;
	cycles((player->cpu_move_variant == 0u) ? 42 : 40);
	if (player->cpu_move_variant != 0u)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	anim_group = 0x4Cu;
	cycles(14);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Hadouken's fireball: advances the animation until the frame's sign is set, then steps the
   substate and launches it (PROJ_RYU_HADOUKEN_05 of the strength, owned by the player; spawn_param 1, or
   0xFF for the Shakunetsu Hadouken) with its voice, and in every case picks the special's parameters
   (special 0, or 6 for the Shakunetsu) and advances. p_object the fireball where one was allocated, D2
   the special. 'frame_word' animation frame slot the advance leaves (the original's D1). 'special_index' facing the
   loader left (the voice's pan), then the special picked (the original's D2). 'anim_record' animation record, then
   the special's parameters (the original's A0). 'fireball_object' launched fireball's address (aliased by p_object)
   (the original's A4). */
void player_methods::ryu_cpu_hadouken_fireball(uint32_t &frame_word, uint32_t &special_index, uint32_t &third, uint32_t &anim_record, uint32_t &fireball_object, ram_ref<struct object> p_object)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 24);
	if ((int16_t)player->anim_frame >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}

	/* the special's parameters, and the animation's advance */
	auto special_params = [&]() {
		uint32_t special = 0u;
		cycles((player->cpu_move_variant == 0u) ? 26 : 24);
		if (player->cpu_move_variant != 0u)
		{
			special = 6u;
			cycles(4);
		}
		cycles(20);
		anim_record = ryu(player).special_param_pick((uint8_t)special);
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		special_index = special;
	};

	const uint32_t sound_pan = special_index;
	player->substate += 2u;
	cycles(34);
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0;
	ignored = obj4_alloc(ignored_2, p_object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (none_free)
	{
		special_params();
		return;
	}
	const ram_ptr<struct object> fireball = p_object;
	fireball->active = 1u;
	fireball->obj_type = PROJ_RYU_HADOUKEN_05;
	fireball->pos_x = player->pos_x;
	fireball->pos_y = player->pos_y;
	fireball->facing = player->facing;
	fireball->variant = player->action_anim_sel;
	fireball->owner = address_of(player);
	player->owned_object_ptr = address_of(fireball);
	fireball->spawn_param = 0u;    /* (written twice, as the original does) */
	fireball->spawn_param = 1u;
	cycles((player->cpu_move_variant == 0u) ? 190 : 188);
	if (player->cpu_move_variant != 0u)
	{
		fireball->spawn_param = 0xFFu;
		cycles(16);
	}
	cycles(18);
	sound_req_save(frame_word, sound_pan, third, 0u, address_of(fireball));
	ryu(player).voice_post(0x61u, 0x137u, 0x1500078u, address_of(fireball));
	cycles(18);
	uint32_t ignored_3 = 0, ignored_4 = 0;
	sound_request_restore(frame_word, ignored_3, third, ignored_4, p_object.address);
	special_params();
}

/* The Hadouken's recovery: counts the high byte of speed_select_timer down, and back to neutral (D2 0)
   when it runs out, else advances the animation. 'loader_facing' facing the animation loader leaves, cleared for the
   neutral pick (the original's D2). */
void cpu_hadouken_recover(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t count = (uint8_t)(p_player->speed_select_timer >> 8u);
	p_player->speed_select_timer = (p_player->speed_select_timer & 0xFFu) | ((count - 1u & 0xFFu) << 8u);
	cycles((count == 1u) ? 26 : 28);
	if (count == 1u)
	{
		loader_facing = 0u;
		cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);    /* (the original has a copy of it here) */
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_slot, anim_record);
}

/* The CPU's Ryu's Shoryuken by its substate (the table at 0x0A997A): its start, the lift off, the rise,
   the fall, the landing and the end. 'frame_word' animation frame slot (low word first the dispatch offset) (the
   original's D1). 'loader_facing' facing the animation loader leaves (the original's D2). 'third' sound request's
   third word (the original's D3). 'anim_loader' animation loader's address (the original's A4). */
void ryu_cpu_shoryuken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_shoryuken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ryu::SHORYUKEN_START:
		player_methods(p_player).ryu_cpu_shoryuken_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ryu::SHORYUKEN_LIFT_OFF:
		rising_move_lift_off(p_player, frame_word, anim_record);
		return;
	case ryu::SHORYUKEN_RISE:
		player_methods(p_player).cpu_shoryuken_rise(frame_word, anim_record);
		return;
	case ryu::SHORYUKEN_FALL:
		player_methods(p_player).cpu_shoryuken_fall(frame_word, loader_facing, third, anim_loader, anim_record);
		return;
	case ryu::SHORYUKEN_LANDED:
		anim::high_byte_advance_or_variant_clear_cpu(p_player, frame_word, anim_record);
		return;
	case ryu::SHORYUKEN_END:
		cpu_shoryuken_end(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(ryu_cpu_shoryuken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Shoryuken's start: steps the substate, adds 7 to the super meter, requests its voice (0x60, 0x136
   for player 2, panned by the facing; D3 as the request's restore leaves it), sets the motion by the
   strength and starts its animation of group 0x4E. 'anim_group' animation group 0x4E (the original's D1).
   'loader_facing' voice's pan kept across the request, then the facing the loader leaves (the original's D2).
   'third' sound request's third word the restore leaves (the original's D3). 'anim_loader' animation loader's
   address, kept across the voice (the original's A4). */
void player_methods::ryu_cpu_shoryuken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(7u);
	cycles(18);
	sound_req_save(anim_group, loader_facing, third, 0u, anim_loader);
	ryu(player).voice_post(0x60u, 0x136u, 0x1800054u, anim_loader);
	cycles(18);
	third = 0x1800054u;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	sound_request_restore(ignored, loader_facing, third, ignored_2, ignored_3);
	const uint16_t offset = (uint16_t)((uint32_t)player->action_anim_sel << 2);
	player->vel_x = ryu_cpu_shoryuken_start_data[offset / 2u];
	player->accel_x = stand_action_phase_4_start_accel_x[offset / 2u];
	player->vel_y = stand_action_phase_4_start_vel_y[offset / 2u];
	player->accel_y = stand_action_phase_4_start_accel_y[offset / 2u];
	uint32_t anim_index = (uint32_t)((offset & ~0xFFu) | player->action_anim_sel) >> 1;
	anim_group = 0x4Eu;
	cycles(156);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* A rising move's lift off (the Shoryuken's, of several characters): at a frame whose low byte is 0 steps
   the substate and leaves the ground; advances the animation (the low word of D1 from it). */
void rising_move_lift_off(ram_ptr<struct player> player, uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		player->substate += 2u;
		player->air_state = 1u;
		cycles(32);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Shoryuken's rise: moves (mirrored when facing left) while the sideways speed has not turned, then
   stops sideways and steps the substate; advances the animation (the low word of D1 from it). */
void player_methods::cpu_shoryuken_rise(uint32_t &frame_slot, uint32_t &anim_record)
{
	cycles((int16_t)player->vel_x < 0 ? 22 : 20);
	if ((int16_t)player->vel_x < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		player->substate += 2u;
		cycles(58);
		anim::advance(player, frame_slot, anim_record);
		return;
	}
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(50);
		move_integrate();    /* (the original calls a copy of it here, move_integrate_a9_cf0) */
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	else
	{
		cycles(18);
		move_integrate();
		cycles(10);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* The Shoryuken's fall: moves, and falling onto the floor steps the substate, lands with the landing's
   sounds and advances; else advances the animation at a frame whose low byte is 0. 'work' floor gap, then the
   landing sound's word, then the frame slot (the original's D1). */
void player_methods::cpu_shoryuken_fall(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, uint32_t &anim_record)
{
	cycles(18);
	move_integrate();
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		bool zero = false;
		uint32_t ignored = 0;
		{ uint32_t scratch = 0; floor_clamp(player, ignored, work, zero); }
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->air_state = 0u;
			cycles(50);
			sound_req_pair(player, work, sound_pan, third, kept_pointer);
			cycles(10);
			anim::advance(player, work, anim_record);
			return;
		}
	}
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(10);
		anim::advance(player, work, anim_record);
		return;
	}
	cycles(16);
}

/* The Shoryuken's end: back to neutral. 'frame_word' animation frame slot the neutral pick leaves (the original's
   D1). 'loader_facing' facing the animation loader leaves (the original's D2). */
void cpu_shoryuken_end(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, uint32_t &p_player)
{
	cycles(10);
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);    /* (the original has a copy of it here) */
}

/* The CPU's Ryu's air Tatsumaki by its substate (the table at 0x0A9AAA): its start, the spin and the
   recovery. 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1). */
void ryu_cpu_air_tatsumaki(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_air_tatsumaki_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ryu::AIR_TATSUMAKI_START:
		frame_word = ryu::cpu_tatsumaki_start(loader_facing, third, anim_record, kept_pointer, p_player);
		return;
	case ryu::AIR_TATSUMAKI_SPIN:
		ryu(p_player).air_tatsumaki_spin(p_player->ryu.cpu_tatsumaki_descending, p_player->ryu.cpu_tatsumaki_frames, frame_word, loader_facing, third, anim_record, kept_pointer);
		return;
	case ryu::AIR_TATSUMAKI_RECOVER:
		ryu::cpu_tatsumaki_recover(frame_word, loader_facing, third, overlap_flag, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_air_tatsumaki_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Ryu's Tatsumaki by its substate (the table at 0x0A9BDE): its start, the rise, the spin and
   the landing. 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1).
   'loader_facing' facing the animation loader leaves (the original's D2). 'third' sound request's third word (the
   original's D3). 'anim_loader' animation loader's address (the original's A4). */
void ryu_cpu_tatsumaki(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ryu_cpu_tatsumaki_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ryu::TATSUMAKI_START:
		player_methods(p_player).ryu_cpu_tatsumaki_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ryu::TATSUMAKI_RISE:
		player_methods(p_player).cpu_tatsumaki_rise(2u, frame_word, loader_facing, anim_loader, anim_record);
		return;
	case ryu::TATSUMAKI_SPIN:
		player_methods(p_player).ryu_cpu_tatsumaki_spin(frame_word, loader_facing, third, anim_loader, anim_record);
		return;
	case ryu::TATSUMAKI_LAND:
		ryu_cpu_tatsumaki_land(frame_word, loader_facing, third, overlap_flag, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(ryu_cpu_tatsumaki_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Tatsumaki's start: steps the substate, adds 6 to the super meter, requests its voice, sets its
   spin count (the strength's half, the high byte of speed_select_timer) and its leap (the strength's
   sideways speed, mirrored when facing left; 0x400 up with 0x60 of gravity) and starts animation 0 of
   group 0x50. 'anim_group' strength handed to the voice, then animation group 0x50 (the original's D1).
   'anim_loader' animation loader's address, kept across the voice (the original's A4). */
void player_methods::ryu_cpu_tatsumaki_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	player->state_variant = 0u;
	cycles(34);
	ryu_tatsumaki_voice(anim_group, anim_loader, loader_facing, kept_third);
	const uint8_t strength = player->action_anim_sel;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((strength >> 1 & 0xFFu) << 8u);
	player->vel_x = stand_action_kick_start_vel_x[(int16_t)(int8_t)strength / 2];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 100 : 98);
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
	anim_group = 0x50u;
	cycles(82);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The Tatsumaki's rise (Ryu's, Ken's and Akuma's computer's: the original's copies of it): moves and
   advances the animation until the speed up turns, then steps the substate and starts the spin's
   animation ('spin_anim_offset' more than the strength's half, of group 0x50; the low byte of D2 and A4
   from it). 'frame_word' animation frame slot, or animation group 0x50 (the original's D1). 'anim_loader'
   animation loader, cleared for the spin's animation (the original's A4). */
void player_methods::cpu_tatsumaki_rise(uint8_t spin_anim_offset, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_loader, uint32_t &anim_record)
{
	cycles(18);
	move_integrate();    /* (the original calls a copy of it here, move_integrate_a9_cf0) */
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y >= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + spin_anim_offset);
	frame_word = 0x50u;
	cycles(54);
	anim_loader = 0;
	bool negative = false;
	set_animation(player, anim_index, frame_word, loader_facing, anim_record, anim_loader, negative);
}

/* The Tatsumaki's spin: at each frame whose sign is set requests the spin's sound and counts the spins
   down, and with none left steps the substate and starts the landing's animation (1 of group 0x50);
   else moves sideways and advances the animation. 'frame_word' spin sound's word, animation group 0x50, or the frame
   slot (the original's D1). 'loader_facing' sound pan, then the facing the animation loader leaves (the original's
   D2). 'anim_loader' animation loader's address, kept across the sound (the original's A4). */
void player_methods::ryu_cpu_tatsumaki_spin(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader, uint32_t &anim_record)
{
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)player->anim_frame < 0)
	{
		frame_word = 0x1040048u;
		cycles(30);
		sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
		const uint8_t spins = (uint8_t)(player->speed_select_timer >> 8u) - 1u;
		player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins & 0xFFu) << 8u);
		cycles((int8_t)spins >= 0 ? 26 : 24);
		if ((int8_t)spins < 0)
		{
			player->substate += 2u;
			uint32_t anim_index = 1u;
			frame_word = 0x50u;
			cycles(34);
			bool negative = false;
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

/* The Tatsumaki's landing: moves, and until on the floor advances the animation; landed, sets a random
   throw lockout and goes back to neutral (D2 0). 'work' floor gap, then the random taps, then the frame slot (the
   original's D1). 'loader_facing' facing the animation loader leaves, cleared for the neutral pick (the original's
   D2). */
void ryu_cpu_tatsumaki_land(uint32_t &work, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	cycles(18);
	player_methods(p_player).move_integrate();    /* (the original calls a copy of it here, move_integrate_a9_cf0) */
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	{ uint32_t scratch = 0; floor_clamp(p_player, ignored, work, zero); }
	cycles((!zero) ? 10 : 8);
	if (zero)
	{
		cycles(10);
		anim::advance(p_player, work, anim_record);
		return;
	}
	p_player->air_state = 0u;
	cycles(34);
	const uint32_t random = rng(work, zero);
	p_player->throw_lockout = throw_lockout_frames[random & 0xFu];
	cycles(52);
	loader_facing = 0u;
	cpu_neutral_pick(work, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);    /* (the original has a copy of it here) */
}

/* A Tatsumaki's voice (the original's three copies of it, Ryu's, Ken's and Akuma's): sound 'sound_p1'
   ('sound_p2' for player 2), panned by the facing, between a save and a restore of the sound registers
   (D3 left as the restore leaves it). 'kept_pan' kept across the request (the original's D2). 'kept_third' kept
   across the request (the original's D3). */
static void tatsumaki_voice(ram_ptr<struct player> player, uint16_t sound_p1, uint16_t sound_p2, uint32_t strength, uint32_t kept_pointer, uint32_t &kept_pan, uint32_t &kept_third)
{
	cycles(18);
	sound_req_save(strength, kept_pan, kept_third, 0u, kept_pointer);
	uint16_t sound_id = sound_p1;
	cycles((player->index == PLAYER_1) ? 30 : 28);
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
	sound_req_post(sound_id, sound_pan, 0x180004Cu, kept_pointer);
	cycles(10);
	kept_third = 0x180004Cu;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	sound_request_restore(ignored, kept_pan, kept_third, ignored_2, ignored_3);
}

/* Ryu's Tatsumaki's voice: sound 0x62 (0x138 for player 2). */
void player_methods::ryu_tatsumaki_voice(uint32_t strength, uint32_t kept_pointer, uint32_t &kept_pan, uint32_t &kept_third)
{
	tatsumaki_voice(player, 0x62u, 0x138u, strength, kept_pointer, kept_pan, kept_third);
}

/* A copy of move_integrate (the same C, at its own addresses): reached from Ryu's code. */
void player_methods::move_integrate_a9_cf0(void)
{
	move_integrate();
}

/* The CPU's Honda's jumping attack's start (char_dispatch_d_action's row 1): its step from the strength
   (its sound variant requested), 3 more while moving sideways; for a kick with the air special pending,
   step 6 (3 for a light kick) unless heavy; the jump's drift, and its animation of group 0x48 (0x4A for
   a kick). 'anim_group' animation group 0x48 (0x4A for a kick) in its low word (the original's D1). 'third' sound
   request's third word (the original's D3). */
void player_methods::honda_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint8_t step = player->action_anim_sel >> 1;
	player->action_step = step;
	cycles(50);
	sound_req_variant(step, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x48u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_word(anim_group, 0x4Au);
		cycles(8);
	}
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		player->action_step += 3u;
		cycles((player->cpu_air_special_pending == 0u) ? 38 : 36);
		if (player->cpu_air_special_pending != 0u)
		{
			cycles((player->action_phase == ATTACK_PUNCH) ? 22 : 20);
			if (player->action_phase != ATTACK_PUNCH)
			{
				cycles((player->action_anim_sel == STRENGTH_HEAVY) ? 26 : 24);
				if (player->action_anim_sel != STRENGTH_HEAVY)
				{
					player->action_step = 6u;
					cycles((player->action_anim_sel != STRENGTH_LIGHT) ? 38 : 36);
					if (player->action_anim_sel == STRENGTH_LIGHT)
					{
						player->action_step = 3u;
						cycles(16);
					}
				}
			}
		}
	}
	cycles(18);
	honda_cpu_jump_drift();
	uint32_t anim_index = player->action_step;
	cycles(30);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	p_negative = false;
	cycles(20);
}

/* The CPU's Honda's straight-up jumping heavy punch's drift (no sideways speed, a punch, STRENGTH_HEAVY):
   0x180 forward for a throw try, 0x180 back with the air special pending (both by the facing). */
void player_methods::honda_cpu_jump_drift(void)
{
	cycles((player->vel_x != 0u) ? 22 : 20);
	if (player->vel_x == 0u)
	{
		cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
		if (player->action_phase == ATTACK_PUNCH)
		{
			cycles((player->action_anim_sel != STRENGTH_HEAVY) ? 26 : 24);
			if (player->action_anim_sel != STRENGTH_HEAVY)
			{
				cycles(16);
				return;
			}
			cycles((player->throw_try == 0u) ? 22 : 20);
			if (player->throw_try != 0u)
			{
				player->vel_x = 0x180;
				cycles(26);
				cycles((player->facing != FACING_LEFT) ? 22 : 20);
				if (player->facing != FACING_LEFT)
				{
					cycles(16);
					return;
				}
				player->vel_x = 0u - player->vel_x;
				cycles(16);
				cycles(16);
				return;
			}
			cycles((player->cpu_air_special_pending == 0u) ? 22 : 20);
			if (player->cpu_air_special_pending != 0u)
			{
				player->vel_x = -0x180;
				cycles(16);
				cycles((player->facing != FACING_LEFT) ? 22 : 20);
				if (player->facing == FACING_LEFT)
				{
					player->vel_x = 0u - player->vel_x;
					cycles(16);
				}
				cycles(16);
				return;
			}
		}
	}
	cycles(16);
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from Honda's code. 'frame_word' the
   animation's frame word the state's handlers advance and leave (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'frames_left' the animation's frames left the crouch arm keeps,
   scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low word, scratch elsewhere
   (the original's D4). 'anim_loader' the animation loader entry (the original's A4). */
void honda_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* The CPU's Honda's Sumo Smash (honda::cpu_dispatch's action phase 4) by its substate (the table at
   0x0AA210): its start, the takeoff, the rise, the flight, the landing and the recovery. 'frame_word' animation
   frame slot (low word first the dispatch offset) (the original's D1). 'loader_facing' facing the animation loader
   leaves (the original's D2). 'anim_loader' animation loader's address (the original's A4). */
void honda_cpu_sumo_smash(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, honda_cpu_sumo_smash_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case honda::SUMO_START:
		honda(p_player).cpu_sumo_smash_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case honda::SUMO_TAKEOFF:
		honda(p_player).cpu_sumo_smash_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case honda::SUMO_RISE:
		honda(p_player).sumo_smash_rise(frame_word, anim_record);
		return;
	case honda::SUMO_ANIMATE:
		honda(p_player).sumo_smash_animate(frame_word, anim_record);
		return;
	case honda::SUMO_LAND:
		honda(p_player).sumo_smash_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case honda::SUMO_RECOVER:
		honda::cpu_sumo_smash_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(honda_cpu_sumo_smash_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Advances the animation (the low word of D1 from it); p_zero clear only on its last frame (one frame
   left and the frame's sign set). 'frame_word' low word: the frame word of the record left (the original's D1).
   'anim_record' the animation record gone on to (the original's A0). */
void player_methods::cpu_anim_last_frame_check(uint32_t &frame_word, uint32_t &anim_record, bool &p_zero)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	cycles((player->anim_frames_left != 1u) ? 26 : 24);
	if (player->anim_frames_left != 1u)
	{
		cycles(20);
		p_zero = true;
		return;
	}
	cycles((int16_t)player->anim_frame >= 0 ? 22 : 20);
	p_zero = (int16_t)player->anim_frame >= 0;
	cycles(20);
}

/* Substate 8, a slide: 0x400 sideways slowing by 0x20, mirrored when facing right, and nothing up. */
void cpu_normal_slide_start(ram_ptr<struct player> player)
{
	player->substate = 8u;
	player->vel_x = 0x400;
	player->vel_y = 0;
	player->accel_x = -0x20;
	player->accel_y = 0;
	cycles((player->facing == FACING_LEFT) ? 102 : 100);
	if (player->facing != FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(16);
}

/* The CPU's Blanka's jumping attack's start (char_dispatch_d_action's row 2): its step from the strength
   (its sound variant requested), and its animation (3 more while moving sideways) of group 0x48 (0x4A
   for a kick: the low byte of D1). 'anim_group' animation group 0x48 (0x4A for a kick) in its low byte (the
   original's D1). 'third' sound request's third word (the original's D3). */
void player_methods::blanka_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint8_t step = player->action_anim_sel >> 1;
	player->action_step = step;
	cycles(50);
	sound_req_variant(step, player, anim_group, loader_facing, third, anim_loader);
	set_low_byte(anim_group, 0x48u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase != ATTACK_PUNCH)
	{
		set_low_byte(anim_group, 0x4Au);
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	cycles((player->vel_x == 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		anim_index = (uint16_t)(anim_index + 3u);
		cycles(4);
	}
	cycles(18);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	p_negative = false;
	cycles(20);
}

/* Back to neutral when the animation frame's sign is set, else advances the animation. 'loader_facing' facing the
   animation loader leaves (the original's D2). */
void player_neutral_anim_step(uint32_t &frame_slot, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
		cpu_neutral_pick(frame_slot, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);    /* (the original calls its copy blanka_cpu_neutral_pick) */
	else
	{
		cycles(10);
		anim::advance(p_player, frame_slot, anim_record);
	}
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from Blanka's code. 'frame_word' the
   animation's frame word the state's handlers advance and leave (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'frames_left' the animation's frames left the crouch arm keeps,
   scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low word, scratch elsewhere
   (the original's D4). 'anim_loader' the animation loader entry (the original's A4). */
void blanka_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* On even frames, sets draw_offset_x to a random entry of the table 0x0AAFAC (a shiver). Hands back D1 as
   rng leaves it. 'rng_taps' the rng's taps word, handed back as rng leaves it (the original's D1). */
uint32_t blanka_cpu_shiver(uint32_t rng_taps, ram_ptr<struct player> player)
{
	const uint16_t odd = frame_number & 1u;
	cycles((odd != 0u) ? 30 : 28);
	if (odd == 0u)
	{
		cycles(18);
		bool zero = false;
		const uint32_t random = rng(rng_taps, zero);
		player->draw_offset_x = (int8_t)blanka_cpu_shiver_data[random & 7u];
		cycles(38);
	}
	cycles(16);
	return rng_taps;
}

/* The CPU's Blanka's Backstep Rolling (blanka::cpu_dispatch's action phase 4) by its substate (the table
   at 0x0AB14E): its start, the hop, its landing, the roll, its landing and the recovery. 'frame_word' animation
   frame slot (low word first the dispatch offset) (the original's D1). 'loader_facing' facing the animation loader
   leaves (the original's D2). 'third' sound request's third word, scratch elsewhere (the original's D3). */
void blanka_cpu_backstep_rolling(uint16_t action_phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, blanka_cpu_backstep_rolling_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case blanka::BACKSTEP_START:
		anim_loader = blanka(p_player).cpu_backstep_rolling_start(frame_word, loader_facing, anim_record);
		return;
	case blanka::BACKSTEP_HOP:
		blanka(p_player).backstep_rolling_hop(frame_word, anim_record);
		return;
	case blanka::BACKSTEP_HOP_LAND:
		blanka(p_player).backstep_rolling_hop_land(frame_word, anim_record);
		return;
	case blanka::BACKSTEP_ROLL:
		blanka(p_player).cpu_backstep_rolling_takeoff(frame_word, anim_record);
		return;
	case blanka::BACKSTEP_ROLL_LAND:
		blanka::cpu_backstep_rolling_land(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case blanka::BACKSTEP_RECOVER:
		blanka_cpu_roll_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(blanka_cpu_backstep_rolling_table_ADDRESS + (int16_t)frame_word);
	}
}

/* When the stand request's pose reports done (zero set), clears the AI's attack and projectile requests
   and goes to the CPU's neutral stand. 'third' sound request's third word, scratch elsewhere (the original's D3). */
void blanka_cpu_roll_recover(uint32_t &push_flags, uint32_t &push_amount, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	bool zero = false;
	blanka(p_player).cpu_roll_land_pose(push_flags, push_amount, third, anim_record, anim_loader, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(16);
		return;
	}
	cycles(10);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(push_flags, push_amount, third, overlap_flag, anim_record, anim_loader, p_player);
}

/* Turns the player round when its facing differs from the latched one. */
void player_methods::cpu_facing_latch_sync(void)
{
	cycles((player->facing == player->facing_latch) ? 34 : 32);
	if (player->facing != player->facing_latch)
	{
		player->facing ^= 1u;
		cycles(20);
	}
	cycles(16);
}

/* Clears the action step and requests sound variant 0. 'anim_loader' animation loader, kept across the voice (the
   original's A4). 'frame_word' frame word kept across the voice (the original's D1). 'loader_facing' facing kept
   across the voice (the original's D2). 'third' voice request's third word (0x120 left) (the original's D3). */
void action_step_zero_sound_0(uint32_t anim_loader, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third)
{
	player->action_step = 0u;
	cycles(34);
	sound_req_variant(0u, player, frame_word, loader_facing, third, anim_loader);
}

/* Guile's computer's jumping normal's step: 'moving' while moving sideways, 'still' for a jump straight
   up, with the strength's sound variant (the original's six copies of it, one per strength of the punch
   and the kick). 'anim_loader' animation loader, kept across the voice (the original's A4). 'dispatch_word' dispatch
   word kept across the voice (the original's D1). 'loader_facing' facing kept across the voice (the original's D2).
   'third' voice request's third word (0x120 left) (the original's D3). */
static void guile_cpu_jump_step(ram_ptr<struct player> player, uint8_t moving, uint8_t still, uint8_t sound_variant, uint32_t anim_loader, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third)
{
	player->action_step = moving;
	cycles((player->vel_x != 0u) ? 38 : 36);
	if (player->vel_x == 0u)
	{
		player->action_step = still;
		cycles(16);
	}
	cycles(18);
	sound_req_variant(sound_variant, player, dispatch_word, loader_facing, third, anim_loader);
}

/* Guile's computer's jumping punch or kick (the original's two copies of it) by its strength (the
   tables at 0x0ABE3C and 0x0ABEA8): its step (steps 0-2 moving and 3-5 straight up for the punches,
   2, 3, 5 moving and 0, 1, 4 straight up for the kicks), and its animation of group 0x48 (0x4A for a
   kick), A4 0 for it. 'anim_group' animation group 0x48 (0x4A for a kick) in its low word (the original's D1).
   'third' voice request's third word (the original's D3). 'anim_loader' animation loader, cleared for the animation
   (the original's A4). */
static void guile_cpu_jump_normal(bool kick, ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	static const uint8_t moving_steps[2][3] = { { 0u, 1u, 2u }, { 2u, 3u, 5u } };
	static const uint8_t still_steps[2][3] = { { 3u, 4u, 5u }, { 0u, 1u, 4u } };

	const uint8_t strength = player->action_anim_sel;
	const uint16_t *table = kick ? cpu_action_setup_phase_a_kick_table : cpu_action_setup_phase_a_punch_table;
	uint32_t dispatch_word = (anim_group & ~0xFFFFu) | table[strength / 2u];
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
	case STRENGTH_MEDIUM:
	case STRENGTH_HEAVY:
		guile_cpu_jump_step(player, moving_steps[kick][strength / 2u], still_steps[kick][strength / 2u], strength / 2u, anim_loader, dispatch_word, loader_facing, third);
		break;
	default:
		invalid_jump((kick ? cpu_action_setup_phase_a_kick_table_ADDRESS : cpu_action_setup_phase_a_punch_table_ADDRESS) + (int16_t)dispatch_word);
	}
	uint32_t anim_index = player->action_step;
	set_low_word(dispatch_word, kick ? 0x4Au : 0x48u);
	cycles(30);
	anim_group = dispatch_word;
	anim_loader = 0u;
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The CPU's Guile's jumping attack's start (char_dispatch_d_action's row 3): the air throw's try
   (guile_cpu_air_throw_try; negative set when it throws), else the jumping punch or kick by the action
   phase (the table at 0x0ABE20); the low word of D4 from the try. 'anim_group' dispatch word, then animation group
   0x48 or 0x4A (the original's D1). 'third' sound request's third word (the original's D3). 'throw_reach' throw's
   reach word, its low word from the try (the original's D4). 'anim_loader' animation loader's address (the
   original's A4). */
void guile_cpu_jump_attack_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	uint32_t try_reach = throw_reach;

	cycles(18);
	guile_cpu_air_throw_try(player, anim_group, loader_facing, third, try_reach, anim_record, anim_loader, p_negative);
	cycles(p_negative ? 10 : 8);
	if (!p_negative)
	{
		const uint16_t action_phase = player->action_phase;
		set_low_word(anim_group, guile_cpu_jump_attack_start_table[action_phase / 2u]);
		cycles(52);
		switch (action_phase)
		{
		case ATTACK_PUNCH:
			guile_cpu_jump_normal(false, player, anim_group, loader_facing, third, anim_record, anim_loader);
			break;
		case ATTACK_KICK:
			guile_cpu_jump_normal(true, player, anim_group, loader_facing, third, anim_record, anim_loader);
			break;
		default:
			invalid_jump(guile_cpu_jump_attack_start_table_ADDRESS + (int16_t)anim_group);
		}
		p_negative = false;
		cycles(4);
	}
	cycles(16);
	set_low_word(throw_reach, try_reach);
}

/* Guile's computer's air throw's try (the original's two copies of it, the punch's and the kick's):
   with a strength above light tries throw 'throw_index' (throw_attempt_air_ok), and when it takes, sets
   the throw's step and the special's normal attack state, negative set. The low word of D4 from it. 'sound_id' throw
   box, then the throw sound's word the attempt leaves (the original's D1). 'sound_pan' throw sound's pan (the
   original's D2). 'third' throw sound's third word (the original's D3). 'throw_reach' throw's reach word (the
   original's D4). 'anim_record' animation record kept across the attempt (the original's A0). 'anim_loader'
   animation loader kept across the throw sound (the original's A4). */
static void guile_cpu_air_throw(ram_ptr<struct player> player, uint32_t throw_index, uint8_t step, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	p_negative = (player->action_anim_sel & 0x80u) != 0u;
	cycles((player->action_anim_sel == STRENGTH_LIGHT) ? 22 : 20);
	if (player->action_anim_sel != STRENGTH_LIGHT)
	{
		cycles(22);
		bool zero = false;
		sound_id = player_methods(player).throw_attempt_air_ok(throw_index, sound_pan, third, throw_reach, anim_record, anim_loader, zero, p_negative);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->action_step = step;
			player->cpu_special_active = 1u;
			player->state = PLAYER_NORMAL_ATTACK;
			p_negative = true;
			cycles(52);
		}
	}
	cycles(16);
}

/* Guile's computer's air throw's try: with a throw try asked for (throw_try) and the ground not near
   (cpu_air_height_check), the punch's or the kick's by the action phase (the table at 0x0ABF18); negative
   set when it throws. 'sound_id' dispatch word, then the throw sound's word the attempt leaves (the original's D1).
   'sound_pan' throw sound's pan (the original's D2). 'third' throw sound's third word (the original's D3).
   'throw_reach' throw's reach word (the original's D4). 'anim_record' animation record kept across the attempt (the
   original's A0). 'anim_loader' animation loader kept across the throw sound (the original's A4). */
void guile_cpu_air_throw_try(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	p_negative = (player->throw_try & 0x80u) != 0u;
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		cycles(18);
		bool zero = false;
		player_methods(player).cpu_air_height_check(zero, p_negative);
		cycles((!zero) ? 10 : 8);
		if (!zero)
		{
			const uint16_t action_phase = player->action_phase;
			set_low_word(sound_id, guile_cpu_air_throw_try_table[action_phase / 2u]);
			cycles(44);
			switch (action_phase)
			{
			case ATTACK_PUNCH:
				guile_cpu_air_throw(player, 2u, 0u, sound_id, sound_pan, third, throw_reach, anim_record, anim_loader, p_negative);
				return;
			case ATTACK_KICK:
				guile_cpu_air_throw(player, 3u, 1u, sound_id, sound_pan, third, throw_reach, anim_record, anim_loader, p_negative);
				return;
			default:
				invalid_jump(guile_cpu_air_throw_try_table_ADDRESS + (int16_t)sound_id);
			}
		}
	}
	cycles(16);
}

/* Says (zero set) whether the player is within reach of the ground: its height over the 0x28 floor line
   under 0x30 when falling, under 0x20 when rising; negative clear. */
void player_methods::cpu_air_height_check(bool &p_zero, bool &p_negative)
{
	const uint16_t height = (uint16_t)(player->pos_y - 0x28u);
	cycles((int16_t)player->vel_y < 0 ? 42 : 40);
	if ((int16_t)player->vel_y < 0)
	{
		cycles((height < 0x30u) ? 18 : 16);
		p_negative = false;
		p_zero = height < 0x30u;
		cycles(20);
		return;
	}
	cycles((height < 0x20u) ? 18 : 16);
	if (height < 0x20u)
	{
		p_negative = false;
		p_zero = true;
		cycles(20);
		return;
	}
	cycles(10);
	p_negative = false;
	p_zero = false;
	cycles(20);
}

/* The CPU's Guile's Double Somersault Kick (guile::cpu_dispatch's action phase 4) by its substate (the
   table at 0x0AC150): its start, the freeze, the rise, the landing, the second takeoff, its landing and
   the end. 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1). 'throw_reach'
   throw checks' reach word (the original's D4). 'anim_loader' animation loader's address (the original's A4). */
void guile_cpu_double_somersault(uint16_t move, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, guile_cpu_double_somersault_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case guile::SOMERSAULT_START:
		guile(p_player).somersault_start(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case guile::SOMERSAULT_FREEZE:
		guile(p_player).somersault_freeze(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case guile::SOMERSAULT_RISE:
		guile(p_player).cpu_somersault_rise(frame_word, anim_record);
		return;
	case guile::SOMERSAULT_LAND:
		guile(p_player).somersault_land(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case guile::SOMERSAULT_TAKEOFF:
		guile(p_player).somersault_takeoff(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case guile::SOMERSAULT_LAND_AGAIN:
		guile(p_player).cpu_somersault_land_again(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case guile::SOMERSAULT_END:
		anim::high_byte_advance_or_cpu_pick(frame_word, sound_pan, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(guile_cpu_double_somersault_table_ADDRESS + (int16_t)frame_word);
	}
}

namespace
{
/* the CPU's Ken's special moves (action_phase, while cpu_move_mode is set) */
enum : uint8_t { KEN_CPU_HADOUKEN = 0, KEN_CPU_TATSUMAKI = 2, KEN_CPU_SHORYUKEN = 4, KEN_CPU_AIR_TATSUMAKI = 6, KEN_CPU_CRAZY_KICK = 8, KEN_CPU_SHORYUREPPA = 0xA };
/* the CPU's Ken's Crazy Kick's substates (ken_cpu_crazy_kick) */
enum : uint8_t { KEN_CPU_CRAZY_START = 0, KEN_CPU_CRAZY_KICK_RUN = 2, KEN_CPU_CRAZY_HELD_END = 4 };
}

/* The CPU's Ken's attacks: with cpu_move_mode clear a normal by the action mode (standing, crouching or
   jumping, the table at 0x0AC442), else a special move by the action phase (the table at 0x0ACB24). 'frame_word' the
   action's dispatch word, then the frame word its handler leaves (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'frames_left' the animation's frames left the crouch arm keeps,
   scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low word, scratch elsewhere
   (the original's D4). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation loader
   entry (the original's A4). */
void ken_cpu_attack(uint16_t char_x4, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, ken_cpu_attack_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_JUMP:
			ken::cpu_jump_throw(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		case ACTION_STAND:
			ken_cpu_stand(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		case ACTION_CROUCH:
			ken_cpu_crouch(action_mode, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		default:
			invalid_jump(ken_cpu_attack_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, ken_cpu_attack_table_2[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case KEN_CPU_SHORYUREPPA:
		ken::cpu_shoryureppa(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case KEN_CPU_CRAZY_KICK:
		ken_cpu_crazy_kick(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case KEN_CPU_HADOUKEN:
		ken_cpu_hadouken(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case KEN_CPU_SHORYUKEN:
		ken_cpu_shoryuken(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case KEN_CPU_AIR_TATSUMAKI:
		ken_cpu_air_tatsumaki(special, frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case KEN_CPU_TATSUMAKI:
		ken_cpu_tatsumaki(special, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(ken_cpu_attack_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* A throw's hit (the CPU's Ken's): substate 8, the throw's sound 0x13E0068 (pan 0x80) on the player, and
   hit reaction 0xB applied from the side opposite its facing. 'work' throw sound's word, then the facing handed to
   the hit (the original's D1). 'hit_class' sound pan, then the hit class handed to the hit (the original's D2).
   'third' sound request's third word (0x80 in its low word) (the original's D3). */
uint32_t player_methods::ken_throw_hit(uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &threshold_table, uint32_t &effect_object)
{
	player->substate = 8u;
	uint32_t work = 0x13E0068u;
	set_low_word(third, 0x80u);
	cycles(54);
	sound_req_object_panned(address_of(player), work, hit_class, third, effect_object);
	work = ((work & ~0xFFu) | player->facing) ^ 1u;
	hit_class = 0xBu;
	cycles(38);
	hit_apply(0u, work, hit_class, damage, threshold_table, effect_object);
	return work;
}

/* The CPU's Ken's standing normal by its action phase (the table at 0x0AC5B0): a punch or a kick. 'frame_word'
   animation frame slot (low word first the dispatch offset) (the original's D1). */
void ken_cpu_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &sound_third, uint32_t &hit_offset_x, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, ken_cpu_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		ken::cpu_punch(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		ken::cpu_kick(action_phase, frame_word, loader_facing, sound_third, hit_offset_x, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A light normal's start: steps the substate, picks the step 0 (or 1 at 0x19 or more from the opponent),
   starts it in animation group 0x40 and requests sound variant 0. 'anim_group' animation group 0x40 in its low word
   (the original's D1). 'third' sound request's third word (the original's D3). */
uint32_t cpu_light_punch_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	player->action_step = 0u;
	cycles((player->x_gap < 0x19u) ? 58 : 56);
	if (player->x_gap >= 0x19u)
	{
		player->action_step = 1u;
		cycles(16);
	}
	set_low_word(anim_group, 0x40u);
	uint32_t step = player->action_step;
	cycles(38);
	bool negative = false;
	set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(0u, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The CPU's Ken's normals' animation (0x0AC600): cpu_normal_animate, chaining into
   ken_cpu_attack. 'frame_word' animation frame slot the advance leaves (the original's D1).
   'loader_facing' facing the animation loader leaves (the original's D2). 'third' sound request's third word,
   scratch elsewhere (the original's D3). 'throw_reach' throw checks' reach word, scratch elsewhere (the original's
   D4). 'anim_record' animation record (the original's A0). 'anim_loader' animation loader's address (the original's
   A4). */
void ken_cpu_normal_animate(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_normal_animate(ken_cpu_attack, frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
}

/* The CPU's Ken's crouching normal by its substate (the table at 0x0AC9DE): its start, then the
   animation (ken_cpu_normal_animate). 'frame_word' animation frame slot (low word first the dispatch offset)
   (the original's D1). 'frames_left' animation's frames left the crouch keeps (the original's D3). 'throw_reach'
   throw checks' reach word (the original's D4). 'anim_record' animation record (the original's A0). */
void ken_cpu_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_crouch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_CROUCH_ANIMATE:
		ken_cpu_normal_animate(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case CPU_CROUCH_START:
		ken(p_player).cpu_crouch_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	default:
		invalid_jump(ken_cpu_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Ken's jumping attack's start (char_dispatch_d_action's row 4): the air throw's try
   (negative set when it throws), else its step from the strength (one more while moving sideways), in
   animation group 0x48 (0x4A for a kick), with its voice requested twice (the original's own repeat). A
   kick with the air special pending turns into the air Tatsumaki: the normal attack state's special,
   negative set. The low word of D4 from the throw's try. 'anim_group' animation group 0x48 (0x4A for a kick) in its
   low word (the original's D1). 'third' voice request's third word (the original's D3). 'throw_reach' throw's reach
   word, its low word from the try (the original's D4). */
void player_methods::ken_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	uint32_t try_reach = throw_reach;

	/* the attack's animation and its voice, twice */
	auto animate = [&]() {
		uint32_t step = player->action_step;
		cycles(30);
		set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		cycles(38);
		sound_req_variant(player->action_anim_sel >> 1, player, anim_group, loader_facing, third, anim_loader);
		cycles(42);
		sound_req_variant(player->action_anim_sel >> 1, player, anim_group, loader_facing, third, anim_loader);
		p_negative = false;
		cycles(4);
		cycles(16);
		set_low_word(throw_reach, try_reach);
	};

	player->action_mode = ACTION_JUMP;
	cycles(34);
	ken_cpu_air_throw_try(player, anim_group, loader_facing, third, try_reach, anim_record, anim_loader, p_negative);
	cycles(p_negative ? 10 : 8);
	if (p_negative)
	{
		cycles(16);
		set_low_word(throw_reach, try_reach);
		return;
	}
	player->action_step = player->action_anim_sel;
	cycles((player->vel_x == 0u) ? 42 : 40);
	if (player->vel_x != 0u)
	{
		player->action_step++;
		cycles(16);
	}
	set_low_word(anim_group, 0x48u);
	cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase == ATTACK_PUNCH)
	{
		animate();
		return;
	}
	cycles((player->cpu_air_special_pending != 0u) ? 22 : 24);
	if (player->cpu_air_special_pending == 0u)
	{
		set_low_word(anim_group, 0x4Au);
		cycles(8);
		animate();
		return;
	}
	player->cpu_air_special_pending = 0u;
	player->cpu_special_active = 1u;
	player->state = PLAYER_NORMAL_ATTACK;
	player->cpu_move_mode = 1u;
	player->action_phase = KEN_CPU_AIR_TATSUMAKI;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(132);
	set_low_word(throw_reach, try_reach);
	p_negative = true;
}

/* The CPU's Ken's air throw's try: with a throw try asked for, a heavy kick and the ground not near,
   tries throw 2, and when it takes sets the normal attack state, negative set. The low word of D4 from
   it. 'sound_id' animation group, then the throw sound's word the attempt leaves (the original's D1). 'sound_pan'
   throw sound's pan (the original's D2). 'third' throw sound's third word (the original's D3). 'throw_reach' throw's
   reach word (the original's D4). 'anim_record' animation record kept across the attempt (the original's A0).
   'anim_loader' animation loader kept across the throw sound (the original's A4). */
void ken_cpu_air_throw_try(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try != 0u)
	{
		cycles((player->action_phase == ATTACK_PUNCH) ? 22 : 20);
		if (player->action_phase != ATTACK_PUNCH)
		{
			cycles((player->action_anim_sel != STRENGTH_HEAVY) ? 26 : 24);
			if (player->action_anim_sel == STRENGTH_HEAVY)
			{
				cycles(18);
				bool zero = player_ground_proximity_test_30(player);    /* (the original has a copy of it here) */
				cycles(zero ? 10 : 8);
				if (!zero)
				{
					uint32_t throw_index = 2u;
					cycles(26);
					sound_id = player_methods(player).throw_attempt_air_ok(throw_index, sound_pan, third, throw_reach, anim_record, anim_loader, zero, p_negative);
					cycles(zero ? 10 : 12);
					if (zero)
					{
						p_negative = false;
						cycles(24);
					}
					else
					{
						player->state = PLAYER_NORMAL_ATTACK;
						p_negative = true;
						cycles(40);
					}
					return;
				}
			}
		}
	}
	p_negative = false;
	cycles(24);
}

/* The CPU player's way back to neutral: crouching when its animation's record says so (its stance),
   standing otherwise; the AI's attack and projectile requests cleared. 'frame_word' animation frame slot the
   neutral pose leaves (the original's D1). 'loader_facing' facing the animation loader leaves (the original's D2).
   'anim_record' the animation's record, then as the neutral pose leaves it (the original's A0). */
void cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	anim_record = p_player->anim_ptr;
	const uint8_t stance = ANIM_RECORD(anim_record)->stance;
	cycles((stance != 0u) ? 38 : 36);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	if (stance != 0u)
		cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	else
		cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* The CPU's Ken's Crazy Kick by its substate (the table at 0x0ACD34): its start, the kick and the held
   kick's end. 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1). */
void ken_cpu_crazy_kick(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_crazy_kick_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case KEN_CPU_CRAZY_START:
		anim_loader = player_methods(p_player).ken_cpu_crazy_kick_start(frame_word, loader_facing, push_scratch, anim_record);
		return;
	case KEN_CPU_CRAZY_KICK_RUN:
		ken::cpu_crazy_kick_run(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case KEN_CPU_CRAZY_HELD_END:
		ken::cpu_crazy_kick_held_end(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_crazy_kick_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Crazy Kick's start: steps the substate, adds 6 to the super meter, clears the kick's hold, turns
   the body offset on (at 0), starts its animation of group 0x56 by the strength and requests sound
   variant 2. 'anim_group' animation group 0x56 in its low word (the original's D1). 'third' sound request's third
   word (the original's D3). */
uint32_t player_methods::ken_cpu_crazy_kick_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	player->ken.cpu_crazy_kick_held = 0u;
	player->body_offset_on = 1u;
	player->body_offset_x = 0u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	set_low_word(anim_group, 0x56u);
	cycles(94);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* The CPU's Ken's Hadouken by its substate (the table at 0x0ACE14): its start (Ryu's, of which the
   original has a copy here), the fireball and the recovery (Ryu's too). 'frame_word' animation frame slot (low word
   first the dispatch offset) (the original's D1). 'anim_loader' animation loader's address (the original's A4). */
void ken_cpu_hadouken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ken::HADOUKEN_START:
		player_methods(p_player).cpu_hadouken_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case ken::HADOUKEN_FIREBALL:
		ken(p_player).cpu_hadouken_fireball(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ken::HADOUKEN_RECOVER:
		cpu_hadouken_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Ken's Shoryuken by its substate (the table at 0x0ACED4): its start, the lift off, the rise,
   the fall, the landing and the end (Ryu's, of which the original has a copy here). 'frame_word' animation frame
   slot (low word first the dispatch offset) (the original's D1). 'loader_facing' facing the animation loader leaves
   (the original's D2). 'third' sound request's third word (the original's D3). */
void ken_cpu_shoryuken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_shoryuken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ken::SHORYUKEN_START:
		ken_cpu_shoryuken_start(frame_word, loader_facing, third, anim_record, anim_loader, p_player);
		return;
	case ken::SHORYUKEN_LIFT_OFF:
		ken(p_player).cpu_shoryuken_takeoff(frame_word, anim_record, anim_loader);
		return;
	case ken::SHORYUKEN_RISE:
		player_methods(p_player).ken_cpu_shoryuken_rise(frame_word, anim_record, anim_loader);
		return;
	case ken::SHORYUKEN_FALL:
		player_methods(p_player).ken_cpu_shoryuken_fall(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ken::SHORYUKEN_LANDED:
		ken(p_player).cpu_shoryuken_landed(frame_word, anim_record, anim_loader);
		return;
	case ken::SHORYUKEN_END:
		cpu_shoryuken_end(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(ken_cpu_shoryuken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Ken's Shoryuken's start: steps the substate, adds 8 to the super meter, requests its voice (0x65,
   0x13B for player 2, panned by the facing; D3 as the request's restore leaves it), sets the motion by
   the strength and starts its animation of group 0x4E; the heavy one may also start the opponent's block
   (opponent_block_check). 'anim_group' animation group 0x4E (the original's D1). 'loader_facing' voice's pan kept
   across the request, then the facing the loader leaves (the original's D2). 'third' sound request's third word the
   restore leaves (the original's D3). 'anim_record' animation record (the original's A0). 'anim_loader' animation
   loader's address, kept across the voice (the original's A4). */
void ken_cpu_shoryuken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	player->substate += 2u;
	cycles(38);
	player_methods(player).super_meter_add(8u);
	cycles(18);
	sound_req_save(anim_group, loader_facing, third, 0u, anim_loader);
	uint16_t sound_id = 0x65u;
	cycles((player->index == PLAYER_1) ? 30 : 28);
	if (player->index != PLAYER_1)
	{
		sound_id = 0x13Bu;
		cycles(8);
	}
	uint32_t sound_pan = 0x62010u;
	cycles((player->facing == FACING_LEFT) ? 34 : 32);
	if (player->facing != FACING_LEFT)
	{
		sound_pan = 0x50010u;
		cycles(12);
	}
	third = 0x1800054u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, anim_loader);
	cycles(18);
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	sound_request_restore(ignored, loader_facing, third, ignored_2, ignored_3);
	const uint16_t offset = (uint16_t)((uint32_t)player->action_anim_sel << 2);
	player->vel_x = ken_cpu_shoryuken_start_data[offset / 2u];
	player->accel_x = ken_stand_action_phase_4_start_accel_x[offset / 2u];
	player->vel_y = ken_stand_action_phase_4_start_vel_y[offset / 2u];
	player->accel_y = ken_stand_action_phase_4_start_accel_y[offset / 2u];
	uint32_t anim_index = (uint32_t)((offset & ~0xFFu) | player->action_anim_sel) >> 1;
	anim_group = 0x4Eu;
	cycles(164);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles((player->action_anim_sel != STRENGTH_HEAVY) ? 26 : 24);
	if (player->action_anim_sel != STRENGTH_HEAVY)
	{
		cycles(16);
		return;
	}
	cycles(10);
	opponent_block_check(anim_group, loader_facing, third, anim_loader, anim_record, p_player);
}

/* Ken's Shoryuken's rise: moves (mirrored when facing left) while the sideways speed has not turned,
   then stops sideways and steps the substate; advances the animation (the low word of D1 from it); the
   heavy one leaves its trail (spawn_player_trail_50). 'anim_loader' animation loader's address, kept across the
   trail (the original's A4). */
void player_methods::ken_cpu_shoryuken_rise(uint32_t &frame_slot, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles((int16_t)player->vel_x < 0 ? 22 : 20);
	if ((int16_t)player->vel_x < 0)
	{
		player->vel_x = 0;
		player->accel_x = 0;
		player->substate += 2u;
		cycles(66);
		anim::advance(player, frame_slot, anim_record);
		cycles(10);
	}
	else
	{
		cycles((player->facing == FACING_LEFT) ? 22 : 20);
		if (player->facing == FACING_LEFT)
		{
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(50);
			move_integrate();    /* (the original calls a copy of it here, move_integrate_ad28_c) */
			player->vel_x = 0u - player->vel_x;
			player->accel_x = 0u - player->accel_x;
			cycles(32);
		}
		else
		{
			cycles(18);
			move_integrate();
			cycles(10);
		}
		cycles(18);
		anim::advance(player, frame_slot, anim_record);
		cycles(10);
	}
	cycles((player->action_anim_sel != STRENGTH_HEAVY) ? 26 : 24);
	if (player->action_anim_sel != STRENGTH_HEAVY)
		cycles(16);
	else
	{
		cycles(12);
		spawn_player_trail_50(player, anim_record, anim_loader);
	}
}

/* Ken's Shoryuken's fall: moves, and falling onto the floor steps the substate, lands with the landing's
   sounds and starts the landing's animation (3 more than the strength's half, of group 0x4E); else
   advances the animation, the heavy one with its trail. 'work' floor gap, then the landing sound's word, group 0x4E
   or the frame slot (the original's D1). 'loader_facing' sound pan, then the facing the animation loader leaves (the
   original's D2). 'anim_record' animation record, then the trail's free slot (the original's A0). 'anim_loader'
   animation loader's address, kept across the sound (the original's A4). */
void player_methods::ken_cpu_shoryuken_fall(uint32_t &work, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	cycles(18);
	move_integrate();    /* (the original calls a copy of it here, move_integrate_ad28_c) */
	cycles((int16_t)player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		cycles(18);
		bool zero = false;
		uint32_t ignored = 0;
		{ uint32_t scratch = 0; floor_clamp(player, ignored, work, zero); }
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			player->substate += 2u;
			player->air_state = 0u;
			cycles(50);
			sound_req_pair(player, work, loader_facing, third, anim_loader);
			uint32_t anim_index = (uint8_t)((player->action_anim_sel >> 1) + 3u);
			work = 0x4Eu;
			cycles(46);
			bool negative = false;
			set_animation(player, anim_index, work, loader_facing, anim_record, anim_loader, negative);
			return;
		}
	}
	cycles(18);
	anim::advance(player, work, anim_record);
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

/* The CPU's Ken's air Tatsumaki by its substate (the table at 0x0AD03E): its start, the spin and the
   recovery. 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1).
   'anim_loader' animation loader's address (the original's A4). */
void ken_cpu_air_tatsumaki(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_air_tatsumaki_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ken::AIR_TATSUMAKI_START:
		frame_word = ken::cpu_tatsumaki_start(loader_facing, third, anim_record, anim_loader, p_player);
		return;
	case ken::AIR_TATSUMAKI_SPIN:
		ken(p_player).cpu_tatsumaki_spin(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ken::AIR_TATSUMAKI_RECOVER:
		ken::cpu_tatsumaki_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(ken_cpu_air_tatsumaki_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Ken's Tatsumaki by its substate (the table at 0x0AD176): its start, the rise (Ryu's, of
   which the original has a copy here), the spin and the landing. 'frame_word' animation frame slot (low word first
   the dispatch offset) (the original's D1). 'loader_facing' facing the animation loader leaves (the original's D2).
   'third' sound request's third word (the original's D3). 'anim_loader' animation loader's address (the original's
   A4). */
void ken_cpu_tatsumaki(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, ken_cpu_tatsumaki_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case ken::TATSUMAKI_START:
		player_methods(p_player).ken_cpu_tatsumaki_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ken::TATSUMAKI_RISE:
		player_methods(p_player).cpu_tatsumaki_rise(2u, frame_word, loader_facing, anim_loader, anim_record);
		return;
	case ken::TATSUMAKI_SPIN:
		ken(p_player).tatsumaki_spin(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case ken::TATSUMAKI_LAND:
		ken::cpu_tatsumaki_land(frame_word, loader_facing, third, overlap_flag, anim_loader, anim_record, p_player);
		return;
	default:
		invalid_jump(ken_cpu_tatsumaki_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Ken's Tatsumaki's start: steps the substate, adds 6 to the super meter, requests its voice, sets its
   spin count (by the strength, from the table, the high byte of speed_select_timer) and its leap (the
   strength's sideways speed, mirrored when facing left; 0x400 up with 0x60 of gravity) and starts
   animation 0 of group 0x50. 'anim_group' strength handed to the voice, then animation group 0x50 (the original's
   D1). 'anim_loader' animation loader's address, kept across the voice (the original's A4). */
void player_methods::ken_cpu_tatsumaki_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(38);
	super_meter_add(6u);
	player->state_variant = 0u;
	cycles(34);
	ken_tatsumaki_voice(anim_group, anim_loader, loader_facing, kept_third);
	const uint8_t strength = player->action_anim_sel;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((ken_cpu_tatsumaki_start_data[strength >> 1] & 0xFFu) << 8u);
	player->vel_x = ken_stand_action_kick_start_vel_x[(int16_t)(int8_t)strength / 2];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 114 : 112);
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
	anim_group = 0x50u;
	cycles(82);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* Ken's Tatsumaki's voice: sound 0x67 (0x13D for player 2). */
void player_methods::ken_tatsumaki_voice(uint32_t strength, uint32_t kept_pointer, uint32_t &kept_pan, uint32_t &kept_third)
{
	tatsumaki_voice(player, 0x67u, 0x13Du, strength, kept_pointer, kept_pan, kept_third);
}

/* A copy of move_integrate (the same C, at its own addresses): reached from Ken's code. */
void player_methods::move_integrate_ad28_c(void)
{
	move_integrate();
}

/* The CPU's Chun-Li's air throw's try: a jumping punch (action phase 0) with a throw try asked
   for, a strength above light and the ground not near, tries throw 1, and when it takes sets the normal
   attack state, negative set. The low word of D4 from it. 'sound_id' throw box, then the throw sound's word the
   attempt leaves (the original's D1). 'sound_pan' throw sound's pan (the original's D2). 'third' throw sound's third
   word (the original's D3). 'throw_reach' throw's reach word (the original's D4). 'anim_record' animation record
   kept across the attempt (the original's A0). 'anim_loader' animation loader kept across the throw sound (the
   original's A4). */
void chun_cpu_air_throw_try(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (player->action_phase != ATTACK_PUNCH)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	cycles((player->action_anim_sel == STRENGTH_LIGHT) ? 22 : 20);
	if (player->action_anim_sel == STRENGTH_LIGHT)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	cycles(18);
	bool zero = player_ground_proximity_test_30(player);    /* (the original has a copy of it here) */
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	uint32_t throw_index = 1u;
	cycles(22);
	sound_id = player_methods(player).throw_attempt_air_ok(throw_index, sound_pan, third, throw_reach, anim_record, anim_loader, zero, p_negative);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	player->state = PLAYER_NORMAL_ATTACK;
	p_negative = true;
	cycles(36);
}

/* A jumping normal's animation: 'still' (or 'moving' while moving sideways) of group 'group', and sound
   variant 'sound_variant'. 'anim_group' animation group 'group' in its low word (the original's D1). 'third' voice
   request's third word (the original's D3). */
static uint32_t cpu_jump_normal_animate(ram_ptr<struct player> player, uint16_t group, uint32_t still, uint32_t moving, uint8_t sound_variant, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	set_low_word(anim_group, group);
	uint32_t anim_index = still;
	cycles((player->vel_x == 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		anim_index = moving;
		cycles(4);
	}
	cycles(18);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(sound_variant, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* Chun-Li's computer's jumping light punch (entry 0 of chun::cpu_jump_punch's table at 0x0AD348): animation 0
   (3 moving) of group 0x48, sound variant 0. 'anim_group' animation group 0x48 in its low word (the original's D1).
   'third' voice request's third word (the original's D3). */
uint32_t player_methods::chun_cpu_jump_light_punch(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	return cpu_jump_normal_animate(player, 0x48u, 0u, 3u, 0u, anim_group, loader_facing, third, anim_record);
}

/* Her jumping medium punch (entry 2 of the table): animation 1 (4 moving) of group 0x48, sound variant
   1. 'anim_group' animation group 0x48 in its low word (the original's D1). 'third' voice request's third word (the
   original's D3). */
uint32_t player_methods::chun_cpu_jump_medium_punch(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	return cpu_jump_normal_animate(player, 0x48u, 1u, 4u, 1u, anim_group, loader_facing, third, anim_record);
}

/* Her jumping heavy punch (entry 4 of the table): animation 2 (5 moving) of group 0x48, sound variant
   2. 'anim_group' animation group 0x48 in its low word (the original's D1). 'third' voice request's third word (the
   original's D3). */
uint32_t player_methods::chun_cpu_jump_heavy_punch(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	return cpu_jump_normal_animate(player, 0x48u, 2u, 5u, 2u, anim_group, loader_facing, third, anim_record);
}

/* Her jumping light kick (entry 0 of chun::cpu_jump_kick's table at 0x0AD3A6): animation 0 (5 moving) of group
   0x4A, sound variant 0. 'anim_group' animation group 0x4A in its low word (the original's D1). 'third' voice
   request's third word (the original's D3). */
uint32_t player_methods::chun_cpu_jump_light_kick(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	return cpu_jump_normal_animate(player, 0x4Au, 0u, 5u, 0u, anim_group, loader_facing, third, anim_record);
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from Chun-Li's code. 'frame_word' animation
   frame slot the neutral pick leaves (the original's D1). 'loader_facing' facing the animation loader leaves (the
   original's D2). */
void chun_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* A slide's slowing: the sideways speed less accel_x (stopped at zero once it would turn), and the player
   moved by it the way it faces. */
void player_slide_decelerate(ram_ptr<struct player> player)
{
	const uint16_t speed = player->vel_x;
	cycles((speed == 0u) ? 22 : 20);
	if (speed == 0u)
	{
		cycles(16);
		return;
	}
	uint16_t slowed = speed - player->accel_x;
	cycles((int16_t)slowed < 0 ? 22 : 20);
	if ((int16_t)slowed < 0)
	{
		player->vel_x = 0;
		cycles(32);
		return;
	}
	player->vel_x = slowed;
	cycles((player->facing != FACING_LEFT) ? 34 : 32);
	if (player->facing == FACING_LEFT)
	{
		slowed = (uint16_t)(0u - slowed);
		cycles(4);
	}
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)(int16_t)slowed << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	cycles(52);
	cycles(16);
}

/* The CPU's Chun-Li's Kikoken (chun_cpu_dispatch's action phase 4) by its substate (the table at
   0x0ADDFE): its start, the throw and the recovery. 'frame_word' animation frame slot (low word first the dispatch
   offset) (the original's D1). 'anim_loader' animation loader's address (the original's A4). */
void chun_cpu_kikoken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, chun_cpu_kikoken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case chun::KIKOKEN_START:
		anim_loader = chun(p_player).cpu_kikoken_start(frame_word, loader_facing, anim_record);
		return;
	case chun::KIKOKEN_THROW:
		chun(p_player).cpu_kikoken_throw(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case chun::KIKOKEN_RECOVER:
		chun::cpu_kikoken_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(chun_cpu_kikoken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Chun-Li's air Spinning Bird Kick's landing (from its rise or its spin): on to AIR_BIRD_RECOVER, turns
   her round, requests the landing's sounds, on the ground with every speed and attack flag cleared, and animation 7
   of group 0x60. 'anim_group' landing sound's word, then
   animation group 0x60 in its low word (the original's D1). 'loader_facing' sound pan, then the facing the animation
   loader leaves (the original's D2). 'anim_loader' animation loader's address, kept across the sound (the original's
   A4). */
void player_methods::chun_cpu_air_bird_land(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate = chun::AIR_BIRD_RECOVER;
	player->facing ^= 1u;
	cycles(54);
	sound_req_pair(player, anim_group, loader_facing, third, anim_loader);
	player->air_state = 0u;
	player->attack_flag = 0u;
	player->cpu_attack_flag = 0u;
	player->vel_x = 0;
	player->vel_y = 0;
	player->accel_x = 0;
	player->accel_y = 0;
	set_low_word(anim_group, 0x60u);
	uint32_t anim_index = 7u;
	cycles(134);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The CPU's Zangief's air throw's try: a jumping punch (action phase 0) with a throw try asked for, a
   strength above light and the ground not near, tries throw 6 for a medium punch, 9 for a heavy one, and
   when it takes sets the normal attack state, negative set (the low word of D4 from it). 'sound_id' throw box, then
   the throw sound's word the attempt leaves (the original's D1). 'sound_pan' throw sound's pan (the original's D2).
   'third' throw sound's third word (the original's D3). 'throw_reach' throw's reach word (the original's D4).
   'anim_record' animation record kept across the attempt (the original's A0). 'anim_loader' animation loader kept
   across the throw sound (the original's A4). */
void zangief_cpu_air_throw_try(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (player->action_phase != ATTACK_PUNCH)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	cycles((player->action_anim_sel == STRENGTH_LIGHT) ? 22 : 20);
	if (player->action_anim_sel == STRENGTH_LIGHT)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	cycles(18);
	bool zero = player_ground_proximity_test_30(player);    /* (the original has a copy of it here) */
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	uint32_t throw_index = 6u;
	cycles((player->action_anim_sel != STRENGTH_MEDIUM) ? 26 : 24);
	if (player->action_anim_sel != STRENGTH_MEDIUM)
		throw_index = 9u;
	cycles(22);
	sound_id = player_methods(player).throw_attempt_air_ok(throw_index, sound_pan, third, throw_reach, anim_record, anim_loader, zero, p_negative);
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_negative = false;
		cycles(20);
		return;
	}
	player->state = PLAYER_NORMAL_ATTACK;
	p_negative = true;
	cycles(36);
}

/* The CPU's Zangief's jumping attack's start (char_dispatch_d_action's row 6): the air throw's try
   (negative set when it throws), else the jumping punch or kick by the action phase (the table at
   0x0AE32A); the low word of D4 from the try. 'anim_group' dispatch word, then animation group 0x48 or 0x4A (the
   original's D1). 'third' voice request's third word (the original's D3). 'throw_reach' throw's reach word, its low
   word from the try (the original's D4). */
void zangief_cpu_jump_attack_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	uint32_t try_reach = throw_reach;

	cycles(18);
	zangief_cpu_air_throw_try(player, anim_group, loader_facing, third, try_reach, anim_record, anim_loader, p_negative);
	cycles(p_negative ? 10 : 8);
	if (!p_negative)
	{
		const uint16_t action_phase = player->action_phase;
		set_low_word(anim_group, zangief_cpu_jump_attack_start_table[action_phase / 2u]);
		cycles(52);
		switch (action_phase)
		{
		case ATTACK_PUNCH:
			zangief_cpu_jump_attack_punch(player, anim_group, loader_facing, third, anim_record, anim_loader);
			break;
		case ATTACK_KICK:
			zangief_cpu_jump_attack_kick(player, anim_group, loader_facing, third, anim_record, anim_loader);
			break;
		default:
			invalid_jump(zangief_cpu_jump_attack_start_table_ADDRESS + (int16_t)anim_group);
		}
		p_negative = false;
		cycles(4);
	}
	cycles(16);
	set_low_word(throw_reach, try_reach);
}

/* Zangief's computer's jumping medium punch: animation 1 moving, else 2 with the air special pending or
   8 without, of group 0x48, sound variant 1. 'anim_group' animation group 0x48 in its low word (the original's D1).
   'third' voice request's third word (the original's D3). */
static uint32_t zangief_cpu_jump_punch_medium(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	set_low_word(anim_group, 0x48u);
	uint32_t anim_index = 1u;
	cycles((player->vel_x != 0u) ? 34 : 32);
	if (player->vel_x == 0u)
	{
		anim_index = 2u;
		cycles((player->cpu_air_special_pending != 0u) ? 26 : 24);
		if (player->cpu_air_special_pending == 0u)
		{
			anim_index = 8u;
			cycles(4);
		}
	}
	cycles(18);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(1u, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* Zangief's computer's jumping punch by its strength (the table at 0x0AE33A): the light one animation 0
   (7 moving), the medium one, the heavy one 4 (6 moving) with the air special pending, else 3 (5
   moving); of group 0x48 with the strength's sound variant. 'anim_group' dispatch word, then animation group 0x48 in
   its low word (the original's D1). 'third' voice request's third word (the original's D3). */
void zangief_cpu_jump_attack_punch(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, zangief_cpu_jump_attack_punch_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		anim_loader = cpu_jump_normal_animate(player, 0x48u, 0u, 7u, 0u, anim_group, loader_facing, third, anim_record);
		return;
	case STRENGTH_MEDIUM:
		anim_loader = zangief_cpu_jump_punch_medium(player, anim_group, loader_facing, third, anim_record);
		return;
	case STRENGTH_HEAVY:
		set_low_word(anim_group, 0x48u);
		cycles((player->cpu_air_special_pending != 0u) ? 30 : 28);
		if (player->cpu_air_special_pending != 0u)
		{
			uint32_t anim_index = 4u;
			cycles((player->vel_x == 0u) ? 26 : 24);
			if (player->vel_x != 0u)
			{
				anim_index = 6u;
				cycles(4);
			}
			cycles(18);
			bool negative = false;
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			cycles(14);
			sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
			return;
		}
		{
			uint32_t anim_index = 3u;
			cycles((player->vel_x == 0u) ? 26 : 24);
			if (player->vel_x != 0u)
			{
				anim_index = 5u;
				cycles(4);
			}
			cycles(18);
			bool negative = false;
			set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
			cycles(14);
			sound_req_variant(2u, player, anim_group, loader_facing, third, anim_loader);
		}
		return;
	default:
		invalid_jump(zangief_cpu_jump_attack_punch_table_ADDRESS + (int16_t)anim_group);
	}
}

/* A jumping kick's animation (Zangief's computer's light and medium ones, Dee Jay's light one):
   'still', moving 'moving' ('moving_special' with the air special pending), of group 'group', with sound
   variant 'sound_variant'. 'anim_group' animation group 'group' in its low word (the original's D1). 'third' voice
   request's third word (the original's D3). */
static uint32_t cpu_jump_kick_special(ram_ptr<struct player> player, uint16_t group, uint32_t still, uint32_t moving, uint32_t moving_special, uint8_t sound_variant, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	set_low_word(anim_group, group);
	uint32_t anim_index = still;
	cycles((player->vel_x == 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		anim_index = moving;
		cycles((player->cpu_air_special_pending == 0u) ? 26 : 24);
		if (player->cpu_air_special_pending != 0u)
		{
			anim_index = moving_special;
			cycles(4);
		}
	}
	cycles(18);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(sound_variant, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* Zangief's computer's jumping kick by its strength (the table at 0x0AE3BA): the light one animation 0
   (3 moving, 6 with the air special pending), the medium one 1 (4, 7), the heavy one 2 (5 moving, its
   sound variant 0); of group 0x4A. 'anim_group' dispatch word, then animation group 0x4A in its low word (the
   original's D1). 'third' voice request's third word (the original's D3). */
void zangief_cpu_jump_attack_kick(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t strength = player->action_anim_sel;
	uint32_t dispatch_word = (anim_group & ~0xFFFFu) | zangief_cpu_jump_attack_kick_table[strength / 2u];
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		anim_loader = cpu_jump_kick_special(player, 0x4Au, 0u, 3u, 6u, 0u, dispatch_word, loader_facing, third, anim_record);
		break;
	case STRENGTH_MEDIUM:
		anim_loader = cpu_jump_kick_special(player, 0x4Au, 1u, 4u, 7u, 1u, dispatch_word, loader_facing, third, anim_record);
		break;
	case STRENGTH_HEAVY:
		anim_loader = cpu_jump_normal_animate(player, 0x4Au, 2u, 5u, 0u, dispatch_word, loader_facing, third, anim_record);
		break;
	default:
		invalid_jump(zangief_cpu_jump_attack_kick_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(20);
	anim_group = dispatch_word;
}

/* A leap: 0x1200 sideways slowing by 0x10, 0x480 up with 0x60 of gravity (mirrored when facing left),
   and advances the animation (the low word of D1 from it). 'anim_record' the animation record gone on to (the
   original's A0). */
void player_methods::cpu_leap_velocity_set(uint32_t &frame_slot, uint32_t &anim_record)
{
	player->vel_x = 0x1200;
	player->vel_y = 0x480;
	player->accel_x = 0x10;
	player->accel_y = 0x60;
	cycles((player->facing != FACING_LEFT) ? 86 : 84);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(10);
	anim::advance(player, frame_slot, anim_record);
}

/* A slide: 0x240 sideways slowing by 8, then cpu_velocity_face_advance (the low word of D1 from it). 'frame_word'
   low word: the frame word of the record left (the original's D1). 'anim_record' the animation record gone on to
   (the original's A0). */
void player_methods::cpu_slide_velocity_set(uint32_t &frame_word, uint32_t &anim_record)
{
	player->vel_x = 0x240;
	player->accel_x = 8;
	cycles(32);
	cpu_velocity_face_advance(frame_word, anim_record);
}

/* Mirrors the sideways speed and its slowing when facing left, and advances the animation at a frame
   whose low byte is 0 (the low word of D1 from it). 'frame_word' low word: the frame word of the record left (the
   original's D1). 'anim_record' the animation record gone on to (the original's A0). */
void player_methods::cpu_velocity_face_advance(uint32_t &frame_word, uint32_t &anim_record)
{
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	cycles(((uint8_t)player->anim_frame != 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from Zangief's code. 'frame_word' animation
   frame slot the neutral pick leaves (the original's D1). 'loader_facing' facing the animation loader leaves (the
   original's D2). */
void zangief_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* Clears the AI's attack and projectile requests, then the computer's neutral jump. */
uint32_t cpu_neutral_jump_clear(uint32_t &group_word, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t loader_facing = 0;
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_jump_plain(group_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
	return loader_facing;
}

/* At a frame whose low byte is set, moves the player by the frame word (negated when facing left) and
   clears the low byte. */
void cpu_anim_nudge_x(ram_ptr<struct player> player)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame == 0u)
	{
		cycles(16);
		return;
	}
	uint16_t step = player->anim_frame;
	cycles((player->facing != FACING_LEFT) ? 34 : 32);
	if (player->facing == FACING_LEFT)
	{
		step = (uint16_t)(0u - step);
		cycles(4);
	}
	player->pos_x += step;
	player->anim_frame &= 0xFF00u;
	cycles(32);
	cycles(16);
}

/* The CPU's Zangief's Quick Double Lariat (zangief::cpu_dispatch's CPU_QUICK_DOUBLE_LARIAT): its start
   (substate 0: super meter 6, the effect's timer 0x1C, its slide by the move's variant (0x14000 forward, back when
   the variant's sign is set, mirrored when facing left), animation 1 of group 0x52 and its voice 0x1570081); then
   every step the slide, a hit spark (hit_spark_spawn_variant_2) each time the timer runs out, sound variant 2
   every 16 frames and the animation's advance, until the frame's sign sends it to the neutral stand. 'frame_word'
   animation frame slot, or the voice's word (the original's D1). 'loader_facing' facing the animation loader leaves,
   the sound's pan on the way (the original's D2). 'third' sound request's third word (the original's D3).
   'anim_record' animation record, or the hit spark's free slot (the original's A0). 'anim_loader' animation loader's
   address (the original's A4). */
void zangief_cpu_quick_double_lariat(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	cycles((player->substate != 0u) ? 22 : 20);
	if (player->substate != 0u)
	{
		cycles((player->zangief.banishing_flat_motion_window != 0u) ? 22 : 20);
		if (player->zangief.banishing_flat_motion_window == 0u)
		{
			player->zangief.banishing_flat_motion_window = 0x1Cu;
			cycles(36);
			hit_spark_spawn_variant_2(player, anim_record, anim_loader);
		}
		player->zangief.banishing_flat_motion_window--;
		const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + player->zangief.cpu_slide_offset;
		player->pos_x = (uint16_t)(pos_x_long >> 16u);
		player->pos_x_frac = (uint16_t)pos_x_long;
		cycles((int16_t)player->anim_frame < 0 ? 78 : 80);
		if ((int16_t)player->anim_frame < 0)
		{
			player->ai_attack_active = 0u;
			player->ai_projectile_request = 0u;
			cycles(44);
			cpu_neutral_stand(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
			return;
		}
		const uint8_t frame_16 = frame_number & 0xFu;
		cycles((frame_16 != 0u) ? 30 : 28);
		if (frame_16 == 0u)
		{
			cycles(26);
			sound_req_variant(2u, player, frame_word, loader_facing, third, anim_loader);
		}
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	cycles(38);
	player_methods(player).super_meter_add(6u);
	player->zangief.banishing_flat_motion_window = 0x1Cu;
	player->zangief.cpu_slide_offset = 0u;
	cycles((player->cpu_move_variant == 0u) ? 62 : 60);
	if (player->cpu_move_variant != 0u)
	{
		player->zangief.cpu_slide_offset = 0x14000u;
		cycles((int8_t)player->cpu_move_variant >= 0 ? 46 : 44);
		if ((int8_t)player->cpu_move_variant < 0)
		{
			player->zangief.cpu_slide_offset = 0u - player->zangief.cpu_slide_offset;
			cycles(24);
		}
	}
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		player->zangief.cpu_slide_offset = 0u - player->zangief.cpu_slide_offset;
		cycles(24);
	}
	uint32_t anim_index = 1u, anim_group = 0x52u;
	cycles(30);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	frame_word = 0x1570081u;
	cycles(22);
	sound_req_player_saved(player, frame_word, loader_facing, third, anim_loader);
}

/* Starts the animation of the group the table at 0x0AFF48 gives for the action mode and phase (D0's high
   byte with the mode as the row), at the action step, and advances it once; D1 the group as the advance
   leaves it, the low byte of D2 from it. 'row_high' supplies the high byte of the group table's row (the original's
   D0). 'frame_word' the group as the animation's advance leaves it (the original's D1). 'anim_record' animation
   record (the original's A0). */
void player_methods::action_anim_start(uint16_t row_high, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t group = (uint16_t)(player->action_phase + ((row_high & ~0xFFu) | player->action_mode) * 2u);
	group = action_anim_start_data[(int16_t)group / 2];
	uint32_t anim_index = player->action_step;
	cycles(80);
	bool negative = false;
	set_animation(player, anim_index, group, loader_facing, anim_record, anim_loader, negative);
	cycles(10);
	anim::advance(player, group, anim_record);
	frame_word = group;
}

/* The CPU's Dhalsim's slide's start: steps the substate and slides: the sideways speed of the table at 0x0AFF92 by
   the strength (D0's high byte the row) slowing by 0x100, mirrored when facing left, nothing up; the action step's
   animation of group 0x46 (the low byte of D2 from it). 'row_high' supplies the high byte of the speed table's row (the
   original's D0). 'anim_group' animation group 0x46 (the original's D1). */
void player_methods::dhalsim_cpu_slide_start(uint16_t row_high, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->vel_x = anim_46_velocity_by_sel_vel_x[(int16_t)((row_high & ~0xFFu) | player->action_anim_sel) / 2];
	player->accel_x = 0x100;
	cycles((player->facing != FACING_LEFT) ? 88 : 86);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	player->vel_y = 0;
	player->accel_y = 0;
	uint32_t anim_index = player->action_step;
	anim_group = 0x46u;
	cycles(58);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* Applies friction and steps the substate once the sideways speed is 0 or more facing left, or negative
   facing right. */
void friction_heading_advance(ram_ptr<struct player> player)
{
	cycles(18);
	apply_friction(player);
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		cycles((int16_t)player->vel_x < 0 ? 22 : 20);
		if ((int16_t)player->vel_x >= 0)
		{
			player->substate += 2u;
			cycles(16);
		}
	}
	else
	{
		cycles((int16_t)player->vel_x < 0 ? 22 : 20);
		if ((int16_t)player->vel_x < 0)
		{
			player->substate += 2u;
			cycles(16);
			cycles(16);
			return;
		}
		cycles(10);
	}
	cycles(16);
}

/* The CPU's Dhalsim's jump's drill test: high enough (pos_y 0x68 or more), the Yoga drill (dhalsim_cpu_yoga_drill);
   else negative clear. The low word of D1 and the low bytes of D2 and D3 from it. 'anim_group' the started
   animation's group (the original's D1).
   'loader_facing' the facing the animation loader leaves (the original's D2). 'drill_angle' the drill's direction
   byte from the strength table (the original's D3). 'anim_record' the animation record (the original's A0).
   'anim_loader' the animation loader entry (the original's A4). */
void player_methods::dhalsim_cpu_drill_height_check(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &drill_angle, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	uint32_t group_copy = anim_group, facing_copy = loader_facing, angle_copy = drill_angle;

	cycles((player->pos_y >= 0x68u) ? 30 : 28);
	if (player->pos_y >= 0x68u)
		anim_loader = dhalsim_cpu_yoga_drill(group_copy, facing_copy, angle_copy, anim_record, p_negative);
	else
	{
		p_negative = false;
		cycles(20);
	}
	set_low_word(anim_group, group_copy);
	set_low_byte(loader_facing, facing_copy);
	set_low_byte(drill_angle, angle_copy);
}

/* The CPU's Dhalsim's jumping attack's start (char_dispatch_d_action's row 7): high enough (pos_y 0x68 or
   more) a kick, or a punch when 'char_x4' is 4 (row 1's offset, not Dhalsim's 0x1C), becomes the Yoga drill
   (dhalsim_cpu_yoga_drill, negative set; the low bytes of D2 and D3 from it, D2 from 0); else the step
   from the strength (one more while moving sideways) in animation group 0x48 (0x4A for a kick), the low
   byte of D2 from it, negative clear. 'char_x4' the character's index times 4, its row's offset in
   char_dispatch_d_action (the original's D0). 'anim_group' animation group 0x48 (0x4A for a kick), or the drill's
   (the original's D1). 'loader_facing' facing the animation loader leaves (the drill's direction byte) (the
   original's D2). 'drill_angle' drill's direction byte from the strength table, in its low byte (the original's D3). */
void player_methods::dhalsim_cpu_jump_attack_start(uint8_t char_x4, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &drill_angle, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	uint32_t angle_copy = drill_angle;

	/* the Yoga drill */
	auto drill = [&]() {
		uint32_t move_state = 0;
		anim_loader = dhalsim_cpu_yoga_drill(anim_group, move_state, angle_copy, anim_record, p_negative);
		set_low_byte(loader_facing, move_state);
		set_low_byte(drill_angle, angle_copy);
	};

	player->cpu_special_active = 0u;
	player->action_mode = ACTION_JUMP;
	cycles((player->action_phase == ATTACK_PUNCH) ? 54 : 52);
	if (player->action_phase == ATTACK_PUNCH)
	{
		cycles(char_x4 != 4u ? 18 : 20);
		if (char_x4 == 4u)
		{
			cycles((player->pos_y >= 0x68u) ? 26 : 28);
			if (player->pos_y >= 0x68u)
			{
				drill();
				return;
			}
		}
	}
	else
	{
		cycles((player->pos_y >= 0x68u) ? 26 : 28);
		if (player->pos_y >= 0x68u)
		{
			drill();
			return;
		}
		cycles(10);
	}
	uint32_t step = player->action_anim_sel >> 1;
	player->action_step = step;
	anim_group = 0x48u;
	cycles((player->action_phase == ATTACK_PUNCH) ? 58 : 56);
	if (player->action_phase != ATTACK_PUNCH)
	{
		anim_group = 0x4Au;
		cycles(4);
	}
	cycles((player->vel_x == 0u) ? 22 : 20);
	if (player->vel_x != 0u)
	{
		step = (uint8_t)(step + 1u);
		cycles(4);
	}
	cycles(18);
	set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	p_negative = false;
	cycles(20);
}

/* The Yoga drill: the special's walk speeds (0x2F92F4), the drill's direction (move_state_95, mirrored as
   0x20 less it facing right) and animation: a kick's by the strength (the table at 0x0B0092, animation 6
   on, group 0x4A), a punch's 0x16 (animation 6 of group 0x48); the normal attack state, negative set.
   The low word of D1, the low byte of D2 (the direction as the animation leaves it) and of D3 from it. 'anim_group'
   animation group in its low word (the original's D1). 'move_state' drill's direction byte as the animation leaves
   it, in its low byte (the original's D2). 'drill_angle' drill's direction byte from the strength table, in its low
   byte (the original's D3). */
uint32_t player_methods::dhalsim_cpu_yoga_drill(uint32_t &anim_group, uint32_t &move_state, uint32_t &drill_angle, uint32_t &anim_record, bool &p_negative)
{
	uint32_t anim_loader = 0;
	uint8_t angle = (uint8_t)drill_angle;
	uint32_t group = 0, direction = 0;

	player->cpu_special_active = 1u;
	player->walk_velocity_ptr = 0x2F92F4u;
	cycles((player->action_phase != ATTACK_PUNCH) ? 62 : 60);
	if (player->action_phase != ATTACK_PUNCH)
	{
		uint32_t anim_index = player->action_anim_sel >> 1;
		angle = dhalsim_cpu_yoga_drill_data[anim_index];
		direction = angle;
		cycles((player->facing == FACING_LEFT) ? 72 : 70);
		if (player->facing != FACING_LEFT)
		{
			direction = (uint8_t)(0x20u - angle);
			cycles(12);
		}
		player->move_state_95 = direction;
		anim_index = (uint8_t)(anim_index + 6u);
		group = 0x4Au;
		cycles(42);
		set_animation(player, anim_index, group, direction, anim_record, anim_loader, p_negative);
	}
	else
	{
		direction = 0x16u;
		group = 0x48u;
		cycles((player->facing == FACING_LEFT) ? 42 : 40);
		if (player->facing != FACING_LEFT)
		{
			direction = (uint8_t)(0x20u - 0x16u);
			cycles(12);
		}
		player->move_state_95 = direction;
		uint32_t anim_index = 6u;
		cycles(34);
		set_animation(player, anim_index, group, direction, anim_record, anim_loader, p_negative);
	}
	player->state = PLAYER_NORMAL_ATTACK;
	player->substate = 0u;
	player->state_variant = 0u;
	p_negative = true;
	cycles(68);
	set_low_word(anim_group, group);
	set_low_byte(move_state, direction);
	set_low_byte(drill_angle, angle);
	return anim_loader;
}

/* The CPU's Dhalsim's Yoga Blast (dhalsim::cpu_dispatch's CPU_YOGA_BLAST) by its substate (the table at
   0x0B0156): its start, the release and the recovery. 'frame_word' animation frame slot (low word first the dispatch
   offset) (the original's D1). 'loader_facing' facing the animation loader leaves (the original's D2). 'anim_loader'
   animation loader's address (the original's A4). */
void dhalsim_cpu_yoga_blast(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint8_t substate = p_player->substate;
	set_low_word(frame_word, dhalsim_cpu_yoga_blast_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case dhalsim::SPECIAL_START:
		frame_word = dhalsim(p_player).cpu_yoga_blast_start(loader_facing, third, anim_record, anim_loader);
		return;
	case dhalsim::SPECIAL_RELEASE:
		dhalsim(p_player).cpu_yoga_blast_release(frame_word, anim_record, anim_loader);
		return;
	case dhalsim::SPECIAL_RECOVER:
		dhalsim::flame_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dhalsim_cpu_yoga_blast_table_ADDRESS + (int16_t)frame_word);
	}
}

/* M. Bison's CPU entrance's start: steps the entrance on and starts animation 0 of group 0x42 (D1 the group, the
   low byte of D2 from it). 'anim_group' the started animation's group (the original's D1). 'loader_facing' the
   facing the animation loader leaves (the original's D2). 'anim_loader' the animation loader entry (the original's
   A4). */
void player_methods::dictator_cpu_entrance_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	uint32_t facing_copy = loader_facing;

	player->cpu_state.state_step += 2u;
	uint32_t anim_index = 0u, group = 0x42u, ignored = 0;
	cycles(38);
	bool negative = false;
	set_animation(player, anim_index, group, facing_copy, ignored, anim_loader, negative);
	set_low_word(anim_group, group);
	set_low_byte(loader_facing, facing_copy);
}

/* M. Bison's CPU entrance's step: at the round's opening, the entrance's effect (dictator_cpu_entrance_effect);
   else steps the entrance on and starts animation 1 of group 0x42. 'anim_group' low word: the animation's group
   (0x42), or the effect's sound (the original's D1). 'pan_or_facing' the sound's pan, or the loader's facing (the
   original's D2). 'sound_third' the sound request's third word (the original's D3). */
void player_methods::dictator_cpu_entrance_step(uint32_t &anim_group, uint32_t &pan_or_facing, uint32_t &sound_third, uint32_t &p_object)
{
	const uint8_t opening = round_opening;
	cycles((opening != 0u) ? 22 : 20);
	if (opening != 0u)
	{
		dictator_cpu_entrance_effect(anim_group, pan_or_facing, sound_third, p_object);
		return;
	}
	player->cpu_state.state_step += 2u;
	uint32_t anim_index = 1u, ignored = 0;
	set_low_word(anim_group, 0x42u);
	cycles(38);
	bool negative = false;
	set_animation(player, anim_index, anim_group, pan_or_facing, ignored, p_object, negative);
}

/* M. Bison's CPU entrance's effect: at a frame whose low byte is set, steps the entrance on, ends the round's intro
   phase and spawns the entrance's effect (OBJ_CPU_ENTRANCE_3C, 8 behind and 0x60 above the player, owned by it) with
   its sound 0x1940193 (pan 0xA0); advances the animation. p_object the effect where one was allocated. 'sound_pair'
   the effect's sound pair, then the frame word (the original's D1). 'sound_pan' the sound's pan (the original's D2).
   'sound_third' the sound request's third word (0xA0) (the original's D3). 'free_slot' the allocator's free slot,
   then the record the advance leaves (the original's A0). */
void player_methods::dictator_cpu_entrance_effect(uint32_t &sound_pair, uint32_t &sound_pan, uint32_t &sound_third, ram_ref<struct object> p_object)
{
	uint32_t free_slot = 0;
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		player->cpu_state.state_step += 2u;
		round_intro_phase = 0u;
		cycles(50);
		bool none_free = false;
		obj8_alloc(free_slot, p_object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			const ram_ptr<struct object> effect = p_object;
			effect->active = 1u;
			effect->obj_type = OBJ_CPU_ENTRANCE_3C;
			effect->pos_x = player->pos_x;
			effect->pos_y = player->pos_y;
			effect->pos_x -= 8u;
			effect->pos_y += 0x60u;
			effect->facing = player->facing;
			effect->owner = address_of(player);
			sound_pair = 0x1940193u;
			set_low_word(sound_third, 0xA0u);
			cycles(182);
			sound_req_by_facing(player, sound_pair, sound_pan, sound_third, p_object.address);
		}
	}
	cycles(10);
	anim::advance(player, sound_pair, free_slot);
}

/* The CPU's M. Bison's jumping attack's start (char_dispatch_d_action's row 8): its step from the
   strength (its sound variant requested), and its animation (3 more while moving sideways) of group 0x4E
   (0x4C for a punch), negative clear. 'anim_group' animation group 0x4E (0x4C for a punch) in its low word (the
   original's D1). 'third' voice request's third word (the original's D3). */
void player_methods::dictator_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint8_t step = player->action_anim_sel >> 1;
	player->action_step = step;
	cycles(50);
	sound_req_variant(step, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x4Eu);
	cycles((player->action_phase != ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase == ATTACK_PUNCH)
	{
		set_low_word(anim_group, 0x4Cu);
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	cycles((player->vel_x == 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	cycles(18);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	p_negative = false;
	cycles(20);
}

/* When the frame word's sign is set, clears the AI's attack and projectile requests and goes to the
   CPU's neutral stand (D2 0), else advances the animation. 'frame_word' animation frame slot the advance leaves (the
   original's D1). 'loader_facing' facing the animation loader leaves, cleared for the neutral stand (the original's
   D2). 'anim_record' animation record (the original's A0). */
void player_stand_request_check_b(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((int16_t)p_player->anim_frame < 0 ? 22 : 24);
	if ((int16_t)p_player->anim_frame < 0)
	{
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		loader_facing = 0u;
		cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	anim::advance(p_player, frame_word, anim_record);
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from M. Bison's code. 'frame_word'
   animation frame slot the neutral pick leaves (the original's D1). 'loader_facing' facing the animation loader
   leaves (the original's D2). */
void dictator_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* Stops the sideways speed when cornered on the side the player faces (cornered_flag the facing plus
   1). */
void player_methods::cpu_corner_stop(void)
{
	const uint8_t corner_ahead = (uint8_t)(player->facing + 1u);
	cycles((corner_ahead != player->cornered_flag) ? 38 : 36);
	if (corner_ahead == player->cornered_flag)
	{
		player->vel_x = 0;
		cycles(16);
	}
	cycles(16);
}

/* Starts animation 'p_anim_index' of the group the table at 0x0B0FFA gives for the strength (D1 the
   group, the low byte of D2 from it). 'anim_group' animation group from the strength's table (the original's D1). */
void player_methods::action_anim_sel_start(uint32_t &p_anim_index, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	anim_group = action_anim_sel_start_data[player->action_anim_sel / 2u];
	cycles(40);
	bool negative = false;
	set_animation(player, p_anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* Where the player is against the screen's middle band (screen_x plus 0x60 to plus 0x120): left of it
   D0's low byte 0 (its upper bytes the band's start), right of it D0 1, inside it D0 -1 with negative
   set. 'side' side of the middle band: 0 left, 1 right, -1 inside (the original's D0). */
void cpu_screen_middle_check(ram_ptr<struct player> player, uint32_t &side, bool &p_negative)
{
	uint32_t work = (side & ~0xFFFFu) | screen_x;
	set_low_word(work, work + 0x60u);
	cycles((player->pos_x < (uint16_t)work) ? 42 : 40);
	if (player->pos_x < (uint16_t)work)
	{
		p_negative = false;
		work &= ~0xFFu;
		cycles(24);
	}
	else
	{
		work = (uint16_t)(work + 0xC0u);
		cycles((work < player->pos_x) ? 30 : 28);
		if (work < player->pos_x)
		{
			p_negative = false;
			work = 1u;
			cycles(20);
		}
		else
		{
			p_negative = true;
			work = 0xFFFFFFFFu;
			cycles(20);
		}
	}
	side = work;
}

/* The CPU's M. Bison's Double Knee Press (dictator::cpu_dispatch's action phase CPU_DOUBLE_KNEE_PRESS):
   while a hit's freeze lasts counts it down (into double_knee_press_motion_window) until its last frame,
   then by its substate (the table at 0x0B1398): its start, the launch, the landing and the recovery.
   'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1). */
void dictator_cpu_double_knee_press(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles((p_player->hitfreeze_counter == 0u) ? 22 : 20);
	if (p_player->hitfreeze_counter != 0u)
	{
		const uint8_t freeze = p_player->hitfreeze_counter;
		p_player->hitfreeze_counter = freeze - 1u;
		cycles((freeze == 1u) ? 26 : 24);
		if (freeze != 1u)
		{
			p_player->dictator.double_knee_press_motion_window = p_player->hitfreeze_counter;
			cycles(36);
			return;
		}
	}
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, dictator_cpu_double_knee_press_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case dictator::KNEE_START:
		anim_loader = dictator(p_player).cpu_double_knee_press_start(frame_word, loader_facing, anim_record);
		return;
	case dictator::KNEE_LAUNCH:
		dictator(p_player).cpu_double_knee_press_launch(frame_word, loader_facing, push_scratch, anim_record, anim_loader);
		return;
	case dictator::KNEE_LAND:
		dictator(p_player).double_knee_press_land(frame_word, anim_record);
		return;
	case dictator::KNEE_RECOVER:
		dictator::cpu_crouch_recover(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(dictator_cpu_double_knee_press_table_ADDRESS + (int16_t)frame_word);
	}
}

namespace
{
/* M. Bison's win pose's state variants (dictator_win_pose) */
enum : uint8_t { BISON_POSE_START = 0, BISON_POSE_ANIMATE = 2 };
/* Sagat's win pose's state variants (sagat_win_pose) */
enum : uint8_t { SAGAT_POSE_WAIT = 0, SAGAT_POSE_START = 2, SAGAT_POSE_ANIMATE = 4 };
/* Balrog's win pose's state variants (boxer_win_pose) */
enum : uint8_t { BALROG_POSE_START = 0, BALROG_POSE_ANIMATE = 2 };
}

/* M. Bison's win and lose pose (char_dispatch_g_substate5's row 8), by the state variant (the table at
   0x0B143C): its start and the animation. 'index_word' supplies the high byte of the state-variant index (the
   original's D0). 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1).
   'anim_loader' animation loader's address (the original's A4). */
void dictator_win_pose(uint16_t index_word, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t state_variant = (uint16_t)((index_word & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, dictator_win_pose_table[state_variant / 2u]);
	cycles(40);
	switch (state_variant)
	{
	case BISON_POSE_START:
		player_methods(player).dictator_win_pose_start(frame_word, sound_pan, anim_record, anim_loader);
		return;
	case BISON_POSE_ANIMATE:
		player_methods(player).dictator_win_pose_animate(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	default:
		invalid_jump(dictator_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* M. Bison's pose's start: steps the variant, says the win pose has begun, latches the knockdown and the
   facing, and picks the pose (animation group 0x40) by a random bit of a mask: 0x1044 after a first
   round's win, 0xEFBB after the others, 0x5555 in the linked game (where linked_pose_forced forces pose
   0); pose 0 with a body span of 0x32. The low word of D2 the mask as the animation leaves it. 'anim_group'
   animation group 0x40 (the original's D1). 'pose_mask' pose mask in its low word as the animation leaves it (the
   original's D2). */
void player_methods::dictator_win_pose_start(uint32_t &anim_group, uint32_t &pose_mask, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t mask = pose_mask;

	/* the pose's animation */
	auto pose = [&](uint32_t index) {
		cycles((index != 0u) ? 14 : 12);
		if (index == 0u)
		{
			player->body_span = 0x32u;
			cycles(16);
		}
		anim_group = 0x40u;
		cycles(14);
		bool negative = false;
		set_animation(player, index, anim_group, mask, anim_record, anim_loader, negative);
		set_low_word(pose_mask, mask);
	};

	player->state_variant += 2u;
	win_pose_begun = 1u;
	player->knockdown_latch = 1u;
	player->facing = player->facing_latch;
	set_low_word(mask, 0x5555u);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 98 : 96);
	if (linked != 0u)
	{
		const uint8_t forced = linked_pose_forced;
		cycles((forced == 0u) ? 22 : 20);
		if (forced != 0u)
		{
			cycles(14);
			pose(0u);
			return;
		}
	}
	set_low_word(mask, 0x1044u);
	cycles((player->rounds_won == 1u) ? 34 : 32);
	if (player->rounds_won != 1u)
	{
		set_low_word(mask, 0xEFBBu);
		cycles(8);
	}
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	const uint32_t bit = shl32(1u, (int)(random & 0xFu));
	cycles((mask & bit) == 0u ? 32 : 30);
	if ((mask & bit) == 0u)
	{
		pose(0u);
		return;
	}
	cycles(4);
	pose(1u);
}

/* M. Bison's pose's animation: at a frame whose low byte is set, his voice 0x980098 and the low byte
   cleared; advances the animation. 'frame_word' animation frame slot, or the voice's word (the original's D1). */
void player_methods::dictator_win_pose_animate(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(((uint8_t)player->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)player->anim_frame != 0u)
	{
		frame_word = 0x980098u;
		cycles(30);
		sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
		player->anim_frame &= 0xFF00u;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* Sagat's win and lose pose (char_dispatch_g_substate5's row 9), by the state variant (the table at
   0x0B14C2): the wait for the slowdown's end, its start and the animation. 'index_word' supplies the high byte of
   the state-variant index (the original's D0). 'frame_word' animation frame slot (low word first the dispatch
   offset) (the original's D1). 'loader_facing' the pose mask as the animation loader leaves it (the original's D2).
   'anim_record' animation record (the original's A0). 'anim_loader' animation loader's address (the original's A4). */
void sagat_win_pose(uint16_t index_word, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t state_variant = (uint16_t)((index_word & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, sagat_win_pose_table[state_variant / 2u]);
	cycles(40);
	switch (state_variant)
	{
	case SAGAT_POSE_WAIT:
		player_methods(player).sagat_win_pose_wait();
		return;
	case SAGAT_POSE_START:
		player_methods(player).sagat_win_pose_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case SAGAT_POSE_ANIMATE:
		anim::advance_keep_frame_word(player, frame_word, anim_record);    /* (the original has a copy of it here) */
		return;
	default:
		invalid_jump(sagat_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Sagat's pose's wait: steps the variant once the slowdown is over. */
void player_methods::sagat_win_pose_wait(void)
{
	const uint8_t slow = slowdown;
	cycles((slow != 0u) ? 22 : 20);
	if (slow == 0u)
	{
		player->state_variant += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Sagat's pose's start: steps the variant, latches the knockdown and the facing, says the win pose has
   begun, and picks the pose (animation group 0x40) by a random bit of a mask: 0x2210 after a first
   round's win, 0xF77B after the others, 0x5555 in the linked game (where linked_pose_forced forces pose
   0); pose 0 with his voice 0x940094, pose 1 with 0x950095. D2 the mask as the voice leaves it. 'anim_group' voice's
   word, then animation group 0x40 (the original's D1). 'pose_mask' pose mask as the animation loader leaves it (the
   original's D2). 'anim_loader' animation loader's address, kept across the voice (the original's A4). */
void player_methods::sagat_win_pose_start(uint32_t &anim_group, uint32_t &pose_mask, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	uint32_t mask = pose_mask;

	/* the voice, then the pose's animation */
	auto pose_with_voice = [&](uint32_t voice, uint32_t pose) {
		anim_group = voice;
		cycles(30);
		sound_req_player_saved(player, anim_group, mask, third, anim_loader);
		anim_group = 0x40u;
		cycles(18);
		pose_mask = mask;
		bool negative = false;
		set_animation(player, pose, anim_group, pose_mask, anim_record, anim_loader, negative);
	};

	player->state_variant += 2u;
	player->knockdown_latch = 1u;
	player->facing = player->facing_latch;
	win_pose_begun = 1u;
	set_low_word(mask, 0x5555u);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 98 : 96);
	if (linked == 0u)
	{
		set_low_word(mask, 0x2210u);
		cycles((player->rounds_won == 1u) ? 34 : 32);
		if (player->rounds_won != 1u)
		{
			set_low_word(mask, 0xF77Bu);
			cycles(8);
		}
	}
	else
	{
		const uint8_t forced = linked_pose_forced;
		cycles((forced == 0u) ? 22 : 20);
		if (forced != 0u)
		{
			cycles(18);
			pose_with_voice(0x940094u, 0u);
			return;
		}
	}
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	const uint32_t random = rng(ignored, zero);
	const uint32_t bit = shl32(1u, (int)(random & 0x1Fu));
	cycles((mask & bit) == 0u ? 24 : 22);
	if ((mask & bit) == 0u)
	{
		pose_with_voice(0x940094u, 0u);
		return;
	}
	pose_with_voice(0x950095u, 1u);
}

/* The CPU's Sagat's jumping attack's start (char_dispatch_d_action's row 9): its step from the strength
   (its sound variant requested), and its animation (3 more while moving sideways) of group 0x48 (0x52
   for a punch), negative clear. 'anim_group' animation group 0x48 (0x52 for a punch) in its low word (the original's
   D1). 'third' voice request's third word (the original's D3). */
void player_methods::sagat_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint8_t step = player->action_anim_sel >> 1;
	player->action_step = step;
	cycles(50);
	sound_req_variant(step, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x48u);
	cycles((player->action_phase != ATTACK_PUNCH) ? 30 : 28);
	if (player->action_phase == ATTACK_PUNCH)
	{
		set_low_word(anim_group, 0x52u);
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	cycles((player->vel_x == 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	cycles(18);
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
	p_negative = false;
	cycles(20);
}

/* cpu_neutral_pick with the stand's way a little slower (the copies of Sagat's, Balrog's and Vega's code
   differ from it so): its stance test 'stand_test_cycles' when standing, and 10 more cycles before the
   stand. 'frame_word' animation frame slot the neutral pick leaves (the original's D1). 'loader_facing' facing the
   animation loader leaves (the original's D2). 'anim_record' the animation's record, then as the neutral pose leaves
   it (the original's A0). */
static void cpu_neutral_pick_slow(uint32_t stand_test_cycles, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	anim_record = p_player->anim_ptr;
	const uint8_t stance = ANIM_RECORD(anim_record)->stance;
	cycles((stance != 0u) ? 38 : stand_test_cycles);
	if (stance != 0u)
	{
		p_player->ai_attack_active = 0u;
		p_player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_crouch(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	p_player->ai_attack_active = 0u;
	p_player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(frame_word, loader_facing, push_scratch, overlap_flag, anim_record, anim_loader, p_player);
}

/* Sagat's copy of cpu_neutral_pick (10 cycles more on the stand's way). 'frame_word' animation frame slot the
   neutral pick leaves (the original's D1). 'loader_facing' facing the animation loader leaves (the original's D2). */
void sagat_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	cpu_neutral_pick_slow(36u, frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The CPU's Sagat's Tiger Uppercut (sagat::cpu_dispatch's CPU_TIGER_UPPERCUT) by its substate (the table at
   0x0B1C42): its start, the takeoff, the rise, the landing, the recovery and the end. 'frame_word' animation frame
   slot (low word first the dispatch offset) (the original's D1). */
void sagat_cpu_tiger_uppercut(uint16_t action_phase, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, sagat_cpu_tiger_uppercut_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case sagat::UPPERCUT_START:
		frame_word = sagat(p_player).cpu_tiger_uppercut_start(sound_pan, third, anim_record, kept_pointer);
		return;
	case sagat::UPPERCUT_TAKEOFF:
		sagat(p_player).cpu_tiger_uppercut_takeoff(frame_word, anim_record);
		return;
	case sagat::UPPERCUT_RISE:
		sagat(p_player).tiger_uppercut_rise(frame_word, anim_record);
		return;
	case sagat::UPPERCUT_LAND:
		sagat(p_player).tiger_uppercut_land(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case sagat::UPPERCUT_RECOVER:
		sagat(p_player).cpu_tiger_uppercut_recover(frame_word, anim_record);
		return;
	case sagat::UPPERCUT_END:
		sagat::cpu_special_end(frame_word, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player.address);
		return;
	default:
		invalid_jump(sagat_cpu_tiger_uppercut_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Balrog's computer's jumping light or medium normal's step: 'still', or 'moving' while moving sideways,
   with sound variant 'sound_variant' (the original's two copies of action_step_0_or_3 and
   action_step_1_or_4, 4 cycles longer before the sound). 'anim_loader' animation loader, kept across the voice (the
   original's A4). 'dispatch_word' dispatch word kept across the voice (the original's D1). 'loader_facing' facing
   kept across the voice (the original's D2). 'third' voice request's third word (0x120 left) (the original's D3). */
static void boxer_cpu_jump_step(ram_ptr<struct player> player, uint8_t still, uint8_t moving, uint8_t sound_variant, uint32_t anim_loader, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third)
{
	player->action_step = still;
	cycles((player->vel_x == 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		player->action_step = moving;
		cycles(16);
	}
	cycles(18);
	sound_req_variant(sound_variant, player, dispatch_word, loader_facing, third, anim_loader);
}

/* The CPU's Balrog's jumping attack's start (char_dispatch_d_action's row 10): its step by the strength
   (the table at 0x0B210E) with its sound, and its animation of group 0x48 (the action phase is tested,
   but punch and kick use the same group), A4 0 for it. 'anim_group' dispatch word, then animation group 0x48 (the
   original's D1). 'third' voice request's third word (the original's D3). 'anim_loader' animation loader, cleared
   for the animation (the original's A4). */
void boxer_cpu_jump_attack_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint8_t strength = player->action_anim_sel;
	uint32_t dispatch_word = (anim_group & ~0xFFFFu) | boxer_cpu_jump_attack_start_table[strength / 2u];
	cycles(52);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		boxer_cpu_jump_step(player, 0u, 3u, 0u, anim_loader, dispatch_word, loader_facing, third);
		break;
	case STRENGTH_MEDIUM:
		boxer_cpu_jump_step(player, 1u, 4u, 1u, anim_loader, dispatch_word, loader_facing, third);
		break;
	case STRENGTH_HEAVY:
		player_methods(player).boxer_cpu_jump_heavy_step(anim_loader, dispatch_word, loader_facing, third);
		break;
	default:
		invalid_jump(boxer_cpu_jump_attack_start_table_ADDRESS + (int16_t)dispatch_word);
	}
	uint32_t anim_index = player->action_step;
	cycles((player->action_phase == ATTACK_PUNCH) ? 42 : 40);
	if (player->action_phase != ATTACK_PUNCH)
		cycles(8);
	set_low_word(dispatch_word, 0x48u);
	cycles(18);
	anim_group = dispatch_word;
	anim_loader = 0u;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
}

/* Balrog's computer's jumping heavy normal's step: 5 moving sideways; straight up 2, and for a punch a
   drift of 0x180 forward for a throw try (back with the air special pending), mirrored when facing
   left; its sound variant 2. 'anim_loader' animation loader, kept across the voice (the original's A4).
   'dispatch_word' dispatch word kept across the voice (the original's D1). 'loader_facing' facing kept across the
   voice (the original's D2). 'third' voice request's third word (0x120 left) (the original's D3). */
void player_methods::boxer_cpu_jump_heavy_step(uint32_t anim_loader, uint32_t &dispatch_word, uint32_t &loader_facing, uint32_t &third)
{
	auto voice = [&]() {
		cycles(18);
		sound_req_variant(2u, player, dispatch_word, loader_facing, third, anim_loader);
	};

	player->action_step = 5u;
	cycles((player->vel_x != 0u) ? 38 : 36);
	if (player->vel_x != 0u)
	{
		voice();
		return;
	}
	player->action_step = 2u;
	cycles((player->action_phase != ATTACK_PUNCH) ? 38 : 36);
	if (player->action_phase != ATTACK_PUNCH)
	{
		voice();
		return;
	}
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		cycles((player->cpu_air_special_pending == 0u) ? 22 : 20);
		if (player->cpu_air_special_pending == 0u)
		{
			voice();
			return;
		}
		player->vel_x = -0x180;
		cycles(16);
	}
	else
	{
		player->vel_x = 0x180;
		cycles(26);
	}
	cycles((player->facing != FACING_LEFT) ? 22 : 20);
	if (player->facing != FACING_LEFT)
	{
		voice();
		return;
	}
	player->vel_x = 0u - player->vel_x;
	cycles(16);
	voice();
}

/* Balrog's copy of cpu_neutral_pick (its stance test 2 cycles longer standing, and 10 cycles more on the
   stand's way). 'frame_word' the animation's frame word the state's handlers advance and leave (the original's D1).
   'loader_facing' the facing the animation loader leaves (the original's D2). 'frames_left' the animation's frames
   left the crouch arm keeps, scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low
   word, scratch elsewhere (the original's D4). 'anim_loader' the animation loader entry (the original's A4). */
void boxer_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick_slow(40u, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* Balrog's win and lose pose (char_dispatch_g_substate5's row 10), by the state variant (the table at
   0x0B295C): its start (the low word of D2 from it) and the animation (D2's low word kept). 'index_word' supplies
   the high byte of the state-variant index (the original's D0). 'frame_word' animation frame slot (low word first
   the dispatch offset) (the original's D1). 'pose_mask' pose mask in its low word (kept while animating) (the
   original's D2). */
void boxer_win_pose(uint16_t index_word, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &pose_mask, uint32_t &count, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint16_t kept_mask = (uint16_t)pose_mask;

	uint16_t state_variant = (uint16_t)((index_word & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, boxer_win_pose_table[state_variant / 2u]);
	cycles(40);
	switch (state_variant)
	{
	case BALROG_POSE_START:
	{
		uint32_t mask = 0;
		anim_loader = boxer(player).win_pose_start(frame_word, mask, anim_record);
		set_low_word(pose_mask, mask);
		return;
	}
	case BALROG_POSE_ANIMATE:
		boxer(player).win_pose_animate(state_variant, frame_word, count, anim_record, anim_loader);
		set_low_word(pose_mask, kept_mask);
		return;
	default:
		invalid_jump(boxer_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Vega's jumping attack's start (char_dispatch_d_action's row 11): the air throw's try
   (chun_cpu_air_throw_try, of which the original has a copy here; negative set when it throws), else its step
   from the strength (3 more while moving sideways) in animation group 0x4C (0x4E for a kick) with its
   sound variant, negative clear. The low word of D4 from the try. 'anim_group' animation group 0x4C (0x4E for a
   kick) in its low word (the original's D1). 'third' voice request's third word (the original's D3). 'throw_reach'
   throw's reach word, its low word from the try (the original's D4). */
void player_methods::claw_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	cycles(18);
	chun_cpu_air_throw_try(player, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, p_negative);
	cycles(p_negative ? 10 : 8);
	if (!p_negative)
	{
		uint32_t step = player->action_anim_sel >> 1;
		cycles((player->vel_x == 0u) ? 42 : 40);
		if (player->vel_x != 0u)
		{
			step = (uint8_t)(step + 3u);
			cycles(4);
		}
		player->action_step = step;
		set_low_word(anim_group, 0x4Cu);
		cycles((player->action_phase == ATTACK_PUNCH) ? 42 : 40);
		if (player->action_phase != ATTACK_PUNCH)
		{
			set_low_word(anim_group, 0x4Eu);
			cycles(8);
		}
		cycles(18);
		set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		cycles(38);
		sound_req_variant(player->action_anim_sel >> 1, player, anim_group, loader_facing, third, anim_loader);
		p_negative = false;
		cycles(4);
	}
	cycles(16);
}

/* Vega's copy of cpu_neutral_pick (Balrog's). 'frame_word' animation frame slot the neutral pick leaves (the
   original's D1). 'loader_facing' facing the animation loader leaves (the original's D2). */
void claw_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick_slow(40u, frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

namespace
{
/* Vega's win pose's state variants (claw_win_pose) */
enum : uint8_t { VEGA_POSE_START = 0, VEGA_POSE_ANIMATE = 2 };
}

/* Vega's win and lose pose (char_dispatch_g_substate5's row 11), by the state variant (the table at
   0x0B3BDC): its start and the animation. 'index_word' supplies the high byte of the state-variant index (the
   original's D0). 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1).
   'anim_record' animation record, its storage also the opponent's address (the original's A0). */
void claw_win_pose(uint16_t index_word, ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	const uint16_t state_variant = (uint16_t)((index_word & ~0xFFu) | player->state_variant);
	set_low_word(frame_word, claw_win_pose_table[state_variant / 2u]);
	cycles(40);
	switch (state_variant)
	{
	case VEGA_POSE_START:
		claw_win_pose_start(player, frame_word, sound_pan, third, kept_pointer, anim_record);
		return;
	case VEGA_POSE_ANIMATE:
		player_methods(player).claw_win_pose_animate(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	default:
		invalid_jump(claw_win_pose_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Vega's pose's start: steps the variant and picks the pose (animation group 0x40) by a random bit of a
   mask: 0x1084 after a first round's win, 0xDEFB after the others, 0x5555 in the linked game (where
   linked_pose_forced forces pose 0); says the win pose has begun and faces the opponent. 'anim_group' animation
   group 0x40 in its low word (the original's D1). 'pose_bit' the pose's bit number as the animation leaves it, in
   its low byte (the original's D2). 'pose_mask' pose mask (the original's D3). 'opponent_ref' the opponent's address,
   kept in the caller's register (the original's A0). */
void claw_win_pose_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &pose_bit, uint32_t &pose_mask, uint32_t &anim_loader, ram_ref<struct player> opponent_ref)
{
	uint32_t bit_number = pose_bit, mask_word = pose_mask, pose = 0;

	/* the pose by a random bit of the mask */
	auto random_pose = [&]() {
		cycles(18);
		bool zero = false;
		uint32_t ignored = 0;
		bit_number = rng(ignored, zero) & 0x1Fu;
		pose = 0u;
		const uint32_t bit = shl32(1u, (int)bit_number);
		cycles((mask_word & bit) == 0u ? 32 : 30);
		if ((mask_word & bit) != 0u)
		{
			pose = 1u;
			cycles(4);
		}
	};

	player->state_variant += 2u;
	set_low_word(mask_word, 0x5555u);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 46 : 44);
	if (linked == 0u)
	{
		mask_word = 0x1084u;
		cycles((player->rounds_won == 1u) ? 38 : 36);
		if (player->rounds_won != 1u)
		{
			mask_word = 0xDEFBu;
			cycles(12);
		}
		random_pose();
	}
	else
	{
		const uint8_t forced = linked_pose_forced;
		cycles((forced == 0u) ? 22 : 20);
		if (forced == 0u)
			random_pose();
		else
		{
			pose = 0u;
			cycles(14);
		}
	}
	uint32_t group = 0x40u, ignored = 0;
	cycles(28);
	bool negative = false;
	set_animation(player, pose, group, bit_number, ignored, anim_loader, negative);
	win_pose_begun = 1u;
	player->facing = FACING_LEFT;
	opponent_ref = pointer_to((int16_t)player->opponent);
	const uint16_t pos_x = (uint16_t)player->pos_x;
	cycles((opponent_ref->pos_x <= pos_x) ? 78 : 76);
	if (pos_x < opponent_ref->pos_x)
	{
		player->facing = FACING_RIGHT;
		cycles(16);
	}
	cycles(16);
	set_low_word(anim_group, group);
	set_low_byte(pose_bit, bit_number);
	pose_mask = mask_word;
}

/* Vega's pose's animation: latches the knockdown; at a frame above 0, his voice (0x8D008D, 0x8E008E for
   an odd frame) and the frame cleared; advances the animation. 'frame_word' animation frame slot, or the voice's
   word (the original's D1). */
void player_methods::claw_win_pose_animate(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	player->knockdown_latch = 1u;
	cycles((int16_t)player->anim_frame <= 0 ? 38 : 36);
	if ((int16_t)player->anim_frame <= 0)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	frame_word = 0x8D008Du;
	cycles(((uint8_t)player->anim_frame & 1u) == 0u ? 38 : 36);
	if (((uint8_t)player->anim_frame & 1u) != 0u)
	{
		frame_word = 0x8E008Eu;
		cycles(12);
	}
	cycles(18);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
	player->anim_frame = 0u;
	cycles(16);
	cycles(10);
	anim::advance(player, frame_word, anim_record);
}

/* The CPU's Cammy's jumping attack's start (char_dispatch_d_action's row 12): the air throw's try
   (cammy_cpu_air_throw_try; negative set when it throws), else its step from the strength (its sound variant
   requested) and its animation (3 more while moving sideways) of group 0x4C (0x4A for a punch), negative
   clear. The low word of D4 from the try. 'anim_group' animation group 0x4C (0x4A for a punch) in its low word (the
   original's D1). 'third' voice request's third word (the original's D3). 'throw_reach' throw's reach word, its low
   word from the try (the original's D4). */
void player_methods::cammy_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	cycles(18);
	cammy_cpu_air_throw_try(player, anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, p_negative);
	cycles(p_negative ? 10 : 8);
	if (!p_negative)
	{
		const uint8_t step = player->action_anim_sel >> 1;
		player->action_step = step;
		cycles(50);
		sound_req_variant(step, player, anim_group, loader_facing, third, anim_loader);
		set_low_word(anim_group, 0x4Cu);
		cycles((player->action_phase != ATTACK_PUNCH) ? 30 : 28);
		if (player->action_phase == ATTACK_PUNCH)
		{
			set_low_word(anim_group, 0x4Au);
			cycles(8);
		}
		uint32_t anim_index = player->action_step;
		cycles((player->vel_x == 0u) ? 34 : 32);
		if (player->vel_x != 0u)
		{
			anim_index = (uint8_t)(anim_index + 3u);
			cycles(4);
		}
		cycles(18);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		p_negative = false;
		cycles(4);
	}
	cycles(16);
}

/* The CPU's Cammy's air throw's try: with a throw try asked for, a heavy normal and the ground not near,
   tries throw 2 for a punch, 1 for a kick, and when it takes sets the normal attack state, negative set
   (the low word of D4 from it). 'sound_id' throw box, then the throw sound's word the attempt leaves (the original's
   D1). 'sound_pan' throw sound's pan (the original's D2). 'third' throw sound's third word (the original's D3).
   'throw_reach' throw's reach word (the original's D4). 'anim_record' animation record kept across the attempt (the
   original's A0). 'anim_loader' animation loader kept across the throw sound (the original's A4). */
void cammy_cpu_air_throw_try(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	cycles((player->action_anim_sel != STRENGTH_HEAVY) ? 26 : 24);
	if (player->action_anim_sel != STRENGTH_HEAVY)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	cycles(18);
	bool zero = player_ground_proximity_test_30(player);    /* (the original has a copy of it here) */
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	uint32_t throw_index = 2u;
	cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (player->action_phase != ATTACK_PUNCH)
		throw_index = 1u;
	cycles(26);
	sound_id = player_methods(player).throw_attempt_air_ok(throw_index, sound_pan, third, throw_reach, anim_record, anim_loader, zero, p_negative);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	player->state = PLAYER_NORMAL_ATTACK;
	p_negative = true;
	cycles(40);
}

/* Steps the substate, takes the saved facing (facing_saved; turned round when 'flip') and starts the action
   step's animation of group 'group' (the low word of D1 the group, the low byte of D2 from it): the
   original's copies of it in Cammy's and Fei Long's code. 'anim_group' animation group 'group' in its low word (the
   original's D1). */
static uint32_t turn_anim_start(ram_ptr<struct player> player, uint32_t group, bool flip, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	player->facing = player->facing_saved;
	if (flip)
		player->facing ^= 1u;
	uint32_t anim_index = player->action_step;
	cycles(flip ? 86 : 66);
	bool negative = false;
	set_animation(player, anim_index, group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(anim_group, group);
	return anim_loader;
}

/* Cammy's computer's punch throw's turn: steps the substate, turned round from the saved facing, and animation
   group 0x42 (turn_anim_start). 'anim_group' animation group 0x42 in its low word (the original's D1). */
uint32_t player_methods::cammy_cpu_punch_throw_turn(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record)
{
	return turn_anim_start(player, 0x42u, true, anim_group, loader_facing, anim_record);
}

/* At a frame whose high byte is set, moves the player by it (negated when facing left) and clears it. */
void cpu_anim_nudge_x_hi(ram_ptr<struct player> player)
{
	cycles(((uint8_t)(player->anim_frame >> 8u) == 0u) ? 22 : 20);
	if ((uint8_t)(player->anim_frame >> 8u) == 0u)
	{
		cycles(16);
		return;
	}
	uint16_t step = (uint8_t)(player->anim_frame >> 8u);
	cycles((player->facing != FACING_LEFT) ? 38 : 36);
	if (player->facing == FACING_LEFT)
	{
		step = (uint16_t)(0u - step);
		cycles(4);
	}
	player->pos_x += step;
	player->anim_frame &= 0xFFu;
	cycles(32);
	cycles(16);
}

/* Cammy's computer's kick throw's turn: steps the substate, the saved facing, and animation group 0x44
   (turn_anim_start). 'anim_group' animation group 0x44 in its low word (the original's D1). */
uint32_t player_methods::cammy_cpu_kick_throw_turn(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record)
{
	return turn_anim_start(player, 0x44u, false, anim_group, loader_facing, anim_record);
}

/* Cammy's computer's slide's dust (cammy::projectile_random's for the player): launches a projectile of a
   variant picked at random (the table at 0x0B4C1C), then sets char_select to a random entry of
   cammy_cpu_slide_dust_data. 'rng_taps' the second rng's taps word (the original's D1).
   'launched_variant' launched projectile's variant in its low word (the original's D2). */
uint32_t player_methods::cammy_cpu_slide_dust(uint32_t &launched_variant, uint32_t &new_free_sp, uint32_t &p_object)
{
	uint32_t rng_taps = 0;
	cycles(18);
	bool zero = false;
	uint32_t ignored = 0;
	rng_taps = 0;
	uint32_t random = rng(ignored, zero);
	const uint16_t variant = cpu_characters_cpu_projectile_random_launch_data[(random & 0xEu) / 2u];
	cycles(42);
	{ uint32_t scratch = 0; projectile_launch((uint8_t)variant, player, new_free_sp, p_object); }
	cycles(18);
	random = rng(rng_taps, zero);
	player->char_select = cammy_cpu_slide_dust_data[random & 7u];
	cycles(46);
	set_low_word(launched_variant, variant);
	return rng_taps;
}

/* The CPU's Cammy's Spinning Knuckle (cammy::cpu_dispatch's action phase 4) by its substate (the table at
   0x0B4C46): its start, the takeoff, the landing and the recovery. 'frame_word' animation frame slot (low word first
   the dispatch offset) (the original's D1). 'loader_facing' facing the animation loader leaves (the original's D2).
   'third' sound request's third word (the original's D3). 'anim_loader' animation loader's address (the original's
   A4). */
void cammy_cpu_spinning_knuckle(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, cammy_cpu_spinning_knuckle_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case cammy::KNUCKLE_START:
		anim_loader = cammy(p_player).cpu_spinning_knuckle_start(frame_word, loader_facing, anim_record);
		return;
	case cammy::KNUCKLE_TAKEOFF:
		cammy(p_player).cpu_spinning_knuckle_takeoff(substate, frame_word, anim_record);
		return;
	case cammy::KNUCKLE_LAND:
		cammy(p_player).cpu_spinning_knuckle_land(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case cammy::KNUCKLE_END:
		cammy::cpu_spinning_knuckle_recover(frame_word, loader_facing, third, throw_reach, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(cammy_cpu_spinning_knuckle_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from Cammy's code. 'frame_word' the
   animation's frame word the state's handlers advance and leave (the original's D1). 'loader_facing' the facing the
   animation loader leaves (the original's D2). 'frames_left' the animation's frames left the crouch arm keeps,
   scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low word, scratch elsewhere
   (the original's D4). 'anim_loader' the animation loader entry (the original's A4). */
void cammy_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* The CPU's T. Hawk's Condor Dive's try (zero clear when it starts): in the air, at pos_y 0x38 or more,
   not falling, facing the way it latched, and above the height the gap asks for (0x38 under a gap of
   0x40, 0x48 under 0x80, 0x58 under 0xC0, else 0x68; the low word of D1 that height): the normal attack
   state's special, action phase 4. 'height_word' low word: the height the gap asks for (the original's D1). */
void player_methods::hawk_cpu_condor_dive_try(uint32_t &height_word, bool &p_zero)
{
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state == 0u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((player->pos_y < 0x38u) ? 26 : 24);
	if (player->pos_y < 0x38u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((int16_t)player->vel_y < 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((player->facing_latch != player->facing) ? 34 : 32);
	if (player->facing_latch != player->facing)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	uint16_t height = 0x38u;
	cycles((player->x_gap < 0x40u) ? 38 : 36);
	if (player->x_gap >= 0x40u)
	{
		height = 0x48u;
		cycles((player->x_gap < 0x80u) ? 26 : 24);
		if (player->x_gap >= 0x80u)
		{
			height = 0x58u;
			cycles((player->x_gap < 0xC0u) ? 26 : 24);
			if (player->x_gap >= 0xC0u)
			{
				height = 0x68u;
				cycles(8);
			}
		}
	}
	cycles((height < player->pos_y) ? 22 : 20);
	if (player->pos_y <= height)
	{
		p_zero = true;
		cycles(20);
		set_low_word(height_word, height);
		return;
	}
	player->move_state_B0 = 0u;
	player->state = PLAYER_NORMAL_ATTACK;
	player->cpu_move_mode = 1u;
	player->action_phase = hawk::CPU_CONDOR_DIVE;
	player->cpu_special_active = 1u;
	player->substate = 0u;
	player->state_variant = 0u;
	p_zero = false;
	cycles(132);
	set_low_word(height_word, height);
}

/* The CPU's T. Hawk's jumping attack's start (char_dispatch_d_action's row 13): the jumping punch or kick
   by the action phase (the table at 0x0B51D8), negative clear. 'anim_group' dispatch word, then animation group 0x4A
   or 0x4C (the original's D1). 'third' voice request's third word (the original's D3). */
void hawk_cpu_jump_attack_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint16_t action_phase = player->action_phase;
	set_low_word(anim_group, hawk_cpu_jump_attack_start_table[action_phase / 2u]);
	cycles(52);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		hawk_cpu_jump_punch(player, anim_group, loader_facing, third, anim_record, anim_loader);
		break;
	case ATTACK_KICK:
		player_methods(player).hawk_cpu_jump_kick(anim_group, loader_facing, third, anim_record, anim_loader);
		break;
	default:
		invalid_jump(hawk_cpu_jump_attack_start_table_ADDRESS + (int16_t)anim_group);
	}
	p_negative = false;
	cycles(20);
}

/* T. Hawk's computer's jumping punch's step and animation (the original's three copies of it, one per
   strength): 'still', or moving sideways 'moving' (with 'has_alt', 'alt' when a throw try is asked for
   and 'alt_on_throw_try', or when none is and not), in group 0x4A, with sound variant 'sound_variant'. 'anim_group'
   animation group 0x4A in its low word (the original's D1). 'third' voice request's third word (the original's D3). */
static uint32_t hawk_cpu_jump_punch_animate(ram_ptr<struct player> player, uint32_t still, uint32_t moving, bool has_alt, uint32_t alt, bool alt_on_throw_try, uint8_t sound_variant, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;
	set_low_word(anim_group, 0x4Au);
	uint32_t step = still;
	cycles((player->vel_x == 0u) ? 34 : 32);
	if (player->vel_x != 0u)
	{
		step = moving;
		if (has_alt)
		{
			const bool take_alt = (player->throw_try != 0u) == alt_on_throw_try;
			cycles(take_alt ? 24 : 26);
			if (take_alt)
			{
				step = alt;
				cycles(4);
			}
		}
		else
		{
			cycles(4);
		}
	}
	player->action_step = step;
	cycles(30);
	bool negative = false;
	set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(14);
	sound_req_variant(sound_variant, player, anim_group, loader_facing, third, anim_loader);
	return anim_loader;
}

/* T. Hawk's computer's jumping punch by its strength (the table at 0x0B51E8): the light one step 0 (3
   moving), the medium one 1 (7 moving, 4 with a throw try), the heavy one 2 (6 moving with a throw try,
   else 5). 'anim_group' dispatch word, then animation group 0x4A in its low word (the original's D1). 'third' voice
   request's third word (the original's D3). */
void hawk_cpu_jump_punch(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t strength = player->action_anim_sel;
	set_low_word(anim_group, cpu_action_phase_l_punch_table[strength / 2u]);
	cycles(40);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		anim_loader = hawk_cpu_jump_punch_animate(player, 0u, 3u, false, 0u, false, 0u, anim_group, loader_facing, third, anim_record);
		return;
	case STRENGTH_MEDIUM:
		anim_loader = hawk_cpu_jump_punch_animate(player, 1u, 7u, true, 4u, true, 1u, anim_group, loader_facing, third, anim_record);
		return;
	case STRENGTH_HEAVY:
		anim_loader = hawk_cpu_jump_punch_animate(player, 2u, 6u, true, 5u, false, 2u, anim_group, loader_facing, third, anim_record);
		return;
	default:
		invalid_jump(cpu_action_phase_l_punch_table_ADDRESS + (int16_t)anim_group);
	}
}

/* T. Hawk's computer's jumping kick: its step from the strength (its sound variant requested) and its
   animation (3 more while moving sideways) of group 0x4C. 'anim_group' animation group 0x4C in its low word (the
   original's D1). 'third' voice request's third word (the original's D3). */
void player_methods::hawk_cpu_jump_kick(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const uint8_t step = player->action_anim_sel >> 1;
	player->action_step = step;
	cycles(50);
	sound_req_variant(step, player, anim_group, loader_facing, third, anim_loader);
	set_low_word(anim_group, 0x4Cu);
	uint32_t anim_index = player->action_step;
	cycles((player->vel_x == 0u) ? 42 : 40);
	if (player->vel_x != 0u)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	cycles(18);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
	cycles(20);
}

/* A copy of move_integrate (the same C, at its own addresses): reached from T. Hawk's code. */
void player_methods::move_integrate_b5_a66(void)
{
	move_integrate();
}

/* The CPU's T. Hawk's Condor Dive (hawk_cpu_dispatch's action phase 4) by its substate (the table at
   0x0B5AA4): its start, the wait, the dive, the slide and the bounce. 'frame_word' animation frame slot (low word
   first the dispatch offset) (the original's D1). 'loader_facing' facing the animation loader leaves (the original's
   D2). 'third' sound request's third word (the original's D3). */
void hawk_cpu_condor_dive(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, hawk_cpu_condor_dive_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case hawk::CD_START:
		hawk(p_player).cpu_condor_dive_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case hawk::CD_WAIT:
		hawk(p_player).cpu_condor_dive_wait(frame_word, anim_record);
		return;
	case hawk::CD_DIVE:
		hawk(p_player).cpu_condor_dive_dive(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case hawk::CD_SLIDE:
		hawk::cpu_condor_dive_slide(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case hawk::CD_BOUNCE:
		hawk::cpu_condor_dive_bounce(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(hawk_cpu_condor_dive_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from T. Hawk's code. 'frame_word' animation
   frame slot the neutral pick leaves (the original's D1). 'loader_facing' facing the animation loader leaves (the
   original's D2). */
void hawk_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

/* The CPU's Fei Long's jumping attack's start (char_dispatch_d_action's row 14): the air throw's try
   (fei_cpu_air_throw_try; negative set when it throws), else its step from the strength (its sound variant
   requested) and its animation (3 more while moving sideways) of group 0x4C (0x4A for a punch), negative
   clear. The low word of D4 from the try. 'anim_group' animation group 0x4C (0x4A for a punch) in its low word (the
   original's D1). 'third' voice request's third word (the original's D3). 'throw_reach' throw's reach word, its low
   word from the try (the original's D4). */
void player_methods::fei_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	cycles(18);
	fei_cpu_air_throw_try(anim_group, loader_facing, third, throw_reach, anim_record, anim_loader, p_negative);
	cycles(p_negative ? 10 : 8);
	if (!p_negative)
	{
		const uint8_t step = player->action_anim_sel >> 1;
		player->action_step = step;
		cycles(50);
		sound_req_variant(step, player, anim_group, loader_facing, third, anim_loader);
		set_low_word(anim_group, 0x4Cu);
		cycles((player->action_phase != ATTACK_PUNCH) ? 30 : 28);
		if (player->action_phase == ATTACK_PUNCH)
		{
			set_low_word(anim_group, 0x4Au);
			cycles(8);
		}
		uint32_t anim_index = player->action_step;
		cycles((player->vel_x == 0u) ? 34 : 32);
		if (player->vel_x != 0u)
		{
			anim_index = (uint8_t)(anim_index + 3u);
			cycles(4);
		}
		cycles(18);
		set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		p_negative = false;
		cycles(4);
	}
	cycles(16);
}

/* The CPU's Fei Long's air throw's try: a jumping heavy punch with a throw try asked for and the ground
   not near (fei_cpu_near_ground) tries throw 2, and when it takes sets the normal attack state,
   negative set (the low word of D4 from it). 'sound_id' throw box, then the throw sound's word the attempt leaves
   (the original's D1). 'sound_pan' throw sound's pan (the original's D2). 'third' throw sound's third word (the
   original's D3). 'throw_reach' throw's reach word (the original's D4). 'anim_record' animation record kept across
   the attempt (the original's A0). */
void player_methods::fei_cpu_air_throw_try(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, bool &p_negative)
{
	cycles((player->throw_try == 0u) ? 22 : 20);
	if (player->throw_try == 0u)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (player->action_phase != ATTACK_PUNCH)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	cycles((player->action_anim_sel != STRENGTH_HEAVY) ? 26 : 24);
	if (player->action_anim_sel != STRENGTH_HEAVY)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	cycles(18);
	bool zero = fei_cpu_near_ground();
	cycles(zero ? 10 : 8);
	if (zero)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	uint32_t throw_index = 2u;
	cycles(26);
	sound_id = throw_attempt_air_ok(throw_index, sound_pan, third, throw_reach, anim_record, kept_pointer, zero, p_negative);
	cycles(zero ? 10 : 12);
	if (zero)
	{
		p_negative = false;
		cycles(24);
		return;
	}
	player->state = PLAYER_NORMAL_ATTACK;
	p_negative = true;
	cycles(40);
}

/* Says (true, the original's zero flag) whether the player is near the ground for an air throw: its
   height over the 0x28 floor line under 0x50 when falling, under 0x40 when rising. */
bool player_methods::fei_cpu_near_ground(void)
{
	const uint16_t height = (uint16_t)(player->pos_y - 0x28u);
	cycles((int16_t)player->vel_y < 0 ? 42 : 40);
	if ((int16_t)player->vel_y < 0)
	{
		cycles((height < 0x50u) ? 18 : 16);
		cycles(20);
		return height < 0x50u;
	}
	cycles((height < 0x40u) ? 18 : 16);
	if (height < 0x40u)
	{
		cycles(20);
		return true;
	}
	cycles(10);
	cycles(20);
	return false;
}

/* Steps the substate, takes the saved facing (facing_saved; turned round when 'flip') and starts the action
   step's animation of group 'group' (D1 the group as the animation leaves it, the low byte of D2 from it):
   the original's copies of it in Fei Long's and Dee Jay's code. 'anim_group' animation group 'group' (the original's
   D1). */
static void turn_anim_start_group_from_anim(ram_ptr<struct player> player, uint32_t group, bool flip, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->facing = player->facing_saved;
	if (flip)
		player->facing ^= 1u;
	uint32_t anim_index = player->action_step;
	anim_group = group;
	cycles(flip ? 82 : 62);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* Fei Long's computer's punch throw's turn: steps the substate, turned round from the saved facing, and animation
   group 0x42 (turn_anim_start_group_from_anim). 'anim_group' animation group 0x42 (the original's D1). */
void player_methods::fei_cpu_punch_throw_turn(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	turn_anim_start_group_from_anim(player, 0x42u, true, anim_group, loader_facing, anim_record, anim_loader);
}

/* Fei Long's computer's kick throw's turn: steps the substate, turned round from the saved facing, and animation
   group 0x44 (turn_anim_start). 'anim_group' animation group 0x44 in its low word (the original's D1). */
uint32_t player_methods::fei_cpu_kick_throw_turn(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record)
{
	return turn_anim_start(player, 0x44u, true, anim_group, loader_facing, anim_record);
}

/* The CPU's Fei Long's Rekku Kyaku (fei_cpu_dispatch's action phase 4) by its substate (the table at
   0x0B656C): its start, the takeoff, the rise, the fall and the recovery. 'frame_word' animation frame slot (low
   word first the dispatch offset) (the original's D1). 'loader_facing' facing the animation loader leaves (the
   original's D2). 'third' sound request's third word (the original's D3). 'anim_loader' animation loader's address
   (the original's A4). */
void fei_cpu_rekku_kyaku(uint16_t move, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((move & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, fei_cpu_rekku_kyaku_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case fei::REKKU_START:
		anim_loader = fei(p_player).cpu_rekku_kyaku_start(frame_word, loader_facing, anim_record);
		return;
	case fei::REKKU_TAKEOFF:
		fei(p_player).cpu_rekku_kyaku_takeoff(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case fei::REKKU_RISE:
		fei(p_player).rekku_kyaku_rise(frame_word, anim_record);
		return;
	case fei::REKKU_FALL:
		fei(p_player).rekku_kyaku_fall(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case fei::REKKU_RECOVER:
		fei::cpu_advance_or_pick(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(fei_cpu_rekku_kyaku_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from Fei Long's code. 'frame_word'
   animation frame slot the neutral pick leaves (the original's D1). 'loader_facing' facing the animation loader
   leaves, handed back (the original's D2). */
uint32_t fei_cpu_neutral_pick(uint32_t &frame_word, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_loader, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	uint32_t loader_facing = 0;
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
	return loader_facing;
}

/* The CPU's Dee Jay's jumping attack's start (char_dispatch_d_action's row 15): the jumping punch or kick
   by the action phase (the table at 0x0B6D46; D0's high byte the row). 'anim_group' dispatch word, then animation
   group 0x4A or 0x4C (the original's D1). 'third' voice request's third word (the original's D3). */
void deejay_cpu_jump_attack_start(uint16_t char_x4, ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint16_t action_phase = (uint16_t)((char_x4 & ~0xFFu) | player->action_phase);
	set_low_word(anim_group, deejay_cpu_jump_attack_start_table[action_phase / 2u]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		deejay_cpu_jump_punch(action_phase, player, anim_group, loader_facing, third, anim_record, anim_loader, p_negative);
		return;
	case ATTACK_KICK:
		deejay_cpu_jump_kick(action_phase, player, anim_group, loader_facing, third, anim_record, anim_loader, p_negative);
		return;
	default:
		invalid_jump(deejay_cpu_jump_attack_start_table_ADDRESS + (int16_t)anim_group);
	}
}

/* Dee Jay's computer's jumping punch by its strength (the table at 0x0B6D5A; D0's high byte the row):
   animation 0, 1 or 2 (3, 4 or 5 moving sideways) of group 0x4A with the strength's sound variant;
   negative clear. 'anim_group' dispatch word, then animation group 0x4A (the original's D1). 'third' voice request's
   third word (the original's D3). */
void deejay_cpu_jump_punch(uint16_t action_phase, ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint32_t strength = (action_phase & ~0xFFu) | player->action_anim_sel;
	uint32_t dispatch_word = anim_group;
	set_low_word(dispatch_word, deejay_cpu_jump_punch_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		anim_loader = cpu_jump_normal_animate(player, 0x4Au, 0u, 3u, 0u, dispatch_word, loader_facing, third, anim_record);
		break;
	case STRENGTH_MEDIUM:
		anim_loader = cpu_jump_normal_animate(player, 0x4Au, 1u, 4u, 1u, dispatch_word, loader_facing, third, anim_record);
		break;
	case STRENGTH_HEAVY:
		anim_loader = cpu_jump_normal_animate(player, 0x4Au, 2u, 5u, 2u, dispatch_word, loader_facing, third, anim_record);
		break;
	default:
		invalid_jump(deejay_cpu_jump_punch_table_ADDRESS + (int16_t)dispatch_word);
	}
	p_negative = false;
	cycles(20);
	anim_group = dispatch_word;
}

/* Dee Jay's computer's jumping kick by its strength (the table at 0x0B6DB8; D0's high byte the row): the
   light one animation 0 (3 moving, 6 with the air special pending), the medium one 1 (4 moving), the
   heavy one 2 (5 moving), of group 0x4C with the strength's sound variant; negative clear. 'anim_group' dispatch
   word, then animation group 0x4C (the original's D1). 'third' voice request's third word (the original's D3). */
void deejay_cpu_jump_kick(uint16_t action_phase, ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	const uint32_t strength = (action_phase & ~0xFFu) | player->action_anim_sel;
	uint32_t dispatch_word = anim_group;
	set_low_word(dispatch_word, deejay_cpu_jump_kick_table[strength / 2u]);
	cycles(48);
	switch (strength)
	{
	case STRENGTH_LIGHT:
		anim_loader = cpu_jump_kick_special(player, 0x4Cu, 0u, 3u, 6u, 0u, dispatch_word, loader_facing, third, anim_record);
		break;
	case STRENGTH_MEDIUM:
		anim_loader = cpu_jump_normal_animate(player, 0x4Cu, 1u, 4u, 1u, dispatch_word, loader_facing, third, anim_record);
		break;
	case STRENGTH_HEAVY:
		anim_loader = cpu_jump_normal_animate(player, 0x4Cu, 2u, 5u, 2u, dispatch_word, loader_facing, third, anim_record);
		break;
	default:
		invalid_jump(deejay_cpu_jump_kick_table_ADDRESS + (int16_t)dispatch_word);
	}
	p_negative = false;
	cycles(20);
	anim_group = dispatch_word;
}

/* Dee Jay's computer's punch throw's turn: steps the substate, the saved facing, and animation group 0x42
   (turn_anim_start_group_from_anim). 'anim_group' animation group 0x42 (the original's D1). */
void player_methods::deejay_cpu_punch_throw_turn(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	turn_anim_start_group_from_anim(player, 0x42u, false, anim_group, loader_facing, anim_record, anim_loader);
}

/* Dee Jay's computer's kick throw's turn: steps the substate, turned round from the saved facing, and animation
   group 0x44 (turn_anim_start_group_from_anim). 'anim_group' animation group 0x44 (the original's D1). */
void player_methods::deejay_cpu_kick_throw_turn(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	turn_anim_start_group_from_anim(player, 0x44u, true, anim_group, loader_facing, anim_record, anim_loader);
}

/* The CPU's Dee Jay's Machine Gun Upper (deejay_cpu_dispatch's action phase 4): with his life as it was
   (life_backup) and no hit landed, clears the hit freeze; then by its substate (the table at 0x0B7806):
   its start, the punching and the recovery. 'frame_word' life, then the animation frame slot (low word first the
   dispatch offset) (the original's D1). */
void deejay_cpu_machine_gun_upper(uint16_t phase, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	set_low_word(frame_word, p_player->life);
	cycles((uint16_t)frame_word != p_player->life_backup ? 34 : 32);
	if ((uint16_t)frame_word == p_player->life_backup)
	{
		cycles((p_player->hit_landed != 0u) ? 22 : 20);
		if (p_player->hit_landed == 0u)
		{
			p_player->hitfreeze_counter = 0u;
			cycles(16);
		}
	}
	const uint16_t substate = (uint16_t)((phase & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, deejay_cpu_machine_gun_upper_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case deejay::UPPER_START:
		anim_loader = deejay(p_player).cpu_machine_gun_upper_start(frame_word, loader_facing, anim_record);
		break;
	case deejay::UPPER_PUNCHING:
		deejay(p_player).cpu_machine_gun_upper_punching(frame_word, loader_facing, third, anim_record, anim_loader);
		break;
	case deejay::UPPER_RECOVER:
		deejay::cpu_advance_or_pick(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		break;
	default:
		invalid_jump(deejay_cpu_machine_gun_upper_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A copy of cpu_neutral_pick (the same C, at its own addresses): reached from Dee Jay's code. 'frame_word' animation
   frame slot the neutral pick leaves (the original's D1). 'loader_facing' facing the animation loader leaves (the
   original's D2). */
void deejay_cpu_neutral_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &push_scratch, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cpu_neutral_pick(frame_word, loader_facing, push_scratch, overlap_flag, anim_loader, anim_record, p_player);
}

namespace
{
/* the CPU's Akuma's special moves (action_phase, while cpu_move_mode is set) */
enum : uint8_t { AKUMA_CPU_GOU_HADOUKEN = 0, AKUMA_CPU_TATSUMAKI = 2, AKUMA_CPU_GOSHORYUKEN = 4, AKUMA_CPU_AIR_TATSUMAKI = 6, AKUMA_CPU_AIR_HADOUKEN = 8, AKUMA_CPU_ASHURA_SENKU = 0xA };
}

/* The CPU's Akuma's air fireball's try (zero clear when it starts): no object of his out, in the air at
   pos_y 0x48 or more, not falling, facing the way it latched, at a gap of 0x70 or more, and above the
   height the gap asks for (0x50 under 0x90, 0x54 under 0xB0, 0x58 under 0xD0, else 0x5C; the low word of
   D1 that height): the normal attack state's special, action phase 8. 'height_word' low word: the height the gap
   asks for (the original's D1). */
void player_methods::akuma_cpu_air_hadouken_try(uint32_t &height_word, bool &p_zero)
{
	cycles((player->owned_object_ptr != 0u) ? 22 : 20);
	if (player->owned_object_ptr != 0u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((player->owned_object2_ptr != 0u) ? 22 : 20);
	if (player->owned_object2_ptr != 0u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((player->air_state == 0u) ? 22 : 20);
	if (player->air_state == 0u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((player->pos_y < 0x48u) ? 26 : 24);
	if (player->pos_y < 0x48u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((int16_t)player->vel_y < 0 ? 22 : 20);
	if ((int16_t)player->vel_y < 0)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((player->facing_latch != player->facing) ? 34 : 32);
	if (player->facing_latch != player->facing)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	cycles((player->x_gap < 0x70u) ? 30 : 28);
	if (player->x_gap < 0x70u)
	{
		p_zero = true;
		cycles(20);
		return;
	}
	uint16_t height = 0x50u;
	cycles((player->x_gap < 0x90u) ? 26 : 24);
	if (player->x_gap >= 0x90u)
	{
		height = 0x54u;
		cycles((player->x_gap < 0xB0u) ? 26 : 24);
		if (player->x_gap >= 0xB0u)
		{
			height = 0x58u;
			cycles((player->x_gap < 0xD0u) ? 26 : 24);
			if (player->x_gap >= 0xD0u)
			{
				height = 0x5Cu;
				cycles(8);
			}
		}
	}
	cycles((height < player->pos_y) ? 22 : 20);
	if (player->pos_y <= height)
	{
		p_zero = true;
		cycles(20);
		set_low_word(height_word, height);
		return;
	}
	cycles(10);
	player->state = PLAYER_NORMAL_ATTACK;
	player->cpu_move_mode = 1u;
	player->action_phase = AKUMA_CPU_AIR_HADOUKEN;
	player->substate = 0u;
	player->state_variant = 0u;
	p_zero = false;
	cycles(100);
	set_low_word(height_word, height);
}

/* The computer's Akuma's entrance's first step: steps the entrance on, a timer of 0x78 (the high byte of
   speed_select_timer), the player off the screen, and spawns the entrance's two pieces (OBJ_CPU_ENTRANCE_9A):
   variant 1 at the player's place facing its way, and one owned by the player. Hands back the last piece
   allocated. */
ram_ptr<struct object> player_methods::akuma_cpu_entrance_spawn_pair(ram_ptr<struct object> object)
{
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0;

	player->cpu_state.entrance_step += 2u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x7800u;
	player->onscreen = 0u;
	cycles(66);
	ignored = obj8_alloc(ignored_2, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_CPU_ENTRANCE_9A;
		object->variant = 1u;
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		cycles(126);
		ignored = obj8_alloc(ignored_2, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_CPU_ENTRANCE_9A;
			object->owner = address_of(player);
			cycles(44);
		}
	}
	cycles(16);
	return object;
}

/* The computer's Akuma's entrance's wait: counts the timer (the high byte of speed_select_timer) down and steps
   the entrance on as it runs out. */
void player_methods::akuma_cpu_entrance_timer(void)
{
	const uint8_t count = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((count - 1u & 0xFFu) << 8u);
	cycles((count != 1u) ? 26 : 24);
	if (count != 1u)
	{
		cycles(16);
		return;
	}
	player->cpu_state.entrance_step += 2u;
	cycles(32);
}

namespace
{
/* the CPU entrance's walk's steps (cpu_state.walk_step) */
enum : uint8_t { ENTRANCE_WALK_START = 0, ENTRANCE_WALK_IN = 2, ENTRANCE_WALK_WAIT = 4, ENTRANCE_WALK_END = 6 };
}

/* The computer's Akuma's entrance's walk by its step (the table at 0x0B7A20): its start, the walk in, the wait
   and the end. 'anim_group' the walk step's dispatch word, then the started animation's group (the original's D1).
   'loader_facing' the facing the animation loader leaves (the original's D2). 'walk_pan' the walk sound's pan the
   start leaves (the original's D3). 'anim_loader' the animation loader entry (the original's A4). */
void akuma_cpu_entrance_walk(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &walk_pan, uint32_t &anim_loader)
{
	const uint8_t walk_step = player->cpu_state.walk_step;
	set_low_word(anim_group, cpu_state_e1_dispatch_table[walk_step / 2u]);
	cycles(40);
	switch (walk_step)
	{
	case ENTRANCE_WALK_START:
		anim_group = player_methods(player).akuma_cpu_entrance_walk_start(loader_facing, walk_pan, anim_loader);
		return;
	case ENTRANCE_WALK_IN:
		player_methods(player).akuma_cpu_entrance_walk_in(anim_group, loader_facing, anim_loader);
		return;
	case ENTRANCE_WALK_WAIT:
		player_methods(player).akuma_cpu_entrance_walk_wait();
		return;
	case ENTRANCE_WALK_END:
		player_methods(player).akuma_cpu_entrance_walk_end();
		return;
	default:
		invalid_jump(cpu_state_e1_dispatch_table_ADDRESS + (int16_t)anim_group);
	}
}

/* The entrance's walk's start: steps on, the sprite trails on, the camera held; remembers the player's
   facing and x, and puts it at 0x1A0 facing right (at 0x360 facing left when it faced right), walking in
   at 0xA00 slowing by 0x38 (mirrored when facing left), with the walk's sound 0x190018F (pan 0xA0), on
   the screen, and animation 1 of group 0x58. 'anim_group' walk sound's word, then animation group 0x58 in its low
   word (the original's D1). 'loader_facing' walk sound's pan, then the facing the animation loader leaves (the
   original's D2). 'walk_pan' walk sound's third word (0xA0 in its low word) (the original's D3). 'anim_loader'
   animation loader's address, kept across the sound (the original's A4). */
uint32_t player_methods::akuma_cpu_entrance_walk_start(uint32_t &loader_facing, uint32_t &walk_pan, uint32_t &anim_loader)
{
	uint32_t anim_group = 0;
	player->cpu_state.walk_step += 2u;
	player->sprite_trails = 1u;
	camera_hold = 1u;
	player->cpu_state.home_facing = player->facing;
	player->cpu_state.home_x = player->pos_x;
	player->pos_x = 0x1A0;
	player->facing = FACING_RIGHT;
	cycles((player->cpu_state.home_facing == FACING_LEFT) ? 142 : 140);
	if (player->cpu_state.home_facing != FACING_LEFT)
	{
		player->facing = FACING_LEFT;
		player->pos_x = 0x360;
		cycles(32);
	}
	player->vel_x = 0xA00;
	player->vel_y = 0;
	player->accel_x = 0x38;
	player->accel_y = 0;
	cycles((player->facing != FACING_LEFT) ? 86 : 84);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		player->accel_x = 0u - player->accel_x;
		cycles(32);
	}
	anim_group = 0x190018Fu;
	set_low_word(walk_pan, 0xA0u);
	cycles(38);
	sound_req_by_facing(player, anim_group, loader_facing, walk_pan, anim_loader);
	player->onscreen = 1u;
	set_low_word(anim_group, 0x58u);
	uint32_t anim_index = 1u, ignored = 0;
	cycles(38);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, ignored, anim_loader, negative);
	return anim_group;
}

/* The entrance's walk in: with friction, until past its mark (0x88 into the screen walking left, 0xD8
   walking right), then steps on, the sprite trails off, a wait of 0x1E (the high byte of
   speed_select_timer) and animation 2 of group 0 (the low word of D1 the group, the low byte of D2 from
   it). 'group_word' low word: the animation's group (the original's D1). 'loader_facing' low byte: the facing the
   loader leaves (the original's D2). 'anim_loader' the loader's address (the original's A4). */
void player_methods::akuma_cpu_entrance_walk_in(uint32_t &group_word, uint32_t &loader_facing, uint32_t &anim_loader)
{
	cycles(18);
	apply_friction(player);
	cycles((player->facing == FACING_LEFT) ? 22 : 20);
	if (player->facing == FACING_LEFT)
	{
		const uint16_t mark = (uint16_t)(screen_x + 0x88u);
		cycles((mark < player->pos_x) ? 42 : 40);
		if (mark < player->pos_x)
		{
			cycles(16);
			return;
		}
		player->cpu_state.walk_step += 2u;
		cycles(16);
	}
	else
	{
		const uint16_t mark = (uint16_t)(screen_x + 0xD8u);
		cycles((player->pos_x <= mark) ? 42 : 40);
		if (player->pos_x <= mark)
		{
			cycles(16);
			return;
		}
		player->cpu_state.walk_step += 2u;
		cycles(26);
	}
	player->sprite_trails = 0u;
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | 0x1E00u;
	uint32_t group = 0u, anim_index = 2u, ignored = 0;
	cycles(58);
	bool negative = false;
	set_animation(player, anim_index, group, loader_facing, ignored, anim_loader, negative);
	set_low_word(group_word, group);
}

/* The entrance's wait: counts the high byte of speed_select_timer down, and as it runs out moves the
   round's intro on (phase 2) and steps on. */
void player_methods::akuma_cpu_entrance_walk_wait(void)
{
	const uint8_t count = (uint8_t)(player->speed_select_timer >> 8u);
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((count - 1u & 0xFFu) << 8u);
	cycles((count != 1u) ? 26 : 24);
	if (count != 1u)
	{
		cycles(16);
		return;
	}
	round_intro_phase = 2u;
	player->cpu_state.walk_step += 2u;
	cycles(48);
}

/* The entrance's walk's end: at the round's intro phase 3, steps the entrance on, the walk back to its
   start, the player back at its remembered facing and x, and the camera free. */
void player_methods::akuma_cpu_entrance_walk_end(void)
{
	const uint8_t intro_phase = round_intro_phase;
	cycles((intro_phase != 3u) ? 26 : 24);
	if (intro_phase == 3u)
	{
		player->cpu_state.entrance_step += 2u;
		player->cpu_state.walk_step = 0u;
		player->facing = player->cpu_state.home_facing;
		player->pos_x = player->cpu_state.home_x;
		camera_hold = 0u;
		cycles(88);
	}
	cycles(16);
}

/* The computer's Akuma's entrance's effect: steps the entrance on and spawns its effect (OBJ_CPU_ENTRANCE_6D at the
   player, owned by it, remembered as the entrance's object), a timer of 0x1C0 (0xC0 outside Japan,
   region set) in speed_select_timer, and animation 0 of group 0x56 (the low word of D1 the group, the low
   byte of D2 from it; p_object the A4 the animation leaves, from 0). 'anim_group' animation group 0x56 in its low
   word (the original's D1). 'loader_facing' facing the animation loader leaves, in its low byte (the original's D2). */
void player_methods::akuma_cpu_entrance_effect(uint32_t &anim_group, uint32_t &loader_facing, ram_ref<struct object> p_object)
{
	uint32_t facing_copy = loader_facing, ignored = 0, ignored_2 = 0;
	ram_ptr<struct object> object = p_object;

	player->cpu_state.entrance_step += 2u;
	cycles(34);
	bool none_free = false;
	ignored = obj8_alloc(ignored_2, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_CPU_ENTRANCE_6D;
		object->owner = address_of(player);
		object->pos_x = player->pos_x;
		object->pos_y = player->pos_y;
		object->facing = player->facing;
		object->obj_work_80 = 0u;
		object->variant = 0u;
		player->cpu_state.entrance_object = address_of(object);
		cycles(148);
	}
	player->speed_select_timer = 0x1C0u;
	const uint16_t overseas = region;
	cycles((overseas == 0u) ? 38 : 36);
	if (overseas != 0u)
	{
		player->speed_select_timer = 0xC0u;
		cycles(16);
	}
	uint32_t anim_index = 0u, group = 0x56u, new_loader = 0;
	cycles(22);
	bool negative = false;
	set_animation(player, anim_index, group, facing_copy, ignored_2, new_loader, negative);
	set_low_word(anim_group, group);
	set_low_byte(loader_facing, facing_copy);
	p_object = pointer_to(new_loader);
}

/* The computer's Akuma's entrance's cue: counts speed_select_timer down, and as it runs out steps the entrance on,
   tells the entrance's object (its byte 0x80) and restarts animation 1 of group 2 (the low word of D1 the
   group, the low byte of D2 from it). 'anim_group' the started animation's group (the original's D1).
   'loader_facing' the facing the animation loader leaves (the original's D2). 'anim_loader' the animation loader
   entry (the original's A4). */
void player_methods::akuma_cpu_entrance_cue(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_loader)
{
	const uint16_t count = player->speed_select_timer;
	player->speed_select_timer = count - 1u;
	cycles((count != 1u) ? 26 : 24);
	if (count != 1u)
	{
		cycles(16);
		return;
	}
	player->cpu_state.entrance_step += 2u;
	mem_write8((int16_t)player->cpu_state.entrance_object + 0x80u, 1u);
	uint32_t facing_copy = loader_facing, group = 2u, ignored = 0;
	cycles(66);
	anim_loader = set_animation_reset(1u, player, group, facing_copy, ignored);
	set_low_word(anim_group, group);
	set_low_byte(loader_facing, facing_copy);
}

/* The CPU's Akuma's attacks: with cpu_move_mode clear a normal by the action mode (standing or crouching,
   the table at 0x0B7BC0), else a special move by the action phase (the table at 0x0B7FB6). 'frame_word' animation
   frame slot (low word first the dispatch offset) (the original's D1). */
void akuma_cpu_attack(uint16_t char_x4, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	cycles((p_player->cpu_move_mode != 0u) ? 22 : 24);
	if (p_player->cpu_move_mode == 0u)
	{
		const uint16_t action_mode = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_mode);
		set_low_word(frame_word, akuma_cpu_attack_table[(int16_t)action_mode / 2]);
		cycles(40);
		switch (action_mode)
		{
		case ACTION_STAND:
			akuma_cpu_stand(action_mode, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
			return;
		case ACTION_CROUCH:
			akuma_cpu_crouch(action_mode, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
			return;
		default:
			invalid_jump(akuma_cpu_attack_table_ADDRESS + (int16_t)frame_word);
		}
	}
	const uint16_t special = (uint16_t)((char_x4 & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, akuma_cpu_attack_table_2[(int16_t)special / 2]);
	cycles(40);
	switch (special)
	{
	case AKUMA_CPU_ASHURA_SENKU:
		akuma::cpu_ashura_senku(special, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	case AKUMA_CPU_GOU_HADOUKEN:
		akuma_cpu_gou_hadouken(special, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	case AKUMA_CPU_AIR_HADOUKEN:
		akuma_cpu_air_hadouken(special, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	case AKUMA_CPU_GOSHORYUKEN:
		akuma_cpu_goshoryuken(special, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	case AKUMA_CPU_AIR_TATSUMAKI:
		akuma_cpu_air_tatsumaki(special, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	case AKUMA_CPU_TATSUMAKI:
		akuma_cpu_tatsumaki(special, frame_word, sound_pan, third, throw_reach, anim_record, kept_pointer, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_attack_table_2_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Akuma's standing normal by its action phase (the table at 0x0B7BD0): a punch or a kick. 'frame_word'
   animation frame slot (low word first the dispatch offset) (the original's D1). */
void akuma_cpu_stand(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t action_phase = (uint16_t)((action_mode & ~0xFFu) | p_player->action_phase);
	set_low_word(frame_word, akuma_cpu_stand_table[(int16_t)action_phase / 2]);
	cycles(40);
	switch (action_phase)
	{
	case ATTACK_PUNCH:
		akuma::cpu_punch(action_phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case ATTACK_KICK:
		akuma::cpu_kick(action_phase, frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_stand_table_ADDRESS + (int16_t)frame_word);
	}
}

/* A throw's turn: steps the substate, turned round from the saved facing (facing_saved flipped), and the
   action step's animation of group 0x40 (0x42 for a kick; the low word of D1 the group, the low byte of D2
   from it). 'anim_group' animation group 0x40 (0x42 for a kick) in its low word (the original's D1). */
uint32_t player_turn_flip_start(ram_ptr<struct player> player, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record)
{
	uint32_t anim_loader = 0;

	player->substate += 2u;
	player->facing = player->facing_saved;
	player->facing ^= 1u;
	uint32_t group = 0x40u;
	cycles((player->action_phase == ATTACK_PUNCH) ? 86 : 84);
	if (player->action_phase != ATTACK_PUNCH)
	{
		group = 0x42u;
		cycles(8);
	}
	uint32_t anim_index = player->action_step;
	cycles(22);
	bool negative = false;
	set_animation(player, anim_index, group, loader_facing, anim_record, anim_loader, negative);
	set_low_word(anim_group, group);
	return anim_loader;
}

/* The CPU's Akuma's throw's hit: throw_hit_apply with sound 0x14D0077. 'work' frame slot, then the throw sound's
   word, then the facing handed to the hit (the original's D1). 'hit_class' sound pan, then the hit class handed to
   the hit (the original's D2). 'third' sound request's third word (0x80 in its low word) (the original's D3).
   'anim_record' animation record the advance goes on to (the original's A0). 'anim_loader' animation loader's
   address (the original's A4). */
void player_methods::akuma_cpu_throw_hit(uint32_t &work, uint32_t &hit_class, uint32_t &third, uint32_t &damage, uint32_t &anim_record, uint32_t &anim_loader)
{
	throw_hit_apply(player, 0x14D0077u, work, hit_class, third, damage, anim_record, anim_loader);
}

/* The CPU's Akuma's crouching normal by its substate (the table at 0x0B7E92): its start, then the
   animation. 'frame_word' animation frame slot (low word first the dispatch offset) (the original's D1).
   'frames_left' animation's frames left the crouch keeps (the original's D3). 'anim_record' animation record pointer
   handed on (the original's A0). */
void akuma_cpu_crouch(uint16_t action_mode, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((action_mode & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_crouch_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case CPU_CROUCH_ANIMATE:
		akuma::cpu_normal_animate(frame_word, loader_facing, frames_left, overlap_flag, anim_record, anim_loader, p_player);
		return;
	case CPU_CROUCH_START:
		akuma(p_player).cpu_crouch_start(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	default:
		invalid_jump(akuma_cpu_crouch_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Akuma's jumping attack's start (char_dispatch_d_action's row 16): its step from the strength
   (one more while moving sideways), in animation group 0x48 (0x4A for a kick), with its voice requested
   twice (the original's own repeat). With the air special pending, a kick (the pending cleared) high
   enough (pos_y 0x38 or more) turns into the air Tatsumaki (the original then tests the punch and the
   height again, in vain; a punch there would be the air Gou Hadouken): the normal attack state's special,
   negative set. 'anim_group' animation group word handed to set_animation (the original's D1). 'third' third
   sound-request word handed on (the original's D3). */
void player_methods::akuma_cpu_jump_attack_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader, bool &p_negative)
{
	/* the attack's group, animation and its voice, twice */
	auto animate = [&]() {
		set_low_word(anim_group, 0x48u);
		cycles((player->action_phase == ATTACK_PUNCH) ? 30 : 28);
		if (player->action_phase != ATTACK_PUNCH)
		{
			set_low_word(anim_group, 0x4Au);
			cycles(8);
		}
		uint32_t step = player->action_step;
		cycles(30);
		set_animation(player, step, anim_group, loader_facing, anim_record, anim_loader, p_negative);
		cycles(38);
		sound_req_variant(player->action_anim_sel >> 1, player, anim_group, loader_facing, third, anim_loader);
		cycles(42);
		sound_req_variant(player->action_anim_sel >> 1, player, anim_group, loader_facing, third, anim_loader);
		p_negative = false;
		cycles(20);
	};

	player->action_mode = ACTION_JUMP;
	player->action_step = player->action_anim_sel;
	cycles((player->vel_x == 0u) ? 58 : 56);
	if (player->vel_x != 0u)
	{
		player->action_step++;
		cycles(16);
	}
	cycles((player->cpu_air_special_pending == 0u) ? 22 : 24);
	if (player->cpu_air_special_pending == 0u)
	{
		animate();
		return;
	}
	cycles((player->action_phase != ATTACK_PUNCH) ? 22 : 20);
	if (player->action_phase == ATTACK_PUNCH)
	{
		animate();
		return;
	}
	player->cpu_air_special_pending = 0u;
	cycles((player->pos_y < 0x38u) ? 42 : 40);
	if (player->pos_y < 0x38u)
	{
		animate();
		return;
	}
	cycles((player->action_phase == ATTACK_PUNCH) ? 22 : 20);
	if (player->action_phase == ATTACK_PUNCH)
	{
		player->state = PLAYER_NORMAL_ATTACK;
		player->cpu_move_mode = 1u;
		player->action_phase = AKUMA_CPU_AIR_HADOUKEN;
		player->substate = 0u;
		player->state_variant = 0u;
		cycles(100);
		p_negative = true;
		return;
	}
	cycles((player->pos_y < 0x38u) ? 26 : 24);
	if (player->pos_y < 0x38u)
	{
		animate();
		return;
	}
	player->cpu_special_active = 1u;
	player->state = PLAYER_NORMAL_ATTACK;
	player->cpu_move_mode = 1u;
	player->action_phase = AKUMA_CPU_AIR_TATSUMAKI;
	player->substate = 0u;
	player->state_variant = 0u;
	cycles(116);
	p_negative = true;
}

/* The CPU's Akuma's Gou Hadouken by its substate (the table at 0x0B80EA): its start, the fireball and the
   recovery (Ryu's, of which the original has a copy here). 'frame_word' substate jump offset, then handed on as the
   frame slot (the original's D1). 'anim_loader' animation loader handed on (the original's A4). */
void akuma_cpu_gou_hadouken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_gou_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case akuma::HADOUKEN_START:
		player_methods(p_player).akuma_cpu_gou_hadouken_start(frame_word, loader_facing, anim_record, anim_loader);
		return;
	case akuma::HADOUKEN_THROW:
		akuma(p_player).cpu_hadouken_fireball(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case akuma::HADOUKEN_RECOVER:
		cpu_hadouken_recover(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_gou_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Gou Hadouken's start: steps the substate and starts the throw's animation of group 0x4C by the
   strength (3 more for the Shakunetsu Hadouken, cpu_move_variant), the low byte of D2 from it. 'anim_group'
   animation group word handed to set_animation (the original's D1). */
void player_methods::akuma_cpu_gou_hadouken_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	cycles((player->cpu_move_variant == 0u) ? 58 : 56);
	if (player->cpu_move_variant != 0u)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	anim_group = 0x4Cu;
	cycles(14);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* The CPU's Akuma's air Gou Hadouken by its substate (the table at 0x0B81C6): its start, the throw, the
   hold and the landing. 'frame_word' substate jump offset, then handed on as the frame slot (the original's D1).
   'loader_facing' loader facing / sound pan handed on (the original's D2). 'anim_loader' animation loader handed on
   (the original's A4). */
void akuma_cpu_air_hadouken(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_air_hadouken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case akuma::AIR_HADOUKEN_START:
		anim_loader = akuma_cpu_air_hadouken_start((uint8_t)substate, frame_word, loader_facing, frames_left, throw_reach, anim_record, p_player);    /* (its animation the substate: 0) */
		return;
	case akuma::AIR_HADOUKEN_THROW:
		akuma::cpu_air_hadouken_throw(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
		return;
	case akuma::AIR_HADOUKEN_HOLD:
		akuma(p_player).cpu_air_hadouken_second_throw(frame_word, loader_facing, frames_left, anim_record, anim_loader);
		return;
	case akuma::AIR_HADOUKEN_LAND:
		akuma::cpu_air_hadouken_land(frame_word, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player.address);
		return;
	default:
		invalid_jump(akuma_cpu_air_hadouken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The air Gou Hadouken's start: steps the substate, restarts animation 'anim_index' of group 0x54, and
   the jump's landing check (akuma_cpu_jump_land_check). 'anim_group' animation group word handed to set_animation (the
   original's D1). */
uint32_t akuma_cpu_air_hadouken_start(uint8_t anim_index, uint32_t &anim_group, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, ram_ref<struct player> p_player)
{
	uint32_t anim_loader = 0;
	p_player->substate += 2u;
	set_low_word(anim_group, 0x54u);
	cycles(42);
	anim_loader = set_animation_reset(anim_index, p_player, anim_group, loader_facing, anim_record);
	akuma_cpu_jump_land_check(anim_group, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
	return anim_loader;
}

/* The computer's Akuma's jump's landing check: with friction; falling onto the floor clears the AI's attack, projectile and
   defence requests and goes to the computer's neutral jump's landing (cpu_neutral_jump_plain). 'ground_gap' the
   floor clamp's gap to the ground, handed on as the jump's frame word (the original's D1). 'loader_facing' the
   facing the animation loader leaves (the original's D2). 'frames_left' the animation's frames left the crouch arm
   keeps, scratch elsewhere (the original's D3). 'throw_reach' the throw checks' reach in the low word, scratch
   elsewhere (the original's D4). 'anim_record' the animation record (the original's A0). 'anim_loader' the animation
   loader entry (the original's A4). */
void akuma_cpu_jump_land_check(uint32_t &ground_gap, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	cycles(18);
	apply_friction(p_player);
	cycles((int16_t)p_player->vel_y >= 0 ? 22 : 20);
	if ((int16_t)p_player->vel_y < 0)
	{
		cycles(18);
		bool zero = false;
		uint32_t ignored = 0;
		{ uint32_t scratch_ = 0; floor_clamp(p_player, ignored, ground_gap, zero); }
		cycles((!zero) ? 10 : 12);
		if (!zero)
		{
			p_player->ai_attack_active = 0u;
			p_player->ai_projectile_request = 0u;
			p_player->ai_defense_flag = 0u;
			cycles(60);
			cpu_neutral_jump_plain(ground_gap, loader_facing, frames_left, throw_reach, anim_record, anim_loader, p_player);
			return;
		}
	}
	cycles(16);
}

/* The CPU's Akuma's Goshoryuken by its substate (the table at 0x0B82B0): its start, the jump, the rise,
   the fall, the landing and the end (the rise, the fall and the end Ryu's, of which the original has
   copies here). 'frame_word' substate jump offset, then handed on as the frame slot (the original's D1).
   'anim_record' animation record pointer handed on (the original's A0). */
void akuma_cpu_goshoryuken(uint16_t special, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &kept_pointer, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_goshoryuken_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case akuma::SHORYU_START:
		player_methods(p_player).akuma_cpu_goshoryuken_start(frame_word, sound_pan, third, anim_record, kept_pointer);
		return;
	case akuma::SHORYU_JUMP:
		akuma(p_player).cpu_goshoryuken_takeoff(frame_word, anim_record);
		return;
	case akuma::SHORYU_RISE:
		player_methods(p_player).cpu_shoryuken_rise(frame_word, anim_record);
		return;
	case akuma::SHORYU_FALL:
		player_methods(p_player).cpu_shoryuken_fall(frame_word, sound_pan, third, kept_pointer, anim_record);
		return;
	case akuma::SHORYU_LANDED:
		anim::high_byte_advance_or_variant_clear_akuma(p_player, frame_word, anim_record);
		return;
	case akuma::SHORYU_END:
		cpu_shoryuken_end(frame_word, sound_pan, third, overlap_flag, anim_record, kept_pointer, p_player.address);
		return;
	default:
		invalid_jump(akuma_cpu_goshoryuken_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The Goshoryuken's start: steps the substate, requests its voice (0x97, 0x16D for player 2, panned by
   the facing; D3 as the request's restore leaves it), sets the motion by the strength and starts its
   animation of group 0x4E. 'anim_group' animation group word handed to set_animation (the original's D1).
   'sound_pan' sound pan word, also the loader facing (the original's D2). 'third' third sound-request word (the
   original's D3). 'anim_loader' animation loader / kept pointer for the sound request (the original's A4). */
void player_methods::akuma_cpu_goshoryuken_start(uint32_t &anim_group, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	cycles(34);
	sound_req_save(anim_group, sound_pan, third, 0u, anim_loader);
	akuma(player).voice_post(0x97u, 0x16Du, 0x1800054u, anim_loader);
	cycles(18);
	third = 0x1800054u;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	sound_request_restore(ignored, sound_pan, third, ignored_2, ignored_3);
	const uint16_t offset = (uint16_t)((uint32_t)player->action_anim_sel << 2);
	player->vel_x = akuma_cpu_goshoryuken_start_data[offset / 2u];
	player->accel_x = akuma_stand_action_phase_4_start_accel_x[offset / 2u];
	player->vel_y = akuma_stand_action_phase_4_start_vel_y[offset / 2u];
	player->accel_y = akuma_stand_action_phase_4_start_accel_y[offset / 2u];
	uint32_t anim_index = (uint32_t)((offset & ~0xFFu) | player->action_anim_sel) >> 1;
	anim_group = 0x4Eu;
	cycles(156);
	bool negative = false;
	set_animation(player, anim_index, anim_group, sound_pan, anim_record, anim_loader, negative);
}

/* The CPU's Akuma's air Tatsumaki by its substate (the table at 0x0B83DA): its start, the spin and the
   recovery. 'frame_word' substate jump offset, then handed on as the frame slot (the original's D1). 'sound_pan'
   sound pan word handed on (the original's D2). 'third' third sound-request word handed on (the original's D3). */
void akuma_cpu_air_tatsumaki(uint16_t special, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_air_tatsumaki_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case akuma::AIR_TATSU_START:
		frame_word = akuma(p_player).cpu_tatsumaki_start(substate, sound_pan, third, anim_record, anim_loader);
		return;
	case akuma::AIR_TATSU_SPIN:
		akuma(p_player).cpu_tatsumaki_spin(frame_word, sound_pan, third, anim_record, anim_loader);
		return;
	case akuma::AIR_TATSU_RECOVER:
		akuma::cpu_tatsumaki_recover(frame_word, sound_pan, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_air_tatsumaki_table_ADDRESS + (int16_t)frame_word);
	}
}

/* The CPU's Akuma's Tatsumaki by its substate (the table at 0x0B8504): its start, the rise (Ryu's, of
   which the original has a copy here with the spin's animation 3 on), the spin and the landing. 'frame_word'
   substate jump offset, then handed on as the frame slot (the original's D1). 'third' third sound-request word
   handed on (the original's D3). 'anim_record' animation record pointer handed on (the original's A0). */
void akuma_cpu_tatsumaki(uint16_t special, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &overlap_flag, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const uint16_t substate = (uint16_t)((special & ~0xFFu) | p_player->substate);
	set_low_word(frame_word, akuma_cpu_tatsumaki_table[(int16_t)substate / 2]);
	cycles(40);
	switch (substate)
	{
	case akuma::TATSU_START:
		player_methods(p_player).akuma_cpu_tatsumaki_start(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case akuma::TATSU_RISE:
		player_methods(p_player).cpu_tatsumaki_rise(3u, frame_word, loader_facing, anim_loader, anim_record);
		return;
	case akuma::TATSU_SPIN:
		akuma(p_player).tatsumaki_spin(frame_word, loader_facing, third, anim_record, anim_loader);
		return;
	case akuma::TATSU_LAND:
		akuma::cpu_tatsumaki_land(frame_word, loader_facing, third, overlap_flag, anim_record, anim_loader, p_player);
		return;
	default:
		invalid_jump(akuma_cpu_tatsumaki_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Akuma's Tatsumaki's start: steps the substate, requests its voice, sets its spin count (the strength's
   half, 2 more above light; the high byte of speed_select_timer) and its leap (the strength's sideways
   speed, mirrored when facing left; 0x400 up with 0x60 of gravity) and starts its animation (the
   strength's half) of group 0x50. 'anim_group' strength for the side sound, then the animation group word (the
   original's D1). 'loader_facing' loader facing / kept pan handed on (the original's D2). */
void player_methods::akuma_cpu_tatsumaki_start(uint32_t &anim_group, uint32_t &loader_facing, uint32_t &kept_third, uint32_t &anim_record, uint32_t &anim_loader)
{
	player->substate += 2u;
	player->state_variant = 0u;
	cycles(50);
	akuma_tatsumaki_voice(anim_group, anim_loader, loader_facing, kept_third);
	const uint8_t strength = player->action_anim_sel;
	uint8_t spins = strength >> 1;
	cycles((player->action_anim_sel == STRENGTH_LIGHT) ? 46 : 44);
	if (player->action_anim_sel != STRENGTH_LIGHT)
	{
		spins += 2u;
		cycles(4);
	}
	player->speed_select_timer = (player->speed_select_timer & 0xFFu) | ((spins & 0xFFu) << 8u);
	player->vel_x = akuma_stand_action_kick_start_vel_x[(int16_t)(int8_t)strength / 2];
	player->accel_x = 0;
	cycles((player->facing != FACING_LEFT) ? 76 : 74);
	if (player->facing == FACING_LEFT)
	{
		player->vel_x = 0u - player->vel_x;
		cycles(16);
	}
	player->vel_y = 0x400;
	player->accel_y = 0x60;
	player->pos_y_frac = 0u;
	player->air_state = 1u;
	uint32_t anim_index = player->action_anim_sel >> 1;
	anim_group = 0x50u;
	cycles(102);
	bool negative = false;
	set_animation(player, anim_index, anim_group, loader_facing, anim_record, anim_loader, negative);
}

/* Akuma's Tatsumaki's voice: sound 0x81 (0x157 for player 2). 'kept_pan' kept across the request (the original's
   D2). 'kept_third' kept across the request (the original's D3). */
void player_methods::akuma_tatsumaki_voice(uint32_t strength, uint32_t kept_pointer, uint32_t &kept_pan, uint32_t &kept_third)
{
	tatsumaki_voice(player, 0x81u, 0x157u, strength, kept_pointer, kept_pan, kept_third);
}

/* Moves the player by its speeds (16.8 fixed point: the positions with their fractions), then slows the
   speeds by the accelerations: a per-character copy of the shared motion tail at 0x002F50, with its two
   halves in the opposite order (the copies move_integrate_a9220, _a9_cf0, _ad28_c and _b5_a66 call it). */
void player_methods::move_integrate(void)
{
	const uint32_t pos_x_long = (((uint32_t)(uint16_t)player->pos_x << 16u) | player->pos_x_frac) + ((uint32_t)player->vel_x << 8);
	player->pos_x = (uint16_t)(pos_x_long >> 16u);
	player->pos_x_frac = (uint16_t)pos_x_long;
	const uint32_t pos_y_long = (((uint32_t)(uint16_t)player->pos_y << 16u) | player->pos_y_frac) + ((uint32_t)player->vel_y << 8);
	player->pos_y = (uint16_t)(pos_y_long >> 16u);
	player->pos_y_frac = (uint16_t)pos_y_long;
	player->vel_x -= player->accel_x;
	player->vel_y -= player->accel_y;
	cycles(216);
}

/* Loads the throw's box 'throw_index' of the player's character from 'table' (at 'table_address': a word
   offset per character to its boxes, 8 bytes each: x, y, width, height); hands back the offset. */
static uint32_t throw_box_read(ram_ptr<struct player> player, const uint16_t *table, uint32_t table_address, uint8_t throw_index)
{
	const uint32_t offset = table[(uint16_t)(player->character * 2u) / 2u];
	const uint32_t box = table_address + (int16_t)offset + (int16_t)((uint32_t)(int8_t)throw_index << 3);
	player->throw_box_x = DATA16(box);
	player->throw_box_y = DATA16(box + 2u);
	player->throw_box_w = DATA16(box + 4u);
	player->throw_box_h = DATA16(box + 6u);
	cycles(154);
	return offset;
}

/* Loads the throw's box 'throw_index' of the player's character (a human player of an old character's from the old
   boxes); hands back the table's offset for the character. */
uint32_t player_methods::load_throw_box(uint8_t throw_index)
{
	cycles((player->human_controlled == 0u) ? 22 : 20);
	if (player->human_controlled != 0u)
	{
		cycles((player->char_old == 0u) ? 22 : 20);
		if (player->char_old != 0u)
		{
			cycles(12);
			return load_throw_box_old(throw_index);
		}
	}
	return throw_box_read(player, load_throw_box_data, load_throw_box_data_ADDRESS, throw_index);
}

/* Loads the throw's box 'throw_index' of the player's old character; hands back the table's offset for it. */
uint32_t player_methods::load_throw_box_old(uint8_t throw_index)
{
	return throw_box_read(player, cpu_characters_load_throw_box_old_data, cpu_characters_load_throw_box_old_data_ADDRESS, throw_index);
}

/* Arms both players' shadows (shadow_arm): player 1's in the class-2 object 0, player 2's in object 1.
   Hands back player 2's address as the original's sign-extended word leaves it. */
uint32_t shadows_first(void)
{
	uint32_t shadow = 0xFFFF95A2u, player = 0xFFFF844Eu;    /* (class2_obj0, PLAYER_ADDRESS(0)) */
	cycles(34);
	player_methods(pointer_to(player)).shadow_arm(pointer_to(shadow));
	shadow = 0xFFFF96A2u;    /* (class2_obj1, PLAYER_ADDRESS(1)) */
	player = 0xFFFF884Eu;
	cycles(16);
	player_methods(pointer_to(player)).shadow_arm(pointer_to(shadow));
	return player;
}

/* A player's shadow: on its first step arms the object (active, its timer the player's index); while the
   player is shown (obj_status), at the player's x on the floor line (0x28) facing its way, with the
   shadow's animation its animation record asks for (none: hidden); hidden otherwise. */
void player_methods::shadow_arm(ram_ptr<struct object> object)
{
	cycles((object->state != 0u) ? 22 : 20);
	if (object->state == 0u)
	{
		object->state += 2u;
		object->active = 1u;
		object->timer = player->index;
		cycles(52);
	}
	cycles((player->obj_status == 0u) ? 22 : 20);
	if (player->obj_status != 0u)
	{
		object->onscreen = 1u;
		object->pos_x = player->pos_x;
		object->pos_y = 0x28;
		object->facing = player->facing;
		const uint8_t shadow = ANIM_RECORD(player->anim_ptr)->shadow;
		cycles((shadow == 0u) ? 114 : 112);
		if (shadow == 0u)
		{
			object->onscreen = 0u;
			cycles(32);
			return;
		}
		const uint32_t anim_ptr = cpu_entrance_9a_init_anim_record_ADDRESS + (int16_t)cpu_entrance_9a_init_anim_record[(uint16_t)shadow & 0x7FFFu];
		object->anim_ptr = anim_ptr;
		object->anim_frames_left = DATA16(anim_ptr);
		object->anim_frame = DATA16(anim_ptr + 2u);
		cycles(110);
		return;
	}
	object->onscreen = 0u;
	cycles(32);
}
