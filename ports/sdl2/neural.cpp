/**
 *    Name:        neural.cpp
 *    Description: the neural Ryu (neural.h)
 *    Version:     0.1.0
 *    Created:     17-12-2026
 *    Modified:    17-12-2026
 *
 *    license:BSD-3-Clause
 *    Everything here that says what the network sees or does is runtime/src/env.cpp's, copied: a change to one is
 *    a change to the other, or the network plays a game it was not taught.
 */
#include "neural.h"
#include "set_record.h"
#include "corner_lock.h"

#include "board_io.h"

#include "game/data.h"

#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace
{

#define PLAYER_PROJECTILE   0x1D4u      /* u16: the player's projectile object, 0 none */
#define PLAYER_PROJECTILE_2 0x2AEu      /* u16: its second */
#define PLAYER_CHARACTER    0x391u      /* u8 */
#define OBJECT_X            0x006u
#define RAM_ROUND_DECIDED   0xFF82F1u   /* u8: the round is decided (a knockout, the time over) */
#define MATCH_RUNNING       0x0Au       /* RAM_CURR_GAMESTATE while a round is fought */
#define LIFE_FULL           144
#define RAM_ROUND_TIMER     0xFF8DCEu   /* u8: the clock's seconds, in BCD */
#define PLAYER_DIZZY_BYTE   0x1F0u      /* u8: dizzy (shadow.cpp's PLAYER_DIZZY) */
#define STAGE_LEFT          256         /* the walls: where the camera stops (shadow.cpp's) */
#define STAGE_RIGHT         1024
#define SCREEN_MIRROR       (256 + 1024 - 0x180)    /* the camera's place mirrored from: env.cpp's */

constexpr int FEATURES = 39;
constexpr int HISTORY = 8;
constexpr int FIELDS = HISTORY * FEATURES;
constexpr int DELAY = 4;                /* the newest frames held back (the learner's --delay) */
constexpr int DECISION_FRAMES = 4;
constexpr int ACTION_FRAMES_MOST = 16;
constexpr uint32_t FILE_VERSION = 6;    /* (6: a u32 of its kind after what it carries, KIND_BRANCH, KIND_FILM or
                                           KIND_CORE: ppo.py's Policy kinds) */
/* (5: a u32 of what it carries from round to round after the memory's
                                           units: 1 its memory, kept until a set begins (neural_seed, neural_load),
                                           2 the set's record shown it after its raw fields, set_record.h, 4 that
                                           record's revision 2, not 1) */    /* (2: raw controls may be had, env.cpp's --raw; 3: and its own fields seen
                                           at once, env.cpp's --own-now, the 4 bit of the kind; 1 is read as ever) */
constexpr uint32_t KIND_BRANCH = 0, KIND_FILM = 1, KIND_CORE = 2;
/* env.cpp's --raw, its constants as there */
constexpr int RAW_STICKS = 9, RAW_BUTTONS = 7, RAW_ACTIONS = RAW_STICKS * RAW_BUTTONS, RAW_DECISION = 2;
constexpr int RING = 40;
constexpr int TWITCH_FIELDS[] = { 0, 13, 14, 15, 20, 21, 22, 33 };
constexpr int TWITCH_COUNT = (int)(sizeof(TWITCH_FIELDS) / sizeof(TWITCH_FIELDS[0]));
constexpr int OWN_NOW_FIELDS[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 25, 28, 29, 30, 31, 32 };
constexpr int TWITCH_FRAMES = 2, PICTURE_FRAMES = 4, OWN_FRAMES = 16, OWN_FIELDS = 8;
constexpr int RAW_FIELDS = PICTURE_FRAMES * FEATURES + TWITCH_FRAMES * TWITCH_COUNT + OWN_FRAMES * OWN_FIELDS;
constexpr int FIELDS_MOST = RAW_FIELDS + SET_RECORD_FIELDS > HISTORY * FEATURES ? RAW_FIELDS + SET_RECORD_FIELDS
	: HISTORY * FEATURES;
/* env.cpp's --hybrid: these specials after the raw actions, as ACTIONS has them */
const char *const HYBRID_SPECIALS[] = { "hadouken_jab", "hadouken_medium", "hadouken_strong", "shakunetsu_jab",
	"shakunetsu_medium", "shakunetsu_strong", "tatsumaki_short", "tatsumaki_medium", "tatsumaki_roundhouse",
	"shoryuken_jab", "shoryuken_medium", "shoryuken_strong", "super_jab",
	/* (the buffered cancels: a network taught before them knows the first HYBRID_LEGACY) */
	"cancel_crMK_hadouken_jab", "cancel_crMK_hadouken_strong", "cancel_crMK_shakunetsu_strong",
	"cancel_crMK_tatsumaki_roundhouse", "cancel_crHP_hadouken_strong", "cancel_crHP_tatsumaki_roundhouse",
	"cancel_crHP_shoryuken_strong", "cancel_stHP_hadouken_strong", "cancel_stHP_shoryuken_strong",
	"cancel_stHP_shakunetsu_strong", "cancel_crMP_hadouken_strong", "cancel_crLK_hadouken_jab",
	"cancel_stMP_hadouken_strong", "cancel_crHK_hadouken_strong", "cancel_crHK_hadouken_jab" };
constexpr int HYBRID_COUNT = (int)(sizeof(HYBRID_SPECIALS) / sizeof(HYBRID_SPECIALS[0]));
constexpr int HYBRID_LEGACY = 13;       /* (the specials before the buffered cancels: an older network knows these) */

/* ---- the actions: env.cpp's ACTIONS, in its order (a network knows an action by its place) ---- */

enum
{
	TOWARD = PAD_RIGHT, AWAY = PAD_LEFT, DOWN = PAD_DOWN, UP = PAD_UP,
	LP = PAD_LP, MP = PAD_MP, HP = PAD_HP, LK = PAD_LK, MK = PAD_MK, HK = PAD_HK
};

struct action
{
	const char *name;
	int frames;
	uint16_t pad[ACTION_FRAMES_MOST];
};

constexpr uint16_t NONE = 0u;

const action ACTIONS[] = {
	/* the holds: four frames of one thing, the length of a decision */
	{ "wait",            4, { NONE, NONE, NONE, NONE } },
	{ "forward",         4, { TOWARD, TOWARD, TOWARD, TOWARD } },
	{ "back",            4, { AWAY, AWAY, AWAY, AWAY } },    /* (and a standing block) */
	{ "crouch",          4, { DOWN, DOWN, DOWN, DOWN } },
	{ "crouch_back",     4, { DOWN | AWAY, DOWN | AWAY, DOWN | AWAY, DOWN | AWAY } },    /* (a low block) */
	{ "jump_up",         4, { UP, UP, UP, NONE } },
	{ "jump_forward",    4, { UP | TOWARD, UP | TOWARD, UP | TOWARD, NONE } },
	{ "jump_back",       4, { UP | AWAY, UP | AWAY, UP | AWAY, NONE } },
	/* the normals: pressed and let go. Standing or crouching is the stick's; in the air they are air attacks. */
	{ "jab",             2, { LP, NONE } },
	{ "medium_punch",    2, { MP, NONE } },
	{ "strong",          2, { HP, NONE } },
	{ "short",           2, { LK, NONE } },
	{ "forward_kick",    2, { MK, NONE } },
	{ "roundhouse",      2, { HK, NONE } },
	/* The low attacks are done on down and away, held for the whole of the decision: the stick is then a low
	   block on every frame the attack is not out on, which is what a person's hand does. Down alone would
	   leave the side crouching with no guard whenever the attack was late, recovering, or did not come. */
	{ "crouch_jab",      4, { DOWN | AWAY | LP, DOWN | AWAY, DOWN | AWAY, DOWN | AWAY } },
	{ "crouch_strong",   4, { DOWN | AWAY | HP, DOWN | AWAY, DOWN | AWAY, DOWN | AWAY } },
	{ "crouch_short",    4, { DOWN | AWAY | LK, DOWN | AWAY, DOWN | AWAY, DOWN | AWAY } },
	{ "crouch_roundhouse", 4, { DOWN | AWAY | HK, DOWN | AWAY, DOWN | AWAY, DOWN | AWAY } },
	{ "throw",           2, { TOWARD | HP, NONE } },
	{ "throw_kick",      2, { TOWARD | HK, NONE } },
	/* Ryu's own: the quarter circles a frame or two of each direction, the button held over the last two */
	{ "hadouken_jab",    8, { DOWN, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD, TOWARD | LP,
	                          TOWARD | LP } },
	{ "hadouken_strong", 8, { DOWN, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD, TOWARD | HP,
	                          TOWARD | HP } },
	{ "shoryuken_jab",   8, { TOWARD, TOWARD, DOWN, DOWN, DOWN | TOWARD, DOWN | TOWARD, DOWN | TOWARD | LP,
	                          DOWN | TOWARD | LP } },
	{ "shoryuken_strong", 8, { TOWARD, TOWARD, DOWN, DOWN, DOWN | TOWARD, DOWN | TOWARD, DOWN | TOWARD | HP,
	                           DOWN | TOWARD | HP } },
	{ "tatsumaki_short", 8, { DOWN, DOWN, DOWN | AWAY, DOWN | AWAY, AWAY, AWAY, AWAY | LK, AWAY | LK } },
	{ "tatsumaki_roundhouse", 8, { DOWN, DOWN, DOWN | AWAY, DOWN | AWAY, AWAY, AWAY, AWAY | HK, AWAY | HK } },
	/* the super: two quarter circles and a punch, a frame each so that the whole of it is within the game's window */
	{ "super_jab",      10, { DOWN, DOWN | TOWARD, TOWARD, NONE, DOWN, DOWN | TOWARD, TOWARD, NONE, TOWARD | LP,
	                          TOWARD | LP } },
	{ "super_strong",   10, { DOWN, DOWN | TOWARD, TOWARD, NONE, DOWN, DOWN | TOWARD, TOWARD, NONE, TOWARD | HP,
	                          TOWARD | HP } },
	/* The pokes a fight at this range is mostly made of. They come last, and anything added later must come
	   after them: a learner knows an action by its place here, so putting one in the middle would turn
	   everything it had learnt of the actions after it into something else. */
	{ "crouch_medium_punch", 4, { DOWN | AWAY | MP, DOWN | AWAY, DOWN | AWAY, DOWN | AWAY } },
	{ "crouch_forward_kick", 4, { DOWN | AWAY | MK, DOWN | AWAY, DOWN | AWAY, DOWN | AWAY } },
	/* The rest of what Ryu has. The table above gave him two strengths of each special and left one special
	   out altogether, so a third of his moves were not his to use: the game's own list (ports/sdl2/moves.cpp)
	   has Hadouken, Shoryuken, Tatsumaki, Shakunetsu Hadouken and Shinku Hadouken, each at three strengths.
	   These come last, as anything added must: a policy knows an action by its place here. */
	{ "hadouken_medium",  8, { DOWN, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD, TOWARD | MP,
	                           TOWARD | MP } },
	{ "shoryuken_medium", 8, { TOWARD, TOWARD, DOWN, DOWN, DOWN | TOWARD, DOWN | TOWARD, DOWN | TOWARD | MP,
	                           DOWN | TOWARD | MP } },
	{ "tatsumaki_medium", 8, { DOWN, DOWN, DOWN | AWAY, DOWN | AWAY, AWAY, AWAY, AWAY | MK, AWAY | MK } },
	/* the red fireball: a half circle back, which no action here had */
	{ "shakunetsu_jab",   8, { AWAY, AWAY, DOWN | AWAY, DOWN, DOWN | TOWARD, TOWARD, TOWARD | LP,
	                           TOWARD | LP } },
	{ "shakunetsu_medium", 8, { AWAY, AWAY, DOWN | AWAY, DOWN, DOWN | TOWARD, TOWARD, TOWARD | MP,
	                            TOWARD | MP } },
	{ "shakunetsu_strong", 8, { AWAY, AWAY, DOWN | AWAY, DOWN, DOWN | TOWARD, TOWARD, TOWARD | HP,
	                            TOWARD | HP } },
	{ "super_medium",    10, { DOWN, DOWN | TOWARD, TOWARD, NONE, DOWN, DOWN | TOWARD, TOWARD, NONE,
	                           TOWARD | MP, TOWARD | MP } },
	/* The air game as one decision. Every one of these could already be had by jumping and then pressing on a
	   later decision, which is to say they were reachable and never found; asked for outright they are. */
	{ "air_tatsumaki",   11, { UP | TOWARD, NONE, NONE, NONE, NONE, DOWN, DOWN | AWAY, AWAY, AWAY | HK,
	                           AWAY | HK, NONE } },
	{ "jump_in_strong",  12, { UP | TOWARD, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, HP, HP } },
	{ "jump_in_roundhouse", 12, { UP | TOWARD, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, HK,
	                              HK } },
	/* Cancels buffered as a person buffers them (30 December): the normal pressed on the motion's first frame and
	   the motion finished through it, the button pressed twice (frames 6 and 10, or 10 and 14 for a half circle)
	   so that the special is had on contact whenever it lands in the hit freeze. Decided before the normal, as a
	   person decides it: on a hit it combos, on a block it is blocked (safe, mostly, in this game), on a whiff the
	   game cancels nothing and the normal is only whiffed (but for cr.LK's and cr.MK's Shakunetsu, whose motion
	   ends after the normal and throws the special anyway). st.MP's and cr.HK's (a sweep into a fireball on block) added
	   at the user's word. Each tested for its special id (Ryu's 0x88) on hit, block and whiff. Last, as anything
	   added must be. */
	{ "cancel_crMK_hadouken_jab", 12, { DOWN | MK, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD, TOWARD | LP,
	                                    TOWARD, TOWARD, TOWARD, TOWARD | LP, TOWARD } },
	{ "cancel_crMK_hadouken_strong", 12, { DOWN | MK, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD,
	                                       TOWARD | HP, TOWARD, TOWARD, TOWARD, TOWARD | HP, TOWARD } },
	{ "cancel_crMK_shakunetsu_strong", 16, { DOWN | MK, DOWN, AWAY, AWAY, DOWN | AWAY, DOWN | AWAY, DOWN, DOWN,
	                                         DOWN | TOWARD, DOWN | TOWARD, TOWARD | HP, TOWARD, TOWARD, TOWARD,
	                                         TOWARD | HP, TOWARD } },
	{ "cancel_crMK_tatsumaki_roundhouse", 12, { DOWN | MK, DOWN, DOWN | AWAY, DOWN | AWAY, AWAY, AWAY, AWAY | HK,
	                                            AWAY, AWAY, AWAY, AWAY | HK, AWAY } },
	{ "cancel_crHP_hadouken_strong", 12, { DOWN | HP, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD,
	                                       TOWARD | HP, TOWARD, TOWARD, TOWARD, TOWARD | HP, TOWARD } },
	{ "cancel_crHP_tatsumaki_roundhouse", 12, { DOWN | HP, DOWN, DOWN | AWAY, DOWN | AWAY, AWAY, AWAY, AWAY | HK,
	                                            AWAY, AWAY, AWAY, AWAY | HK, AWAY } },
	{ "cancel_crHP_shoryuken_strong", 12, { DOWN | HP, DOWN, TOWARD, TOWARD, DOWN, DOWN, DOWN | TOWARD | HP,
	                                        DOWN | TOWARD, DOWN | TOWARD, DOWN | TOWARD, DOWN | TOWARD | HP,
	                                        DOWN | TOWARD } },
	{ "cancel_stHP_hadouken_strong", 12, { HP, NONE, DOWN, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD | HP, TOWARD,
	                                       TOWARD, TOWARD, TOWARD | HP, TOWARD } },
	{ "cancel_stHP_shoryuken_strong", 12, { HP, NONE, TOWARD, TOWARD, DOWN, DOWN, DOWN | TOWARD | HP, DOWN | TOWARD,
	                                        DOWN | TOWARD, DOWN | TOWARD, DOWN | TOWARD | HP, DOWN | TOWARD } },
	{ "cancel_stHP_shakunetsu_strong", 16, { HP, NONE, AWAY, AWAY, DOWN | AWAY, DOWN | AWAY, DOWN, DOWN,
	                                         DOWN | TOWARD, DOWN | TOWARD, TOWARD | HP, TOWARD, TOWARD, TOWARD,
	                                         TOWARD | HP, TOWARD } },
	{ "cancel_crMP_hadouken_strong", 12, { DOWN | MP, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD,
	                                       TOWARD | HP, TOWARD, TOWARD, TOWARD, TOWARD | HP, TOWARD } },
	{ "cancel_crLK_hadouken_jab", 12, { DOWN | LK, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD, TOWARD | LP,
	                                    TOWARD, TOWARD, TOWARD, TOWARD | LP, TOWARD } },
	{ "cancel_stMP_hadouken_strong", 12, { MP, NONE, DOWN, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD | HP, TOWARD,
	                                       TOWARD, TOWARD, TOWARD | HP, TOWARD } },
	{ "cancel_crHK_hadouken_strong", 12, { DOWN | HK, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD,
	                                       TOWARD | HP, TOWARD, TOWARD, TOWARD, TOWARD | HP, TOWARD } },
	{ "cancel_crHK_hadouken_jab", 12, { DOWN | HK, DOWN, DOWN | TOWARD, DOWN | TOWARD, TOWARD, TOWARD, TOWARD | LP,
	                                    TOWARD, TOWARD, TOWARD, TOWARD | LP, TOWARD } },
};
constexpr int ACTION_COUNT = (int)(sizeof(ACTIONS) / sizeof(ACTIONS[0]));

/* ---- the network ---- */

struct network
{
	int fields = 0, width = 0, actions = 0;
	bool raw = false;                   /* raw controls (env.cpp's --raw), seen twitch and decide frames late */
	bool hybrid = false;                /* and the specials beside them (env.cpp's --hybrid) */
	int twitch = 10, decide = 16;
	bool own_now = false;               /* its own fields of the picture from the frame now (env.cpp's --own-now) */
	bool lock_bot = false;              /* no network: the corner lock bot (corner_lock.h), BOT_CORNER_LOCK */
	int memory = 0;                     /* (version 4) a recurrent branch's units, beside the trunk: ppo.py's Policy */
	bool across_rounds = false;         /* (version 5) its memory kept from round to round until a set begins */
	bool record = false;                /* (version 5) the set's record shown it after its raw fields */
	int record_revision = 1;            /* (version 5) the record's counting it was taught with (set_record.h) */
	bool mirror_two = false;            /* (version 5, the 8 bit) side two shown the stage mirrored: env.cpp's
	                                       --mirror-two */
	uint32_t kind = KIND_BRANCH;        /* (version 6) how the memory takes part (ppo.py's Policy): a branch adding
	                                       to the scores; the branch also scaling and shifting the trunk's two layers
	                                       (film1, film2: each a layer's scale rows then its shift rows); or a
	                                       recurrent core between the first layer and the second (gru_* then its GRU,
	                                       fed the first layer, and w2 width x memory) */
	std::vector<float> w1, b1, w2, b2, w3, b3;
	std::vector<float> gru_wih, gru_whh, gru_bih, gru_bhh, memory_w, memory_b;    /* (PyTorch's GRUCell: r, z, n) */
	std::vector<float> film1_w, film1_b, film2_w, film2_b;
} net;
std::vector<float> held;                /* the branch's memory, stepped every RAW_DECISION frames: this round's, or
                                           with across_rounds the set's */
set_record record;                      /* what the network's side has seen of the other over the set */
bool set_begun;                         /* a set has just begun: the next round begins with nothing remembered */
/* (SSF2T_NEURAL_TRACE FILE: every step the branch takes, what it was shown and, where it chose, the scores it chose
    by, for neural_check.py to hold against the learner's network) */
FILE *trace_steps()
{
	static FILE *trace = nullptr;
	static bool tried = false;
	if (!tried)
	{
		tried = true;
		if (const char *path = getenv("SSF2T_NEURAL_TRACE"))
			trace = fopen(path, "w");
	}
	return trace;
}
void trace_view(const char *what, const float *seen)
{
	if (FILE *trace = trace_steps())
	{
		fprintf(trace, "%s", what);
		for (int at = 0; at < net.fields; at++)
			fprintf(trace, " %.9g", seen[at]);
	}
}
/* (a Shadow Battle opponent with no file: the person's corner fireball lock, the training env's --bot lock, for a
    person to play against and be recorded getting out of it) */
const char *const BOT_CORNER_LOCK = "bot_corner_lock";
corner_lock lock_bot;
bool loaded;

/* ---- what it sees, and what it is doing ---- */

float frames[HISTORY][FEATURES];
/* env.cpp's side_track: a move's attack seen out, a stun off the floor */
struct side_track
{
	bool box_seen, left_floor;
	uint8_t state_was;
} tracks[2];
int frames_at;                          /* where the next frame goes: the newest is at - 1 */
uint16_t work_pad[ACTION_FRAMES_MOST];
float ring[RING][FEATURES];             /* (--raw's: the side's fields, frame by frame) */
int ring_at;
float own_pressed[OWN_FRAMES][OWN_FIELDS];    /* (and its controls as pressed, as if facing right) */
int own_at;
int work_frames, work_at;
int decision_frame;                     /* frames since the round began, for the decisions' grid */
bool fighting;                          /* a round being fought, for the frame before */
FILE *recording;                        /* the session's (neural_record_frame), NULL none open */
int select_frames;                      /* frames on the select screen (neural_controls' taps) */
int record_round, record_frame_of_round, record_written;
bool record_fighting;                   /* the frame before was a round's, recorded */
bool was_running;                       /* the game's fight state, the frame before */
bool decided_stale;                     /* round_decided found set as the fight began: the last match's (VS Mode's
                                           instant rematch skips the step that clears it), not this round's, as
                                           shadow.cpp has it */
std::mt19937 chance{ std::random_device{}() };

uint32_t field(int player, uint32_t offset)
{
	return RAM_PLAYER(player) + offset;
}

int signed16(uint32_t address)
{
	return (int16_t)ram16(address);
}

bool attack_out(int side)
{
	const uint32_t frame = ram32(field(side, PLAYER_ANIM_PTR));
	const uint32_t at = (frame + 0x0Cu) & 0xFFFFFFu;

	return frame && at < GAME_PROGRAM_SIZE && game_program[at] != 0u;
}

uint16_t projectile_of(int side)
{
	const uint16_t first = ram16(field(side, PLAYER_PROJECTILE));

	return first ? first : ram16(field(side, PLAYER_PROJECTILE_2));
}

/* One side's view of the frame now: env.cpp's features_of */
void features_of(int side, float *into)
{
	const uint32_t mine = RAM_PLAYER(side), theirs = RAM_PLAYER(1 - side);
	const int my_x = signed16(mine + PLAYER_X), their_x = signed16(theirs + PLAYER_X);
	const float facing = my_x <= their_x ? 1.0f : -1.0f;
	const bool mirrored = side == 1 && net.mirror_two;    /* (env.cpp's mirror_two: the facings and the camera) */
	int at = 0;

	into[at++] = (float)std::abs(my_x - their_x) / 256.0f;
	for (int who = 0; who < 2; who++)
	{
		const uint32_t whose = who ? theirs : mine;
		const int which = who ? 1 - side : side;
		const uint16_t object = projectile_of(which);
		const float shot_gap = object ? (float)(signed16(0xFF0000u | (uint32_t)(object + OBJECT_X)) - my_x) * facing
			: 512.0f;

		into[at++] = (float)(signed16(whose + PLAYER_X) - my_x) * facing / 256.0f;
		into[at++] = (float)signed16(whose + PLAYER_Y) / 128.0f;
		into[at++] = (float)ram8(whose + PLAYER_STATE) / 32.0f;
		into[at++] = (float)signed16(whose + PLAYER_LIFE) / (float)LIFE_FULL;
		into[at++] = (float)ram8(whose + PLAYER_SPECIAL_METER) / 48.0f;
		into[at++] = (float)ram8(whose + PLAYER_REACTION) / 64.0f;
		into[at++] = (float)ram8(whose + PLAYER_HITFREEZE) / 16.0f;
		into[at++] = attack_out(which) ? 1.0f : 0.0f;
		into[at++] = object ? 1.0f : 0.0f;
		into[at++] = shot_gap / 256.0f;
		into[at++] = (ram8(whose + PLAYER_FACING) != 0u) != mirrored ? 1.0f : 0.0f;
		into[at++] = (float)ram8(whose + PLAYER_STATE_PHASE) / 8.0f;
	}
	into[at++] = (float)ram8(mine + PLAYER_CHARACTER) / 16.0f;
	into[at++] = (float)ram8(theirs + PLAYER_CHARACTER) / 16.0f;
	into[at++] = (float)(mirrored ? SCREEN_MIRROR - signed16(RAM_SCREEN_X) : signed16(RAM_SCREEN_X)) / 512.0f;
	for (int who = 0; who < 2; who++)
	{
		const int which = who ? 1 - side : side;
		const uint32_t whose = RAM_PLAYER(which);
		const uint8_t state = ram8(whose + PLAYER_STATE);
		const bool move = state == 0x0Au || state == 0x0Cu || (state == 0x04u && tracks[which].box_seen);
		const int x = signed16(whose + PLAYER_X), other_x = signed16(RAM_PLAYER(1 - which) + PLAYER_X);
		const int wall = x <= other_x ? x - STAGE_LEFT : STAGE_RIGHT - x;

		into[at++] = move ? 1.0f : 0.0f;
		into[at++] = move && tracks[which].box_seen && !attack_out(which) ? 1.0f : 0.0f;
		into[at++] = tracks[which].left_floor ? 1.0f : 0.0f;
		into[at++] = ram8(whose + PLAYER_DIZZY_BYTE) != 0u ? 1.0f : 0.0f;
		into[at++] = (float)SDL_max(0, wall) / 256.0f;
	}
	const uint8_t clock = ram8(RAM_ROUND_TIMER);
	into[at++] = (float)((clock >> 4) * 10 + (clock & 0x0F)) / 99.0f;
}

/* Both sides' tracks moved on by the frame now: env.cpp's track_frame */
void track_frame()
{
	for (int side = 0; side < 2; side++)
	{
		side_track &track = tracks[side];
		const uint32_t base = RAM_PLAYER(side);
		const uint8_t state = ram8(base + PLAYER_STATE), reaction = ram8(base + PLAYER_REACTION);
		const bool move = state == 0x0Au || state == 0x0Cu, air = state == 0x04u;
		const bool stunned = (state == 0x0Eu && reaction != 6u && reaction != 8u) || state == 0x14u;

		if ((move && state != track.state_was) || (!move && !air))
			track.box_seen = false;
		if (move || air)
			track.box_seen = track.box_seen || attack_out(side);
		track.left_floor = stunned && (track.left_floor || signed16(base + PLAYER_Y) > 44);
		track.state_was = state;
	}
}

void remember(int player)
{
	track_frame();
	features_of(player, frames[frames_at]);
	frames_at = (frames_at + 1) % HISTORY;
}

/* The frames oldest first, the newest DELAY of them held back to the one before them (the learner's delayed) */
void view(float *into)
{
	for (int frame = 0; frame < HISTORY; frame++)
	{
		const int shown = frame >= HISTORY - DELAY ? HISTORY - DELAY - 1 : frame;

		std::memcpy(into + frame * FEATURES, frames[(frames_at + shown) % HISTORY], FEATURES * sizeof(float));
	}
}

/* A round is being fought and both sides can act: env.cpp's in_a_fight, but for a round_decided left over from the
   last match (the environment never rematches, so never meets one) and the last pixel of life. Once a frame. */
bool in_a_fight()
{
	const bool running = ram16(RAM_CURR_GAMESTATE) == MATCH_RUNNING;
	const bool decided = ram8(RAM_ROUND_DECIDED) != 0;

	if (running && !was_running)
		decided_stale = decided;
	else if (!decided)
		decided_stale = false;
	was_running = running;
	/* (a life of nothing is not a knockout: the player still stands, on the last pixel of the bar, and fights on.
	   Only below nothing is the round lost, as shadow.cpp has it) */
	return running && ram8(RAM_PLAYERS_IN_PLAY) != 0u && (!decided || decided_stale)
		&& signed16(field(0, PLAYER_LIFE)) >= 0 && signed16(field(1, PLAYER_LIFE)) >= 0;
}

/* --raw's view (env.cpp's raw_view_of): the picture, the twitch, its own controls, oldest first in each */
void raw_view(float *into)
{
	const auto back = [](int frames) { return ((ring_at - 1 - frames) % RING + RING) % RING; };
	int at = 0;

	for (int frame = PICTURE_FRAMES - 1; frame >= 0; frame--)
	{
		std::memcpy(into + at, ring[back(net.decide + 2 * frame)], FEATURES * sizeof(float));
		if (net.own_now)
			for (const int field : OWN_NOW_FIELDS)
				into[at + field] = ring[back(2 * frame)][field];
		at += FEATURES;
	}
	for (int frame = TWITCH_FRAMES - 1; frame >= 0; frame--)
		for (int index = 0; index < TWITCH_COUNT; index++)
			into[at++] = ring[back(net.twitch + 2 * frame)][TWITCH_FIELDS[index]];
	for (int frame = 0; frame < OWN_FRAMES; frame++)
	{
		std::memcpy(into + at, own_pressed[(own_at + frame) % OWN_FRAMES], OWN_FIELDS * sizeof(float));
		at += OWN_FIELDS;
	}
	if (net.record)
		record.fields(into + at);
}

/* A side's facts for the set record (env.cpp's facts_of) */
set_facts facts_of(int player)
{
	set_facts f;
	f.x = signed16(field(player, PLAYER_X));
	f.y = signed16(field(player, PLAYER_Y));
	f.life = signed16(field(player, PLAYER_LIFE));
	f.state = ram8(field(player, PLAYER_STATE));
	f.reaction = ram8(field(player, PLAYER_REACTION));
	f.attack_out = attack_out(player);
	f.projectile = projectile_of(player) != 0;
	return f;
}

/* A frame's controls kept, as if facing right (env.cpp's own_frame) */
void own_frame(uint16_t pad)
{
	static const uint16_t buttons[6] = { LP, MP, HP, LK, MK, HK };
	float *into = own_pressed[own_at];

	into[0] = pad & TOWARD ? 1.0f : pad & AWAY ? -1.0f : 0.0f;
	into[1] = pad & UP ? 1.0f : pad & DOWN ? -1.0f : 0.0f;
	for (int index = 0; index < 6; index++)
		into[2 + index] = pad & buttons[index] ? 1.0f : 0.0f;
	own_at = (own_at + 1) % OWN_FRAMES;
}

/* A raw action's two frames of controls, as if facing right (env.cpp's raw_pads) */
void raw_pads(int action, uint16_t *first, uint16_t *second)
{
	static const uint16_t sticks[RAW_STICKS] = { (uint16_t)(DOWN | AWAY), DOWN, (uint16_t)(DOWN | TOWARD), AWAY, NONE,
		TOWARD, (uint16_t)(UP | AWAY), UP, (uint16_t)(UP | TOWARD) };
	static const uint16_t buttons[RAW_BUTTONS] = { NONE, LP, MP, HP, LK, MK, HK };
	const int stick = (action / RAW_BUTTONS) % RAW_STICKS, button = action % RAW_BUTTONS;

	*first = (uint16_t)(sticks[stick] | buttons[button]);
	*second = sticks[stick];
}

/* A buffered cancel chosen where its side cannot act (not standing, walking or crouching: in a move, a stun, the
   air): the plain normal it begins with, as the raw action of one decision, so that the side is not held for the
   cancel's whole motion when what it gets is its normal or nothing (the user's rule, 31 December: a cancel is
   decided before the poke, when the side is free to poke). -1 for anything that is not a cancel, or a side free */
int cancel_as_normal(const char *name, uint8_t state)
{
	if (std::strncmp(name, "cancel_", 7) || state == 0x00 || state == 0x02 || state == 0x06)
		return -1;
	static const char *const buttons[] = { "LP", "MP", "HP", "LK", "MK", "HK" };
	const bool crouching = name[7] == 'c';
	for (int index = 0; index < 6; index++)
		if (!std::strncmp(name + 9, buttons[index], 2))
			return (crouching ? 1 : 4) * RAW_BUTTONS + index + 1;    /* (the stick's 2 or 5, less one, then the button) */
	return -1;
}

/* The action chosen from what it sees: drawn by the network's own odds, as it was measured playing */
float last_seen[FIELDS_MOST];           /* what the last decision was made on (neural_view: the checks') */
bool decided;                           /* the frame just given made a decision (neural_decided: the checks') */

/* A layer: out = weights * in + bias, rows of 'ins' */
void layer(const std::vector<float> &weights, const std::vector<float> &bias, const float *in, int ins, int outs,
	float *out, bool relu)
{
	for (int row = 0; row < outs; row++)
	{
		const float *w = &weights[(size_t)row * (size_t)ins];
		float sum = bias[(size_t)row];
		for (int col = 0; col < ins; col++)
			sum += w[col] * in[col];
		out[row] = relu && sum < 0.0f ? 0.0f : sum;
	}
}

/* The memory moved on by what is seen now (PyTorch's GRUCell): a branch's (and a film policy's) fed what is seen, a
   core's fed the first layer of it */
void memory_step(const float *seen)
{
	const int units = net.memory;
	std::vector<float> first;
	const float *in = seen;
	int ins = net.fields;
	if (net.kind == KIND_CORE)
	{
		first.resize((size_t)net.width);
		layer(net.w1, net.b1, seen, net.fields, net.width, first.data(), true);
		in = first.data();
		ins = net.width;
	}
	std::vector<float> gates_in(3 * (size_t)units), gates_held(3 * (size_t)units), after((size_t)units);
	layer(net.gru_wih, net.gru_bih, in, ins, 3 * units, gates_in.data(), false);
	layer(net.gru_whh, net.gru_bhh, held.data(), units, 3 * units, gates_held.data(), false);
	for (int unit = 0; unit < units; unit++)
	{
		const float reset = 1.0f / (1.0f + std::exp(-(gates_in[(size_t)unit] + gates_held[(size_t)unit])));
		const float update = 1.0f / (1.0f + std::exp(-(gates_in[(size_t)(units + unit)] + gates_held[(size_t)(units + unit)])));
		const float fresh = std::tanh(gates_in[(size_t)(2 * units + unit)] + reset * gates_held[(size_t)(2 * units + unit)]);
		after[(size_t)unit] = (1.0f - update) * fresh + update * held[(size_t)unit];
	}
	held = after;
}

int decide()
{
	float *seen = last_seen, scores[96];

	if (net.raw)
		raw_view(seen);
	else
		view(seen);
	if (net.memory)
		memory_step(seen);
	const int count = neural_scores(seen, scores);
	if (net.memory)
	{
		if (FILE *trace = trace_steps())
		{
			trace_view("decide", seen);
			fprintf(trace, " |");
			for (int index = 0; index < count; index++)
				fprintf(trace, " %.9g", scores[index]);
			fprintf(trace, "\n");
		}
	}
	float most = scores[0];
	for (int index = 1; index < count; index++)
		most = SDL_max(most, scores[index]);
	double total = 0.0;
	for (int index = 0; index < count; index++)
		total += std::exp((double)(scores[index] - most));
	/* (the draw from the generator's own words, not std::uniform_real_distribution, whose way of making a double is
	    each library's own: the browser's and the window's must draw alike for a series to be checked by playing
	    it again, tools/replay_check.cpp) */
	double drawn = ((double)chance() + 0.5) / 4294967296.0 * total;
	for (int index = 0; index < count; index++)
	{
		drawn -= std::exp((double)(scores[index] - most));
		if (drawn <= 0.0)
			return index;
	}
	return count - 1;
}

bool read_all(FILE *file, void *into, size_t bytes)
{
	return fread(into, 1, bytes, file) == bytes;
}

FILE *open_file(const std::filesystem::path &path)
{
#ifdef _WIN32
	return _wfopen(path.c_str(), L"rb");
#else
	return fopen(path.c_str(), "rb");
#endif
}

} // namespace

