/**
 *    Name:        shadow.cpp
 *    Description: the Shadow (shadow.h)
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Everything is read between frames, from the players' records as the frame before left them, and what the Shadow
 *    does is written into its side's controls for the next frame, as a person's would be.
 *      a situation    what a side sees as it acts, all of it from its own side: the distance to the opponent
 *                     (forward positive), both heights, what each is doing (free standing, crouching, guarding, in
 *                     the air, in a move without or with its attack out, reeling from a hit or a guarded hit, held),
 *                     the opponent's projectile's distance, its own projectile, the room behind it to the screen's
 *                     edge, the lives' difference, a full super meter. The opponent's part is as it was
 *                     OPPONENT_LAG frames before, as a person sees it, react as fast as they may
 *      a chunk        what a side did from a situation: its controls frame by frame, the stick kept as if facing
 *                     right (forward, back), so it is done again from either side. A person's play is cut into
 *                     chunks where it changes course: a hold (the same controls for HOLD_FROM frames at least) ends
 *                     when they change or after HOLD_MOST frames; a burst (controls that change sooner, so that a
 *                     motion's first input stays with the rest of it) once the controls have settled for SETTLE
 *                     frames or after CHUNK_MOST; either when the side is hit. A burst with a press that follows a
 *                     hold with the stick pushed starts with up to LEAD_MOST of the hold's frames (a crouch's down,
 *                     which a fireball's motion starts from). Standing still is not learnt once nothing has
 *                     been pressed for AWAY_FRAMES (nobody at the controls)
 *      a special      as a person starts a special or a super (the state byte 0x0C; which one, the character's
 *                     special_id, moves.h's id), the controls that made it are kept too as one action: a charge
 *                     move's charge and what followed (its release, its button), filed under the situation as the
 *                     charge was let go; a mashed or a held move's last MASH_FRAMES or HOLD_FRAMES; a motion's last
 *                     frames (four a direction and six, from the first that presses anything), filed under the
 *                     situation as they began. Played back
 *                     whole, they are the person's own way of doing it; a charge the Shadow holds already (its own
 *                     last frames) is not held again, and a super is chosen only with a full meter
 *      its worth      the damage dealt less the damage taken in the OUTCOME_FRAMES from the chunk's start, as -1 to
 *                     1; the Shadow's own use of a chunk moves its worth a fifth of the way towards how it went
 *      the choice     the NEAREST chunks to the situation now (a distance over the situation's parts, weighted),
 *                     ranked by their distance less their worth; the first, but one time in five another of them
 *                     (as Killer Instinct's shadows do: not always the best, so as not to be read). A hold is chosen
 *                     again as the opponent's doing changes, a burst only when the side is hit. With no chunks for
 *                     its character, the Shadow guards against what comes and otherwise stands
 *      the models     a file for each character against each opponent; the chunks against other opponents are
 *                     looked at too while there are fewer than ENOUGH against this one, a little further away. A
 *                     model keeps its newest MODEL_MOST chunks. Written as each round ends
 *    In VS Mode with the Shadow on player 2, player 1 chooses both characters (as in Training Mode: once player 1
 *    has chosen, its controls work player 2's cursor); with both, each side chooses for itself, a character it has
 *    learnt with at random (any, while it knows none): its cursor stepped right (and down) until the character under
 *    it is the one, then Light Punch.
 */
#include "shadow.h"

#include "board_io.h"
#include "moves.h"
#include "settings.h"

#include "game/data.h"

#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <random>
#include <string>
#include <vector>

#define MATCH_RUNNING     0x0A        /* curr_gamestate while a round is fought */
#define SELECT_CHOOSING   2
#define PLAYER_CHARACTER  0x391u      /* u8: the character (moves.h), under the cursor while it is chosen */
#define PLAYER_CHAR_OLD   0x3B6u      /* u8: its old version */
#define PLAYER_CHAR_AKUMA 0x3BDu      /* u8: Akuma */
#define PLAYER_PROJECTILE 0x1D4u      /* u16: the player's projectile object, 0 none */
#define PLAYER_PROJECTILE_2 0x2AEu    /* u16: its second */
#define PLAYER_FACING_LATCH 0x1BEu    /* u8: the facing the player turns to, 0 left */
#define OBJECT_X          0x006u
#define SCREEN_WIDTH      0x180
#define FULL_METER        0x30

