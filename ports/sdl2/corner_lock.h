/**
 *    Name:        corner_lock.h
 *    Description: the corner fireball lock, frame by frame: a person's, measured from their replay against
 *                 hybrid_ryu_5, played by the training env (runtime/src/env.cpp's --bot lock) and in the window
 *                 (neural.cpp's bot_corner_lock, a Shadow Battle opponent), the one logic for both
 *    Version:     0.1.0
 *    Created:     25-12-2026
 *    Modified:    25-12-2026
 *
 *    license:BSD-3-Clause
 *    An action's motion begins only once the side is free, which left the network a window of some 14 frames
 *    between fireballs; the person left 2 to 8. They held back through the last one's recovery and made the next
 *    one's motion (1, 2, 3, 6 and the punch) as it ended, so that it came out on the first frame it could, 41 to
 *    46 frames after the last began; so does this: each special's recovery learnt as it plays (40 frames to begin
 *    with), the motion made in its last frames and the punch pressed on its last and on either side of it. (The
 *    motion made any sooner is forgotten by the time it can act, and the punch then comes out as a normal.) (The motion made over and over instead puts a forward before the next down and
 *    down-forward, which the game reads as a Shoryuken: a motion is begun only once no forward has been held for
 *    a while); from 165 to 210 pixels, the median 193; the slow one (Jab) and the fast
 *    (Fierce) mixed as the person mixed them, and now and then the Strong. What gets out of it is answered as the
 *    person answered it: a sweep on a jump's landing, a Shoryuken on one come close, a sweep on a side walked into
 *    reach. The sweep is pressed straight down: after the fireball's motion, down-back and the Roundhouse is read
 *    as a Tatsumaki.
 *
 *    What it is told is the frame now (its caller reads the game), and what it gives is the controls as if facing
 *    the other side: its own bits, below, which the caller turns into its own.
 */
#ifndef SSF2T_CORNER_LOCK_H
#define SSF2T_CORNER_LOCK_H

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

/* The controls it gives, as if facing the other side */
enum : uint16_t
{
	LOCK_TOWARD = 0x01, LOCK_AWAY = 0x02, LOCK_DOWN = 0x04, LOCK_UP = 0x08,
	LOCK_LP = 0x10, LOCK_MP = 0x20, LOCK_HP = 0x40, LOCK_HK = 0x80
};

/* The person's anti-air, as the replay against hybrid_ryu_8 has it (12 of the 14 forward jumps it hit): a normal
   about 20 frames into a jump coming in, near the top of it (112 to 115 high), the standing Roundhouse from 85 to
   115 pixels and the crouching Fierce from 60 to 85, landing 4 to 7 frames after. 0 for none, 1 the Roundhouse, 2
   the crouching Fierce. The bots all have it (env.cpp's bot_action), as the corner lock does */
inline int anti_air_normal(int gap, int their_y, int frames_into_jump, bool coming_in)
{
	if (!coming_in || frames_into_jump < 18 || frames_into_jump > 26 || their_y < 95)
		return 0;
	if (gap >= 85 && gap <= 118)
		return 1;
	if (gap >= 55 && gap < 85)
		return 2;
	return 0;
}

/* The other side's jump, followed frame by frame (or by the frames between looks, 'frames'): how long it has been in
   the air, and whether it is coming in, nearer than when it left the floor */
struct jump_watch
{
	int frames_in = 0, gap_at_start = 0;
	bool flying = false;

	void look(bool fly, int gap, int frames = 1)
	{
		if (fly && !flying)
		{
			frames_in = 0;
			gap_at_start = gap;
		}
		else if (fly)
			frames_in += frames;
		flying = fly;
		if (!fly)
			frames_in = 0;
	}
	bool coming_in(int gap) const { return flying && gap < gap_at_start - 10; }
};

