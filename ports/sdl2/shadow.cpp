/**
 *    Name:        shadow.cpp
 *    Description: the Shadow (shadow.h)
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    09-12-2026
 *
 *    license:BSD-3-Clause
 *    Everything is read between frames, from the players' records as the frame before left them, and what the Shadow
 *    does is written into its side's controls for the next frame, as a person's would be.
 *      a situation    what a side sees as it acts, all of it from its own side (shadow_model.h): the distance to
 *                     the opponent (forward positive), both heights, what each is doing, each one's speed (towards
 *                     the other positive), the opponent's attack (low, mid or in the air, by its box's place), the
 *                     opponent's projectile's distance, its own projectile, the room behind it to the screen's
 *                     edge, the lives' difference, a full super meter, the frames its stun has left (learnt: each
 *                     kind of stun's length from the first time it is seen, kept in stuns.txt), the frames the
 *                     opponent's has left, and what it did just before, and the two steps before that; whether
 *                     each is knocked down (a stun that has sent it off the floor, until it is up) and whether each
 *                     is dizzy, and how far each one's back is from the stage's wall behind it, its corner (the
 *                     walls are where the camera stops, STAGE_LEFT and STAGE_RIGHT); the move each is doing and
 *                     where in it (starting, its attack out, recovering): a special by the game's id for it and the
 *                     button that did it, a normal by the button and whether it was done standing, crouching or in
 *                     the air, the controls telling which, as the game's own record of a normal does not say
 *                     plainly; and where its own projectile is, and how fast each one's comes or goes (over
 *                     SHADOW_SHOT_FRAMES, the positions being whole pixels); how full each one's super meter
 *                     is (the opponent's as it is, not late: it is on the screen). The opponent's part is as it
 *                     was OPPONENT_LAG frames before, as a person sees it, react as fast as they may
 *      a chunk        what a side did from a situation: its controls frame by frame, the stick kept as if facing
 *                     right (forward, back), so it is done again from either side. A person's play is cut into
 *                     chunks where it changes course: a hold (the same controls for HOLD_FROM frames at least) ends
 *                     when they change or after HOLD_MOST frames; a burst (controls that change sooner, so that a
 *                     motion's first input stays with the rest of it) once the controls have settled for SETTLE
 *                     frames (SETTLE_PRESSED with a press in it: a jab, a walk and a throw stay together) or after
 *                     CHUNK_MOST; either when the side is hit. A burst with a press that follows a
 *                     hold with the stick pushed starts with up to LEAD_MOST of the hold's frames (a crouch's down,
 *                     which a fireball's motion starts from). Standing still is not learnt once nothing has
 *                     been pressed for AWAY_FRAMES (nobody at the controls). A chunk done again in a like situation
 *                     is merged into the one kept, which counts how often (shadow_model.h)
 *      a special      as a person starts a special or a super (the state byte 0x0C; which one, the character's
 *                     special_id, moves.h's id), the controls that made it are kept too as one action: a charge
 *                     move's charge and what followed (its release, its button), filed under the situation as the
 *                     charge was let go; a mashed or a held move's last MASH_FRAMES or HOLD_FRAMES; a motion's last
 *                     frames (four a direction and six, from the first that presses anything), filed under the
 *                     situation as they began. Played back whole, they are the person's own way of doing it; a
 *                     charge the Shadow holds already (its own last frames) is not held again, and a super is
 *                     chosen only with a full meter
 *      its worth      how it went, -1 to 1: the damage dealt while the chunk ran (and half of what the chunk after
 *                     it dealt, which it set up; a projectile's hit to the chunk that threw it; a special's to the
 *                     special too) less the damage taken while it ran (and half of what was taken in the RECOVERY
 *                     frames after it), over DAMAGE_WORTH points; an attack guarded counts for the guarding chunk
 *                     as BLOCK_WORTH of damage would, a throw and a knockdown for the thrower's or hitter's chunk
 *                     (and against the taker's) as THROW_WORTH and KNOCKDOWN_WORTH would. A person's chunk's worth is its average; the
 *                     Shadow's own use of a chunk moves its worth a fifth of the way towards how it went
 *      the choice     the NEAREST chunks to the situation now (shadow_distance), ranked by their distance less
 *                     their worth (weighted by how sure it is: the times done and used) less how often the person
 *                     did it; the first, but with the profile's surprise (a chance in a hundred, 20 unless its
 *                     profile.ini or the settings say) another of them (as Killer Instinct's shadows do: not
 *                     always the best, so as not to be read). Its view of the opponent is its profile's reaction
 *                     (frames late, OPPONENT_LAG unless they say). A hold is chosen again as the opponent's doing
 *                     or attack changes (or it goes down, or dizzy, or its move or the move's phase changes), or
 *                     the distance by a step; a burst at a frame of its own that presses nothing when the opponent
 *                     attacks or jumps; whenever the side is hit; and once as a stun nears its end, so that a
 *                     chunk recorded there (a reversal) may be chosen, which is then waited for until the stun has
 *                     as many frames left as it had. A charge character not charged is drawn to holds that
 *                     charge, and holds its charge when it has nothing. With no chunks for its character, the
 *                     profile's other characters' play (no specials) stands in, far off; with none at all, the
 *                     Shadow guards against what comes and otherwise stands
 *    Once the round is decided (round_decided: the knockout, the time over), with the fight state still on while the
 *    loser falls, nothing more is played or learnt; the chunks' outcomes are still settled.
 *      the models     a profile's file for each character against each opponent; the chunks against other
 *                     opponents are looked at too while there are fewer than ENOUGH against this one, a little
 *                     further away. A model keeps its newest MODEL_MOST chunks. Written as each round ends
 *      profiles       a folder each under shadow/: the settings' shadow_profile is what your own play is learnt
 *                     into; a Shadow Battle plays by the profile whose model was chosen (shadow_battle.h), so one
 *                     person's play can be fought with another's. The files of the first version, in shadow/
 *                     itself, are moved into default/
 *    VS Mode is between people and the Shadow plays no side of it; it watches and learns from both, as it does in
 *    Arcade Mode. It plays only in a Shadow Battle (shadow_battle.h), where it takes player 2 with the model that
 *    was chosen and both characters are chosen for the players, or where the window is told to for a test
 *    (--shadow): then each side's cursor is stepped right (and down) until the character under it is the one,
 *    then Light Punch.
 *    A replay's playback (main.cpp's run_replay) hands each new frame's controls here with the sides to learn
 *    from: those whose name is the settings' netplay name, or --learn-side's.
 */
#include "shadow.h"

#include "akuma_choice.h"

#include "board_io.h"
#include "display.h"
#include "frontend.h"
#include "moves.h"
#include "neural.h"
#include "settings.h"
#include "shadow_model.h"
#include "training_aids.h"

#include "game/data.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#define MATCH_RUNNING     0x0A        /* curr_gamestate while a round is fought */
#define RAM_ROUND_DECIDED 0xFF82F1u   /* u8: the round is decided (a knockout, the time over), the fight state still on */
#define SELECT_CHOOSING   2
#define PLAYER_CHARACTER  0x391u      /* u8: the character (moves.h), under the cursor while it is chosen */
#define PLAYER_CHAR_OLD   0x3B6u      /* u8: its old version */
#define PLAYER_CHAR_AKUMA 0x3BDu      /* u8: Akuma */
#define PLAYER_PROJECTILE 0x1D4u      /* u16: the player's projectile object, 0 none */
#define PLAYER_PROJECTILE_2 0x2AEu    /* u16: its second */
#define PLAYER_FACING_LATCH 0x1BEu    /* u8: the facing the player turns to, 0 left */
#define OBJECT_X          0x006u
#define SCREEN_WIDTH      0x180
#define STAGE_LEFT        256         /* the stage's walls: where the camera stops, its left edge and its right one */
#define STAGE_RIGHT       (640 + SCREEN_WIDTH)
/* u8: dizzy, from the hit that does it until the player is up or hit again. Measured with the environment's
   --stuns: this is the byte emulators' training modes read, and it holds through the fall, the floor and the stagger.
   +0x123, which the disassembly names the dizzy flag, is down again as the player lands. */
#define PLAYER_DIZZY      0x1F0u
#define DOWN_HEIGHT       44          /* a stun's PLAYER_Y over this: sent off the floor, a knockdown */
#define PRESS_RECENT      15          /* a move begun this many frames at most after a press: the press's */
#define FULL_METER        0x30
#define GROUND_Y          40          /* PLAYER_Y standing on the floor */
#define LOW_ATTACK_TOP    36          /* an attack box's top under this height over the floor: a low attack */

#define CHUNK_MOST     30      /* frames */
#define HOLD_MOST      12
#define HOLD_FROM      4       /* a chunk's controls unchanged this long: a hold (changed sooner: a burst) */
#define SETTLE         6
#define SETTLE_PRESSED 12      /* a burst with a press in it: unchanged this long before it ends (a jab, a walk, a throw) */
#define LEAD_MOST      3       /* a burst with a press after a hold with the stick pushed: that many of its frames first */
#define RECENT         120     /* frames of a side's controls (and situations) kept: a special's are taken from them */
#define CHARGE_LEAST   20      /* a charge move's charge this long at least, or its frames are taken as a motion's */
#define RELEASE_MOST   20      /* a charge move's frames after the charge (its motion and button), at the most */
#define MASH_FRAMES    30      /* a mashed move's frames (Hundred Hand Slap's) */
#define HOLD_FRAMES    90      /* a held one's (Balrog's Turn Punch) */
#define STATE_SPECIAL_MOVE 0x0C
#define AFTER_FRAMES   60      /* a chunk's outcome is settled this long after it ended (a projectile's hit counted) */
#define SETUP_FRAMES   20      /* a hit this soon after a chunk ended: half of it the chunk's (it set the hit up) */
#define RECOVERY_FRAMES 12     /* a hit taken this soon after a chunk ended: half of it the chunk's (its recovery) */
#define SPECIAL_FRAMES 60      /* a special's hits and punishes within this many frames of its start */
#define SHOT_GONE      2       /* a projectile's hit: the projectile gone this many frames at most */
#define SHOT_WAIT      180     /* a chunk that threw a projectile is settled this much later at most, while it flies */
#define DAMAGE_WORTH   40.0f   /* the damage that makes a worth of 1 */
#define BLOCK_WORTH    4.0f    /* as much as that damage: an attack guarded */
#define KNOCKDOWN_WORTH 12.0f  /* the opponent knocked down (a stun that sends it off the floor) */
#define THROW_WORTH    8.0f    /* the opponent thrown (its damage counted besides) */
#define OPPONENT_LAG   8       /* a person's view of the opponent, as recorded (and the Shadow's unless its profile says) */
#define LAG_MOST       30
#define WAKE_CHOOSE    12      /* stunned, with this many frames left: chosen again, for a reversal */
#define CHARGE_WANTED  60      /* a charge character holding its charge this long: charged */
#define CHARGE_BONUS   0.75f   /* taken off a hold's score that charges, while not charged */
/* Getting up, a guard is the default. These are taken off a chunk's score while a side is waking: enough that a
   guard wins where the match is close, not enough to beat a chunk that really is what was done there. A low
   guard is preferred to a standing one, most of what greets a waking player being low. */
#define WAKE_GUARD_BONUS 0.90f
#define WAKE_HIGH_SHARE  0.55f   /* of that, for a standing guard */
#define WAKE_BIAS_FRAMES 20      /* frames of it: the stun's last ones and a moment after */
#define WAKE_GUARD_HOLD  4       /* a chunk guards if its first frames do, however it goes on */
#define OTHER_CHARACTER 4.0f   /* the distance added to another character's chunk (nothing of its own) */
#define NEAREST        16
#define ENOUGH         300
#define MODEL_MOST     100000
#define OTHER_OPPONENT 2.0f    /* the distance added to a chunk against another opponent */
#define WORTH_WEIGHT   2.0f
#define COUNT_WEIGHT   0.5f    /* times the log of how often it was done */
#define SURE_AFTER     3.0f    /* done and used this often: half sure of its worth */
#define REVISE         0.2f
#define CHOOSE_PERIOD  8       /* the Shadow's cursor: a press every this many frames */
#define AWAY_FRAMES    180     /* a side let alone this long: nobody there, its standing still not learnt */
#define GAP_STEP       24      /* a hold is chosen again once the distance has changed this much */
#define SPEED_MOST     8

