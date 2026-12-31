/**
 *    Name:        set_record.h
 *    Description: what one side has seen of the other over a set of rounds, as a network is shown it
 *    license:BSD-3-Clause
 *
 *    A person playing a long set learns the other player's habits: that they anti-air, that they jump at a whiffed
 *    normal, how they get up, whether they press out of block. The network's memory is taught on runs of 32 steps
 *    and cannot be taught to carry that over hundreds of them, so the set's record is kept for it here and shown to
 *    it beside the picture: SET_RECORD_FIELDS numbers, slow to change, from this side's view ("me", "them").
 *
 *    It is fed each frame of the fight the two sides' facts (set_facts), and told when a round ends and when a set
 *    begins. runtime/src/env.cpp keeps one for each side as it trains; ports/sdl2/neural.cpp one for the network's
 *    side as it plays: the same code, so that what it learnt from is what it is shown.
 *
 *    Revisions: 1 (run set-1) took the other's move to have met something when this side was in the guard stance
 *    (state 08), which holding back near any attack shows, so most whiffs at mid range went uncounted; 2 counts only
 *    blockstun or a hit. A network is shown the revision it was taught with (neural.cpp's file, env.cpp's
 *    --set-record-revision).
 *
 *    The jumps are judged as shadow-ml/fights.py judges them: anti-aired (hurt and stunned before landing) or
 *    punished on landing (hurt and stunned in the 40 frames after).
 */
#ifndef SSF2T_SET_RECORD_H
#define SSF2T_SET_RECORD_H

#include <algorithm>
#include <cstdint>

constexpr int SET_RECORD_FIELDS = 12;
constexpr int SET_RECORD_REVISION = 2;    /* (the newest, which training is given unless told otherwise) */

/* A side's facts for a frame (the game's RAM, as both ends read it) */
struct set_facts
{
	int x = 0, y = 0, life = 0;
	uint8_t state = 0, reaction = 0;
	bool attack_out = false;
	bool projectile = false;        /* a fireball of its own on the screen */
};

struct set_record
{
	static constexpr int FLOOR = 44;
	static constexpr int JUMP_SETTLE = 4;           /* frames after take-off before a landing counts (fights.py's 2 steps) */
	static constexpr int AFTER_LANDING = 40;        /* frames a landing can be punished in (fights.py's 20 steps) */
	static constexpr int AFTER_WHIFF = 30;          /* a jump this soon after the other's whiff is a jump at it */
	static constexpr int KNOCKDOWN = 46;            /* a stun this long is a knockdown (env.cpp's KNOCKDOWN_FRAMES) */
	static constexpr int WAKE_WINDOW = 12;          /* frames after getting up its first act is looked for in */
	static constexpr int BLOCK_WINDOW = 12;         /* and after its blockstun ends */

	/* the set's counts */
	int rounds = 0, wins = 0;
	int frames = 0;
	int my_jumps = 0, my_anti_aired = 0, my_punished = 0;
	int whiff_jumps = 0, whiff_jumps_bad = 0;
	int their_jumps = 0, their_whiffs = 0, their_fireballs = 0, their_blocks = 0;
	int wakes = 0, wake_attacks = 0, wake_jumps = 0;
	int block_ends = 0, block_presses = 0;

	/* what is under way */
	bool seen = false;
	set_facts me_was, them_was;
	int now = 0;                                    /* frames into the round */
	bool jumping = false, jump_after_whiff = false, jump_bad = false, anti_aired = false;
	int jump_start = 0, landed_at = -1;
	bool their_move = false, their_move_out = false, their_move_contact = false;
	int last_whiff = -1000;
	int their_stun = 0;
	int wake_left = 0, block_left = 0;

	static bool blocking(const set_facts &f)
	{
		return f.state == 0x08u || (f.state == 0x0Eu && (f.reaction == 6u || f.reaction == 8u));
	}
	static bool blockstun(const set_facts &f)
	{
		return f.state == 0x0Eu && (f.reaction == 6u || f.reaction == 8u);
	}
	static bool stunned(const set_facts &f)
	{
		return (f.state == 0x0Eu && !blocking(f)) || f.state == 0x14u;
	}
	static bool airborne(const set_facts &f)
	{
		return f.y > FLOOR || f.state == 0x04u;
	}
	static bool acting(const set_facts &f)
	{
		return f.state == 0x0Au || f.state == 0x0Cu;
	}

	int revision = SET_RECORD_REVISION;    /* (which counting: see the revisions above) */

	/* A set begun: nothing known of the other (the revision kept) */
	void begin_set()
	{
		const int kept = revision;
		*this = set_record{};
		revision = kept;
	}

	/* A round begun: the counts kept, what was under way dropped */
	void begin_round()
	{
		seen = false;
		now = 0;
		jumping = false;
		their_move = false;
		last_whiff = -1000;
		their_stun = wake_left = block_left = 0;
	}

	/* A round over: 'won' this side's */
	void end_round(bool won)
	{
		rounds++;
		wins += won ? 1 : 0;
		begin_round();
	}

