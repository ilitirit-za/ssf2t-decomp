/**
 *    Name:        web_usage.cpp
 *    Description: the browser build's series (ports/web/web_series.h) played natively, many times over, its drawing
 *                 and sound marked (game/usage.h): what of the graphics and the samples the browser's data must hold
 *    Version:     0.1.0
 *    Created:     29-12-2026
 *    Modified:    29-12-2026
 *
 *    license:BSD-3-Clause
 *    The series runs as the page runs it: the board from power-on, the character choice, the training stage (the
 *    data folder's stage pack), the rematches, the network on player 2. Player 1 is a fighter that does a bit of
 *    everything, at random: walks, jumps, blocks (now and then for a whole round, so that the time runs out),
 *    every normal, every special and the super, throws, and nothing at all for a while (the network then wins, and
 *    perfects). Each round is also, at random, one the game's rare endings come out of, by its memory set between
 *    frames (fine here: nothing is recorded but the marks): player 1's win (player 2's life at its last point, so
 *    that the matches reach a third round, FINAL ROUND, and player 1 wins some), a time over (the clock at 5), a
 *    draw (a time over with the lives made equal) and a double KO (both lives at their last point). Every frame is
 *    drawn and its sound mixed, as the page does it. The marks are added to OUT's.
 *
 *    Usage: ssf2t_web_usage --assets FOLDER --model FILE.nrl --out FILE [--series N] [--first-to N] [--seed N]
 *    then tools/web_assets.py makes the browser's data folder from them.
 */
#include "web_series.h"

#include "board_io.h"
#include "csound.h"
#include "game/usage.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>

namespace
{

constexpr uint16_t UP = 0x008, DOWN = 0x004, LEFT = 0x002, RIGHT = 0x001;
constexpr uint16_t LP = 0x010, MP = 0x020, HP = 0x040, LK = 0x080, MK = 0x100, HK = 0x200;
constexpr uint16_t PUNCHES[3] = { LP, MP, HP }, KICKS[3] = { LK, MK, HK };

/* Player 1: one plan at a time, a list of (pad, frames) its steps, forward and back as it faces */
struct fighter
{
	std::mt19937 random;
	uint16_t steps[24][2];
	int count = 0, at = 0, left = 0;
	bool turtle = false;    /* (this round: only blocking, to the time's end) */
	int round_seen = -1;

	explicit fighter(unsigned seed) : random(seed) {}

	int pick(int most) { return (int)(random() % (unsigned)most); }

	void add(uint16_t pad, int frames)
	{
		if (count < 24)
		{
			steps[count][0] = pad;
			steps[count][1] = (uint16_t)frames;
			count++;
		}
	}

	/* a motion: each direction 2 frames, then the button with the last */
	void motion(std::initializer_list<uint16_t> directions, uint16_t button)
	{
		uint16_t last = 0;
		for (uint16_t direction : directions)
			add(last = direction, 2);
		add((uint16_t)(last | button), 3);
		add(0, 8 + pick(20));
	}

	void plan(uint16_t forward, uint16_t back)
	{
		count = at = 0;
		const uint16_t punch = PUNCHES[pick(3)], kick = KICKS[pick(3)];
		switch (pick(16))
		{
		case 0: add(forward, 10 + pick(40)); break;
		case 1: add(back, 10 + pick(40)); break;
		case 2: add((uint16_t)(back | DOWN), 20 + pick(60)); break;                   /* crouching guard */
		case 3: add(UP, 4); add(0, 18); add(pick(2) ? punch : kick, 4); add(0, 20); break;
		case 4: add((uint16_t)(UP | forward), 4); add(forward, 14); add(pick(2) ? punch : kick, 4); add(0, 24); break;
		case 5: add((uint16_t)(UP | back), 4); add(0, 14); add(kick, 4); add(0, 24); break;
		case 6: add(pick(2) ? punch : kick, 3); add(0, 10 + pick(14)); break;          /* standing normals */
		case 7: add((uint16_t)(DOWN | (pick(2) ? punch : kick)), 3); add(DOWN, 10 + pick(14)); break;
		case 8: motion({ DOWN, (uint16_t)(DOWN | forward), forward }, punch); break;   /* hadouken */
		case 9: motion({ forward, DOWN, (uint16_t)(DOWN | forward) }, punch); break;   /* shoryuken */
		case 10: motion({ DOWN, (uint16_t)(DOWN | back), back }, kick); break;          /* tatsumaki */
		case 11:                                                                         /* shakunetsu */
			motion({ back, (uint16_t)(DOWN | back), DOWN, (uint16_t)(DOWN | forward), forward }, punch);
			break;
		case 12:                                                                         /* the super */
			motion({ DOWN, (uint16_t)(DOWN | forward), forward, DOWN, (uint16_t)(DOWN | forward), forward }, punch);
			break;
		case 13: add(forward, 24 + pick(24)); add((uint16_t)((pick(2) ? forward : back) | (pick(2) ? HP : HK)), 3);
			add(0, 20); break;                                                           /* walk in and throw */
		case 14: add((uint16_t)(UP | forward), 4); add(0, 8);                         /* tatsumaki in the air */
			motion({ DOWN, (uint16_t)(DOWN | back), back }, kick); break;
		default: add(0, 30 + pick(90)); break;                                          /* nothing */
		}
	}

