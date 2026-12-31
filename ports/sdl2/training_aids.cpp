/**
 *    Name:        training_aids.cpp
 *    Description: Training Mode's aids in a match (training_aids.h)
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    Everything is read before a frame, from the records as the frame before left them: what the picture showed
 *    and what the hit tests tested. The parts and what they read:
 *      what a player is doing   the state byte +0x03: 0, 2 and 8 free (standing, crouching, blocking), 4 and 6 the
 *                               jump, 0x0A and 0x0C a move, 0x0E reeling, 0x14 held; the hit stop's counter +0x47
 *                               (a step the move does not advance through); the animation frame's attack id
 *                               (+0x0C of the frame +0x1A points at, in the program): the attack box is out
 *      frame data               fight::Frames' count: a move's startup (the step its attack box first comes out
 *                               on), active and recovery steps, and after a hit or a guarded one who is free first
 *                               and by how many steps
 *      a hit                    the life dropping between two frames (the game takes nothing back); in a combo
 *                               when the victim was already reeling or held as the frame began (the game's own
 *                               test at hit_combo_bookkeeping, 0x0BE7F0)
 *      a guarded hit            the victim reeling with a guard reaction live (+0x55 is 6 or 8: only the guard
 *                               arms of the reaction picker write those)
 *      the boxes                the game's get_box: five lists the animation frame names (three vulnerable, the
 *                               attack, the push), each record's offsets kept as if facing left; the throwable box
 *                               from +0x6C/+0x6E, a line with no height (KB-47). In the picture at the stage's
 *                               place less the camera (screen_x, screen_y), the floor on line 240
 *      the dummy                fight::Dummy: a recording keeps the stick as with player 2 on the right, so it
 *                               plays from either side; Replay plays it over and over with a second between
 *      reversals                a move chosen as player 2 is put in a stun (a hit, a guarded hit, a knockdown
 *                               or a throw: airborne, longer than 40 frames, or held); a special or a super
 *                               started by the game's own reversal entry the frame player 2 can act again
 *                               (game/reversal.h, its id and strength from moves.h), so on that frame and with
 *                               the game's own checks; a normal or a jump pressed on the stun's last frame once
 *                               the animation frame stuns end on is known (learnt from the first), on the first
 *                               free frame before; a recording played from the first free frame
 */
#include "training_aids.h"

#include "board_io.h"
#include "frontend.h"

#include "game/data.h"
#include "game/input_hook.h"
#include "game/reversal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RECORDING_MOST   (20 * 60)    /* twenty seconds */
#define REPLAY_PAUSE     60           /* frames between two plays of a recording */
#define DAMAGE_FRESH     240          /* frames the damage readout stays bright after its last hit */
#define INPUT_ROWS       15
#define INPUT_FRAMES_MOST 999
#define PICTURE_WIDTH    384
#define PICTURE_HEIGHT   224
#define FLOOR_LINE       (0x100 - 16)    /* the picture's line the floor is on with the camera at the bottom */

enum
{
	STATE_STAND = 0x00, STATE_CROUCH = 0x02, STATE_JUMP = 0x04, STATE_LAND = 0x06, STATE_BLOCK = 0x08,
	STATE_NORMAL = 0x0A, STATE_SPECIAL = 0x0C, STATE_HIT = 0x0E, STATE_THROWN = 0x14
};
enum
{
	REACTION_GUARD_STANDING = 6, REACTION_GUARD_CROUCHING = 8
};

typedef enum
{
	DOING_FREE, DOING_STARTUP, DOING_ACTIVE, DOING_RECOVERY, DOING_HIT_STUN, DOING_GUARD_STUN, DOING_AIR, DOING_HELD
} doing;

/* ---- what a player is doing, from its record ---- */

static uint32_t field(int player, uint32_t offset)
{
	return RAM_PLAYER(player) + offset;
}

static bool faces_left(int player)
{
	return ram8(field(player, PLAYER_FACING)) == 0;
}

static int position_x(int player)
{
	return (int16_t)ram16(field(player, PLAYER_X));
}

static int position_y(int player)
{
	return (int16_t)ram16(field(player, PLAYER_Y));
}

/* A byte of the program, 0 past its end */
static uint8_t program8(uint32_t address)
{
	address &= 0xFFFFFFu;
	return address < GAME_PROGRAM_SIZE ? game_program[address] : 0;
}

static bool attack_out(int player)
{
	const uint32_t frame = ram32(field(player, PLAYER_ANIM_PTR));

	return frame && program8(frame + 0x0C) != 0;
}

static bool guard_stunned(int player)
{
	const uint8_t reaction = ram8(field(player, PLAYER_REACTION));

	return ram8(field(player, PLAYER_STATE)) == STATE_HIT
		&& (reaction == REACTION_GUARD_STANDING || reaction == REACTION_GUARD_CROUCHING);
}

/* ---- frame data (fight::Frames) ---- */

typedef struct
{
	doing now;
	bool in_move, had_active, frozen, guarded, was_hit;
	int total, startup, active, last_active_at;
	int shown_startup, shown_active, shown_recovery;
	uint32_t shown_at, free_at;
} track;

static struct
{
	track player[2];
	uint32_t step;
	bool pending, pending_guarded;
	int pending_victim;
	uint32_t pending_at;
	int advantage_for, advantage;    /* (advantage_for -1: none yet) */
	bool advantage_guarded;
} frames;

static doing classify(int player)
{
	track *t = &frames.player[player];
	const uint8_t state = ram8(field(player, PLAYER_STATE));
	const bool was_frozen = t->frozen;

	t->frozen = false;
	if (state == STATE_HIT || state == STATE_THROWN)
	{
		t->in_move = false;    /* (a move hit out of is not reported) */
		return state == STATE_THROWN ? DOING_HELD : t->guarded ? DOING_GUARD_STUN : DOING_HIT_STUN;
	}
	/* (a step taken while the hit stop runs is one the move does not advance through) */
	t->frozen = ram8(field(player, PLAYER_HITFREEZE)) != 0;
	if (state == STATE_STAND || state == STATE_CROUCH || state == STATE_BLOCK)
	{
		if (t->in_move)
		{
			t->in_move = false;
			if (t->had_active)
			{
				t->shown_startup = t->startup;
				t->shown_active = t->active;
				t->shown_recovery = t->total - t->last_active_at;
				t->shown_at = frames.step;
			}
		}
		return DOING_FREE;
	}
	if ((state == STATE_JUMP || state == STATE_LAND) && !t->in_move)
		return DOING_AIR;
	/* (a move, or winning or losing: those count as a move with no attack box, which is never reported) */
	if (!t->in_move)
	{
		t->in_move = true;
		t->had_active = false;
		t->total = t->startup = t->active = t->last_active_at = 0;
	}
	else if (was_frozen)
		return t->now;
	t->total++;
	if (attack_out(player))
	{
		if (!t->had_active)
		{
			t->had_active = true;
			t->startup = t->total;
		}
		t->active++;
		t->last_active_at = t->total;
		return DOING_ACTIVE;
	}
	return t->had_active ? DOING_RECOVERY : DOING_STARTUP;
}