std::string chosen_name;    /* (empty until chosen: neural_choose(NULL)'s default then) */

/* The folder the networks are in, with its last separator ("" where it cannot be had) */
static std::string neural_folder(void)
{
	static std::string kept;

	if (kept.empty())
	{
		char *base = SDL_GetPrefPath("ssf2t-decomp", "ssf2t");

		if (!base)
			return "";
		kept = std::string(base) + "neural/";
		SDL_free(base);
	}
	return kept;
}

const char *neural_path(void)
{
	static std::string kept;
	const std::string folder = neural_folder();

	if (chosen_name.empty())
		neural_choose(nullptr);
	kept = folder.empty() ? std::string() : folder + chosen_name + ".nrl";
	return kept.c_str();
}

int neural_networks(char names[][64], int most)
{
	std::vector<std::string> found;
	std::error_code error;
	const std::string folder = neural_folder();

	if (folder.empty())
		return 0;
	for (const auto &entry : std::filesystem::directory_iterator(std::filesystem::path(std::u8string(folder.begin(),
		folder.end())), error))
	{
		const std::u8string name = entry.path().filename().u8string();
		const std::string text(name.begin(), name.end());

		if (text.size() > 4 && !text.compare(text.size() - 4, 4, ".nrl") && text.size() - 4 < 64)
			found.push_back(text.substr(0, text.size() - 4));
	}
	/* (newest first: a name of the models' own kind, yyMMdd.own-opponent[.kind].vN, by its day and then its number,
	    so that v11 comes before v9; any other name after them, in its letters' order) */
	const auto dated = [](const std::string &name, long *day, long *number) {
		const size_t version = name.rfind(".v");
		if (name.size() < 7 || name[6] != '.' || version == std::string::npos || version + 2 >= name.size()
			|| !std::all_of(name.begin(), name.begin() + 6, [](char c) { return c >= '0' && c <= '9'; })
			|| !std::all_of(name.begin() + (long)version + 2, name.end(), [](char c) { return c >= '0' && c <= '9'; }))
			return false;
		*day = std::strtol(name.substr(0, 6).c_str(), nullptr, 10);
		*number = std::strtol(name.c_str() + version + 2, nullptr, 10);
		return true;
	};
	std::sort(found.begin(), found.end(), [&](const std::string &a, const std::string &b) {
		long a_day = 0, a_number = 0, b_day = 0, b_number = 0;
		const bool a_dated = dated(a, &a_day, &a_number), b_dated = dated(b, &b_day, &b_number);
		if (a_dated != b_dated)
			return a_dated;
		if (!a_dated)
			return a < b;
		return a_day != b_day ? a_day > b_day : a_number != b_number ? a_number > b_number : a < b;
	});
	found.push_back(BOT_CORNER_LOCK);
	int count = 0;
	for (const std::string &name : found)
		if (count < most)
			snprintf(names[count++], 64, "%s", name.c_str());
	return count;
}

