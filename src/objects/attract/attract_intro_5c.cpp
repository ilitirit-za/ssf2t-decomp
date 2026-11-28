/**
 *    Name:        objects/attract/attract_intro_5c.cpp
 *    Description: the attract intro's object of type 0x5C (class 0x08): the vortex, which spawns its particles
 *                 (type 0x5B) in growing waves and drives their spin (rise_speed) and pull (fall_speed)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05BDBE's table), called by the class-0x08 object loop: start, spawn, free. 'unused' unused
   word (the original's D0). 'jump_offset' word whose low half takes the step's jump-table offset (the original's
   D1). */
void attract_intro_5c::step(uint32_t unused, uint32_t &jump_offset, uint32_t &cleared, uint32_t &last_particle)
{
	const uint16_t state = object->state;
	uint32_t offset = attract_intro_5c_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case START:
		start();
		break;
	case SPAWN:
		spawn(offset, cleared, last_particle);
		break;
	case FREE:
	case FREE_2:
		free();
		break;
	default:
		invalid_jump(attract_intro_5c_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* State START: no particles spawned yet, the first wave on the next frame. */
void attract_intro_5c::start(void)
{
	object->state += 2u;
	my.spawn_index = 0u;
	object->timer = 0u;
	object->timer_b = 1u;
	cycles(64);
}

/* State SPAWN: every four frames, a wave of particles, four more than the last (5, 9, ... 25: past the wave
   of 0x18 more it is done); speeds the spin up by 0x14 to 0x400 and the pull by 0x4000 to 0xA0000. A4 the
   last particle spawned, as the original leaves A4. 'rng_taps' the random number's taps as rng leaves them (the
   original's D1). 'cleared' 0, as the particle spawn leaves it (the original's D2). 'last_particle' the last
   particle spawned (the original's A4). */
void attract_intro_5c::spawn(uint32_t &rng_taps, uint32_t &cleared, uint32_t &last_particle)
{

	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (ran_out)
	{
		object->timer = 0u;
		object->timer_b = 4u;
		my.spawn_index += 4u;
		uint16_t count = my.spawn_index;
		cycles(44);
		do
		{
			cycles(18);
			cleared = particle_spawn(rng_taps, last_particle);
			count--;
			cycles((count != 0xFFFFu) ? 10 : 14);
		} while (count != 0xFFFFu);
		cycles((my.spawn_index != 0x18u) ? 26 : 24);
		if (my.spawn_index == 0x18u)
		{
			object->state += 2u;
			cycles(16);
		}
	}

	my.rise_speed += 0x14u;
	cycles((int16_t)my.rise_speed <= 0x400 ? 46 : 44);
	if ((int16_t)my.rise_speed > 0x400)
	{
		my.rise_speed = 0x400u;
		cycles(16);
	}
	my.fall_speed += 0x4000u;
	const uint16_t pull = (uint16_t)(my.fall_speed >> 16u);
	cycles((int16_t)pull <= 0xA ? 58 : 56);
	if ((int16_t)pull > 0xA)
	{
		my.fall_speed = (my.fall_speed & 0xFFFFu) | 0xA0000u;
		cycles(16);
	}
	cycles(16);
}

/* State FREE: frees its slot. */
void attract_intro_5c::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* Spawns a particle (type 0x5B) of its own at the distance 0x40, with a random angle and, from its tables, a
   random radius (the table's name says spawn_delay: the particle reads the word as its orbit's radius), word
   0x90 (child_x) and wait. Hands back the particle (or what obj8_alloc left) in A4, 0 in D2. 'rng_taps' the random
   number's taps as rng leaves them (the original's D1). 'cleared' 0, as the original leaves it (the original's D2).
   'particle_address' the particle spawned, or what obj8_alloc left (the original's A4). */
uint32_t attract_intro_5c::particle_spawn(uint32_t &rng_taps, uint32_t &particle_address)
{
	uint32_t cleared = 0;
	const uint32_t owner = address_of(object);
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	bool zero = false;

	cleared = 0u;
	cycles(22);
	ignored = obj8_alloc(ignored_2, particle_address, zero);
	cycles(zero ? 10 : 8);
	if (!zero)
	{
		const ram_ptr<struct object> particle = pointer_to(particle_address);
		particle->active = 1u;
		particle->obj_type = OBJ_ATTRACT_INTRO_5B;
		particle->plane_sel = 0xFFu;
		particle->owner = (uint16_t)(owner >> 16u);
		particle->owner_low = (uint16_t)owner;
		particle->attract_intro_5b.orbit_offset = 0x40u;
		uint32_t random = 0;
		cycles(98);
		random = rng(ignored_3, zero);
		particle->step_index = random;
		cycles(30);
		random = rng(ignored_3, zero);
		particle->attract_intro_5b.orbit_radius = attract_intro_5c_child_spawn_spawn_delay[(random & 0x3Eu) / 2u];
		cycles(48);
		random = rng(ignored_3, zero);
		particle->attract_intro_5c.child_x = attract_intro_5c_child_spawn_child_x[(random & 0xEu) / 2u];
		cycles(48);
		random = rng(rng_taps, zero);
		const uint32_t wait = attract_intro_5c_particle_spawn_data[(random & 0xEu) / 2u];
		particle->timer = (uint8_t)(wait >> 8u);
		particle->timer_b = (uint8_t)wait;
		cycles(30);
	}
	cycles(16);
	return cleared;
}