/* Player 1 first: a step is counted on player 1, the advantage worked out on player 2 */
static void frames_step(int player)
{
	track *t = &frames.player[player];
	doing before;

	if (player == 0)
		frames.step++;
	before = t->now;
	t->now = classify(player);
	if (t->now == DOING_FREE && before != DOING_FREE)
	{
		t->free_at = frames.step;
		if (t->was_hit)
		{
			/* over a hit: the advantage is the other player's, once that one is free too */
			frames.pending = true;
			frames.pending_victim = player;
			frames.pending_at = frames.step;
			frames.pending_guarded = before == DOING_GUARD_STUN;
		}
		t->was_hit = false;
	}
	if (player == 1 && frames.pending)
	{
		const int attacker = 1 - frames.pending_victim;

		if (frames.player[frames.pending_victim].now != DOING_FREE)
			frames.pending = false;    /* (hit again before the other was free) */
		else if (frames.player[attacker].now == DOING_FREE)
		{
			frames.pending = false;
			frames.advantage_for = attacker;
			frames.advantage = (int)frames.pending_at - (int)frames.player[attacker].free_at;
			frames.advantage_guarded = frames.pending_guarded;
		}
	}
}

static void frames_contact(int victim, bool guarded)
{
	frames.player[victim].guarded = guarded;
	frames.player[victim].was_hit = true;
}

/* ---- what hits have done (fight::Combos) ---- */

static struct
{
	int last, combo, hits, best, best_hits, since;
} taken[2];

static void combo_hit(int player, int damage, bool in_combo)
{
	if (!(taken[player].hits && in_combo))
		taken[player].combo = taken[player].hits = 0;
	taken[player].last = damage;
	taken[player].combo += damage;
	taken[player].hits++;
	taken[player].best = SDL_max(taken[player].best, taken[player].combo);
	taken[player].best_hits = SDL_max(taken[player].best_hits, taken[player].hits);
	taken[player].since = 0;
}

/* ---- what the players hold (fight::InputHistory) ---- */

static struct
{
	uint16_t pad;
	int frames;
	bool facing_left;
} held[2][INPUT_ROWS];

static void inputs_push(int player, uint16_t pad, bool facing_left)
{
	pad &= PAD_STICK | PAD_BUTTONS;
	if (held[player][0].frames && held[player][0].pad == pad)
	{
		if (held[player][0].frames < INPUT_FRAMES_MOST)
			held[player][0].frames++;
		return;
	}
	memmove(&held[player][1], &held[player][0], sizeof(held[player][0]) * (INPUT_ROWS - 1));
	held[player][0].pad = pad;
	held[player][0].frames = 1;
	held[player][0].facing_left = facing_left;
}

/* As players write it: the stick as a number on a keypad (5 the middle, 6 the way the player faces), then the
   buttons */
static int keypad(uint16_t pad, bool facing_left)
{
	bool left = (pad & PAD_LEFT) != 0, right = (pad & PAD_RIGHT) != 0;
	int column = 1, row = 1;

	if (facing_left)
	{
		const bool swap = left;
		left = right;
		right = swap;
	}
	if (left)
		column = 0;
	else if (right)
		column = 2;
	if (pad & PAD_DOWN)
		row = 0;
	else if (pad & PAD_UP)
		row = 2;
	return 1 + row * 3 + column;
}

static void notation(char *text, size_t size, uint16_t pad, bool facing_left)
{
	static const char *const buttons[6] = { "LP", "MP", "HP", "LK", "MK", "HK" };
	int at = snprintf(text, size, "%d", keypad(pad, facing_left));

	for (int button = 0; button < 6; button++)
		if (pad & (PAD_LP << button))
			at += snprintf(text + at, size - (size_t)SDL_min(at, (int)size), " %s", buttons[button]);
}

/* ---- the dummy (fight::Dummy) ---- */

static uint16_t recordings[AIDS_SLOTS][RECORDING_MOST];
static int recorded[AIDS_SLOTS];
static struct
{
	bool recording, replaying, answering;
	int record_slot, replay_slot, replay_at, replay_pause;
	doing was;
	uint32_t random;
} dummy = { false, false, false, 0, 0, 0, 0, DOING_FREE, 0x2545F491u };

/* A reversal (fight::Dummy's answer, by trigger): chosen as player 2 is put in its stun; a special or a super
   started by the game's own reversal the frame player 2 can act again (game/reversal.h), a normal or a jump
   pressed on that frame, a recording played from it */
static struct
{
	bool stunned, airborne, armed, pressed, doing;
	int stun_frames, at, decided;    /* (decided: the trigger chosen for, -1 none yet) */
	move what;
	int recording;            /* (-1: a move) */
	uint32_t last_anim;       /* the animation frame of the stun's frame before */
	int watch;                /* (the reversal probe's frames since free, -1 none) */
} reversal = { false, false, false, false, false, 0, 0, -1, { "", "", 0, 0, -1, 0 }, -1, 0, -1 };

static uint32_t random_next(void)
{
	dummy.random ^= dummy.random << 13;
	dummy.random ^= dummy.random >> 17;
	dummy.random ^= dummy.random << 5;
	return dummy.random;
}

/* Left and right turned about with player 2 on the left (both ways the same) */
static uint16_t turned(uint16_t pad, bool on_right)
{
	const uint16_t sides = pad & (PAD_LEFT | PAD_RIGHT);

	if (!on_right && (sides == PAD_LEFT || sides == PAD_RIGHT))
		pad ^= PAD_LEFT | PAD_RIGHT;
	return pad;
}

/* The replay from the start, of the slot chosen or (any) of a filled slot at random: false if it is empty */
static bool start_replay(int slot, bool any)
{
	dummy.replay_slot = slot;
	if (any)
	{
		int filled[AIDS_SLOTS], count = 0;

		for (int index = 0; index < AIDS_SLOTS; index++)
			if (recorded[index])
				filled[count++] = index;
		if (count)
			dummy.replay_slot = filled[random_next() % (uint32_t)count];
	}
	dummy.replay_at = 0;
	return recorded[dummy.replay_slot] != 0;
}

/* The recording without the standing about before its first press and after its last (the time it took to work
   the panel) */
static void trim(int slot)
{
	int lead = 0;

	while (recorded[slot] && recordings[slot][recorded[slot] - 1] == 0)
		recorded[slot]--;
	while (lead < recorded[slot] && recordings[slot][lead] == 0)
		lead++;
	memmove(recordings[slot], recordings[slot] + lead, sizeof(recordings[slot][0]) * (size_t)(recorded[slot] - lead));
	recorded[slot] -= lead;
}

