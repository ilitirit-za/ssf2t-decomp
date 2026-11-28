/**
 *    Name:        system/anim.cpp
 *    Description: the animation machinery (namespace anim::): installing an animation from a table, advancing it a
 *                 frame at a time through its 0x18-byte records, the players' steps that advance an animation
 *                 until its last frame and then end the move, and every character's animation bank loaders
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    An animation is a run of 0x18-byte records (struct anim_record): each holds its frame word (bit 15: the
 *    last record, the one after it then holds the address of the record to go on with), the number of frames
 *    it is shown for, and what the player's code reads of it (stance, boxes, ...). An actor keeps the record
 *    it shows (anim_ptr), the frames left of it and its frame word.
 */
#include "game.h"

namespace
{
/* What a move's step calls once its animation has ended (return_to_neutral, a CPU's neutral pick) */
using neutral_finisher = void (*)(uint32_t &p_d1, uint32_t &p_d2, uint32_t &p_d3, uint32_t &p_d4,
	uint32_t &p_anim_record, uint32_t &p_a4, ram_ref<struct player> p_player);

/* What the advance-or-end steps share (the original has the shape at each of their addresses): unless the
   animation has ended, advances it; else clears 'loader_facing' and ends the move with finish. The test charges
   continue_cycles or end_cycles (each step's branch is its own), the end finish_cycles before the call. 'frame_word'
   the animation's frame word (the original's D1). 'loader_facing' the loader's facing, handed to the finisher (the
   original's D2). 'frames_left' the frames left, handed to the finisher (the original's D3). 'throw_reach' the throw
   reach, handed to the finisher (the original's D4). 'spare_record' an animation record slot (unused) (the
   original's A0). 'anim_loader' the animation loader, handed to the finisher (the original's A4). */
void advance_or_finish(bool ended, uint32_t continue_cycles, uint32_t end_cycles, uint32_t finish_cycles, neutral_finisher finish, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &p_anim_record, ram_ref<struct player> p_player)
{
	cycles(ended ? end_cycles : continue_cycles);
	if (!ended)
	{
		cycles(10);
		anim::advance(p_player, frame_word, p_anim_record);
		return;
	}
	cycles(finish_cycles);
	loader_facing = 0u;
	finish(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
}

/* What the advance-then-end steps share: advances the animation, and once the record it reached has the
   frame word's sign set, returns the player to neutral (d2 left as it was). 'frame_word' the animation's frame word
   (the original's D1). 'spare_record' an animation record slot (unused) (the original's A0). */
void advance_then_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &p_anim_record, ram_ref<struct player> p_player)
{
	cycles(18);
	anim::advance(p_player, frame_word, p_anim_record);
	const bool ended = (int16_t)p_player->anim_frame < 0;
	cycles(ended ? 20 : 22);
	if (!ended)
	{
		cycles(16);
		return;
	}
	cycles(10);
	return_to_neutral(frame_word, loader_facing, frames_left, throw_reach, p_anim_record, anim_loader, p_player);
}

/* What the step-then-advance steps share: when step, adds 2 to counter (the player's substate or state
   variant), then advances the animation, handing back only the low word of the 'kept_frame' the advance leaves. 'kept_frame'
   receives the low word of the frame word the advance leaves (the original's D1). 'spare_record' an animation record
   slot (unused) (the original's A0). */
void step_then_advance(ram_ptr<struct player> player, bool step, uint8_t &counter, uint32_t &kept_frame, uint32_t &p_anim_record)
{
	uint32_t frame_word = kept_frame;

	cycles(step ? 20 : 22);
	if (step)
	{
		counter += 2u;
		cycles(16);
	}
	cycles(10);
	anim::advance(player, frame_word, p_anim_record);
	set_low_word(kept_frame, frame_word);
}

/* Whether byte 0x17 of the animation record at anim_record (its ai_reach_rank) is one of the count ids. The
   original compares the byte it reads again for each id in turn: 54 or 56 cycles for the first, 26 or 28 for
   each one after (the record is the program's data: reading it once is the same). */
bool record_id_listed(uint32_t anim_record, const uint8_t *ids, unsigned count)
{
	const uint8_t id = mem_read8(anim_record + 0x17u);

	for (unsigned i = 0; i < count; i++)
	{
		const bool listed = (id == ids[i]);
		if (i == 0)
			cycles(listed ? 54 : 56);
		else
			cycles(listed ? 26 : 28);
		if (listed)
			return true;
	}
	return false;
}

/* Whether the animation frame word's high byte has its sign set (the same as the word's) */
bool high_byte_negative(uint16_t anim_frame)
{
	return (int8_t)(uint8_t)(anim_frame >> 8u) < 0;
}
}

/* Installs the animation the object's step index picks from anim_table (the stride-0x18 animation
   interpreter, 0x002EBA-0x002F0C, in two halves that share a tail). */
void anim::interpreter(rom_ptr<struct anim_record> anim_table, ram_ptr<struct object> object)
{
	const uint32_t anim_index = object->step_index;

	cycles(22);
	anim::install(anim_index, anim_table, object);
}

/* Installs animation anim_index (its low byte, signed) of anim_table, a table of word offsets from the
   table to each animation's first record; hands back the offset. */
uint32_t anim::install(uint32_t anim_index, rom_ptr<struct anim_record> anim_table, ram_ptr<struct actor> actor)
{
	anim_index = (uint16_t)(int8_t)anim_index;
	set_low_byte(anim_index, anim_index * 2u);
	const uint32_t offset = mem_read16(address_of(anim_table) + (int16_t)anim_index);
	const rom_ptr<struct anim_record> first_record = rom_pointer(address_of(anim_table) + (int16_t)offset);
	cycles(34);
	anim::install_resolved(first_record, actor);
	return offset;
}

