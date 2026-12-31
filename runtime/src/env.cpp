/**
 *    Name:        env.cpp
 *    Description: the game as something to train against: the decompiled program on the board with no window and
 *                 no sound of its own, stepped a few frames at a time, its state saved and put back for a new
 *                 round, and a match of Ryu against Ryu for two learners to play
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *
 *    license:BSD-3-Clause
 *    A training run wants four things of a game: to begin a round quickly, to be told what is happening, to be
 *    given what the two sides do, and to do all of it faster than a person could watch. This gives all four over
 *    a pipe, so that a learner in another language can hold many of these at once, one to a core.
 *
 *    It boots the game once, works the coins, the Starts and the select screen until both sides are Ryu and a
 *    round is running, and keeps that moment as a state (game/state.h, the one netplay rolls back with). Every
 *    round after is that state put back, which costs a copy rather than the thousands of frames a boot costs.
 *
 *    What a side is asked for is not the ten controls but one of ACTIONS: walking, jumping, crouching, blocking,
 *    the normals and Ryu's specials, each of which is a motion the env itself works out frame by frame. A learner
 *    picking "a fireball" need not find the quarter circle by accident, which is the difference between learning
 *    this game in hours and not learning it at all. A side working a motion is busy: an action given it then is
 *    dropped, and the reply says so.
 *
 *    What a side is told is the numbers the captures of real matches are turned into (~/src/shadow-ml/dataset.py's
 *    FEATURES, in that order and scaled the same) and, after them in each frame, eleven more the captures do not
 *    give (features_of), the last HISTORY frames of them.
 *
 *    Usage: ssf2t_env --assets FOLDER [--pipe] [--speed [FRAMES]] [--selftest ROUNDS] [--turbo N] [--trace]
 *      [--timing arcade|fixed] [--frame-delay reduced|original] [--difficulty N]
 *      --timing, --frame-delay: the window's settings of those names (arcade and reduced unless told, as the
 *      person plays; fixed and original are what the env ran until 26 December). --difficulty: the window's,
 *      1 unless told (the env set none until then).
 *      --pipe: the protocol below on stdin and stdout; --speed: how many frames a second it manages;
 *      --selftest: play rounds of random actions and say what came of them (the env checked without a learner).
 *      --stuns [ROUNDS]: side two hit at random, every stun of its followed (how the Shadow tells a knockdown and
 *      a dizzy was measured with it).
 *      --normals: every normal and special of Ryu's done, and with --shadow, what the Shadow named each.
 *      --fireball-starts N [--starts-share S]: N places with a fireball of side two's on its way to side one, and
 *      that share of rounds begun at one of them (fill_fireball_starts).
 *      --corner-starts N: as many more such places, side one first walked back into its corner.
 *      --oki-starts N: places with side two just knocked down (swept or thrown) and side one free: okizeme to make.
 *      --tick-starts N, --combo-starts N: places with a light attack just blocked near, or a jump-in just hit.
 *      --cancel-starts N: places with side one's normal just met side two, a cancel into a special open.
 *      --poke-starts N: places with both sides free 70 to 120 pixels apart, where a poke (and its cancel) is chosen.
 *      --knockdown-starts N: places with side one swept down in its corner, a meaty fireball coming.
 *      --push W: a step's reward W more for every 100 pixels its attacks push the other back (W less for the other).
 *      --meter W: a step's reward W more for every full super meter it builds; spent, or the other's built, nothing.
 *      --near-knockdown W: a reward of W for a knockdown that leaves the other getting up within 120 pixels.
 *      --sets LO-HI: the rounds played in sets of LO to HI rounds against one opponent: a bot's style drawn once a
 *         set, not once a round, and a round's end that is a set's too answered with done 2 (with none, every round
 *         is a set of its own). --style-switch P: and a chance P each round of the bot's style drawn again in it.
 *      --set-record: (with --raw) each side shown its record of the other over the set (set_record.h) after its
 *         raw fields. --set-record-revision N: counted as revision N of set_record.h (the newest unless told).
 *      --corner-cost C: a step's reward C less for each frame a side spends with its back to its wall (CORNERED).
 *      --answer-bonus B: a step's reward B more for jumping the other side's fireball or trading one for it.
 *      --corner WEIGHT: the stage's room behind each side, as a potential (a side backed to its wall less the
 *      other's, out to CORNER_FAR, so much a step's reward is moved by it), as --shaping's other terms are.
 *      --hybrid (with --raw): the raw controls, and after them Ryu's specials worked out as the actions are
 *      (three strengths of the four, and the super), the side busy while one is.
 *      --raw [--twitch N] [--decide N] [--two-macro]: raw controls, a stick and a button every two frames, and
 *      what is seen built for them, late (the raw section, above the game's own); 10 and 16 frames late unless
 *      told. --two-macro (--one-macro) keeps side two (one) on the actions and their view, so that a raw policy
 *      can meet one. --own-now: the side's own fields of the picture from the frame now (own_now); --own-now-one
 *      (-two): for that side alone. --mirror-two: side two shown the stage mirrored, as side one (mirror_two).
 *      --bot thrower|jumper|zoner|punisher|footsies|presser|cornerer|fireballer|lockdown|sweeper|lock|jumpin|baiter|hopper|turtle|waker: side two played by a script that does one thing relentlessly (the
 *      bots, above run_pipe), whatever the pipe sends for it.
 *      --neural FILE [--neural-rounds N] [--neural-scores OUT] [--neural-side 2]: the window's player of a network
 *      checked against the learner's view, and set to play side one (against the Shadow, with --shadow), or two.
 *      --shadow-one PROFILE --shadow PROFILE [--shadow-rounds N] [--shadow-model ryu_vs_ryu] [--shadow-learn
 *      none|1|2|both]: one Shadow against another (check_shadows), 400 rounds unless told; learning off for both
 *      unless told, and never written to either profile.
 *
 *    The pipe. Two lines of text first, so the other end can check what it is talking to:
 *      env 1 features=28 history=8 fields=224 actions=28 reply=1820
 *      actions wait,forward,back,...
 *    then, each request a byte and its arguments, each reply one fixed record of 4-byte fields:
 *      'R' <jitter>          a new round: the kept state put back, then <jitter> frames of nothing
 *      'S' <action> <action> the two sides' actions, DECISION_FRAMES frames worked (less if the round ends)
 *      'Q'                   done (no reply)
 *    the record: both sides' HISTORY * FEATURES floats, the two rewards, the frames worked, whether the round
 *    ended, who won (0, 1, or 2 for nobody) and whether each side was busy and so had its action dropped.
 */
#include "csound.h"

#include "cps2/machine.h"
#include "cps2/pads.h"
#include "game/assets.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/program.h"
#include "game/frame_delay.h"
#include "game/video.h"
#include "game/state.h"
#include "sound/board.h"

#include "set_record.h"
#include "corner_lock.h"    // (ports/sdl2: the person's corner lock, which the window plays too)
#ifdef SSF2T_ENV_SHADOW
#include "shadow.h"    // (the Shadow of the window, ports/sdl2: it can play a side here too)
#include "neural.h"    // (and the window's player of a network taught here)
#endif

#include <cmath>
#include <memory>
#include <cstdio>
#include <filesystem>
#include <map>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <string>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
#define SSF2T_STARTS_SHARED 1    /* (the banks kept on disk read by other processes: see starts_key) */
#include <sys/file.h>
#include <sys/personality.h>
#endif

extern char **environ;

#ifdef SSF2T_ENV_SHADOW
/* A player's controls as the board's inputs have them (ports/sdl2/board_io.h, given by the shim beside it):
   what the Shadow is holding can be read back this way */
uint16_t pad_read(int player);
#endif

namespace
{

/* ---- the work RAM the match is read from (ports/sdl2/board_io.h names each of these) ---- */

constexpr uint32_t RAM_PLAYER[2] = { 0xFF844Eu, 0xFF884Eu };
constexpr uint32_t RAM_SCENE = 0xFF8000u, RAM_CURR_GAMESTATE = 0xFF8008u;
constexpr uint32_t RAM_PLAYERS_IN_PLAY = 0xFF82F0u, RAM_ROUND_DECIDED = 0xFF82F1u;
constexpr uint32_t RAM_SCREEN_X = 0xFF8ED4u, RAM_SELECT_STATE = 0xFFE1CEu;
constexpr uint32_t PLAYER_STATE_PHASE = 0x002u, PLAYER_STATE = 0x003u, PLAYER_X = 0x006u, PLAYER_Y = 0x00Au;
constexpr uint32_t PLAYER_FACING = 0x012u, PLAYER_LIFE = 0x02Au, PLAYER_HITFREEZE = 0x047u;
constexpr uint32_t PLAYER_REACTION = 0x055u, PLAYER_ANIM_PTR = 0x01Au, PLAYER_SPECIAL_METER = 0x2B4u;
constexpr uint32_t PLAYER_PROJECTILE = 0x1D4u, PLAYER_PROJECTILE_2 = 0x2AEu;
constexpr uint32_t PLAYER_CHARACTER = 0x391u, PLAYER_SELECT_CHOSEN = 0x3B5u;
constexpr uint32_t OBJECT_X = 0x006u;
constexpr int STATE_SPECIAL_MOVE = 0x0C;    /* PLAYER_STATE while a special move is being done */
constexpr uint16_t MATCH_RUNNING = 0x0Au;   /* RAM_CURR_GAMESTATE while a round is fought and the controls read */
constexpr int LIFE_FULL = 144;

/* the settings the window writes so that a PC needs no coins (ports/sdl2/modes.cpp) */
constexpr uint32_t RAM_COINAGE_1 = 0xFF82AEu, RAM_COINAGE_2 = 0xFF82B6u, RAM_FREE_PLAY = 0xFF82DFu;
constexpr uint32_t RAM_START_COST_LESS_1 = 0xFF82E0u, RAM_REGION8_OPTION = 0xFF8342u, RAM_TURBO = 0xFF83A9u;
constexpr uint32_t RAM_BOOT_PENDING = 0xFF83B1u, ROM_COINAGE_TABLE = 0x008536u;
constexpr uint8_t COINAGE_FREE_PLAY = 0x12u;

uint8_t ram8(uint32_t address)
{
	return *(const uint8_t *)cps2_work_ram_at(address, 1u);
}

uint16_t ram16(uint32_t address)
{
	uint16_t value;

	std::memcpy(&value, cps2_work_ram_at(address, 2u), 2u);
	return value;
}

uint32_t ram32(uint32_t address)
{
	uint32_t value;

	std::memcpy(&value, cps2_work_ram_at(address, 4u), 4u);
	return value;
}

void set_ram8(uint32_t address, uint8_t value)
{
	*(uint8_t *)cps2_work_ram_at(address, 1u) = value;
}

void set_ram16(uint32_t address, uint16_t value)
{
	std::memcpy(cps2_work_ram_at(address, 2u), &value, 2u);
}

int16_t signed16(uint32_t address)
{
	return (int16_t)ram16(address);
}

/* A byte of the program, 0 past its end (ports/sdl2/training_aids.cpp's program8) */
uint8_t program8(uint32_t address)
{
	address &= 0xFFFFFFu;
	return address < GAME_PROGRAM_SIZE ? game_program[address] : 0u;
}

/* The side has an attack out: the animation frame shown names an attack box */
bool attack_out(int side)
{
	const uint32_t frame = ram32(RAM_PLAYER[side] + PLAYER_ANIM_PTR);

	return frame && program8(frame + 0x0Cu) != 0u;
}

/* The side's live projectile, 0 none, and where it is */
uint16_t projectile_of(int side)
{
	const uint16_t first = ram16(RAM_PLAYER[side] + PLAYER_PROJECTILE);

	return first ? first : ram16(RAM_PLAYER[side] + PLAYER_PROJECTILE_2);
}

int projectile_x(uint16_t object)
{
	return signed16(0xFF0000u | (object + OBJECT_X));
}

/* ---- the controls ---- */

/* an action's stick and buttons, as if the side faced right: hold_pads turns them toward the opponent */
enum
{
	TOWARD = CPS2_PAD_RIGHT, AWAY = CPS2_PAD_LEFT, DOWN = CPS2_PAD_DOWN, UP = CPS2_PAD_UP,
	LP = CPS2_PAD_LP, MP = CPS2_PAD_MP, HP = CPS2_PAD_HP, LK = CPS2_PAD_LK, MK = CPS2_PAD_MK, HK = CPS2_PAD_HK
};

/* The two sides' controls into the board's inputs, each turned by the side the other is on. The EEPROM's bit is
   the board's own to drive, so it is left as it was. */
void hold_pads(const uint16_t wanted[2], const bool facing_right[2])
{
	uint16_t pads[2], in0, in1, in2;

	for (int side = 0; side < 2; side++)
	{
		const uint16_t pad = wanted[side];
		uint16_t turned = (uint16_t)(pad & ~(uint16_t)(CPS2_PAD_LEFT | CPS2_PAD_RIGHT));

		if (pad & TOWARD)
			turned |= facing_right[side] ? CPS2_PAD_RIGHT : CPS2_PAD_LEFT;
		if (pad & AWAY)
			turned |= facing_right[side] ? CPS2_PAD_LEFT : CPS2_PAD_RIGHT;
		pads[side] = turned;
	}
	cps2_inputs_from_pads(pads, &in0, &in1, &in2);
	cps2_board.in0 = in0;
	cps2_board.in1 = in1;
	cps2_board.in2 = (uint16_t)((in2 & ~(uint16_t)CPS2_EEPROM_DO) | (cps2_board.in2 & CPS2_EEPROM_DO));
}

void idle_controls()
{
	const uint16_t none[2] = { 0u, 0u };
	const bool right[2] = { true, true };

	hold_pads(none, right);
}

/* Free play and the speed, written into the work RAM every frame as the window writes them: a board that takes no
   coins starts a match on the Starts alone, which is all the boot below has to work */
int difficulty_setting = 1;    /* (--difficulty: the window's setting, 0-7; the person plays at 1) */

void apply_free_play(int turbo)
{
	if (ram8(RAM_BOOT_PENDING))
		return;    /* (the boot's own checks come first: the settings would be cleared) */
	const uint16_t coinage = cps2_read16(ROM_COINAGE_TABLE + COINAGE_FREE_PLAY, 0xFFFFu);

	set_ram8(RAM_REGION8_OPTION, COINAGE_FREE_PLAY);
	set_ram16(RAM_COINAGE_1, coinage);
	set_ram16(RAM_COINAGE_2, coinage);
	set_ram8(RAM_START_COST_LESS_1, 0);
	set_ram8(RAM_FREE_PLAY, 1);
	set_ram8(RAM_TURBO, (uint8_t)turbo);
	/* (as the window's modes_apply_game_settings: the round's clock steps by it, so the clock ran slow without) */
	set_ram16(0xFF82D2u, (uint16_t)((ram16(0xFF82D2u) & 0xFF00u) | (uint8_t)difficulty_setting));
}

/* ---- the actions ---- */

/* An action is a few frames of controls: the motion is the env's to work, not the learner's to find. A hold's
   frames are the whole of a decision; a press is one frame and then let go, so that it can be pressed again;
   a motion's are a frame or two of each direction with the button on the last, which is how a person does it. */
constexpr int ACTION_FRAMES_MOST = 16;
constexpr int DECISION_FRAMES = 4;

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

/* ---- what a side is told ---- */

/* The fields of one frame. The first 28 are dataset.py's FEATURES, in its order and scaled the same; the 11 after
   them (21 December) are what those left the learner to guess: for each side whether it is in a move and whether
   that move is recovering (its attack has been out and is no longer), whether it is knocked down and whether
   dizzy, and how far its back is from its corner; and the clock. They come last in each frame so that a policy
   taught on the 28 is carried over with nothing it knew moved (shadow-ml's take_weights puts nought on the new
   ones). */
constexpr int FEATURES = 39;
constexpr int HISTORY = 8;              /* frames of them a side carries */
constexpr int FIELDS = HISTORY * FEATURES;

struct side_view
{
	float frames[HISTORY][FEATURES];
	int at;                             /* where the next frame goes: the newest is at - 1 */
};

side_view views[2];

/* What a frame alone does not say and the frames before do: a move's attack seen out, a stun off the floor.
   Followed frame by frame as the views are kept (ports/sdl2/neural.cpp follows them the same way). */
struct side_track
{
	bool box_seen;          /* the move it is in has had its attack out */
	bool left_floor;        /* the stun it is in has had it off the floor: a knockdown */
	uint8_t state_was;
};

side_track tracks[2];
constexpr uint32_t RAM_ROUND_TIMER = 0xFF8DCEu;    /* u8: the clock's seconds, in BCD */
constexpr uint32_t PLAYER_DIZZY_BYTE = 0x1F0u;     /* u8: dizzy (shadow.cpp's PLAYER_DIZZY, measured with --stuns) */
constexpr int STAGE_LEFT = 256, STAGE_RIGHT = 1024;    /* the walls: where the camera stops (shadow.cpp's) */

/* Both sides' tracks moved on by the frame now */
void track_frame()
{
	for (int side = 0; side < 2; side++)
	{
		side_track &track = tracks[side];
		const uint32_t base = RAM_PLAYER[side];
		const uint8_t state = ram8(base + PLAYER_STATE), reaction = ram8(base + PLAYER_REACTION);
		const bool move = state == 0x0Au || state == 0x0Cu, air = state == 0x04u;
		const bool stunned = (state == 0x0Eu && reaction != 6u && reaction != 8u) || state == 0x14u;

		if ((move && state != track.state_was) || (!move && !air))
			track.box_seen = false;       /* (a move begun, or none) */
		if (move || air)
			track.box_seen = track.box_seen || attack_out(side);
		track.left_floor = stunned && (track.left_floor || signed16(base + PLAYER_Y) > 44);
		track.state_was = state;
	}
}
/* (--mirror-two: side two shown the stage mirrored, as if it were side one: the only fields that say which side a
    player is on are the two facings and the camera's place, so with these turned side two's view of a position is
    side one's of the same position seen in a mirror. A network taught on side one alone then plays side two as
    it learnt, instead of in a view it rarely saw: the window's AI is side two. Older networks are shown side two
    as it is) */
bool mirror_two;
int neural_side;    /* (--neural-side 2: check_neural's network on side two, nobody on side one) */
constexpr int SCREEN_MIRROR = 256 + 1024 - 0x180;    /* (the camera's places run 256 to 1024 less its width) */

/* One side's view of the frame now */
void features_of(int side, float *into)
{
	const uint32_t mine = RAM_PLAYER[side], theirs = RAM_PLAYER[1 - side];
	const bool mirrored = side == 1 && mirror_two;
	const int my_x = signed16(mine + PLAYER_X), their_x = signed16(theirs + PLAYER_X);
	const float facing = my_x <= their_x ? 1.0f : -1.0f;
	int at = 0;

	into[at++] = (float)std::abs(my_x - their_x) / 256.0f;
	for (int who = 0; who < 2; who++)
	{
		const uint32_t whose = who ? theirs : mine;
		const int which = who ? 1 - side : side;
		const uint16_t object = projectile_of(which);
		const float shot_gap = object ? (float)(projectile_x(object) - my_x) * facing : 512.0f;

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
	/* (the 21 December ones) */
	for (int who = 0; who < 2; who++)
	{
		const int which = who ? 1 - side : side;
		const uint32_t whose = RAM_PLAYER[which];
		const uint8_t state = ram8(whose + PLAYER_STATE);
		const bool move = state == 0x0Au || state == 0x0Cu || (state == 0x04u && tracks[which].box_seen);
		const int x = signed16(whose + PLAYER_X), other_x = signed16(RAM_PLAYER[1 - which] + PLAYER_X);
		const int wall = x <= other_x ? x - STAGE_LEFT : STAGE_RIGHT - x;

		into[at++] = move ? 1.0f : 0.0f;
		into[at++] = move && tracks[which].box_seen && !attack_out(which) ? 1.0f : 0.0f;
		into[at++] = tracks[which].left_floor ? 1.0f : 0.0f;
		into[at++] = ram8(whose + PLAYER_DIZZY_BYTE) != 0u ? 1.0f : 0.0f;
		into[at++] = (float)std::max(0, wall) / 256.0f;
	}
	const uint8_t clock = ram8(RAM_ROUND_TIMER);
	into[at++] = (float)((clock >> 4) * 10 + (clock & 0x0F)) / 99.0f;
}

/* The frame now kept as each side's newest */
void remember_frame()
{
	track_frame();
	for (int side = 0; side < 2; side++)
	{
		features_of(side, views[side].frames[views[side].at]);
		views[side].at = (views[side].at + 1) % HISTORY;
	}
}

/* A side's HISTORY frames oldest first, as a learner is given them */
void view_of(int side, float *into)
{
	const side_view &view = views[side];

	for (int frame = 0; frame < HISTORY; frame++)
		std::memcpy(into + frame * FEATURES, view.frames[(view.at + frame) % HISTORY], FEATURES * sizeof(float));
}

/* Every frame of the history the frame now: a round just begun has no past to show */
void raw_fill();    /* (below: --raw's own past, begun again with the round's) */

void fill_history()
{
	for (side_track &track : tracks)
		track = side_track{};
	for (int frame = 0; frame < HISTORY; frame++)
		remember_frame();
	raw_fill();
}

/* ---- raw controls (--raw): a stick and a button every two frames, and what is seen, late as a person sees it ----

   The actions above are motions worked out for the learner; with --raw there are none. A side chooses every
   RAW_DECISION frames one of RAW_ACTIONS: a stick (the number pad's nine, 6 toward) held over the two frames and
   a button (none or one of six) pressed on the first of them, so that a motion is made frame by frame, as a
   person makes one, or not at all. Nothing is busy: what is chosen is pressed.
   What it is shown is built here rather than by the learner, in three parts:
     its own controls, the last OWN_FRAMES frames of them, at once: a hand knows where it is in a motion
     a twitch, TWITCH_FIELDS of the frame twitch_delay frames before and the one two before that: an attack
               coming out, a jump, a fireball, the distance - what is reacted to before it is known what it is
     the picture, every field of the frame decide_delay frames before and of the three at two frames' spacing
               before that: what is known, once it is, to decide on
   so that a reaction is had at the twitch's lateness and a considered answer at the picture's (--twitch, --decide;
   10 and 16 frames unless told, a person's). */
bool raw_mode;
bool raw_side[2] = { true, true };    /* (a side a bot plays keeps the actions above: --bot) */
/* --hybrid (with --raw): the raw controls and, after them, these specials as the actions above have them, worked
   out for the side over their frames (busy meanwhile): a motion is what the raw controls make least well, a
   fireball typed out late over four decisions being the person's chance to walk in under it. The command normals
   (toward and a punch) need none: a raw action is the stick and the press together. */
bool hybrid_mode;
const char *const HYBRID_SPECIALS[] = { "hadouken_jab", "hadouken_medium", "hadouken_strong", "shakunetsu_jab",
	"shakunetsu_medium", "shakunetsu_strong", "tatsumaki_short", "tatsumaki_medium", "tatsumaki_roundhouse",
	"shoryuken_jab", "shoryuken_medium", "shoryuken_strong", "super_jab",
	/* (the buffered cancels, 30 December: a network taught before them knows the first 13) */
	"cancel_crMK_hadouken_jab", "cancel_crMK_hadouken_strong", "cancel_crMK_shakunetsu_strong",
	"cancel_crMK_tatsumaki_roundhouse", "cancel_crHP_hadouken_strong", "cancel_crHP_tatsumaki_roundhouse",
	"cancel_crHP_shoryuken_strong", "cancel_stHP_hadouken_strong", "cancel_stHP_shoryuken_strong",
	"cancel_stHP_shakunetsu_strong", "cancel_crMP_hadouken_strong", "cancel_crLK_hadouken_jab",
	"cancel_stMP_hadouken_strong", "cancel_crHK_hadouken_strong", "cancel_crHK_hadouken_jab" };
constexpr int HYBRID_COUNT = (int)(sizeof(HYBRID_SPECIALS) / sizeof(HYBRID_SPECIALS[0]));
int hybrid_action[HYBRID_COUNT];       /* (their places among the actions above) */
int twitch_delay = 10, decide_delay = 16;
/* (--own-now: the picture's fields of the side itself taken from the frame now, not decide_delay frames back. A
    player knows by feel where their own character is and what it is doing - out of a guard, landed, a move done -
    and only what the other side does needs seeing and reacting to. The gap, the other's place relative to it and
    everything of the other side stay late) */
bool own_now[2] = { false, false };    /* (each side's own: --own-now-one or -two for one side, so that a
                                           network taught either way can meet one taught the other) */
constexpr int OWN_NOW_FIELDS[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 25, 28, 29, 30, 31, 32 };
constexpr int RAW_STICKS = 9, RAW_BUTTONS = 7, RAW_ACTIONS = RAW_STICKS * RAW_BUTTONS, RAW_DECISION = 2;
constexpr int RING = 40;                 /* frames of fields kept (the picture's furthest back, and some) */
constexpr int TWITCH_FIELDS[] = { 0, 13, 14, 15, 20, 21, 22, 33 };    /* the gap; the other side's place, height,
                                            state, attack out, fireball and its distance, in a move */
constexpr int TWITCH_COUNT = (int)(sizeof(TWITCH_FIELDS) / sizeof(TWITCH_FIELDS[0]));
constexpr int TWITCH_FRAMES = 2, PICTURE_FRAMES = 4, OWN_FRAMES = 16, OWN_FIELDS = 8;
constexpr int RAW_FIELDS = PICTURE_FRAMES * FEATURES + TWITCH_FRAMES * TWITCH_COUNT + OWN_FRAMES * OWN_FIELDS;
float ring[2][RING][FEATURES];
int ring_at;
float own_pressed[2][OWN_FRAMES][OWN_FIELDS];    /* each side's controls as applied, as if facing right */
int own_at;

/* The frame now's fields kept in the ring (both sides) */
void ring_frame()
{
	for (int side = 0; side < 2; side++)
		features_of(side, ring[side][ring_at]);
	ring_at = (ring_at + 1) % RING;
}

/* A round begun: every frame of the ring the frame now, no controls pressed */
void raw_fill()
{
	for (int frame = 0; frame < RING; frame++)
		ring_frame();
	std::memset(own_pressed, 0, sizeof(own_pressed));
}

/* A frame's controls kept: 'pad' as if facing right (TOWARD, AWAY) */
void own_frame(const uint16_t pad[2])
{
	static const uint16_t buttons[6] = { LP, MP, HP, LK, MK, HK };
	for (int side = 0; side < 2; side++)
	{
		float *into = own_pressed[side][own_at];

		into[0] = pad[side] & TOWARD ? 1.0f : pad[side] & AWAY ? -1.0f : 0.0f;
		into[1] = pad[side] & UP ? 1.0f : pad[side] & DOWN ? -1.0f : 0.0f;
		for (int index = 0; index < 6; index++)
			into[2 + index] = pad[side] & buttons[index] ? 1.0f : 0.0f;
	}
	own_at = (own_at + 1) % OWN_FRAMES;
}

/* What 'side' is shown, in --raw: the picture, the twitch, its own controls (oldest first in each) */
void raw_view_of(int side, float *into)
{
	const auto back = [](int frames) { return ((ring_at - 1 - frames) % RING + RING) % RING; };
	int at = 0;

	for (int frame = PICTURE_FRAMES - 1; frame >= 0; frame--)
	{
		std::memcpy(into + at, ring[side][back(decide_delay + 2 * frame)], FEATURES * sizeof(float));
		if (own_now[side])
			for (const int field : OWN_NOW_FIELDS)
				into[at + field] = ring[side][back(2 * frame)][field];
		at += FEATURES;
	}
	for (int frame = TWITCH_FRAMES - 1; frame >= 0; frame--)
	{
		const float *from = ring[side][back(twitch_delay + 2 * frame)];
		for (int index = 0; index < TWITCH_COUNT; index++)
			into[at++] = from[TWITCH_FIELDS[index]];
	}
	for (int frame = 0; frame < OWN_FRAMES; frame++)
	{
		std::memcpy(into + at, own_pressed[side][(own_at + frame) % OWN_FRAMES], OWN_FIELDS * sizeof(float));
		at += OWN_FIELDS;
	}
}

/* A raw action's controls over its two frames, as if facing right */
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

/* ---- the game ---- */

bool stop_asked;
void (*sound_reset_before)(bool) = nullptr;

/* the sound board as the headless checker attaches it: the program waits for it as it starts, and a state can
   only be saved with the sequencer's */
void sound_sync()
{
	cs_run_until(cps2_board.cycles);
}

void sound_reset_at_once(bool held)
{
	sound_reset_before(held);
	if (!held && cs_run_ahead(8000000, GAME_SOUND_READY_ADDRESS, GAME_SOUND_READY_VALUE) >= 8000000)
	{
		std::fprintf(stderr, "the Z80, let go, does not get through its start-up\n");
		std::exit(3);
	}
}

void frame_done(void)
{
	stop_asked = true;
	program_stop();
}

/* ---- the recording ---- */

/* The fights can be watched: every frame's pixels (game/video.h) and the sound board's samples for it written out
   raw, for ffmpeg to put together. Only worth turning on for a few rounds: a frame is 344 kB. */
std::FILE *record_pixels = nullptr, *record_sound = nullptr;
bool recording;

void vblank_start_record(void)
{
	video_draw();    /* (VBLANK starts: the frame is drawn before the board latches the next object list) */
}

void record_setup(const std::string &base)
{
	video_attach();
	program_vblank_start = vblank_start_record;
	program_raster_line = video_draw_to_line;    /* (the game's raster effects: the lines as the registers were) */
	record_pixels = std::fopen((base + ".pixels").c_str(), "wb");
	record_sound = std::fopen((base + ".sound").c_str(), "wb");
	if (!record_pixels || !record_sound)
	{
		std::fprintf(stderr, "%s could not be written to\n", base.c_str());
		std::exit(1);
	}
	/* (what the two files are, for whatever puts them together) */
	if (std::FILE *said = std::fopen((base + ".txt").c_str(), "w"))
	{
		std::fprintf(said, "width %d\nheight %d\npixel 0x00RRGGBB\nsound_rate %u\nsound_channels 2\n",
			VIDEO_WIDTH, VIDEO_HEIGHT, cs_mix_rate());
		std::fclose(said);
	}
}

void record_frame()
{
	size_t count = 0;

	if (!recording || !record_pixels)
		return;
	const int16_t *mix = cs_frame_mix(&count);

	std::fwrite(video_frame(), 4u, (size_t)VIDEO_WIDTH * VIDEO_HEIGHT, record_pixels);
	if (mix && count)
		std::fwrite(mix, 2u, count, record_sound);
}

bool shadow_playing;    /* the Shadow (ports/sdl2/shadow.h) plays side two, once a round is being fought */

/* One frame of the game, the controls as they were left */
void step_frame()
{
#ifdef SSF2T_ENV_SHADOW
	/* (after the controls are written and before the frame runs, as the window calls it) */
	if (shadow_playing)
		shadow_frame(true);
#endif
	stop_asked = false;
	program_run();
	/* The frame's samples are closed every frame, as game_runner.cpp does it for the window. Left open they
	   pile up without end: the buffer grew through a run, a saved state grew with it, and a state saved late
	   could not be put back at all. */
	cs_end_frame(cps2_board.cycles);
	record_frame();
}

int life_of(int side)
{
	return signed16(RAM_PLAYER[side] + PLAYER_LIFE);
}

/* A round is being fought and both sides can act. The game's own state is what says so: in_play and the lives are
   true through the round's opening too, where the sides are not placed yet and the controls are not read. A life
   of nothing is not a knockout: the player stands on the last pixel of the bar and fights on, and only below
   nothing is the round lost (until 17 December the round was ended there, and scored as lost). */
bool in_a_fight()
{
	return ram16(RAM_CURR_GAMESTATE) == MATCH_RUNNING && ram8(RAM_PLAYERS_IN_PLAY) != 0u
		&& !ram8(RAM_ROUND_DECIDED) && life_of(0) >= 0 && life_of(1) >= 0;
}

/* The boot worked through to a round of Ryu against Ryu: free play, both Starts, each cursor walked to Ryu
   (player 2's starts on Ken) and the choice made there. Nothing here is timed: it waits on what the game says. */
bool boot_to_a_fight(uint64_t most, int turbo, bool trace)
{
	const uint64_t until = cps2_board.frame + most;

	while (cps2_board.frame < until)
	{
		const uint8_t select = ram8(RAM_SELECT_STATE);
		uint16_t pads[2] = { 0u, 0u };
		const bool right[2] = { true, true };

		apply_free_play(turbo);
		if (in_a_fight())
			return true;
		if (select == 2u)
		{
			/* (choosing: each cursor walked to Ryu and the choice made there, every eighth frame so that the
			   game sees a press rather than a hold) */
			for (int side = 0; side < 2; side++)
			{
				if (ram8(RAM_PLAYER[side] + PLAYER_SELECT_CHOSEN) || (cps2_board.frame % 8))
					continue;
				pads[side] = ram8(RAM_PLAYER[side] + PLAYER_CHARACTER) == 0u ? (uint16_t)CPS2_PAD_LP
					: (uint16_t)((cps2_board.frame % 72) ? CPS2_PAD_RIGHT : CPS2_PAD_DOWN);
			}
		}
		else if ((cps2_board.frame % 48) < 8)
			pads[0] = pads[1] = CPS2_PAD_START;    /* (free play lets the Starts in with no coin) */
		hold_pads(pads, right);
		if (trace && (cps2_board.frame % 240) == 0)
			std::fprintf(stderr, "   frame %6llu scene %2d select %d in_play %d lives %4d/%-4d chars %2d/%-2d "
				"chosen %d/%d\n", (unsigned long long)cps2_board.frame, (int)ram16(RAM_SCENE), select,
				ram8(RAM_PLAYERS_IN_PLAY), life_of(0), life_of(1),
				ram8(RAM_PLAYER[0] + PLAYER_CHARACTER), ram8(RAM_PLAYER[1] + PLAYER_CHARACTER),
				ram8(RAM_PLAYER[0] + PLAYER_SELECT_CHOSEN), ram8(RAM_PLAYER[1] + PLAYER_SELECT_CHOSEN));
		step_frame();
	}
	return false;
}

/* ---- a round ---- */

std::vector<uint8_t> kept;              /* the first round the moment it began */

/* ---- the places a round may begin ----
   Every round beginning where the first one did means a side practises one situation and nothing else: twenty
   hours of game time spent on the opening. A bank of saved states lets a round begin anywhere worth practising,
   and each is labelled by what makes it worth practising. */
uint32_t next_random();                /* (below) */
constexpr int SCREEN_WIDTH = 0x180;    /* the camera's width in the stage */
/* A state holds the tasks' stacks and points into them, so it can only be put back in the process that wrote
   it (game/state.h says so plainly). The bank is therefore made here, in memory, as each process starts: it
   plays a few rounds at random, keeps the frames worth practising, and begins its rounds at those. Every
   process draws from the same seeded play, so every process holds the same bank. */
/* What the sides had seen as a place was kept: the views' frames, the raw ring and controls, the tracks. A place
   put back without them would show its first frame as every frame before it: the other side undelayed (whether a
   normal met, at a cancel start), nothing moving for the picture's lateness, no controls just pressed, and a
   knockdown's victim not known to have left the floor */
struct seen_before
{
	side_view views[2];
	side_track tracks[2];
	float ring[2][RING][FEATURES];
	int ring_at;
	float own_pressed[2][OWN_FRAMES][OWN_FIELDS];
	int own_at;
};

struct start_place
{
	std::vector<uint8_t> state;
	std::string what;
	std::shared_ptr<seen_before> seen;
};

/* A place's state and what had been seen up to it, kept now */
void keep_place(start_place &place)
{
	place.state.resize(game_state_save(nullptr, 0));
	game_state_save(place.state.data(), place.state.size());
	place.seen = std::make_shared<seen_before>();
	seen_before &seen = *place.seen;
	std::memcpy(seen.views, views, sizeof(views));
	std::memcpy(seen.tracks, tracks, sizeof(tracks));
	std::memcpy(seen.ring, ring, sizeof(ring));
	seen.ring_at = ring_at;
	std::memcpy(seen.own_pressed, own_pressed, sizeof(own_pressed));
	seen.own_at = own_at;
}
std::vector<start_place> starts;
float starts_share = 0.75f;            /* how often a round begins somewhere in the bank rather than at the opening */

/* How much room a side has behind it, to the edge of what is shown: small is backed into the corner */
int room_behind(int side)
{
	const int x = signed16(RAM_PLAYER[side] + PLAYER_X), screen = signed16(RAM_SCREEN_X);
	const bool facing_right = x <= signed16(RAM_PLAYER[1 - side] + PLAYER_X);

	return facing_right ? x - screen : screen + SCREEN_WIDTH - x;
}

/* What makes the frame now worth beginning a round at, or nullptr for nothing in particular */
const char *worth_starting_at()
{
	const int gap = std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));