	uint16_t pad()
	{
		/* (a new round: now and then a whole round of guarding) */
		const int round = ram16(0xFF8D50u);
		if (round != round_seen)
		{
			round_seen = round;
			turtle = pick(8) == 0;
		}
		const bool facing_right = ram8(RAM_PLAYER(0) + PLAYER_FACING) != 0;
		const uint16_t forward = facing_right ? RIGHT : LEFT, back = facing_right ? LEFT : RIGHT;
		if (turtle)
			return (uint16_t)(back | (pick(3) ? DOWN : 0));
		if (left <= 0)
		{
			if (at >= count)
				plan(forward, back);
			left = steps[at][1];
			at++;
		}
		left--;
		return steps[at - 1][0];
	}
};

/* The round's ending, chosen as each round begins */
enum ending { ENDING_ANY, ENDING_ONE_WINS, ENDING_TIME_OVER, ENDING_DRAW, ENDING_DOUBLE_KO };

constexpr uint32_t RAM_MATCH_ROUND = 0xFF8D50u;    /* u16: the round being fought, 0 the first */
constexpr uint32_t RAM_ROUND_TIMER = 0xFF8DCEu;    /* u8: the clock's seconds, in BCD */
constexpr uint16_t GAMESTATE_FIGHT = 0x0A;
constexpr uint16_t LIFE_LAST = 0xFFFF;
constexpr long SERIES_FRAMES_MOST = 60000;              /* (the rooms' test aid's: a life at its last point) */

struct endings
{
	std::mt19937 random;
	int round_seen = -1, kind = ENDING_ANY;
	bool clock_set = false;

	explicit endings(unsigned seed) : random(seed * 7919u + 1u) {}

	void frame()
	{
		if (ram16(RAM_CURR_GAMESTATE) != GAMESTATE_FIGHT)
		{
			clock_set = false;
			return;
		}
		const int round = ram16(RAM_MATCH_ROUND);
		if (round != round_seen)
		{
			round_seen = round;
			const int roll = (int)(random() % 20);
			kind = roll < 7 ? ENDING_ONE_WINS : roll < 9 ? ENDING_TIME_OVER : roll < 11 ? ENDING_DRAW
				: roll < 13 ? ENDING_DOUBLE_KO : ENDING_ANY;
			clock_set = false;
		}
		if ((kind == ENDING_TIME_OVER || kind == ENDING_DRAW) && !clock_set)
		{
			set_ram8(RAM_ROUND_TIMER, 0x05);
			clock_set = true;
		}
		const uint16_t life_one = ram16(RAM_PLAYER(0) + PLAYER_LIFE), life_two = ram16(RAM_PLAYER(1) + PLAYER_LIFE);
		switch (kind)
		{
		case ENDING_ONE_WINS:
			if ((int16_t)life_two > 0)
				set_ram16(RAM_PLAYER(1) + PLAYER_LIFE, LIFE_LAST);
			break;
		case ENDING_DRAW:
			if (ram8(RAM_ROUND_TIMER) <= 0x01 && (int16_t)life_one > 0 && (int16_t)life_two > 0)
				set_ram16(RAM_PLAYER(1) + PLAYER_LIFE, life_one);
			break;
		case ENDING_DOUBLE_KO:
			if ((int16_t)life_one > 0)
				set_ram16(RAM_PLAYER(0) + PLAYER_LIFE, LIFE_LAST);
			if ((int16_t)life_two > 0)
				set_ram16(RAM_PLAYER(1) + PLAYER_LIFE, LIFE_LAST);
			break;
		default:
			break;
		}
	}
};

} // namespace

