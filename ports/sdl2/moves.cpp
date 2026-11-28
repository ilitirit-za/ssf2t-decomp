/**
 *    Name:        moves.cpp
 *    Description: what each character can be made to do from its controls (moves.h)
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    Each special is written once, with the buttons it takes: P or K a strength of each (the panel shows the three),
 *    PPP or KKK all three at once. NEW marks what the old versions do not have; the supers are all new.
 */
#include "moves.h"

#include "board_io.h"

#include <stdio.h>

enum
{
	S_PUNCH = 1, S_KICK = 2, S_PUNCHES = 3, S_KICKS = 4,    /* the buttons */
	S_NEW = 0x10, S_SUPER = 0x20, S_MASH = 0x40, S_HOLD = 0x80,
	S_ONE = 0x100,   /* one move whatever the strength: shown once, with the heavy button */
	S_FIXED = 0x200  /* one move, its reversal strength the step itself (Ashura Senku's direction and buttons) */
};

typedef struct
{
	const char *name;
	const char *motion;    /* (shown: the command a player would do) */
	int flags;
	int id;                /* the reversal id its strength pick publishes (src/<character>.cpp) */
	int step;              /* its reversal strength for light, medium and heavy: 0, step, 2 step (0: 2, the most
	                          common); BUTTON_BITS the button's own bit (0x10, 0x20, 0x40) */
} special;

#define BUTTON_BITS 0x10
#define HOLD_LEVEL  7    /* Balrog's Turn Punch held its longest (boxer::hold_level: 0 to 7) */

#define SPECIALS_MOST 10

typedef struct
{
	special specials[SPECIALS_MOST];
} character_moves;