	if (signed16(RAM_PLAYER[1] + PLAYER_Y) > 70)
		return "jump";                       /* (the other side in the air: an anti-air to practise) */
	if (projectile_of(0) || projectile_of(1))
		return "fireball";                   /* (something in flight to get past or punish) */
	if (room_behind(0) < 70)
		return "cornered";                   /* (our back to the edge) */
	if (room_behind(1) < 70)
		return "cornering";                  /* (theirs) */
	if (gap < 40)
		return "close";                      /* (throw and tick range) */
	if (life_of(0) < LIFE_FULL / 3 || life_of(1) < LIFE_FULL / 3)
		return "hurt";                       /* (a round nearly decided, where the clock starts to matter) */
	if (ram8(RAM_PLAYER[0] + PLAYER_SPECIAL_METER) >= 0x30u)
		return "meter";                      /* (a super in hand) */
	if (gap > 150)
		return "far";                        /* (the zoning game) */
	return nullptr;
}

constexpr int ROUND_FRAMES_MOST = 5400; /* a round of this game cannot last longer: a draw is called at it */
/* Two sides that both stand still take no damage, so a reward that is purely one side's loss and the other's
   gain is worth nothing to either of them there, and nothing pulls them out of it: two runs have now ended in
   that corner. Damage dealt is therefore worth a little more than damage taken costs, which makes trading
   blows better than standing off for both of them, and a round that ends level costs both. */
constexpr float TAKEN_WORTH = 0.85f;
constexpr float DRAWN_COST = 0.30f;

/* What a side holds besides its life: the meter it has over the other's, and how much more room it has behind
   it than the other has. Both are things a player spends a round working for and neither is anywhere in the
   reward, which knows only damage and the round's end.
   This is added as a potential, the next state's worth less this one's, discounted: Ng, Harada and Russell
   showed that a reward shaped in exactly that form leaves the best policy unchanged, so it can say what is
   worth having without quietly teaching something else. Anything not of that form would be optimised instead
   of the game. The potential of a round that has ended is nought, which that proof requires. */
constexpr float SHAPE_METER = 0.10f, SHAPE_ROOM = 0.10f;
float shaping = 0.0f;                   /* --shaping: how much of it, 0 none */
float shape_gamma = 0.995f;             /* the learner's own discount, which the form needs to match */

struct side_work
{
	uint16_t pad[ACTION_FRAMES_MOST];   /* the frames of the action being worked */
	int frames, at;
};

side_work work[2];
int round_frames;

/* A side's hold on what the reward says nothing about */
/* (--corner: the stage's own room, each side's back to its wall, out to CORNER_FAR. The room above is to the edge
    of the screen, which follows the fight: a side backed into the corner shows the same room as one in the
    middle with the camera beside it. A person walked the network into the corner with nothing but fireballs, and
    nothing it was given said the corner cost it anything until it was thrown there) */
float corner_shaping = 0.0f;
/* (--answer-bonus: a step's reward that much more for a side that jumps the other's fireball - it passes beneath
    the side while it is off the floor - or trades its own for it, both gone on the one frame. Not a potential:
    it pays for doing something, which the learner may come to do for the pay, so it is measured beside a run
    without it rather than trusted) */
float answer_bonus = 0.0f;
/* (--corner-cost: a step's reward that much less for every frame a side spends with its back to its wall. The
    potential above pays only for being moved toward the wall, so that a side already there loses nothing by
    staying: a person pinned the network in the corner with fireballs and it blocked them until it died) */
float corner_cost = 0.0f;
/* (--push: a step's reward that much more for every 100 pixels a side's attacks push the other back - the other
    on the floor, blocking or in a hit's stun, moved away from it - and that much less for the side pushed. The
    room behind each side, --corner's potential, stops counting past CORNER_FAR, which is where the two stand in
    the middle of the stage: a fireball cancelled out of a blocked crouching Forward pushed the other back for
    nothing there) */
float push_weight = 0.0f;
/* (--meter W: a step's reward that much more for every full super meter (48) a side builds. Only what is built is
    paid, never what is spent, and nothing is taken for the other's building: a super thrown loses nothing, so that
    the meter is worth building and worth using. The --shaping potential's meter term counts both against it) */
float meter_weight = 0.0f;
constexpr int METER_FULL = 48;
/* (--near-knockdown W: a reward of W for a knockdown that leaves the other getting up within NEAR_KNOCKDOWN pixels
    of the side that made it, and W less for the other: where okizeme can be made. The person's play showed the
    networks' knockdowns were nearly all Shoryukens, the other getting up 130 to 180 pixels off, with no okizeme to
    follow; a sweep's leaves it near. A knockdown: a stun of KNOCKDOWN_FRAMES or more, not a dizzy, not the round's
    end (shadow-ml/fights.py's measure, paid as the other gets up) */
float near_knockdown_bonus = 0.0f;
constexpr int NEAR_KNOCKDOWN = 120;
constexpr int KNOCKDOWN_FRAMES = 46;
int stun_frames[2];    /* (each side's: frames in its stun so far) */
/* (--sets: the rounds in sets against one opponent, its style drawn once a set; set_left the rounds left in this
    one, nought when the next round begins a set. --set-record: each side's record of the other over it) */
int set_rounds_least = 1, set_rounds_most = 1;
float style_switch = 0.0f;
int set_left = 0;
bool set_record_on = false;
set_record records[2];
corner_lock lock_bot_state;    /* (--bot lock's: what it is working, begun again with each round) */
/* (--bot baiter's style, drawn afresh each round: how many of its mid-range moves are real fireballs rather than
    normals whiffed to draw a jump, and whether it anti-airs the jump at all. A round's style is to be read from
    what it does, which is what a policy with a memory can learn and one without cannot) */
int bait_real_share = 50;
bool bait_anti_air = true;
/* (--bot waker's way of getting up, drawn afresh each round: blocking, a reversal Shoryuken (also into any gap in
    the pressure that follows), a throw, a jump out, a poke. Each beats one okizeme and loses to another: a tick
    throw beats the block, a meaty with no gap or a safe jump beats the reversal, a meaty beats the throw and the
    poke, and so on - an attacker who does one thing every time is found out by one of them) */
enum waker_style { WAKE_BLOCK, WAKE_REVERSAL, WAKE_THROW, WAKE_JUMP, WAKE_POKE };
waker_style wake_style = WAKE_BLOCK;
/* (a defender's reaction to a gap, drawn afresh each round, 6 to 12 frames: the bots that take a gap in a string - the
    turtle, the waker - take it only once the attacker has been idle for this long since their block ended, as a
    person sees a gap before taking it. A string whose next move starts sooner, a pseudo-blockstring, is not taken:
    the defender goes on blocking. SSF2T_GAP_REACT fixes it, for the tests; 0 takes every gap at once, as before) */
int gap_react = 8;
constexpr int GAP_WINDOW = 40;    /* frames after a block's end a gap can still be taken in */

/* (what the bots remember of the round so far: all of it here, so that a round begins with none of the last one's) */
struct bot_memory
{
	jump_watch watch;            /* the other side's jump, for the anti-air */
	int looked_at = 0;           /* the round's frame at the last look */
	int since_up = 99;           /* steps since it got up */
	bool was_down = false, was_blocking = false;
	bool block_ended = false;    /* a block has ended, and its gap may still be taken (gap_react) */
	int since_block_end = 0;     /* frames since that block ended */
	int idle_run = 0;            /* frames the attacker has been idle since (no move, attack, jump or fireball) */
	bool airborne = false, coming_down = false;
	int my_y = 40, their_y = 40;
	bool falling = false;        /* the other side is on its way down */
	int guarding = 0;            /* frames left of the block held after landing */
	bool pressed = false;        /* (jumpin: this jump's Fierce is done, or it is an empty one) */
	bool going_in = true;        /* (footsies: walking in, or out) */
	bool walking_in = false;     /* (going in for a throw on a side cornered) */
	jump_watch lock_watch;       /* (lock_pad's, looked at every frame) */
	bool waker_down = false;     /* (waker_pad's) */
	int until_up = -1;           /* (waker_pad's: frames left until it can act) */
};
bot_memory bot_state;
int shot_side_was[2];       /* each side's view of the other's fireball the frame before: -1 behind, 1 ahead, 0 none */
bool shots_were[2];
constexpr int CORNER_FAR = 300;
constexpr int CORNERED = 60;       /* a side's back this near its wall: in the corner */

int wall_behind(int side)
{
	const int x = signed16(RAM_PLAYER[side] + PLAYER_X), other = signed16(RAM_PLAYER[1 - side] + PLAYER_X);
	return std::min(CORNER_FAR, std::max(0, x <= other ? x - STAGE_LEFT : STAGE_RIGHT - x));
}