enum
{
	STATE_STAND = 0x00, STATE_CROUCH = 0x02, STATE_JUMP = 0x04, STATE_LAND = 0x06, STATE_BLOCK = 0x08,
	STATE_NORMAL = 0x0A, STATE_SPECIAL = 0x0C, STATE_HIT = 0x0E, STATE_THROWN = 0x14
};

namespace
{

typedef shadow_situation situation;
typedef shadow_chunk chunk;

/* what a side's watching is waiting on: a chunk's outcome (a person's, added once known; the Shadow's, its worth
   moved) */
struct pending
{
	uint32_t id;
	std::string key;
	chunk made;            /* (a person's) */
	int index;             /* (the Shadow's: in the model) */
	int started, ended;    /* the frames (ended -1 while it runs) */
	bool special;          /* a special's action: beside the chunks, not one of them */
	float credit;          /* the damage dealt less taken that is its */
};

struct side
{
	/* watching a person */
	bool cutting;
	chunk cut;
	bool uniform, pressed;       /* (the chunk being cut: the same controls so far; a button pressed in it) */
	int settle;
	uint16_t lead_pad;           /* the hold before the chunk being cut: its controls, and how long (0 none) */
	int lead_frames;
	int idle;                    /* frames with nothing pressed */
	uint8_t was_state;           /* the state byte the frame before (a special's start seen) */
	/* the Shadow playing */
	bool playing;
	std::string playing_key;
	int playing_index, played;
	situation played_from;
	uint32_t playing_pending;
	std::string profile;         /* the profile it plays by */
	int reaction, surprise;      /* its profile's: the frames its view of the opponent is late, and the chance in a
	                                hundred of another chunk than the best */
	int delay;                   /* frames to wait before the chunk (a reversal timed to the stun's end) */
	bool rechose_for_wake;       /* chosen again as the stun nears its end (once a stun) */
	bool was_stunned;            /* stunned on the frame before */
	int wake_left;               /* frames of the getting-up bias left (WAKE_BIAS_FRAMES) */
	uint16_t charges;            /* the sticks its character's charge moves charge (0 none) */
	bool borrowing;              /* nothing of its own character's: any character's chunks */
	std::map<std::string, int> done_specials;    /* the specials it did this round, by name (the log) */
	uint8_t play_state;          /* its state byte the frame before (a special it started seen) */
	/* what it chose last, for the readout */
	float chose_distance, chose_worth;
	int chose_near, chose_of;
	double chose_us;
	/* both */
	std::vector<pending> waiting;
	uint32_t shot_by;            /* the pending that threw the projectile out, 0 none */
	int shot_gone_at;            /* the frame its projectile went (-1 none) */
	int16_t had_shot;
	int last_life, last_x;
	int did, did2, did3;         /* SHADOW_DID_*: its last chunk's kind, the one before's, and before that */
	int16_t was_doing;           /* the frame before (a guard, a throw, a knockdown seen as they begin) */
	bool knocked;                /* this stun credited as a knockdown already */
	bool left_floor;             /* the stun it is in has sent it off the floor: it is knocked down */
	int move, phase;             /* the move it is doing (SHADOW_MOVE_*) and where in it (SHADOW_PHASE_*) */
	bool box_seen;               /* the move's attack has been out */
	uint8_t move_state;          /* its state byte the frame before (a move seen as it begins) */
	uint16_t last_pad;           /* its controls the frame before (a press seen) */
	int press_age[6];            /* how long since each button was last pressed (LP MP HP LK MK HK) */
	bool press_down[6];          /* and whether the stick was held down with it */
	int shot_was[SHADOW_SHOT_FRAMES];    /* its projectile's x the frames before (NO_SHOT none), the oldest at */
	int shot_was_at;
	uint64_t stun_key;           /* the stun it is in (0 none): the animation it began with and the reaction */
	int stun_age;
	situation history[LAG_MOST + 1];        /* what this side was, frame by frame (the opponent's lagged view) */
	int history_at;
	uint16_t recent[RECENT];     /* its controls (forward, back) frame by frame, the newest at recent_at - 1 */
	situation seen[RECENT];      /* and its situation as each was decided on */
	int recent_at, recent_count;
	/* choosing its character */
	int target = -1, steps, choose_frames, code_step;
};

std::map<std::string, shadow_model> models;
side sides[2];
int forced = -1, forced_learn = 0;
bool learning = true;            /* (shadow_learning) */
bool side_learns[2] = { true, true };    /* (shadow_side_learning: a side's outcomes settled into its model) */
std::string forced_profile;
/* The Shadow Battle in force (shadow.h): the model player 2's Shadow plays, and player 1's where that side is a
   Shadow too rather than a person */
shadow_model_item battle, battle_one;
bool battle_set, battle_one_set;
bool battle_neural;              /* the battle is the neural Ryu's (shadow_force_neural_battle) */
std::string learn_profile[2];    /* each side's profile to learn into (a capture's players'); "" the player's own */
/* a capture being learnt from: each player's attack as the capture had it, in place of the program's boxes */
bool capturing;
struct
{
	bool out;
	int bottom, top;
} capture_attack[2];
bool capture_dizzy_known;        /* the capture says whether each is dizzy (one written before it did does not) */
bool was_matching;
int frame_now;                   /* the frames of the match so far */
bool decided_stale;              /* round_decided found set as the round began: the last match's (a rematch skips
                                    the step that clears it), not this round's */
uint32_t pending_next = 1;
std::mt19937 random_numbers;
bool seeded;
std::unordered_map<uint64_t, int> stun_lengths;    /* each kind of stun's frames (stuns.txt) */
bool stuns_loaded, stuns_changed;
/* the timing: the frames since the round began, their microseconds, the most of one */
struct
{
	int frames;
	double us, most_us;
} timing;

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

/* ---- the folders, the profiles and the models ---- */

std::filesystem::path path_of(const std::string &text)
{
	return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

std::string text_of(const std::filesystem::path &path)
{
	const std::u8string name = path.u8string();

	return std::string(name.begin(), name.end());
}

/* The shadow folder beside settings.ini (made if missing); the first version's files in it moved into default/ */
std::string base_folder(void)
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
		std::filesystem::create_directories(path_of(kept) / "default", error);
		for (const auto &entry : std::filesystem::directory_iterator(path_of(kept), error))
			if (entry.is_regular_file() && entry.path().extension() == ".dat")
				std::filesystem::rename(entry.path(), path_of(kept) / "default" / entry.path().filename(), error);
	}
	return kept;
}

/* A profile's name as the settings have it, or default's */
std::string own_profile(void)
{
	if (!forced_profile.empty())
		return forced_profile;
	return port_settings.shadow_profile[0] ? port_settings.shadow_profile : "default";
}

std::string profile_folder(const std::string &profile)
{
	std::error_code error;
	const std::string folder = base_folder() + "/" + profile;

	std::filesystem::create_directories(path_of(folder), error);
	return folder;
}

/* A profile's own settings, profile.ini in its folder: reaction (frames), surprise (a chance in a hundred); the
   settings' where it has none */