#define P S_PUNCH
#define K S_KICK
static const character_moves characters[CHARACTERS] = {
	/* Ryu */ { {
		{ "Hadouken", "236", P, 0, 2 }, { "Shoryuken", "623", P, 4, 2 }, { "Tatsumaki", "214", K, 2, 2 },
		{ "Shakunetsu Hadouken", "41236", P | S_NEW, 6, 2 }, { "Shinku Hadouken", "236236", P | S_SUPER, 8, 2 } } },
	/* E. Honda */ { {
		{ "Hundred Hand Slap", "P P P", P | S_MASH, 2, 2 }, { "Super Zutsuki", "[4]6", P, 0, 2 },
		{ "Sumo Smash", "[2]8", K, 4, 2 }, { "Oicho Throw", "63214", P | S_NEW, 8, 2 },
		{ "Oni Muso", "[4]646", P | S_SUPER, 6, 2 } } },
	/* Blanka */ { {
		{ "Rolling Attack", "[4]6", P, 0, 1 }, { "Backstep Rolling", "[4]6", K | S_NEW, 6, 1 },
		{ "Vertical Rolling", "[2]8", K, 4, 1 }, { "Electric Thunder", "P P P", P | S_MASH, 2, 1 },
		{ "Ground Shave Rolling", "[4]646", P | S_SUPER, 8, BUTTON_BITS } } },
	/* Guile */ { {
		{ "Sonic Boom", "[4]6", P, 0, 1 }, { "Flash Kick", "[2]8", K, 2, 1 },
		{ "Double Somersault", "[1]319", K | S_SUPER, 4, 1 } } },
	/* Ken */ { {
		{ "Hadouken", "236", P, 0, 2 }, { "Shoryuken", "623", P, 4, 2 }, { "Tatsumaki", "214", K, 2, 2 },
		{ "Crazy Kick 1", "236", K | S_NEW | S_ONE, 8, 2 }, { "Crazy Kick 2", "632", K | S_NEW | S_ONE, 0xA, 2 },
		{ "Crazy Kick 3", "41236", K | S_NEW | S_ONE, 0xC, 2 }, { "Shoryureppa", "236236", P | S_SUPER, 6, 2 } } },
	/* Chun-Li */ { {
		{ "Kikoken", "[4]6", P, 4, 2 }, { "Spinning Bird Kick", "[4]6", K, 0, 1 },
		{ "Tenshokyaku", "[2]8", K | S_NEW, 6, 2 },
		{ "Hyakuretsukyaku", "K K K", K | S_MASH, 2, 1 }, { "Senretsukyaku", "[4]646", K | S_SUPER, 8, 2 } } },
	/* Zangief */ { {
		{ "Spinning Pile Driver", "360", P, 2, 1 }, { "Atomic Suplex", "360", K | S_NEW, 4, 1 },
		{ "Banishing Flat", "632", P | S_NEW, 0xA, 2 }, { "Double Lariat", "PPP", S_PUNCHES, 0, 2 },
		{ "Quick Lariat", "KKK", S_KICKS, 6, 2 }, { "Final Atomic Buster", "720", P | S_SUPER, 8, 1 } } },
	/* Dhalsim */ { {
		{ "Yoga Fire", "236", P, 0, 2 }, { "Yoga Flame", "41236", P, 2, 2 }, { "Yoga Blast", "41236", K | S_NEW, 8, 2 },
		{ "Yoga Teleport", "623 PPP", S_PUNCHES, 4, 2 }, { "Yoga Inferno", "4123641236", P | S_SUPER, 6, 2 } } },
	/* M. Bison */ { {
		{ "Psycho Crusher", "[4]6", P, 0, 1 }, { "Double Knee Press", "[4]6", K, 2, 1 }, { "Head Stomp", "[2]8", K, 4, 1 },
		{ "Devil Reverse", "[2]8", P, 6, 2 }, { "Knee Press Nightmare", "[4]646", K | S_SUPER, 8, 1 } } },
	/* Sagat */ { {
		{ "Tiger Shot", "236", P, 0, 2 }, { "Ground Tiger Shot", "236", K, 4, 2 }, { "Tiger Uppercut", "623", P, 2, 2 },
		{ "Tiger Knee", "2369", K, 6, 2 }, { "Tiger Genocide", "236236", K | S_SUPER, 8, 2 } } },
	/* Balrog */ { {
		{ "Dash Straight", "[4]6", P, 0, 1 }, { "Dash Upper", "[4]6", K, 2, 1 }, { "Buffalo Headbutt", "[2]8", P, 6, 1 },
		{ "Dash Low Straight", "[1]3", P | S_NEW, 0xA, 1 }, { "Dash Low Upper", "[1]3", K | S_NEW, 0xC, 1 },
		{ "Turn Punch", "hold PPP", S_PUNCHES | S_HOLD, 4, 0 }, { "Crazy Buffalo", "[4]646", P | S_SUPER, 8, 1 } } },
	/* Vega */ { {
		{ "Rolling Crystal Flash", "[4]6", P, 0, 2 }, { "Sky High Claw", "[2]8", P, 6, 2 },
		{ "Flying Barcelona", "[2]8", K, 2, 2 }, { "Scarlet Terror", "[1]6", K | S_NEW, 0xC, 2 },
		{ "Back Flip", "PPP", S_PUNCHES, 4, 2 }, { "Back Flip (kicks)", "KKK", S_KICKS, 8, 2 },
		{ "Rolling Izuna Drop", "[1]319", K | S_SUPER, 0xA, 2 } } },
	/* Cammy */ { {
		{ "Spiral Arrow", "236", K, 2, 2 }, { "Cannon Spike", "623", K, 0, 2 }, { "Spinning Knuckle", "41236", P, 4, 2 },
		{ "Hooligan Combination", "412369", P, 8, 2 }, { "Spin Drive Smasher", "236236", K | S_SUPER, 6, 2 } } },
	/* T. Hawk */ { {
		{ "Mexican Typhoon", "360", P, 4, 2 }, { "Tomahawk Buster", "623", P, 0, 2 },
		{ "Double Typhoon", "720", P | S_SUPER, 6, 1 } } },
	/* Fei Long */ { {
		{ "Rekkaken", "236", P, 0, 2 }, { "Shien Kyaku", "421", K, 2, 2 }, { "Rekku Kyaku", "412369", K | S_NEW, 6, 2 },
		{ "Rekka Shinken", "236236", P | S_SUPER, 4, 2 } } },
	/* Dee Jay */ { {
		{ "Air Slasher", "[4]6", P, 4, 2 }, { "Double Rolling Sobat", "[4]6", K, 0, 2 },
		{ "Machine Gun Upper", "[2]8", P, 2, 2 }, { "Jackknife Maximum", "[2]8", K, 6, 2 },
		{ "Sobat Carnival", "[4]646", K | S_SUPER, 8, 2 } } },
};
/* Akuma's (char_akuma: his own reversal entry, akuma_reversal_check) */
static const character_moves akuma_moves = { {
	{ "Gou Hadouken", "236", P, 0, 2 }, { "Goshoryuken", "623", P, 4, 2 }, { "Tatsumaki", "214", K, 2, 2 },
	{ "Shakunetsu Hadouken", "41236", P, 6, 2 },
	{ "Ashura Senku forward", "623 PPP", S_PUNCHES | S_FIXED, 8, 0 },
	{ "Ashura Senku forward (kicks)", "623 KKK", S_KICKS | S_FIXED, 8, 1 },
	{ "Ashura Senku back", "421 PPP", S_PUNCHES | S_FIXED, 8, 2 },
	{ "Ashura Senku back (kicks)", "421 KKK", S_KICKS | S_FIXED, 8, 3 } } };