float potential(int side)
{
	const float meter = (float)((int)ram8(RAM_PLAYER[side] + PLAYER_SPECIAL_METER)
		- (int)ram8(RAM_PLAYER[1 - side] + PLAYER_SPECIAL_METER)) / 48.0f;
	const float room = (float)(room_behind(side) - room_behind(1 - side)) / 256.0f;
	const float corner = (float)(wall_behind(side) - wall_behind(1 - side)) / (float)CORNER_FAR;

	return shaping * (SHAPE_METER * meter + SHAPE_ROOM * room) + corner_shaping * corner;
}

bool put_back_place(const start_place &place);

/* One of the bank's places put back, and what had been seen up to it */
bool load_a_start(int jitter)
{
	/* (the jitter the learner sends is each process's own: without it every process, seeded alike, would draw the
	    same place) */
	return put_back_place(starts[(next_random() + 7919u * (uint32_t)jitter) % (uint32_t)starts.size()]);
}

/* A kept place's state put back and, when it has it, what had been seen up to it (false: none kept) */
bool put_back_place(const start_place &place)
{
	game_state_load(place.state.data());
	if (!place.seen)
		return false;    /* (begin_round then fills the history from the frame now) */
	const seen_before &seen = *place.seen;
	std::memcpy(views, seen.views, sizeof(views));
	std::memcpy(tracks, seen.tracks, sizeof(tracks));
	std::memcpy(ring, seen.ring, sizeof(ring));
	ring_at = seen.ring_at;
	std::memcpy(own_pressed, seen.own_pressed, sizeof(own_pressed));
	own_at = seen.own_at;
	return true;
}

void begin_round(int jitter)
{
	/* (the opening still comes up often: it is where a real round begins, and a side that never practised it
	   would be strange in the one situation every match actually starts from) */
	bool seen_kept = false;
	const bool from_bank = !starts.empty() && (float)(next_random() % 1000u) / 1000.0f < starts_share
		&& ((seen_kept = load_a_start(jitter)), true);

	if (!from_bank)
		game_state_load(kept.data());
	for (int side = 0; side < 2; side++)
	{
		work[side].frames = work[side].at = 0;
		shot_side_was[side] = 0;
		shots_were[side] = false;
	}
	round_frames = 0;
	stun_frames[0] = stun_frames[1] = 0;
	lock_bot_state.reset();
	bot_state = bot_memory{};
	/* (with no --sets every round is a set, and nothing more is drawn: the rounds go as they did before sets) */
	const bool new_set = set_left <= 0 || set_rounds_most <= 1;
	if (new_set)
	{
		set_left = set_rounds_least == set_rounds_most ? set_rounds_least
			: set_rounds_least + (int)(next_random() % (uint32_t)(set_rounds_most - set_rounds_least + 1));
		records[0].begin_set();
		records[1].begin_set();
	}
	records[0].begin_round();
	records[1].begin_round();
	if (new_set || (style_switch > 0.0f && (float)(next_random() % 1000u) / 1000.0f < style_switch))
	{
		static const int shares[4] = { 10, 30, 60, 90 };
		bait_real_share = shares[next_random() % 4u];
		bait_anti_air = next_random() % 4u != 0u;
		const uint32_t roll = next_random() % 100u;
		wake_style = roll < 40 ? WAKE_BLOCK : roll < 65 ? WAKE_REVERSAL : roll < 80 ? WAKE_THROW : roll < 90 ? WAKE_JUMP
			: WAKE_POKE;
		if (const char *style = std::getenv("SSF2T_WAKE_STYLE"))
			wake_style = (waker_style)std::atoi(style);    /* (0 block, 1 reversal, 2 throw, 3 jump, 4 poke) */
		gap_react = 6 + 2 * (int)(next_random() % 4u);
		if (const char *react = std::getenv("SSF2T_GAP_REACT"))
			gap_react = std::atoi(react);
		/* (SSF2T_BAIT_STYLE "SHARE,ANTI_AIR": one style every round, for measuring what a memory makes of it) */
		if (const char *style = std::getenv("SSF2T_BAIT_STYLE"))
		{
			int share = 50, anti = 1;
			std::sscanf(style, "%d,%d", &share, &anti);
			bait_real_share = share;
			bait_anti_air = anti != 0;
		}
	}
	/* (a place from the bank begins as it was kept: the frames of nothing that vary an opening would let a fireball
	    on its way arrive before it is seen) */
	for (int frame = 0; frame < (from_bank ? 0 : jitter); frame++)
	{
		idle_controls();
		step_frame();
		round_frames++;
	}
	if (!seen_kept)
		fill_history();
}

/* Who won, 0 or 1, or 2 for nobody: a knockout (a life below nothing), or the life left when the clock runs out */
int winner_now()
{
	const int one = life_of(0), two = life_of(1);

	if (one < 0 && two < 0)
		return 2;
	if (one < 0)
		return 1;
	if (two < 0)
		return 0;
	if (one == two)
		return 2;
	return one > two ? 0 : 1;
}

/* One decision: the actions taken up by whichever side is free, then DECISION_FRAMES frames worked (fewer if the
   round ends in them). The rewards are the damage each dealt less what it took, and the round's own at its end. */
struct outcome
{
	float reward[2];
	int frames, winner;
	bool done, busy[2];
	bool set_over;      /* (the round's end the set's too: answered as done 2) */
};

/* A side's facts for its set record, the frame now */
set_facts facts_of(int side)
{
	const uint32_t base = RAM_PLAYER[side];
	set_facts f;
	f.x = signed16(base + PLAYER_X);
	f.y = signed16(base + PLAYER_Y);
	f.life = signed16(base + PLAYER_LIFE);
	f.state = ram8(base + PLAYER_STATE);
	f.reaction = ram8(base + PLAYER_REACTION);
	f.attack_out = attack_out(side);
	f.projectile = projectile_of(side) != 0;
	return f;
}

/* (--bot lock: side two's controls frame by frame, not as actions: below, by the bots) */
bool lock_bot = false, lock_live = true;
uint16_t lock_pad(int side);
bool waker_bot = false;
bool waker_pad(int side, uint16_t *pad);

outcome step_actions(const int actions[2])
{
	outcome out = {};
	const int before[2] = { life_of(0), life_of(1) };
	const bool shaped = shaping > 0.0f || corner_shaping > 0.0f;
	const float held[2] = { shaped ? potential(0) : 0.0f, shaped ? potential(1) : 0.0f };

	out.winner = 2;
	for (int side = 0; side < 2; side++)
	{
		side_work &mine = work[side];

		out.busy[side] = mine.at < mine.frames;
		if (out.busy[side])
			continue;
		if (raw_mode && raw_side[side])
		{
			if (hybrid_mode && actions[side] >= RAW_ACTIONS && actions[side] < RAW_ACTIONS + HYBRID_COUNT)
			{
				/* (one of the specials: its frames, as the actions above have them) */
				const action &taken = ACTIONS[hybrid_action[actions[side] - RAW_ACTIONS]];
				const int normal = cancel_as_normal(taken.name, ram8(RAM_PLAYER[side] + PLAYER_STATE));

				if (normal >= 0)
				{
					raw_pads(normal, &mine.pad[0], &mine.pad[1]);
					mine.frames = RAW_DECISION;
				}
				else
				{
					std::memcpy(mine.pad, taken.pad, sizeof(mine.pad));
					mine.frames = taken.frames;
				}
				mine.at = 0;
				continue;
			}
			raw_pads(actions[side] < 0 || actions[side] >= RAW_ACTIONS ? RAW_BUTTONS * 4 : actions[side], &mine.pad[0],
				&mine.pad[1]);
			mine.frames = RAW_DECISION;
			mine.at = 0;
			continue;
		}
		const action &taken = ACTIONS[actions[side] < 0 || actions[side] >= ACTION_COUNT ? 0 : actions[side]];

		std::memcpy(mine.pad, taken.pad, sizeof(mine.pad));
		mine.frames = taken.frames;
		mine.at = 0;
	}
	/* (SSF2T_ODD_STEP: side one's "raw_5_LK"... no: its action RAW_ACTIONS - 1 (raw_9_HK) made a single frame of
	    nothing, for measuring whether a link needs an odd frame, which a step of two never gives) */
	static const bool odd_step = std::getenv("SSF2T_ODD_STEP") != nullptr;
	const int frames_now = raw_mode && odd_step && actions[0] == RAW_ACTIONS - 1 ? 1 : raw_mode ? RAW_DECISION : DECISION_FRAMES;
	if (frames_now == 1)
		work[0].frames = work[0].at = 0;
	for (int frame = 0; frame < frames_now; frame++)
	{
		uint16_t pads[2] = { 0u, 0u };
		bool right[2];

		for (int side = 0; side < 2; side++)
		{
			side_work &mine = work[side];
			const int my_x = signed16(RAM_PLAYER[side] + PLAYER_X);
			const int their_x = signed16(RAM_PLAYER[1 - side] + PLAYER_X);

			right[side] = my_x <= their_x;
			if (mine.at < mine.frames)
				pads[side] = mine.pad[mine.at++];
		}
		if (lock_bot && lock_live)
			pads[1] = lock_pad(1);
		if (waker_bot && lock_live)
			waker_pad(1, &pads[1]);
		hold_pads(pads, right);
		own_frame(pads);
		const int x_before[2] = { signed16(RAM_PLAYER[0] + PLAYER_X), signed16(RAM_PLAYER[1] + PLAYER_X) };
		const int meter_before[2] = { ram8(RAM_PLAYER[0] + PLAYER_SPECIAL_METER),
			ram8(RAM_PLAYER[1] + PLAYER_SPECIAL_METER) };
		step_frame();
		/* (SSF2T_SPECIAL_TRACE: side one's special id (Ryu's record, 0x88: moves.h's) on stderr as each special
		    begins, for testing which special a motion made) */
		static const bool special_trace = std::getenv("SSF2T_SPECIAL_TRACE") != nullptr;
		if (special_trace)
		{
			static uint8_t state_was = 0;
			const uint8_t state = ram8(RAM_PLAYER[0] + PLAYER_STATE);
			if (state == 0x0C && state_was != 0x0C)
				std::fprintf(stderr, "special %d\n", (int)ram8(RAM_PLAYER[0] + 0x88u));
			state_was = state;
		}
		if (meter_weight > 0.0f && in_a_fight())
			for (int side = 0; side < 2; side++)
			{
				const int built = (int)ram8(RAM_PLAYER[side] + PLAYER_SPECIAL_METER) - meter_before[side];
				if (built > 0 && built <= METER_FULL)
				{
					out.reward[side] += meter_weight * (float)built / (float)METER_FULL;
				}
			}
		if (push_weight > 0.0f)
			for (int side = 0; side < 2; side++)
			{
				const int other = 1 - side;
				const uint8_t state = ram8(RAM_PLAYER[other] + PLAYER_STATE);
				if ((state != 0x08u && state != 0x0Eu) || signed16(RAM_PLAYER[other] + PLAYER_Y) > 44)
					continue;
				const int away = x_before[other] >= x_before[side] ? 1 : -1;
				const int moved = (signed16(RAM_PLAYER[other] + PLAYER_X) - x_before[other]) * away;
				if (moved > 0 && moved < 16)
				{
					out.reward[side] += push_weight * (float)moved / 100.0f;
					out.reward[other] -= push_weight * (float)moved / 100.0f;
				}
			}
		if (near_knockdown_bonus > 0.0f)
			for (int down = 0; down < 2; down++)
			{
				const uint32_t base = RAM_PLAYER[down];
				const uint8_t state = ram8(base + PLAYER_STATE), reaction = ram8(base + PLAYER_REACTION);
				const bool stunned = (state == 0x0Eu && reaction != 6u && reaction != 8u) || state == 0x14u;
				if (stunned)
				{
					stun_frames[down]++;
					continue;
				}
				const int gap = std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));
				if (stun_frames[down] >= KNOCKDOWN_FRAMES && in_a_fight() && !ram8(base + PLAYER_DIZZY_BYTE)
					&& gap < NEAR_KNOCKDOWN)
				{
					out.reward[1 - down] += near_knockdown_bonus;
					out.reward[down] -= near_knockdown_bonus;
				}
				stun_frames[down] = 0;
			}
		remember_frame();
		ring_frame();
		if (set_record_on && in_a_fight())
		{
			const set_facts one = facts_of(0), two = facts_of(1);
			records[0].frame(one, two);
			records[1].frame(two, one);
		}
		if (answer_bonus > 0.0f)
		{
			const bool shots_now[2] = { projectile_of(0) != 0, projectile_of(1) != 0 };
			for (int side = 0; side < 2; side++)
			{
				const uint16_t theirs = projectile_of(1 - side);
				const int my_x = signed16(RAM_PLAYER[side] + PLAYER_X);
				const int facing = my_x <= signed16(RAM_PLAYER[1 - side] + PLAYER_X) ? 1 : -1;
				const int ahead = theirs ? ((projectile_x(theirs) - my_x) * facing > 0 ? 1 : -1) : 0;
				if (ahead && shot_side_was[side] && ahead != shot_side_was[side] && signed16(RAM_PLAYER[side] + PLAYER_Y) > 44)
					out.reward[side] += answer_bonus;    /* (it went beneath: jumped) */
				shot_side_was[side] = ahead;
				if (shots_were[0] && shots_were[1] && !shots_now[0] && !shots_now[1])
					out.reward[side] += answer_bonus;    /* (both gone at once: traded) */
			}
			shots_were[0] = shots_now[0];
			shots_were[1] = shots_now[1];
		}
		if (corner_cost > 0.0f)
			for (int side = 0; side < 2; side++)
				if (wall_behind(side) < CORNERED)
					out.reward[side] -= corner_cost;
		round_frames++;
		out.frames++;
		if (!in_a_fight() || round_frames >= ROUND_FRAMES_MOST)
		{
			out.done = true;
			break;
		}
	}
	for (int side = 0; side < 2; side++)
	{
		const int dealt = before[1 - side] - life_of(1 - side), taken = before[side] - life_of(side);

		out.reward[side] += ((float)dealt - TAKEN_WORTH * (float)taken) / (float)LIFE_FULL;    /* (on any bonus) */
		if (shaped)
		{
			/* (nought at the end of a round, which is what makes the form leave the best policy alone; the
			    potential carries its own weights, --shaping's and --corner's) */
			const float now = out.done ? 0.0f : potential(side);

			out.reward[side] += shape_gamma * now - held[side];
		}
	}
	if (out.done)
	{
		out.winner = winner_now();
		records[0].end_round(out.winner == 0);
		records[1].end_round(out.winner == 1);
		out.set_over = --set_left <= 0;
		if (out.winner != 2)
		{
			out.reward[out.winner] += 1.0f;
			out.reward[1 - out.winner] -= 1.0f;
		}
		else
		{
			out.reward[0] -= DRAWN_COST;
			out.reward[1] -= DRAWN_COST;
		}
	}
	return out;
}

/* ---- the pipe ---- */

/* the record a request is answered with: every field four bytes, so that both ends agree on its shape with no
   word about how a compiler pads things */
struct reply
{
	float obs[2][FIELDS];
	float reward[2];
	int32_t frames;
	int32_t done;
	int32_t winner;
	int32_t busy[2];
};

bool read_exactly(void *into, size_t bytes)
{
	uint8_t *at = (uint8_t *)into;

	while (bytes)
	{
		const size_t got = std::fread(at, 1u, bytes, stdin);

		if (!got)
			return false;
		at += got;
		bytes -= got;
	}
	return true;
}

/* (the reply's size: its fields are --raw's own where it is on; with --two-macro side two is shown the actions'
    view, and each side's is written to the larger of the two, the rest nought) */
bool two_macro;
int reply_fields()
{
	const int raw_fields = RAW_FIELDS + (set_record_on ? SET_RECORD_FIELDS : 0);
	if (raw_mode && two_macro)
		return raw_fields > FIELDS ? raw_fields : FIELDS;
	return raw_mode ? raw_fields : FIELDS;
}

void answer(const outcome &out)
{
	static float shown[2][RAW_FIELDS + SET_RECORD_FIELDS > FIELDS ? RAW_FIELDS + SET_RECORD_FIELDS : FIELDS];
	const float rewards[2] = { out.reward[0], out.reward[1] };
	const int32_t tail[5] = { out.frames, out.done ? (out.set_over ? 2 : 1) : 0, out.winner, out.busy[0] ? 1 : 0,
		out.busy[1] ? 1 : 0 };

	for (int side = 0; side < 2; side++)
	{
		std::memset(shown[side], 0, sizeof(shown[side]));
		if (raw_mode && raw_side[side])
		{
			raw_view_of(side, shown[side]);
			if (set_record_on)
				records[side].fields(shown[side] + RAW_FIELDS);
		}
		else
			view_of(side, shown[side]);
		std::fwrite(shown[side], sizeof(float), (size_t)reply_fields(), stdout);
	}
	std::fwrite(rewards, sizeof(rewards), 1u, stdout);
	std::fwrite(tail, sizeof(tail), 1u, stdout);
	std::fflush(stdout);
}

/* ---- the bots: side two played by a script, to find what a learner does not answer ---- */

/* A learner is only as good as what it has had to answer, and self-play and the Shadows of people's play never
   once walked up and threw it: a person found that the network could be thrown to death, which no number had
   said. Each bot here does one thing a person might do, relentlessly, from the game itself and with no delay,
   choosing among the same actions a learner has, so that what it exposes can be measured and trained against.
     thrower   walks in guarding (blocking whatever comes, walking on whenever nothing does) and throws once in
               reach, or now and then a jab first and the throw while the other side is still guarding it: the
               walk-up throw a person beat the network with, which a thrower walking straight in never showed
     jumper    jumps in with a roundhouse from mid range, sweeps on landing, walks in otherwise
     zoner     keeps its distance and throws fireballs of every strength, backs off when crowded, and answers a
               jump with a Shoryuken
     punisher  holds the middle distance guarding low, and sweeps the moment a move of the other side's is
               recovering within reach
     footsies  walks in to the edge of poke range and out of it again, over and over, and now and then whiffs a
               light attack or throws a poke there: the bait a whiff punisher feeds on, and the test of whether
               the other side is drawn into whiffing or punishes the whiffs it is shown
     presser   walks forward without stopping, taking ground, and pokes a crouching medium kick from the edge of
               its reach: a person found the network gives ground to a side that only walks at it until it is in
               the corner, and blocks a poke from the edge of its reach and is pushed back for it
     cornerer  the person's own: pokes the crouching medium kick from the edge of its reach until the other side's
               back is to the wall, then walks in and throws it as it crouches there, again and again (a replay
               had 15 of a person's 18 throws in the corner, the network crouching, three and four in a row)
     fireballer a person's again: keeps 150 to 220 pixels, standing, and throws a fireball whenever none of its
               own is out, Shoryukens a jump, pokes away a side that comes near, and now and then walks in on a side cornered and throws it (a
               replay had the network walk itself into the corner away from a person standing their ground at
               190 pixels throwing a fireball a second, block there for fifteen seconds, lose 17 lives to chip
               and be thrown four times) */
int action_called(const char *name);    /* (below) */
enum bot_kind { BOT_NONE, BOT_THROWER, BOT_JUMPER, BOT_ZONER, BOT_PUNISHER, BOT_FOOTSIES, BOT_PRESSER, BOT_CORNERER,
	BOT_FIREBALLER, BOT_LOCKDOWN, BOT_SWEEPER, BOT_LOCK, BOT_JUMPIN, BOT_BAITER, BOT_HOPPER, BOT_TURTLE, BOT_WAKER };
constexpr int POKE_REACH = 108;    /* the crouching medium kick's reach: it connects from 104, not from 113 (measured) */
constexpr int FOOTSIES_IN = 95, FOOTSIES_OUT = 145;    /* the edge of poke range, and out of it */
bot_kind bot = BOT_NONE;
constexpr int THROW_GAP = 40;          /* Ryu's throw reaches this far, centre to centre (measured: --bot thrower) */

/* (how near a side in the air has come when the lockdown bot's Shoryuken goes up: SSF2T_LOCKDOWN_DP, for measuring) */
int lockdown_dp()
{
	static const int near = std::getenv("SSF2T_LOCKDOWN_DP") ? std::atoi(std::getenv("SSF2T_LOCKDOWN_DP")) : 140;
	return near;
}

/* (how low a side coming down from a jump is when the sweeper's sweep goes out: SSF2T_SWEEP_Y, for measuring) */
int sweep_below()
{
	static const int below = std::getenv("SSF2T_SWEEP_Y") ? std::atoi(std::getenv("SSF2T_SWEEP_Y")) : 52;
	return below;
}

/* What a bot follows of the fight, looked at every step, whether or not it is free to choose: what it sees while it
   is still working an action would otherwise be missed */
void bot_look(int side)
{
	const uint32_t mine = RAM_PLAYER[side], theirs = RAM_PLAYER[1 - side];
	const int gap = std::abs(signed16(mine + PLAYER_X) - signed16(theirs + PLAYER_X));
	const int my_y = signed16(mine + PLAYER_Y), their_y = signed16(theirs + PLAYER_Y);
	const uint8_t my_state = ram8(mine + PLAYER_STATE), my_reaction = ram8(mine + PLAYER_REACTION);
	const bool blocking = my_state == 0x08u || (my_state == 0x0Eu && (my_reaction == 6u || my_reaction == 8u));
	const bool down = (my_state == 0x0Eu && !blocking) || my_state == 0x14u;
	const bool airborne = my_y > 44 || my_state == 0x04u;

	const int elapsed = std::max(1, round_frames - bot_state.looked_at);
	bot_state.watch.look(their_y > 44 || ram8(theirs + PLAYER_STATE) == 0x04u, gap, elapsed);
	bot_state.looked_at = round_frames;

	if (bot_state.was_down && !down)
		bot_state.since_up = 0;
	else
		bot_state.since_up++;
	bot_state.was_down = down;
	/* (a gap: from a block's end, how long the attacker has stayed idle; past GAP_WINDOW it is no longer one) */
	const uint8_t their_state = ram8(theirs + PLAYER_STATE);
	const bool they_idle = !attack_out(1 - side) && their_state != 0x0Au && their_state != 0x0Cu
		&& !(their_y > 44 || their_state == 0x04u) && !projectile_of(1 - side);
	if (blocking)
		bot_state.block_ended = false;
	else if (bot_state.was_blocking)
	{
		bot_state.block_ended = true;
		bot_state.since_block_end = 0;
		bot_state.idle_run = they_idle ? elapsed : 0;
	}
	else if (bot_state.block_ended)
	{
		bot_state.since_block_end += elapsed;
		bot_state.idle_run = they_idle ? bot_state.idle_run + elapsed : 0;
		if (bot_state.since_block_end > GAP_WINDOW)
			bot_state.block_ended = false;
	}
	bot_state.was_blocking = blocking;

	if (airborne && !bot_state.airborne)
		bot_state.pressed = next_random() % 100u >= 40u;    /* (this jump's Fierce decided, 60% empty) */
	if (my_state == 0x0Eu || my_state == 0x14u)
		bot_state.pressed = true;    /* (hit out of its jump, or into the air: nothing to press) */
	if (airborne)
		bot_state.guarding = bot == BOT_HOPPER ? 14 : 16;
	else if (bot_state.guarding > 0)
		bot_state.guarding -= 2;
	bot_state.airborne = airborne;
	bot_state.coming_down = my_y < bot_state.my_y;
	bot_state.my_y = my_y;
	bot_state.falling = their_y < bot_state.their_y;
	bot_state.their_y = their_y;
}