void profile_settings(const std::string &profile, int *reaction, int *surprise)
{
	std::ifstream in(path_of(profile_folder(profile)) / "profile.ini");
	std::string line;

	*reaction = SDL_clamp(port_settings.shadow_reaction, 0, LAG_MOST);
	*surprise = SDL_clamp(port_settings.shadow_surprise, 0, 100);
	while (std::getline(in, line))
	{
		const size_t equals = line.find('=');

		if (equals == std::string::npos)
			continue;
		const std::string name = line.substr(0, equals), value = line.substr(equals + 1);
		if (name == "reaction")
			*reaction = SDL_clamp(atoi(value.c_str()), 0, LAG_MOST);
		else if (name == "surprise")
			*surprise = SDL_clamp(atoi(value.c_str()), 0, 100);
	}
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

/* A player's name as a profile's folder: the letters and digits of it kept and everything else an underscore
   (one for a run of them, none at either end), so that a name of a person's choosing is still a plain folder
   name to find, to copy and to pass to a program. "boom|and|flash" becomes boom_and_flash, "-blueeye" blueeye. */
std::string profile_of_player(const std::string &given)
{
	std::string name;

	for (char c : given)
	{
		if (isalnum((unsigned char)c))
			name += c;
		else if (!name.empty() && name.back() != '_')
			name += '_';
	}
	while (!name.empty() && name.back() == '_')
		name.pop_back();
	return name;
}

/* The profile a side is learnt into: a capture's player's, else the player's own */
std::string learning_profile(int player)
{
	return learn_profile[player].empty() ? own_profile() : learn_profile[player];
}

/* A model's key: its profile and its file's name ("default/ryu_vs_ken") */
std::string key_of(const std::string &profile, int player)
{
	return profile + "/" + character_name(player) + "_vs_" + character_name(1 - player);
}

std::filesystem::path path_of_key(const std::string &key)
{
	const std::filesystem::path path = path_of(base_folder()) / path_of(key + ".dat");
	std::error_code error;

	std::filesystem::create_directories(path.parent_path(), error);    /* (a profile's folder, the first time) */
	return path;
}

shadow_model &model_of(const std::string &key)
{
	shadow_model &found = models[key];

	if (found.loaded)
		return found;
	std::string problem;
	if (!shadow_model_read(path_of_key(key), found, problem) && problem != "not there")
		fprintf(stderr, "shadow: %s: %s (what could be read is kept, and the file left alone)\n", key.c_str(),
			problem.c_str());
	found.loaded = true;
	return found;
}

/* The stuns' lengths read (stuns.txt beside the profiles: the game's own, not a person's) */
void load_stuns(void)
{
	if (stuns_loaded)
		return;
	stuns_loaded = true;
	std::ifstream in(path_of(base_folder()) / "stuns.txt");
	unsigned long long key;
	int frames;
	while (in >> key >> frames)
		stun_lengths[key] = frames;
}

void save_stuns(void)
{
	if (!stuns_changed || !learning)
		return;
	std::ofstream out(path_of(base_folder()) / "stuns.txt");

	for (const auto &[key, frames] : stun_lengths)
		out << key << ' ' << frames << '\n';
	out.close();
	/* (kept as changed where it could not be written: the next round tries again, rather than the lengths being
	   taken as saved and lost) */
	if (out.fail())
		fprintf(stderr, "shadow: stuns.txt could not be written\n");
	else
		stuns_changed = false;
}

/* The situations a model keeps: MODEL_MOST, or SSF2T_SHADOW_MOST's (for measuring what a larger model is worth) */
size_t model_most(void)
{
	static const size_t most = [] {
		const char *told = getenv("SSF2T_SHADOW_MOST");
		const long value = told ? strtol(told, nullptr, 10) : 0;
		return value > 0 ? (size_t)value : (size_t)MODEL_MOST;
	}();
	return most;
}

void save_models(void)
{
	if (!learning)
		return;    /* (shadow_learning: nothing written) */
	for (auto &[key, kept] : models)
	{
		if (!kept.changed)
			continue;
		if (!kept.whole)
		{
			kept.changed = false;    /* (never written over, so never to be tried again) */
			fprintf(stderr, "shadow: %s: not written over, as it could not all be read\n", key.c_str());
			continue;
		}
		shadow_model_trim(kept, model_most());
		std::string problem;
		/* (the flag is cleared only once the writing has worked: a write that fails leaves the model changed,
		   so that the next round's saving tries it again instead of the learning being taken as saved) */
		if (!shadow_model_write(path_of_key(key), kept, problem))
			fprintf(stderr, "shadow: %s: %s\n", key.c_str(), problem.c_str());
		else
		{
			kept.changed = false;
			uint64_t done = 0, specials = 0;

			for (const chunk &each : kept.chunks)
			{
				done += each.count;
				specials += each.action != 0;
			}
			fprintf(stderr, "shadow: %s: %zu situations (done %llu times), %llu specials\n", key.c_str(),
				kept.chunks.size(), (unsigned long long)done, (unsigned long long)specials);
		}
	}
	save_stuns();
}

/* The profile's models of the character against every opponent it has met, loaded */
void load_character(const std::string &profile, const std::string &character)
{
	std::error_code error;
	const std::string prefix = character + "_vs_";

	for (const auto &entry : std::filesystem::directory_iterator(path_of(profile_folder(profile)), error))
	{
		const std::string text = text_of(entry.path().filename());

		if (text.size() > prefix.size() + 4 && !text.compare(0, prefix.size(), prefix)
			&& !text.compare(text.size() - 4, 4, ".dat"))
			model_of(profile + "/" + text.substr(0, text.size() - 4));
	}
}

/* Every model in the profile, loaded (a character with none of its own borrows the others') */
void load_profile(const std::string &profile)
{
	std::error_code error;

	for (const auto &entry : std::filesystem::directory_iterator(path_of(profile_folder(profile)), error))
	{
		const std::string text = text_of(entry.path().filename());

		if (text.size() > 4 && !text.compare(text.size() - 4, 4, ".dat"))
			model_of(profile + "/" + text.substr(0, text.size() - 4));
	}
}

/* ---- a situation ---- */

bool faces_right(int player)
{
	return ram8(field(player, PLAYER_FACING_LATCH)) != 0;
}

#define NO_SHOT (-100000)

/* Where the player's projectile is along the stage (its first, if it has two), NO_SHOT none. An object's own
   position is at OBJECT_X within it, as a player's is: read from the object's head, this was whatever lies there
   and not a distance at all. Probed with a fireball in flight, the head held 257 and the position 645, with the
   thrower at 552. */
int shot_x_of(int player)
{
	uint16_t object = ram16(field(player, PLAYER_PROJECTILE));

	if (!object)
		object = ram16(field(player, PLAYER_PROJECTILE_2));
	return object ? (int16_t)ram16(0xFF0000u | (object + OBJECT_X)) : NO_SHOT;
}

/* How far the player's projectile has come since SHADOW_SHOT_FRAMES frames ago, along the stage: 0 with none
   then or now */
int shot_moved(int player)
{
	const side &mine = sides[player];
	const int now = shot_x_of(player), then = mine.shot_was[mine.shot_was_at];

	return now == NO_SHOT || then == NO_SHOT ? 0 : now - then;
}

/* Whether the player's attack box is out: the animation frame's attack id, +0x0C of the frame in the program */
bool box_out(int player)
{
	const uint32_t frame = ram32(field(player, PLAYER_ANIM_PTR)) & 0xFFFFFFu;

	return capturing ? capture_attack[player].out
		: frame && frame + 0x0C < GAME_PROGRAM_SIZE && game_program[frame + 0x0C] != 0;
}

int16_t doing_of(int player)
{
	const uint8_t state = ram8(field(player, PLAYER_STATE));
	const bool attack = box_out(player);

	switch (state)
	{
	case STATE_STAND:
		return SHADOW_DOING_STAND;
	case STATE_CROUCH:
		return SHADOW_DOING_CROUCH;
	case STATE_BLOCK:
		return SHADOW_DOING_GUARD;
	case STATE_JUMP: case STATE_LAND:
		return attack ? SHADOW_DOING_ATTACK : SHADOW_DOING_AIR;
	case STATE_NORMAL: case STATE_SPECIAL:
		return attack ? SHADOW_DOING_ATTACK : SHADOW_DOING_MOVE;
	case STATE_HIT:
	{
		const uint8_t reaction = ram8(field(player, PLAYER_REACTION));
		return reaction == 6 || reaction == 8 ? SHADOW_DOING_GUARD_STUN : SHADOW_DOING_HIT_STUN;
	}
	case STATE_THROWN:
		return SHADOW_DOING_HELD;
	default:
		return SHADOW_DOING_OTHER;
	}
}

int x_of(int player)
{
	return (int16_t)ram16(field(player, PLAYER_X));
}

int y_of(int player)
{
	return (int16_t)ram16(field(player, PLAYER_Y));
}

bool stunned(int16_t doing)
{
	return doing == SHADOW_DOING_HIT_STUN || doing == SHADOW_DOING_HELD || doing == SHADOW_DOING_GUARD_STUN;
}

/* The player's attack, by where its box is: none, low, mid, or in the air */
int16_t attack_of(int player, int16_t doing)
{
	int bottom, top;

	if (doing != SHADOW_DOING_ATTACK)
		return SHADOW_ATTACK_NONE;
	if (capturing)
	{
		bottom = capture_attack[player].bottom;
		top = capture_attack[player].top;
	}
	else if (!aids_attack_box(player, &bottom, &top))
		return SHADOW_ATTACK_NONE;
	if (y_of(player) > GROUND_Y)
		return SHADOW_ATTACK_AIR;
	return top < LOW_ATTACK_TOP ? SHADOW_ATTACK_LOW : SHADOW_ATTACK_MID;
}

/* The side's own part of its situation now (what the other side sees of it, OPPONENT_LAG frames on) */
situation own_part(int player)
{
	side &mine = sides[player];
	situation now = shadow_chunk_none().at;
	const int forward = faces_right(player) ? 1 : -1;
	const int screen = (int16_t)ram16(RAM_SCREEN_X);

	now.height = (int16_t)y_of(player);
	now.doing = doing_of(player);
	now.own_shot = (ram16(field(player, PLAYER_PROJECTILE)) || ram16(field(player, PLAYER_PROJECTILE_2))) ? 1 : 0;
	now.room = (int16_t)(forward > 0 ? x_of(player) - screen : screen + SCREEN_WIDTH - x_of(player));
	now.meter = ram8(field(player, PLAYER_SPECIAL_METER)) >= FULL_METER ? 1 : 0;
	now.meter_level = (int16_t)SDL_min((int)ram8(field(player, PLAYER_SPECIAL_METER)), SHADOW_METER_FULL);
	now.speed = (int16_t)SDL_clamp((x_of(player) - mine.last_x) * forward, -SPEED_MOST, SPEED_MOST);
	now.attack = attack_of(player, now.doing);
	if (stunned(now.doing) && mine.stun_key)
	{
		const auto found = stun_lengths.find(mine.stun_key);

		now.stun_left = found == stun_lengths.end() ? (int16_t)SHADOW_UNKNOWN
			: (int16_t)SDL_max(0, found->second - mine.stun_age);
	}
	now.did = (int16_t)mine.did;
	now.did2 = (int16_t)mine.did2;
	now.did3 = (int16_t)mine.did3;
	now.down = stunned(now.doing) && mine.left_floor ? 1 : 0;
	now.dizzy = capturing && !capture_dizzy_known ? (int16_t)SHADOW_UNKNOWN
		: (int16_t)(ram8(field(player, PLAYER_DIZZY)) != 0 ? 1 : 0);
	now.wall = (int16_t)SDL_max(0, forward > 0 ? x_of(player) - STAGE_LEFT : STAGE_RIGHT - x_of(player));
	now.move = (int16_t)mine.move;
	now.phase = (int16_t)mine.phase;
	const int shot = shot_x_of(player);
	now.own_shot_at = shot == NO_SHOT ? (int16_t)SHADOW_NONE_NEAR
		: (int16_t)SDL_clamp((shot - x_of(player)) * forward, -SHADOW_NONE_NEAR + 1, SHADOW_NONE_NEAR - 1);
	now.own_shot_speed = (int16_t)SDL_clamp(shot_moved(player) * forward, -100, 100);
	return now;
}

/* The side's situation, the opponent seen as it was 'lag' frames ago */
situation situation_of(int player, int lag = OPPONENT_LAG)
{
	const int other = 1 - player;
	const int forward = faces_right(player) ? 1 : -1;
	side &theirs = sides[other];
	const situation &seen = theirs.history[(theirs.history_at - lag + 2 * (LAG_MOST + 1)) % (LAG_MOST + 1)];
	situation now = own_part(player);
	const int shot = shot_x_of(other);

	now.gap = (int16_t)((x_of(other) - x_of(player)) * forward);
	now.opponent_height = seen.height;
	now.opponent_doing = seen.doing;
	now.opponent_speed = seen.speed;
	now.attack = seen.attack;
	/* (the opponent's stun as seen then, so with the lag's frames gone by since) */
	now.opponent_stun_left = seen.stun_left == SHADOW_UNKNOWN ? (int16_t)SHADOW_UNKNOWN
		: (int16_t)SDL_max(0, seen.stun_left - lag);
	now.opponent_down = seen.down;
	now.opponent_dizzy = seen.dizzy;
	now.opponent_wall = seen.wall;
	/* (the meter is on the screen for all to see, not something to react to: the opponent's as it is now) */
	now.opponent_meter_level = (int16_t)SDL_min((int)ram8(field(other, PLAYER_SPECIAL_METER)), SHADOW_METER_FULL);
	now.opponent_move = seen.move;
	now.opponent_phase = seen.phase;
	now.shot = shot == NO_SHOT ? (int16_t)SHADOW_NONE_NEAR
		: (int16_t)SDL_clamp((shot - x_of(player)) * forward, -SHADOW_NONE_NEAR + 1, SHADOW_NONE_NEAR - 1);
	now.shot_speed = (int16_t)SDL_clamp(-shot_moved(other) * forward, -100, 100);
	now.lead = (int16_t)((int16_t)ram16(field(player, PLAYER_LIFE)) - (int16_t)ram16(field(other, PLAYER_LIFE)));
	return now;
}

/* The stick as if facing right, and back */
uint16_t turned(uint16_t pad, bool right)
{
	if (right)
		return pad;
	return (uint16_t)((pad & ~(PAD_LEFT | PAD_RIGHT)) | (pad & PAD_LEFT ? PAD_RIGHT : 0) | (pad & PAD_RIGHT ? PAD_LEFT : 0));
}

/* The side's stun followed: which it is in (the animation it began with, the reaction), how long it has been,
   and each kind's length once it ends */
void follow_stun(int player)
{
	side &mine = sides[player];
	const bool in = stunned(doing_of(player));

	/* (knocked down: a stun that has had it off the floor, from then until it is up. Measured with the
	   environment's --stuns, every knockdown, the sweep's and the throw's among them, leaves the floor on its
	   first frames, and no stun that stays on the floor knocks down: the longest of those, 55 frames standing,
	   is a heavy hit's) */
	mine.left_floor = in && (mine.left_floor || y_of(player) > DOWN_HEIGHT);
	if (in && !mine.stun_key)
	{
		mine.stun_key = ((uint64_t)(ram32(field(player, PLAYER_ANIM_PTR)) & 0xFFFFFFu) << 8)
			| ram8(field(player, PLAYER_REACTION));
		mine.stun_age = 0;
	}
	else if (in)
		mine.stun_age++;
	else if (mine.stun_key)
	{
		stun_lengths[mine.stun_key] = mine.stun_age;
		stuns_changed = true;
		mine.stun_key = 0;
	}
}

/* ---- the outcomes ---- */

pending *pending_of(side &mine, uint32_t id)
{
	for (pending &each : mine.waiting)
		if (each.id == id)
			return &each;
	return nullptr;
}

/* The chunk running now (none while nothing is), and the one before it */
pending *active_of(side &mine)
{
	for (size_t index = mine.waiting.size(); index-- > 0;)
		if (!mine.waiting[index].special && mine.waiting[index].ended < 0)
			return &mine.waiting[index];
	return nullptr;
}

pending *previous_of(side &mine)
{
	pending *latest = nullptr;

	for (pending &each : mine.waiting)
		if (!each.special && each.ended >= 0 && (!latest || each.ended > latest->ended))
			latest = &each;
	return latest;
}

pending *latest_special_of(side &mine)
{
	pending *latest = nullptr;

	for (pending &each : mine.waiting)
		if (each.special && frame_now - each.started <= SPECIAL_FRAMES && (!latest || each.started > latest->started))
			latest = &each;
	return latest;
}

/* Damage dealt by the side: the projectile's thrower's where its projectile hit, else the chunk running's (and half
   the one before's, which set it up), and a special's just done */
void credit_dealt(int player, float damage)
{
	side &mine = sides[player];
	pending *thrower = mine.shot_by ? pending_of(mine, mine.shot_by) : nullptr;

	if (thrower && (mine.had_shot || (mine.shot_gone_at >= 0 && frame_now - mine.shot_gone_at <= SHOT_GONE)))
	{
		thrower->credit += damage;
		return;
	}
	if (pending *active = active_of(mine))
		active->credit += damage;
	if (pending *before = previous_of(mine); before && frame_now - before->ended <= SETUP_FRAMES)
		before->credit += damage / 2.0f;
	if (pending *special = latest_special_of(mine))
		special->credit += damage;
}

/* Damage taken by the side: the chunk running's (and half of it the one before's, when it was its recovery), and
   a special's just done */
void debit_taken(int player, float damage)
{
	side &mine = sides[player];

	if (pending *active = active_of(mine))
		active->credit -= damage;
	if (pending *before = previous_of(mine); before && frame_now - before->ended <= RECOVERY_FRAMES)
		before->credit -= damage / 2.0f;
	if (pending *special = latest_special_of(mine))
		special->credit -= damage;
}

/* What each is doing now, against the frame before: an attack guarded is the guard's chunk's gain; a throw and a
   knockdown (a stun that sends it off the floor) the thrower's or hitter's gain and the taker's loss, as damage
   would be */
void credit_events(int player)
{
	side &mine = sides[player];
	const int16_t doing = doing_of(player);

	if (doing == SHADOW_DOING_GUARD_STUN && mine.was_doing != SHADOW_DOING_GUARD_STUN)
		credit_dealt(player, BLOCK_WORTH);
	if (doing == SHADOW_DOING_HELD && mine.was_doing != SHADOW_DOING_HELD)
	{
		credit_dealt(1 - player, THROW_WORTH);
		debit_taken(player, THROW_WORTH);
	}
	if (doing == SHADOW_DOING_HIT_STUN && !mine.knocked && mine.left_floor)
	{
		mine.knocked = true;
		credit_dealt(1 - player, KNOCKDOWN_WORTH);
		debit_taken(player, KNOCKDOWN_WORTH);
	}
	if (!stunned(doing))
		mine.knocked = false;
	mine.was_doing = doing;
}

float outcome(const pending &done)
{
	return SDL_clamp(done.credit / DAMAGE_WORTH, -1.0f, 1.0f);
}

void settle_pending(pending &done, int player)
{
	if (!side_learns[player])
		return;    /* (shadow_side_learning: the side's model left as it was, in memory too) */
	shadow_model &kept = model_of(done.key);
	const float how = outcome(done);

	if (done.index < 0)
	{
		done.made.worth = how;
		shadow_model_add(kept, std::move(done.made));
	}
	else if (done.index < (int)kept.chunks.size())
	{
		chunk &used = kept.chunks[(size_t)done.index];

		used.worth += (how - used.worth) * REVISE;
		if (used.uses < 0xFFFF)
			used.uses++;
	}
	kept.changed = true;
}

/* The chunks whose outcome is known (AFTER_FRAMES past their end) settled */
void settle_due(side &mine)
{
	for (size_t index = 0; index < mine.waiting.size();)
	{
		pending &each = mine.waiting[index];
		const int ended = each.special ? each.started : each.ended;
		/* A projectile this one threw is still in the air, or has just gone: its hit is still to be credited to
		   it, so it is not settled yet. A full screen takes a projectile longer than AFTER_FRAMES to cross, and
		   settling first left the hit credited to whatever chunk happened to be running. SHOT_WAIT bounds the
		   wait, so that a projectile that never resolves cannot hold a chunk open for ever. */
		const bool throwing = mine.shot_by == each.id
			&& (mine.had_shot || (mine.shot_gone_at >= 0 && frame_now - mine.shot_gone_at <= SHOT_GONE))
			&& frame_now - ended < AFTER_FRAMES + SHOT_WAIT;

		if (ended >= 0 && frame_now - ended >= AFTER_FRAMES && !throwing)
		{
			if (mine.shot_by == each.id)
				mine.shot_by = 0;
			settle_pending(each, (int)(&mine - sides));
			mine.waiting.erase(mine.waiting.begin() + (ptrdiff_t)index);
		}
		else
			index++;
	}
}

void settle_all(void)
{
	for (side &each : sides)
	{
		for (pending &done : each.waiting)
			settle_pending(done, (int)(&each - sides));
		each.waiting.clear();
		each.shot_by = 0;
	}
}

/* A chunk begun: waiting on its outcome; its id */
uint32_t begin_pending(side &mine, const std::string &key, chunk &&made, int index, bool special)
{
	pending wait;

	wait.id = pending_next++;
	wait.key = key;
	wait.made = std::move(made);
	wait.index = index;
	wait.started = frame_now;
	wait.ended = special ? frame_now : -1;
	wait.special = special;
	wait.credit = 0.0f;
	const uint32_t id = wait.id;
	mine.waiting.push_back(std::move(wait));
	return id;
}

void end_pending(side &mine, uint32_t id)
{
	if (pending *done = pending_of(mine, id); done && done->ended < 0)
		done->ended = frame_now;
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

/* The move the side is doing followed, frame by frame, from its controls ('pad') and its state: begun as its
   state turns to a normal's or a special's, or as an attack comes out in the air, and named by the last press
   (PRESS_RECENT frames at most before): a special by the game's id for it, a normal by the button and whether it
   was done standing, crouching (the stick down with the press) or in the air. It ends as the state leaves it, an
   air attack's as the side lands. Its phase: starting until its attack is out, then out, then recovering. */
void follow_move(int player, uint16_t pad)
{
	static const uint16_t buttons[6] = { PAD_LP, PAD_MP, PAD_HP, PAD_LK, PAD_MK, PAD_HK };
	const uint16_t kButtons = PAD_LP | PAD_MP | PAD_HP | PAD_LK | PAD_MK | PAD_HK;
	side &mine = sides[player];
	const uint16_t pressed = (uint16_t)(pad & ~mine.last_pad);
	const uint8_t state = ram8(field(player, PLAYER_STATE));
	const bool out = box_out(player);

	mine.last_pad = pad;
	for (int index = 0; index < 6; index++)
		if (pressed & buttons[index])
		{
			mine.press_age[index] = 0;
			mine.press_down[index] = (pad & PAD_DOWN) != 0;
		}
		else
			mine.press_age[index] = SDL_min(mine.press_age[index] + 1, 1000);
	/* (the latest press of those that could have done it, PRESS_RECENT frames at most before) */
	const auto latest = [&](uint16_t could) {
		int found = SHADOW_BUTTON_UNKNOWN;

		for (int index = 0; index < 6; index++)
			if ((could & buttons[index]) && mine.press_age[index] <= PRESS_RECENT
				&& (found == SHADOW_BUTTON_UNKNOWN || mine.press_age[index] < mine.press_age[found]))
				found = index;
		return found;
	};
	const bool air_move = mine.move >= SHADOW_MOVE_NORMAL(SHADOW_STANCE_AIR, 0)
		&& mine.move <= SHADOW_MOVE_NORMAL(SHADOW_STANCE_AIR, SHADOW_BUTTON_UNKNOWN);
	int begun = SHADOW_MOVE_NONE;

	if (state == STATE_SPECIAL && mine.move_state != STATE_SPECIAL)
	{
		move special;
		const bool known = special_of(player, special);

		/* (a special's punches or kicks: the list's entry found is one strength's, its one button) */
		const uint16_t punches = PAD_LP | PAD_MP | PAD_HP, kicks = PAD_LK | PAD_MK | PAD_HK;
		const uint16_t could = !known || !special.buttons ? kButtons : (special.buttons & punches) ? punches : kicks;

		begun = SHADOW_MOVE_SPECIAL(known ? special.id : 0x3F, latest(could));
	}
	else if (state == STATE_NORMAL && mine.move_state != STATE_NORMAL)
	{
		const int button = latest(kButtons);

		begun = SHADOW_MOVE_NORMAL(button != SHADOW_BUTTON_UNKNOWN && mine.press_down[button] ? SHADOW_STANCE_CROUCH
			: SHADOW_STANCE_STAND, button);
	}
	else if (state == STATE_JUMP && out && mine.move == SHADOW_MOVE_NONE)
		begun = SHADOW_MOVE_NORMAL(SHADOW_STANCE_AIR, latest(kButtons));
	mine.move_state = state;
	if (begun != SHADOW_MOVE_NONE)
	{
		mine.move = begun;
		mine.box_seen = false;
	}
	else if (state != STATE_NORMAL && state != STATE_SPECIAL && !(state == STATE_JUMP && air_move))
		mine.move = SHADOW_MOVE_NONE;
	if (mine.move == SHADOW_MOVE_NONE)
		mine.phase = SHADOW_PHASE_NONE;
	else
	{
		mine.box_seen = mine.box_seen || out;
		mine.phase = out ? SHADOW_PHASE_ACTIVE : mine.box_seen ? SHADOW_PHASE_RECOVERY : SHADOW_PHASE_STARTUP;
	}
}

/* The name of the special a chunk's action is, for the character (its first strength's): "" none */
std::string special_name(int player, const chunk &of)
{
	const int id = ram8(field(player, PLAYER_CHARACTER));
	const bool old = ram8(field(player, PLAYER_CHAR_OLD)) != 0, akuma = ram8(field(player, PLAYER_CHAR_AKUMA)) != 0;
	move list[MOVES_MOST];

	if (!of.action || (!akuma && id >= CHARACTERS))
		return "";
	const int count = moves_list(id, old, akuma, list, MOVES_MOST);
	for (int index = 0; index < count; index++)
		if (list[index].id == of.action - 1)
			return list[index].name;
	return "special " + std::to_string(of.action - 1);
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
   directions and six more, thirty at the most, from the first that presses anything */
void learn_special(int player, const std::string &key)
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
	while (!charge && frames > 1 && recent_pad(mine, frames - 1) == 0)
		frames--;
	chunk made = shadow_chunk_none();
	for (int back = frames - 1; back >= 0; back--)
		made.pads.push_back(recent_pad(mine, back));
	/* (decided: as the charge was let go, or as the frames began) */
	const int decided = charge ? frames - 1 - charge : frames - 1;
	made.at = mine.seen[(mine.recent_at - 1 - SDL_max(decided, 0) + 2 * RECENT) % RECENT];
	made.action = (uint8_t)(special.id + 1);
	made.charge = (uint8_t)SDL_min(charge, 255);
	made.super = special.flags & MOVE_SUPER ? 1 : 0;
	begin_pending(mine, key, std::move(made), -1, true);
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

	/* (what it did, for the next chunk's situation, and the steps before it) */
	mine.did3 = mine.did2;
	mine.did2 = mine.did;
	mine.did = shadow_did(mine.cut);
	if (mine.idle >= AWAY_FRAMES && hold && held == 0)
	{
		/* (nobody at the controls: not learnt; the chunk waiting on its outcome is let go) */
		mine.waiting.erase(std::remove_if(mine.waiting.begin(), mine.waiting.end(),
			[](const pending &each) { return !each.special && each.ended < 0; }), mine.waiting.end());
		mine.cut = shadow_chunk_none();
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
	/* (the chunk's pending was begun as it started: its controls go in now, and it is ended) */
	if (pending *active = active_of(mine))
	{
		active->made = std::move(mine.cut);
		active->ended = frame_now;
	}
	mine.cut = shadow_chunk_none();
}

void watch(int player, uint16_t raw, const std::string &key)
{
	side &mine = sides[player];
	const uint16_t pad = turned((uint16_t)(raw & (PAD_STICK | PAD_BUTTONS)), faces_right(player));
	const situation now = situation_of(player);
	const uint8_t state = ram8(field(player, PLAYER_STATE));

	/* (a special started in the frame just run, from the controls kept so far) */
	if (state == STATE_SPECIAL_MOVE && mine.was_state != STATE_SPECIAL_MOVE)
		learn_special(player, key);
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
			if (mine.settle >= (mine.pressed ? SETTLE_PRESSED : SETTLE))
				ends = true;
		}
		if (!ends)
		{
			mine.uniform = mine.uniform && pad == last;
			mine.pressed = mine.pressed || (pad & PAD_BUTTONS) != 0;
			mine.cut.pads.push_back(pad);
			return;
		}
		cut_end(player);
	}
	mine.cutting = true;
	mine.cut = shadow_chunk_none();
	mine.cut.at = now;
	mine.cut.pads.assign(1, pad);
	mine.uniform = true;
	mine.pressed = (pad & PAD_BUTTONS) != 0;
	mine.settle = 0;
	begin_pending(mine, key, shadow_chunk_none(), -1, false);
}

/* ---- the Shadow playing ---- */

/* A chunk that holds a guard as it begins: away from the opponent, nothing pressed. Chunks keep their controls
   turned so that away is PAD_LEFT, whichever way the side faces. */
bool guards_at_first(const chunk &each, bool *low)
{
	const int frames = SDL_min((int)each.pads.size(), WAKE_GUARD_HOLD);

	*low = false;
	if (!frames || each.action)
		return false;
	bool down = true;
	for (int at = 0; at < frames; at++)
	{
		const uint16_t pad = each.pads[(size_t)at];

		if (!(pad & PAD_LEFT) || (pad & PAD_BUTTONS))
			return false;
		down = down && (pad & PAD_DOWN) != 0;
	}
	*low = down;
	return true;
}

/* The chunk for the situation: its model's key and its index; false with none */
bool choose(int player, const situation &now, std::string &key, int &index)
{
	side &mine = sides[player];
	const std::string own = character_name(player), wanted = key_of(mine.profile, player);
	const std::string prefix = mine.profile + "/" + own + "_vs_";
	struct candidate
	{
		float distance, score;
		const std::string *key;
		int index;
	};
	std::vector<candidate> nearest;
	const uint64_t began = SDL_GetPerformanceCounter();
	int of = 0;

	nearest.reserve(NEAREST + 1);
	const bool few = model_of(wanted).chunks.size() < ENOUGH;
	/* (a charge character not charged: a hold that charges is the better for it) */
	int charged = 0;
	if (mine.charges)
		while (charged < CHARGE_WANTED && charged < mine.recent_count && (recent_pad(mine, charged) & mine.charges) != 0)
			charged++;
	const bool wants_charge = mine.charges && charged < CHARGE_WANTED;
	for (auto &[name, kept] : models)
	{
		const bool own_character = !name.compare(0, prefix.size(), prefix);

		if (!own_character && !(mine.borrowing && !name.compare(0, mine.profile.size() + 1, mine.profile + "/")))
			continue;
		const float added = !own_character ? OTHER_CHARACTER : name == wanted ? 0.0f : OTHER_OPPONENT;

		if (own_character && added > 0.0f && !few)
			continue;
		of += (int)kept.chunks.size();
		for (int at = 0; at < (int)kept.chunks.size(); at++)
		{
			const chunk &each = kept.chunks[(size_t)at];

			if (each.super && !now.meter)
				continue;    /* (a super, without the meter for it) */
			if (!own_character && each.action)
				continue;    /* (another character's special is not its) */
			const bool full = (int)nearest.size() >= NEAREST;
			const float d = shadow_distance_under(now, each.at, full ? nearest.back().distance - added : 1e30f) + added;

			if (!full || d < nearest.back().distance)
			{
				/* (its worth as far as it is sure of: the times done and used; and how often the person did it) */
				const float known = (float)each.count + (float)each.uses;
				const float sure = known / (known + SURE_AFTER);
				float score = d - WORTH_WEIGHT * each.worth * sure - COUNT_WEIGHT * std::log1p((float)each.count);
				if (mine.wake_left > 0)
				{
					bool low = false;

					if (guards_at_first(each, &low))
						score -= low ? WAKE_GUARD_BONUS : WAKE_GUARD_BONUS * WAKE_HIGH_SHARE;
				}
				if (wants_charge && !each.action && std::all_of(each.pads.begin(), each.pads.end(),
					[&](uint16_t pad) { return (pad & mine.charges) != 0 && !(pad & PAD_BUTTONS); }))
					score -= CHARGE_BONUS;
				candidate one = { d, score, &name, at };
				auto place = std::upper_bound(nearest.begin(), nearest.end(), one,
					[](const candidate &a, const candidate &b) { return a.distance < b.distance; });
				nearest.insert(place, one);
				if ((int)nearest.size() > NEAREST)
					nearest.pop_back();
			}
		}
	}
	mine.chose_of = of;
	mine.chose_near = (int)nearest.size();
	mine.chose_us = (double)(SDL_GetPerformanceCounter() - began) * 1e6 / (double)SDL_GetPerformanceFrequency();
	if (nearest.empty())
		return false;
	std::sort(nearest.begin(), nearest.end(), [](const candidate &a, const candidate &b) { return a.score < b.score; });
	size_t pick = 0;
	if (nearest.size() > 1 && (int)(random_numbers() % 100) < mine.surprise)
		pick = 1 + random_numbers() % (nearest.size() - 1);
	key = *nearest[pick].key;
	index = nearest[pick].index;
	mine.chose_distance = nearest[pick].distance;
	mine.chose_worth = model_of(key).chunks[(size_t)index].worth;
	return true;
}

/* With nothing learnt: back held while the opponent attacks (or its projectile comes on), standing otherwise */
uint16_t fallback(const side &mine, const situation &now)
{
	const bool threat = now.opponent_doing == SHADOW_DOING_ATTACK
		|| (now.shot != SHADOW_NONE_NEAR && now.shot > 0 && now.shot < 0xE0);

	if (threat)
		return (uint16_t)(PAD_LEFT | (now.attack == SHADOW_ATTACK_AIR ? 0 : PAD_DOWN));
	return mine.charges ? (uint16_t)(PAD_LEFT | PAD_DOWN) : 0;    /* (a charge character keeps its charge) */
}

/* The chunk being played let go (its outcome still waited on), and what it did kept */
void stop_playing(side &mine)
{
	if (!mine.playing)
		return;
	mine.playing = false;
	const shadow_model &kept = model_of(mine.playing_key);
	if (mine.playing_index < (int)kept.chunks.size())
	{
		mine.did3 = mine.did2;
		mine.did2 = mine.did;
		mine.did = shadow_did(kept.chunks[(size_t)mine.playing_index]);
	}
	end_pending(mine, mine.playing_pending);
}

void play(int player)
{
	side &mine = sides[player];
	const situation now = situation_of(player, mine.reaction);
	const uint8_t state = ram8(field(player, PLAYER_STATE));
	uint16_t pad = 0;

	/* (a special it started in the frame just run, counted for the round's log) */
	if (state == STATE_SPECIAL_MOVE && mine.play_state != STATE_SPECIAL_MOVE)
	{
		move special;

		mine.done_specials[special_of(player, special) ? special.name : "(unknown special)"]++;
	}
	mine.play_state = state;

	/* Getting up: the last frames of a stun whose end is in sight, and a moment after any stun, are when a guard
	   is the default. A stun whose length is not known is caught as it ends. */
	if (stunned(now.doing))
		mine.wake_left = now.stun_left != SHADOW_UNKNOWN && now.stun_left <= WAKE_CHOOSE ? WAKE_BIAS_FRAMES
			: mine.wake_left;
	else if (mine.was_stunned)
		mine.wake_left = WAKE_BIAS_FRAMES;
	else if (mine.wake_left > 0)
		mine.wake_left--;
	mine.was_stunned = stunned(now.doing);

	/* (a stun nearing its end: chosen again once, so that a reversal recorded there may be chosen) */
	if (!stunned(now.doing))
		mine.rechose_for_wake = false;
	if (mine.playing)
	{
		const shadow_model &kept = model_of(mine.playing_key);
		const bool gone = mine.playing_index >= (int)kept.chunks.size()
			|| mine.played >= (int)kept.chunks[(size_t)mine.playing_index].pads.size();
		bool again = gone || (stunned(now.doing) && !stunned(mine.played_from.doing));

		if (!again && stunned(now.doing) && !mine.rechose_for_wake && now.stun_left != SHADOW_UNKNOWN
			&& now.stun_left <= WAKE_CHOOSE)
		{
			again = true;
			mine.rechose_for_wake = true;
		}

		if (!gone && !again)
		{
			const chunk &playing = kept.chunks[(size_t)mine.playing_index];
			const bool uniform = std::all_of(playing.pads.begin(), playing.pads.end(),
				[&](uint16_t each) { return each == playing.pads[0]; });
			const bool opponent_changed = now.opponent_doing != mine.played_from.opponent_doing
				|| now.attack != mine.played_from.attack || now.opponent_down != mine.played_from.opponent_down
				|| now.opponent_dizzy != mine.played_from.opponent_dizzy
				|| now.opponent_move != mine.played_from.opponent_move
				|| now.opponent_phase != mine.played_from.opponent_phase;

			/* (a hold: as the opponent's doing changes, or the distance by a step; a burst: at a frame of its own
			   that presses nothing, as the opponent comes to attack or jump) */
			if (uniform)
				again = opponent_changed || SDL_abs(now.gap - mine.played_from.gap) >= GAP_STEP;
			else if (playing.pads[(size_t)mine.played] == 0 && opponent_changed)
				again = now.opponent_doing == SHADOW_DOING_ATTACK || now.opponent_doing == SHADOW_DOING_AIR;
		}
		if (again)
			stop_playing(mine);
	}
	if (!mine.playing)
	{
		std::string key;
		int index;

		if (choose(player, now, key, index))
		{
			const chunk &chosen = model_of(key).chunks[(size_t)index];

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
			mine.played_from = now;
			mine.playing_pending = begin_pending(mine, key, shadow_chunk_none(), index, false);
			/* (a chunk recorded in a stun with that many frames left: waited for, so that it ends as the stun does,
			   the chunk's first controls held meanwhile) */
			mine.delay = 0;
			if (stunned(now.doing) && stunned(chosen.at.doing) && now.stun_left != SHADOW_UNKNOWN
				&& chosen.at.stun_left != SHADOW_UNKNOWN && now.stun_left > chosen.at.stun_left)
				mine.delay = now.stun_left - chosen.at.stun_left;
			/* (rechose_for_wake is not set here: it marks that the one choice near the stun's end has been
			   made, and setting it at every choice made during a stun left that choice never to be made) */
		}
	}
	if (mine.playing && mine.delay > 0)
	{
		mine.delay--;
		pad = model_of(mine.playing_key).chunks[(size_t)mine.playing_index].pads[(size_t)mine.played];
	}
	else if (mine.playing)
		pad = model_of(mine.playing_key).chunks[(size_t)mine.playing_index].pads[(size_t)mine.played++];
	else
		pad = fallback(mine, now);
	remember(mine, pad, now);
	pad_write(player, (uint16_t)((pad_read(player) & (PAD_START | PAD_COIN)) | turned(pad, faces_right(player))));
}

/* ---- the character choice ---- */

std::string plays_profile(int player);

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

/* A character the profile has learnt with, at random (any, while it knows none) */
int pick_character(const std::string &profile)
{
	std::vector<int> known;
	std::error_code error;

	for (const auto &entry : std::filesystem::directory_iterator(path_of(profile_folder(profile)), error))
	{
		const std::string text = text_of(entry.path().filename());

		for (int each = 0; each < CHARACTERS; each++)
			if (!text.compare(0, strlen(character_names[each]) + 4, std::string(character_names[each]) + "_vs_"))
				known.push_back(each);
	}
	if (known.empty())
		return (int)(random_numbers() % CHARACTERS);
	return known[random_numbers() % known.size()];
}

/* The four directions each character's old version is asked for with, then a punch: the game's own code
   (src/scenes/select.cpp, select::old_code_step). Each one's taps bring the cursor back to its own place. */
static const uint16_t old_code_taps[CHARACTERS][4] = {
	{ PAD_RIGHT, PAD_RIGHT, PAD_RIGHT, PAD_LEFT }, { PAD_UP, PAD_UP, PAD_UP, PAD_DOWN },
	{ PAD_RIGHT, PAD_LEFT, PAD_LEFT, PAD_LEFT },   { PAD_UP, PAD_DOWN, PAD_DOWN, PAD_DOWN },
	{ PAD_LEFT, PAD_LEFT, PAD_LEFT, PAD_RIGHT },   { PAD_DOWN, PAD_DOWN, PAD_DOWN, PAD_UP },
	{ PAD_LEFT, PAD_RIGHT, PAD_RIGHT, PAD_RIGHT }, { PAD_DOWN, PAD_UP, PAD_UP, PAD_UP },
	{ PAD_DOWN, PAD_UP, PAD_UP, PAD_DOWN },        { PAD_UP, PAD_DOWN, PAD_DOWN, PAD_UP },
	{ PAD_RIGHT, PAD_LEFT, PAD_LEFT, PAD_RIGHT },  { PAD_LEFT, PAD_RIGHT, PAD_RIGHT, PAD_LEFT },
	{ PAD_UP, PAD_UP, PAD_DOWN, PAD_DOWN },        { PAD_RIGHT, PAD_RIGHT, PAD_LEFT, PAD_LEFT },
	{ PAD_LEFT, PAD_LEFT, PAD_RIGHT, PAD_RIGHT },  { PAD_DOWN, PAD_DOWN, PAD_UP, PAD_UP },
};

/* Whether the side's cursor is where the wanted character is chosen from: Akuma has a place of his own
   (akuma_choice.h), and an old version is chosen from the character's own place */
static bool cursor_arrived(int player, int character, bool akuma)
{
	if (akuma)
		return akuma_choice_armed(player);
	return ram8(field(player, PLAYER_CHARACTER)) == character && !akuma_choice_armed(player);
}

/* The side's cursor worked toward the character wanted and the choice made: stepped right (and down a row every
   ninth step) until it is there, an old version's code tapped out first, then Light Punch. A press every
   CHOOSE_PERIOD frames, so that each tap is a press with nothing held the frame before, as the code wants. */
static void choose_toward(int player, int character, bool old, bool akuma)
{
	side &mine = sides[player];
	uint16_t pad = 0;

	if (mine.choose_frames++ % CHOOSE_PERIOD)
	{
		pad_write(player, 0);
		return;
	}
	if (!cursor_arrived(player, character, akuma))
	{
		mine.code_step = 0;
		pad = ++mine.steps % 9 == 0 ? PAD_DOWN : PAD_RIGHT;
	}
	else if (old && !akuma && character >= 0 && character < CHARACTERS && mine.code_step < 4)
		pad = old_code_taps[character][mine.code_step++];
	else
		pad = PAD_LP;
	pad_write(player, pad);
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
		mine.profile = plays_profile(player);
		mine.target = pick_character(mine.profile);
		mine.steps = 0;
		mine.choose_frames = 0;
		mine.code_step = 0;
	}
	choose_toward(player, mine.target, false, false);
}