/* Shows anim_record on the actor from its first frame. */
void anim::install_resolved(rom_ptr<struct anim_record> anim_record, ram_ptr<struct actor> actor)
{
	actor->anim_ptr = address_of(anim_record);
	actor->anim_frames_left = anim_record->duration;
	actor->anim_frame = anim_record->frame;
	cycles(72);
}

/* Counts down the frames left of the record the actor shows; at the last, goes on to the next record (after
   a record whose frame word has its sign set, to the record whose address the next one holds). Hands back
   in d1's low word the frame word of the record it left (else d1 as it was), and the record it went on to
   (else the anim_record it was handed). 'frame_slot' in its low word the frame word of the record left, else
   unchanged (the original's D1). */
void anim::advance(ram_ptr<struct actor> actor, uint32_t &frame_slot, uint32_t &p_anim_record)
{
	uint16_t frame_word = (uint16_t)frame_slot;
	uint32_t anim_record = p_anim_record;

	const uint16_t frames_left = actor->anim_frames_left;
	actor->anim_frames_left = frames_left - 1u;
	cycles((frames_left != 1u) ? 26 : 24);
	if (frames_left == 1u)
	{
		anim_record = actor->anim_ptr;
		frame_word = ANIM_RECORD(anim_record)->frame;
		anim_record += 0x18u;
		cycles((int16_t)frame_word >= 0 ? 50 : 48);
		if ((int16_t)frame_word < 0)
		{
			anim_record = (((uint32_t)ANIM_RECORD(anim_record)->duration << 16u) | ANIM_RECORD(anim_record)->frame);
			cycles(12);
		}
		actor->anim_ptr = anim_record;
		actor->anim_frames_left = mem_read16(anim_record);
		actor->anim_frame = mem_read16(anim_record + 2u);
		cycles(56);
	}
	cycles(16);
	set_low_word(frame_slot, frame_word);
	p_anim_record = anim_record;
}

/* Advances the animation and returns the 'frame_word' the advance leaves. 'frame_word' the animation's frame word (the
   original's D1). */
uint32_t anim::advance_ret(uint32_t frame_word, ram_ptr<struct actor> actor)
{
	uint32_t unused_record = 0;

	cycles(10);
	anim::advance(actor, frame_word, unused_record);
	return frame_word;
}

/* Resets the player's animation to group 0x1E (the record it shows has a stance) or 0x20 (it has none) when
   the opponent's animation is one of the stance's listed ones (by byte 0x17 of its record), else leaves it;
   the opponent's record in 'shown_record' either way (0x07EECC-0x07EF2E, the first half of a split pair). 'group_out' receives
   the animation group reset to (the original's D1). 'shown_record' receives the opponent's animation record (the
   original's A0). */
uint32_t anim::select_by_id_a(uint8_t anim_index, ram_ptr<struct player> player, uint32_t &group_out, uint32_t &loader_facing, uint32_t &anim_loader)
{
	uint32_t shown_record = 0;
	static const uint8_t ids_with_stance[] = { 0x06, 0x11, 0x13, 0x15, 0x17, 0x18, 0x23, 0x27, 0x28, 0x2F, 0x41 };
	static const uint8_t ids_without_stance[] = { 0x04, 0x05, 0x12, 0x14, 0x26, 0x2B, 0x37, 0x38 };
	uint32_t anim_group = 0;

	const uint8_t stance = ANIM_RECORD(player->anim_ptr)->stance;
	cycles((stance != 0u) ? 38 : 36);
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	uint32_t opponent_record = opponent->anim_ptr;
	if (stance != 0u)
	{
		if (!record_id_listed(opponent_record, ids_with_stance, sizeof ids_with_stance))
		{
			cycles(16);
			shown_record = opponent_record;
			return shown_record;
		}
		anim_group = 0x1Eu;
	}
	else
	{
		if (!record_id_listed(opponent_record, ids_without_stance, sizeof ids_without_stance))
		{
			cycles(16);
			shown_record = opponent_record;
			return shown_record;
		}
		anim_group = 0x20u;
	}
	cycles(18);
	anim_loader = set_animation_reset(anim_index, player, anim_group, loader_facing, opponent_record);
	set_low_word(group_out, anim_group);
	shown_record = opponent_record;
	return shown_record;
}

/* Returns the player to neutral once the animation's frame word has its sign set, else advances it (the
   end tested first); the a0 slot used for a local. 'frame_word' the animation's frame word (the original's D1).
   'loader_facing' the loader's facing, handed to the finisher (the original's D2). 'frames_left' the frames left,
   handed to the finisher (the original's D3). 'throw_reach' the throw reach, handed to the finisher (the original's
   D4). 'anim_loader' the animation loader, handed to the finisher (the original's A4). */
void anim::advance_or_return_neutral_c(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t spare_record = 0;
	uint32_t unused_record = 0;

	advance_or_finish((int16_t)p_player->anim_frame < 0, 24, 22, 10, return_to_neutral, frame_word, loader_facing, frames_left, throw_reach, anim_loader, unused_record, p_player);
}

/* Advances the animation while the frame's high byte has its sign clear, else steps the substate and
   clears the state variant. 'kept_frame' the frame word; its low word comes back as the advance leaves it (the
   original's D1). 'spare_record' an animation record slot (unused) (the original's A0). */
void anim::high_byte_advance_or_variant_clear(ram_ptr<struct player> player, uint32_t &kept_frame, uint32_t &p_anim_record)
{
	const bool ended = high_byte_negative(player->anim_frame);
	cycles(ended ? 20 : 22);
	if (!ended)
	{
		uint32_t frame_word = kept_frame;
		cycles(10);
		anim::advance(player, frame_word, p_anim_record);
		set_low_word(kept_frame, frame_word);
		return;
	}
	player->substate += 2u;
	player->state_variant = 0u;
	cycles(48);
}