/* What a bot does next. Asked only when it is free: a choice made while an action is still worked is dropped, and
   the bot would take it as done */
int bot_action(int side)
{
	static int named[64];
	static bool known;
	enum { WAIT, FORWARD, BACK, CROUCH_BACK, JUMP_IN, SWEEP, POKE, THROW, HADO_JAB, HADO_MED, HADO_STRONG, SHORYU,
		JAB, SHORT, POKE_PUNCH, JUMP_EMPTY, FIERCE, ROUNDHOUSE_NORMAL, CROUCH_FIERCE, STRONG_NORMAL, FORWARD_NORMAL,
		JUMP_UP, JUMP_BACK };
	if (!known)
	{
		const char *const names[] = { "wait", "forward", "back", "crouch_back", "jump_in_roundhouse",
			"crouch_roundhouse", "crouch_forward_kick", "throw", "hadouken_jab", "hadouken_medium",
			"hadouken_strong", "shoryuken_strong", "jab", "short", "crouch_medium_punch", "jump_forward",
			"strong", "roundhouse", "crouch_strong", "medium_punch", "forward_kick", "jump_up", "jump_back" };
		for (int index = 0; index < (int)(sizeof(names) / sizeof(names[0])); index++)
			named[index] = std::max(0, action_called(names[index]));
		known = true;
	}
	const int other = 1 - side;
	const uint32_t mine = RAM_PLAYER[side], theirs = RAM_PLAYER[other];
	const int gap = std::abs(signed16(mine + PLAYER_X) - signed16(theirs + PLAYER_X));
	const uint8_t their_state = ram8(theirs + PLAYER_STATE);
	const bool they_fly = signed16(theirs + PLAYER_Y) > 44 || their_state == 0x04u;
	const bool they_stunned = their_state == 0x0Eu || their_state == 0x14u;
	const bool they_attack = attack_out(other);
	const bool they_move = their_state == 0x0Au || their_state == 0x0Cu;
	const bool they_recover = they_move && tracks[other].box_seen && !they_attack;
	const uint32_t roll = next_random() % 100u;
	/* (a gap taken once it has been seen for the round's reaction time, gap_react: until then the defender goes on as
	    it would, and a string that goes on in time closes it) */
	const bool block_ended = bot_state.block_ended && bot_state.idle_run >= gap_react;
	if (block_ended)
		bot_state.block_ended = false;
	/* (every bot's anti-air, the person's: a normal into a jump coming in, as corner_lock.h's anti_air_normal has it) */
	if (bot != BOT_LOCK && bot != BOT_JUMPER && bot != BOT_JUMPIN && bot != BOT_HOPPER && (bot != BOT_BAITER || bait_anti_air)
		&& !they_stunned)
	{
		const int normal = anti_air_normal(gap, signed16(theirs + PLAYER_Y), bot_state.watch.frames_in,
			bot_state.watch.coming_in(gap));
		if (normal)
			return named[normal == 1 ? ROUNDHOUSE_NORMAL : CROUCH_FIERCE];
	}

	switch (bot)
	{
	case BOT_THROWER:
	{
		const bool they_guard = their_state == 0x08u
			|| (their_state == 0x0Eu && (ram8(theirs + PLAYER_REACTION) == 6u || ram8(theirs + PLAYER_REACTION) == 8u));
		if (they_fly || (they_stunned && !they_guard))
			return named[WAIT];
		if ((they_attack || they_move) && !they_recover)
			return named[CROUCH_BACK];
		if (gap <= THROW_GAP)
			return named[THROW];
		if (gap <= 70 && !they_guard && roll < 30)
			return named[JAB];        /* (a tick: the throw comes while it is still guarding) */
		return named[FORWARD];
	}
	case BOT_JUMPER:
		if (they_stunned)
			return named[WAIT];
		if (gap < 70)
			return named[SWEEP];
		if (gap >= 110 && gap <= 200 && roll < 60)
			return named[JUMP_IN];
		return named[FORWARD];
	case BOT_ZONER:
		if (they_fly && gap < 140)
			return named[SHORYU];
		if (they_attack || they_move)
			return named[CROUCH_BACK];
		if (gap < 90)
			return named[roll < 70 ? BACK : SWEEP];
		if (projectile_of(side))
			return named[CROUCH_BACK];
		return named[roll < 34 ? HADO_JAB : roll < 67 ? HADO_MED : HADO_STRONG];
	case BOT_PUNISHER:
		if (they_recover && gap < 130)
			return named[gap < 110 ? SWEEP : POKE];
		if (they_attack || they_fly)
			return named[CROUCH_BACK];
		if (gap > 150)
			return named[FORWARD];
		if (gap < 100)
			return named[BACK];
		return named[CROUCH_BACK];
	case BOT_FOOTSIES:
		if (they_attack || they_fly)
			return named[CROUCH_BACK];
		if (gap <= FOOTSIES_IN)
			bot_state.going_in = false;
		else if (gap >= FOOTSIES_OUT)
			bot_state.going_in = true;
		if (gap < FOOTSIES_OUT + 10 && roll < 16)
		{
			const uint32_t which = next_random() % 4u;    /* a light attack whiffed, or a poke */
			return named[which == 0 ? JAB : which == 1 ? SHORT : which == 2 ? POKE : POKE_PUNCH];
		}
		return named[bot_state.going_in ? FORWARD : BACK];
	case BOT_CORNERER:
	{
		const int their_x = signed16(theirs + PLAYER_X), my_x = signed16(mine + PLAYER_X);
		const int their_wall = their_x <= my_x ? their_x - STAGE_LEFT : STAGE_RIGHT - their_x;
		if (they_stunned || they_fly)
			return named[WAIT];
		if (they_attack)
			return named[CROUCH_BACK];
		/* (in the corner, as the replay has it: walking straight in, nothing pressed on the way, the throw on
		    arrival. The person throws with the stick back, which no action here has: the throw toward is the
		    same throw, the one thrown landing back in the corner rather than out of it) */
		if (their_wall < CORNERED)
			return named[gap <= THROW_GAP && !they_move ? THROW : FORWARD];
		return named[gap <= POKE_REACH ? POKE : FORWARD];
	}
	case BOT_FIREBALLER:
	{
		bool &walking_in = bot_state.walking_in;
		const int their_x = signed16(theirs + PLAYER_X), my_x = signed16(mine + PLAYER_X);
		const int their_wall = their_x <= my_x ? their_x - STAGE_LEFT : STAGE_RIGHT - their_x;
		if (they_fly && gap < 150)
			return named[SHORYU];
		if (they_stunned)
		{
			walking_in = false;
			return named[WAIT];
		}
		if (they_attack)
			return named[CROUCH_BACK];
		if (their_wall < CORNERED && !walking_in && roll < 6)
			walking_in = true;
		if (walking_in)
		{
			if (their_wall >= CORNERED)
				walking_in = false;
			else
				return named[gap <= THROW_GAP && !they_move ? THROW : FORWARD];
		}
		if (!projectile_of(side) && gap >= 140 && gap <= 240)
			return named[roll < 40 ? HADO_JAB : roll < 70 ? HADO_MED : HADO_STRONG];
		if (gap > 220)
			return named[FORWARD];
		if (gap <= POKE_REACH)
			return named[roll < 60 ? POKE : SWEEP];    /* (come too near, and it is poked away, as the person did) */
		if (gap < 150)
			return named[BACK];
		return named[WAIT];
	}
	case BOT_LOCKDOWN:
	{
		/* (the person's lock, as the replay against the hybrid network has it: walk it into the corner, then stand
		    off at a fireball's distance and throw one whenever none is out, a Shoryuken for whatever jumps in, and
		    now and then a walk in for the throw) */
		bool &walking_in = bot_state.walking_in;
		const int their_x = signed16(theirs + PLAYER_X), my_x = signed16(mine + PLAYER_X);
		const int their_wall = their_x <= my_x ? their_x - STAGE_LEFT : STAGE_RIGHT - their_x;
		if (they_fly && gap < lockdown_dp())
			return named[SHORYU];
		if (they_stunned)
		{
			walking_in = false;
			return named[WAIT];
		}
		if (they_attack)
			return named[CROUCH_BACK];
		if (their_wall >= CORNERED)
		{
			walking_in = false;
			if (gap <= POKE_REACH)
				return named[roll < 50 ? POKE : FORWARD];
			if (!projectile_of(side) && gap >= 150 && roll < 20)
				return named[roll < 10 ? HADO_JAB : HADO_STRONG];
			return named[FORWARD];
		}
		/* (in the corner it stands where the person stood, 185 pixels off, give or take, and throws the next as
		    soon as it can, every 42 to 44 frames in the replay: nothing else, which is the lock) */
		if (!walking_in && next_random() % 1000u < 4u)
			walking_in = true;
		if (walking_in)
			return named[gap <= THROW_GAP && !they_move ? THROW : FORWARD];
		if (gap <= POKE_REACH)
			return named[roll < 60 ? POKE : BACK];
		if (!projectile_of(side) && gap >= 150 && gap <= 230)
			return named[roll < 40 ? HADO_JAB : roll < 70 ? HADO_MED : HADO_STRONG];
		if (gap < 170)
			return named[BACK];
		if (gap > 205)
			return named[FORWARD];
		return named[WAIT];
	}
	case BOT_WAKER:
	{
		/* (okizeme's other side: getting up in the round's style, then blocking and taking the gaps, as the turtle
		    does; a reversal one takes them with a Shoryuken. The reversal on getting up is waker_pad's, frame by frame,
		    so that it comes out on the first frame it can) */
		const int since_up = bot_state.since_up;
		if (bot_state.was_down)
			return named[CROUCH_BACK];
		if (since_up <= 6)
		{
			/* (just up) */
			switch (wake_style)
			{
			case WAKE_THROW:
				return named[gap <= THROW_GAP + 6 ? THROW : CROUCH_BACK];
			case WAKE_JUMP:
				return named[since_up <= 1 ? JUMP_BACK : CROUCH_BACK];
			case WAKE_POKE:
				return named[gap <= POKE_REACH && since_up <= 1 ? POKE : CROUCH_BACK];
			default:
				return named[CROUCH_BACK];
			}
		}
		if (they_stunned)
			return named[gap <= POKE_REACH ? SWEEP : WAIT];
		if (block_ended && !they_attack && !they_fly && !projectile_of(other) && gap < 110)
		{
			if (wake_style == WAKE_REVERSAL && gap < 80)
				return named[SHORYU];
			if (!they_move)
				return named[gap <= THROW_GAP + 4 ? THROW : gap <= POKE_REACH ? (roll < 50 ? POKE : SWEEP) : CROUCH_BACK];
		}
		if (they_recover && gap < 120)
			return named[SWEEP];
		if (gap > 170 && roll < 40)
			return named[FORWARD];
		if (gap > 130 && gap <= 170 && roll < 6)
			return named[POKE];
		return named[CROUCH_BACK];
	}
	case BOT_TURTLE:
	{
		/* (one who blocks and waits for a gap: crouching to block whatever comes, and the moment its block ends with
		    the attacker doing nothing - a lone normal, a gap in a string - a throw if near, a poke or a sweep if in
		    reach. A string with no gap, or a special cancelled out of a normal to push it away, is never punished,
		    and since it goes on blocking after a light attack, a throw then catches it: blockstrings, cancels and
		    tick throws pay against it, and nothing else of an attack does) */
		if (they_stunned)
			return named[gap <= POKE_REACH ? SWEEP : WAIT];
		if (block_ended && !they_attack && !they_move && !they_fly && !projectile_of(other))
			return named[gap <= THROW_GAP + 4 ? THROW : gap <= POKE_REACH ? (roll < 50 ? POKE : SWEEP) : CROUCH_BACK];
		if (they_recover && gap < 120)
			return named[SWEEP];
		if (gap > 170 && roll < 40)
			return named[FORWARD];
		if (gap > 130 && gap <= 170 && roll < 6)
			return named[POKE];
		return named[CROUCH_BACK];
	}
	case BOT_HOPPER:
	{
		/* (the person's neutral jump in front of it, which it answered with a Shoryuken that could not reach: a jump
		    straight up from 60 to 140 pixels, the block held on landing, and a whiffed Shoryuken swept as it comes
		    down; now and then a real jump in from further out, so that the Shoryuken is still right for those) */
		if (bot_state.airborne)
			return named[CROUCH_BACK];
		if (they_recover && gap < 130)
			return named[SWEEP];
		if (bot_state.guarding > 0)
			return named[CROUCH_BACK];
		if (they_stunned)
			return named[WAIT];
		if ((they_attack || they_move) && !they_recover)
			return named[CROUCH_BACK];
		if (gap >= 60 && gap <= 140 && roll < 35)
			return named[JUMP_UP];
		if (gap >= 160 && gap <= 220 && roll < 8)
			return named[JUMP_EMPTY];
		if (gap > 140)
			return named[roll < 70 ? FORWARD : WAIT];
		if (gap < 60)
			return named[roll < 50 ? BACK : CROUCH_BACK];
		return named[roll < 50 ? WAIT : BACK];
	}
	case BOT_BAITER:
		/* (the person's mid-range bait, as the replay against hybrid_ryu_12 has it: normals whiffed from 170 to 240
		    pixels, which the network took for fireballs and jumped, anti-aired; mixed with real fireballs, in the
		    round's own share; Shoryuken for a jump that gets close) */
		if (they_stunned)
			return named[WAIT];
		if (they_fly && gap < 90 && bait_anti_air)
			return named[SHORYU];
		if (they_attack)
			return named[CROUCH_BACK];
		if (gap > 240)
			return named[FORWARD];
		if (gap < 170)
			return named[gap <= POKE_REACH && roll < 30 ? POKE : BACK];
		if (roll < 30)
		{
			if (!projectile_of(side) && (int)(next_random() % 100u) < bait_real_share)
				return named[roll < 15 ? HADO_JAB : HADO_STRONG];
			const uint32_t which = next_random() % 4u;
			return named[which == 0 ? STRONG_NORMAL : which == 1 ? FORWARD_NORMAL : which == 2 ? POKE : FIERCE];
		}
		return named[roll < 60 ? WAIT : roll < 80 ? FORWARD : BACK];
	case BOT_JUMPIN:
		/* (the person's answer to a late Shoryuken, and to Jab Shoryukens at close range, as the replay against
		    hybrid_ryu_5 has it: a jump in from 170 to 235 pixels, empty (the network answers those late: it goes by the
		    attack out more than by the jump) or with a late Fierce, down-back held in the air so that whatever comes up as it lands is blocked, and its recovery swept) */
	{
		if (bot_state.airborne)
		{
			/* (the Fierce, when it comes, late: on the way down, low, as a deep jump-in's) */
			if (bot_state.coming_down && bot_state.my_y < 75 && !bot_state.pressed)
			{
				bot_state.pressed = true;
				return named[FIERCE];
			}
			return named[CROUCH_BACK];
		}
		if (they_recover && gap < 130)
			return named[SWEEP];
		if (bot_state.guarding > 0)
			return named[CROUCH_BACK];    /* (landed: blocking, whatever is or is not coming, as the person does) */
		if (they_stunned)
			return named[WAIT];
		if ((they_attack || they_move) && !they_recover)
			return named[CROUCH_BACK];
		if (gap < 60)
			return named[roll < 40 ? SWEEP : roll < 70 ? CROUCH_BACK : JAB];    /* (a bait now and then) */
		if (gap >= 170 && gap <= 235 && roll < 40)
			return named[JUMP_EMPTY];
		return named[gap > 235 ? FORWARD : roll < 70 ? WAIT : FORWARD];
	}
	case BOT_LOCK:
		return named[WAIT];    /* (its controls are lock_pad's, frame by frame) */
	case BOT_SWEEPER:
	{
		/* (the person's answer to a jump, as the replay against hybrid_ryu_5 has it: a fireball from 210 to 270
		    pixels, the jump over it let come, and a sweep (crouching Roundhouse) as it lands - 69 of the 139 times
		    it was hit coming down - or a Shoryuken if it comes in close) */
		if (they_fly)
		{
			if (gap < 70)
				return named[SHORYU];
			if (bot_state.falling && gap < 150 && bot_state.their_y < sweep_below())
				return named[SWEEP];
			return named[WAIT];
		}
		if (they_stunned)
			return named[WAIT];
		if (they_attack)
			return named[CROUCH_BACK];
		if (gap <= POKE_REACH)
			return named[roll < 50 ? SWEEP : BACK];
		if (!projectile_of(side) && gap >= 200 && gap <= 290)
			return named[roll < 40 ? HADO_JAB : roll < 70 ? HADO_MED : HADO_STRONG];
		if (gap < 220)
			return named[BACK];
		if (gap > 280)
			return named[FORWARD];
		return named[WAIT];
	}
	case BOT_PRESSER:
		if (they_stunned)
			return named[WAIT];
		return named[gap <= POKE_REACH ? POKE : FORWARD];
	default:
		return named[WAIT];
	}
}

/* The waker's reversal: down, in the reversal style, the Shoryuken's motion made every frame (forward, down,
   down-forward and Fierce, again and again) so that it comes out on the first frame it is up, as a person's
   reversal does; repeating the action instead had it come out on the first frame only one time in three. False,
   and the action's own controls left, at any other time */
bool waker_pad(int side, uint16_t *pad)
{
	if (wake_style != WAKE_REVERSAL)
		return false;
	const uint32_t mine = RAM_PLAYER[side];
	const auto is_down = [&]() {
		const uint8_t state = ram8(mine + PLAYER_STATE), reaction = ram8(mine + PLAYER_REACTION);
		return (state == 0x0Eu && reaction != 6u && reaction != 8u) || state == 0x14u;
	};
	int &until_up = bot_state.until_up;    /* (found by looking ahead as it goes down) */
	const bool down = is_down();
	if (down && !bot_state.waker_down)
	{
		/* (as it goes down, the frames until it is up found by playing them out with no controls and putting the
		    game back: a person knows when they get up, and a reversal is the motion finished on that frame) */
		std::vector<uint8_t> now(game_state_save(nullptr, 0));
		game_state_save(now.data(), now.size());
		const bool was_recording = recording;
		recording = false;
		const uint16_t none[2] = { NONE, NONE };
		const bool right[2] = { true, true };
		until_up = -1;
		for (int frame = 1; frame <= 180; frame++)
		{
			hold_pads(none, right);
			step_frame();
			if (!is_down())
			{
				until_up = frame;
				break;
			}
		}
		game_state_load(now.data());
		recording = was_recording;
	}
	bot_state.waker_down = down;
	if (until_up < 0)
		return false;
	/* (forward, down, down-forward, and the punch with down-forward on the frame it gets up) */
	static const int press_at = std::getenv("SSF2T_REVERSAL_AT") ? std::atoi(std::getenv("SSF2T_REVERSAL_AT")) : 0;
	const int left = until_up--;
	if (left == press_at + 3)
		*pad = TOWARD;
	else if (left == press_at + 2)
		*pad = DOWN;
	else if (left == press_at + 1)
		*pad = (uint16_t)(DOWN | TOWARD);
	else if (left == press_at)
		*pad = (uint16_t)(DOWN | TOWARD | HP);
	else if (left < press_at)
	{
		until_up = -1;
		return false;
	}
	else
		*pad = (uint16_t)(DOWN | AWAY);
	return true;
}

/* The person's corner lock, frame by frame (ports/sdl2/corner_lock.h: the window's Shadow Battle plays the same) */
uint16_t lock_pad(int side)
{
	const uint32_t mine = RAM_PLAYER[side], theirs = RAM_PLAYER[1 - side];
	lock_seen seen;

	seen.gap = std::abs(signed16(mine + PLAYER_X) - signed16(theirs + PLAYER_X));
	seen.state = ram8(mine + PLAYER_STATE);
	seen.their_y = signed16(theirs + PLAYER_Y);
	seen.their_state = ram8(theirs + PLAYER_STATE);
	seen.shot = projectile_of(side) != 0;
	seen.their_attack = attack_out(1 - side);
	seen.special = ram8(mine + 0x88u);    /* (Ryu's: shadow.cpp's special_field) */
	jump_watch &watch = bot_state.lock_watch;
	watch.look(seen.their_y > 44 || seen.their_state == 0x04u, seen.gap);
	seen.jump_frames = watch.frames_in;
	seen.jump_coming_in = watch.coming_in(seen.gap);
	const uint16_t pad = lock_bot_state.pad(seen, next_random() % 100u);
	static speed_probe probe;
	if (std::getenv("SSF2T_SPEED_TRACE"))
		probe.step(ram8(RAM_ROUND_TIMER), seen.state, ram8(mine + 0x88u));
	if (std::getenv("SSF2T_LOCK_TRACE"))
		std::fprintf(stderr, "lock: state %02x special %d shot %d gap %3d pad %c%c%c%c%s%s\n", seen.state,
			ram8(mine + 0x88u), seen.shot, seen.gap,
			pad & LOCK_DOWN ? 'D' : '-', pad & LOCK_UP ? 'U' : '-', pad & LOCK_TOWARD ? 'F' : '-', pad & LOCK_AWAY ? 'B' : '-',
			pad & (LOCK_LP | LOCK_MP | LOCK_HP) ? " P" : "", pad & LOCK_HK ? " K" : "");
	return (uint16_t)((pad & LOCK_TOWARD ? TOWARD : 0) | (pad & LOCK_AWAY ? AWAY : 0) | (pad & LOCK_DOWN ? DOWN : 0)
		| (pad & LOCK_UP ? UP : 0) | (pad & LOCK_LP ? LP : 0) | (pad & LOCK_MP ? MP : 0) | (pad & LOCK_HP ? HP : 0)
		| (pad & LOCK_HK ? HK : 0));
}