void neural_choose(const char *name)
{
	chosen_name = name && *name ? name : "ryu_vs_ryu";
	if (!name || !*name)
	{
		/* (no choice made: ryu_vs_ryu where it is there, else the first there is, so that a default left in an
		    archive is not chosen) */
		char names[32][64];
		const int count = neural_networks(names, 32);
		bool there = false;
		for (int index = 0; index < count; index++)
			there = there || chosen_name == names[index];
		if (!there && count > 0)
			chosen_name = names[0];
	}
}

const char *neural_chosen(void)
{
	if (chosen_name.empty())
		neural_choose(nullptr);
	return chosen_name.c_str();
}

bool neural_load(const char *path, char *problem, int size)
{
	/* (asked for the choice, which makes the default one if none is made yet: it may be the bot, which has no file) */
	if (!path && !strcmp(neural_chosen(), BOT_CORNER_LOCK))
	{
		net = network{};
		net.lock_bot = true;
		lock_bot.reset();
		loaded = true;
		fighting = false;
		return true;
	}
	const std::string text = path ? path : neural_path();
	FILE *file = text.empty() ? nullptr : open_file(std::filesystem::path(std::u8string(text.begin(), text.end())));
	network read;
	char magic[8];
	uint32_t head[7], more[3] = { 0, 10, 16 };

	loaded = false;
	if (!file)
	{
		snprintf(problem, (size_t)size, "%s is not there", text.c_str());
		return false;
	}
	const auto fail = [&](const char *why) {
		fclose(file);
		snprintf(problem, (size_t)size, "%s: %s", text.c_str(), why);
		return false;
	};
	if (!read_all(file, magic, 8) || memcmp(magic, "SSF2TNRL", 8) || !read_all(file, head, sizeof(head)))
		return fail("not a network");
	if (head[0] < 1 || head[0] > FILE_VERSION)
		return fail("a version of the file this build does not read");
	if (head[0] >= 2 && !read_all(file, more, sizeof(more)))
		return fail("cut short");
	uint32_t memory = 0, carried = 0;
	if (head[0] >= 4 && (!read_all(file, &memory, sizeof(memory)) || memory > 4096))
		return fail("cut short");
	if (head[0] >= 5 && !read_all(file, &carried, sizeof(carried)))
		return fail("cut short");
	uint32_t kind = KIND_BRANCH;
	if (head[0] >= 6 && (!read_all(file, &kind, sizeof(kind)) || kind > KIND_CORE || (kind != KIND_BRANCH && !memory)))
		return fail("a kind of network this build does not play");
	read.kind = kind;
	read.memory = (int)memory;
	read.across_rounds = (carried & 1u) != 0;
	read.record = (carried & 2u) != 0;
	read.record_revision = (carried & 4u) != 0 ? 2 : 1;
	read.mirror_two = (carried & 8u) != 0;
	read.fields = (int)head[1];
	read.width = (int)head[2];
	read.actions = (int)head[3];
	read.raw = (more[0] & 3u) != 0;
	read.hybrid = (more[0] & 3u) == 2;
	read.own_now = head[0] >= 3 && (more[0] & 4u) != 0;
	read.twitch = (int)more[1];
	read.decide = (int)more[2];
	if (read.raw)
	{
		if (read.fields != RAW_FIELDS + (read.record ? SET_RECORD_FIELDS : 0) || (int)head[5] != FEATURES || read.twitch < 0 || read.decide < 0
			|| read.decide + 2 * (PICTURE_FRAMES - 1) >= RING || read.twitch + 2 * (TWITCH_FRAMES - 1) >= RING)
			return fail("it sees the game otherwise than this build shows it");
		if ((read.actions != RAW_ACTIONS + (read.hybrid ? HYBRID_COUNT : 0)
				&& !(read.hybrid && read.actions == RAW_ACTIONS + HYBRID_LEGACY))
			|| read.width <= 0 || read.width > 4096)
			return fail("its actions are not this build's");
	}
	else
	{
		if (read.fields != FIELDS || (int)head[4] != HISTORY || (int)head[5] != FEATURES || (int)head[6] != DELAY)
			return fail("it sees the game otherwise than this build shows it");
		if (read.actions != ACTION_COUNT || read.width <= 0 || read.width > 4096)
			return fail("its actions are not this build's");
	}
	/* (its actions by name, in order: a network knows an action by its place, so one taught on another list
	   would play every move as some other move) */
	for (int index = 0; index < read.actions; index++)
	{
		uint8_t length = 0;
		char name[256];

		if (!read_all(file, &length, 1) || !read_all(file, name, length))
			return fail("cut short");
		name[length] = 0;
		static const char *const button_names[RAW_BUTTONS] = { "n", "LP", "MP", "HP", "LK", "MK", "HK" };
		char wanted[64];
		if (read.raw && index >= RAW_ACTIONS)
			snprintf(wanted, sizeof(wanted), "%s", HYBRID_SPECIALS[index - RAW_ACTIONS]);
		else if (read.raw)
			snprintf(wanted, sizeof(wanted), "raw_%c_%s", "123456789"[index / RAW_BUTTONS],
				button_names[index % RAW_BUTTONS]);
		else
			snprintf(wanted, sizeof(wanted), "%s", ACTIONS[index].name);
		if (strcmp(name, wanted))
			return fail("its actions are not this build's");
	}
	const auto floats = [&](std::vector<float> &into, size_t count) {
		into.resize(count);
		return read_all(file, into.data(), count * sizeof(float));
	};
	const size_t width = (size_t)read.width;
	const size_t second_in = read.kind == KIND_CORE ? (size_t)read.memory : width;
	if (!floats(read.w1, width * (size_t)read.fields) || !floats(read.b1, width) || !floats(read.w2, width * second_in)
		|| !floats(read.b2, width) || !floats(read.w3, (size_t)read.actions * width) || !floats(read.b3, (size_t)read.actions))
		return fail("cut short");
	if (read.memory)
	{
		const size_t units = (size_t)read.memory;
		const size_t gru_in = read.kind == KIND_CORE ? width : (size_t)read.fields;
		if (!floats(read.gru_wih, 3 * units * gru_in) || !floats(read.gru_whh, 3 * units * units)
			|| !floats(read.gru_bih, 3 * units) || !floats(read.gru_bhh, 3 * units))
			return fail("cut short");
		if (read.kind != KIND_CORE
			&& (!floats(read.memory_w, (size_t)read.actions * units) || !floats(read.memory_b, (size_t)read.actions)))
			return fail("cut short");
		if (read.kind == KIND_FILM
			&& (!floats(read.film1_w, 2 * width * units) || !floats(read.film1_b, 2 * width)
				|| !floats(read.film2_w, 2 * width * units) || !floats(read.film2_b, 2 * width)))
			return fail("cut short");
	}
	fclose(file);
	held.assign((size_t)read.memory, 0.0f);
	net = std::move(read);
	record.revision = net.record_revision;
	loaded = true;
	fighting = false;
	set_begun = true;
	return true;
}