/* Advances the animation while the frame word's sign is clear, else returns the player to neutral; the
   a0 slot the calls pass used for a local. 'frame_word' the animation's frame word (the original's D1).
   'loader_facing' the loader's facing, handed to the finisher (the original's D2). 'frames_left' the frames left,
   handed to the finisher (the original's D3). 'throw_reach' the throw reach, handed to the finisher (the original's
   D4). 'anim_loader' the animation loader, handed to the finisher (the original's A4). */
void anim::advance_or_return_neutral_b(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t spare_record = 0;
	uint32_t unused_record = 0;

	advance_or_finish((int16_t)p_player->anim_frame < 0, 22, 20, 12, return_to_neutral, frame_word, loader_facing, frames_left, throw_reach, anim_loader, unused_record, p_player);
}

/* Advances the animation while the frame's high byte has its sign clear, else returns the player to
   neutral; the a0 slot the calls pass used for a local. 'frame_word' the frame word the advance leaves (low word),
   handed on to the neutral (the original's D1). 'facing_latch' cleared at the end, then the facing latch and the
   loader facing of the neutral (the original's D2). 'push_scratch' scratch of the push box separation (the
   original's D3). 'push_overlap' whether the push boxes overlapped, left by the separation (the original's D4).
   'anim_loader' the animation loader entry the neutral leaves (the original's A4). */
void anim::high_byte_advance_or_neutral_b(uint32_t &frame_word, uint32_t &facing_latch, uint32_t &push_scratch, uint32_t &push_overlap, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t unused_record = 0;

	{ uint32_t scratch_ = 0; advance_or_finish(high_byte_negative(p_player->anim_frame), 22, 20, 10, return_to_neutral, frame_word, facing_latch, push_scratch, push_overlap, anim_loader, unused_record, p_player); }
}

/* Advances the animation and, once its frame word's sign is set, returns the player to neutral; the a0
   slot used for a local. 'frame_word' the animation's frame word (the original's D1). */
void anim::advance_then_neutral_on_sign_b(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t spare_record = 0;
	uint32_t unused_record = 0;

	advance_then_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, unused_record, p_player);
}

/* Advances the animation while the frame's high byte has its sign clear, else returns the player to
   neutral. 'frame_word' the animation's frame word (the original's D1). 'loader_facing' the loader's facing, handed
   to the finisher (the original's D2). 'frames_left' the frames left, handed to the finisher (the original's D3).
   'throw_reach' the throw reach, handed to the finisher (the original's D4). 'anim_loader' the animation loader,
   handed to the finisher (the original's A4). */