int run_pipe()
{
	const int count = raw_mode ? RAW_ACTIONS + (hybrid_mode ? HYBRID_COUNT : 0) : ACTION_COUNT;
	std::printf("env 1 features=%d history=%d fields=%d actions=%d reply=%zu raw=%d twitch=%d decide=%d record=%d "
		"record_revision=%d\n", FEATURES, HISTORY, reply_fields(), count,
		(size_t)reply_fields() * 2 * sizeof(float) + 2 * sizeof(float) + 5 * sizeof(int32_t), raw_mode ? 1 : 0,
		twitch_delay, decide_delay, raw_mode && set_record_on ? SET_RECORD_FIELDS : 0, records[0].revision);
	std::printf("actions ");
	static const char *const stick_names = "123456789";
	static const char *const button_names[RAW_BUTTONS] = { "n", "LP", "MP", "HP", "LK", "MK", "HK" };
	for (int index = 0; index < count; index++)
		if (raw_mode && index >= RAW_ACTIONS)
			std::printf(",%s", HYBRID_SPECIALS[index - RAW_ACTIONS]);
		else if (raw_mode)
			std::printf("%sraw_%c_%s", index ? "," : "", stick_names[index / RAW_BUTTONS], button_names[index % RAW_BUTTONS]);
		else
			std::printf("%s%s", index ? "," : "", ACTIONS[index].name);
	std::printf("\n");
	std::fflush(stdout);
	for (;;)
	{
		uint8_t kind;

		if (!read_exactly(&kind, 1u))
			return 0;
		if (kind == 'Q')
			return 0;
		if (kind == 'R')
		{
			uint8_t jitter;
			outcome out = {};

			if (!read_exactly(&jitter, 1u))
				return 0;
			begin_round(jitter);
			out.winner = 2;
			answer(out);
		}
		else if (kind == 'S')
		{
			uint8_t given[2];

			if (!read_exactly(given, 2u))
				return 0;
			int actions[2] = { given[0], given[1] };
			if (bot != BOT_NONE)
			{
				bot_look(1);
				actions[1] = work[1].at >= work[1].frames ? bot_action(1) : 0;
			}
			answer(step_actions(actions));
		}
		else
		{
			std::fprintf(stderr, "the pipe said %u, which is not a request\n", kind);
			return 1;
		}
	}
}

/* ---- the checks ---- */

uint64_t seed = 1u;

uint32_t next_random()
{
	seed ^= seed << 13;
	seed ^= seed >> 7;
	seed ^= seed << 17;
	return (uint32_t)(seed >> 11);
}

/* Rounds of random actions: that a round ends, that damage is done, and how often each special asked for is a
   special done. Nothing here needs a learner, so a build can be checked on its own. */
void run_selftest(int rounds)
{
	std::vector<int> chosen(ACTION_COUNT, 0), came_out(ACTION_COUNT, 0);
	int wins[3] = { 0, 0, 0 }, frames = 0, dropped = 0, decisions = 0;
	double damage = 0.0;

	for (int round = 0; round < rounds; round++)
	{
		int actions[2] = { 0, 0 }, watching = -1, watch_left = 0;

		begin_round((int)(next_random() % 24u));
		for (;;)
		{
			const int before[2] = { life_of(0), life_of(1) };

			for (int side = 0; side < 2; side++)
				actions[side] = (int)(next_random() % (uint32_t)ACTION_COUNT);
			const bool free_now = work[0].at >= work[0].frames;
			const outcome out = step_actions(actions);

			decisions++;
			if (free_now)
			{
				chosen[(size_t)actions[0]]++;
				/* (a special was asked for: whether one is being done is looked for over its frames and a few
				   after, since the motion is longer than one decision) */
				if (ACTIONS[actions[0]].frames > DECISION_FRAMES)
				{
					watching = actions[0];
					watch_left = 4;
				}
			}
			else
				dropped++;
			if (watch_left && ram8(RAM_PLAYER[0] + PLAYER_STATE) == STATE_SPECIAL_MOVE)
			{
				came_out[(size_t)watching]++;
				watch_left = 0;
			}
			else if (watch_left)
				watch_left--;
			damage += (before[0] - life_of(0)) + (before[1] - life_of(1));
			frames += out.frames;
			if (out.done)
			{
				wins[out.winner]++;
				break;
			}
		}
	}
	std::fprintf(stderr, "%d rounds: %d frames (%.0f a round), %.0f damage, won %d/%d, %d drawn, %d of %d "
		"decisions dropped as busy\n", rounds, frames, (double)frames / rounds, damage, wins[0], wins[1], wins[2],
		dropped, decisions);
	std::fprintf(stderr, "the actions player one was given (a motion's share that came out as a special move):\n");
	for (int index = 0; index < ACTION_COUNT; index++)
	{
		const int taken = chosen[(size_t)index];

		if (ACTIONS[index].frames > DECISION_FRAMES)
			std::fprintf(stderr, "   %-22s %5d taken, %3d%% came out\n", ACTIONS[index].name, taken,
				taken ? 100 * came_out[(size_t)index] / taken : 0);
		else
			std::fprintf(stderr, "   %-22s %5d taken\n", ACTIONS[index].name, taken);
	}
}

/* The same actions from the same state twice: the game is the same both times or nothing learnt of it means
   anything */
bool check_determinism(int steps)
{
	std::vector<int> taken;
	std::vector<int> saw[2];

	for (int pass = 0; pass < 2; pass++)
	{
		seed = 12345u;
		begin_round(7);
		for (int step = 0; step < steps; step++)
		{
			int actions[2];

			for (int side = 0; side < 2; side++)
				actions[side] = (int)(next_random() % (uint32_t)ACTION_COUNT);
			const outcome out = step_actions(actions);

			saw[pass].push_back(life_of(0));
			saw[pass].push_back(life_of(1));
			saw[pass].push_back(signed16(RAM_PLAYER[0] + PLAYER_X));
			saw[pass].push_back(signed16(RAM_PLAYER[1] + PLAYER_X));
			if (out.done)
				break;
		}
	}
	const bool same = saw[0] == saw[1];

	std::fprintf(stderr, "the same %zu steps twice: %s\n", saw[0].size() / 4u,
		same ? "the same both times" : "NOT the same");
	return same;
}

/* What came of one action done on its own, the round left alone for 'offset' frames first: whether a special move
   was being done, and whether a projectile came out (and where its x is kept, which ports/sdl2/shadow.cpp and the
   capture writer disagree about) */
struct probe
{
	bool special, shot, hit_air;    /* hit_air: an attack box out while off the floor */
	int shot_at_0, shot_at_6, ryu_x;
};

bool probe_trace;

probe probe_action(int index, int offset)
{
	const action &taken = ACTIONS[index];
	probe out = {};

	begin_round(offset);
	for (int frame = 0; frame < taken.frames + 40; frame++)
	{
		uint16_t pads[2] = { 0u, 0u };
		bool right[2];

		for (int side = 0; side < 2; side++)
			right[side] = signed16(RAM_PLAYER[side] + PLAYER_X) <= signed16(RAM_PLAYER[1 - side] + PLAYER_X);
		if (frame < taken.frames)
			pads[0] = taken.pad[frame];
		hold_pads(pads, right);
		step_frame();
		if (probe_trace)
			std::fprintf(stderr, "      %3d: pad %03X in0 %04X state %02X phase %d x %4d y %3d anim %08X shot %04X\n",
				frame, pads[0], cps2_board.in0, ram8(RAM_PLAYER[0] + PLAYER_STATE),
				ram8(RAM_PLAYER[0] + PLAYER_STATE_PHASE), signed16(RAM_PLAYER[0] + PLAYER_X),
				signed16(RAM_PLAYER[0] + PLAYER_Y), ram32(RAM_PLAYER[0] + PLAYER_ANIM_PTR), projectile_of(0));
		if (ram8(RAM_PLAYER[0] + PLAYER_STATE) == STATE_SPECIAL_MOVE)
			out.special = true;
		if (attack_out(0) && signed16(RAM_PLAYER[0] + PLAYER_Y) > 44)
			out.hit_air = true;
		if (const uint16_t object = projectile_of(0))
		{
			if (!out.shot)
			{
				out.shot_at_0 = signed16(0xFF0000u | object);
				out.shot_at_6 = signed16(0xFF0000u | (object + OBJECT_X));
				out.ryu_x = signed16(RAM_PLAYER[0] + PLAYER_X);
			}
			out.shot = true;
		}
	}
	return out;
}

/* ---- what the Shadow does when it gets up ---- */

/* The game's own states (ports/sdl2/shadow.cpp names them the same way) */
enum { STATE_STAND = 0x00, STATE_CROUCH = 0x02, STATE_JUMP = 0x04, STATE_LAND = 0x06, STATE_BLOCK = 0x08,
	STATE_NORMAL = 0x0A, STATE_SPECIAL = 0x0C, STATE_HIT = 0x0E, STATE_THROWN = 0x14 };
constexpr int WAKE_WATCH = 24;     /* frames watched after a stun ends */
constexpr int AIR_HEIGHT = 44;     /* PLAYER_Y above this is off the floor (GROUND_Y is 40) */

#ifdef SSF2T_ENV_SHADOW
/* One frame, side one working the action given (a new one taken up only when it is free), side two left to the
   Shadow: the same as a step of step_actions, a frame at a time so that what is held can be read every frame */
void step_one(int wanted)
{
	side_work &mine = work[0];
	uint16_t pads[2] = { 0u, 0u };
	bool right[2];

	if (mine.at >= mine.frames && wanted >= 0)
	{
		const action &taken = ACTIONS[wanted < ACTION_COUNT ? wanted : 0];

		std::memcpy(mine.pad, taken.pad, sizeof(mine.pad));
		mine.frames = taken.frames;
		mine.at = 0;
	}
	for (int side = 0; side < 2; side++)
		right[side] = signed16(RAM_PLAYER[side] + PLAYER_X) <= signed16(RAM_PLAYER[1 - side] + PLAYER_X);
	if (mine.at < mine.frames)
		pads[0] = mine.pad[mine.at++];
	hold_pads(pads, right);
	step_frame();
	round_frames++;
}

/* Whether the Shadow (side two) holds away from the other side, which is what a block is, and down as well,
   which is what a low block is */
void guard_of_side_two(bool *away, bool *low)
{
	const uint16_t pad = pad_read(1);
	const int my_x = signed16(RAM_PLAYER[1] + PLAYER_X), their_x = signed16(RAM_PLAYER[0] + PLAYER_X);
	const uint16_t back = my_x <= their_x ? (uint16_t)CPS2_PAD_LEFT : (uint16_t)CPS2_PAD_RIGHT;

	*away = (pad & back) != 0;
	*low = *away && (pad & CPS2_PAD_DOWN) != 0;
}

#endif

/* The bank filled, as this process starts: rounds played at random from the opening, and wherever the frame is
   worth beginning at, the state kept. A label is taken only so many times and never twice within a second and a
   half of itself, so the bank is a spread of situations rather than sixty frames of one. */
void fill_starts(int most_each)
{
	std::map<std::string, int> taken, last;
	const uint64_t was = seed;

	seed = 20261215u;    /* (a seed of its own, so every process fills the same bank) */
	for (int round = 0; round < 60 && (int)starts.size() < most_each * 8; round++)
	{
		begin_round((int)(next_random() % 24u));
		for (int step = 0; step < 1200 && in_a_fight(); step++)
		{
			const int actions[2] = { (int)(next_random() % (uint32_t)ACTION_COUNT),
				(int)(next_random() % (uint32_t)ACTION_COUNT) };
			const outcome out = step_actions(actions);
			const char *what = out.done ? nullptr : worth_starting_at();

			if (!what || taken[what] >= most_each || round_frames - last[what] < 90)
				continue;
			start_place place;

			place.what = what;
			keep_place(place);
			starts.push_back(std::move(place));
			taken[what]++;
			last[what] = round_frames;
		}
	}
	seed = was;
	std::fprintf(stderr, "%zu places a round may begin (%.0f%% of rounds do):", starts.size(),
		100.0 * starts_share);
	for (const auto &[what, count] : taken)
		std::fprintf(stderr, " %s %d", what.c_str(), count);
	std::fprintf(stderr, "\n");
}

int action_called(const char *name);    /* (below) */

/* A round begun from the opening while a bank fills: the bank is not drawn on, being put aside for the while (moved,
   not copied: a hundred states are some forty megabytes, and a bank takes hundreds of attempts) */
void begin_from_the_opening(int jitter)
{
	std::vector<start_place> aside;

	aside.swap(starts);
	begin_round(jitter);
	starts.swap(aside);
}

/* --fireball-starts: a bank of the one moment a person found the network had no answer to, a fireball of the other
   side's on its way. Made by a script rather than at random (random play, the more so as raw controls, hardly ever
   throws one): both sides walk a while at random, so that where they stand and whose back is to a wall vary, side
   two throws a Hadouken of some strength from far enough off (80 pixels past the distance wanted, 160 at least), and
   the state is kept once it has come within that distance, drawn from 40 to 220 pixels, of side one. The actions are worked as the actions are, whatever --raw says,
   and a round then begins from one of these as --starts-share says. */
void fill_fireball_starts(int count, bool cornered)
{
	const uint64_t was = seed;
	const bool was_raw = raw_mode;
	const int wait = action_called("wait"), forward = action_called("forward"), back = action_called("back");
	const int throws[3] = { action_called("hadouken_jab"), action_called("hadouken_medium"),
		action_called("hadouken_strong") };
	int made = 0;

	seed = 20261223u;    /* (every process fills the same bank) */
	raw_mode = false;
	for (int attempt = 0; attempt < count * 6 && made < count; attempt++)
	{
		begin_from_the_opening((int)(next_random() % 24u));
		const int walks = (int)(next_random() % 60u);
		const int moves[3] = { wait, forward, back };
		for (int step = 0; step < walks && in_a_fight(); step++)
		{
			const int actions[2] = { moves[next_random() % 3u], moves[next_random() % 3u] };
			step_actions(actions);
		}
		if (cornered)
		{
			/* (side one walked back to its wall, side two following it, to some way short of the corner) */
			const int wall = (int)(next_random() % (uint32_t)CORNERED);
			for (int step = 0; step < 400 && in_a_fight() && wall_behind(0) > wall; step++)
			{
				const int actions[2] = { back, forward };
				step_actions(actions);
			}
			if (wall_behind(0) > wall)
				continue;
		}
		const int target = 40 + (int)(next_random() % 181u);
		bool thrown = false;
		for (int step = 0; step < 240 && in_a_fight(); step++)
		{
			const int gap = std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));
			int actions[2] = { wait, wait };
			/* (thrown from far enough that it travels to the distance wanted: it appears ahead of the thrower) */
			const int from = std::max(160, target + 80);
			if (!thrown)
				actions[1] = gap < from ? back : gap > from + 80 ? forward : throws[next_random() % 3u];
			step_actions(actions);
			const uint16_t object = projectile_of(1);
			thrown = thrown || object;
			if (!object)
				continue;
			const int my_x = signed16(RAM_PLAYER[0] + PLAYER_X);
			const int facing = my_x <= signed16(RAM_PLAYER[1] + PLAYER_X) ? 1 : -1;
			const int ahead = (projectile_x(object) - my_x) * facing;
			if (ahead <= target && ahead > 0 && (!cornered || wall_behind(0) < CORNERED))
			{
				start_place place;

				place.what = cornered ? "cornered, fireball coming" : "fireball coming";
				keep_place(place);
				starts.push_back(std::move(place));
				made++;
				break;
			}
		}
	}
	raw_mode = was_raw;
	seed = was;
	std::fprintf(stderr, "%d places with a fireball coming%s (%.0f%% of rounds begin in the bank)\n", made,
		cornered ? " to side one in the corner" : "", 100.0 * starts_share);
}

/* One frame worked with these controls (as if facing right), as step_actions works its frames, for the banks */
void frame_with(uint16_t one, uint16_t two)
{
	uint16_t pads[2] = { one, two };
	bool right[2];

	for (int side = 0; side < 2; side++)
		right[side] = signed16(RAM_PLAYER[side] + PLAYER_X) <= signed16(RAM_PLAYER[1 - side] + PLAYER_X);
	hold_pads(pads, right);
	own_frame(pads);
	step_frame();
	remember_frame();
	ring_frame();
	round_frames++;
}

/* --knockdown-starts N: places with side one knocked down at its wall and side two's Jab fireball on its way,
   timed to arrive as side one gets up (a meaty one), as the person opened their corner lock in the replay against
   hybrid_ryu_5: side one thrown (Ryu's throw, some 16% of a life) back into its corner, landing 160 to 176
   pixels off, where the slow fireball met it getting up. Made the same way: side one walked back to 90 to 170
   pixels from its wall, side two in to its throw and the throw made; then for each of a run of waits the fireball thrown and where it meets side one seen, and the wait that
   has it arrive in the first three frames side one could act kept, at the frame the fireball appears. Side one
   does nothing after its jump: what it does from there is what the learner learns. */
void fill_knockdown_starts(int count)
{
	const uint64_t was = seed;
	const bool was_raw = raw_mode, was_live = lock_live;
	const int back = action_called("back"), forward = action_called("forward"), wait = action_called("wait");
	const action &fireball = ACTIONS[action_called("hadouken_jab")];
	int made = 0, unplaced = 0, unhit = 0, untimed = 0;    /* (unhit: the throw did not take) */
	long gaps_made = 0;
	const auto gap_now = []() {
		return std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));
	};

	seed = 20261225u;
	raw_mode = false;
	lock_live = false;
	std::vector<uint8_t> before;
	start_place hit_state;    /* (with what was seen: each wait tried from it, the kept one played from it again) */
	/* (a state's size is the moment's: with the arcade timing a frame may end inside one of the game's tasks, whose
	    stack is kept with the rest, so each is made as big as it then needs) */
	const auto keep = [](std::vector<uint8_t> &into) {
		into.resize(game_state_save(nullptr, 0));
		game_state_save(into.data(), into.size());
	};
	for (int attempt = 0; attempt < count * 8 && made < count; attempt++)
	{
		begin_from_the_opening((int)(next_random() % 24u));
		const int wall = 90 + (int)(next_random() % 81u), near = THROW_GAP - 4;
		for (int step = 0; step < 300 && in_a_fight() && wall_behind(0) > wall; step++)
		{
			const int actions[2] = { back, forward };
			step_actions(actions);
		}
		for (int step = 0; step < 100 && in_a_fight() && gap_now() > near; step++)
		{
			const int actions[2] = { wait, forward };
			step_actions(actions);
		}
		if (!in_a_fight() || wall_behind(0) > 180 || gap_now() > THROW_GAP)
		{
			unplaced++;
			continue;
		}
		keep(before);
		const int round_was = round_frames;
		(void)round_was;
		const action &throw_it = ACTIONS[action_called("throw")];
		const int life = life_of(0);
		bool hit = false;
		for (int frame = 0; frame < 60 && in_a_fight() && !hit; frame++)
		{
			frame_with(NONE, frame < throw_it.frames ? throw_it.pad[frame] : NONE);
			hit = life_of(0) < life;
		}
		if (hit)
			keep_place(hit_state);
		if (!hit)
		{
			unhit++;
			continue;
		}
		const int round_hit = round_frames;
		/* (when side one can first act, the throw left alone) */
		int up = -1;
		for (int frame = 0; frame < 200 && in_a_fight() && up < 0; frame++)
		{
			frame_with(NONE, NONE);
			const uint8_t state = ram8(RAM_PLAYER[0] + PLAYER_STATE);
			if (state == 0x00u || state == 0x02u)
				up = frame + 1;
		}
		/* (the person stood 156 to 215 off, 193 the median: near, a jump has no room and a reversal is the way out;
		    far, there is room to jump, the fireball's speed a guess) */
		int nearest = 155, furthest = 210;    /* (SSF2T_KNOCKDOWN_RANGE "NEAR,FAR": the distances, for measuring one kind) */
		if (const char *range = std::getenv("SSF2T_KNOCKDOWN_RANGE"))
			std::sscanf(range, "%d,%d", &nearest, &furthest);
		const int target = nearest + (int)(next_random() % (uint32_t)std::max(1, furthest - nearest + 1));
		/* (the slow fireball or the fast: the fast one, arriving sooner, leaves side two longer to walk back, so that
		    the lock goes on from the person's distance. From any nearer, one fireball follows the last with no frame
		    between for side one to act in: a lock nothing gets out of, which the person's was not) */
		const action *const fireballs[2] = { &fireball, &ACTIONS[action_called("hadouken_strong")] };
		int arrivals[2][91], gaps[2][91];
		for (int kind = 0; kind < 2; kind++)
			std::fill(arrivals[kind], arrivals[kind] + 91, -1);
		for (int kind = 0; kind < 2; kind++)
			for (int delay = 0; delay <= 90 && up > 0; delay++)
			{
				put_back_place(hit_state);
				round_frames = round_hit;
				/* (side two walking back toward the person's distance as it waits) */
				for (int frame = 0; frame < delay; frame++)
					frame_with(NONE, gap_now() < target ? AWAY : NONE);
				const int gap = gap_now();
				for (int frame = 0; frame < fireballs[kind]->frames; frame++)
					frame_with(NONE, fireballs[kind]->pad[frame]);
				int met = -1;
				const int life_then = life_of(0);
				for (int frame = 0; frame < 150 && in_a_fight() && met < 0; frame++)
				{
					frame_with(NONE, NONE);
					if (life_of(0) < life_then)
						met = frame + 1;
				}
				const int arrives = delay + fireballs[kind]->frames + met;
				if (std::getenv("SSF2T_KNOCKDOWN_TRACE") && made == 0)
					std::fprintf(stderr, "   %s, wait %3d: gap %3d, wall %3d, up at %3d, arrives at %3d\n", kind ? "fast" : "slow",
						delay, gap, wall_behind(0), up, arrives);
				arrivals[kind][delay] = met > 0 && wall_behind(0) < CORNERED ? arrives : -1;
				gaps[kind][delay] = gap;
			}
		/* (a meaty one: arriving on the first three frames side one can be hit - it can block from the first,
		    measured holding back - which is some frames before it stands (up); of those, the one thrown from
		    furthest back. Those thrown earlier wait on it, arriving on that same first frame) */
		int first = 1 << 30;
		for (int kind = 0; kind < 2; kind++)
			for (int delay = 0; delay <= 90; delay++)
				if (arrivals[kind][delay] >= up - 20)
					first = std::min(first, arrivals[kind][delay]);
		int best = -1, best_kind = 0, best_gap = -1;
		for (int kind = 0; kind < 2; kind++)
			for (int delay = 0; delay <= 90; delay++)
				if (arrivals[kind][delay] >= first && arrivals[kind][delay] <= first + 2 && gaps[kind][delay] >= best_gap)
				{
					best = delay;
					best_kind = kind;
					best_gap = gaps[kind][delay];
				}
		if (best < 0)
		{
			untimed++;
			continue;
		}
		gaps_made += best_gap;
		/* (the kept one again, to the frame its fireball appears) */
		put_back_place(hit_state);
		round_frames = round_hit;
		for (int frame = 0; frame < best; frame++)
			frame_with(NONE, gap_now() < target ? AWAY : NONE);
		for (int frame = 0; frame < 40 && !projectile_of(1); frame++)
			frame_with(NONE, frame < fireballs[best_kind]->frames ? fireballs[best_kind]->pad[frame] : NONE);
		if (!projectile_of(1))
			continue;
		start_place kept;
		kept.what = "knocked down at its wall, a meaty fireball coming";
		keep_place(kept);
		starts.push_back(std::move(kept));
		made++;
	}
	raw_mode = was_raw;
	lock_live = was_live;
	seed = was;
	std::fprintf(stderr, "%d places with side one knocked down at its wall and a meaty fireball coming, %ld pixels off on"
		" average (%d not placed, %d throws not made, %d with no wait that times it)\n", made, made ? gaps_made / made : 0L,
		unplaced, unhit, untimed);
}