/* The frame now, as it needs it */
struct lock_seen
{
	int gap;                    /* the two sides' distance, centre to centre */
	uint8_t state;              /* its own state (PLAYER_STATE) */
	int their_y;                /* the other side's height (GROUND_Y 40) */
	uint8_t their_state;
	bool shot;                  /* a fireball of its own is out */
	bool their_attack;          /* the other side's attack is out */
	uint8_t special;            /* the special it is doing, by its id (Ryu's record +0x88) */
	int jump_frames;            /* frames the other side has been in a jump (0 on the floor) */
	bool jump_coming_in;        /* and that jump is toward it */
};

class corner_lock
{
public:
	/* A round begun: nothing being worked */
	void reset()
	{
		length = at = 0;
		their_y_was = 40;
		shot_was = false;
		since = since_forward = 99;
		state_was = 0;
		tried = false;    /* (the recoveries learnt are kept: they are the game's, not the round's) */
	}

	/* This frame's controls; 'roll' a number from 0 to 99, drawn fresh each frame */
	uint16_t pad(const lock_seen &seen, uint32_t roll)
	{
		/* (SSF2T_SPEED_IDLE: nothing pressed, for speed_check.py's clock with no fight in it) */
		static const bool idle = std::getenv("SSF2T_SPEED_IDLE") != nullptr;
		if (idle)
			return 0;
		if (seen.state == 0x0Cu && state_was != 0x0Cu)
		{
			since = 0;    /* (a special begun: the next fireball's timing goes from here, and what was being pressed for it
			                 is done with) */
			tried = false;
			length = at = 0;
			special = seen.special & 15u;
		}
		else
			since++;
		if (state_was == 0x0Cu && (seen.state == 0x00u || seen.state == 0x02u) && since > 20 && since < 80)
			recovery[special] = since;    /* (free again: this special's length, learnt) */
		state_was = seen.state;
		const uint16_t out = choose(seen, roll);
		since_forward = out & LOCK_TOWARD ? 0 : since_forward + 1;
		return out;
	}

private:
	static constexpr int READY = 41;          /* frames from a fireball's start to the next's (the person's soonest) */
	static constexpr int FORWARD_GONE = 12;   /* frames with no forward before a motion can begin (no Shoryuken) */