void anim::high_byte_advance_or_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	advance_or_finish(high_byte_negative(p_player->anim_frame), 22, 20, 10, return_to_neutral, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* Steps the substate and clears the state variant when the frame's high byte has its sign set, else
   advances the animation (the end tested first). 'frame_slot' the frame word of the record the advance left, in its
   low word (the original's D1). 'anim_record' the animation record the advance went on to (the original's A0). */
void anim::high_byte_substate_step(ram_ptr<struct player> player, uint32_t &frame_slot, uint32_t &anim_record)
{
	uint32_t frame_word = frame_slot;

	const bool ended = high_byte_negative(player->anim_frame);
	cycles(ended ? 22 : 20);
	if (ended)
	{
		player->substate += 2u;
		player->state_variant = 0u;
		cycles(48);
		return;
	}
	cycles(10);
	anim::advance(player, frame_word, anim_record);
	set_low_word(frame_slot, frame_word);
}

/* Steps the substate while the animation's frame byte is zero, advances the animation and returns the 'frame_word'
   the advance leaves. 'frame_word' the animation's frame word (the original's D1). */
uint32_t anim::advance_step_at_frame_zero_keep_frame_word(uint32_t frame_word, ram_ptr<struct player> player)
{
	uint32_t frame_long = 0, spare_record = 0;
	frame_long = frame_word;
	uint32_t unused_record = 0;

	anim::advance_step_at_frame_zero(player, frame_long, unused_record);
	return frame_long;
}

/* Advances the animation while the frame's high byte has its sign clear, else steps the substate. 'frame_slot' the
   frame word of the record the advance left, in its low word (the original's D1). 'anim_record' the animation record
   the advance went on to (the original's A0). */
void anim::high_byte_advance_or_substate_step(ram_ptr<struct player> player, uint32_t &frame_slot, uint32_t &anim_record)
{
	const bool ended = high_byte_negative(player->anim_frame);
	cycles(ended ? 20 : 22);
	if (!ended)
	{
		uint32_t frame_word = frame_slot;
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		set_low_word(frame_slot, frame_word);
		return;
	}
	player->substate += 2u;
	cycles(32);
}

/* Advances the animation while the frame's high byte is zero, else returns the player to neutral; the a0
   slot passed through. 'frame_word' the animation's frame word (the original's D1). 'loader_facing' the loader's
   facing, handed to the finisher (the original's D2). 'frames_left' the frames left, handed to the finisher (the
   original's D3). 'throw_reach' the throw reach, handed to the finisher (the original's D4). 'anim_loader' the
   animation loader, handed to the finisher (the original's A4). */
void anim::high_byte_zero_advance_or_neutral_b(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	advance_or_finish((uint8_t)(p_player->anim_frame >> 8u) != 0u, 22, 20, 10, return_to_neutral, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* Advances the animation and, once its frame word's sign is set, returns the player to neutral. 'frame_word' the
   animation's frame word (the original's D1). */
void anim::advance_then_neutral_on_sign(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	advance_then_neutral(frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* Steps the state variant while the animation's frame byte is zero, then advances the animation. 'frame_word' the
   animation's frame word (the original's D1). */
void anim::advance_step_variant_at_frame_zero(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &anim_record)
{
	step_then_advance(player, (uint8_t)player->anim_frame == 0u, player->state_variant, frame_word, anim_record);
}

/* Advances the animation while the frame's high byte is zero, else returns the player to neutral; the a0
   slot used for a local. 'frame_word' the animation's frame word (the original's D1). 'loader_facing' the loader's
   facing, handed to the finisher (the original's D2). 'frames_left' the frames left, handed to the finisher (the
   original's D3). 'throw_reach' the throw reach, handed to the finisher (the original's D4). 'anim_loader' the
   animation loader, handed to the finisher (the original's A4). */
void anim::high_byte_zero_advance_or_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t spare_record = 0;
	uint32_t unused_record = 0;

	advance_or_finish((uint8_t)(p_player->anim_frame >> 8u) != 0u, 22, 20, 10, return_to_neutral, frame_word, loader_facing, frames_left, throw_reach, anim_loader, unused_record, p_player);
}

/* A copy of anim::advance_step_at_frame_zero_keep_frame_word (the same C, at its own addresses):
   old_ken_kick_throw's. 'frame_word' the animation's frame word (the original's D1). */
uint32_t anim::advance_step_at_frame_zero_keep_frame_word_h2(uint32_t frame_word, ram_ptr<struct player> player)
{
	return anim::advance_step_at_frame_zero_keep_frame_word(frame_word, player);
}

/* Advances the animation while the frame word's sign is clear, else returns the player to neutral; old
   Dhalsim's (anim::advance_or_return_neutral_b but for the cycles of its end: 10, not 12). 'frame_word' the
   animation's frame word (the original's D1). 'loader_facing' the loader's facing, handed to the finisher (the
   original's D2). 'frames_left' the frames left, handed to the finisher (the original's D3). 'throw_reach' the throw
   reach, handed to the finisher (the original's D4). 'anim_loader' the animation loader, handed to the finisher (the
   original's A4). */
void anim::advance_or_return_neutral_b_old_dhalsim(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	uint32_t spare_record = 0;
	uint32_t unused_record = 0;

	advance_or_finish((int16_t)p_player->anim_frame < 0, 22, 20, 10, return_to_neutral, frame_word, loader_facing, frames_left, throw_reach, anim_loader, unused_record, p_player);
}

/* Steps the substate while the animation's frame byte is not zero, then advances the animation. 'frame_word' the
   animation's frame word (the original's D1). */
void anim::advance_step_at_frame_nonzero(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &anim_record)
{
	step_then_advance(player, (uint8_t)player->anim_frame != 0u, player->substate, frame_word, anim_record);
}

/* Steps the substate while the animation's frame byte is zero, then advances the animation. 'frame_word' the
   animation's frame word (the original's D1). 'spare_record' an animation record slot (unused) (the original's A0). */
void anim::advance_step_at_frame_zero(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &p_anim_record)
{
	step_then_advance(player, (uint8_t)player->anim_frame == 0u, player->substate, frame_word, p_anim_record);
}

/* A copy of anim::high_byte_advance_or_variant_clear (the same C, at its own addresses): the CPU
   characters' ryu_cpu_shoryuken's. 'frame_word' the animation's frame word (the original's D1). */
void anim::high_byte_advance_or_variant_clear_cpu(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &p_anim_record)
{
	uint32_t spare_record = 0;
	anim::high_byte_advance_or_variant_clear(player, frame_word, p_anim_record);
}

/* Requests sound variant 1 when the animation frame has the 0x100 bit and one frame is left of it, then
   advances the animation. 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third
   long (the original's D3). 'spare_record' an animation record slot (unused) (the original's A0). 'anim_loader' the
   animation loader the sound request keeps (the original's A4). */
void anim::advance_frame_sound(ram_ptr<struct player> player, uint32_t &frame_slot, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_loader, uint32_t &p_anim_record)
{
	const bool sound_frame = ((uint8_t)(player->anim_frame >> 8u) & 1u) != 0u;
	cycles(sound_frame ? 24 : 26);
	if (sound_frame)
	{
		const uint16_t frames_left = player->anim_frames_left;
		cycles((frames_left != 1u) ? 26 : 24);
		if (frames_left == 1u)
		{
			cycles(26);
			sound_req_variant(1u, player, frame_slot, sound_pan, third, anim_loader);
		}
	}
	cycles(10);
	anim::advance(player, frame_slot, p_anim_record);
}

/* Advances the animation while the frame's high byte has its sign clear, else lets the CPU pick a
   neutral action. 'frame_word' the animation's frame word (the original's D1). 'loader_facing' the loader's facing,
   handed to the finisher (the original's D2). 'frames_left' the frames left, handed to the finisher (the original's
   D3). 'throw_reach' the throw reach, handed to the finisher (the original's D4). 'anim_loader' the animation
   loader, handed to the finisher (the original's A4). */
void anim::high_byte_advance_or_cpu_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	advance_or_finish(high_byte_negative(p_player->anim_frame), 22, 20, 10, anim::high_byte_advance_or_cpu_pick_cpu_neutral_pick, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* Clears the CPU's attack and projectile requests and picks its crouching neutral when the record the
   player shows has a stance, else its standing one; the record in a0. Called a copy of cpu_neutral_pick,
   but its own cycles: 40 and a further 10 where cpu_neutral_pick charges 36 for the standing pick. Reached
   from anim::high_byte_advance_or_cpu_pick and Guile's CPU. 'frame_word' the frame word the advance leaves (low
   word), handed on to the neutral (the original's D1). 'facing_latch' cleared at the end, then the facing latch and
   the loader facing of the neutral (the original's D2). 'push_scratch' scratch of the push box separation (the
   original's D3). 'push_overlap' whether the push boxes overlapped, left by the separation (the original's D4).
   'anim_loader' the animation loader entry the neutral leaves (the original's A4). */
void anim::high_byte_advance_or_cpu_pick_cpu_neutral_pick(uint32_t &frame_word, uint32_t &facing_latch, uint32_t &push_scratch, uint32_t &push_overlap, uint32_t &p_anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	const ram_ptr<struct player> player = p_player;

	p_anim_record = player->anim_ptr;
	const uint8_t stance = ANIM_RECORD(p_anim_record)->stance;
	cycles((stance != 0u) ? 38 : 40);
	if (stance != 0u)
	{
		player->ai_attack_active = 0u;
		player->ai_projectile_request = 0u;
		cycles(44);
		cpu_neutral_crouch(frame_word, facing_latch, push_scratch, push_overlap, p_anim_record, anim_loader, p_player);
		return;
	}
	cycles(10);
	player->ai_attack_active = 0u;
	player->ai_projectile_request = 0u;
	cycles(44);
	cpu_neutral_stand(frame_word, facing_latch, push_scratch, push_overlap, p_anim_record, anim_loader, p_player);
}

/* Unless the animation's frame byte is zero, clears it (keeping the high byte) and requests sound
   variant 2. 'sound_id' the sound request's id (the original's D1). 'sound_pan' the sound request's pan (the
   original's D2). 'third' the sound request's third long (the original's D3). 'anim_loader' the animation loader the
   sound request keeps (the original's A4). */
void anim::frame_clear_sound_2(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_loader)
{
	const bool frame_zero = (uint8_t)player->anim_frame == 0u;
	cycles(frame_zero ? 22 : 20);
	if (frame_zero)
	{
		cycles(16);
		return;
	}
	player->anim_frame &= 0xFF00u;
	cycles(34);
	sound_req_variant(2u, player, sound_id, sound_pan, third, anim_loader);
}

/* Advances the player's animation until its frame marks the end (bit 15), then returns it to neutral. 'frame_word'
   the animation's frame word (the original's D1). 'loader_facing' the loader's facing, handed to the finisher (the
   original's D2). 'frames_left' the frames left, handed to the finisher (the original's D3). 'throw_reach' the throw
   reach, handed to the finisher (the original's D4). 'spare_record' an animation record slot (unused) (the
   original's A0). 'anim_loader' the animation loader, handed to the finisher (the original's A4). */
void anim::advance_or_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_loader, uint32_t &p_anim_record, ram_ref<struct player> p_player)
{
	advance_or_finish((int16_t)p_player->anim_frame < 0, 22, 20, 10, return_to_neutral, frame_word, loader_facing, frames_left, throw_reach, anim_loader, p_anim_record, p_player);
}

/* Advances an animation whose frame byte is zero, else steps the substate and requests the sound
   0x1A30195 (d3 0xA0) on the side away from the player's facing. 'frame_word' the animation's frame word, or the
   sound request's id (the original's D1). 'loader_facing' the sound request's pan (the original's D2). 'third' the
   sound request's third long (the original's D3). 'anim_loader' the animation loader the sound request keeps (the
   original's A4). */
void anim::end_sound_side(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_record, uint32_t &anim_loader)
{
	const bool frame_zero = (uint8_t)player->anim_frame == 0u;
	cycles(frame_zero ? 22 : 20);
	if (frame_zero)
	{
		cycles(10);
		anim::advance(player, frame_word, anim_record);
		return;
	}
	player->substate += 2u;
	const uint8_t side = player->facing ^ 1u;
	frame_word = 0x1A30195u;
	set_low_word(third, 0xA0u);
	cycles(66);
	sound_req_side(side, player, frame_word, loader_facing, third, anim_loader);
}

/* Returns the player to neutral once the animation's frame word has its sign set, else advances it (the
   end tested first). 'frame_word' the animation's frame word (the original's D1). 'loader_facing' the loader's
   facing, handed to the finisher (the original's D2). 'frames_left' the frames left, handed to the finisher (the
   original's D3). 'throw_reach' the throw reach, handed to the finisher (the original's D4). 'anim_loader' the
   animation loader, handed to the finisher (the original's A4). */
void anim::advance_or_return_neutral(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	advance_or_finish((int16_t)p_player->anim_frame < 0, 24, 22, 10, return_to_neutral, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* Advances the animation, handing back only the low word of the 'kept_frame' the advance leaves. 'kept_frame' the frame word;
   its low word comes back as the advance leaves it (the original's D1). 'spare_record' an animation record slot
   (unused) (the original's A0). */
void anim::advance_keep_frame_word(ram_ptr<struct actor> actor, uint32_t &kept_frame, uint32_t &p_anim_record)
{
	uint32_t frame_word = kept_frame;

	cycles(10);
	anim::advance(actor, frame_word, p_anim_record);
	set_low_word(kept_frame, frame_word);
}

/* Advances the player's animation while its frame word's sign is clear, else lets the CPU pick a neutral
   action (Cammy's pick). 'frame_word' the animation's frame word (the original's D1). 'loader_facing' the loader's
   facing, handed to the finisher (the original's D2). 'frames_left' the frames left, handed to the finisher (the
   original's D3). 'throw_reach' the throw reach, handed to the finisher (the original's D4). 'anim_loader' the
   animation loader, handed to the finisher (the original's A4). */
void anim::advance_or_cpu_pick(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &frames_left, uint32_t &throw_reach, uint32_t &anim_record, uint32_t &anim_loader, ram_ref<struct player> p_player)
{
	advance_or_finish((int16_t)p_player->anim_frame < 0, 22, 20, 10, cammy_cpu_neutral_pick, frame_word, loader_facing, frames_left, throw_reach, anim_loader, anim_record, p_player);
}

/* Advances the animation and, when the frame it reached has bits in the 0x7F00 field, clears that field
   (keeping the frame byte) and requests the sound 0x1270059. 'frame_word' the animation's frame word (the original's
   D1). */
void anim::frame_sound_59(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &anim_record, uint32_t &kept_pointer)
{
	cycles(18);
	anim::advance(player, frame_word, anim_record);
	const bool sound_bits = ((uint8_t)(player->anim_frame >> 8u) & 0x7Fu) != 0u;
	cycles(sound_bits ? 28 : 30);
	if (!sound_bits)
	{
		cycles(16);
		return;
	}
	player->anim_frame &= 0xFFu;
	frame_word = 0x1270059u;
	cycles(38);
	sound_req_player_saved(player, frame_word, sound_pan, third, kept_pointer);
}

/* A copy of anim::high_byte_advance_or_variant_clear (the same C, at its own addresses): Akuma's. 'frame_word' the
   animation's frame word (the original's D1). */
void anim::high_byte_advance_or_variant_clear_akuma(ram_ptr<struct player> player, uint32_t &frame_word, uint32_t &anim_record)
{
	anim::high_byte_advance_or_variant_clear(player, frame_word, anim_record);
}

namespace
{
/* Installs a record of a character's animation bank (the loader the original has once per character, at
   each of the addresses below; set_animation's tables pick them): the bank's word at d1's low word, an even
   group offset, leads from the bank to the group's table of word offsets, and d0's low byte (signed, an
   animation index) picks the record's offset there. Hands back the record's offset in d0's low word, the
   group's in d1's, the record in a0, and whether its frame word has the sign set. (Most copies double the
   index as ext.w, add.b; Bison's as a signed byte times 2: the same offset.) 'anim_index' in: the animation index
   (low byte); out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low
   word), in and out (the original's D1). 'installed_record' the animation record installed (the original's A0). */
void load_from_bank(ram_ptr<struct object> object, const uint16_t *bank, uint32_t bank_address, uint32_t &anim_index,
	uint32_t &anim_group, uint32_t &installed_record, bool &p_negative)
{
	const uint16_t group_offset = bank[(int16_t)(uint16_t)anim_group / 2];
	uint32_t anim_record = bank_address + (int16_t)group_offset;
	const uint16_t record_offset = DATA16(anim_record + (int16_t)((int8_t)anim_index * 2));
	anim_record += (int16_t)record_offset;
	object->anim_ptr = anim_record;
	object->anim_frames_left = DATA16(anim_record);
	const uint16_t frame = DATA16(anim_record + 2u);
	object->anim_frame = frame;
	cycles(132);
	set_low_word(anim_index, record_offset);
	set_low_word(anim_group, group_offset);
	installed_record = anim_record;
	p_negative = frame >> 15;
}

/* The banks' prologue entry: the animation index is the object's step index XORed with its facing (which
   it hands back in d2's low byte), d0's low word the record's offset. 'record_offset' the record offset in the group
   table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out (the
   original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record' the
   animation record installed (the original's A0). */
void load_by_facing(ram_ptr<struct object> object, const uint16_t *bank, uint32_t bank_address, uint32_t &record_offset,
	uint32_t &anim_group, uint32_t &loader_facing, uint32_t &anim_record, bool &p_negative)
{
	const uint8_t facing = object->facing;
	uint32_t index = object->step_index ^ facing;
	cycles(28);
	load_from_bank(object, bank, bank_address, index, anim_group, anim_record, p_negative);
	set_low_word(record_offset, index);
	set_low_byte(loader_facing, facing);
}

/* The banks' reset entry: the group's first animation (index 0; d0 is cleared). 'record_offset' the record offset in
   the group table, cleared on entry (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void load_first(ram_ptr<struct object> object, const uint16_t *bank, uint32_t bank_address, uint32_t &record_offset,
	uint32_t &anim_group, uint32_t &anim_record, bool &p_negative)
{
	record_offset = 0u;
	cycles(14);
	load_from_bank(object, bank, bank_address, record_offset, anim_group, anim_record, p_negative);
}
}

/* Ryu's animation bank (anim_loader_ryu_data): the prologue entry. 'record_offset' the record offset in the group
   table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out (the
   original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record' the
   animation record installed (the original's A0). */
uint32_t anim::load_ryu_by_facing(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_ryu_data, anim_loader_ryu_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Ryu's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out: the
   record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_ryu(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_ryu_data, anim_loader_ryu_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Ryu's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_ryu_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_ryu_data, anim_loader_ryu_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* E. Honda's animation bank (anim_loader_honda_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_honda_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_honda_data, anim_loader_honda_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* E. Honda's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_honda(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_honda_data, anim_loader_honda_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* E. Honda's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_honda_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_honda_data, anim_loader_honda_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Blanka's animation bank (anim_loader_blanka_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_blanka_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_blanka_data, anim_loader_blanka_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Blanka's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_blanka(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_blanka_data, anim_loader_blanka_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Blanka's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_blanka_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_blanka_data, anim_loader_blanka_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Guile's animation bank (anim_loader_guile_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_guile_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_guile_data, anim_loader_guile_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Guile's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_guile(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_guile_data, anim_loader_guile_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Guile's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_guile_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_guile_data, anim_loader_guile_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Ken's animation bank (anim_loader_ken_data): the prologue entry. 'record_offset' the record offset in the group
   table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out (the
   original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record' the
   animation record installed (the original's A0). */
uint32_t anim::load_ken_by_facing(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_ken_data, anim_loader_ken_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Ken's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out: the
   record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_ken(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_ken_data, anim_loader_ken_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Ken's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_ken_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_ken_data, anim_loader_ken_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Chun-Li's animation bank (anim_loader_chun_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_chun_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_chun_data, anim_loader_chun_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Chun-Li's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_chun(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_chun_data, anim_loader_chun_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Chun-Li's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_chun_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_chun_data, anim_loader_chun_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Zangief's animation bank (anim_loader_zangief_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_zangief_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_zangief_data, anim_loader_zangief_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Zangief's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_zangief(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_zangief_data, anim_loader_zangief_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Zangief's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_zangief_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_zangief_data, anim_loader_zangief_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Dhalsim's animation bank (anim_load_dhalsim_table_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_dhalsim_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_load_dhalsim_table_data, anim_load_dhalsim_table_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Dhalsim's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::load_dhalsim_table(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_load_dhalsim_table_data, anim_load_dhalsim_table_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Dhalsim's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_dhalsim_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_load_dhalsim_table_data, anim_load_dhalsim_table_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Dictator's animation bank (anim_loader_dictator_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_dictator_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_dictator_data, anim_loader_dictator_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Dictator's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_dictator(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_dictator_data, anim_loader_dictator_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Dictator's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_dictator_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_dictator_data, anim_loader_dictator_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Sagat's animation bank (anim_loader_sagat_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_sagat_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_sagat_data, anim_loader_sagat_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Sagat's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_sagat(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_sagat_data, anim_loader_sagat_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Sagat's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_sagat_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_sagat_data, anim_loader_sagat_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Boxer's animation bank (anim_loader_boxer_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_boxer_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_boxer_data, anim_loader_boxer_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Boxer's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_boxer(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_boxer_data, anim_loader_boxer_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Boxer's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_boxer_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_boxer_data, anim_loader_boxer_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Claw's animation bank (anim_loader_claw_data): the prologue entry. 'record_offset' the record offset in the group
   table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out (the
   original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record' the
   animation record installed (the original's A0). */
uint32_t anim::loader_claw_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_claw_data, anim_loader_claw_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Claw's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_claw(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_claw_data, anim_loader_claw_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Claw's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_claw_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_claw_data, anim_loader_claw_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Cammy's animation bank (anim_loader_cammy_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_cammy_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_cammy_data, anim_loader_cammy_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Cammy's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_cammy(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_cammy_data, anim_loader_cammy_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Cammy's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_cammy_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_cammy_data, anim_loader_cammy_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* T. Hawk's animation bank (anim_loader_hawk_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_hawk_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_hawk_data, anim_loader_hawk_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* T. Hawk's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_hawk(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_hawk_data, anim_loader_hawk_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* T. Hawk's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_hawk_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_hawk_data, anim_loader_hawk_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Fei Long's animation bank (anim_loader_fei_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::load_fei_by_facing(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_fei_data, anim_loader_fei_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Fei Long's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_fei(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_fei_data, anim_loader_fei_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Fei Long's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_fei_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_fei_data, anim_loader_fei_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Dee Jay's animation bank (anim_loader_deejay_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_deejay_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_deejay_data, anim_loader_deejay_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Dee Jay's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_deejay(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_deejay_data, anim_loader_deejay_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Dee Jay's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_deejay_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_deejay_data, anim_loader_deejay_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Akuma's animation bank (anim_loader_akuma_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_akuma_prologue(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(object, anim_loader_akuma_data, anim_loader_akuma_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Akuma's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_akuma(ram_ptr<struct object> object, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(object, anim_loader_akuma_data, anim_loader_akuma_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Akuma's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_akuma_reset(ram_ptr<struct object> object, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(object, anim_loader_akuma_data, anim_loader_akuma_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Akuma's (the CPU's row 0x21) animation bank (anim_loader_akuma_cpu_data): the prologue entry. 'record_offset' the
   record offset in the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank
   (low word), in and out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the
   original's D2). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_akuma_cpu_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_akuma_cpu_data, anim_loader_akuma_cpu_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Akuma's (the CPU's row 0x21) animation bank: the animation d0's low byte picks. 'anim_index' in: the animation
   index (low byte); out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank
   (low word), in and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_akuma_cpu(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_akuma_cpu_data, anim_loader_akuma_cpu_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Akuma's (the CPU's row 0x21) animation bank: the group's first animation. 'record_offset' the record's offset in
   the group's table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and
   out (low word) (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_akuma_cpu_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_akuma_cpu_data, anim_loader_akuma_cpu_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Ryu's animation bank (anim_loader_old_ryu_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_old_ryu_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_ryu_data, anim_loader_old_ryu_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Ryu's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_ryu(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_ryu_data, anim_loader_old_ryu_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Ryu's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_ryu_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_ryu_data, anim_loader_old_ryu_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old E. Honda's animation bank (anim_loader_old_honda_data): the prologue entry. 'record_offset' the record offset
   in the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_honda_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_honda_data, anim_loader_old_honda_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old E. Honda's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_honda(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_honda_data, anim_loader_old_honda_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old E. Honda's animation bank: the group's first animation. 'record_offset' the record's offset in the group's
   table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word)
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_honda_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_honda_data, anim_loader_old_honda_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Blanka's animation bank (anim_loader_old_blanka_data): the prologue entry. 'record_offset' the record offset
   in the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_blanka_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_blanka_data, anim_loader_old_blanka_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Blanka's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_blanka(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_blanka_data, anim_loader_old_blanka_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Blanka's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_blanka_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_blanka_data, anim_loader_old_blanka_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Guile's animation bank (anim_loader_old_guile_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_guile_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_guile_data, anim_loader_old_guile_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Guile's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_guile(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_guile_data, anim_loader_old_guile_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Guile's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_guile_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_guile_data, anim_loader_old_guile_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Ken's animation bank (anim_loader_old_ken_data): the prologue entry. 'record_offset' the record offset in the
   group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2). 'anim_record'
   the animation record installed (the original's A0). */
uint32_t anim::loader_old_ken_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_ken_data, anim_loader_old_ken_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Ken's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte); out:
   the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in and out
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_ken(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_ken_data, anim_loader_old_ken_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Ken's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_ken_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_ken_data, anim_loader_old_ken_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Chun-Li's animation bank (anim_loader_old_chun_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_chun_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_chun_data, anim_loader_old_chun_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Chun-Li's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_chun(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_chun_data, anim_loader_old_chun_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Chun-Li's animation bank: the group's first animation. 'record_offset' the record's offset in the group's
   table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word)
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_chun_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_chun_data, anim_loader_old_chun_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Zangief's animation bank (anim_loader_old_zangief_data): the prologue entry. 'record_offset' the record offset
   in the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_zangief_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_zangief_data, anim_loader_old_zangief_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Zangief's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_zangief(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_zangief_data, anim_loader_old_zangief_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Zangief's animation bank: the group's first animation. 'record_offset' the record's offset in the group's
   table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word)
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_zangief_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_zangief_data, anim_loader_old_zangief_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Dhalsim's animation bank (anim_loader_old_dhalsim_data): the prologue entry. 'record_offset' the record offset
   in the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_dhalsim_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_dhalsim_data, anim_loader_old_dhalsim_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Dhalsim's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_dhalsim(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_dhalsim_data, anim_loader_old_dhalsim_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Dhalsim's animation bank: the group's first animation. 'record_offset' the record's offset in the group's
   table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word)
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_dhalsim_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_dhalsim_data, anim_loader_old_dhalsim_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Dictator's animation bank (anim_loader_old_dictator_data): the prologue entry. 'record_offset' the record
   offset in the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low
   word), in and out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's
   D2). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_dictator_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_dictator_data, anim_loader_old_dictator_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Dictator's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_dictator(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_dictator_data, anim_loader_old_dictator_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Dictator's animation bank: the group's first animation. 'record_offset' the record's offset in the group's
   table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word)
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_dictator_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_dictator_data, anim_loader_old_dictator_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Sagat's animation bank (anim_loader_old_sagat_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_sagat_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_sagat_data, anim_loader_old_sagat_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Sagat's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_sagat(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_sagat_data, anim_loader_old_sagat_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Sagat's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_sagat_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_sagat_data, anim_loader_old_sagat_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Boxer's animation bank (anim_loader_old_boxer_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_boxer_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_boxer_data, anim_loader_old_boxer_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Boxer's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_boxer(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_boxer_data, anim_loader_old_boxer_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Boxer's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_boxer_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_boxer_data, anim_loader_old_boxer_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Claw's animation bank (anim_loader_old_claw_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_claw_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_claw_data, anim_loader_old_claw_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Claw's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_claw(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_claw_data, anim_loader_old_claw_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Claw's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_claw_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_claw_data, anim_loader_old_claw_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Cammy's animation bank (anim_loader_old_cammy_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_cammy_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_cammy_data, anim_loader_old_cammy_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Cammy's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_cammy(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_cammy_data, anim_loader_old_cammy_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Cammy's animation bank: the group's first animation. 'record_offset' the record's offset in the group's table
   (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word) (the
   original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_cammy_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_cammy_data, anim_loader_old_cammy_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old T. Hawk's animation bank (anim_loader_old_hawk_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_hawk_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_hawk_data, anim_loader_old_hawk_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old T. Hawk's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_hawk(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_hawk_data, anim_loader_old_hawk_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old T. Hawk's animation bank: the group's first animation. 'record_offset' the record's offset in the group's
   table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word)
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_hawk_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_hawk_data, anim_loader_old_hawk_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Fei Long's animation bank (anim_loader_old_fei_data): the prologue entry. 'record_offset' the record offset in
   the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in and
   out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_fei_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_fei_data, anim_loader_old_fei_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Fei Long's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_fei(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_fei_data, anim_loader_old_fei_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Fei Long's animation bank: the group's first animation. 'record_offset' the record's offset in the group's
   table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word)
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_fei_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_fei_data, anim_loader_old_fei_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}

/* Old Dee Jay's animation bank (anim_loader_old_deejay_data): the prologue entry. 'record_offset' the record offset
   in the group table (low word), out (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'loader_facing' the facing the prologue leaves (low byte) (the original's D2).
   'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_deejay_prologue(uint32_t object_address, uint32_t &record_offset, uint32_t &anim_group, uint32_t &loader_facing, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_by_facing(pointer_to(object_address), anim_loader_old_deejay_data, anim_loader_old_deejay_data_ADDRESS, record_offset, anim_group, loader_facing, anim_record, p_negative);
	return anim_record;
}

/* Old Dee Jay's animation bank: the animation d0's low byte picks. 'anim_index' in: the animation index (low byte);
   out: the record offset (low word) (the original's D0). 'anim_group' the group offset in the bank (low word), in
   and out (the original's D1). 'anim_record' the animation record installed (the original's A0). */
uint32_t anim::loader_old_deejay(uint32_t object_address, uint32_t &anim_index, uint32_t &anim_group, bool &p_negative)
{
	uint32_t anim_record = 0;
	load_from_bank(pointer_to(object_address), anim_loader_old_deejay_data, anim_loader_old_deejay_data_ADDRESS, anim_index, anim_group, anim_record, p_negative);
	return anim_record;
}

/* Old Dee Jay's animation bank: the group's first animation. 'record_offset' the record's offset in the group's
   table (cleared on entry) (the original's D0). 'group_offset' the group's offset in the bank, in and out (low word)
   (the original's D1). 'anim_record' the animation record installed (the original's A0). */
void anim::loader_old_deejay_reset(uint32_t object_address, uint32_t &record_offset, uint32_t &group_offset, uint32_t &anim_record, bool &p_negative)
{
	load_first(pointer_to(object_address), anim_loader_old_deejay_data, anim_loader_old_deejay_data_ADDRESS, record_offset, group_offset, anim_record, p_negative);
}