/* A Shadow Battle's choosing: the model's own character for the Shadow and the character it was learnt against
   for the person, each side's cursor worked for it, so that the fight is the one the model is of */
void choose_battle(void)
{
	for (int player = 0; player < 2; player++)
	{
		/* (player 1 plays the side player 2's model was learnt against, or its own model's character where that
		   side is a Shadow too) */
		const bool shadow = player == 1;
		const shadow_model_item &of = shadow ? battle : battle_one;
		const bool own = shadow || battle_one_set;
		const int character = own ? of.character : battle.against;
		const bool old = (own ? of.old : battle.against_old) != 0;
		const bool akuma = (own ? of.akuma : battle.against_akuma) != 0;

		if (!selecting() || ram8(field(player, PLAYER_SELECT_CHOSEN)))
		{
			sides[player].code_step = 0;
			sides[player].choose_frames = 0;
			if (selecting())
				pad_write(player, 0);
			continue;
		}
		choose_toward(player, character, old, akuma);
	}
}

/* ---- a frame ---- */

/* The profile each Shadow side plays by: player 1's its own, player 2's the one named to play against (its own
   where none is) */
std::string plays_profile(int player)
{
	if (player == 1 && battle_set)
		return battle.profile;
	if (player == 0 && battle_one_set)
		return battle_one.profile;
	return own_profile();
}

