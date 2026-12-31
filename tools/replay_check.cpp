/**
 *    Name:        replay_check.cpp
 *    Description: a browser series' replay (ports/web) checked by playing it again: the series run anew from its
 *                 record's seed with player 1's recorded inputs, and everything else (player 2's inputs, the state
 *                 hashes, the record's results) held against what that makes
 *    Version:     0.1.0
 *    Created:     29-12-2026
 *    Modified:    29-12-2026
 *
 *    license:BSD-3-Clause
 *    The series is the page's own (web_series.cpp): the board from power-on, the character choice, the training
 *    stage, the rematches, the network on player 2 drawing its choices from the seed (neural_seed). Only player 1's
 *    pads come from the file. So a replay whose player 2 was not the network named, or not drawing from that seed,
 *    parts from its own replaying at the first frame the two differ; and the results are the replaying's, never the
 *    record's, which is checked against them. What cannot be told: whether player 1 was a person.
 *
 *    Writes one line of JSON: status ("verified", "rejected" with its problems, or "unverifiable": no seed, or the
 *    model or a stage pack missing), the record, the results, and each match and round.
 *
 *    Usage: ssf2t_replay_check --assets FOLDER --models FOLDER [--stage-pack FILE] REPLAY.ssf2trp
 *           (--habits: and each side's habits over the series, set_record.h's counts, to stderr)
 *           ssf2t_replay_check --version   (CHECK_VERSION: raised when what it checks or reports changes, so that
 *                                           tools/replay-archive/sync.py checks every replay again)
 */
#include "web_series.h"

#include "board_io.h"
#include "neural.h"
#include "replay.h"
#include "set_record.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace
{

constexpr int CHECK_VERSION = 1;
constexpr uint32_t RAM_MATCH_ROUND = 0xFF8D50u;     /* u16: the round being fought, 0 the first */
constexpr uint32_t RAM_ROUND_TIMER = 0xFF8DCEu;     /* u8: the clock's seconds, in BCD */
constexpr uint32_t PLAYER_ROUNDS_WON = 0x390u;
constexpr uint16_t GAMESTATE_FIGHT = 0x0A;
constexpr double FRAME_MS = 1000.0 * 512.0 * 262.0 / 8000000.0;    /* (CPS2_LINE_PIXELS * CPS2_LINES / CPS2_PIXEL_CLOCK) */

std::string json_text(const std::string &text)
{
	std::string out = "\"";
	for (const char each : text)
	{
		if (each == '"' || each == '\\')
			out += '\\';
		if ((unsigned char)each < 0x20)
			continue;
		out += each;
	}
	return out + "\"";
}

struct round_result
{
	int match, number, winner;    /* winner 0 or 1, -1 drawn */
	const char *ending;           /* "ko", "time", "double ko", "draw" */
	long fight_frames;
	int life[2];
	int clock;
};

struct match_result
{
	int winner;
	int rounds[2];
	long frames;
};

std::string record_value(const replay_data &replay, const char *name)
{
	const auto found = replay.record.find(name);
	return found == replay.record.end() ? std::string() : found->second;
}

} // namespace

/* (neural.cpp's neural_frame writes its pad with it; the series asks for the network's controls, and never calls it) */
void pad_write(int, uint16_t)
{
}

