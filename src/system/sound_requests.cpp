/**
 *    Name:        system/sound_requests.cpp
 *    Description: the sound requests: their ring (filled by the game, drained into the QSound board's shared
 *                 registers a request a frame) and the many ways of posting one: commands, plain ids, panned
 *                 by side, facing or x, the players' voices
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A request is three longwords in a 16-byte slot of the ring at 0xFF0A7E (sound_req_ring, 0x100 slots):
 *    D1 the sound (its id in the low word; a second id in the high word, swapped in for player 2 where a
 *    poster does so), D2 its pan and level (the pan in bits 15..8), D3 a third word. The posters keep D1,
 *    D2, D3, D5 and A4 in fixed work RAM (sound_req_save) and give them back after (sound_request_restore).
 *    A command is an id 0xFF00..0xFF0B, posted without the demonstration's test (sound_req_ring_put).
 */
#include "game.h"
#include "game/music.h"

/* Posts the command 'request' (an id 0xFF00..0xFF0B, with an argument in the high word for some) to the
   ring with D2 and D3 zero, D1 to D3 saved around it; 'setup_cycles' the cycles of the instructions that
   made the request. D1 and D3 as the original leaves D1 and D3 before the restore (which overwrites
   them). The original has it in sound_req_ff01, _ff03, _ff05, _ff0a, sound_req_ff02_id and
   sound_req_id_and_ff07. 'kept_id' the caller's sound word, saved around the request (the original's D1). 'kept_pan'
   the caller's pan word, saved around the request (the original's D2). 'kept_third' the caller's third word, saved
   around the request (the original's D3). */
static void post_command(uint32_t request, uint16_t setup_cycles, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(kept_id, kept_pan, kept_third, 0u, kept_pointer);
	cycles(setup_cycles);
	const uint32_t sound_pan = 0u;
	const uint32_t third = 0u;
	cycles(26);
	sound_req_ring_put(request, sound_pan, third);
	cycles(10);
	kept_id = request;
	kept_third = third;
	sound_request_restore(kept_id, kept_pan, kept_third, ignored, kept_pointer);
}

/* Posts the sound in D1 (sound_req_post) with the fixed pan 'sound_pan' and D3 zero, D1 to D3 saved
   around it. The original has it three times (sound_req_pan_fixed, sound_req_centred_1000,
   sound_req_centred). 'kept_pan' the caller's pan word, saved around the request (the original's D2). 'kept_third'
   the caller's third word, saved around the request (the original's D3). 'kept_pointer' the caller's pointer, saved
   around the request (the original's A4). */
static void post_fixed_pan(uint32_t sound_pan, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(sound_id, kept_pan, kept_third, 0u, kept_pointer);
	const uint32_t third = 0u;
	cycles(34);
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
	cycles(10);
	kept_third = third;
	sound_request_restore(sound_id, kept_pan, kept_third, ignored, kept_pointer);
}

/* A frame's sound: the mono or stereo setting (cfg_sound_stereo) given to the sound CPU again, then, when
   the ring holds a request and the sound CPU has taken the last one (0x61801F reads 0xFF), the next
   request's bytes 0-3 and 5-11 written into its shared registers and 0x61801F cleared for it to take. */