/* The round's end: what was being watched finished, and the models written */
void round_over(void)
{
	for (int player = 0; player < 2; player++)
	{
		cut_end(player);
		stop_playing(sides[player]);
	}
	settle_all();
	save_models();
	for (int player = 0; player < 2; player++)
	{
		side &mine = sides[player];

		if (mine.done_specials.empty())
			continue;
		std::string text;
		for (const auto &[name, count] : mine.done_specials)
			text += (text.empty() ? "" : ", ") + name + " x" + std::to_string(count);
		fprintf(stderr, "shadow: player %d's Shadow did: %s\n", player + 1, text.c_str());
		mine.done_specials.clear();
	}
	if (timing.frames)
		fprintf(stderr, "shadow: %d frames, %.0f us a frame on average, %.0f us at most\n", timing.frames,
			timing.us / timing.frames, timing.most_us);
	timing.frames = 0;
	timing.us = timing.most_us = 0.0;
	was_matching = false;
}

/* The frame: the sides the Shadow plays, the sides watched, and each side's controls for the frame to come (the
   Shadow's are written over its side's) */
void tick(const bool shadow[2], const bool watched[2], const uint16_t pads[2])
{

	if (!seeded)
	{
		const char *seed = getenv("SSF2T_SHADOW_SEED");
		random_numbers.seed(seed ? (unsigned)atoi(seed) : (unsigned)SDL_GetPerformanceCounter());
		seeded = true;
	}
	load_stuns();
	if (!matching())
	{
		if (was_matching)
			round_over();
		return;
	}
	if (!was_matching)
	{
		for (int player = 0; player < 2; player++)
			if (character_name(player).empty())
				return;    /* (not a match the models can be named for) */
		was_matching = true;
		frame_now = 0;
		decided_stale = ram8(RAM_ROUND_DECIDED) != 0;
		for (int player = 0; player < 2; player++)
		{
			side &mine = sides[player];

			mine.last_life = (int16_t)ram16(field(player, PLAYER_LIFE));
			mine.last_x = x_of(player);
			mine.history_at = 0;
			mine.recent_count = 0;
			mine.was_state = 0;
			mine.did = mine.did2 = mine.did3 = SHADOW_DID_UNKNOWN;
			mine.was_doing = SHADOW_DOING_OTHER;
			mine.knocked = false;
			mine.left_floor = false;
			mine.move = SHADOW_MOVE_NONE;
			mine.phase = SHADOW_PHASE_NONE;
			mine.box_seen = false;
			mine.move_state = 0;
			mine.last_pad = 0;
			for (int index = 0; index < 6; index++)
			{
				mine.press_age[index] = 1000;
				mine.press_down[index] = false;
			}
			for (int &each : mine.shot_was)
				each = NO_SHOT;
			mine.shot_was_at = 0;
			mine.stun_key = 0;
			mine.shot_by = 0;
			mine.shot_gone_at = -1;
			mine.had_shot = 0;
			mine.profile = plays_profile(player);
			profile_settings(mine.profile, &mine.reaction, &mine.surprise);
			mine.delay = 0;
			mine.rechose_for_wake = false;
			mine.play_state = 0;
			mine.done_specials.clear();
			mine.charges = 0;
			mine.borrowing = false;
			for (situation &each : mine.history)
				each = own_part(player);
			if (shadow[player])
			{
				/* (its character's charge moves, which it keeps charged; and with nothing of its own character's,
				   the profile's other characters' chunks, far off) */
				move list[MOVES_MOST];
				const int id = ram8(field(player, PLAYER_CHARACTER));
				const int count = moves_list(id, ram8(field(player, PLAYER_CHAR_OLD)) != 0,
					ram8(field(player, PLAYER_CHAR_AKUMA)) != 0, list, MOVES_MOST);

				for (int index = 0; index < count; index++)
					mine.charges |= charge_stick(list[index]);
				load_character(mine.profile, character_name(player));
				const std::string prefix = mine.profile + "/" + character_name(player) + "_vs_";
				bool any = false;
				for (const auto &[name, kept] : models)
					any = any || (!name.compare(0, prefix.size(), prefix) && !kept.chunks.empty());
				if (!any)
				{
					mine.borrowing = true;
					load_profile(mine.profile);
					fprintf(stderr, "shadow: nothing learnt with %s: the profile's other characters' play borrowed\n",
						character_name(player).c_str());
				}
			}
			if (shadow[player] || watched[player])
				fprintf(stderr, "shadow: %s %s (%zu situations against this opponent)\n",
					key_of(shadow[player] ? mine.profile : learning_profile(player), player).c_str(),
					shadow[player] ? "played by the Shadow" : "watched",
					model_of(key_of(shadow[player] ? mine.profile : learning_profile(player), player)).chunks.size());
		}
	}
	frame_now++;
	/* the damage each has dealt and taken (to whichever chunk it is), each one's projectile, its stun, and what
	   each is, for the other's lagged view */
	for (int player = 0; player < 2; player++)
	{
		side &mine = sides[player];
		const int life = (int16_t)ram16(field(player, PLAYER_LIFE));
		const int16_t shot = (ram16(field(player, PLAYER_PROJECTILE)) || ram16(field(player, PLAYER_PROJECTILE_2))) ? 1 : 0;

		if (shot && !mine.had_shot)
		{
			const pending *special = latest_special_of(mine);
			const pending *active = active_of(mine);

			mine.shot_by = special && frame_now - special->started <= 10 ? special->id : active ? active->id : 0;
		}
		else if (!shot && mine.had_shot)
			mine.shot_gone_at = frame_now;
		mine.had_shot = shot;
		if (life < mine.last_life)
		{
			debit_taken(player, (float)(mine.last_life - life));
			credit_dealt(1 - player, (float)(mine.last_life - life));
		}
		mine.last_life = life;
		follow_stun(player);
		follow_move(player, pads[player]);
		credit_events(player);
	}
	for (int player = 0; player < 2; player++)
	{
		side &mine = sides[player];

		mine.history_at = (mine.history_at + 1) % (LAG_MOST + 1);
		mine.history[mine.history_at] = own_part(player);
		settle_due(mine);
	}
	/* (the round decided, the loser still falling: nothing more is played or learnt; what was is settled. The
	   game's flag, unless it was set already as the round began; a life below nothing besides: at nothing a player
	   still stands, on the last pixel of the bar) */
	if (!ram8(RAM_ROUND_DECIDED))
		decided_stale = false;
	const bool decided = (ram8(RAM_ROUND_DECIDED) && !decided_stale)
		|| (int16_t)ram16(field(0, PLAYER_LIFE)) < 0 || (int16_t)ram16(field(1, PLAYER_LIFE)) < 0;
	if (decided)
	{
		for (int player = 0; player < 2; player++)
		{
			side &mine = sides[player];

			if (shadow[player])
			{
				stop_playing(mine);
				pad_write(player, (uint16_t)(pad_read(player) & (PAD_START | PAD_COIN)));
			}
			else if (watched[player])
				cut_end(player);
		}
		return;
	}
	for (int player = 0; player < 2; player++)
		if (shadow[player])
			play(player);
		else if (watched[player])
			watch(player, pads[player], key_of(learning_profile(player), player));
	/* Where it was last, for its own speed next frame. This comes after the playing and the watching, not with
	   the history above: moved before them, every situation a chunk was learnt from or chosen by was taken with
	   the side's own speed already subtracted from itself, which is to say nought, in every model ever written. */
	for (int player = 0; player < 2; player++)
	{
		side &mine = sides[player];

		mine.last_x = x_of(player);
		mine.shot_was[mine.shot_was_at] = shot_x_of(player);
		mine.shot_was_at = (mine.shot_was_at + 1) % SHADOW_SHOT_FRAMES;
	}
}