/* ---- reversals ---- */

#define PLAYER_CHARACTER   0x391u    /* u8: the character (moves.h) */
#define PLAYER_CHAR_OLD    0x3B6u    /* u8: its old version */
#define PLAYER_CHAR_AKUMA  0x3BDu    /* u8: Akuma */
#define PLAYER_ANIM_TIME   0x019u    /* u8: the frames the animation frame has left */
#define WAKE_FRAMES        40        /* a stun longer than this is a knockdown */
#define GROUND_Y           40        /* PLAYER_Y standing on the floor */
#define PRESS_FRAMES       2

int aids_moves(move *out, int most, int *character)
{
	const int id = ram8(field(1, PLAYER_CHARACTER));
	const bool old = ram8(field(1, PLAYER_CHAR_OLD)) != 0, akuma = ram8(field(1, PLAYER_CHAR_AKUMA)) != 0;

	*character = id | (old ? 0x100 : 0) | (akuma ? 0x200 : 0);
	return moves_list(id, old, akuma, out, most);
}

bool aids_recorded(int slot)
{
	return slot >= 0 && slot < AIDS_SLOTS && recorded[slot] != 0;
}

/* A numpad direction with player 2 facing the way it does (6 forward) */
static uint16_t digit_pad(char digit, bool facing_left)
{
	const int number = digit - '0';
	const uint16_t forward = facing_left ? PAD_LEFT : PAD_RIGHT, back = facing_left ? PAD_RIGHT : PAD_LEFT;
	uint16_t pad = 0;

	if (number < 1 || number > 9)
		return 0;
	if (number <= 3)
		pad |= PAD_DOWN;
	else if (number >= 7)
		pad |= PAD_UP;
	if (number % 3 == 0)
		pad |= forward;
	else if (number % 3 == 1)
		pad |= back;
	return pad;
}

/* The animation frames stuns have ended on: in one, as its time runs out, the stun ends with it (a reaction ends on
   the same frame each time; one not seen yet is learnt from its first). A normal is pressed on that last frame,
   the one the game lets player 2 act from */
#define STUN_ENDS_MOST 64
static uint32_t stun_ends[STUN_ENDS_MOST];
static int stun_ends_count, stun_ends_next;

static bool stun_ending(uint32_t anim)
{
	if (ram8(field(1, PLAYER_ANIM_TIME)) != 1)
		return false;
	for (int index = 0; index < stun_ends_count; index++)
		if (stun_ends[index] == anim)
			return true;
	return false;
}

static void stun_ended(uint32_t anim)
{
	for (int index = 0; index < stun_ends_count; index++)
		if (stun_ends[index] == anim)
			return;
	stun_ends[stun_ends_next] = anim;
	stun_ends_next = (stun_ends_next + 1) % STUN_ENDS_MOST;
	if (stun_ends_count < STUN_ENDS_MOST)
		stun_ends_count++;
}

/* The trigger's answer chosen, or none */
static void reversal_choose(const aids_choices *choices, int trigger)
{
	const reversal_choice *choice = &choices->reversals[trigger];
	move list[MOVES_MOST];
	int picks[MOVES_MOST + AIDS_SLOTS], count = 0, character, listed, pick;

	reversal.armed = false;
	if (choice->mode == REVERSAL_OFF || (choice->mode == REVERSAL_RANDOM && (random_next() & 0x100)))
		return;
	listed = aids_moves(list, MOVES_MOST, &character);
	for (int index = 0; index < listed; index++)
		if ((choice->moves >> index) & 1u)
			picks[count++] = index;
	for (int slot = 0; slot < AIDS_SLOTS; slot++)
		if (((choice->recordings >> slot) & 1u) && recorded[slot])
			picks[count++] = MOVES_MOST + slot;
	if (!count)
		return;
	pick = picks[random_next() % (uint32_t)count];
	/* (the probe's "all": every special in turn) */
	if (getenv("SSF2T_PROBE_REVERSAL") && !strcmp(getenv("SSF2T_PROBE_REVERSAL"), "all"))
	{
		static int next;

		do
			next = (next + 1) % listed;
		while (list[next].id < 0);
		pick = next;
	}
	reversal.recording = pick >= MOVES_MOST ? pick - MOVES_MOST : -1;
	if (pick < MOVES_MOST)
		reversal.what = list[pick];
	reversal.armed = true;
}

/* The game's question as a player is let act again (game/reversal.h): player 2's chosen special or super */
static bool reversal_request(int player, uint8_t *id, uint8_t *strength)
{
	if (player != 1 || !reversal.armed || reversal.recording >= 0 || reversal.what.id < 0)
		return false;
	*id = (uint8_t)reversal.what.id;
	*strength = reversal.what.strength;
	reversal.armed = false;
	return true;
}

/* Player 2's controls while a reversal is chosen or being done (a normal's, a jump's): false when none is */
static bool reversal_frame(const aids_choices *choices, doing now, uint16_t *pad)
{
	const bool stunned = now == DOING_HIT_STUN || now == DOING_GUARD_STUN || now == DOING_HELD;
	const bool facing_left = faces_left(1);
	const move *m = &reversal.what;

	if (stunned)
	{
		int trigger;

		if (!reversal.stunned)
		{
			reversal.stunned = true;
			reversal.airborne = reversal.armed = reversal.doing = false;
			reversal.stun_frames = 0;
			reversal.decided = -1;
		}
		reversal.stun_frames++;
		reversal.last_anim = ram32(field(1, PLAYER_ANIM_PTR));
		reversal.pressed = false;
		if (position_y(1) > GROUND_Y)
			reversal.airborne = true;
		trigger = now == DOING_GUARD_STUN ? REVERSAL_ON_GUARD
			: now == DOING_HELD || reversal.airborne || reversal.stun_frames > WAKE_FRAMES ? REVERSAL_ON_WAKE
			: REVERSAL_ON_HIT;
		if (trigger != reversal.decided)
		{
			reversal.decided = trigger;
			reversal_choose(choices, trigger);
		}
		if (!reversal.armed || reversal.recording >= 0 || m->id >= 0)
			return false;
		/* a normal: its direction held, and pressed on the stun's last frame when that is known */
		*pad = m->motion[0] == '2' ? PAD_DOWN : 0;
		if (stun_ending(reversal.last_anim))
		{
			*pad = (uint16_t)(digit_pad(m->motion[0], facing_left) | m->buttons);
			reversal.pressed = true;
		}
		return true;
	}
	if (reversal.stunned)
	{
		/* free: a recording from now, a normal pressed (let go first if it was pressed on the last frame) */
		reversal.stunned = false;
		stun_ended(reversal.last_anim);
		if (reversal.armed && reversal.recording >= 0)
		{
			if (start_replay(reversal.recording, false))
				dummy.answering = true;
		}
		else if (reversal.armed && m->id < 0)
		{
			reversal.doing = true;
			reversal.at = 0;
		}
		if (getenv("SSF2T_PROBE_REVERSAL"))
		{
			printf("reversal %s trigger %d after %d stun frames: %s\n", reversal.armed ? "missed" : "started",
				reversal.decided, reversal.stun_frames, m->name);
			reversal.watch = 0;
		}
		reversal.armed = false;
	}
	if (reversal.watch >= 0)
	{
		const uint8_t state = ram8(field(1, PLAYER_STATE));

		if (state == STATE_SPECIAL || state == STATE_NORMAL || state == STATE_JUMP || reversal.watch > 30)
		{
			printf("reversal state %02x on free frame %d anim %06x\n", state, reversal.watch,
				ram32(field(1, PLAYER_ANIM_PTR)));
			reversal.watch = -1;
		}
		else
			reversal.watch++;
	}
	if (!reversal.doing)
		return false;
	{
		const uint8_t state = ram8(field(1, PLAYER_STATE));
		int at = reversal.at++;

		/* (under way: nothing more) */
		if (at > 0 && (state == STATE_NORMAL || state == STATE_SPECIAL || state == STATE_JUMP))
		{
			reversal.doing = false;
			return false;
		}
		if (reversal.pressed && at-- == 0)
		{
			*pad = digit_pad(m->motion[0], facing_left);
			return true;
		}
		if (at < (m->buttons ? PRESS_FRAMES : 2 * PRESS_FRAMES))
		{
			*pad = (uint16_t)(digit_pad(m->motion[0], facing_left) | m->buttons);
			return true;
		}
	}
	reversal.doing = false;
	return false;
}