	void end_jump()
	{
		my_jumps++;
		my_anti_aired += anti_aired ? 1 : 0;
		my_punished += jump_bad && !anti_aired ? 1 : 0;
		if (jump_after_whiff)
		{
			whiff_jumps++;
			whiff_jumps_bad += jump_bad ? 1 : 0;
		}
		jumping = false;
	}

	/* A frame of the fight: 'me' this side, 'them' the other */
	void frame(const set_facts &me, const set_facts &them)
	{
		if (!seen)
		{
			me_was = me;
			them_was = them;
			seen = true;
		}
		now++;
		frames++;
		const bool hurt_me = me.life < me_was.life && stunned(me);

		/* (my jump, from take-off to AFTER_LANDING frames past landing) */
		if (!jumping && me.state == 0x04u && me_was.state != 0x04u)
		{
			jumping = true;
			jump_after_whiff = now - last_whiff <= AFTER_WHIFF;
			jump_bad = anti_aired = false;
			jump_start = now;
			landed_at = -1;
		}
		else if (jumping)
		{
			if (landed_at < 0)
			{
				if (hurt_me)
				{
					anti_aired = jump_bad = true;
					end_jump();
				}
				else if (!airborne(me) && now > jump_start + JUMP_SETTLE)
					landed_at = now;
			}
			else if (hurt_me)
			{
				jump_bad = true;
				end_jump();
			}
			else if (now >= landed_at + AFTER_LANDING)
				end_jump();
		}

		/* (their jumps, fireballs, and the blocks my attacks made them do) */
		if (them.state == 0x04u && them_was.state != 0x04u && !stunned(them))
			their_jumps++;
		if (them.projectile && !them_was.projectile)
			their_fireballs++;
		if (blocking(them) && !blocking(them_was))
			their_blocks++;

		/* (their normals and specials: one whose attack came out and met nothing is a whiff) */
		if (acting(them) && !their_move)
		{
			their_move = true;
			their_move_out = their_move_contact = false;
		}
		if (their_move)
		{
			their_move_out = their_move_out || them.attack_out;
			their_move_contact = their_move_contact || (revision >= 2 ? blockstun(me) : blocking(me))
				|| me.life < me_was.life;
			if (!acting(them))
			{
				if (their_move_out && !their_move_contact)
				{
					their_whiffs++;
					last_whiff = now;
				}
				their_move = false;
			}
		}

		/* (how they get up: the first thing done in WAKE_WINDOW frames) */
		if (stunned(them))
			their_stun++;
		else
		{
			if (their_stun >= KNOCKDOWN)
				wake_left = WAKE_WINDOW;
			their_stun = 0;
		}
		if (wake_left > 0)
		{
			if (acting(them) || them.state == 0x04u)
			{
				wakes++;
				wake_attacks += acting(them) ? 1 : 0;
				wake_jumps += them.state == 0x04u ? 1 : 0;
				wake_left = 0;
			}
			else if (--wake_left == 0)
				wakes++;
		}

		/* (whether they press out of block: their blockstun over (not the guard stance alone, which every block ends
		    in and is left as the attack ends), the first thing done in BLOCK_WINDOW frames) */
		if (blockstun(them_was) && !blockstun(them) && !stunned(them))
			block_left = BLOCK_WINDOW;
		if (block_left > 0 && !blockstun(them))
		{
			if (acting(them) || them.state == 0x04u)
			{
				block_ends++;
				block_presses++;
				block_left = 0;
			}
			else if (--block_left == 0)
				block_ends++;
		}
		else if (blockstun(them))
			block_left = 0;

		me_was = me;
		them_was = them;
	}

	/* The record as the network is shown it: rates with a prior, so that a set's first frames say "nothing known"
	   alike, a fair guess, and the numbers firm up as the set goes on */
	void fields(float *into) const
	{
		const auto rate = [](int got, int of, float prior) { return ((float)got + 2.0f * prior) / ((float)of + 2.0f); };
		const float minutes = (float)frames / 3600.0f + 0.5f;
		into[0] = std::min(1.0f, (float)rounds / 40.0f);
		into[1] = rate(wins, rounds, 0.5f);
		into[2] = std::min(2.0f, (float)their_jumps / minutes / 10.0f);
		into[3] = rate(my_anti_aired, my_jumps, 0.25f);
		into[4] = rate(my_punished, my_jumps, 0.15f);
		into[5] = rate(whiff_jumps_bad, whiff_jumps, 0.4f);
		into[6] = std::min(2.0f, (float)their_whiffs / minutes / 20.0f);
		into[7] = rate(wake_attacks, wakes, 0.3f);
		into[8] = rate(wake_jumps, wakes, 0.1f);
		into[9] = rate(block_presses, block_ends, 0.3f);
		into[10] = std::min(2.0f, (float)their_fireballs / minutes / 10.0f);
		into[11] = std::min(2.0f, (float)their_blocks / minutes / 40.0f);
	}
};

#endif