/* 'tick', its time counted */
void timed_tick(const bool shadow[2], const bool watched[2], const uint16_t pads[2])
{
	const uint64_t began = SDL_GetPerformanceCounter();

	tick(shadow, watched, pads);
	if (was_matching)
	{
		const double us = (double)(SDL_GetPerformanceCounter() - began) * 1e6 / (double)SDL_GetPerformanceFrequency();

		timing.frames++;
		timing.us += us;
		timing.most_us = SDL_max(timing.most_us, us);
	}
}

} // namespace

void shadow_force(int choice)
{
	forced = choice;
}

int shadow_choice(void)
{
	/* VS Mode is between people: the Shadow plays a side of it only where a Shadow Battle asked for that fight
	   (shadow_battle.h), or where the window was told to for a test (--shadow). It still watches and learns from
	   whoever is playing, as it does in Arcade Mode. */
	if (battle_set)
		return battle_one_set ? SHADOW_BOTH : SHADOW_PLAYER2;
	return forced >= 0 ? forced : SHADOW_OFF;
}

void shadow_learning(bool on)
{
	learning = on;
}

void shadow_side_learning(int player, bool on)
{
	side_learns[player & 1] = on;
}

int shadow_seen_move(int player, int *phase)
{
	if (phase)
		*phase = sides[player & 1].phase;
	return sides[player & 1].move;
}