bool neural_loaded(void)
{
	return loaded;
}

int neural_scores(const float *seen, float *out)
{
	if (!loaded)
		return 0;
	const int width = net.width, units = net.memory;
	std::vector<float> one((size_t)width), two((size_t)width);

	if (net.kind == KIND_CORE)
	{
		/* (the second layer and the heads read only the memory, moved on by memory_step) */
		layer(net.w2, net.b2, held.data(), units, width, two.data(), true);
		layer(net.w3, net.b3, two.data(), width, net.actions, out, false);
		return net.actions;
	}
	layer(net.w1, net.b1, seen, net.fields, width, one.data(), true);
	std::vector<float> film((size_t)(2 * width));
	if (net.kind == KIND_FILM)
	{
		layer(net.film1_w, net.film1_b, held.data(), units, 2 * width, film.data(), false);
		for (int row = 0; row < width; row++)
			one[(size_t)row] = one[(size_t)row] * (1.0f + film[(size_t)row]) + film[(size_t)(width + row)];
	}
	layer(net.w2, net.b2, one.data(), width, width, two.data(), true);
	if (net.kind == KIND_FILM)
	{
		layer(net.film2_w, net.film2_b, held.data(), units, 2 * width, film.data(), false);
		for (int row = 0; row < width; row++)
			two[(size_t)row] = two[(size_t)row] * (1.0f + film[(size_t)row]) + film[(size_t)(width + row)];
	}
	layer(net.w3, net.b3, two.data(), width, net.actions, out, false);
	if (units)
	{
		/* (the branch's own push to each score, from the memory as memory_step left it) */
		std::vector<float> adds((size_t)net.actions);
		layer(net.memory_w, net.memory_b, held.data(), units, net.actions, adds.data(), false);
		for (int row = 0; row < net.actions; row++)
			out[row] += adds[(size_t)row];
	}
	return net.actions;
}

