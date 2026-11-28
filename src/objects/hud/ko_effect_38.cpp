/**
 *    Name:        objects/hud/ko_effect_38.cpp
 *    Description: the object of type 0x38: the KO's slowdown, set once its owner's hit freeze is over
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Sets the KO's slowdown (0x3C frames at every second frame, variant 0; else 0xB4 at every third) and frees
   itself: at once with a spawn parameter, else once its owner's hit freeze is over. In a linked game
   without damage it only frees itself. Hands back the actor in A4: the owner once it was read, else the
   caller's. */
uint32_t ko_effect_38::step(ram_ptr<struct actor> actor)
{
	const auto slow_down_and_free = [&] {
		slowdown = 0x3Cu;
		frame_skip_count = 2u;
		frame_skip_reload = 2u;
		cycles((object->variant == 0u) ? 70 : 68);
		if (object->variant != 0u)
		{
			slowdown = 0xB4u;
			frame_skip_count = 3u;
			frame_skip_reload = 3u;
			cycles(48);
		}
		cycles(10);
		obj8_free(address_of(object));
	};

	const uint8_t no_damage = linked_no_damage;
	cycles((no_damage != 0u) ? 22 : 20);
	if (no_damage != 0u)
	{
		ko_effect_spawned = 0u;
		cycles(26);
		obj8_free(address_of(object));
		return address_of(actor);
	}
	cycles((object->spawn_param != 0u) ? 22 : 20);
	if (object->spawn_param != 0u)
	{
		slow_down_and_free();
		return address_of(actor);
	}
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	cycles((owner->hitfreeze_counter == 0u) ? 34 : 32);
	if (owner->hitfreeze_counter != 0u)
	{
		cycles(16);
		return address_of(owner);
	}
	slow_down_and_free();
	return address_of(owner);
}