void shadow_force_learn(int side)
{
	forced_learn = side;
}

void shadow_force_profile(const char *name)
{
	forced_profile = name ? name : "";
}

/* (a capture's line: the globals and the two inputs, then each player's fields, all decimal, the three parted by
   '|'. A capture of the second kind has one more field a player, whether it is dizzy) */
#define CAPTURE_GLOBALS 10
#define CAPTURE_PLAYER_FIELDS 21
#define CAPTURE_PLAYER_FIELDS_2 22
#define CAPTURE_SHOT_OBJECT 0xF000u    /* the work RAM the capture's projectiles are put at (an object's x at +6) */

/* A capture's input word (the game's own, p1_input: the kicks at 0x100, 0x200 and 0x400, Start at 0x800) as the
   board's controls word (board_io.h's PAD_*: the kicks at 0x80, 0x100 and 0x200, Start at 0x400) */
static uint16_t pad_of_capture(long word)
{
	return (uint16_t)((word & 0x7F) | ((word & 0x100) ? PAD_LK : 0) | ((word & 0x200) ? PAD_MK : 0)
		| ((word & 0x400) ? PAD_HK : 0) | ((word & 0x800) ? PAD_START : 0));
}

bool shadow_learn_capture(const char *path, int learn, char *problem, int size)
{
	std::ifstream in(path_of(path));
	std::string line;
	long steps = 0, matches = 0;

	if (!in)
	{
		snprintf(problem, (size_t)size, "cannot be opened");
		return false;
	}
	capturing = true;
	/* (the capture's players, each side learnt into a profile of their name, unless --profile names one) */
	learn_profile[0] = learn_profile[1] = forced_profile;
	while (std::getline(in, line))
	{
		if (line.compare(0, 11, "# players: ") == 0 && forced_profile.empty())
		{
			const std::string both = line.substr(11);
			const size_t vs = both.find(" vs ");
			const std::string names[2] = { both.substr(0, vs), vs == std::string::npos ? "" : both.substr(vs + 4) };

			for (int player = 0; player < 2; player++)
			{
				const std::string name = profile_of_player(names[player]);

				if (!name.empty() && name.size() < SHADOW_PROFILE_SIZE)
					learn_profile[player] = name;
			}
			fprintf(stderr, "shadow: capture of %s: player 1 learnt into the profile %s, player 2 into %s\n",
				both.c_str(), learning_profile(0).c_str(), learning_profile(1).c_str());
			continue;
		}
		if (line.empty() || line[0] == '#')
			continue;
		/* (each part's numbers: a part cut short, the end of the file as it was written, is passed over) */
		long values[CAPTURE_GLOBALS + 2 * CAPTURE_PLAYER_FIELDS_2];
		int counts[3] = { 0, 0, 0 };
		const char *at = line.c_str();

		for (int part = 0; part < 3; part++)
		{
			const int room = part == 0 ? CAPTURE_GLOBALS : CAPTURE_PLAYER_FIELDS_2;
			long *into = values + (part == 0 ? 0 : CAPTURE_GLOBALS + (part - 1) * CAPTURE_PLAYER_FIELDS_2);

			while (*at && *at != '|')
			{
				char *end;

				while (*at == ' ')
					at++;
				if (!*at || *at == '|')
					break;
				const long value = strtol(at, &end, 10);
				if (end == at)
					break;
				if (counts[part] < room)
					into[counts[part]] = value;
				counts[part]++;
				at = end;
			}
			if (*at == '|')
				at++;
		}
		if (counts[0] != CAPTURE_GLOBALS || counts[1] != counts[2]
			|| (counts[1] != CAPTURE_PLAYER_FIELDS && counts[1] != CAPTURE_PLAYER_FIELDS_2))
			continue;
		capture_dizzy_known = counts[1] == CAPTURE_PLAYER_FIELDS_2;
		/* the globals into the work RAM as the game would have them */
		set_ram8(0xFF801Du, (uint8_t)values[0]);
		set_ram16(RAM_CURR_GAMESTATE, (uint16_t)values[1]);
		set_ram16(RAM_SCENE, (uint16_t)values[2]);
		set_ram8(RAM_PLAYERS_IN_PLAY, (uint8_t)values[3]);
		set_ram8(RAM_ROUND_DECIDED, (uint8_t)values[4]);
		set_ram16(RAM_SCREEN_X, (uint16_t)values[5]);
		set_ram16(RAM_STAGE_NUMBER, (uint16_t)values[6]);
		set_ram8(RAM_SELECT_STATE, (uint8_t)values[7]);
		const uint16_t pads[2] = { pad_of_capture(values[8]), pad_of_capture(values[9]) };
		for (int player = 0; player < 2; player++)
		{
			const long *v = values + CAPTURE_GLOBALS + player * CAPTURE_PLAYER_FIELDS_2;
			const uint32_t base = RAM_PLAYER(player);
			const int character = (int)v[11], old = (int)v[12], akuma = (int)v[13];

			set_ram8(base + PLAYER_STATE, (uint8_t)v[0]);
			set_ram16(base + PLAYER_X, (uint16_t)v[1]);
			set_ram16(base + PLAYER_Y, (uint16_t)v[2]);
			set_ram8(base + PLAYER_FACING, (uint8_t)v[3]);
			set_ram8(base + PLAYER_FACING_LATCH, (uint8_t)v[4]);
			set_ram16(base + PLAYER_LIFE, (uint16_t)v[5]);
			set_ram8(base + PLAYER_REACTION, (uint8_t)v[6]);
			set_ram8(base + PLAYER_HITFREEZE, (uint8_t)v[7]);
			/* (its projectile: an object of the capture's own in the work RAM, its x where the game keeps one's) */
			const uint16_t object = v[8] ? (uint16_t)(CAPTURE_SHOT_OBJECT + 0x100u * (uint32_t)player) : 0;
			set_ram16(base + PLAYER_PROJECTILE, object);
			set_ram16(base + PLAYER_PROJECTILE_2, 0);
			if (object)
				set_ram16(0xFF0000u | object | OBJECT_X, (uint16_t)v[9]);
			set_ram8(base + PLAYER_SPECIAL_METER, (uint8_t)v[10]);
			set_ram8(base + PLAYER_CHARACTER, (uint8_t)character);
			set_ram8(base + PLAYER_CHAR_OLD, (uint8_t)old);
			set_ram8(base + PLAYER_CHAR_AKUMA, (uint8_t)akuma);
			set_ram8(base + PLAYER_SELECT_CHOSEN, (uint8_t)v[14]);
			if (akuma)
				set_ram8(base + AKUMA_SPECIAL_FIELD, (uint8_t)v[15]);
			else if (character >= 0 && character < CHARACTERS)
				set_ram8(base + (old ? old_special_field[character] : special_field[character]), (uint8_t)v[15]);
			capture_attack[player].out = v[16] != 0;
			capture_attack[player].bottom = (int)v[17];
			capture_attack[player].top = (int)v[18];
			set_ram8(base + PLAYER_STATE_PHASE, (uint8_t)v[19]);
			set_ram8(base + 0x381u, (uint8_t)v[20]);
			set_ram8(base + PLAYER_DIZZY, capture_dizzy_known ? (uint8_t)v[21] : 0);
			set_ram32(base + PLAYER_ANIM_PTR, 0);
		}
		if (!was_matching && matching())
			matches++;
		shadow_replay_frame(learn, pads[0], pads[1]);
		steps++;
	}
	shadow_stop();
	capturing = false;
	capture_dizzy_known = false;
	learn_profile[0] = learn_profile[1] = "";
	fprintf(stderr, "shadow: capture %s: %ld steps, %ld rounds learnt from\n", path, steps, matches);
	return true;
}

void shadow_capture_head(char *out, int size, const char *player1, const char *player2)
{
	snprintf(out, (size_t)size, "# players: %s vs %s\n# shadow capture 2: frame gamestate scene in_play round_decided "
		"screen_x stage select_state input1 input2 | state x y facing facing_latch life reaction hitfreeze shot shot_x "
		"meter character old akuma chosen special attack_out box_bottom box_top phase index dizzy (x2)\n",
		player1, player2);
}

void shadow_capture_line(char *out, int size)
{
	char sides[2][192];

	for (int player = 0; player < 2; player++)
	{
		const int id = ram8(field(player, PLAYER_CHARACTER));
		const bool old = ram8(field(player, PLAYER_CHAR_OLD)) != 0, akuma = ram8(field(player, PLAYER_CHAR_AKUMA)) != 0;
		const int special = akuma ? ram8(field(player, AKUMA_SPECIAL_FIELD))
			: id < CHARACTERS ? ram8(field(player, old ? old_special_field[id] : special_field[id])) : 0;
		const int shot = shot_x_of(player);
		int bottom = 0, top = 0;

		if (!aids_attack_box(player, &bottom, &top))
			bottom = top = 0;
		snprintf(sides[player], sizeof(sides[player]), "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
			ram8(field(player, PLAYER_STATE)), x_of(player), y_of(player), ram8(field(player, PLAYER_FACING)),
			ram8(field(player, PLAYER_FACING_LATCH)), (int16_t)ram16(field(player, PLAYER_LIFE)),
			ram8(field(player, PLAYER_REACTION)), ram8(field(player, PLAYER_HITFREEZE)), shot == NO_SHOT ? 0 : 1,
			shot == NO_SHOT ? 0 : shot, ram8(field(player, PLAYER_SPECIAL_METER)), id, old ? 1 : 0, akuma ? 1 : 0,
			ram8(field(player, PLAYER_SELECT_CHOSEN)), special, box_out(player) ? 1 : 0, bottom, top,
			ram8(field(player, PLAYER_STATE_PHASE)), ram8(field(player, 0x381u)), ram8(field(player, PLAYER_DIZZY)));
	}
	snprintf(out, (size_t)size, "%d %d %d %d %d %d %d %d %d %d | %s | %s", ram8(0xFF801Du), ram16(RAM_CURR_GAMESTATE),
		ram16(RAM_SCENE), ram8(RAM_PLAYERS_IN_PLAY), ram8(RAM_ROUND_DECIDED), (int16_t)ram16(RAM_SCREEN_X),
		ram16(RAM_STAGE_NUMBER), ram8(RAM_SELECT_STATE), ram16(0xFF8086u), ram16(0xFF808Au), sides[0], sides[1]);
}