void neural_record_frame(uint16_t pad1, uint16_t pad2)
{
	if (!loaded || !fighting)
	{
		record_fighting = false;
		return;
	}
	if (!recording)
	{
		const std::string file = neural_path();
		const std::filesystem::path base = std::filesystem::path(std::u8string(file.begin(), file.end())).parent_path()
			/ "recordings";
		char name[64];
		const time_t now = time(nullptr);
		std::error_code error;

		std::filesystem::create_directories(base, error);
		strftime(name, sizeof(name), "%Y%m%d-%H%M%S.nrc", localtime(&now));
#ifdef _WIN32
		recording = _wfopen((base / name).c_str(), L"wb");
#else
		recording = fopen((base / name).c_str(), "wb");
#endif
		if (!recording)
		{
			fprintf(stderr, "neural: %s cannot be written: this battle is not recorded\n", (base / name).string().c_str());
			return;
		}
		const uint32_t head[5] = { 1, FEATURES, HISTORY, DELAY, DECISION_FRAMES };
		const int64_t when = (int64_t)now;
		fwrite("SSF2TNRC", 1, 8, recording);
		fwrite(head, sizeof(head), 1, recording);
		fwrite(&when, sizeof(when), 1, recording);
		record_round = 0;
		record_written = 0;
		fprintf(stderr, "neural: the battle recorded to %s\n", (base / name).string().c_str());
	}
	if (!record_fighting)
	{
		record_round++;
		record_frame_of_round = 0;
	}
	record_fighting = true;
	float shown[2][FEATURES];
	features_of(0, shown[0]);
	features_of(1, shown[1]);
	const uint32_t frame = (uint32_t)record_frame_of_round++;
	const uint16_t round = (uint16_t)record_round;
	const int x0 = signed16(field(0, PLAYER_X)), x1 = signed16(field(1, PLAYER_X));
	const uint8_t flags[2] = { (uint8_t)((x0 <= x1 ? 1 : 0) | (x1 <= x0 ? 2 : 0)), 0 };
	fwrite(&frame, 4, 1, recording);
	fwrite(&round, 2, 1, recording);
	fwrite(flags, 1, 2, recording);
	fwrite(&pad1, 2, 1, recording);
	fwrite(&pad2, 2, 1, recording);
	fwrite(shown, sizeof(shown), 1, recording);
	if (++record_written % 600 == 0)
		fflush(recording);
}