#define CHUNK_MOST     30      /* frames */
#define HOLD_MOST      12
#define HOLD_FROM      4       /* a chunk's controls unchanged this long: a hold (changed sooner: a burst) */
#define SETTLE         6
#define LEAD_MOST      3       /* a burst with a press after a hold with the stick pushed: that many of its frames first */
#define RECENT         120     /* frames of a side's controls (and situations) kept: a special's are taken from them */
#define CHARGE_LEAST   20      /* a charge move's charge this long at least, or its frames are taken as a motion's */
#define RELEASE_MOST   20      /* a charge move's frames after the charge (its motion and button), at the most */
#define MASH_FRAMES    30      /* a mashed move's frames (Hundred Hand Slap's) */
#define HOLD_FRAMES    90      /* a held one's (Balrog's Turn Punch) */
#define STATE_SPECIAL_MOVE 0x0C
#define OUTCOME_FRAMES 90
#define OPPONENT_LAG   8
#define NEAREST        8
#define ENOUGH         300
#define MODEL_MOST     100000
#define OTHER_OPPONENT 2.0f    /* the distance added to a chunk against another opponent */
#define WORTH_WEIGHT   2.0f
#define REVISE         0.2f
#define NONE_NEAR      1000    /* no projectile */
#define CHOOSE_PERIOD  8       /* the Shadow's cursor: a press every this many frames */
#define AWAY_FRAMES    180     /* a side let alone this long: nobody there, its standing still not learnt */

enum
{
	STATE_STAND = 0x00, STATE_CROUCH = 0x02, STATE_JUMP = 0x04, STATE_LAND = 0x06, STATE_BLOCK = 0x08,
	STATE_NORMAL = 0x0A, STATE_SPECIAL = 0x0C, STATE_HIT = 0x0E, STATE_THROWN = 0x14
};
/* what a side is doing, as a situation has it */
enum
{
	DOING_STAND, DOING_CROUCH, DOING_GUARD, DOING_AIR, DOING_MOVE, DOING_ATTACK, DOING_GUARD_STUN, DOING_HIT_STUN,
	DOING_HELD, DOING_OTHER
};