int main(int argc, char **argv)
{
	std::string assets, models, stage_pack, path;
	bool show_habits = false;
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		auto value = [&](void) { return index + 1 < argc ? std::string(argv[++index]) : std::string(); };
		if (argument == "--version")
		{
			std::printf("%d\n", CHECK_VERSION);
			return 0;
		}
		if (argument == "--habits")
		{
			show_habits = true;
			continue;
		}
		if (argument == "--assets")
			assets = value();
		else if (argument == "--models")
			models = value();
		else if (argument == "--stage-pack")
			stage_pack = value();
		else
			path = argument;
	}
	if (assets.empty() || models.empty() || path.empty())
	{
		std::fprintf(stderr, "Usage: ssf2t_replay_check --assets FOLDER --models FOLDER [--stage-pack FILE] REPLAY\n");
		return 2;
	}
	replay_data replay;
	std::string problem;
	if (!replay_load(path, replay, problem))
	{
		std::printf("{\"status\":\"rejected\",\"problems\":[%s]}\n", json_text("not a replay: " + problem).c_str());
		return 1;
	}
	std::vector<std::string> problems;
	auto finish = [&](const char *status, const std::string &rest) {
		std::string list;
		for (const std::string &each : problems)
			list += (list.empty() ? "" : ",") + json_text(each);
		std::string record;
		for (const auto &[name, value] : replay.record)
			record += (record.empty() ? "" : ",") + json_text(name) + ":" + json_text(value);
		std::printf("{\"status\":%s,\"problems\":[%s],\"player\":%s,\"opponent\":%s,\"made\":%llu,\"frames\":%d,"
			"\"record\":{%s}%s}\n", json_text(status).c_str(), list.c_str(), json_text(replay.names[0]).c_str(),
			json_text(replay.names[1]).c_str(), (unsigned long long)replay.made, replay.frames(), record.c_str(),
			rest.c_str());
		return std::strcmp(status, "verified") == 0 ? 0 : 1;
	};

	const std::string seed_text = record_value(replay, "ai_seed"), model = record_value(replay, "ai_version");
	const int first_to = std::atoi(record_value(replay, "first_to").c_str());
	if (seed_text.empty() || model.empty() || first_to < 1)
	{
		problems.push_back("no seed, model or target in its record: made before series were checkable");
		return finish("unverifiable", "");
	}
	const std::string model_path = models + "/" + model + ".nrl";
	if (!std::filesystem::exists(model_path))
	{
		problems.push_back("no model " + model + " in " + models);
		return finish("unverifiable", "");
	}
	if (replay.flags & REPLAY_FLAG_STAGE_PACK)
	{
		if (stage_pack.empty() || !std::filesystem::exists(stage_pack))
		{
			problems.push_back("fought on a stage pack, and none given (--stage-pack)");
			return finish("unverifiable", "");
		}
		setenv("SSF2T_STAGE_PACK", stage_pack.c_str(), 1);
	}

	WebSeries series;
	if (!series.init(assets.c_str(), model_path.c_str(), problem))
	{
		problems.push_back(problem);
		return finish("unverifiable", "");
	}
	series.player_name = replay.names[0];
	series.begin_series_seeded(first_to, (uint32_t)std::strtoul(seed_text.c_str(), nullptr, 10));

	/* (the boot and the character choice: player 1 the page's own walk to Ryu, player 2 the network; then the fight
	    on player 1's recorded pads; every frame's two pads held against the file's as they are recorded) */
	const std::vector<uint8_t> &mine = series.recorded_inputs();
	size_t compared = 0;
	auto same_so_far = [&](void) {
		for (; compared < mine.size(); compared++)
			if (compared >= replay.inputs.size() || mine[compared] != replay.inputs[compared])
			{
				const size_t frame = compared / 4;
				problems.push_back(std::string(compared % 4 < 2 ? "player 1's" : "player 2's") + " pad parts at frame "
					+ std::to_string(frame) + (compared >= replay.inputs.size() ? " (the file has ended)" : ""));
				return false;
			}
		return true;
	};
	while (series.phase == WebSeriesPhase::Boot || series.phase == WebSeriesPhase::Select)
	{
		series.step_bootstrap(1);
		if (!same_so_far())
			return finish("rejected", "");
	}
	if (series.phase != WebSeriesPhase::Fight)
	{
		problems.push_back("the series did not reach its fight: " + series.error);
		return finish("rejected", "");
	}
	if (series.recorded_preroll() != replay.preroll)
		problems.push_back("its boot ran " + std::to_string(replay.preroll) + " frames, the series' "
			+ std::to_string(series.recorded_preroll()));

	std::vector<round_result> rounds;
	std::vector<match_result> matches;
	int seen_rounds[2] = { 0, 0 }, wins_seen[2] = { 0, 0 }, round_number = 0;
	set_record habits[2];    /* (--habits: each side's record of the other over the series, to stderr) */
	bool habits_fighting = false;
	long fight_frames = 0, match_frames = 0;
	while (series.phase == WebSeriesPhase::Fight)
	{
		const size_t at = mine.size();
		if (at + 4 > replay.inputs.size())
		{
			problems.push_back("the file ends before the series is decided");
			return finish("rejected", "");
		}
		series.step_fight((uint16_t)(replay.inputs[at] | replay.inputs[at + 1] << 8));
		if (!same_so_far())
			return finish("rejected", "");
		match_frames++;
		if (ram16(RAM_CURR_GAMESTATE) == GAMESTATE_FIGHT)
			fight_frames++;
		if (show_habits)
		{
			const bool fighting = ram16(RAM_CURR_GAMESTATE) == GAMESTATE_FIGHT
				&& (int16_t)ram16(RAM_PLAYER(0) + PLAYER_LIFE) >= 0 && (int16_t)ram16(RAM_PLAYER(1) + PLAYER_LIFE) >= 0;
			if (fighting)
			{
				set_facts one, two;
				neural_facts(0, &one);
				neural_facts(1, &two);
				habits[0].frame(one, two);
				habits[1].frame(two, one);
			}
			else if (habits_fighting)
			{
				const int life[2] = { (int16_t)ram16(RAM_PLAYER(0) + PLAYER_LIFE), (int16_t)ram16(RAM_PLAYER(1) + PLAYER_LIFE) };
				habits[0].end_round(life[0] > life[1]);
				habits[1].end_round(life[1] > life[0]);
			}
			habits_fighting = fighting;
		}
		/* (a round decided: a side's round wins in the match up, both for a drawn round) */
		int now[2], up = 0;
		for (int side = 0; side < 2; side++)
		{
			now[side] = ram8(RAM_PLAYER(side) + PLAYER_ROUNDS_WON);
			up |= now[side] > seen_rounds[side] ? 1 << side : 0;
		}
		if (up)
		{
			const int life[2] = { (int16_t)ram16(RAM_PLAYER(0) + PLAYER_LIFE), (int16_t)ram16(RAM_PLAYER(1) + PLAYER_LIFE) };
			const uint8_t clock_bcd = ram8(RAM_ROUND_TIMER);
			const int clock = (clock_bcd >> 4) * 10 + (clock_bcd & 0x0F);
			const int winner = up == 3 ? -1 : up == 1 ? 0 : 1;
			const char *ending = up == 3 ? (life[0] <= 0 && life[1] <= 0 ? "double ko" : "draw")
				: life[1 - winner] <= 0 ? "ko" : "time";
			rounds.push_back({ (int)matches.size() + 1, ++round_number, winner, ending, fight_frames, { life[0], life[1] },
				clock });
			fight_frames = 0;
		}
		for (int side = 0; side < 2; side++)
			seen_rounds[side] = now[side] < seen_rounds[side] ? now[side] : std::max(seen_rounds[side], now[side]);
		/* (a match decided: the series' wins up; the next match's rounds begin again from none) */
		if (series.wins[0] != wins_seen[0] || series.wins[1] != wins_seen[1])
		{
			const int winner = series.wins[0] != wins_seen[0] ? 0 : 1;
			int won[2] = { 0, 0 };
			for (const round_result &round : rounds)
				if (round.match == (int)matches.size() + 1)
					for (int side = 0; side < 2; side++)
						won[side] += round.winner == side || round.winner < 0 ? 1 : 0;
			matches.push_back({ winner, { won[0], won[1] }, match_frames });
			match_frames = 0;
			round_number = 0;
			wins_seen[0] = series.wins[0];
			wins_seen[1] = series.wins[1];
		}
	}
	if (show_habits)
		for (int side = 0; side < 2; side++)
		{
			const set_record &h = habits[side];
			std::fprintf(stderr, "habits of side %d: %d rounds, %.1f fight minutes; its jumps %d (anti-aired %d, punished on "
				"landing %d), at the other's whiff %d (anti-aired or punished %d); the other's jumps %d, whiffs %d, "
				"fireballs %d, blocks %d; the other's wake-ups %d (attacks %d, jumps %d); out of block %d (pressed %d)\n",
				side + 1, h.rounds, h.frames / 3600.0, h.my_jumps, h.my_anti_aired, h.my_punished, h.whiff_jumps,
				h.whiff_jumps_bad, h.their_jumps, h.their_whiffs, h.their_fireballs, h.their_blocks, h.wakes,
				h.wake_attacks, h.wake_jumps, h.block_ends, h.block_presses);
		}
	if (mine.size() != replay.inputs.size())
		problems.push_back("the file goes on " + std::to_string((replay.inputs.size() - mine.size()) / 4)
			+ " frames past the series' end");
	/* (the state hashes: the file's, every one, the series' own) */
	int hashes_checked = 0;
	for (const auto &[frame, hash] : replay.hashes)
	{
		const auto own = series.recorded_hashes().find(frame);
		if (own == series.recorded_hashes().end() || own->second != hash)
		{
			problems.push_back("the state hash at frame " + std::to_string(frame) + " differs");
			break;
		}
		hashes_checked++;
	}
	/* (the record against the results) */
	const int winner = series.winner;
	auto expect = [&](const char *name, const std::string &value) {
		const std::string recorded = record_value(replay, name);
		if (recorded != value)
			problems.push_back(std::string("the record's ") + name + " is " + json_text(recorded) + ", the series' "
				+ json_text(value));
	};
	const long series_frames = (long)series.fight_frames;
	expect("winner", winner == 0 ? "1" : winner == 1 ? "2" : "");
	expect("games", std::to_string(series.wins[0]) + "-" + std::to_string(series.wins[1]));
	expect("rounds", std::to_string(series.rounds[0]) + "-" + std::to_string(series.rounds[1]));
	expect("series_frames", std::to_string(series_frames));
	expect("first_to", std::to_string(first_to));

	std::string rest = ",\"hashes_checked\":" + std::to_string(hashes_checked) + ",\"results\":{\"winner\":"
		+ std::to_string(winner + 1) + ",\"first_to\":" + std::to_string(first_to) + ",\"games\":["
		+ std::to_string(series.wins[0]) + "," + std::to_string(series.wins[1]) + "],\"rounds\":["
		+ std::to_string(series.rounds[0]) + "," + std::to_string(series.rounds[1]) + "],\"series_frames\":"
		+ std::to_string(series_frames) + ",\"series_ms\":" + std::to_string((long long)(series_frames * FRAME_MS + 0.5))
		+ "},\"matches\":[";
	for (size_t index = 0; index < matches.size(); index++)
		rest += std::string(index ? "," : "") + "{\"winner\":" + std::to_string(matches[index].winner + 1)
			+ ",\"rounds\":[" + std::to_string(matches[index].rounds[0]) + "," + std::to_string(matches[index].rounds[1])
			+ "],\"frames\":" + std::to_string(matches[index].frames) + "}";
	rest += "],\"rounds\":[";
	for (size_t index = 0; index < rounds.size(); index++)
	{
		const round_result &round = rounds[index];
		rest += std::string(index ? "," : "") + "{\"match\":" + std::to_string(round.match) + ",\"number\":"
			+ std::to_string(round.number) + ",\"winner\":" + std::to_string(round.winner + 1) + ",\"ending\":"
			+ json_text(round.ending) + ",\"fight_frames\":" + std::to_string(round.fight_frames) + ",\"life\":["
			+ std::to_string(round.life[0]) + "," + std::to_string(round.life[1]) + "],\"clock\":"
			+ std::to_string(round.clock) + "}";
	}
	rest += "]";
	return finish(problems.empty() ? "verified" : "rejected", rest);
}