/* ---- guarding ---- */

#define PLAYER_PROJECTILE  0x1D4u    /* u16: the player's projectile object, 0 none (owned_object_ptr) */
#define PLAYER_PROJECTILE_2 0x2AEu   /* u16: its second object, looked at without a first (owned_object2_ptr) */
#define PLAYER_ATTACKING   0x18Bu    /* u8: an attack under way (attack_flag) */
#define PLAYER_X_GAP       0x182u    /* u16: the distance to the opponent (x_gap) */
#define PLAYER_FACING_LATCH 0x1BEu   /* u8: the facing the player turns to, 0 left (facing_latch) */
#define OBJECT_X           0x006u    /* s16: an object's position */
#define OBJECT_FACING      0x012u    /* u8: an object's facing, 0 left */
#define GUARD_REACH        0xE0      /* state_pred_a's reach for an attack, and a projectile's coming on */
#define GUARD_REACH_GOING  0x70      /* a projectile's reach once past and going away */
#define GUARD_QUIET        30        /* frames free and let alone that end After first hit's guarding */

static struct
{
	bool threat, coin, crouch, hit, holding;    /* (holding: the frame's controls are the guard's) */
	int quiet, style;
} guard;

/* Player 1 attacking player 2 as the game's own guard test has it (state_pred_a and opponent_within_x_range): player
   1's projectile within reach of player 2 (0x70 on the side it faces away from), or player 1 attacking with the
   two GUARD_REACH apart or less. Back held is a guard only then, so a jump or a walk in is let alone */
static bool threatened(void)
{
	uint16_t object = ram16(field(0, PLAYER_PROJECTILE));

	if (!object)
		object = ram16(field(0, PLAYER_PROJECTILE_2));
	if (object)
	{
		const uint32_t at = 0xFF0000u | object;
		const int gap = (int16_t)(ram16(at + OBJECT_X) - (uint16_t)position_x(1));
		const bool faces_left = ram8(at + OBJECT_FACING) == 0;

		/* (to player 2's right and facing left, or to its left and facing right: coming on) */
		if (SDL_abs(gap) <= ((gap >= 0) == faces_left ? GUARD_REACH : GUARD_REACH_GOING))
			return true;
	}
	return ram8(field(0, PLAYER_ATTACKING)) != 0 && ram16(field(1, PLAYER_X_GAP)) <= GUARD_REACH;
}

/* The guard's stick: back, and down as the style has it (Auto: crouching but against a jump-in, which a crouching
   guard does not stop; Random: each attack's own). Back is by the
   facing latch: the game sets it from the two positions at the end of each step (player_x_gap_flags, as they were
   within 0x18) and a player free or guarding takes it as its facing before the guard test (state_decide_chain), so the
   facing itself is a step late as player 1 crosses over */
static uint16_t guard_stick(void)
{
	bool crouch = position_y(0) <= GROUND_Y;

	if (guard.style == GUARD_STYLE_STANDING)
		crouch = false;
	else if (guard.style == GUARD_STYLE_CROUCHING)
		crouch = true;
	else if (guard.style == GUARD_STYLE_RANDOM)
		crouch = guard.crouch;
	return (uint16_t)((ram8(field(1, PLAYER_FACING_LATCH)) == 0 ? PAD_RIGHT : PAD_LEFT) | (crouch ? PAD_DOWN : 0));
}

/* game/input_hook.h, on each of the game's steps: a frame the guard holds has its stick worked out again for the step,
   as a frame with two steps (the speeds past normal) may have the latch turn over between them */
static void guard_step(int player, uint16_t *input)
{
	if (player == 1 && guard.holding)
		*input = (uint16_t)((*input & ~PAD_STICK) | guard_stick());
}

/* Player 2's controls guarding, as the choice has it (guard_stick). Run every frame, for what it keeps; false when
   not guarding */
static bool guard_frame(const aids_choices *choices, doing now, uint16_t *pad)
{
	const bool threat = threatened();
	bool wanted = false;

	/* (After first hit: from a hit taken until player 2 is free and let alone a while) */
	if (now == DOING_HIT_STUN || now == DOING_HELD)
		guard.hit = true;
	if (threat || now != DOING_FREE)
		guard.quiet = 0;
	else if (guard.quiet < GUARD_QUIET && ++guard.quiet == GUARD_QUIET)
		guard.hit = false;
	/* (Random: each attack's own) */
	if (threat && !guard.threat)
	{
		guard.coin = (random_next() & 0x100) != 0;
		guard.crouch = (random_next() & 0x100) != 0;
	}
	guard.threat = threat;
	guard.style = choices->guard_style;
	switch (choices->guard)
	{
	case GUARD_ALWAYS: wanted = threat; break;
	case GUARD_AFTER_FIRST_HIT: wanted = threat && guard.hit; break;
	case GUARD_RANDOM: wanted = threat && guard.coin; break;
	default: break;
	}
	if (getenv("SSF2T_PROBE_GUARD_TRACE"))
		printf("guard trace one %d two %d threat %d wanted %d proj %04x x %d,%d y %d latch %d facing %d stick %x\n",
			frames.player[0].now, now, threat, wanted, ram16(field(0, PLAYER_PROJECTILE)), position_x(0), position_x(1),
			position_y(0), ram8(field(1, PLAYER_FACING_LATCH)), ram8(field(1, PLAYER_FACING)), guard_stick());
	if (!wanted)
		return false;
	*pad = guard_stick();
	return true;
}