/* --cancel-starts N: places where side one's normal has just met side two, the moment a special could be cancelled out
   of it (crouching Forward, crouching Strong or crouching Short, side two standing or crouching to block). The
   network cancelled 3 to 9 per cent of the normals it landed into a special, people's staple; a cancel open on a
   round's first frame is practised where play would offer it a few times a round. Made by walking side one in to
   20 to 70 pixels and pressing the normal, kept on the frame its hit (or block) freeze begins. */
void fill_cancel_starts(int count)
{
	const uint64_t was = seed;
	const bool was_raw = raw_mode, was_live = lock_live;
	const int forward = action_called("forward"), wait = action_called("wait");
	int made = 0;
	const auto gap_now = []() {
		return std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));
	};

	seed = 20261227u;
	raw_mode = false;
	lock_live = false;
	for (int attempt = 0; attempt < count * 6 && made < count; attempt++)
	{
		begin_from_the_opening((int)(next_random() % 24u));
		const int near = 20 + (int)(next_random() % 51u);
		for (int step = 0; step < 150 && in_a_fight() && gap_now() > near; step++)
		{
			const int actions[2] = { forward, wait };
			step_actions(actions);
		}
		if (!in_a_fight() || gap_now() > near + 10)
			continue;
		static const uint16_t normals[3] = { (uint16_t)(DOWN | MK), (uint16_t)(DOWN | MP), (uint16_t)(DOWN | LK) };
		const uint16_t normal = normals[next_random() % 3u];
		/* (three in four blocked: the cancel on block is the blockstring that pushes the other out, which the network
		    never did) */
		const uint16_t guard = next_random() % 4u ? (uint16_t)(DOWN | AWAY) : NONE;
		bool met = false;
		for (int frame = 0; frame < 20 && in_a_fight() && !met; frame++)
		{
			frame_with(frame < 2 ? normal : (uint16_t)(normal & ~(MK | MP | LK)), guard);
			met = ram8(RAM_PLAYER[0] + PLAYER_HITFREEZE) != 0u;
		}
		if (!met || !in_a_fight())
			continue;
		start_place kept;
		kept.what = "its normal just met, a cancel open";
		keep_place(kept);
		starts.push_back(std::move(kept));
		made++;
	}
	raw_mode = was_raw;
	lock_live = was_live;
	seed = was;
	std::fprintf(stderr, "%d places with side one's normal just met, a cancel open\n", made);
}

/* --poke-starts N: places with both sides free to act (standing, walking or crouching) 70 to 120 pixels apart, the
   reach of crouching Forward: where a poke, and whether to buffer a special into it, is decided (31 December: the
   cancel starts begin with the normal already met, after that choice was made). Side one walks in; side two waits,
   walks in or backs off as it goes, so that the places are not all one approach. */
void fill_poke_starts(int count)
{
	const uint64_t was = seed;
	const bool was_raw = raw_mode, was_live = lock_live;
	const int forward = action_called("forward"), back = action_called("back"), wait = action_called("wait");
	int made = 0;
	const auto gap_now = []() {
		return std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));
	};
	const auto free_now = [](int side) {
		const uint8_t state = ram8(RAM_PLAYER[side] + PLAYER_STATE);
		return state == 0x00 || state == 0x02 || state == 0x06;
	};

	seed = 20261231u;
	raw_mode = false;
	lock_live = false;
	for (int attempt = 0; attempt < count * 6 && made < count; attempt++)
	{
		begin_from_the_opening((int)(next_random() % 24u));
		const int near = 70 + (int)(next_random() % 51u);
		const int two_does[3] = { wait, forward, back };
		for (int step = 0; step < 200 && in_a_fight() && gap_now() > near; step++)
		{
			const int actions[2] = { forward, two_does[next_random() % 3u] };
			step_actions(actions);
		}
		/* (a moment's stillness or not, so that the place is not always the frame the walk arrived) */
		for (int step = (int)(next_random() % 4u); step > 0 && in_a_fight(); step--)
		{
			const int actions[2] = { wait, wait };
			step_actions(actions);
		}
		if (!in_a_fight() || gap_now() < 60 || gap_now() > 125 || !free_now(0) || !free_now(1))
			continue;
		start_place kept;
		kept.what = "both free at poke range";
		keep_place(kept);
		starts.push_back(std::move(kept));
		made++;
	}
	raw_mode = was_raw;
	lock_live = was_live;
	seed = was;
	std::fprintf(stderr, "%d places with both sides free at poke range\n", made);
}

/* --tick-starts N: places where side one's light attack (standing or crouching Jab, crouching Short) has just been
   blocked by side two crouching, 15 to 35 pixels off: what comes next is a tick throw, another string, or a cancel,
   which the network never did. --combo-starts N: places where side one's jump-in (a late Roundhouse) has just met
   side two, half of them hitting it standing (the combo after it to be made) and half blocked (the throw on landing,
   a tick throw from the air, as strong as one on the floor). Kept on the frame the hit (or block) freeze begins. */
void fill_pressure_starts(int count, bool combos)
{
	const uint64_t was = seed;
	const bool was_raw = raw_mode, was_live = lock_live;
	const int forward = action_called("forward"), back = action_called("back"), wait = action_called("wait");
	int made = 0;
	const auto gap_now = []() {
		return std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));
	};
	start_place before;    /* (with what was seen: each press of the jump-in tried from it) */

	seed = combos ? 20261229u : 20261228u;
	raw_mode = false;
	lock_live = false;
	for (int attempt = 0; attempt < count * 8 && made < count; attempt++)
	{
		begin_from_the_opening((int)(next_random() % 24u));
		const int near = combos ? 105 + (int)(next_random() % 40u) : 15 + (int)(next_random() % 21u);
		for (int step = 0; step < 150 && in_a_fight() && gap_now() > near; step++)
		{
			const int actions[2] = { forward, wait };
			step_actions(actions);
		}
		for (int step = 0; step < 40 && in_a_fight() && gap_now() < near - 15; step++)
		{
			const int actions[2] = { wait, back };
			step_actions(actions);
		}
		if (!in_a_fight())
			continue;
		bool kept_one = false;
		if (!combos)
		{
			static const uint16_t lights[3] = { LP, (uint16_t)(DOWN | LP), (uint16_t)(DOWN | LK) };
			const uint16_t light = lights[next_random() % 3u];
			for (int frame = 0; frame < 20 && in_a_fight() && !kept_one; frame++)
			{
				frame_with(frame < 2 ? light : (uint16_t)(light & ~(LP | LK)), (uint16_t)(DOWN | AWAY));
				kept_one = ram8(RAM_PLAYER[0] + PLAYER_HITFREEZE) != 0u;
			}
		}
		else
		{
			/* (the Roundhouse pressed at each frame of the jump in turn until one meets side two in the air's last part,
			    side two standing still or standing to block it) */
			const uint16_t guard = next_random() % 2u ? AWAY : NONE;
			keep_place(before);
			const int round_was = round_frames;
			for (int press = 16; press <= 34 && !kept_one; press += 2)
			{
				put_back_place(before);
				round_frames = round_was;
				for (int frame = 0; frame < 70 && in_a_fight() && !kept_one; frame++)
				{
					const uint16_t pad = frame < 3 ? (uint16_t)(UP | TOWARD) : frame == press || frame == press + 1 ? HK : NONE;
					frame_with(pad, guard);
					const bool met = ram8(RAM_PLAYER[0] + PLAYER_HITFREEZE) != 0u;
					kept_one = met && signed16(RAM_PLAYER[0] + PLAYER_Y) > 44;
					if (met && !kept_one)
						break;
				}
			}
		}
		if (!kept_one || !in_a_fight())
			continue;
		start_place kept;
		kept.what = combos ? "its jump-in just met, a combo or a throw to make" : "its light attack just blocked, near";
		keep_place(kept);
		starts.push_back(std::move(kept));
		made++;
	}
	raw_mode = was_raw;
	lock_live = was_live;
	seed = was;
	std::fprintf(stderr, "%d places with %s\n", made, combos ? "side one's jump-in just met (hit or blocked)" : "side one's light attack just blocked");
}

/* --oki-starts N: places where side one has just knocked side two down and can act again while side two is still
   on the floor: the okizeme to be made (a jump-in, a meaty, a walk-up into a string or a tick throw). People start
   their blockstrings there: in the captures of people's play, 38% of a Ryu's knockdowns were met with a jump-in, 45% with
   a meaty, 21% followed by a string. Knocked down by a sweep from near (it lands close) or a throw (it lands far),
   in the corner and away from it: side one walked back or in first, so that both happen. Kept on the first frame
   side one is free, side two down. */
void fill_oki_starts(int count)
{
	const uint64_t was = seed;
	const bool was_raw = raw_mode, was_live = lock_live;
	const int forward = action_called("forward"), back = action_called("back"), wait = action_called("wait");
	const action &sweep = ACTIONS[action_called("crouch_roundhouse")];
	const action &throw_it = ACTIONS[action_called("throw")];
	int made = 0, swept = 0, thrown = 0;
	const auto gap_now = []() {
		return std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));
	};

	seed = 20261230u;
	raw_mode = false;
	lock_live = false;
	for (int attempt = 0; attempt < count * 8 && made < count; attempt++)
	{
		begin_from_the_opening((int)(next_random() % 24u));
		/* (side two pushed toward its wall now and then, so that some knockdowns are in its corner; never when only
		    places away from it are wanted) */
		const int walks = std::getenv("SSF2T_OKI_ROOM") ? 0 : (int)(next_random() % 120u);
		for (int step = 0; step < walks && in_a_fight(); step++)
		{
			const int actions[2] = { forward, back };
			step_actions(actions);
		}
		const bool by_throw = next_random() % 2u;
		const int near = by_throw ? THROW_GAP - 4 : 50 + (int)(next_random() % 30u);
		for (int step = 0; step < 150 && in_a_fight() && gap_now() > near; step++)
		{
			const int actions[2] = { forward, wait };
			step_actions(actions);
		}
		if (!in_a_fight() || gap_now() > near + 8)
			continue;
		const action &knock = by_throw ? throw_it : sweep;
		const int life = life_of(1);
		for (int frame = 0; frame < knock.frames; frame++)
			frame_with(knock.pad[frame], NONE);
		bool down = false;
		for (int frame = 0; frame < 60 && in_a_fight() && !down; frame++)
		{
			frame_with(NONE, NONE);
			down = life_of(1) < life && ram8(RAM_PLAYER[1] + PLAYER_STATE) != 0x00u
				&& ram8(RAM_PLAYER[1] + PLAYER_STATE) != 0x02u;
		}
		if (!down)
			continue;
		/* (on until side one can act; side two still down) */
		bool free_now = false;
		for (int frame = 0; frame < 120 && in_a_fight() && !free_now; frame++)
		{
			const uint8_t mine = ram8(RAM_PLAYER[0] + PLAYER_STATE), theirs = ram8(RAM_PLAYER[1] + PLAYER_STATE);
			if ((mine == 0x00u || mine == 0x02u) && signed16(RAM_PLAYER[0] + PLAYER_Y) <= 44)
			{
				free_now = theirs != 0x00u && theirs != 0x02u;
				break;
			}
			frame_with(NONE, NONE);
		}
		if (!free_now || !in_a_fight())
			continue;
		/* (SSF2T_OKI_ROOM PIXELS: only places with that much room behind side two, for measuring okizeme away from
		    the corner, where pushback is whole) */
		if (const char *room = std::getenv("SSF2T_OKI_ROOM"))
			if (wall_behind(1) < std::atoi(room))
				continue;
		start_place kept;
		kept.what = by_throw ? "it threw them down, okizeme to make" : "it swept them down, okizeme to make";
		keep_place(kept);
		starts.push_back(std::move(kept));
		made++;
		(by_throw ? thrown : swept)++;
	}
	raw_mode = was_raw;
	lock_live = was_live;
	seed = was;
	std::fprintf(stderr, "%d places with side two knocked down and side one free (%d swept, %d thrown)\n", made, swept,
		thrown);
}

/* ---- the banks of places, kept on disk ----

   The banks are made the same in every process: each fill draws from a seed of its own, and they are filled
   before side two is chosen (the Shadow, a bot, a network). Filling them takes minutes of play, so they are made
   once and kept in a file named by what makes them: this binary, its arguments but those of side two, and the
   SSF2T_ environment. The first process to need a file makes it while holding a lock; the others wait on the
   lock and then read it. SSF2T_STARTS_CACHE: a folder to keep them in (~/.cache/ssf2t-starts unless told), or
   "off" to fill them every time. The newest few files are kept, the rest removed.
   A state holds this process's addresses (the board's function pointers, the tasks' contexts and stacks), so a
   process reads a file only when its own opening state is the one the file was made from, byte for byte; for that
   the env runs itself without address randomisation (main), and the stack protector's canary, drawn by each
   process, is put back as its own (swap_canary). Where they still differ the banks are filled as before. */
constexpr char STARTS_MAGIC[8] = { 'S', 'S', 'F', '2', 'T', 'S', 'T', 'B' };
constexpr uint32_t STARTS_FILE_VERSION = 3;
constexpr int STARTS_FILES_KEPT = 12;     /* (about 137 MB each; a training run makes three, one for each kind of side two) */

uint64_t fnv_bytes(uint64_t hash, const void *data, size_t size)
{
	const uint8_t *bytes = (const uint8_t *)data;
	for (size_t index = 0; index < size; index++)
		hash = (hash ^ bytes[index]) * 1099511628211ull;
	return hash;
}

/* (the arguments that only say what side two is, or where things go, are left out: the banks do not depend on
    them, and leaving them out lets the Shadow's processes and the bots' share a file) */
uint64_t starts_key(int argc, char **argv, char **environment)
{
	uint64_t hash = 14695981039346656037ull;
	hash = fnv_bytes(hash, &STARTS_FILE_VERSION, sizeof(STARTS_FILE_VERSION));
	if (FILE *self = std::fopen("/proc/self/exe", "rb"))
	{
		std::vector<uint8_t> chunk(1u << 20);
		size_t got;
		while ((got = std::fread(chunk.data(), 1, chunk.size(), self)) > 0)
			hash = fnv_bytes(hash, chunk.data(), got);
		std::fclose(self);
	}
	else
		hash = fnv_bytes(hash, __DATE__ __TIME__, sizeof(__DATE__ __TIME__));
	static const char *const side_two[] = { "--shadow", "--bot", "--neural", "--neural-rounds", "--neural-side",
		"--neural-scores", "--shadow-one", "--shadow-rounds", "--shadow-model", "--shadow-learn" };
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		if (argument == "--pipe")
			continue;
		if (std::find(std::begin(side_two), std::end(side_two), argument) != std::end(side_two))
		{
			index++;
			continue;
		}
		hash = fnv_bytes(hash, argument.c_str(), argument.size() + 1);
	}
	std::vector<std::string> told;
	for (char **one = environment; one && *one; one++)
		if (!std::strncmp(*one, "SSF2T_", 6) && std::strncmp(*one, "SSF2T_STARTS_CACHE=", 19)
			&& std::strncmp(*one, "SSF2T_NEURAL_TRACE=", 19) && std::strncmp(*one, "SSF2T_RERUN=", 12))
			told.push_back(*one);
	std::sort(told.begin(), told.end());
	for (const std::string &one : told)
		hash = fnv_bytes(hash, one.c_str(), one.size() + 1);
	return hash;
}

/* (the stack protector's canary, which is in every saved task stack: drawn afresh by each process, as address
    randomisation is not, so a file's are put back as this process's on reading. 0 where it cannot be read: then a
    file made with another's will not match the opening, and the banks are filled) */
#if defined(__aarch64__) && defined(__linux__) && !defined(__EMSCRIPTEN__)
extern "C" uintptr_t __stack_chk_guard;    /* (glibc's on aarch64: one for the process, not each thread's) */
#endif

uint64_t stack_canary()
{
#if defined(__x86_64__) && defined(__linux__)
	uint64_t value;
	__asm__("mov %%fs:0x28, %0" : "=r"(value));
	return value;
#elif defined(__aarch64__) && defined(__linux__) && !defined(__EMSCRIPTEN__)
	return (uint64_t)__stack_chk_guard;
#else
	return 0;
#endif
}

void swap_canary(std::vector<uint8_t> &state, uint64_t from, uint64_t to)
{
	if (from == to || from == 0 || state.size() < sizeof(from))
		return;
	for (size_t at = 0; at + sizeof(from) <= state.size(); at++)
		if (!std::memcmp(state.data() + at, &from, sizeof(from)))
		{
			std::memcpy(state.data() + at, &to, sizeof(to));
			at += sizeof(to) - 1;
		}
}

/* (the opening state, every address in it and the canaries made nought: what a kept state's must match) */
uint64_t opening_hash()
{
	std::vector<uint8_t> plain(kept);
	const uint64_t canary = stack_canary();
	swap_canary(plain, canary, 0);
	/* (and the canary's high six bytes where they are left in dead stack, the low two written over) */
	if (canary)
	{
		const uint8_t *high = (const uint8_t *)&canary + 2;
		for (size_t at = 0; at + 6 <= plain.size(); at++)
			if (!std::memcmp(plain.data() + at, high, 6))
				std::memset(plain.data() + at, 0, 6);
	}
	return fnv_bytes(14695981039346656037ull, plain.data(), plain.size());
}

std::string starts_folder()
{
	const char *told = std::getenv("SSF2T_STARTS_CACHE");
	if (told && !std::strcmp(told, "off"))
		return "";
	if (told && *told)
		return told;
	if (const char *xdg = std::getenv("XDG_CACHE_HOME"); xdg && *xdg)
		return std::string(xdg) + "/ssf2t-starts";
	if (const char *home = std::getenv("HOME"); home && *home)
		return std::string(home) + "/.cache/ssf2t-starts";
	return "";
}

bool starts_read(const std::string &path, uint64_t key)
{
	FILE *file = std::fopen(path.c_str(), "rb");
	if (!file)
		return false;
	char magic[8];
	uint64_t their_key = 0;
	uint32_t count = 0, seen_size = 0;
	uint64_t their_opening = 0, their_canary = 0;
	bool good = std::fread(magic, 1, 8, file) == 8 && !std::memcmp(magic, STARTS_MAGIC, 8)
		&& std::fread(&their_key, sizeof(their_key), 1, file) == 1 && their_key == key
		&& std::fread(&their_opening, sizeof(their_opening), 1, file) == 1 && their_opening == opening_hash()
		&& std::fread(&their_canary, sizeof(their_canary), 1, file) == 1
		&& std::fread(&seen_size, sizeof(seen_size), 1, file) == 1 && seen_size == sizeof(seen_before)
		&& std::fread(&count, sizeof(count), 1, file) == 1;
	std::vector<start_place> read;
	for (uint32_t index = 0; good && index < count; index++)
	{
		start_place place;
		uint32_t what_size = 0, state_size = 0;
		good = std::fread(&what_size, sizeof(what_size), 1, file) == 1 && what_size < 4096;
		if (good)
		{
			place.what.resize(what_size);
			good = std::fread(place.what.data(), 1, what_size, file) == what_size
				&& std::fread(&state_size, sizeof(state_size), 1, file) == 1 && state_size < (64u << 20);
		}
		if (good)
		{
			place.state.resize(state_size);
			place.seen = std::make_shared<seen_before>();
			good = std::fread(place.state.data(), 1, state_size, file) == state_size
				&& std::fread(place.seen.get(), sizeof(seen_before), 1, file) == 1;
		}
		if (good)
		{
			swap_canary(place.state, their_canary, stack_canary());
			read.push_back(std::move(place));
		}
	}
	std::fclose(file);
	if (!good)
		return false;
	starts = std::move(read);
	return true;
}