int shadow_forced_learn(void)
{
	return forced_learn;
}

void shadow_frame(bool versus)
{
	const int choice = versus ? shadow_choice() : SHADOW_OFF;
	const bool shadow[2] = { choice == SHADOW_BOTH, choice != SHADOW_OFF };
	const uint8_t in_play = ram8(RAM_PLAYERS_IN_PLAY);
	const bool watched[2] = { learning && !shadow[0] && (in_play & 1) != 0, learning && !shadow[1] && (in_play & 2) != 0 };
	const uint16_t pads[2] = { pad_read(0), pad_read(1) };

	if (battle_set && versus)
		choose_battle();
	else if (choice == SHADOW_PLAYER2)
		choose_both();
	else if (choice == SHADOW_BOTH)
		for (int player = 0; player < 2; player++)
			choose_alone(player);
	timed_tick(shadow, watched, pads);
}

void shadow_replay_frame(int learn, uint16_t pad1, uint16_t pad2)
{
	const bool shadow[2] = { false, false };
	const uint8_t in_play = ram8(RAM_PLAYERS_IN_PLAY);
	const bool watched[2] = { (learn & 1) != 0 && (in_play & 1) != 0, (learn & 2) != 0 && (in_play & 2) != 0 };
	const uint16_t pads[2] = { pad1, pad2 };

	timed_tick(shadow, watched, pads);
}

void shadow_stop(void)
{
	neural_record_close();
	if (was_matching)
		round_over();
	else
	{
		settle_all();
		save_models();
	}
	for (side &each : sides)
		each.target = -1;
}

void shadow_draw(SDL_Rect place)
{
	static const SDL_Color bright = { 255, 255, 255, 255 }, dim = { 180, 180, 180, 255 };
	static const char *const doing_names[] = { "STAND", "CROUCH", "GUARD", "AIR", "MOVE", "ATTACK", "GUARD STUN",
		"HIT STUN", "HELD", "OTHER" };
	static const char *const attack_names[] = { "", " LOW", " MID", " AIR" };
	static const char *const did_names[] = { "?", "NOTHING", "WALK IN", "WALK OUT", "CROUCH", "JUMP", "ATTACK", "SPECIAL" };

	if (!port_settings.shadow_readout || !was_matching || !frontend_font.sheet)
		return;
	for (int player = 0; player < 2; player++)
	{
		const side &mine = sides[player];
		char lines[5][128];
		int count = 0;

		if (!(shadow_choice() == SHADOW_BOTH || (shadow_choice() == SHADOW_PLAYER2 && player == 1)) || mine.profile.empty())
			continue;
		snprintf(lines[count++], sizeof(lines[0]), "SHADOW %s", key_of(mine.profile, player).c_str());
		if (mine.playing && mine.playing_index < (int)model_of(mine.playing_key).chunks.size())
		{
			const chunk &playing = model_of(mine.playing_key).chunks[(size_t)mine.playing_index];
			const std::string name = special_name(player, playing);
			const bool uniform = std::all_of(playing.pads.begin(), playing.pads.end(),
				[&](uint16_t each) { return each == playing.pads[0]; });

			snprintf(lines[count++], sizeof(lines[0]), "#%d D%.1f W%+.2f N%u U%u  %s %d/%dF", mine.playing_index,
				mine.chose_distance, mine.chose_worth, playing.count, playing.uses,
				!name.empty() ? name.c_str() : uniform ? "HOLD" : "BURST", mine.played, (int)playing.pads.size());
		}
		else
			snprintf(lines[count++], sizeof(lines[0]), "NOTHING LEARNT: GUARDING");
		const situation &from = mine.played_from;
		snprintf(lines[count++], sizeof(lines[0]), "%s G%d S%d | %s%s S%d | STUN %d | %s | SHOT %d/%d %d/%d",
			doing_names[SDL_clamp(from.doing, 0, 9)], from.gap, from.speed, doing_names[SDL_clamp(from.opponent_doing, 0, 9)],
			attack_names[SDL_clamp(from.attack, 0, 3)], from.opponent_speed, from.stun_left, did_names[SDL_clamp(from.did, 0, 7)],
			from.own_shot_at, from.own_shot_speed, from.shot, from.shot_speed);
		snprintf(lines[count++], sizeof(lines[0]), "WALL %d%s%s M%d.%d SUPER %d | WALL %d%s%s M%d.%d SUPER %d",
			from.wall, from.down == 1 ? " DOWN" : "", from.dizzy == 1 ? " DIZZY" : "", from.move, from.phase,
			from.meter_level, from.opponent_wall, from.opponent_down == 1 ? " DOWN" : "",
			from.opponent_dizzy == 1 ? " DIZZY" : "", from.opponent_move, from.opponent_phase, from.opponent_meter_level);
		snprintf(lines[count++], sizeof(lines[0]), "%d OF %d IN %.0f US, %.0f US A FRAME", mine.chose_near, mine.chose_of,
			mine.chose_us, timing.frames ? timing.us / timing.frames : 0.0);
		for (int line = 0; line < count; line++)
		{
			const int width = letters_width(&frontend_font, lines[line], 1);
			const int x = player == 0 ? place.x + 8 : place.x + place.w - width - 8;
			const int y = place.y + place.h / 5 + (player * 6 + line) * (LETTERS_CELL + 2);
			const SDL_Rect band = { x - 4, y - 1, width + 8, LETTERS_CELL + 2 };
			const SDL_Color shade = { 0, 0, 0, 150 };

			display_fill(band, shade);
			letters_draw_at(&frontend_font, lines[line], x, y, 1, line == 0 ? bright : dim);
		}
	}
}

/* A model's file name as the two sides it is of ("ryu_old_vs_ken", "akuma_vs_cammy"): false where it is not one */
static bool sides_of_model(const std::string &text, shadow_model_item &item)
{
	const size_t at = text.find("_vs_");

	if (at == std::string::npos)
		return false;
	const std::string halves[2] = { text.substr(0, at), text.substr(at + 4) };
	int characters[2], olds[2], akumas[2];
	for (int half = 0; half < 2; half++)
	{
		std::string name = halves[half];
		olds[half] = 0;
		akumas[half] = 0;
		if (name.size() > 4 && !name.compare(name.size() - 4, 4, "_old"))
		{
			olds[half] = 1;
			name = name.substr(0, name.size() - 4);
		}
		if (name == "akuma")
		{
			akumas[half] = 1;
			characters[half] = 0;
			continue;
		}
		characters[half] = -1;
		for (int each = 0; each < CHARACTERS; each++)
			if (name == character_names[each])
				characters[half] = each;
		if (characters[half] < 0)
			return false;
	}
	item.character = characters[0];
	item.old = olds[0];
	item.akuma = akumas[0];
	item.against = characters[1];
	item.against_old = olds[1];
	item.against_akuma = akumas[1];
	return true;
}

/* The situations a model's file says it holds, without reading the chunks: its head is "SSF2TSHD", the version
   and the count (shadow_model.h) */
static int chunks_in_file(const std::filesystem::path &path)
{
	std::ifstream in(path, std::ios::binary);
	char magic[8] = { 0 };
	uint32_t version = 0, chunks = 0;

	in.read(magic, sizeof(magic));
	in.read((char *)&version, sizeof(version));
	in.read((char *)&chunks, sizeof(chunks));
	if (!in || memcmp(magic, "SSF2TSHD", sizeof(magic)))
		return 0;
	return (int)chunks;
}

int shadow_models(shadow_model_item *out, int most)
{
	std::error_code error;
	std::vector<shadow_model_item> found;

	for (const auto &folder : std::filesystem::directory_iterator(path_of(base_folder()), error))
	{
		if (!folder.is_directory())
			continue;
		const std::string profile = text_of(folder.path().filename());
		if (profile.size() >= SHADOW_PROFILE_SIZE)
			continue;
		for (const auto &entry : std::filesystem::directory_iterator(folder.path(), error))
		{
			const std::string name = text_of(entry.path().filename());
			shadow_model_item item = {};

			if (entry.path().extension() != ".dat" || !sides_of_model(name.substr(0, name.size() - 4), item))
				continue;
			item.chunks = chunks_in_file(entry.path());
			if (item.chunks <= 0)
				continue;
			snprintf(item.profile, sizeof(item.profile), "%s", profile.c_str());
			found.push_back(item);
		}
	}
	/* (the fullest first: a model with more play in it is the one worth a fight) */
	std::sort(found.begin(), found.end(),
		[](const shadow_model_item &one, const shadow_model_item &two) { return one.chunks > two.chunks; });
	int count = 0;
	for (const shadow_model_item &item : found)
		if (count < most)
			out[count++] = item;
	return count;
}

const char *shadow_model_name(const shadow_model_item *model)
{
	static char text[SHADOW_PROFILE_SIZE * 2];
	const auto side = [](int character, int old, int akuma) {
		if (akuma)
			return std::string("akuma");
		const std::string name = character >= 0 && character < CHARACTERS ? character_names[character] : "?";
		return old ? name + "_old" : name;
	};

	snprintf(text, sizeof(text), "%s_vs_%s", side(model->character, model->old, model->akuma).c_str(),
		side(model->against, model->against_old, model->against_akuma).c_str());
	return text;
}

void shadow_force_battle(const shadow_model_item *player2, const shadow_model_item *player1)
{
	battle_set = player2 != NULL;
	battle_one_set = player2 != NULL && player1 != NULL;
	battle_neural = false;
	neural_record_close();
	if (player2)
		battle = *player2;
	if (battle_one_set)
		battle_one = *player1;
	for (int player = 0; player < 2; player++)
	{
		sides[player].target = -1;
		sides[player].steps = 0;
		sides[player].choose_frames = 0;
	}
}

void shadow_force_neural_battle(void)
{
	shadow_model_item ryu = {};

	/* (Ryu against Ryu: all it has ever played) */
	shadow_force_battle(&ryu, NULL);
	battle_neural = true;
}

bool shadow_neural_battle(void)
{
	return battle_set && battle_neural;
}

const shadow_model_item *shadow_battle(int player)
{
	if (!battle_set)
		return NULL;
	if (player == 0)
		return battle_one_set ? &battle_one : NULL;
	return &battle;
}

int shadow_profiles(char names[][SHADOW_PROFILE_SIZE], int most)
{
	std::error_code error;
	std::vector<std::string> found;

	for (const auto &entry : std::filesystem::directory_iterator(path_of(base_folder()), error))
		if (entry.is_directory())
			found.push_back(text_of(entry.path().filename()));
	std::sort(found.begin(), found.end());
	if (std::find(found.begin(), found.end(), "default") == found.end())
		found.insert(found.begin(), "default");
	int count = 0;
	for (const std::string &name : found)
		if (count < most && name.size() < SHADOW_PROFILE_SIZE)
			snprintf(names[count++], SHADOW_PROFILE_SIZE, "%s", name.c_str());
	return count;
}