static void dummy_frame(const aids_choices *choices)
{
	const int slot = SDL_clamp(choices->slot, 0, AIDS_SLOTS - 1);
	const bool record = choices->dummy == DUMMY_RECORD, replay_any = choices->dummy == DUMMY_REPLAY_ANY;
	const bool replay = choices->dummy == DUMMY_REPLAY || replay_any;
	const bool on_right = position_x(1) >= position_x(0);
	const uint16_t one = pad_read(0), two = pad_read(1), keep = (uint16_t)(two & ~(PAD_STICK | PAD_BUTTONS));
	uint16_t pad, guard_pad = 0;
	bool guarding;
	doing now;

	if (record && !dummy.recording)
		recorded[slot] = 0;    /* (chosen: a new recording) */
	if (!record && dummy.recording)
		trim(dummy.record_slot);
	if (replay && !dummy.replaying)
	{
		start_replay(slot, replay_any);
		dummy.replay_pause = 0;
	}
	dummy.recording = record;
	dummy.replaying = replay;
	guard.holding = false;
	if (record)
		dummy.record_slot = slot;
	/* (a round's bring-up and its KO: nothing could act on a recording made there) */
	if (ram8(field(1, PLAYER_STATE_PHASE)) != 2)
		return;
	if (record)
	{
		/* player 1's controls work player 2, and are kept */
		if (recorded[slot] < RECORDING_MOST)
			recordings[slot][recorded[slot]++] = turned((uint16_t)(one & (PAD_STICK | PAD_BUTTONS)), on_right);
		pad_write(1, (uint16_t)(keep | (one & (PAD_STICK | PAD_BUTTONS))));
		pad_write(0, (uint16_t)(one & ~(PAD_STICK | PAD_BUTTONS)));
		return;
	}
	/* a reversal: chosen as player 2 is put in its stun, and worked through it */
	now = frames.player[1].now;
	pad = (uint16_t)(two & (PAD_STICK | PAD_BUTTONS));
	guarding = guard_frame(choices, now, &guard_pad);
	if (reversal_frame(choices, now, &pad))
		;
	else if (guarding && !dummy.answering && !replay)
	{
		pad = guard_pad;
		guard.holding = true;
	}
	else if (dummy.answering)
	{
		pad = turned(recordings[dummy.replay_slot][dummy.replay_at], on_right);
		if (++dummy.replay_at >= recorded[dummy.replay_slot])
		{
			dummy.answering = false;
			dummy.replay_at = 0;
			dummy.replay_pause = REPLAY_PAUSE;
		}
	}
	else if (replay)
	{
		pad = 0;
		if (!recorded[dummy.replay_slot])
			start_replay(slot, replay_any);
		else if (dummy.replay_pause > 0)
			dummy.replay_pause--;
		else
		{
			pad = turned(recordings[dummy.replay_slot][dummy.replay_at], on_right);
				if (++dummy.replay_at >= recorded[dummy.replay_slot])
			{
				start_replay(slot, replay_any);
				dummy.replay_pause = REPLAY_PAUSE;
			}
		}
	}
	else if (choices->dummy == DUMMY_CROUCH)
		pad = PAD_DOWN;
	else if (choices->dummy == DUMMY_WALK_FORWARD)
		pad = on_right ? PAD_LEFT : PAD_RIGHT;
	else if (choices->dummy == DUMMY_WALK_BACK)
		pad = on_right ? PAD_RIGHT : PAD_LEFT;
	else if (choices->dummy == DUMMY_JUMP)
		pad = PAD_UP;
	else if (choices->dummy == DUMMY_STAND)
		pad = 0;
	pad_write(1, (uint16_t)(keep | pad));
}

/* ---- the frame ---- */

static int last_life[2];
static uint8_t last_state[2];
static bool last_guarded[2], seen;

void aids_reset(void)
{
	memset(&frames, 0, sizeof(frames));
	frames.advantage_for = -1;
	memset(taken, 0, sizeof(taken));
	for (int player = 0; player < 2; player++)
		taken[player].since = DAMAGE_FRESH;
	memset(held, 0, sizeof(held));
	seen = false;
	dummy.recording = dummy.replaying = false;
	game_reversal_hook = reversal_request;
	game_input_hook = guard_step;
	aids_round();
}

void aids_stop(void)
{
	game_reversal_hook = NULL;
	game_input_hook = NULL;
}

void aids_round(void)
{
	dummy.replay_at = dummy.replay_pause = 0;
	dummy.answering = false;
	dummy.was = DOING_FREE;
	reversal.stunned = reversal.armed = reversal.doing = false;
	reversal.decided = -1;
	reversal.watch = -1;
	memset(&guard, 0, sizeof(guard));
}

void aids_life_set(int player)
{
	last_life[player] = (int16_t)ram16(field(player, PLAYER_LIFE));
}