namespace
{

struct situation
{
	int16_t gap;            /* to the opponent, forward positive */
	int16_t height, opponent_height;
	int16_t doing, opponent_doing;
	int16_t shot;           /* the opponent's projectile, forward positive; NONE_NEAR none */
	int16_t own_shot;       /* 1: its own projectile is out */
	int16_t room;           /* behind it, to the screen's edge */
	int16_t lead;           /* its life less the opponent's */
	int16_t meter;          /* 1: full */
};
#define SITUATION_FIELDS 10

struct chunk
{
	situation at;
	float worth;
	uint16_t uses;
	std::vector<uint16_t> pads;    /* forward = PAD_RIGHT, back = PAD_LEFT */
	uint8_t action = 0;            /* a special's: its id (moves.h) + 1; 0 a chunk of play */
	uint8_t charge = 0;            /* its first frames that only charge (a charge move's) */
	uint8_t super = 0;             /* 1: a super (a full meter wanted) */
};

struct model
{
	std::vector<chunk> chunks;
	bool loaded, changed;
};

/* what a side's watching is waiting on: a chunk's outcome (a person's, added once known; the Shadow's, its worth
   moved) */
struct pending
{
	std::string key;
	chunk made;            /* (a person's) */
	int index;             /* (the Shadow's: in the model) */
	int frames;
	int dealt, taken;      /* the counters as it started */
};

struct side
{
	/* watching a person */
	bool cutting;
	chunk cut;
	bool uniform;
	int settle;
	int cut_dealt, cut_taken;    /* the counters as the chunk began */
	uint16_t lead_pad;           /* the hold before the chunk being cut: its controls, and how long (0 none) */
	int lead_frames;
	int idle;                    /* frames with nothing pressed */
	uint8_t was_state;           /* the state byte the frame before (a special's start seen) */
	/* the Shadow playing */
	bool playing;
	std::string playing_key;
	int playing_index, played;
	int16_t played_from_doing, played_opponent_doing;
	/* both */
	std::vector<pending> waiting;
	int dealt, taken;
	int last_life;
	situation history[OPPONENT_LAG + 1];    /* what this side was, frame by frame (the opponent's lagged view) */
	int history_at;
	uint16_t recent[RECENT];     /* its controls (forward, back) frame by frame, the newest at recent_at - 1 */
	situation seen[RECENT];      /* and its situation as each was decided on */
	int recent_at, recent_count;
	/* choosing its character */
	int target = -1, steps, choose_frames;
};

std::map<std::string, model> models;
side sides[2];
int forced = -1;
bool was_matching;
std::mt19937 random_numbers;
bool seeded;

const char *const character_names[CHARACTERS] = {
	"ryu", "honda", "blanka", "guile", "ken", "chunli", "zangief", "dhalsim", "bison", "sagat", "balrog", "vega",
	"cammy", "thawk", "feilong", "deejay"
};

uint32_t field(int player, uint32_t offset)
{
	return RAM_PLAYER(player) + offset;
}

bool matching(void)
{
	return ram16(RAM_CURR_GAMESTATE) == MATCH_RUNNING;
}

bool selecting(void)
{
	return ram8(RAM_SELECT_STATE) == SELECT_CHOOSING;
}

/* ---- the folder and the models ---- */

std::filesystem::path path_of(const std::string &text)
{
	return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

std::string folder(void)
{
	static std::string kept;

	if (kept.empty())
	{
		char *base = SDL_GetPrefPath("ssf2t-decomp", "ssf2t");

		if (!base)
			return kept;
		kept = std::string(base) + "shadow";
		SDL_free(base);
		std::error_code error;
		std::filesystem::create_directories(path_of(kept), error);
	}
	return kept;
}

/* The character's name in the models' files ("ryu", "ryu_old", "akuma"), "" out of a match */
std::string character_name(int player)
{
	const int id = ram8(field(player, PLAYER_CHARACTER));

	if (ram8(field(player, PLAYER_CHAR_AKUMA)))
		return "akuma";
	if (id >= CHARACTERS)
		return "";
	return std::string(character_names[id]) + (ram8(field(player, PLAYER_CHAR_OLD)) ? "_old" : "");
}

const char kMagic[8] = { 'S', 'S', 'F', '2', 'T', 'S', 'H', 'D' };
const uint32_t kVersion = 2;    /* (1: no specials' fields) */

model &model_of(const std::string &key)
{
	model &found = models[key];

	if (found.loaded)
		return found;
	found.loaded = true;
	FILE *file = nullptr;
#ifdef _WIN32
	file = _wfopen((path_of(folder()) / path_of(key + ".dat")).c_str(), L"rb");
#else
	file = fopen((path_of(folder()) / path_of(key + ".dat")).c_str(), "rb");
#endif
	if (!file)
		return found;
	char magic[8];
	uint32_t version = 0, count = 0;
	if (fread(magic, 1, 8, file) == 8 && !memcmp(magic, kMagic, 8) && fread(&version, 4, 1, file) == 1
		&& (version == 1 || version == kVersion) && fread(&count, 4, 1, file) == 1)
	{
		for (uint32_t index = 0; index < count && index < MODEL_MOST; index++)
		{
			chunk read;
			uint8_t length = 0;

			if (fread(&read.at, sizeof(situation), 1, file) != 1 || fread(&read.worth, 4, 1, file) != 1
				|| fread(&read.uses, 2, 1, file) != 1 || fread(&length, 1, 1, file) != 1 || length == 0)
				break;
			read.pads.resize(length);
			if (fread(read.pads.data(), 2, length, file) != length)
				break;
			if (version >= 2 && (fread(&read.action, 1, 1, file) != 1 || fread(&read.charge, 1, 1, file) != 1
				|| fread(&read.super, 1, 1, file) != 1))
				break;
			found.chunks.push_back(std::move(read));
		}
	}
	fclose(file);
	return found;
}

void save_models(void)
{
	for (auto &[key, kept] : models)
	{
		if (!kept.changed)
			continue;
		kept.changed = false;
		if (kept.chunks.size() > MODEL_MOST)
			kept.chunks.erase(kept.chunks.begin(), kept.chunks.end() - MODEL_MOST);
		const std::filesystem::path path = path_of(folder()) / path_of(key + ".dat");
		const std::filesystem::path temporary = path_of(folder()) / path_of(key + ".new");
		FILE *file = nullptr;
#ifdef _WIN32
		file = _wfopen(temporary.c_str(), L"wb");
#else
		file = fopen(temporary.c_str(), "wb");
#endif
		if (!file)
		{
			fprintf(stderr, "shadow: %s cannot be written\n", key.c_str());
			continue;
		}
		const uint32_t count = (uint32_t)kept.chunks.size();
		fwrite(kMagic, 1, 8, file);
		fwrite(&kVersion, 4, 1, file);
		fwrite(&count, 4, 1, file);
		for (const chunk &each : kept.chunks)
		{
			const uint8_t length = (uint8_t)each.pads.size();

			fwrite(&each.at, sizeof(situation), 1, file);
			fwrite(&each.worth, 4, 1, file);
			fwrite(&each.uses, 2, 1, file);
			fwrite(&length, 1, 1, file);
			fwrite(each.pads.data(), 2, length, file);
			fwrite(&each.action, 1, 1, file);
			fwrite(&each.charge, 1, 1, file);
			fwrite(&each.super, 1, 1, file);
		}
		const bool written = ferror(file) == 0;
		fclose(file);
		std::error_code error;
		if (written)
			std::filesystem::rename(temporary, path, error);
		if (!written || error)
			fprintf(stderr, "shadow: %s cannot be written\n", key.c_str());
		else
		{
			const long specials = std::count_if(kept.chunks.begin(), kept.chunks.end(), [](const chunk &each) { return each.action != 0; });
			fprintf(stderr, "shadow: %s: %u situations, %ld specials\n", key.c_str(), count, specials);
		}
	}
}

/* The models of the character against every opponent it has met, loaded */
void load_character(const std::string &character)
{
	std::error_code error;
	const std::string prefix = character + "_vs_";

	for (const auto &entry : std::filesystem::directory_iterator(path_of(folder()), error))
	{
		const std::u8string name = entry.path().filename().u8string();
		const std::string text(name.begin(), name.end());

		if (text.size() > prefix.size() + 4 && !text.compare(0, prefix.size(), prefix)
			&& !text.compare(text.size() - 4, 4, ".dat"))
			model_of(text.substr(0, text.size() - 4));
	}
}

/* ---- a situation ---- */

bool faces_right(int player)
{
	return ram8(field(player, PLAYER_FACING_LATCH)) != 0;
}

int16_t doing_of(int player)
{
	const uint8_t state = ram8(field(player, PLAYER_STATE));
	/* (the animation frame's attack id, +0x0C of the frame in the program: the attack box is out) */
	const uint32_t frame = ram32(field(player, PLAYER_ANIM_PTR)) & 0xFFFFFFu;
	const bool attack = frame && frame + 0x0C < GAME_PROGRAM_SIZE && game_program[frame + 0x0C] != 0;

	switch (state)
	{
	case STATE_STAND:
		return DOING_STAND;
	case STATE_CROUCH:
		return DOING_CROUCH;
	case STATE_BLOCK:
		return DOING_GUARD;
	case STATE_JUMP: case STATE_LAND:
		return attack ? DOING_ATTACK : DOING_AIR;
	case STATE_NORMAL: case STATE_SPECIAL:
		return attack ? DOING_ATTACK : DOING_MOVE;
	case STATE_HIT:
	{
		const uint8_t reaction = ram8(field(player, PLAYER_REACTION));
		return reaction == 6 || reaction == 8 ? DOING_GUARD_STUN : DOING_HIT_STUN;
	}
	case STATE_THROWN:
		return DOING_HELD;
	default:
		return DOING_OTHER;
	}
}

int x_of(int player)
{
	return (int16_t)ram16(field(player, PLAYER_X));
}

/* The side's own part of its situation now (what the other side sees of it, OPPONENT_LAG frames on) */
situation own_part(int player)
{
	situation now = {};
	const int forward = faces_right(player) ? 1 : -1;
	const int screen = (int16_t)ram16(RAM_SCREEN_X);

	now.height = (int16_t)ram16(field(player, PLAYER_Y));
	now.doing = doing_of(player);
	now.own_shot = (ram16(field(player, PLAYER_PROJECTILE)) || ram16(field(player, PLAYER_PROJECTILE_2))) ? 1 : 0;
	now.room = (int16_t)(forward > 0 ? x_of(player) - screen : screen + SCREEN_WIDTH - x_of(player));
	now.meter = ram8(field(player, PLAYER_SPECIAL_METER)) >= FULL_METER ? 1 : 0;
	return now;
}

situation situation_of(int player)
{
	const int other = 1 - player;
	const int forward = faces_right(player) ? 1 : -1;
	side &theirs = sides[other];
	/* (the opponent as it was OPPONENT_LAG frames ago: the oldest in its ring) */
	const situation &seen = theirs.history[(theirs.history_at + 1) % (OPPONENT_LAG + 1)];
	situation now = own_part(player);
	uint16_t object = ram16(field(other, PLAYER_PROJECTILE));

	if (!object)
		object = ram16(field(other, PLAYER_PROJECTILE_2));
	now.gap = (int16_t)((x_of(other) - x_of(player)) * forward);
	now.opponent_height = seen.height;
	now.opponent_doing = seen.doing;
	now.shot = object ? (int16_t)SDL_clamp(((int16_t)ram16(0xFF0000u | object) - x_of(player)) * forward,
		-NONE_NEAR + 1, NONE_NEAR - 1) : (int16_t)NONE_NEAR;
	now.lead = (int16_t)((int16_t)ram16(field(player, PLAYER_LIFE)) - (int16_t)ram16(field(other, PLAYER_LIFE)));
	return now;
}

float distance(const situation &a, const situation &b)
{
	float d = std::fabs((float)(a.gap - b.gap)) / 24.0f;

	d += std::fabs((float)(a.height - b.height)) / 24.0f + std::fabs((float)(a.opponent_height - b.opponent_height)) / 24.0f;
	d += a.doing != b.doing ? 4.0f : 0.0f;
	d += a.opponent_doing != b.opponent_doing ? 3.0f : 0.0f;
	if ((a.shot == NONE_NEAR) != (b.shot == NONE_NEAR))
		d += 3.0f;
	else if (a.shot != NONE_NEAR)
		d += std::fabs((float)(a.shot - b.shot)) / 32.0f;
	d += a.own_shot != b.own_shot ? 1.0f : 0.0f;
	d += std::fabs((float)(SDL_min(a.room, 200) - SDL_min(b.room, 200))) / 64.0f;
	d += std::fabs((float)(a.lead - b.lead)) / 40.0f;
	d += a.meter != b.meter ? 0.5f : 0.0f;
	return d;
}

/* The stick as if facing right, and back */
uint16_t turned(uint16_t pad, bool right)
{
	if (right)
		return pad;
	return (uint16_t)((pad & ~(PAD_LEFT | PAD_RIGHT)) | (pad & PAD_LEFT ? PAD_RIGHT : 0) | (pad & PAD_RIGHT ? PAD_LEFT : 0));
}

bool stunned(int16_t doing)
{
	return doing == DOING_HIT_STUN || doing == DOING_HELD || doing == DOING_GUARD_STUN;
}

/* ---- the outcomes ---- */

float outcome(const side &mine, const pending &from)
{
	const int net = (mine.dealt - from.dealt) - (mine.taken - from.taken);

	return SDL_clamp((float)net / 40.0f, -1.0f, 1.0f);
}

void settle_pending(side &mine, pending &done)
{
	model &kept = model_of(done.key);
	const float how = outcome(mine, done);

	if (done.index < 0)
	{
		done.made.worth = how;
		kept.chunks.push_back(std::move(done.made));
	}
	else if (done.index < (int)kept.chunks.size())
	{
		chunk &used = kept.chunks[done.index];

		used.worth += (how - used.worth) * REVISE;
		if (used.uses < 0xFFFF)
			used.uses++;
	}
	kept.changed = true;
}

void count_frame(side &mine)
{
	for (size_t index = 0; index < mine.waiting.size();)
		if (--mine.waiting[index].frames <= 0)
		{
			settle_pending(mine, mine.waiting[index]);
			mine.waiting.erase(mine.waiting.begin() + (ptrdiff_t)index);
		}
		else
			index++;
}

void settle_all(void)
{
	for (side &each : sides)
	{
		for (pending &done : each.waiting)
			settle_pending(each, done);
		each.waiting.clear();
	}
}

std::string key_of(int player)
{
	return character_name(player) + "_vs_" + character_name(1 - player);
}

/* ---- specials ---- */

/* Where each character's record keeps the special it is doing (its special_id: the move's id, moves.h), by the
   game's character id; its old version's, where it differs; Akuma's */
const uint16_t special_field[CHARACTERS] = {
	0x88, 0x80, 0x86, 0x8B, 0x88, 0x86, 0x96, 0x92, 0x98, 0x98, 0x87, 0x94, 0x90, 0x8B, 0x98, 0x90
};
const uint16_t old_special_field[CHARACTERS] = {
	0x88, 0x86, 0x86, 0x8B, 0x88, 0x86, 0x96, 0x92, 0x98, 0x98, 0x87, 0x94, 0x90, 0x90, 0x98, 0x90
};
#define AKUMA_SPECIAL_FIELD 0x88

/* The special the player is doing, as its move list has it: false out of one, or for one not in the list */
bool special_of(int player, move &found)
{
	const int id = ram8(field(player, PLAYER_CHARACTER));
	const bool old = ram8(field(player, PLAYER_CHAR_OLD)) != 0, akuma = ram8(field(player, PLAYER_CHAR_AKUMA)) != 0;
	move list[MOVES_MOST];

	if (!akuma && id >= CHARACTERS)
		return false;
	const uint8_t special = ram8(field(player, akuma ? AKUMA_SPECIAL_FIELD : old ? old_special_field[id] : special_field[id]));
	const int count = moves_list(id, old, akuma, list, MOVES_MOST);
	for (int index = 0; index < count; index++)
		if (list[index].id == special)
		{
			found = list[index];
			return true;
		}
	return false;
}

/* The stick a charge move charges (forward, back as if facing right): its command's "[4]", "[2]" or "[1]", 0 none */
uint16_t charge_stick(const move &special)
{
	if (special.motion[0] != '[')
		return 0;
	return special.motion[1] == '4' ? PAD_LEFT : special.motion[1] == '2' ? PAD_DOWN
		: special.motion[1] == '1' ? (uint16_t)(PAD_LEFT | PAD_DOWN) : 0;
}

/* The side's controls 'back' frames before the newest (0 the newest) */
uint16_t recent_pad(const side &mine, int back)
{
	return mine.recent[(mine.recent_at - 1 - back + 2 * RECENT) % RECENT];
}

void remember(side &mine, uint16_t pad, const situation &now)
{
	mine.recent[mine.recent_at] = pad;
	mine.seen[mine.recent_at] = now;
	mine.recent_at = (mine.recent_at + 1) % RECENT;
	if (mine.recent_count < RECENT)
		mine.recent_count++;
}

/* A person's special just started: the controls that made it, kept as one action, from the situation it was decided
   in (a charge move's: as the charge was let go; else as its frames began). The frames: a charge move's charge and
   what followed it; a mashed or held move's last MASH_FRAMES or HOLD_FRAMES; a motion's, four for each of its
   directions and six more, thirty at the most */
void learn_special(int player)
{
	side &mine = sides[player];
	move special;

	if (!special_of(player, special) || mine.recent_count == 0)
		return;
	const uint16_t stick = charge_stick(special);
	int frames = 0, charge = 0;

	if (stick)
	{
		int release = 0;

		while (release < RELEASE_MOST && release < mine.recent_count && (recent_pad(mine, release) & stick) != stick)
			release++;
		while (release + charge < mine.recent_count && (recent_pad(mine, release + charge) & stick) == stick)
			charge++;
		if (charge >= CHARGE_LEAST)
			frames = release + charge;
		else
			charge = 0;
	}
	if (frames == 0)
	{
		int directions = 0;

		for (const char *at = special.motion; *at; at++)
			directions += *at >= '1' && *at <= '9';
		frames = special.flags & MOVE_MASH ? MASH_FRAMES : special.flags & MOVE_HOLD ? HOLD_FRAMES
			: SDL_min(30, 4 * directions + 6);
	}
	frames = SDL_min(frames, mine.recent_count);
	/* (a motion's: from its first input, the standing about before it left out) */
	while (!charge && frames > 1 && recent_pad(mine, frames - 1) == 0)
		frames--;
	chunk made;
	for (int back = frames - 1; back >= 0; back--)
		made.pads.push_back(recent_pad(mine, back));
	/* (decided: as the charge was let go, or as the frames began) */
	const int decided = charge ? frames - 1 - charge : frames - 1;
	made.at = mine.seen[(mine.recent_at - 1 - SDL_max(decided, 0) + 2 * RECENT) % RECENT];
	made.worth = 0.0f;
	made.uses = 0;
	made.action = (uint8_t)(special.id + 1);
	made.charge = (uint8_t)SDL_min(charge, 255);
	made.super = special.flags & MOVE_SUPER ? 1 : 0;
	pending wait;
	wait.key = key_of(player);
	wait.made = std::move(made);
	wait.index = -1;
	wait.frames = OUTCOME_FRAMES;
	wait.dealt = mine.dealt;
	wait.taken = mine.taken;
	mine.waiting.push_back(std::move(wait));
}

/* ---- watching a person ---- */

void cut_end(int player)
{
	side &mine = sides[player];

	if (!mine.cutting)
		return;
	mine.cutting = false;
	const bool hold = mine.uniform;
	const uint16_t held = mine.cut.pads[0];
	const int held_frames = (int)mine.cut.pads.size();

	if (mine.idle >= AWAY_FRAMES && hold && held == 0)
	{
		mine.cut = chunk();    /* (nobody at the controls) */
		mine.lead_frames = 0;
		return;
	}
	/* (a burst with a press after a hold with the stick pushed, the hold's last frames first: a crouch's down
	   before a fireball's down-forward, whatever the Shadow did before it) */
	if (!hold && (mine.lead_pad & PAD_STICK) && mine.lead_pad != mine.cut.pads[0]
		&& std::any_of(mine.cut.pads.begin(), mine.cut.pads.end(), [](uint16_t each) { return (each & PAD_BUTTONS) != 0; }))
		mine.cut.pads.insert(mine.cut.pads.begin(), (size_t)SDL_min(mine.lead_frames, LEAD_MOST), mine.lead_pad);
	mine.lead_pad = held;
	mine.lead_frames = hold ? held_frames : 0;
	pending wait;
	wait.key = key_of(player);
	wait.made = std::move(mine.cut);
	wait.index = -1;
	wait.frames = OUTCOME_FRAMES - (int)wait.made.pads.size();
	wait.dealt = mine.cut_dealt;
	wait.taken = mine.cut_taken;
	mine.waiting.push_back(std::move(wait));
	mine.cut = chunk();
}

void watch(int player)
{
	side &mine = sides[player];
	const uint16_t pad = turned((uint16_t)(pad_read(player) & (PAD_STICK | PAD_BUTTONS)), faces_right(player));
	const situation now = situation_of(player);
	const uint8_t state = ram8(field(player, PLAYER_STATE));

	/* (a special started in the frame just run, from the controls kept so far) */
	if (state == STATE_SPECIAL_MOVE && mine.was_state != STATE_SPECIAL_MOVE)
		learn_special(player);
	mine.was_state = state;
	remember(mine, pad, now);
	mine.idle = pad ? 0 : mine.idle + 1;
	if (mine.cutting)
	{
		const uint16_t last = mine.cut.pads.back();
		const bool hit = stunned(now.doing) && !stunned(mine.cut.at.doing);
		const int length = (int)mine.cut.pads.size();
		bool ends = hit || length >= CHUNK_MOST;

		/* (a hold once unchanged HOLD_FROM frames; a change sooner makes it a burst, the motion's first input kept in it) */
		if (!ends && mine.uniform && length >= HOLD_FROM)
			ends = pad != last || length >= HOLD_MOST;
		else if (!ends && !mine.uniform)
		{
			mine.settle = pad == last ? mine.settle + 1 : 0;
			if (mine.settle >= SETTLE)
				ends = true;
		}
		if (!ends)
		{
			mine.uniform = mine.uniform && pad == last;
			mine.cut.pads.push_back(pad);
			return;
		}
		cut_end(player);
	}
	mine.cutting = true;
	mine.cut.at = now;
	mine.cut.worth = 0.0f;
	mine.cut.uses = 0;
	mine.cut.pads.assign(1, pad);
	mine.uniform = true;
	mine.settle = 0;
	mine.cut_dealt = mine.dealt;
	mine.cut_taken = mine.taken;
}

/* ---- the Shadow playing ---- */

/* The chunk for the situation: its model's key and its index; false with none */
bool choose(int player, const situation &now, std::string &key, int &index)
{
	const std::string own = character_name(player), wanted = key_of(player);
	struct candidate
	{
		float distance, score;
		const std::string *key;
		int index;
	};
	std::vector<candidate> nearest;

	const bool few = model_of(wanted).chunks.size() < ENOUGH;
	for (auto &[name, kept] : models)
	{
		if (name.compare(0, own.size() + 4, own + "_vs_"))
			continue;
		const float added = name == wanted ? 0.0f : OTHER_OPPONENT;

		if (added > 0.0f && !few)
			continue;
		for (int at = 0; at < (int)kept.chunks.size(); at++)
		{
			if (kept.chunks[at].super && !now.meter)
				continue;    /* (a super, without the meter for it) */
			const float d = distance(now, kept.chunks[at].at) + added;

			if ((int)nearest.size() < NEAREST || d < nearest.back().distance)
			{
				candidate one = { d, d - WORTH_WEIGHT * kept.chunks[at].worth, &name, at };
				auto place = std::upper_bound(nearest.begin(), nearest.end(), one,
					[](const candidate &a, const candidate &b) { return a.distance < b.distance; });
				nearest.insert(place, one);
				if ((int)nearest.size() > NEAREST)
					nearest.pop_back();
			}
		}
	}
	if (nearest.empty())
		return false;
	std::sort(nearest.begin(), nearest.end(), [](const candidate &a, const candidate &b) { return a.score < b.score; });
	size_t pick = 0;
	if (nearest.size() > 1 && random_numbers() % 5 == 0)
		pick = 1 + random_numbers() % (nearest.size() - 1);
	key = *nearest[pick].key;
	index = nearest[pick].index;
	return true;
}

/* With nothing learnt: back held while the opponent attacks (or its projectile comes on), standing otherwise */
uint16_t fallback(const situation &now)
{
	const bool threat = now.opponent_doing == DOING_ATTACK || (now.shot != NONE_NEAR && now.shot > 0 && now.shot < 0xE0);

	return threat ? (uint16_t)(PAD_LEFT | (now.opponent_height > 0 ? 0 : PAD_DOWN)) : 0;
}

void play(int player)
{
	side &mine = sides[player];
	const situation now = situation_of(player);
	uint16_t pad = 0;

	if (mine.playing)
	{
		model &kept = model_of(mine.playing_key);
		const bool gone = mine.playing_index >= (int)kept.chunks.size()
			|| mine.played >= (int)kept.chunks[mine.playing_index].pads.size();
		const bool hit = stunned(now.doing) && !stunned(mine.played_from_doing);
		const bool uniform = !gone && std::all_of(kept.chunks[mine.playing_index].pads.begin(),
			kept.chunks[mine.playing_index].pads.end(),
			[&](uint16_t each) { return each == kept.chunks[mine.playing_index].pads[0]; });
		const bool turned_about = uniform && now.opponent_doing != mine.played_opponent_doing;

		if (gone || hit || turned_about)
			mine.playing = false;
	}
	if (!mine.playing)
	{
		std::string key;
		int index;

		if (choose(player, now, key, index))
		{
			const chunk &chosen = model_of(key).chunks[index];

			mine.playing = true;
			mine.playing_key = key;
			mine.playing_index = index;
			mine.played = 0;
			if (chosen.charge)
			{
				/* (a charge move: what the Shadow has charged already is not charged again) */
				const uint16_t stick = (uint16_t)(chosen.pads[0] & (PAD_LEFT | PAD_DOWN));
				int held = 0;

				while (held < chosen.charge && held < mine.recent_count && (recent_pad(mine, held) & stick) == stick)
					held++;
				mine.played = held;
			}
			mine.played_from_doing = now.doing;
			mine.played_opponent_doing = now.opponent_doing;
			pending wait;
			wait.key = key;
			wait.index = index;
			wait.frames = OUTCOME_FRAMES;
			wait.dealt = mine.dealt;
			wait.taken = mine.taken;
			mine.waiting.push_back(std::move(wait));
		}
	}
	if (mine.playing)
		pad = model_of(mine.playing_key).chunks[mine.playing_index].pads[mine.played++];
	else
		pad = fallback(now);
	remember(mine, pad, now);
	pad_write(player, (uint16_t)((pad_read(player) & (PAD_START | PAD_COIN)) | turned(pad, faces_right(player))));
}

/* ---- the character choice ---- */

/* Player 1's choice made and player 2's not: player 1's controls work player 2's cursor (training.cpp's way) */
void choose_both(void)
{
	static uint16_t held_over;
	static bool choosing_two;
	const uint16_t held = (uint16_t)(pad_read(0) & (PAD_STICK | PAD_BUTTONS | PAD_START));

	if (!(selecting() && ram8(field(0, PLAYER_SELECT_CHOSEN)) && !ram8(field(1, PLAYER_SELECT_CHOSEN))))
	{
		choosing_two = false;
		if (selecting() && !ram8(field(1, PLAYER_SELECT_CHOSEN)))
			pad_write(1, 0);
		return;
	}
	held_over = choosing_two ? (uint16_t)(held_over & held) : held;
	choosing_two = true;
	pad_write(1, (uint16_t)(held & ~held_over));
	pad_write(0, (uint16_t)(pad_read(0) & (PAD_START | PAD_COIN)));
}

/* A character the side has learnt with, at random (any, while it knows none) */
int pick_character(void)
{
	std::vector<int> known;
	std::error_code error;

	for (const auto &entry : std::filesystem::directory_iterator(path_of(folder()), error))
	{
		const std::u8string name = entry.path().filename().u8string();
		const std::string text(name.begin(), name.end());

		for (int each = 0; each < CHARACTERS; each++)
			if (!text.compare(0, strlen(character_names[each]) + 4, std::string(character_names[each]) + "_vs_"))
				known.push_back(each);
	}
	if (known.empty())
		return (int)(random_numbers() % CHARACTERS);
	return known[random_numbers() % known.size()];
}

void choose_alone(int player)
{
	side &mine = sides[player];

	if (!selecting() || ram8(field(player, PLAYER_SELECT_CHOSEN)))
	{
		mine.target = -1;
		if (selecting())
			pad_write(player, 0);
		return;
	}
	if (mine.target < 0)
	{
		mine.target = pick_character();
		mine.steps = 0;
		mine.choose_frames = 0;
	}
	uint16_t pad = 0;
	if (mine.choose_frames++ % CHOOSE_PERIOD == 0)
	{
		if (ram8(field(player, PLAYER_CHARACTER)) == mine.target)
			pad = PAD_LP;
		else
			pad = ++mine.steps % 9 == 0 ? PAD_DOWN : PAD_RIGHT;
	}
	pad_write(player, pad);
}

} // namespace

void shadow_force(int choice)
{
	forced = choice;
}

int shadow_choice(void)
{
	return forced >= 0 ? forced : port_settings.shadow;
}

void shadow_frame(bool versus)
{
	const int choice = versus ? shadow_choice() : SHADOW_OFF;
	const bool shadow[2] = { choice == SHADOW_BOTH, choice != SHADOW_OFF };
	const uint8_t in_play = ram8(RAM_PLAYERS_IN_PLAY);

	if (!seeded)
	{
		const char *seed = getenv("SSF2T_SHADOW_SEED");
		random_numbers.seed(seed ? (unsigned)atoi(seed) : (unsigned)SDL_GetPerformanceCounter());
		seeded = true;
	}
	if (choice == SHADOW_PLAYER2)
		choose_both();
	else if (choice == SHADOW_BOTH)
		for (int player = 0; player < 2; player++)
			choose_alone(player);
	if (!matching())
	{
		if (was_matching)
		{
			/* (the round is over: what was being watched finished, and the models written) */
			for (int player = 0; player < 2; player++)
			{
				cut_end(player);
				sides[player].playing = false;
			}
			settle_all();
			save_models();
			was_matching = false;
		}
		return;
	}
	if (!was_matching)
	{
		for (int player = 0; player < 2; player++)
			if (character_name(player).empty())
				return;    /* (not a match the models can be named for) */
		was_matching = true;
		for (int player = 0; player < 2; player++)
		{
			side &mine = sides[player];

			mine.dealt = mine.taken = 0;
			mine.last_life = (int16_t)ram16(field(player, PLAYER_LIFE));
			mine.history_at = 0;
			mine.recent_count = 0;
			mine.was_state = 0;
			for (situation &each : mine.history)
				each = own_part(player);
			if (shadow[player])
				load_character(character_name(player));
			if (shadow[player] || (in_play & (1 << player)))
				fprintf(stderr, "shadow: %s %s (%zu situations against this opponent)\n", key_of(player).c_str(),
					shadow[player] ? "played by the Shadow" : "watched", model_of(key_of(player)).chunks.size());
		}
	}
	/* the damage each has dealt and taken, and what each is, for the other's lagged view */
	for (int player = 0; player < 2; player++)
	{
		side &mine = sides[player];
		const int life = (int16_t)ram16(field(player, PLAYER_LIFE));

		if (life < mine.last_life)
		{
			mine.taken += mine.last_life - life;
			sides[1 - player].dealt += mine.last_life - life;
		}
		mine.last_life = life;
	}
	for (int player = 0; player < 2; player++)
	{
		side &mine = sides[player];

		mine.history_at = (mine.history_at + 1) % (OPPONENT_LAG + 1);
		mine.history[mine.history_at] = own_part(player);
		count_frame(mine);
	}
	for (int player = 0; player < 2; player++)
		if (shadow[player])
			play(player);
		else if (in_play & (1 << player))
			watch(player);
}

void shadow_stop(void)
{
	for (int player = 0; player < 2; player++)
	{
		if (was_matching)
			cut_end(player);
		sides[player].playing = false;
		sides[player].target = -1;
	}
	settle_all();
	save_models();
	was_matching = false;
}