void neural_record_close(void)
{
	if (recording)
	{
		fclose(recording);
		recording = nullptr;
		fprintf(stderr, "neural: the battle's recording closed (%d frames, %d rounds)\n", record_written, record_round);
	}
	record_fighting = false;
}

bool neural_decided(void)
{
	return decided;
}

void neural_facts(int player, set_facts *out)
{
	*out = facts_of(player);
}

int neural_view(int player, float *out)
{
	/* (--raw: the view the last decision was made on, as asked after the frame the frame's own controls are in
	    it now, as they were not when it chose) */
	(void)player;
	if (!net.raw)
	{
		view(out);    /* (the macro view holds no controls of its own: the frame's view is the decision's) */
		return FIELDS;
	}
	std::memcpy(out, last_seen, (size_t)net.fields * sizeof(float));
	return net.fields;
}

void neural_frame(int player)
{
	if (!loaded)
		return;
	const uint16_t pad = neural_controls(player);
	if (fighting)
		pad_write(player, pad);
}

void neural_seed(uint32_t seed)
{
	chance.seed(seed);
	fighting = false;    /* (and no round under way: the next begins as a round does) */
	set_begun = true;    /* (and a set: nothing remembered of the last one's opponent) */
}

uint16_t neural_controls(int player)
{
	if (!loaded)
		return 0;
	if (!in_a_fight())
	{
		/* (a round over: the record told who won it, by the lives left, as env.cpp's winner_now) */
		if (fighting)
			record.end_round(signed16(field(player, PLAYER_LIFE)) > signed16(field(1 - player, PLAYER_LIFE)));
		fighting = false;
		/* (the select screen: up to Ryu, whose place is the top of the first column, then a punch for him) */
		if (ram8(RAM_SELECT_STATE) == 2 && !ram8(field(player, PLAYER_SELECT_CHOSEN)))
		{
			const bool tap = ++select_frames % 16 < 4;
			return tap ? (ram8(field(player, PLAYER_CHARACTER)) == 0 ? (uint16_t)PAD_LP : (uint16_t)PAD_UP) : 0;
		}
		select_frames = 0;
		return 0;
	}
	/* (a round just begun has no past to show: the frame now is all of it, as env.cpp's fill_history has it) */
	if (!fighting)
	{
		for (side_track &track : tracks)
			track = side_track{};
		for (int frame = 0; frame < HISTORY; frame++)
			remember(player);
		/* (and --raw's, as env.cpp's raw_fill: the ring all the frame now, nothing pressed) */
		for (int frame = 0; frame < RING; frame++)
		{
			features_of(player, ring[ring_at]);
			ring_at = (ring_at + 1) % RING;
		}
		std::memset(own_pressed, 0, sizeof(own_pressed));
		work_frames = work_at = 0;
		decision_frame = 0;
		fighting = true;
		/* (the branch's memory: a round begins with none, or with across_rounds only a set's first round; the
		    record likewise kept over the set) */
		if (set_begun || !net.across_rounds)
		{
			std::fill(held.begin(), held.end(), 0.0f);
			record.begin_set();
			set_begun = false;
			if (FILE *trace = trace_steps())
				fprintf(trace, "forget\n");
		}
		record.begin_round();
		if (FILE *trace = trace_steps())
			fprintf(trace, "round\n");
	}
	else
	{
		remember(player);
		features_of(player, ring[ring_at]);
		ring_at = (ring_at + 1) % RING;
		if (net.record)
			record.frame(facts_of(player), facts_of(1 - player));
	}
	if (net.lock_bot)
	{
		lock_seen seen;

		if (decision_frame++ == 0)
		{
			lock_bot.reset();
			if (getenv("SSF2T_SPEED_TRACE"))
				fprintf(stderr, "speed: turbo word %04x, frame tick rate %04x, difficulty %04x\n", ram16(0xFF83A8u),
					ram16(0xFF8CD2u), ram16(0xFF82D2u));
		}
		static speed_probe probe;
		if (getenv("SSF2T_SPEED_TRACE"))
			probe.step(ram8(RAM_ROUND_TIMER), ram8(field(player, PLAYER_STATE)), ram8(field(player, 0x88u)));
		seen.gap = std::abs(signed16(field(player, PLAYER_X)) - signed16(field(1 - player, PLAYER_X)));
		seen.state = ram8(field(player, PLAYER_STATE));
		seen.their_y = signed16(field(1 - player, PLAYER_Y));
		seen.their_state = ram8(field(1 - player, PLAYER_STATE));
		seen.shot = projectile_of(player) != 0;
		seen.their_attack = attack_out(1 - player);
		seen.special = ram8(field(player, 0x88u));    /* (Ryu's: shadow.cpp's special_field) */
		static jump_watch watch;
		watch.look(seen.their_y > 44 || seen.their_state == 0x04u, seen.gap);
		seen.jump_frames = watch.frames_in;
		seen.jump_coming_in = watch.coming_in(seen.gap);
		const uint16_t lock = lock_bot.pad(seen, std::uniform_int_distribution<uint32_t>(0, 99)(chance));
		const uint16_t pad = (uint16_t)((lock & LOCK_TOWARD ? TOWARD : 0) | (lock & LOCK_AWAY ? AWAY : 0)
			| (lock & LOCK_DOWN ? DOWN : 0) | (lock & LOCK_UP ? UP : 0) | (lock & LOCK_LP ? LP : 0)
			| (lock & LOCK_MP ? MP : 0) | (lock & LOCK_HP ? HP : 0) | (lock & LOCK_HK ? HK : 0));
		decided = true;
		const bool right = signed16(field(player, PLAYER_X)) <= signed16(field(1 - player, PLAYER_X));
		uint16_t turned = (uint16_t)(pad & ~(uint16_t)(PAD_LEFT | PAD_RIGHT));
		if (pad & TOWARD)
			turned |= right ? PAD_RIGHT : PAD_LEFT;
		if (pad & AWAY)
			turned |= right ? PAD_LEFT : PAD_RIGHT;
		return turned;
	}
	if (net.raw)
	{
		/* (raw controls: a stick and a button every RAW_DECISION frames; with the specials beside them, one of those
		    worked out over its frames, as env.cpp's --hybrid has it, and nothing chosen meanwhile) */
		decided = false;
		/* (a side still working a special is shown each step as the learner was, and its memory moves on with it,
		    though what it would choose is not taken) */
		if (net.memory && decision_frame % RAW_DECISION == 0 && work_at < work_frames)
		{
			float seen[FIELDS_MOST];
			raw_view(seen);
			memory_step(seen);
			if (FILE *trace = trace_steps())
			{
				trace_view("busy", seen);
				fprintf(trace, "\n");
			}
		}
		if (decision_frame++ % RAW_DECISION == 0 && work_at >= work_frames)
		{
			const int chosen = decide();

			decided = true;
			if (net.hybrid && chosen >= RAW_ACTIONS)
			{
				const char *const name = HYBRID_SPECIALS[chosen - RAW_ACTIONS];
				const action *taken = &ACTIONS[0];
				for (int index = 0; index < ACTION_COUNT; index++)
					if (!strcmp(ACTIONS[index].name, name))
						taken = &ACTIONS[index];
				const int normal = cancel_as_normal(name, ram8(field(player, PLAYER_STATE)));

				if (normal >= 0)
				{
					raw_pads(normal, &work_pad[0], &work_pad[1]);
					work_frames = RAW_DECISION;
				}
				else
				{
					std::memcpy(work_pad, taken->pad, sizeof(work_pad));
					work_frames = taken->frames;
				}
			}
			else
			{
				raw_pads(chosen, &work_pad[0], &work_pad[1]);
				work_frames = RAW_DECISION;
			}
			work_at = 0;
		}
		const uint16_t pad = work_at < work_frames ? work_pad[work_at++] : (uint16_t)0;
		own_frame(pad);
		const bool right = signed16(field(player, PLAYER_X)) <= signed16(field(1 - player, PLAYER_X));
		uint16_t turned = (uint16_t)(pad & ~(uint16_t)(PAD_LEFT | PAD_RIGHT));
		if (pad & TOWARD)
			turned |= right ? PAD_RIGHT : PAD_LEFT;
		if (pad & AWAY)
			turned |= right ? PAD_LEFT : PAD_RIGHT;
		return turned;
	}
	if (decision_frame++ % DECISION_FRAMES == 0 && work_at >= work_frames)
	{
		const action &taken = ACTIONS[decide()];

		std::memcpy(work_pad, taken.pad, sizeof(work_pad));
		work_frames = taken.frames;
		work_at = 0;
	}
	const uint16_t pad = work_at < work_frames ? work_pad[work_at++] : (uint16_t)0;
	const bool right = signed16(field(player, PLAYER_X)) <= signed16(field(1 - player, PLAYER_X));
	uint16_t turned = (uint16_t)(pad & ~(uint16_t)(PAD_LEFT | PAD_RIGHT));

	if (pad & TOWARD)
		turned |= right ? PAD_RIGHT : PAD_LEFT;
	if (pad & AWAY)
		turned |= right ? PAD_LEFT : PAD_RIGHT;
	return turned;
}