void aids_before_frame(const aids_choices *choices)
{
	for (int player = 0; player < 2; player++)
	{
		const int life = (int16_t)ram16(field(player, PLAYER_LIFE));
		const bool guarded = guard_stunned(player);

		/* a hit: what the frame before took (and whether the victim was already reeling as it began) */
		if (seen && life < last_life[player])
		{
			combo_hit(player, last_life[player] - life, last_state[player] == STATE_HIT
				|| last_state[player] == STATE_THROWN);
			frames_contact(player, false);
			if (player == 1 && getenv("SSF2T_PROBE_GUARD"))
				printf("guard probe: hit (player 1 state %02x y %d projectile %04x)\n", ram8(field(0, PLAYER_STATE)), position_y(0), ram16(field(0, 0x1D4u)));
		}
		/* a guarded hit, which may take nothing: its first step reeling with a guard reaction */
		if (guarded && !last_guarded[player])
		{
			frames_contact(player, true);
			if (player == 1 && getenv("SSF2T_PROBE_GUARD"))
				printf("guard probe: guarded (player 1 state %02x y %d projectile %04x)\n", ram8(field(0, PLAYER_STATE)), position_y(0), ram16(field(0, 0x1D4u)));
		}
		last_guarded[player] = guarded;
		last_life[player] = life;
		last_state[player] = ram8(field(player, PLAYER_STATE));
		if (taken[player].since < DAMAGE_FRESH)
			taken[player].since++;
	}
	seen = true;
	frames_step(0);
	frames_step(1);
	/* (a test aid, SSF2T_PROBE_ATTACK: player 1 walks at player 2, whichever side it is on, and hits it; =jump:
	   jumps in at it from close and kicks on the way down; =cross: backs off to SSF2T_PROBE_CROSS apart (100), jumps
	   over it and kicks once falling below SSF2T_PROBE_CROSS_KICK over the floor (50), a cross-up at 102-106) */
	if (getenv("SSF2T_PROBE_ATTACK") && ram8(field(0, PLAYER_STATE_PHASE)) == 2)
	{
		const int CROSS_FROM = getenv("SSF2T_PROBE_CROSS") ? atoi(getenv("SSF2T_PROBE_CROSS")) : 100;
		const int CROSS_KICK = getenv("SSF2T_PROBE_CROSS_KICK") ? atoi(getenv("SSF2T_PROBE_CROSS_KICK")) : 50;
		static uint32_t tick;
		static int was_y;
		const char *attack = getenv("SSF2T_PROBE_ATTACK");
		const bool cross = !strcmp(attack, "cross");
		const uint16_t toward = position_x(1) >= position_x(0) ? PAD_RIGHT : PAD_LEFT;
		const int apart = SDL_abs(position_x(1) - position_x(0));
		uint16_t pad = toward;

		tick++;
		if (strcmp(attack, "jump") && !cross)
			pad |= tick % 45 < 4 ? PAD_LK : 0;
		else if (position_y(0) > GROUND_Y)
		{
			if (!cross)
				pad |= tick % 2 ? PAD_HK : 0;
			else
			{
				pad = 0;    /* (the jump's direction is its own; toward would turn over the top) */
				if (position_y(0) < was_y && position_y(0) < GROUND_Y + CROSS_KICK)
					pad |= tick % 2 ? PAD_MK : 0;
			}
		}
		else if (cross && apart < CROSS_FROM)
			pad = toward == PAD_RIGHT ? PAD_LEFT : PAD_RIGHT;    /* (back off to the jump's distance) */
		else if (apart < (cross ? CROSS_FROM + 8 : 110) && tick % 60 < 3)
			pad |= PAD_UP;
		was_y = position_y(0);
		pad_write(0, (uint16_t)((pad_read(0) & ~(PAD_STICK | PAD_BUTTONS)) | pad));
	}
	dummy_frame(choices);
	for (int player = 0; player < 2; player++)
		inputs_push(player, pad_read(player), faces_left(player));
}

/* ---- the picture ---- */

static const SDL_Color text_colour = { 198, 206, 220, 255 },
	bright = { 255, 226, 120, 255 }, faint = { 112, 120, 136, 255 };

/* The readouts' measures in the window: a picture pixel, the letters' scale and a line */
typedef struct
{
	SDL_Rect place;
	double pixel;
	int scale, line, pad;
} measures;

static measures measure(SDL_Rect place)
{
	measures m;

	m.place = place;
	m.pixel = place.h / (double)PICTURE_HEIGHT;
	m.scale = SDL_max(1, (int)(m.pixel * 0.75));    /* (a little smaller than a picture pixel's letters) */
	m.line = 14 * m.scale;
	m.pad = 3 * m.scale;
	return m;
}

static int at_x(const measures *m, double x)
{
	return m->place.x + (int)(x * m->place.w / PICTURE_WIDTH + 0.5);
}

static int at_y(const measures *m, double y)
{
	return m->place.y + (int)(y * m->pixel + 0.5);
}

/* With no ground behind them, the letters have a shadow to be read over any picture */
static void text(const measures *m, int x, int y, const char *line, SDL_Color colour)
{
	static const SDL_Color shadow = { 0, 0, 0, 255 };

	letters_draw_at(&frontend_font, line, x + m->scale, y + m->scale, m->scale, shadow);
	letters_draw_at(&frontend_font, line, x, y, m->scale, colour);
}

static int width_of(const measures *m, const char *line)
{
	return letters_width(&frontend_font, line, m->scale);
}

/* Lines of a label and a number, their box's top left at (x, y) or (right) its top right */
typedef struct
{
	const char *label;
	char number[32];
	SDL_Color colour;
} readout_line;

static void readout(const measures *m, int x, int y, bool right, const readout_line *lines, int count)
{
	int label_width = 0, number_width = 0, width;
	SDL_Rect box;

	for (int index = 0; index < count; index++)
	{
		label_width = SDL_max(label_width, width_of(m, lines[index].label));
		number_width = SDL_max(number_width, width_of(m, lines[index].number));
	}
	width = label_width + (number_width ? 4 * m->pad + number_width : 0);
	box.x = right ? x - width - 2 * m->pad : x;
	box.y = y;
	box.w = width + 2 * m->pad;
	box.h = count * m->line + 2 * m->pad;
	for (int index = 0; index < count; index++)
	{
		const int line_y = box.y + m->pad + index * m->line;

		text(m, box.x + m->pad, line_y, lines[index].label, lines[index].colour);
		text(m, box.x + m->pad + label_width + 4 * m->pad, line_y, lines[index].number, lines[index].colour);
	}
}

/* What hits have done to each player, low at that player's side */
static void draw_damage(const measures *m)
{
	for (int player = 0; player < 2; player++)
	{
		readout_line lines[4];
		int count = 0;
		const SDL_Color now = taken[player].since >= DAMAGE_FRESH ? faint : bright;

		lines[count].label = player == 0 ? "P1 TAKEN" : "P2 TAKEN";
		lines[count].number[0] = 0;
		lines[count++].colour = text_colour;
		if (!taken[player].best_hits)
		{
			lines[count].label = "-";
			lines[count].number[0] = 0;
			lines[count++].colour = faint;
		}
		else
		{
			lines[count].label = "LAST";
			snprintf(lines[count].number, sizeof(lines[count].number), "%d", taken[player].last);
			lines[count++].colour = now;
			lines[count].label = "COMBO";
			snprintf(lines[count].number, sizeof(lines[count].number), "%d (%d)", taken[player].combo, taken[player].hits);
			lines[count++].colour = now;
			lines[count].label = "BEST";
			snprintf(lines[count].number, sizeof(lines[count].number), "%d (%d)", taken[player].best,
				taken[player].best_hits);
			lines[count++].colour = text_colour;
		}
		readout(m, player == 0 ? at_x(m, 6) : at_x(m, PICTURE_WIDTH - 6), at_y(m, 200) - count * m->line - 2 * m->pad,
			player == 1, lines, count);
	}
}

/* Each player's last move and who came out of the last exchange first, under the clock */
static void draw_frames(const measures *m)
{
	readout_line lines[3];
	int width = 0;

	for (int player = 0; player < 2; player++)
	{
		const track *t = &frames.player[player];

		lines[player].label = player == 0 ? "P1" : "P2";
		if (t->shown_at)
		{
			snprintf(lines[player].number, sizeof(lines[player].number), "%d / %d / %d", t->shown_startup, t->shown_active,
				t->shown_recovery);
			lines[player].colour = bright;
		}
		else
		{
			snprintf(lines[player].number, sizeof(lines[player].number), "-");
			lines[player].colour = faint;
		}
	}
	lines[2].label = "ADV";
	if (frames.advantage_for >= 0)
	{
		snprintf(lines[2].number, sizeof(lines[2].number), "P%d %+d %s", frames.advantage_for + 1, frames.advantage,
			frames.advantage_guarded ? "GUARD" : "HIT");
		lines[2].colour = text_colour;
	}
	else
	{
		snprintf(lines[2].number, sizeof(lines[2].number), "-");
		lines[2].colour = faint;
	}
	for (const readout_line &line : lines)
		width = SDL_max(width, width_of(m, line.number));
	/* (centred: the labels' column and the numbers', and the box round them) */
	width += width_of(m, "ADV") + 6 * m->pad;
	readout(m, m->place.x + (m->place.w - width) / 2, at_y(m, 48), false, lines, 3);
}