/* The old versions' (char_old: the old_ modules' reversal entries, their own ids) */
static const character_moves old_characters[CHARACTERS] = {
	/* Ryu */ { {
		{ "Hadouken", "236", P, 0, 2 }, { "Shoryuken", "623", P, 4, 2 }, { "Tatsumaki", "214", K, 2, 2 },
		{ "Shakunetsu Hadouken", "41236", P, 6, 2 } } },
	/* E. Honda */ { {
		{ "Hundred Hand Slap", "P P P", P | S_MASH, 2, 2 }, { "Super Zutsuki", "[4]6", P, 0, 1 },
		{ "Sumo Smash", "[2]8", K, 4, 1 } } },
	/* Blanka */ { {
		{ "Rolling Attack", "[4]6", P, 0, 1 }, { "Backstep Rolling", "[4]6", K, 6, 1 },
		{ "Vertical Rolling", "[2]8", K, 4, 1 }, { "Electric Thunder", "P P P", P | S_MASH, 2, 1 } } },
	/* Guile */ { {
		{ "Sonic Boom", "[4]6", P, 0, 1 }, { "Flash Kick", "[2]8", K, 2, 1 } } },
	/* Ken */ { {
		{ "Hadouken", "236", P, 0, 2 }, { "Shoryuken", "623", P, 4, 2 }, { "Tatsumaki", "214", K, 2, 2 } } },
	/* Chun-Li */ { {
		{ "Kikoken", "[4]6", P, 4, 2 }, { "Spinning Bird Kick", "[2]8", K, 0, 1 },
		{ "Hyakuretsukyaku", "K K K", K | S_MASH, 2, 1 } } },
	/* Zangief */ { {
		{ "Spinning Pile Driver", "360", P, 2, 1 }, { "Atomic Suplex", "360", K, 4, 1 },
		{ "Double Lariat", "PPP", S_PUNCHES, 0, 2 }, { "Quick Lariat", "KKK", S_KICKS, 6, 2 } } },
	/* Dhalsim */ { {
		{ "Yoga Fire", "236", P, 0, 2 }, { "Yoga Flame", "41236", P, 2, 2 },
		{ "Yoga Teleport", "623 PPP", S_PUNCHES, 4, 2 } } },
	/* M. Bison */ { {
		{ "Psycho Crusher", "[4]6", P, 0, 1 }, { "Double Knee Press", "[4]6", K, 2, 1 }, { "Head Stomp", "[2]8", K, 4, 1 },
		{ "Devil Reverse", "[2]8", P, 6, 2 } } },
	/* Sagat */ { {
		{ "Tiger Shot", "236", P, 0, 2 }, { "Ground Tiger Shot", "236", K, 4, 2 }, { "Tiger Uppercut", "623", P, 2, 2 },
		{ "Tiger Knee", "2369", K, 6, 2 } } },
	/* Balrog */ { {
		{ "Dash Straight", "[4]6", P, 0, 1 }, { "Dash Upper", "[4]6", K, 2, 1 }, { "Buffalo Headbutt", "[2]8", P, 6, 1 },
		{ "Turn Punch", "hold PPP", S_PUNCHES | S_HOLD, 4, 0 } } },
	/* Vega */ { {
		{ "Rolling Crystal Flash", "[4]6", P, 0, 2 }, { "Sky High Claw", "[2]8", P, 6, 2 },
		{ "Flying Barcelona", "[2]8", K, 2, 2 }, { "Back Flip", "PPP", S_PUNCHES, 4, 2 },
		{ "Back Flip (kicks)", "KKK", S_KICKS, 8, 2 } } },
	/* Cammy */ { {
		{ "Spiral Arrow", "236", K, 2, 2 }, { "Cannon Spike", "623", K, 0, 2 }, { "Spinning Knuckle", "41236", P, 4, 2 } } },
	/* T. Hawk */ { {
		{ "Mexican Typhoon", "360", P, 4, 2 }, { "Tomahawk Buster", "623", P, 0, 2 } } },
	/* Fei Long */ { {
		{ "Rekkaken", "236", P, 0, 2 }, { "Shien Kyaku", "421", K, 2, 2 } } },
	/* Dee Jay */ { {
		{ "Air Slasher", "[4]6", P, 4, 2 }, { "Double Rolling Sobat", "[4]6", K, 0, 2 },
		{ "Machine Gun Upper", "[2]8", P, 2, 2 } } },
};
#undef P
#undef K