/* (neural.cpp's neural_frame writes its pad with it; the series asks for the network's controls instead, as the page
   does, and never calls it) */
void pad_write(int, uint16_t)
{
}

int main(int argc, char **argv)
{
	std::string assets, model, out;
	int series_count = 20, first_to = 3;
	unsigned seed = 1;
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		auto value = [&](void) { return index + 1 < argc ? std::string(argv[++index]) : std::string(); };
		if (argument == "--assets")
			assets = value();
		else if (argument == "--model")
			model = value();
		else if (argument == "--out")
			out = value();
		else if (argument == "--series")
			series_count = std::atoi(value().c_str());
		else if (argument == "--first-to")
			first_to = std::atoi(value().c_str());
		else if (argument == "--seed")
			seed = (unsigned)std::strtoul(value().c_str(), nullptr, 10);
	}
	if (assets.empty() || model.empty() || out.empty())
	{
		std::fprintf(stderr, "Usage: ssf2t_web_usage --assets FOLDER --model FILE.nrl --out FILE [--series N] "
			"[--first-to N] [--seed N]\n");
		return 2;
	}
	WebSeries series;
	std::string problem;
	if (!series.init(assets.c_str(), model.c_str(), problem))
	{
		std::fprintf(stderr, "web_usage: %s\n", problem.c_str());
		return 1;
	}
	game_usage_start();
	fighter one(seed);
	endings ending(seed);
	long frames = 0;
	for (int played = 0; played < series_count; played++)
	{
		series.begin_series(first_to);
		while (series.phase == WebSeriesPhase::Boot || series.phase == WebSeriesPhase::Select)
			series.step_bootstrap(1024);
		long series_frames = 0;
		while (series.phase == WebSeriesPhase::Fight)
		{
			/* (a series far longer than any (a first to 3 is some 12000 frames): where it stuck told, and left) */
			if (++series_frames > SERIES_FRAMES_MOST)
			{
				std::fprintf(stderr, "series %d stuck after %ld frames: gamestate %02X scene %02X players %d, "
					"round %d, rounds won %d - %d, lives %d - %d, the rules' phase %d\n", played + 1, series_frames,
					ram16(RAM_CURR_GAMESTATE), ram16(RAM_SCENE), ram8(RAM_PLAYERS_IN_PLAY), ram16(RAM_MATCH_ROUND),
					ram8(RAM_PLAYER(0) + 0x390u), ram8(RAM_PLAYER(1) + 0x390u),
					(int16_t)ram16(RAM_PLAYER(0) + PLAYER_LIFE), (int16_t)ram16(RAM_PLAYER(1) + PLAYER_LIFE),
					series.rules_phase());
				series.phase = WebSeriesPhase::Idle;    /* (the next series begins from power-on) */
				break;
			}
			ending.frame();
			series.step_fight(one.pad());
			size_t count = 0;
			cs_frame_mix(&count);    /* (the frame's sound mixed, as the page queues it) */
			frames++;
		}
		if (series.phase == WebSeriesPhase::Error)
		{
			std::fprintf(stderr, "web_usage: %s\n", series.error.c_str());
			return 1;
		}
		std::fprintf(stderr, "series %d: %d - %d in games, %d - %d in rounds\n", played + 1, series.wins[0],
			series.wins[1], series.rounds[0], series.rounds[1]);
		game_usage_save(out.c_str());    /* (after each series: a run stopped keeps what it marked) */
	}
	if (!game_usage_save(out.c_str()))
	{
		std::fprintf(stderr, "web_usage: %s could not be written\n", out.c_str());
		return 1;
	}
	std::fprintf(stderr, "%ld frames of fighting; the marks added to %s\n", frames, out.c_str());
	return 0;
}