/* The input display's pictures (ports/sdl2/icons): icons.bmp beside the executable, one row of
   cells, the directions by their keypad number (no 5) then the six buttons. The sheet is made again at the size
   drawn, each cell's pixels averaged down from the file's (their colours weighted by their alpha), so it is drawn a
   pixel to a pixel and stays smooth whatever the window's size */
#define ICONS          14
#define ICON_BUTTONS   8    /* the first button's cell */

static SDL_Surface *icon_file;    /* (ARGB8888) */
static display_image *icon_sheet;
static int icon_size;
static bool icon_tried;

static void load_icons(void)
{
	char *base = SDL_GetBasePath();
	char path[1024];
	SDL_Surface *loaded;

	icon_tried = true;
	SDL_snprintf(path, sizeof(path), "%sicons.bmp", base ? base : "");
	SDL_free(base);
	if ((loaded = SDL_LoadBMP(path)) == NULL)
	{
		fprintf(stderr, "icons.bmp is not beside the executable: the input display in words\n");
		return;
	}
	icon_file = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_ARGB8888, 0);
	SDL_FreeSurface(loaded);
}

/* The sheet at 'size' pixels a cell: false if there is none */
static bool icons_at(int size)
{
	SDL_Surface *made;
	const int cell = icon_file ? icon_file->h : 0;

	if (!icon_tried)
		load_icons();
	if (!icon_file || cell <= 0 || icon_file->w < ICONS * cell)
		return false;
	if (icon_sheet && icon_size == size)
		return true;
	if ((made = SDL_CreateRGBSurfaceWithFormat(0, ICONS * size, size, 32, SDL_PIXELFORMAT_ARGB8888)) == NULL)
		return false;
	for (int icon = 0; icon < ICONS; icon++)
		for (int y = 0; y < size; y++)
			for (int x = 0; x < size; x++)
			{
				/* the file's pixels this one covers */
				const int x0 = x * cell / size, x1 = SDL_max(x0 + 1, (x + 1) * cell / size);
				const int y0 = y * cell / size, y1 = SDL_max(y0 + 1, (y + 1) * cell / size);
				double r = 0, g = 0, b = 0, a = 0;
				int count = 0;

				for (int sy = y0; sy < y1; sy++)
					for (int sx = x0; sx < x1; sx++)
					{
						const Uint32 pixel = ((const Uint32 *)((const Uint8 *)icon_file->pixels + sy * icon_file->pitch))
							[icon * cell + sx];
						const double alpha = (pixel >> 24) / 255.0;

						r += alpha * ((pixel >> 16) & 0xFF);
						g += alpha * ((pixel >> 8) & 0xFF);
						b += alpha * (pixel & 0xFF);
						a += alpha;
						count++;
					}
				((Uint32 *)((Uint8 *)made->pixels + y * made->pitch))[icon * size + x] = a > 0
					? (Uint32)(a / count * 255.0 + 0.5) << 24 | (Uint32)(r / a + 0.5) << 16 | (Uint32)(g / a + 0.5) << 8
						| (Uint32)(b / a + 0.5)
					: 0u;
			}
	display_image_destroy(icon_sheet);
	icon_sheet = display_image_create(made);
	SDL_FreeSurface(made);
	icon_size = size;
	return icon_sheet != NULL;
}

/* One of the sheet's cells at (x, y), over its shadow */
static void icon(const measures *m, int which, int x, int y)
{
	static const SDL_Color shadow = { 0, 0, 0, 255 }, white = { 255, 255, 255, 255 };
	const SDL_Rect from = { which * icon_size, 0, icon_size, icon_size };
	const SDL_Rect under = { x + m->scale, y + m->scale, icon_size, icon_size }, to = { x, y, icon_size, icon_size };

	display_image_draw(icon_sheet, from, under, shadow);
	display_image_draw(icon_sheet, from, to, white);
}

/* What each player holds, newest first, in a column at that player's side: how many frames, then the stick's
   direction as the stick was pushed on the screen and the buttons as pictures (nothing for the middle); the words
   when there are no pictures are the notation's, turned so that 6 is forward */
static void draw_inputs(const measures *m)
{
	static const int direction_cell[10] = { -1, 0, 1, 2, 3, -1, 4, 5, 6, 7 };
	const int size = 12 * m->scale, gap = m->scale;
	const bool pictures = icons_at(size);

	for (int player = 0; player < 2; player++)
		for (int row = 0; row < INPUT_ROWS && held[player][row].frames; row++)
		{
			const SDL_Color colour = row == 0 ? bright : text_colour;
			const int y = at_y(m, 46) + row * m->line;
			char line[48];
			int cells[7], count = 0, width, x;

			if (!pictures)
			{
				char what[40];

				notation(what, sizeof(what), held[player][row].pad, held[player][row].facing_left);
				if (player == 0)
					snprintf(line, sizeof(line), "%3d  %s", held[player][row].frames, what);
				else
					snprintf(line, sizeof(line), "%s  %3d", what, held[player][row].frames);
				width = width_of(m, line);
				text(m, player == 0 ? at_x(m, 4) : at_x(m, PICTURE_WIDTH - 4) - width, y, line, colour);
				continue;
			}
			/* (the arrow as the stick was pushed on the screen, not turned by the player's facing) */
			if (direction_cell[keypad(held[player][row].pad, false)] >= 0)
				cells[count++] = direction_cell[keypad(held[player][row].pad, false)];
			for (int button = 0; button < 6; button++)
				if (held[player][row].pad & (PAD_LP << button))
					cells[count++] = ICON_BUTTONS + button;
			snprintf(line, sizeof(line), "%3d", held[player][row].frames);
			/* (the pictures centred on the letters' line: the game's 8x8 letters sit on rows 4 to 11 of 16) */
			width = width_of(m, line) + 3 * gap + count * (size + gap);
			x = player == 0 ? at_x(m, 4) : at_x(m, PICTURE_WIDTH - 4) - width;
			if (player == 0)
			{
				text(m, x, y, line, colour);
				x += width_of(m, line) + 3 * gap;
			}
			for (int index = 0; index < count; index++, x += size + gap)
				icon(m, cells[index], x, y + 2 * m->scale);
			if (player == 1)
				text(m, x + 2 * gap, y, line, colour);
		}
}