void sound_ring_drain(void)
{
	io_write8(QSOUND_RAM_619FFD, 0u);
	const uint8_t stereo = cfg_sound_stereo;
	cycles((stereo == 0u) ? 42 : 40);
	if (stereo != 0u)
	{
		io_write8(QSOUND_RAM_619FFD, 0xFFu);
		cycles(20);
	}
	uint16_t read = sound_req_read;
	const uint16_t write = sound_req_write;
	cycles((read == write) ? 34 : 32);
	if (read != write)
	{
		const uint8_t taken = io_read8(QSOUND_RAM_61801F);
		cycles((taken != 0xFFu) ? 30 : 28);
		if (taken == 0xFFu)
		{
			read = sound_req_read;
			io_write8(QSOUND_RAM_618007, sound_req_ring((uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_618009, sound_req_ring(1 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_618001, sound_req_ring(2 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_618003, sound_req_ring(3 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_61800D, sound_req_ring(5 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_61800F, sound_req_ring(6 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_618011, sound_req_ring(7 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_618017, sound_req_ring(8 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_618019, sound_req_ring(9 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_618013, sound_req_ring(10 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_618015, sound_req_ring(11 + (uint32_t)(int16_t)read));
			io_write8(QSOUND_RAM_61801F, 0u);
			sound_req_read = (read + 0x10u) & 0xFF0u;
			cycles(354);
		}
	}
	cycles(16);
}

/* Posts a request (sound_req_ring_put), but not in the demonstration (demo_input_mode) unless the
   demonstration's sound is on (cfg_demo_sound) or it is an ending's fight. 'third' the request's third
   longword (the original's D3). Returns A4: the ring, or 'kept_pointer' (the caller's A4) when nothing was
   posted. */
uint32_t sound_req_post(uint32_t sound_id, uint32_t sound_pan, uint32_t third, uint32_t kept_pointer)
{
	const uint8_t demo_sound = cfg_demo_sound;
	cycles((demo_sound != 0u) ? 22 : 20);
	if (demo_sound == 0u)
	{
		const uint8_t ending = ending_fight;
		cycles((ending != 0u) ? 22 : 20);
		if (ending == 0u)
		{
			const uint8_t demo = demo_input_mode;
			cycles((demo != 0u) ? 22 : 20);
			if (demo != 0u)
			{
				cycles(16);
				return kept_pointer;
			}
		}
	}
	return sound_req_ring_put(sound_id, sound_pan, third);
}

/* Writes a request (the three longwords) into the ring's next slot and moves its write cursor on
   (sound_req_write, wrapping at 0x1000); 'third' its third longword (the original's D3). Returns the ring
   (A4). */
uint32_t sound_req_ring_put(uint32_t sound_id, uint32_t sound_pan, uint32_t third)
{
	const uint32_t ring = 0xFFFF0A7Eu;
	const uint16_t write = sound_req_write;
	AT32(sound_req_ring((uint32_t)(int16_t)write), -3) = sound_id;
	AT32(sound_req_ring(4 + (uint32_t)(int16_t)write), -3) = sound_pan;
	AT32(sound_req_ring(8 + (uint32_t)(int16_t)write), -3) = third;
	sound_req_write = (write + 0x10u) & 0xFF0u;
	cycles(118);
	return ring;
}

/* Posts the commands 0xFF00 and 0xFF0B, D1 to D3 saved around them. 'kept_id' the caller's sound word, saved around
   the request (the original's D1). 'kept_pan' the caller's pan word, saved around the request (the original's D2).
   'kept_third' the caller's third word, saved around the request (the original's D3). 'kept_pointer' the caller's
   pointer, saved around the request (the original's A4). */
void sound_req_command(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(kept_id, kept_pan, kept_third, 0u, kept_pointer);
	uint32_t request = 0xFF00u;
	uint32_t sound_pan = 0u;
	uint32_t third = 0u;
	cycles(38);
	sound_req_ring_put(request, sound_pan, third);
	cycles(10);
	request = 0xFF0Bu;
	sound_pan = 0u;
	third = 0u;
	cycles(38);
	sound_req_ring_put(request, sound_pan, third);
	cycles(10);
	kept_id = request;
	kept_third = third;
	sound_request_restore(kept_id, kept_pan, kept_third, ignored, kept_pointer);
}

/* Posts the command 0xFF01 (post_command). 'kept_id' the caller's sound word, saved around the request (the
   original's D1). 'kept_pan' the caller's pan word, saved around the request (the original's D2). 'kept_third' the
   caller's third word, saved around the request (the original's D3). */
void sound_req_ff01(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	post_command(0xFF01u, 22u, kept_id, kept_pan, kept_third, kept_pointer);
}

/* Posts the command 0xFF02 with 'id' in its high word (post_command). 'kept_id' the caller's sound word, saved
   around the request (the original's D1). 'kept_pan' the caller's pan word, saved around the request (the original's
   D2). 'kept_third' the caller's third word, saved around the request (the original's D3). */
void sound_req_ff02_id(uint8_t id, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t request = id;
	request = (request << 16) | (request >> 16) | 0xFF02u;
	post_command(request, 34u, kept_id, kept_pan, kept_third, kept_pointer);
}

/* Posts the command 0xFF02 for 0xE, or 0xC for player 2 (sound_req_ff02_id). 'kept_id' the caller's sound word,
   saved around the request (the original's D1). 'kept_pan' the caller's pan word, saved around the request (the
   original's D2). 'kept_third' the caller's third word, saved around the request (the original's D3). */
void sound_req_ff02(ram_ptr<struct player> player, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint8_t id = 0xEu;
	const uint8_t index = player->index;
	cycles((index == 0u) ? 30 : 28);
	if (index != 0u)
	{
		id = 0xCu;
		cycles(8);
	}
	cycles(10);
	sound_req_ff02_id(id, kept_id, kept_pan, kept_third, kept_pointer);
}

/* Posts the command 0xFF02 for 0xE, or 0xC for player 1 (sound_req_ff02_id). 'kept_id' the caller's sound word,
   saved around the request (the original's D1). 'kept_pan' the caller's pan word, saved around the request (the
   original's D2). 'kept_third' the caller's third word, saved around the request (the original's D3). */
void sound_req_by_player_index(ram_ptr<struct player> player, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint8_t id = 0xEu;
	const uint8_t index = player->index;
	cycles((index != 0u) ? 30 : 28);
	if (index == 0u)
	{
		id = 0xCu;
		cycles(8);
	}
	cycles(10);
	sound_req_ff02_id(id, kept_id, kept_pan, kept_third, kept_pointer);
}

/* Posts the command 0xFF03 (post_command). 'kept_id' the caller's sound word, saved around the request (the
   original's D1). 'kept_pan' the caller's pan word, saved around the request (the original's D2). 'kept_third' the
   caller's third word, saved around the request (the original's D3). */
void sound_req_ff03(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	post_command(0xFF03u, 22u, kept_id, kept_pan, kept_third, kept_pointer);
}

/* Posts the command 0xFF05 (post_command). 'kept_id' the caller's sound word, saved around the request (the
   original's D1). 'kept_pan' the caller's pan word, saved around the request (the original's D2). 'kept_third' the
   caller's third word, saved around the request (the original's D3). */
void sound_req_ff05(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	post_command(0xFF05u, 22u, kept_id, kept_pan, kept_third, kept_pointer);
}

/* Posts the command 0xFF07 with 'id' in its high word (post_command). 'sound_id' the sound to post, given back as
   the caller saved it (the original's D1). 'sound_pan' the caller's pan word, saved around the request (the
   original's D2). 'third' the caller's third word, saved around the request (the original's D3). 'kept_pointer' the
   caller's pointer, saved around the request (the original's A4). */
void sound_req_id_and_ff07(uint16_t id, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t request = id;
	request = (request << 16) | (request >> 16) | 0xFF07u;
	post_command(request, 26u, sound_id, sound_pan, third, kept_pointer);
}

/* Posts the command 0xFF0A (post_command); D1 and A4 the caller's to save, not handed back. 'kept_id' the caller's
   sound word, saved around the request (the original's D1). 'spare_word' a word the command leaves untouched (the
   original's D1). 'kept_pan' the caller's pan word, saved around the request (the original's D2). 'kept_third' the
   caller's third word, saved around the request (the original's D3). */
void sound_req_ff0a(uint32_t kept_id, uint32_t kept_pointer, uint32_t &kept_pan, uint32_t &kept_third)
{
	uint32_t spare_word = 0;
	post_command(0xFF0Au, 22u, kept_id, kept_pan, kept_third, kept_pointer);
}

/* Posts the sound pair 0x0119/0x0051 panned by the player's x (sound_req_player), D1 to D3 saved
   around it. 'sound_id' the sound to post, given back as the caller saved it (the original's D1). 'sound_pan' the
   caller's pan word, saved around the request (the original's D2). 'third' the caller's third word, saved around the
   request (the original's D3). 'kept_pointer' the caller's pointer, saved around the request (the original's A4). */
void sound_req_pair(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
	sound_id = 0x1190051u;
	cycles(22);
	sound_req_player(player, sound_id, sound_pan, third, ignored, kept_pointer);
}

/* Posts the sound pair in D1 (halves swapped for player 2) panned to one side: 0x30020, or 0x42020 when
   'step_index' is set; D1 to D3 saved around it. D1 0 before the restore. 'sound_id' the sound pair to post, given
   back as the caller saved it (the original's D1). 'kept_pan' the caller's pan word, saved around the request (the
   original's D2). 'kept_pointer' the caller's pointer, saved around the request (the original's A4). */
void sound_req_side_of(uint8_t step_index, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sounds = sound_id;
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(sounds, kept_pan, third, 0u, kept_pointer);
	const uint8_t index = player->index;
	cycles((index == 0u) ? 22 : 20);
	if (index != 0u)
	{
		sounds = (sounds << 16) | (sounds >> 16);
		cycles(14);
	}
	uint32_t sound_pan = 0x30020u;
	cycles((step_index == 0u) ? 26 : 24);
	if (step_index != 0u)
	{
		sound_pan = 0x42020u;
		cycles(12);
	}
	cycles(18);
	sound_req_post(sounds, sound_pan, third, kept_pointer);
	cycles(10);
	sound_id = 0u;
	sound_request_restore(sound_id, kept_pan, third, ignored, kept_pointer);
}

/* Posts the sound pair in p_d1 panned by the player's facing (sound_req_side). 'sound_id' the sound to post, given
   back as the caller saved it (the original's D1). 'sound_pan' the caller's pan word, saved around the request (the
   original's D2). 'third' the caller's third word, saved around the request (the original's D3). 'kept_pointer' the
   caller's pointer, saved around the request (the original's A4). */
void sound_req_by_facing(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t facing = player->facing;
	cycles(12);
	sound_req_side(facing, player, sound_id, sound_pan, third, kept_pointer);
}

/* Posts the sound pair in D1 (halves swapped for player 2) panned to one side: 0x30020, or 0x42020 when
   'side' is set; D1 to D3 saved around it. D1 0 before the restore. sound_req_side_of with a shorter
   swap. 'sound_id' the sound pair to post, given back as the caller saved it (the original's D1). 'kept_pan' the
   caller's pan word, saved around the request (the original's D2). 'kept_pointer' the caller's pointer, saved around
   the request (the original's A4). */
void sound_req_side(uint8_t side, ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sounds = sound_id;
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(sounds, kept_pan, third, 0u, kept_pointer);
	const uint8_t index = player->index;
	cycles((index == 0u) ? 22 : 20);
	if (index != 0u)
	{
		sounds = (sounds << 16) | (sounds >> 16);
		cycles(4);
	}
	uint32_t sound_pan = 0x30020u;
	cycles((uint8_t)side == 0u ? 26 : 24);
	if ((uint8_t)side != 0u)
	{
		sound_pan = 0x42020u;
		cycles(12);
	}
	cycles(18);
	sound_req_post(sounds, sound_pan, third, kept_pointer);
	cycles(10);
	sound_id = 0u;
	sound_request_restore(sound_id, kept_pan, third, ignored, kept_pointer);
}

/* Posts the sound pair in D1 (halves swapped when the actor's +0x381 is set: the second player's)
   panned by the actor at 'actor_address's x (sound_pan_from_x) with 0x30020 set, and 0x10000 more when its +0x12 is
   set; D1 to D3 saved around it. D1 0 and D2 the pan before the restore. 'sound_id' the sound pair to post, given
   back as the caller saved it (the original's D1). 'kept_pan' the caller's pan word, saved around the request (the
   pan before the restore) (the original's D2). 'kept_pointer' the caller's pointer, saved around the request (the
   original's A4). */
void sound_req_object_panned(uint32_t actor_address, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sounds = sound_id;
	uint32_t ignored = 0;

	const uint8_t louder = mem_read8(actor_address + 0x12u);
	cycles(30);
	sound_req_save(sounds, kept_pan, third, 0u, kept_pointer);
	cycles(18);
	uint32_t sound_pan = sound_pan_from_x(actor_address);
	const uint8_t second = mem_read8(actor_address + 0x381u);
	cycles((second == 0u) ? 22 : 20);
	if (second != 0u)
	{
		sounds = (sounds << 16) | (sounds >> 16);
		cycles(4);
	}
	sound_pan |= 0x20u;
	sound_pan |= 0x30000u;
	cycles((louder == 0u) ? 54 : 52);
	if (louder != 0u)
	{
		sound_pan += 0x10000u;
		cycles(16);
	}
	cycles(18);
	sound_req_post(sounds, sound_pan, third, kept_pointer);
	cycles(10);
	sound_id = 0u;
	kept_pan = sound_pan;
	sound_request_restore(sound_id, kept_pan, third, ignored, kept_pointer);
}

/* Posts the sound pair in p_d1 (halves swapped when obj_work_81 of the record 0x300 on is set) panned by
   the object's facing: 0x30020, or 0x41020 facing right; D1 to D3 saved around it. p_d1 0 before the
   restore. 'sound_id' the sound to post, given back as the caller saved it (the original's D1). 'kept_pan' the
   caller's pan word, saved around the request (the original's D2). 'third' the request's third word, saved around it
   (the original's D3). 'kept_pointer' the caller's pointer, saved around the request (the original's A4). */
void sound_req_object_facing(ram_ptr<struct object> object, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sounds = sound_id;
	uint32_t ignored = 0;

	const uint8_t facing = object->facing;
	cycles(30);
	sound_req_save(sounds, kept_pan, third, 0u, kept_pointer);
	const uint8_t second = OBJECT(address_of(object) + 0x300u)->obj_work_81;
	cycles((second == 0u) ? 22 : 20);
	if (second != 0u)
	{
		sounds = (sounds << 16) | (sounds >> 16);
		cycles(4);
	}
	uint32_t sound_pan = 0x30020u;
	cycles((facing == 0u) ? 26 : 24);
	if (facing != 0u)
	{
		sound_pan = 0x41020u;
		cycles(12);
	}
	cycles(18);
	sound_req_post(sounds, sound_pan, third, kept_pointer);
	cycles(10);
	sound_id = 0u;
	sound_request_restore(sound_id, kept_pan, third, ignored, kept_pointer);
}

/* Posts the sound in p_d1 with pan 0 (post_fixed_pan). 'sound_id' the sound to post, given back as the caller saved
   it (the original's D1). 'sound_pan' the caller's pan word, saved around the request (the original's D2). 'third'
   the caller's third word, saved around the request (the original's D3). 'kept_pointer' the caller's pointer, saved
   around the request (the original's A4). */
void sound_req_pan_fixed(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	post_fixed_pan(0u, sound_id, sound_pan, third, kept_pointer);
}

/* Posts the sound in D1 with pan 0x1000 (post_fixed_pan). 'sound_pan' the caller's pan word, saved around the
   request (the original's D2). 'third' the caller's third word, saved around the request (the original's D3).
   'kept_pointer' the caller's pointer, saved around the request (the original's A4). */
void sound_req_centred_1000(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	post_fixed_pan(0x1000u, sound_id, sound_pan, third, kept_pointer);
}

/* Posts the sound in p_d1 with pan 0x2000 (post_fixed_pan). 'sound_id' the sound to post, given back as the caller
   saved it (the original's D1). 'sound_pan' the caller's pan word, saved around the request (the original's D2).
   'third' the caller's third word, saved around the request (the original's D3). 'kept_pointer' the caller's pointer,
   saved around the request (the original's A4). */
void sound_req_centred(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	post_fixed_pan(0x2000u, sound_id, sound_pan, third, kept_pointer);
}

/* Posts the sound pair in D1 (halves swapped for player 2) panned by the object's x
   (sound_pan_from_x), with A4 0 for sound_req_post; then gives back the saved D1 to D3 (the caller saved
   them). D2 the pan. 'sound_id' the sound pair to post, given back as the caller saved it (the original's D1).
   'sound_pan' the pan by the object's x, then the caller's pan word as saved (the original's D2). */
void sound_req_pan_x(ram_ptr<struct player> player, ram_ptr<struct object> object, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sounds = sound_id;
	const uint32_t zero_pointer = 0;
	uint32_t ignored = 0;

	const uint8_t index = player->index;
	cycles((index == 0u) ? 22 : 20);
	if (index != 0u)
	{
		sounds = (sounds << 16) | (sounds >> 16);
		cycles(14);
	}
	cycles(22);
	sound_pan = sound_pan_from_x(address_of(object));
	cycles(18);
	sound_req_post(sounds, sound_pan, third, zero_pointer);
	cycles(10);
	sound_id = 0u;
	sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
}

/* Saves D1 to D3, then posts the sound pair in p_d1 panned by the player's x (sound_req_player). 'sound_id' the
   sound to post, given back as the caller saved it (the original's D1). 'sound_pan' the caller's pan word, saved
   around the request (the original's D2). 'third' the caller's third word, saved around the request (the original's
   D3). 'kept_pointer' the caller's pointer, saved around the request (the original's A4). */
void sound_req_player_saved(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
	sound_req_player(player, sound_id, sound_pan, third, ignored, kept_pointer);
}

/* Posts the sound pair in D1 (halves swapped for player 2) panned by the player's x
   (sound_pan_from_x), with A4 0 for sound_req_post; then gives back the saved D1 to D3, D5 and A4 (the
   caller saved them). 'sound_id' the sound pair to post, given back as the caller saved it (the original's D1).
   'sound_pan' the pan by the player's x, then the caller's pan word as saved (the original's D2). */
void sound_req_player(ram_ptr<struct player> player, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_word, uint32_t &kept_pointer)
{
	uint32_t sounds = sound_id;
	const uint32_t zero_pointer = 0;

	const uint8_t index = player->index;
	cycles((index == 0u) ? 22 : 20);
	if (index != 0u)
	{
		sounds = (sounds << 16) | (sounds >> 16);
		cycles(4);
	}
	cycles(22);
	sound_pan = sound_pan_from_x(address_of(player));
	cycles(18);
	sound_req_post(sounds, sound_pan, third, zero_pointer);
	cycles(10);
	sound_id = 0u;
	sound_request_restore(sound_id, sound_pan, third, kept_word, kept_pointer);
}

/* Posts a player's voice: the sound 0x46 + ('sound_variant' & 3), 0xBC on for player 2, panned 0x42010,
   or 0x30010 facing right, D3 0x120; D1 to D3 saved around it. 'kept_id' the caller's sound word, saved around the
   request (the original's D1). 'kept_pan' the caller's pan word, saved around the request (the original's D2).
   'kept_third' the caller's third word, saved around the request (the original's D3). 'kept_pointer' the caller's
   pointer, saved around the request (the original's A4). */
void sound_req_variant(uint8_t sound_variant, ram_ptr<struct player> player, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(kept_id, kept_pan, kept_third, 0u, kept_pointer);
	uint16_t sound_id = (uint16_t)((sound_variant & 3u) + 0x46u);
	const uint8_t index = player->index;
	cycles((index == 0u) ? 42 : 40);
	if (index != 0u)
	{
		sound_id += 0xBCu;
		cycles(8);
	}
	uint32_t sound_pan = 0x42010u;
	const uint8_t facing = player->facing;
	cycles((facing == 0u) ? 34 : 32);
	if (facing != 0u)
	{
		sound_pan = 0x30010u;
		cycles(12);
	}
	const uint32_t third = 0x120u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
	cycles(10);
	kept_third = third;
	sound_request_restore(kept_id, kept_pan, kept_third, ignored, kept_pointer);
}

/* Posts the sound 0x40 (in 'sound_id's low word) with pan 0x1000 straight into the ring (sound_req_ring_put,
   no demonstration test), saving D1 with zeros for D2, D3 and A4. Returns the saved D1 as the restore
   gives it back. */
uint32_t sound_req_direct(uint32_t sound_id)
{
	uint32_t restored_word = 0, ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	set_low_word(sound_id, 0x40u);
	cycles(26);
	sound_req_save(sound_id, 0u, 0u, 0u, 0u);
	const uint32_t sound_pan = 0x1000u;
	const uint32_t third = 0u;
	cycles(34);
	sound_req_ring_put(sound_id, sound_pan, third);
	cycles(10);
	sound_request_restore(restored_word, ignored_2, ignored_3, ignored_4, ignored);
	return restored_word;
}

/* Posts the commands 0xFF05 then 0xFF03. 'kept_id' the caller's sound word, saved around the request (the original's
   D1). 'kept_pan' the caller's pan word, saved around the request (the original's D2). 'kept_third' the caller's
   third word, saved around the request (the original's D3). */
void sound_req_ff05_ff03(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	cycles(18);
	sound_req_ff05(kept_id, kept_pan, kept_third, kept_pointer);
	cycles(10);
	sound_req_ff03(kept_id, kept_pan, kept_third, kept_pointer);
}

/* Posts the sound 'id' with pan 0 and D3 zero (sound_req_post), D1 to D3 saved around it. 'kept_id' the caller's
   sound word, saved around the request (the original's D1). 'kept_pan' the caller's pan word, saved around the
   request (the original's D2). 'kept_third' the caller's third word, saved around the request (the original's D3).
   'kept_pointer' the caller's pointer, saved around the request (the original's A4). */
void sound_req_id(uint16_t id, uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(kept_id, kept_pan, kept_third, 0u, kept_pointer);
	const uint16_t sound_id = (uint16_t)id;
	const uint32_t sound_pan = 0u;
	const uint32_t third = 0u;
	cycles(30);
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
	cycles(10);
	kept_third = third;
	sound_request_restore(kept_id, kept_pan, kept_third, ignored, kept_pointer);
}

/* Keeps D1, D2, D3, D5 and A4 in the work RAM (sound_saved_*) while a request is made: the original's
   way of saving the caller's registers, in fixed places rather than on the stack. 'sound_id' the sound word to keep
   (the original's D1). 'sound_pan' the pan word to keep (the original's D2). 'third' the third word to keep (the
   original's D3). 'kept_word' the fifth word to keep (the original's D5). 'kept_pointer' the pointer to keep (the
   original's A4). */
void sound_req_save(uint32_t sound_id, uint32_t sound_pan, uint32_t third, uint16_t kept_word, uint32_t kept_pointer)
{
	uint32_t saved_id = 0, saved_pan = 0, saved_third = 0, saved_pointer = 0;
	saved_id = sound_id;
	saved_pan = sound_pan;
	saved_third = third;
	saved_pointer = kept_pointer;
	sound_saved_a4 = saved_pointer;
	sound_saved_d5 = kept_word;
	sound_saved_d1 = saved_id;
	sound_saved_d2 = saved_pan;
	sound_saved_d3 = saved_third;
	cycles(96);
}

/* Gives back the D1, D2, D3, D5 and A4 sound_req_save kept. 'sound_id' the kept sound word (the original's D1).
   'sound_pan' the kept pan word (the original's D2). 'third' the kept third word (the original's D3). 'kept_word'
   the kept fifth word (the original's D5). 'kept_pointer' the kept pointer (the original's A4). */
void sound_request_restore(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_word, uint32_t &kept_pointer)
{
	sound_id = sound_saved_d1;
	sound_pan = sound_saved_d2;
	third = sound_saved_d3;
	kept_word = sound_saved_d5;
	kept_pointer = sound_saved_a4;
	cycles(96);
}

/* Posts the stage's sound (sound_req_d5_if_akuma_data by stage_number; on stage 8, 0xD5 when
   cpu_akuma_gate says so) by sound_req_id. 'spare_word' a word the function leaves untouched (the original's D1). */
void sound_req_d5_if_akuma(uint32_t kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t spare_word = 0;
	uint32_t akuma_answer = 0;
	bool zero = false;
	uint32_t ignored = 0;

	const uint16_t stage = stage_number;
	cycles((stage != 8u) ? 26 : 24);
	if (stage == 8u)
	{
		cycles(18);
		akuma_answer = cpu_akuma_gate(zero);
		cycles((!zero) ? 10 : 8);
		if (zero)
		{
			const uint16_t sound_id = 0xD5u;
			cycles(18);
			sound_req_id(game_music_hook ? game_music_hook(sound_id) : sound_id, kept_id, kept_pan, kept_third,
				kept_pointer);
			return;
		}
	}
	const uint16_t sound_id = stage_pack_is(stage_number) ? stage_pack_music()
		: sound_req_d5_if_akuma_data[(int16_t)(stage_number * 2u) / 2];
	cycles(40);
	/* (a port's choice, game/music.h: NULL but in Training Mode) */
	sound_req_id(game_music_hook ? game_music_hook(sound_id) : sound_id, kept_id, kept_pan, kept_third, kept_pointer);
}