void starts_write(const std::string &folder, const std::string &path, uint64_t key)
{
	const std::string partial = path + ".partial";
	FILE *file = std::fopen(partial.c_str(), "wb");
	if (!file)
		return;
	const uint32_t count = (uint32_t)starts.size(), seen_size = sizeof(seen_before);
	const uint64_t opening = opening_hash(), canary = stack_canary();
	bool good = std::fwrite(STARTS_MAGIC, 1, 8, file) == 8 && std::fwrite(&key, sizeof(key), 1, file) == 1
		&& std::fwrite(&opening, sizeof(opening), 1, file) == 1 && std::fwrite(&canary, sizeof(canary), 1, file) == 1 && std::fwrite(&seen_size, sizeof(seen_size), 1, file) == 1 && std::fwrite(&count, sizeof(count), 1, file) == 1;
	for (const start_place &place : starts)
	{
		const uint32_t what_size = (uint32_t)place.what.size(), state_size = (uint32_t)place.state.size();
		good = good && std::fwrite(&what_size, sizeof(what_size), 1, file) == 1
			&& std::fwrite(place.what.data(), 1, what_size, file) == what_size
			&& std::fwrite(&state_size, sizeof(state_size), 1, file) == 1
			&& std::fwrite(place.state.data(), 1, state_size, file) == state_size
			&& std::fwrite(place.seen.get(), sizeof(seen_before), 1, file) == 1;
	}
	good = std::fclose(file) == 0 && good;
	std::error_code ignored;
	if (!good)
	{
		std::filesystem::remove(partial, ignored);
		return;
	}
	std::filesystem::rename(partial, path, ignored);
	/* (the newest few kept: each build of the binary makes new ones, and they are large) */
	std::vector<std::pair<std::filesystem::file_time_type, std::filesystem::path>> files;
	for (const auto &entry : std::filesystem::directory_iterator(folder, ignored))
		if (entry.path().extension() == ".bin")
			files.emplace_back(entry.last_write_time(ignored), entry.path());
	std::sort(files.begin(), files.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
	for (size_t index = STARTS_FILES_KEPT; index < files.size(); index++)
	{
		std::filesystem::remove(files[index].second, ignored);
		std::filesystem::path lock = files[index].second;
		std::filesystem::remove(lock.replace_extension(".lock"), ignored);
	}
}

#ifdef SSF2T_ENV_SHADOW
/* Rounds with the Shadow on side two, where side one does what a person does: walk in, and poke low again and
   again so that something is coming out as the Shadow gets up. Every stun it comes out of is watched: whether it
   holds a guard, and what happens on the first thing that touches it. A stun begun in the air is counted apart
   from one begun on the floor, since that is the case in question. */
void check_wakeup(int rounds)
{
	struct { int count, guarded, low, blocked, hit; double held; } after[2] = {};
	bool was_air = false, in_stun = false, from_air = false;
	int watch = 0, guarded_frames = 0, guarded_any = 0, low_any = 0, settled = 0, which = 0;
	const int walk = action_called("forward"), poke = action_called("crouch_forward_kick");

	for (int round = 0; round < rounds; round++)
	{
		begin_round((int)(next_random() % 24u));
		watch = 0;
		in_stun = false;
		for (int frame = 0; frame < ROUND_FRAMES_MOST && in_a_fight(); frame++)
		{
			const int gap = std::abs(signed16(RAM_PLAYER[0] + PLAYER_X) - signed16(RAM_PLAYER[1] + PLAYER_X));
			/* (played at random, so that the Shadow jumps and is caught out of the air as it would be; but the
			   moment it is stunned, walked into and poked low, so that something is out as it gets up) */
			const int wanted = in_stun ? (gap > 70 ? walk : poke) : (int)(next_random() % (uint32_t)ACTION_COUNT);

			step_one(frame % DECISION_FRAMES == 0 ? wanted : -1);
			const uint8_t state = ram8(RAM_PLAYER[1] + PLAYER_STATE);
			const uint8_t reaction = ram8(RAM_PLAYER[1] + PLAYER_REACTION);
			const bool airborne = signed16(RAM_PLAYER[1] + PLAYER_Y) > AIR_HEIGHT || state == STATE_JUMP;
			const bool stunned = state == STATE_HIT || state == STATE_THROWN;

			/* the window after a stun comes first: a hit taken in it is the thing being counted, and it would
			   otherwise read as the start of a new stun and close the window unseen */
			if (watch > 0)
			{
				bool away = false, low = false;

				guard_of_side_two(&away, &low);
				guarded_frames += away ? 1 : 0;
				guarded_any |= away ? 1 : 0;
				low_any |= low ? 1 : 0;
				if (!settled && state == STATE_HIT)
					settled = (reaction == 6u || reaction == 8u) ? 1 : 2;
				if (--watch == 0 || settled)
				{
					watch = 0;
					after[which].count++;
					after[which].guarded += guarded_any;
					after[which].low += low_any;
					after[which].blocked += settled == 1 ? 1 : 0;
					after[which].hit += settled == 2 ? 1 : 0;
					after[which].held += (double)guarded_frames / WAKE_WATCH;
				}
			}
			if (stunned && !in_stun)
			{
				in_stun = true;
				from_air = was_air;
			}
			else if (!stunned && in_stun)
			{
				in_stun = false;
				if (!watch)
				{
					watch = WAKE_WATCH;
					which = from_air ? 1 : 0;
					guarded_frames = guarded_any = low_any = settled = 0;
				}
			}
			was_air = airborne;
		}
	}
	std::fprintf(stderr, "the Shadow getting up into a low poke, over %d rounds (the %d frames after a stun):\n",
		rounds, WAKE_WATCH);
	for (int kind = 0; kind < 2; kind++)
	{
		const int touched = after[kind].blocked + after[kind].hit;

		std::fprintf(stderr, "   stunned %-13s %4d times: guarded at all %3d%%, low %3d%%, %3.0f%% of the frames;"
			" of %3d that were touched, %3d%% guarded it\n", kind ? "off the floor" : "on the floor",
			after[kind].count, after[kind].count ? 100 * after[kind].guarded / after[kind].count : 0,
			after[kind].count ? 100 * after[kind].low / after[kind].count : 0,
			after[kind].count ? 100.0 * after[kind].held / after[kind].count : 0.0, touched,
			touched ? 100 * after[kind].blocked / touched : 0);
	}
}

/* Side one attacks at random and side two stands there, so that it is hit, knocked down and sent dizzy many
   times. Every stun of side two's is followed from its first frame to its last: the state and reaction that began
   it, how long it ran, whether it left the floor, and whether the dizzy byte came up in it; then a few dizzies
   frame by frame, and how far along the stage either side and the camera ever got. This is what the Shadow's
   knockdown, dizzy and wall (ports/sdl2/shadow.cpp) were measured against. */
constexpr uint32_t PLAYER_DIZZY = 0x1F0u;    /* (shadow.cpp's: up from the hit that dizzies until up or hit again) */
void check_stuns(int rounds)
{
	struct kind { int count = 0, frames = 0, air = 0, dizzy = 0, longest = 0; };
	std::map<int, kind> by_reaction;
	int shown = 0, least_x = 1 << 20, most_x = -(1 << 20), least_screen = 1 << 20, most_screen = -(1 << 20);

	for (int round = 0; round < rounds; round++)
	{
		begin_round((int)(next_random() % 24u));
		bool in = false, air = false, dizzy = false;
		int first = 0, frames = 0, same = 0;
		uint32_t last = 0xFFFFFFFFu;
		std::string runs;

		for (int frame = 0; frame < ROUND_FRAMES_MOST && in_a_fight(); frame++)
		{
			step_one(frame % DECISION_FRAMES == 0 ? (int)(next_random() % (uint32_t)ACTION_COUNT) : -1);
			const uint32_t base = RAM_PLAYER[1];
			const uint8_t state = ram8(base + PLAYER_STATE), reaction = ram8(base + PLAYER_REACTION);
			const bool high = signed16(base + PLAYER_Y) > AIR_HEIGHT, flag = ram8(base + PLAYER_DIZZY) != 0u;
			const bool stunned = (state == STATE_HIT && reaction != 6u && reaction != 8u) || state == STATE_THROWN;

			for (int side = 0; side < 2; side++)
			{
				least_x = std::min(least_x, (int)signed16(RAM_PLAYER[side] + PLAYER_X));
				most_x = std::max(most_x, (int)signed16(RAM_PLAYER[side] + PLAYER_X));
			}
			least_screen = std::min(least_screen, (int)signed16(RAM_SCREEN_X));
			most_screen = std::max(most_screen, (int)signed16(RAM_SCREEN_X));
			if (stunned && !in)
			{
				in = true;
				air = dizzy = false;
				first = (int)state << 8 | reaction;
				frames = same = 0;
				last = 0xFFFFFFFFu;
				runs.clear();
			}
			if (!in)
				continue;
			const uint32_t now = (uint32_t)state << 16 | (uint32_t)reaction << 8 | (high ? 1u : 0u) | (flag ? 2u : 0u);
			if (now != last)
			{
				char text[32];

				std::snprintf(text, sizeof(text), "%s%02X/%02X%s%s", last == 0xFFFFFFFFu ? "" : (" x" + std::to_string(same) + " ").c_str(),
					state, reaction, high ? "^" : "", flag ? "*" : "");
				runs += text;
				last = now;
				same = 0;
			}
			same++;
			if (stunned)
			{
				frames++;
				air |= high;
				dizzy |= flag;
				continue;
			}
			in = false;
			kind &k = by_reaction[first];
			k.count++;
			k.frames += frames;
			k.air += air ? 1 : 0;
			k.dizzy += dizzy ? 1 : 0;
			k.longest = std::max(k.longest, frames);
			if (dizzy && shown < 3)
			{
				shown++;
				std::fprintf(stderr, "a dizzy, state/reaction (^ off the floor, * the dizzy byte up) x frames:\n   %s\n",
					runs.c_str());
			}
		}
	}
	std::fprintf(stderr, "side two's stuns over %d rounds, by the state and reaction that began them:\n", rounds);
	for (const auto &[key, k] : by_reaction)
		std::fprintf(stderr, "   %02X/%02X %5d times, %5.1f frames on average, longest %4d, %3d%% off the floor, "
			"%3d%% dizzy\n", key >> 8, key & 0xFF, k.count, (double)k.frames / k.count, k.longest,
			100 * k.air / k.count, 100 * k.dizzy / k.count);
	std::fprintf(stderr, "x along the stage %d to %d; the camera's left edge %d to %d\n", least_x, most_x,
		least_screen, most_screen);
}
/* The move a Shadow's side takes another to be doing (shadow.h), as text: "stand HP", "special 4 LP" */
std::string seen_move_text(int move, int phase)
{
	static const char *const buttons[7] = { "LP", "MP", "HP", "LK", "MK", "HK", "?" };
	static const char *const stances[3] = { "stand", "crouch", "air" };
	static const char *const phases[4] = { "-", "starting", "out", "recovering" };
	char text[48];

	if (move <= 0)
		std::snprintf(text, sizeof(text), "none");
	else if (move < 32)
		std::snprintf(text, sizeof(text), "%s %s", stances[((move - 1) / 7) % 3], buttons[(move - 1) % 7]);
	else
		std::snprintf(text, sizeof(text), "special %d %s", (move - 32) / 8, buttons[std::min((move - 32) % 8, 6)]);
	return std::string(text) + " (" + phases[phase & 3] + ")";
}

/* Which bytes of a player's record say which normal it is doing, and what the Shadow names it. Each of the six
   buttons is pressed standing far off, standing close, crouching, jumping straight up and jumping forward, twice
   from a little apart, and the record is kept as the attack's box first comes out; then each of Ryu's specials.
   An offset that is the same both times for every attack and differs between attacks names the attack; those are
   listed, best first, with what each attack has there. The game's record does not name a normal plainly (no one
   byte tells them all apart), which is why the Shadow names them by the press that did them: with --shadow, what
   it named each is listed beside it. */
void check_normals()
{
	struct variant { std::string name; int walk; uint16_t stance; bool jump; int action = -1; };
	const uint16_t buttons[6] = { LP, MP, HP, LK, MK, HK };
	const char *button_names[6] = { "jab", "strong", "fierce", "short", "forward", "roundhouse" };
	std::vector<variant> variants;
	for (int button = 0; button < 6; button++)
	{
		variants.push_back({ std::string("far ") + button_names[button], 0, 0u, false });
		variants.push_back({ std::string("close ") + button_names[button], 70, 0u, false });
		variants.push_back({ std::string("crouch ") + button_names[button], 0, DOWN, false });
		variants.push_back({ std::string("jump up ") + button_names[button], 0, UP, true });
		variants.push_back({ std::string("jump fwd ") + button_names[button], 0, (uint16_t)(UP | TOWARD), true });
	}
	const size_t normals = variants.size();
	for (int index = 0; index < ACTION_COUNT; index++)
		if (ACTIONS[index].frames > DECISION_FRAMES && std::strncmp(ACTIONS[index].name, "jump_in", 7)
			&& std::strncmp(ACTIONS[index].name, "air_", 4))
			variants.push_back({ ACTIONS[index].name, 0, 0u, false, index });
	std::vector<std::string> named(variants.size());
	constexpr int RECORD = 0x400;
	std::vector<std::vector<std::vector<uint8_t>>> seen(variants.size());

	for (size_t index = 0; index < variants.size(); index++)
		for (int jitter : { 0, 7 })
		{
			const variant &v = variants[index];
			const uint16_t button = index < normals ? buttons[index / 5] : 0u;

			begin_round(jitter);
			std::vector<uint8_t> kept;
			int name_in = -1;    /* (the Shadow reads the frame before each one runs: it is asked two frames on) */
			for (int frame = 0; frame < v.walk + 90 && name_in != 0; frame++)
			{
				uint16_t pads[2] = { 0u, 0u };
				bool right[2];
				const int at = frame - v.walk;

				for (int side = 0; side < 2; side++)
					right[side] = signed16(RAM_PLAYER[side] + PLAYER_X) <= signed16(RAM_PLAYER[1 - side] + PLAYER_X);
				if (at < 0)
					pads[0] = TOWARD;
				else if (v.action >= 0)
					pads[0] = at < ACTIONS[v.action].frames ? ACTIONS[v.action].pad[at] : NONE;
				else if (v.jump)
					pads[0] = at < 3 ? v.stance : at == 14 ? button : NONE;
				else
					pads[0] = (uint16_t)(v.stance | (at == 4 ? button : 0u));
				hold_pads(pads, right);
				step_frame();
				if (name_in > 0 && --name_in == 0 && shadow_playing && jitter == 0)
				{
					int phase = 0;
					const int move = shadow_seen_move(0, &phase);

					named[index] = seen_move_text(move, phase);
				}
				if (kept.empty() && at >= 0
					&& (v.action >= 0 ? ram8(RAM_PLAYER[0] + PLAYER_STATE) == STATE_SPECIAL : attack_out(0)))
				{
					kept.resize(RECORD);
					for (int offset = 0; offset < RECORD; offset++)
						kept[(size_t)offset] = ram8(RAM_PLAYER[0] + (uint32_t)offset);
					name_in = 2;
				}
			}
			if (kept.empty())
				std::fprintf(stderr, "   %s: no attack came out\n", v.name.c_str());
			else
				seen[index].push_back(kept);
		}
	struct found { int offset, kinds; };
	std::vector<found> offsets;
	for (int offset = 0; offset < RECORD; offset++)
	{
		bool steady = true;
		std::map<int, int> values;
		for (size_t index = 0; index < normals; index++)
		{
			const auto &each = seen[index];
			if (each.size() < 2)
				continue;
			steady = steady && each[0][(size_t)offset] == each[1][(size_t)offset];
			values[each[0][(size_t)offset]]++;
		}
		if (steady && values.size() > 3)
			offsets.push_back({ offset, (int)values.size() });
	}
	std::sort(offsets.begin(), offsets.end(), [](const found &a, const found &b) { return a.kinds > b.kinds; });
	if (offsets.size() > 12)
		offsets.resize(12);
	std::fprintf(stderr, "%-20s", "attack");
	for (const found &f : offsets)
		std::fprintf(stderr, " %5X", f.offset);
	std::fprintf(stderr, "\n%-20s", "(kinds)");
	for (const found &f : offsets)
		std::fprintf(stderr, " %5d", f.kinds);
	std::fprintf(stderr, "\n");
	for (size_t index = 0; index < variants.size(); index++)
	{
		if (seen[index].empty())
			continue;
		std::fprintf(stderr, "%-20s", variants[index].name.c_str());
		for (const found &f : offsets)
			std::fprintf(stderr, " %5X", seen[index][0][(size_t)f.offset]);
		std::fprintf(stderr, "  %s\n", named[index].c_str());
	}
}
/* The window's player of a network (ports/sdl2/neural.h) against what this environment would have given the
   learner: at every decision of a round its view must be the one the learner is given (the history, its newest
   DELAY frames held back), and its scores are written out for the learner's own network to be run on the same
   view (shadow-ml's check_neural.py). Then 'rounds' rounds with it playing side one, against the Shadow where
   one plays side two: its share should be the learner's own, measured the same way. */
void check_neural(const char *path, int rounds, const char *scores_out)
{
	const int S = neural_side;
	char problem[512];

	if (!neural_load(path, problem, (int)sizeof(problem)))
	{
		std::fprintf(stderr, "%s\n", problem);
		return;
	}
	FILE *out = scores_out ? std::fopen(scores_out, "w") : nullptr;
	int checked = 0, differing = 0, tally[3] = { 0, 0, 0 };

	for (int round = 0; round < rounds; round++)
	{
		begin_round((int)(next_random() % 24u));
		for (int frame = 0; frame < ROUND_FRAMES_MOST && in_a_fight(); frame++)
		{
			/* (with the set record, every round's views: what is carried from round to round is checked too) */
			if ((round == 0 || set_record_on) && frame % (raw_mode ? RAW_DECISION : DECISION_FRAMES) == 0)
			{
				/* (the learner's view: env.cpp's history, as ppo.py's delayed holds it back; or --raw's own) */
				float mine[RAW_FIELDS + SET_RECORD_FIELDS > FIELDS ? RAW_FIELDS + SET_RECORD_FIELDS : FIELDS],
					theirs[RAW_FIELDS + SET_RECORD_FIELDS > FIELDS ? RAW_FIELDS + SET_RECORD_FIELDS : FIELDS], scores[96];
				const int fields = reply_fields();

				if (raw_mode)
				{
					raw_view_of(S, mine);
					if (set_record_on)
						records[S].fields(mine + RAW_FIELDS);
				}
				else
				{
					view_of(S, mine);
					for (int at = HISTORY - 4; at < HISTORY; at++)
						std::memcpy(mine + at * FEATURES, mine + (HISTORY - 5) * FEATURES, FEATURES * sizeof(float));
				}
				neural_frame(S);
				neural_view(S, theirs);
				/* (a raw network working a special makes no decision: nothing to hold its view against) */
				if (!raw_mode || neural_decided())
				{
					checked++;
					differing += std::memcmp(mine, theirs, (size_t)fields * sizeof(float)) != 0 ? 1 : 0;
					const int count = neural_scores(theirs, scores);
					if (out)
					{
						for (int at = 0; at < fields; at++)
							std::fprintf(out, "%.9g ", theirs[at]);
						std::fprintf(out, "|");
						for (int at = 0; at < count; at++)
							std::fprintf(out, " %.9g", scores[at]);
						std::fprintf(out, "\n");
					}
				}
			}
			else
				neural_frame(S);
			if (raw_mode)
			{
				/* (the controls the network pressed, as if facing right, as step_actions keeps a side's) */
				const uint16_t pressed = pad_read(S);
				const bool right = signed16(RAM_PLAYER[S] + PLAYER_X) <= signed16(RAM_PLAYER[1 - S] + PLAYER_X);
				uint16_t mine = (uint16_t)(pressed & ~(uint16_t)(CPS2_PAD_LEFT | CPS2_PAD_RIGHT));
				if (pressed & CPS2_PAD_RIGHT)
					mine |= right ? TOWARD : AWAY;
				if (pressed & CPS2_PAD_LEFT)
					mine |= right ? AWAY : TOWARD;
				const uint16_t both[2] = { S == 0 ? mine : (uint16_t)0u, S == 1 ? mine : (uint16_t)0u };
				own_frame(both);
			}
			step_frame();
			remember_frame();
			ring_frame();
			if (set_record_on && in_a_fight())
			{
				const set_facts one = facts_of(0), two = facts_of(1);
				records[0].frame(one, two);
				records[1].frame(two, one);
			}
			round_frames++;
		}
		const int won = winner_now();
		tally[won]++;
		/* (the round's end seen by both: the window's player sees it on its next frame, out of the fight; a set's
		    end begins its next set as the browser's series does, neural_seed) */
		if (!in_a_fight())
			neural_frame(S);
		records[0].end_round(won == 0);
		records[1].end_round(won == 1);
		if (--set_left <= 0)
			neural_seed((uint32_t)round);
	}
	if (out)
		std::fclose(out);
	std::fprintf(stderr, "the window's view against the learner's at %d decisions: %d differ\n", checked, differing);
	std::fprintf(stderr, "%d rounds with it on side %s: won %d, lost %d, drawn %d (%.1f%%)\n", rounds, S ? "two" : "one",
		tally[S], tally[1 - S], tally[2], 100.0 * tally[S] / std::max(1, rounds));
}
/* One Shadow against another: side one plays 'one''s model of its character against side two's, side two plays
   the --shadow profile's, for 'rounds' rounds from the round starts the learner is given. What each side learns
   ('learns', bit 0 side one, bit 1 side two) is its own play's worth, in memory alone; nothing either does is
   written to its profile. Off for both, the two stay as they were from the first round to the last. */
bool check_shadows(const char *one, const char *two, const char *model, int rounds, int learns)
{
	std::vector<shadow_model_item> models(SHADOW_MODELS_MOST);
	const int count = shadow_models(models.data(), SHADOW_MODELS_MOST);
	const shadow_model_item *found[2] = { nullptr, nullptr };
	const char *const profiles[2] = { one, two };

	for (int index = 0; index < count; index++)
		for (int side = 0; side < 2; side++)
			if (!found[side] && !std::strcmp(models[(size_t)index].profile, profiles[side])
				&& !std::strcmp(shadow_model_name(&models[(size_t)index]), model))
				found[side] = &models[(size_t)index];
	for (int side = 0; side < 2; side++)
		if (!found[side])
		{
			std::fprintf(stderr, "the profile %s has no model %s\n", profiles[side], model);
			return false;
		}
	shadow_force_battle(found[1], found[0]);
	for (int side = 0; side < 2; side++)
		shadow_side_learning(side, (learns >> side & 1) != 0);
	std::fprintf(stderr, "%s on side one against %s on side two, %s, learning %s\n", one, two, model,
		learns == 0 ? "off for both" : learns == 1 ? "on for side one" : learns == 2 ? "on for side two" : "on for both");
	int tally[3] = { 0, 0, 0 };
	long life_left[2] = { 0, 0 };

	for (int round = 0; round < rounds; round++)
	{
		begin_round((int)(next_random() % 24u));
		for (int frame = 0; frame < ROUND_FRAMES_MOST && in_a_fight(); frame++)
		{
			step_frame();
			remember_frame();
			ring_frame();
			round_frames++;
		}
		const int won = winner_now();
		tally[won]++;
		if (won < 2)
			life_left[won] += std::max(0, life_of(won));
		if ((round + 1) % 100 == 0)
			std::fprintf(stderr, "  %d rounds: %s %d, %s %d, drawn %d\n", round + 1, one, tally[0], two, tally[1], tally[2]);
	}
	std::fprintf(stderr, "%d rounds: %s (side one) won %d (%.1f%%), %s (side two) won %d (%.1f%%), drawn %d\n", rounds,
		one, tally[0], 100.0 * tally[0] / std::max(1, rounds), two, tally[1], 100.0 * tally[1] / std::max(1, rounds), tally[2]);
	std::fprintf(stderr, "life left in a round won: %s %.1f, %s %.1f\n", one, (double)life_left[0] / std::max(1, tally[0]),
		two, (double)life_left[1] / std::max(1, tally[1]));
	return true;
}
#else
bool check_shadows(const char *, const char *, const char *, int, int)
{
	std::fprintf(stderr, "this build has no Shadow in it (SDL2 was not found)\n");
	return false;
}
void check_neural(const char *, int, const char *)
{
	std::fprintf(stderr, "this build has no Shadow in it (SDL2 was not found)\n");
}
void check_normals()
{
	std::fprintf(stderr, "this build has no Shadow in it (SDL2 was not found)\n");
}
void check_wakeup(int)
{
	std::fprintf(stderr, "this build has no Shadow in it (SDL2 was not found)\n");
}
void check_stuns(int)
{
	std::fprintf(stderr, "this build has no Shadow in it (SDL2 was not found)\n");
}
#endif

int action_called(const char *name)
{
	for (int index = 0; index < ACTION_COUNT; index++)
		if (!std::strcmp(ACTIONS[index].name, name))
			return index;
	return 0;
}

/* Whether an action guards: the side does it over and over while the other throws fireballs, and what it loses
   says whether the stick was a block on the frames its own attack was not out on. A low poke held on down alone
   is a side crouching with no guard; on down and away it is a side blocking between its pokes. */
void check_guard()
{
	static const char *const wanted[] = { "wait", "crouch", "crouch_back", "back", "crouch_jab",
		"crouch_medium_punch", "crouch_forward_kick", "crouch_roundhouse" };
	const int throwing = action_called("hadouken_strong");

	std::fprintf(stderr, "what each gives up to a side throwing fireballs at it (900 frames):\n");
	for (const char *name : wanted)
	{
		const int doing = action_called(name);
		int lost = 0, hit_while_out = 0;

		begin_round(0);
		const int was = life_of(0);
		for (int step = 0; step < 225; step++)
		{
			const int actions[2] = { doing, throwing };
			const bool attacking = attack_out(0);
			const int before = life_of(0);
			const outcome out = step_actions(actions);

			if (life_of(0) < before && attacking)
				hit_while_out++;
			if (out.done)
				break;
		}
		lost = was - life_of(0);
		std::fprintf(stderr, "   %-22s %3d of %d life lost%s\n", name, lost, was,
			hit_while_out ? " (some of it with its own attack out, which cannot be blocked through)" : "");
	}
}

/* When the round lets a side move, and whether each motion comes out when it does: a motion that only works half
   the time is a worse thing to learn from than one that never works */
void check_motions()
{
	static const int offsets[] = { 0, 15, 30, 45, 60, 75, 90, 120 };
	bool said_where = false;

	/* when a walk forward first moves the side: everything before that is the round's own opening */
	std::fprintf(stderr, "a walk forward asked for this many frames into the round:\n");
	for (int offset = 0; offset <= 900; offset += 60)
	{
		const int was = (begin_round(offset), signed16(RAM_PLAYER[0] + PLAYER_X));

		for (int frame = 0; frame < 20; frame++)
		{
			const uint16_t pads[2] = { (uint16_t)TOWARD, 0u };
			const bool right[2] = { true, true };

			hold_pads(pads, right);
			step_frame();
		}
		std::fprintf(stderr, "   %4d frames in: x %d to %d, state %02X, in_play %d, decided %d, gamestate %02X\n",
			offset, was, signed16(RAM_PLAYER[0] + PLAYER_X), ram8(RAM_PLAYER[0] + PLAYER_STATE),
			ram8(RAM_PLAYERS_IN_PLAY), ram8(RAM_ROUND_DECIDED), (int)ram16(RAM_CURR_GAMESTATE));
	}
	std::fprintf(stderr, "a hadouken asked for this many frames after the round's state was put back:\n");
	for (int offset : offsets)
	{
		const probe out = probe_action(20, offset);

		std::fprintf(stderr, "   %4d frames in: %s%s\n", offset, out.special ? "a special move" : "nothing",
			out.shot ? ", a projectile" : "");
		if (out.shot && !said_where)
		{
			std::fprintf(stderr, "   the projectile's object: +0 is %d, +6 is %d, Ryu is at %d\n", out.shot_at_0,
				out.shot_at_6, out.ryu_x);
			said_where = true;
		}
	}
	std::fprintf(stderr, "each action on its own, 90 frames into the round:\n");
	for (int index = 0; index < ACTION_COUNT; index++)
	{
		if (ACTIONS[index].frames <= DECISION_FRAMES)
			continue;
		const probe out = probe_action(index, 90);

		std::fprintf(stderr, "   %-22s %s%s%s\n", ACTIONS[index].name,
			out.special ? "a special move" : out.hit_air ? "an attack in the air" : "nothing",
			out.shot ? ", a projectile" : "", out.special && out.hit_air ? ", off the floor" : "");
	}
}

}  // namespace