	uint16_t choose(const lock_seen &seen, uint32_t roll)
	{
		constexpr int POKE_REACH = 108;    /* (env.cpp's: the crouching medium kick's reach) */
		const bool they_fly = seen.their_y > 44 || seen.their_state == 0x04u, falling = seen.their_y < their_y_was;

		their_y_was = seen.their_y;
		if (seen.shot && !shot_was)
			button = roll < 55 ? LOCK_LP : roll < 95 ? LOCK_HP : LOCK_MP;    /* (a fireball out: the next's strength) */
		shot_was = seen.shot;
		const bool moving = seen.state == 0x0Au || seen.state == 0x0Cu || seen.state == 0x04u;
		const uint16_t press = (uint16_t)(LOCK_TOWARD | button);
		if (seen.state == 0x0Cu && !tried && since >= recovery[special] - 6 && !seen.shot)
		{
			/* (the next fireball's motion in the last frames of this one's recovery: 1, 2, 3, 6, then the punch on the
			    frame before it can act, on the frame it can, and twice after) */
			tried = true;
			length = at = 0;
			return play({ LOCK_DOWN | LOCK_AWAY, LOCK_DOWN, LOCK_DOWN | LOCK_TOWARD, LOCK_DOWN | LOCK_TOWARD, LOCK_TOWARD,
				press, LOCK_TOWARD, press, LOCK_TOWARD, press, LOCK_TOWARD, press });
		}
		if (at < length)
		{
			const uint16_t pad = queue[at++];
			/* (the button of a fireball held back while one is still out: it would come out as a normal) */
			return (pad & (LOCK_LP | LOCK_MP | LOCK_HP)) && (pad & LOCK_TOWARD) && !(pad & LOCK_DOWN) && seen.shot
				? (uint16_t)(pad & ~(LOCK_LP | LOCK_MP | LOCK_HP)) : pad;
		}
		length = at = 0;
		if (moving || seen.state == 0x0Eu || seen.state == 0x14u)
		{
			/* (through its own recovery, back held; the next fireball's motion as the recovery ends, the punch on
			    its first frame and pressed again after) */
			if (seen.state == 0x0Cu && !tried && since >= READY - 3 && since_forward >= FORWARD_GONE)
			{
				tried = true;
				return play({ LOCK_DOWN | LOCK_AWAY, LOCK_DOWN, LOCK_DOWN | LOCK_TOWARD, press, LOCK_TOWARD, press,
					LOCK_TOWARD, press, LOCK_TOWARD, press });
			}
			return LOCK_AWAY;
		}
		if (they_fly)
		{
			const int normal = anti_air_normal(seen.gap, seen.their_y, seen.jump_frames, seen.jump_coming_in);
			if (normal == 1)
				return play({ LOCK_HK, 0 });
			if (normal == 2)
				return play({ LOCK_DOWN | LOCK_HP, LOCK_DOWN });
			if (seen.gap < 70)
				return play({ LOCK_TOWARD, LOCK_DOWN, LOCK_DOWN | LOCK_TOWARD | LOCK_HP, LOCK_DOWN | LOCK_TOWARD });
			if (falling && seen.gap < 150 && seen.their_y < 52)
				return play({ LOCK_DOWN | LOCK_HK, LOCK_DOWN });
			return LOCK_DOWN | LOCK_AWAY;
		}
		if (seen.their_attack)
			return LOCK_DOWN | LOCK_AWAY;
		if (seen.gap <= POKE_REACH)
			return play({ LOCK_DOWN | LOCK_HK, LOCK_DOWN });
		if (seen.gap < 165)
			return LOCK_AWAY;
		if (seen.gap > 210)
			return LOCK_TOWARD;
		if (!seen.shot && since_forward >= FORWARD_GONE)
			return play({ LOCK_DOWN | LOCK_AWAY, LOCK_DOWN, LOCK_DOWN | LOCK_TOWARD, press, LOCK_TOWARD, press });
		return LOCK_DOWN | LOCK_AWAY;
	}

	uint16_t play(std::initializer_list<int> pads)
	{
		for (const int pad : pads)
			queue[length++] = (uint16_t)pad;
		return queue[at++];
	}

	uint16_t queue[48] = {};
	int length = 0, at = 0, their_y_was = 40;
	int since = 99, since_forward = 99;    /* frames since its last special began, and since it last held forward */
	uint8_t state_was = 0;
	bool tried = false;                    /* this recovery's next fireball already made */
	uint8_t special = 0;                   /* the special begun last */
	int recovery[16] = { 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40, 40 };    /* each's, learnt */
	uint16_t button = LOCK_LP;
	bool shot_was = false;
};


/* (SSF2T_SPEED_TRACE: the game's speed as this runner runs it, from the game's own memory, for comparing the
    window with the env: the frames each count of the round's clock takes, and each special's length, by its id) */
struct speed_probe
{
	int frame = 0, clock_at = -1, special_at = -1, clock = -1;
	uint8_t state_was = 0, special = 0;

	void step(uint8_t clock_now, uint8_t state, uint8_t special_now)
	{
		frame++;
		if (clock >= 0 && clock_now != clock)
		{
			if (clock_at >= 0)
				fprintf(stderr, "speed: a clock count took %d frames\n", frame - clock_at);
			clock_at = frame;
		}
		clock = clock_now;
		if (state == 0x0Cu && state_was != 0x0Cu)
		{
			special_at = frame;
			special = special_now;
		}
		if (state_was == 0x0Cu && state != 0x0Cu && special_at >= 0)
			fprintf(stderr, "speed: special %d lasted %d frames\n", special, frame - special_at);
		state_was = state;
	}
};

#endif