/* Recording or replaying: what and how far */
static void draw_dummy(const measures *m)
{
	char line[48];
	const int slot = dummy.recording ? dummy.record_slot : dummy.replay_slot;

	if (!dummy.recording && !dummy.replaying)
		return;
	if (dummy.recording)
		snprintf(line, sizeof(line), "REC %d  %.1f s", slot + 1, recorded[slot] / 60.0);
	else if (!recorded[slot])
		snprintf(line, sizeof(line), "NOTHING RECORDED");
	else
		snprintf(line, sizeof(line), "PLAY %d  %.1f / %.1f s", slot + 1, dummy.replay_at / 60.0, recorded[slot] / 60.0);
	{
		const int width = width_of(m, line), y = at_y(m, 200) - m->line - 2 * m->pad;
		const SDL_Rect box = { m->place.x + (m->place.w - width) / 2 - m->pad, y, width + 2 * m->pad,
			m->line + 2 * m->pad };

		text(m, box.x + m->pad, y + m->pad, line, dummy.recording ? SDL_Color{ 255, 90, 90, 255 } : bright);
	}
}

/* ---- the boxes ---- */

enum
{
	BOX_PUSH, BOX_HURT, BOX_ATTACK, BOX_THROWABLE
};

typedef struct
{
	int kind, x, y, half_width, half_height;
} stage_box;

/* One of the five lists' box for the frame shown (get_box): false when the frame names none */
static bool box_of(int player, int list, stage_box *box)
{
	/* the animation frame's byte naming the record, the list's word in the table set, a record's size */
	static const struct
	{
		uint32_t frame_field, list_offset, size;
	} shapes[5] = { { 0x08, 0x00, 4 }, { 0x09, 0x02, 4 }, { 0x0A, 0x04, 4 }, { 0x0C, 0x06, 16 }, { 0x0D, 0x08, 4 } };
	const uint32_t frame = ram32(field(player, PLAYER_ANIM_PTR)), table = ram32(field(player, PLAYER_HITBOX_PTR));
	uint8_t id;
	uint32_t list_at, record;
	int16_t list_from;
	int x;

	if (!frame || !table || !(id = program8(frame + shapes[list].frame_field)))
		return false;
	list_at = table + shapes[list].list_offset;
	/* (a signed word from the table set's base, the id a signed byte scaled by the record's size) */
	list_from = (int16_t)(program8(list_at) << 8 | program8(list_at + 1));
	record = (uint32_t)((int32_t)table + list_from + (int8_t)id * (int32_t)shapes[list].size);
	/* an attack record's +5 with its high bit set is the x offset instead, less the whole byte; the offsets are
	   kept as if facing left */
	if (list == 3 && (program8(record + 5) & 0x80))
		x = -(int)program8(record + 5);
	else
		x = (int8_t)program8(record);
	if (!faces_left(player))
		x = -x;
	box->x = position_x(player) + x;
	box->y = position_y(player) + (int8_t)program8(record + 1);
	box->half_width = (int8_t)program8(record + 2);
	box->half_height = (int8_t)program8(record + 3);
	return true;
}

bool aids_attack_box(int player, int *bottom, int *top)
{
	stage_box box;

	if (!box_of(player, 3, &box))
		return false;
	*bottom = box.y - box.half_height - GROUND_Y;
	*top = box.y + box.half_height - GROUND_Y;
	return true;
}

static int boxes_of(int player, stage_box *boxes)
{
	/* the push box first and the attack box last: drawn in that order, the attack box on top */
	static const struct
	{
		int list, kind;
	} lists[5] = { { 4, BOX_PUSH }, { 0, BOX_HURT }, { 1, BOX_HURT }, { 2, BOX_HURT }, { 3, BOX_ATTACK } };
	int count = 0;

	for (const auto &list : lists)
		if (box_of(player, list.list, &boxes[count]))
			boxes[count++].kind = list.kind;
	/* the throwable box: a line (no height of its own), drawn over the rest */
	boxes[count].kind = BOX_THROWABLE;
	boxes[count].x = position_x(player);
	boxes[count].y = position_y(player) + (int16_t)ram16(field(player, PLAYER_THROWABLE_Y));
	boxes[count].half_width = (int16_t)ram16(field(player, PLAYER_THROWABLE_BOX));
	boxes[count].half_height = 0;
	if (ram8(field(player, PLAYER_DISPLACED_X_USED)))
	{
		const int offset = (int16_t)ram16(field(player, PLAYER_DISPLACED_X));

		boxes[count].x = position_x(player) + (faces_left(player) ? -offset : offset);
	}
	if (boxes[count].half_width)
		count++;
	return count;
}

static void draw_boxes(const measures *m)
{
	static const SDL_Color colours[4] = { { 60, 220, 90, 255 }, { 70, 130, 255, 255 }, { 255, 40, 40, 255 },
		{ 250, 230, 60, 255 } };
	const int camera_x = (int16_t)ram16(RAM_SCREEN_X), camera_y = (int16_t)ram16(RAM_SCREEN_Y);
	const int thick = SDL_max(1, m->scale / 2);

	for (int player = 0; player < 2; player++)
	{
		stage_box boxes[6];
		const int count = boxes_of(player, boxes);

		for (int index = 0; index < count; index++)
		{
			const stage_box *box = &boxes[index];
			const double left = box->x - box->half_width - camera_x;
			const double top = FLOOR_LINE - (box->y - camera_y) - box->half_height;
			SDL_Rect shown, clipped;
			SDL_Color fill = colours[box->kind];

			shown.x = at_x(m, left);
			shown.y = at_y(m, top);
			shown.w = SDL_max(thick, at_x(m, left + 2 * box->half_width) - shown.x);
			shown.h = SDL_max(thick, at_y(m, top + 2 * box->half_height) - shown.y);
			if (!SDL_IntersectRect(&shown, &m->place, &clipped))
				continue;
			fill.a = 48;
			display_fill(clipped, fill);
			{
				const SDL_Rect sides[4] = { { shown.x, shown.y, shown.w, thick },
					{ shown.x, shown.y + shown.h - thick, shown.w, thick }, { shown.x, shown.y, thick, shown.h },
					{ shown.x + shown.w - thick, shown.y, thick, shown.h } };

				for (const SDL_Rect &side : sides)
					if (SDL_IntersectRect(&side, &m->place, &clipped))
						display_fill(clipped, colours[box->kind]);
			}
		}
	}
}

void aids_draw(const aids_choices *choices, SDL_Rect place)
{
	const measures m = measure(place);

	if (choices->boxes)
		draw_boxes(&m);
	if (!frontend_font.sheet)
		return;
	if (choices->inputs)
		draw_inputs(&m);
	if (choices->damage)
		draw_damage(&m);
	if (choices->frames)
		draw_frames(&m);
	draw_dummy(&m);
}