int main(int argc, char **argv)
{
	/* (without address randomisation, so that the banks kept on disk can be read: see starts_key. Run again once,
	    as itself, with it off; where that cannot be done it goes on, and fills its banks) */
#ifdef SSF2T_STARTS_SHARED
	if (const char *told = std::getenv("SSF2T_STARTS_CACHE"); !(told && !std::strcmp(told, "off")))
	{
		const int now = personality(0xffffffff);
		if (now != -1 && !(now & ADDR_NO_RANDOMIZE) && !std::getenv("SSF2T_RERUN")
			&& personality((unsigned long)now | ADDR_NO_RANDOMIZE) != -1)
		{
			setenv("SSF2T_RERUN", "1", 1);
			/* (by its own path, not /proc/self/exe's link: the process keeps its name, ssf2t_env, not "exe") */
			char self[4096];
			const ssize_t length = readlink("/proc/self/exe", self, sizeof(self) - 1);
			if (length > 0)
			{
				self[length] = 0;
				execv(self, argv);
			}
			execv("/proc/self/exe", argv);
		}
	}
#endif
	std::string assets;
	bool pipe = false, trace = false, selftest = false, motions = false, guard = false, wakeup = false;
	int wakeup_rounds = 20, starts_each = 0, stuns_rounds = 0, fireball_starts = 0, corner_starts = 0, knockdown_starts = 0;
	int cancel_starts = 0, tick_starts = 0, combo_starts = 0, oki_starts = 0, poke_starts = 0;
	bool normals = false;
	std::string neural, neural_scores_out, bot_name;
	int neural_rounds = 100;
	std::string record, shadow_profile, shadow_one, shadow_model = "ryu_vs_ryu";
	int shadow_rounds = 400, shadow_learns = 0;
	int speed = 0, rounds = 0, turbo = 3;
	/* (the board's timing and the frame delay, as the window's settings have them: timing=arcade, the 68000 run by
	    its own clock, a frame ending inside a task where it does (what makes a turbo setting a speed at all: with
	    the fixed timing every turbo plays alike, a Hadouken 52 frames long where the window's at turbo 2 is 41);
	    frame_delay=reduced. Until 26 December the env ran the fixed timing and the original delay, whatever
	    --turbo said: --timing fixed --frame-delay original has that back) */
	int timing = 2, frame_delay_reduced = 1;

	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];

		if (argument == "--assets" && index + 1 < argc)
			assets = argv[++index];
		else if (argument == "--pipe")
			pipe = true;
		else if (argument == "--speed")
			speed = index + 1 < argc && argv[index + 1][0] != '-' ? std::atoi(argv[++index]) : 20000;
		else if (argument == "--selftest")
		{
			selftest = true;
			rounds = index + 1 < argc && argv[index + 1][0] != '-' ? std::atoi(argv[++index]) : 4;
		}
		else if (argument == "--starts" && index + 1 < argc)
			starts_each = std::atoi(argv[++index]);
		else if (argument == "--answer-bonus" && index + 1 < argc)
			answer_bonus = (float)std::atof(argv[++index]);
		else if (argument == "--corner" && index + 1 < argc)
			corner_shaping = (float)std::atof(argv[++index]);
		else if (argument == "--shaping" && index + 1 < argc)
			shaping = (float)std::atof(argv[++index]);
		else if (argument == "--gamma" && index + 1 < argc)
			shape_gamma = (float)std::atof(argv[++index]);
		else if (argument == "--fireball-starts" && index + 1 < argc)
			fireball_starts = std::atoi(argv[++index]);
		else if (argument == "--oki-starts" && index + 1 < argc)
			oki_starts = std::atoi(argv[++index]);
		else if (argument == "--tick-starts" && index + 1 < argc)
			tick_starts = std::atoi(argv[++index]);
		else if (argument == "--combo-starts" && index + 1 < argc)
			combo_starts = std::atoi(argv[++index]);
		else if (argument == "--cancel-starts" && index + 1 < argc)
			cancel_starts = std::atoi(argv[++index]);
		else if (argument == "--poke-starts" && index + 1 < argc)
			poke_starts = std::atoi(argv[++index]);
		else if (argument == "--knockdown-starts" && index + 1 < argc)
			knockdown_starts = std::atoi(argv[++index]);
		else if (argument == "--corner-starts" && index + 1 < argc)
			corner_starts = std::atoi(argv[++index]);
		else if (argument == "--push" && index + 1 < argc)
			push_weight = (float)std::atof(argv[++index]);
		else if (argument == "--meter" && index + 1 < argc)
			meter_weight = (float)std::atof(argv[++index]);
		else if (argument == "--near-knockdown" && index + 1 < argc)
			near_knockdown_bonus = (float)std::atof(argv[++index]);
		else if (argument == "--sets" && index + 1 < argc)
		{
			const std::string value = argv[++index];
			const size_t dash = value.find('-');
			set_rounds_least = std::max(1, std::atoi(value.c_str()));
			set_rounds_most = std::max(set_rounds_least, dash == std::string::npos ? set_rounds_least
				: std::atoi(value.c_str() + dash + 1));
		}
		else if (argument == "--style-switch" && index + 1 < argc)
			style_switch = (float)std::atof(argv[++index]);
		else if (argument == "--set-record")
			set_record_on = true;
		else if (argument == "--set-record-revision" && index + 1 < argc)
			records[0].revision = records[1].revision = std::atoi(argv[++index]);
		else if (argument == "--corner-cost" && index + 1 < argc)
			corner_cost = (float)std::atof(argv[++index]);
		else if (argument == "--starts-share" && index + 1 < argc)
			starts_share = (float)std::atof(argv[++index]);
		else if (argument == "--shadow" && index + 1 < argc)
			shadow_profile = argv[++index];
		else if (argument == "--shadow-one" && index + 1 < argc)
			shadow_one = argv[++index];
		else if (argument == "--shadow-rounds" && index + 1 < argc)
			shadow_rounds = std::atoi(argv[++index]);
		else if (argument == "--shadow-model" && index + 1 < argc)
			shadow_model = argv[++index];
		else if (argument == "--shadow-learn" && index + 1 < argc)
		{
			const std::string which = argv[++index];
			shadow_learns = which == "1" ? 1 : which == "2" ? 2 : which == "both" ? 3 : 0;
			if (which != "1" && which != "2" && which != "both" && which != "none")
			{
				std::fprintf(stderr, "--shadow-learn takes none, 1, 2 or both\n");
				return 1;
			}
		}
		else if (argument == "--record" && index + 1 < argc)
			record = argv[++index];
		else if (argument == "--motions")
			motions = true;
		else if (argument == "--guard")
			guard = true;
		else if (argument == "--wakeup")
		{
			wakeup = true;
			wakeup_rounds = index + 1 < argc && argv[index + 1][0] != '-' ? std::atoi(argv[++index]) : 20;
		}
		else if (argument == "--raw")
			raw_mode = true;
		else if (argument == "--hybrid")
			hybrid_mode = true;
		else if (argument == "--two-macro" || argument == "--one-macro")
		{
			/* (with --raw: that side keeps the actions and their view, so that a raw side can meet one) */
			two_macro = true;
			raw_side[argument == "--one-macro" ? 0 : 1] = false;
		}
		else if (argument == "--own-now")
			own_now[0] = own_now[1] = true;
		else if (argument == "--mirror-two")
			mirror_two = true;
		else if (argument == "--neural-side" && index + 1 < argc)
			neural_side = std::atoi(argv[++index]) == 2 ? 1 : 0;
		else if (argument == "--own-now-one" || argument == "--own-now-two")
			own_now[argument == "--own-now-two" ? 1 : 0] = true;
		else if (argument == "--twitch" && index + 1 < argc)
			twitch_delay = std::atoi(argv[++index]);
		else if (argument == "--decide" && index + 1 < argc)
			decide_delay = std::atoi(argv[++index]);
		else if (argument == "--bot" && index + 1 < argc)
			bot_name = argv[++index];
		else if (argument == "--neural" && index + 1 < argc)
			neural = argv[++index];
		else if (argument == "--neural-rounds" && index + 1 < argc)
			neural_rounds = std::atoi(argv[++index]);
		else if (argument == "--neural-scores" && index + 1 < argc)
			neural_scores_out = argv[++index];
		else if (argument == "--normals")
			normals = true;
		else if (argument == "--stuns")
			stuns_rounds = index + 1 < argc && argv[index + 1][0] != '-' ? std::atoi(argv[++index]) : 20;
		else if (argument == "--turbo" && index + 1 < argc)
			turbo = std::atoi(argv[++index]);
		else if (argument == "--difficulty" && index + 1 < argc)
			difficulty_setting = std::atoi(argv[++index]) & 7;
		else if (argument == "--timing" && index + 1 < argc)
		{
			const std::string value = argv[++index];
			timing = value == "fixed" ? 0 : value == "arcade" ? 2 : -1;
			if (timing < 0)
			{
				std::fprintf(stderr, "ssf2t_env: --timing is arcade or fixed\n");
				return 2;
			}
		}
		else if (argument == "--frame-delay" && index + 1 < argc)
		{
			const std::string value = argv[++index];
			frame_delay_reduced = value == "reduced" ? 1 : value == "original" ? 0 : -1;
			if (frame_delay_reduced < 0)
			{
				std::fprintf(stderr, "ssf2t_env: --frame-delay is reduced or original\n");
				return 2;
			}
		}
		else if (argument == "--trace")
			trace = true;
		else
		{
			std::fprintf(stderr, "ssf2t_env: %s is not an option\n", argument.c_str());
			return 2;
		}
	}
	if (assets.empty())
	{
		std::fprintf(stderr, "Usage: ssf2t_env --assets FOLDER [--pipe] [--speed [FRAMES]] [--selftest ROUNDS]\n");
		return 2;
	}
	if (const char *problem = game_assets_load(assets.c_str()))
	{
		std::fprintf(stderr, "the assets could not be loaded: %s\n", problem);
		return 1;
	}
	cps2_board.eeprom_instant = true;
	cps2_reset();
#ifdef SSF2T_SOUND_BOARD
	sound_board_choose(SSF2T_SOUND_BOARD);
#endif
	cs_attach();
	cps2_board.sound_sync = sound_sync;
	sound_reset_before = cps2_board.sound_reset;
	cps2_board.sound_reset = sound_reset_at_once;
	program_frame_done = frame_done;
	if (!record.empty())
		record_setup(record);
	program_reset();
	program_cycle_timing(timing);
	game_frame_delay_reduced = frame_delay_reduced;
	const uint64_t began = cps2_board.frame;
	if (!boot_to_a_fight(20000, turbo, trace))
	{
		std::fprintf(stderr, "the game did not reach a fight\n");
		return 1;
	}
	if (std::getenv("SSF2T_SPEED_TRACE"))
		std::fprintf(stderr, "speed: turbo word %04x, frame tick rate %04x, difficulty %04x, timing %d, frame delay %s\n",
			ram16(0xFF83A8u), ram16(0xFF8CD2u), ram16(0xFF82D2u), timing, frame_delay_reduced ? "reduced" : "original");
	std::fprintf(stderr, "a fight at frame %llu (%llu frames of booting), %d actions, %d fields of state\n",
		(unsigned long long)cps2_board.frame, (unsigned long long)(cps2_board.frame - began), ACTION_COUNT, FIELDS);
	if (!game_state_supported())
	{
		std::fprintf(stderr, "this build cannot save states, so rounds cannot be begun again\n");
		return 1;
	}
	kept.resize(game_state_save(nullptr, 0));
	const size_t size = game_state_save(kept.data(), kept.size());
	std::fprintf(stderr, "a round's state is %zu bytes\n", size);
	fill_history();
	const auto fill_banks = [&]() {
		if (starts_each > 0)
			fill_starts(starts_each);
		if (fireball_starts > 0)
			fill_fireball_starts(fireball_starts, false);
		if (corner_starts > 0)
			fill_fireball_starts(corner_starts, true);
		if (knockdown_starts > 0)
			fill_knockdown_starts(knockdown_starts);
		if (cancel_starts > 0)
			fill_cancel_starts(cancel_starts);
		if (poke_starts > 0)
			fill_poke_starts(poke_starts);
		if (oki_starts > 0)
			fill_oki_starts(oki_starts);
		if (tick_starts > 0)
			fill_pressure_starts(tick_starts, false);
		if (combo_starts > 0)
			fill_pressure_starts(combo_starts, true);
	};
	if (starts_each > 0 || fireball_starts > 0 || corner_starts > 0 || knockdown_starts > 0 || cancel_starts > 0 || poke_starts > 0
		|| oki_starts > 0 || tick_starts > 0 || combo_starts > 0)
	{
		const std::string folder = starts_folder();
		std::error_code ignored;
		if (!folder.empty())
			std::filesystem::create_directories(folder, ignored);
		if (folder.empty())
			fill_banks();
		else
		{
			const uint64_t key = starts_key(argc, argv, environ);
			char name[32];
			std::snprintf(name, sizeof(name), "%016llx", (unsigned long long)key);
			const std::string path = folder + "/" + name + ".bin";
			if (std::getenv("SSF2T_STARTS_TRACE"))
				std::fprintf(stderr, "starts: key %016llx, opening %016llx, canary %016llx, personality %x\n", (unsigned long long)key,
					(unsigned long long)opening_hash(), (unsigned long long)stack_canary(),
#ifdef SSF2T_STARTS_SHARED
					(unsigned)personality(0xffffffff));
#else
					0u);
#endif
			if (starts_read(path, key))
				std::fprintf(stderr, "%zu places read from %s\n", starts.size(), path.c_str());
			else
			{
				/* (one process fills them while the others wait, then read what it wrote) */
#ifdef SSF2T_STARTS_SHARED
				const int lock = open((folder + "/" + name + ".lock").c_str(), O_CREAT | O_RDWR, 0644);
				if (lock >= 0)
					flock(lock, LOCK_EX);
#endif
				if (starts_read(path, key))
					std::fprintf(stderr, "%zu places read from %s\n", starts.size(), path.c_str());
				else
				{
					fill_banks();
					starts_write(folder, path, key);
				}
#ifdef SSF2T_STARTS_SHARED
				if (lock >= 0)
				{
					flock(lock, LOCK_UN);
					close(lock);
				}
#endif
			}
		}
		/* (the game as it was before the banks, whether they were filled or read: what the filling played leaves
		    nothing behind, so a process that read them begins exactly as one that filled them) */
		game_state_load(kept.data());
		fill_history();
		set_left = 0;
	}
	if (!shadow_profile.empty())
	{
#ifdef SSF2T_ENV_SHADOW
		/* (the Shadow plays player 2 from that profile, and learns nothing. Side one is whatever is being
		   measured or trained: learnt from, it would end up in the very model the Shadow plays from, so that a
		   long run would be measured against a Shadow playing more and more like it; and the profile on disk is
		   someone's, which a test has no business writing) */
		shadow_force_profile(shadow_profile.c_str());
		shadow_force(SHADOW_PLAYER2);
		shadow_learning(false);
		shadow_playing = true;
		std::fprintf(stderr, "the Shadow of profile %s plays side two\n", shadow_profile.c_str());
#else
		std::fprintf(stderr, "this build has no Shadow in it (SDL2 was not found)\n");
		return 1;
#endif
	}
	if (!record.empty())
	{
		recording = true;    /* (the boot itself is not worth watching: the rounds from here on are) */
		std::fprintf(stderr, "the rounds are being written to %s.pixels and %s.sound (%d by %d, %u Hz)\n",
			record.c_str(), record.c_str(), VIDEO_WIDTH, VIDEO_HEIGHT, cs_mix_rate());
	}

	if (speed)
	{
		const int actions[2] = { 0, 0 };
		int frames = 0;

		begin_round(0);
		while (frames < speed)
		{
			const outcome out = step_actions(actions);

			frames += out.frames;
			if (out.done)
				begin_round(0);
		}
		std::fprintf(stderr, "%d frames worked\n", frames);
		return 0;
	}
	if (motions)
	{
		check_motions();
		return 0;
	}
	if (guard)
	{
		check_guard();
		return 0;
	}
	if (wakeup)
	{
		check_wakeup(wakeup_rounds);
		return 0;
	}
	if (hybrid_mode)
	{
		if (!raw_mode)
		{
			std::fprintf(stderr, "ssf2t_env: --hybrid is --raw's, with specials beside it\n");
			return 2;
		}
		for (int index = 0; index < HYBRID_COUNT; index++)
			if ((hybrid_action[index] = action_called(HYBRID_SPECIALS[index])) < 0)
			{
				std::fprintf(stderr, "ssf2t_env: no action called %s\n", HYBRID_SPECIALS[index]);
				return 2;
			}
	}
	if (raw_mode && (decide_delay < 0 || twitch_delay < 0 || decide_delay + 2 * (PICTURE_FRAMES - 1) >= RING
		|| twitch_delay + 2 * (TWITCH_FRAMES - 1) >= RING))
	{
		std::fprintf(stderr, "ssf2t_env: --twitch and --decide must keep within the %d frames kept\n", RING);
		return 2;
	}
	if (!bot_name.empty())
	{
		bot = bot_name == "thrower" ? BOT_THROWER : bot_name == "jumper" ? BOT_JUMPER : bot_name == "zoner" ? BOT_ZONER
			: bot_name == "punisher" ? BOT_PUNISHER : bot_name == "footsies" ? BOT_FOOTSIES
			: bot_name == "presser" ? BOT_PRESSER : bot_name == "cornerer" ? BOT_CORNERER
			: bot_name == "fireballer" ? BOT_FIREBALLER : bot_name == "lockdown" ? BOT_LOCKDOWN
			: bot_name == "sweeper" ? BOT_SWEEPER : bot_name == "lock" ? BOT_LOCK
			: bot_name == "jumpin" ? BOT_JUMPIN
			: bot_name == "baiter" ? BOT_BAITER
			: bot_name == "hopper" ? BOT_HOPPER
			: bot_name == "turtle" ? BOT_TURTLE
			: bot_name == "waker" ? BOT_WAKER : BOT_NONE;
		lock_bot = bot == BOT_LOCK;
		waker_bot = bot == BOT_WAKER;
		if (bot == BOT_NONE)
		{
			std::fprintf(stderr, "ssf2t_env: no bot called %s (thrower, jumper, zoner, punisher, footsies, presser, cornerer, fireballer, lockdown, sweeper, lock, jumpin, baiter, hopper, turtle, waker)\n",
				bot_name.c_str());
			return 2;
		}
		std::fprintf(stderr, "side two is the %s bot\n", bot_name.c_str());
		raw_side[1] = false;    /* (a bot chooses among the actions, whatever side one does) */
	}
	if (!shadow_one.empty())
	{
		if (shadow_profile.empty())
		{
			std::fprintf(stderr, "--shadow-one wants --shadow for side two\n");
			return 1;
		}
		return check_shadows(shadow_one.c_str(), shadow_profile.c_str(), shadow_model.c_str(), shadow_rounds,
			shadow_learns) ? 0 : 1;
	}
	if (!neural.empty())
	{
		check_neural(neural.c_str(), neural_rounds, neural_scores_out.empty() ? nullptr : neural_scores_out.c_str());
		return 0;
	}
	if (normals)
	{
		check_normals();
		return 0;
	}
	if (stuns_rounds > 0)
	{
		check_stuns(stuns_rounds);
		return 0;
	}
	if (selftest)
	{
		const bool same = check_determinism(200);

		run_selftest(rounds);
		return same ? 0 : 1;
	}
	if (pipe)
		return run_pipe();
	return 0;
}