static int add(move *out, int count, int most, const char *name, const char *motion, uint16_t buttons, uint8_t flags,
	int id, int strength)
{
	if (count >= most)
		return count;
	snprintf(out[count].name, sizeof(out[count].name), "%s", name);
	out[count].motion = motion;
	out[count].buttons = buttons;
	out[count].flags = flags;
	out[count].id = (int8_t)id;
	out[count].strength = (uint8_t)strength;
	return count + 1;
}

/* The reversal strength of light (0), medium (1) or heavy (2) */
static int strength_of(const special *s, int strength)
{
	if (s->step == BUTTON_BITS)
		return BUTTON_BITS << strength;
	return strength * (s->step ? s->step : 2);
}

int moves_list(int character, bool old, bool akuma, move *out, int most)
{
	static const char *const strengths[3] = { "L", "M", "H" };
	static const char *const button_names[6] = { "LP", "MP", "HP", "LK", "MK", "HK" };
	const character_moves *moves;
	int count = 0;

	if (!akuma && (character < 0 || character >= CHARACTERS))
		return 0;
	moves = akuma ? &akuma_moves : old ? &old_characters[character] : &characters[character];
	for (int button = 0; button < 6; button++)
	{
		char name[32];

		snprintf(name, sizeof(name), "Standing %s", button_names[button]);
		count = add(out, count, most, name, "5", (uint16_t)(PAD_LP << button), MOVE_NORMAL, -1, 0);
	}
	for (int button = 0; button < 6; button++)
	{
		char name[32];

		snprintf(name, sizeof(name), "Crouching %s", button_names[button]);
		count = add(out, count, most, name, "2", (uint16_t)(PAD_LP << button), MOVE_NORMAL, -1, 0);
	}
	count = add(out, count, most, "Jump up", "8", 0, MOVE_NORMAL, -1, 0);
	count = add(out, count, most, "Jump forward", "9", 0, MOVE_NORMAL, -1, 0);
	count = add(out, count, most, "Jump back", "7", 0, MOVE_NORMAL, -1, 0);
	for (int index = 0; index < SPECIALS_MOST && moves->specials[index].name; index++)
	{
		const special *s = &moves->specials[index];
		const int kind = s->flags & 0x0F;
		const uint8_t flags = (uint8_t)(((s->flags & S_SUPER) ? MOVE_SUPER : 0) | ((s->flags & S_MASH) ? MOVE_MASH : 0)
			| ((s->flags & S_HOLD) ? MOVE_HOLD : 0));

		if (s->flags & S_FIXED)
		{
			count = add(out, count, most, s->name, s->motion, kind == S_PUNCHES ? (PAD_LP | PAD_MP | PAD_HP)
				: (PAD_LK | PAD_MK | PAD_HK), flags, s->id, s->step);
			continue;
		}
		if (kind == S_PUNCHES || kind == S_KICKS)
		{
			count = add(out, count, most, s->name, s->motion, kind == S_PUNCHES ? (PAD_LP | PAD_MP | PAD_HP)
				: (PAD_LK | PAD_MK | PAD_HK), flags, s->id, (s->flags & S_HOLD) ? HOLD_LEVEL : 0);
			continue;
		}
		if (s->flags & (S_SUPER | S_ONE))
		{
			count = add(out, count, most, s->name, s->motion, kind == S_PUNCH ? PAD_HP : PAD_HK, flags, s->id,
				strength_of(s, 2));
			continue;
		}
		for (int strength = 0; strength < 3; strength++)
		{
			char name[32];

			snprintf(name, sizeof(name), "%s %s%s", s->name, strengths[strength], kind == S_PUNCH ? "P" : "K");
			count = add(out, count, most, name, s->motion,
				(uint16_t)((kind == S_PUNCH ? PAD_LP : PAD_LK) << strength), flags, s->id, strength_of(s, strength));
		}
	}
	return count;
}
