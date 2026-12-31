/**
 *    Name:        web_series.cpp
 *    Description: the browser port's series to a number of match wins (web_series.h)
 *    Version:     0.1.0
 *    license:BSD-3-Clause
 */
#include "web_series.h"

#include "board_io.h"
#include "build_info.h"
#include "cps2/machine.h"
#include "cps2/pads.h"
#include "csound.h"
#include "game/ai_reaction.h"
#include "game/assets.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/frame_delay.h"
#include "game/program.h"
#include "game/runner.h"
#include "game/select_time.h"
#include "game/stage_pack.h"
#include "game/video.h"
#include "match_rules.h"
#include "neural.h"
#include "replay.h"
#include "sound/board.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <random>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
constexpr int kTurbo = 2;            /* the window's game speed, as the supplied settings have it */
constexpr int kDifficulty = 1;       /* the service menu's, likewise */
constexpr uint32_t kNetplayGameId = 0x53463254u;    /* "SF2T", main.cpp's NETPLAY_GAME_ID */
constexpr const char *kBuildText = "Super Street Fighter II Turbo (wasm-ai)";
constexpr const char *kModelName = SSF2T_WEB_MODEL_NAME;    /* (the build's: yyMMdd.own-opponent.kind.vN) */
constexpr const char *kReplayFolder = "/replays";
constexpr int kBootFramesMost = 8000;
constexpr int kSelectFramesMost = 4000;
constexpr int kReplayHashInterval = 60;
/* MATCH_STAGE_INTRO and the states after it. The first match is shown from the stage intro on, so that its
   Round 1 and Fight indicators are seen; the select, VS and stage-load screens before it are still run at once. A
   rematch already begins its timed frames here, through match_rules. */
constexpr uint16_t kMatchStageIntro = 0x06;
constexpr uint16_t kMatchRoundStart = 0x08;
constexpr int kSeriesRulesRevision = 1;    /* (the match rules', match_rules.h: see begin_series) */
constexpr uint16_t kMatchFight = 0x0A;
constexpr uint32_t kPlayerRoundsWon = 0x390u;    /* u8: a player's round wins in the match (match_rules.cpp's) */

uint32_t options(void)
{
	/* settings_host_options(): turbo, difficulty, arcade timing, reduced frame delay, select time, Akuma banned */
	return (uint32_t)kTurbo | (uint32_t)kDifficulty << 4 | 1u << 8 | 1u << 9 | 1u << 11;
}

void (*board_sound_reset)(bool);

void sound_sync(void)
{
	cs_run_until(cps2_board.cycles);
}

void sound_reset_at_once(bool held)
{
	board_sound_reset(held);
	if (!held && cs_run_ahead(8000000, GAME_SOUND_READY_ADDRESS, GAME_SOUND_READY_VALUE) >= 8000000)
	{
		fprintf(stderr, "The Z80, let go, does not get through its start-up\n");
		std::abort();
	}
}

void apply_game_settings(void)
{
	const uint16_t coinage = cps2_read16(ROM_COINAGE_TABLE + COINAGE_FREE_PLAY, 0xFFFFu);

	set_ram8(RAM_REGION8_OPTION, COINAGE_FREE_PLAY);
	set_ram16(RAM_COINAGE_1, coinage);
	set_ram16(RAM_COINAGE_2, coinage);
	set_ram8(RAM_START_COST_LESS_1, 0);
	set_ram8(RAM_FREE_PLAY, 1);
	set_ram8(RAM_TURBO, (uint8_t)kTurbo);
	set_ram16(RAM_DIFFICULTY_SETTING, (uint16_t)((ram16(RAM_DIFFICULTY_SETTING) & 0xFF00u) | (uint8_t)kDifficulty));
}

/* modes.cpp's modes_versus_joins: the missing Start pressed six frames of every sixteen while the board is booted
   or waiting for its players. */
void versus_joins(uint16_t *in2)
{
	const uint8_t in_play = ram8(RAM_PLAYERS_IN_PLAY);

	if (in_play == 3 || ram8(RAM_BOOT_PENDING) != 0 || cps2_board.frame % 16 >= 6)
		return;
	if (!(in_play & 1))
		*in2 = (uint16_t)(*in2 & ~CPS2_START1);
	if (!(in_play & 2))
		*in2 = (uint16_t)(*in2 & ~CPS2_START2);
}

WebSeries *active;

void on_match_decided(int winner)
{
	if (!active || active->phase != WebSeriesPhase::Fight)
		return;
	if (winner < 0)
		return;
	active->wins[winner]++;
	if (active->wins[winner] >= active->target)
	{
		active->winner = winner;
		active->finished = true;
	}
}

/* Player 1's walk to Ryu on the character choice, as env.cpp's boot_to_a_fight does it: the board's frame count,
   a press every eighth frame, LP once Ryu is under the cursor. */
uint16_t auto_select_p1(void)
{
	if (ram8(RAM_SELECT_STATE) != 2 || ram8(RAM_PLAYER(0) + PLAYER_SELECT_CHOSEN) || (cps2_board.frame % 8))
		return 0;
	if (ram8(RAM_PLAYER(0) + 0x391u) == 0)
		return CPS2_PAD_LP;
	return (cps2_board.frame % 72) ? CPS2_PAD_RIGHT : CPS2_PAD_DOWN;
}

/* The board's power-on for a match: a blank EEPROM, the sound program attached, the 68000 reset and the frame
   runner ready. This is main.cpp's start_board plus frontend_online_power_on in the parts a browser needs. */
void power_on(void)
{
	uint16_t blank[CPS2_EEPROM_WORDS];
	for (uint16_t &cell : blank)
		cell = 0xFFFFu;

	/* (the previous series' rules are no longer played) */
	match_rules_hook(nullptr);
	cps2_board.eeprom_instant = true;
	cps2_reset();
	std::memcpy(cps2_board.eeprom.cells, blank, sizeof(blank));
	cs_attach();
	cps2_board.sound_sync = sound_sync;
	board_sound_reset = cps2_board.sound_reset;
	cps2_board.sound_reset = sound_reset_at_once;
	video_attach();
	program_reset();
	program_cycle_timing(2);
	game_frame_delay_reduced = 1;
	game_select_time_long = 0;
	game_ai_reaction_delay = 0;
	game_runner_start(0);
}

struct Engine
{
	match_rules_state rules;
	replay_data replay;
	uint64_t boot_frames = 0;
	int32_t recorded_frame = 0;
	bool recording = false;
	bool replay_saved = false;

	void before_frame(game_inputs &inputs)
	{
		apply_game_settings();
		match_rules_frame(&rules, &inputs);
		versus_joins(&inputs.in2);
	}

	void advance(uint16_t pad1, uint16_t pad2, bool record)
	{
		if (record)
		{
			replay.inputs.push_back((uint8_t)(pad1 & 0xFF));
			replay.inputs.push_back((uint8_t)(pad1 >> 8));
			replay.inputs.push_back((uint8_t)(pad2 & 0xFF));
			replay.inputs.push_back((uint8_t)(pad2 >> 8));
		}
		game_inputs board;
		const uint16_t pads[2] = { pad1, pad2 };
		cps2_inputs_from_pads(pads, &board.in0, &board.in1, &board.in2);
		before_frame(board);
		game_runner_frame(&board);
		if (record)
		{
			if (recorded_frame % kReplayHashInterval == 0)
				replay.hashes[recorded_frame] = cps2_state_hash();
			recorded_frame++;
		}
	}
};
Engine engine;
}

bool WebSeries::init(const char *assets, const char *model, std::string &problem)
{
	if (const char *bad = game_assets_load(assets))
	{
		problem = bad;
		phase = WebSeriesPhase::Error;
		error = problem;
		return false;
	}
	cps2_board.eeprom_instant = true;
	cps2_state_hash_skip(GAME_STATE_SKIPS, GAME_STATE_SKIP_COUNT);
	cps2_state_hash_unread(game_state_unread);
	sound_board_choose(SOUND_SEQUENCER);
	char why[512];
	if (!neural_load(model, why, (int)sizeof(why)))
	{
		problem = why;
		phase = WebSeriesPhase::Error;
		error = problem;
		return false;
	}
	active = this;
	match_rules_match_decided = on_match_decided;
	phase = WebSeriesPhase::Idle;
	return true;
}

void WebSeries::begin_series(int first_to)
{
	begin_series_seeded(first_to, std::random_device{}());
}

void WebSeries::begin_series_seeded(int first_to, uint32_t seed)
{
	if (phase == WebSeriesPhase::Error)
		return;
	ai_seed = seed;
	neural_seed(seed);
	target = first_to;
	finished = false;
	wins[0] = wins[1] = 0;
	rounds[0] = rounds[1] = 0;
	rounds_seen[0] = rounds_seen[1] = 0;
	fight_frames = 0;
	winner = -1;
	replay_bytes.clear();
	replay_name.clear();
	engine = Engine();
	phase = WebSeriesPhase::Boot;
	active = this;
	power_on();
	/* (revision 1: the series never goes back to the character choice, the player's Start left out, so revision
	   2's fade there changes nothing of it; its replays stay of version 2, as the replay check deployed reads) */
	match_rules_start(&engine.rules, kSeriesRulesRevision);
	/* (every match on the training stage, where the data has its pack: the rematches too) */
	if (game_stage_pack_available())
		match_rules_fix_stage(&engine.rules, GAME_STAGE_PACK_ID);
	engine.replay.options = options();
	engine.replay.build = kBuildText;
	engine.replay.names[0] = player_name;
	engine.replay.names[1] = std::string("Neural ") + kModelName;
}

void WebSeries::step_bootstrap(int most)
{
	if (phase == WebSeriesPhase::Boot)
	{
		for (int frame = 0; frame < most && phase == WebSeriesPhase::Boot; frame++)
		{
			engine.advance(0, 0, false);
			engine.boot_frames++;
			if (engine.boot_frames >= (uint64_t)kBootFramesMost)
			{
				phase = WebSeriesPhase::Error;
				error = "the game did not reach the character choice";
				return;
			}
			if (ram8(RAM_SELECT_STATE) == 2 && ram8(RAM_PLAYERS_IN_PLAY) == 3
				&& ram8(RAM_DEMO_INPUT_MODE) == 0)
			{
				engine.replay.preroll = (int32_t)engine.boot_frames;
				engine.recorded_frame = 0;
				engine.recording = true;
				phase = WebSeriesPhase::Select;
				match_rules_hook(&engine.rules);
				return;
			}
		}
	}
	else if (phase == WebSeriesPhase::Select)
	{
		for (int frame = 0; frame < most && phase == WebSeriesPhase::Select; frame++)
		{
			const uint16_t pad1 = auto_select_p1();
			const uint16_t pad2 = neural_controls(1);
			engine.advance(pad1, pad2, true);
			if (engine.recorded_frame > kSelectFramesMost)
			{
				phase = WebSeriesPhase::Error;
				error = "the character choice did not reach the match intro";
				return;
			}
			const uint16_t match_state = ram16(RAM_CURR_GAMESTATE);
			if ((match_state == kMatchStageIntro || match_state == kMatchRoundStart || match_state == kMatchFight)
				&& ram8(RAM_PLAYERS_IN_PLAY) == 3)
			{
				const uint8_t left = ram8(RAM_PLAYER(0) + 0x391u);
				const uint8_t right = ram8(RAM_PLAYER(1) + 0x391u);
				if (left != 0 || right != 0)
				{
					phase = WebSeriesPhase::Error;
					error = "the match is not Ryu against Ryu";
					return;
				}
				phase = WebSeriesPhase::Fight;
				game_runner_drawing(1);
				return;
			}
		}
	}
}

void WebSeries::step_fight(uint16_t pad1)
{
	if (phase != WebSeriesPhase::Fight)
		return;
	const uint16_t human = (uint16_t)(pad1 & 0x3FFu);    /* directions and the six buttons; no Start or coin */
	const uint16_t network = neural_controls(1);
	engine.advance(human, network, true);
	fight_frames++;
	/* (a round won: a player's count in the match up; a new match puts both back to none) */
	for (int side = 0; side < 2; side++)
	{
		const int now = ram8(RAM_PLAYER(side) + kPlayerRoundsWon);
		if (now > rounds_seen[side])
			rounds[side] += now - rounds_seen[side];
		rounds_seen[side] = now;
	}
	if (finished)
		phase = WebSeriesPhase::Finished;
}

int WebSeries::rules_phase() const
{
	return engine.rules.phase;
}

const std::vector<uint8_t> &WebSeries::recorded_inputs() const
{
	return engine.replay.inputs;
}

const std::map<int32_t, uint64_t> &WebSeries::recorded_hashes() const
{
	return engine.replay.hashes;
}

int32_t WebSeries::recorded_preroll() const
{
	return engine.replay.preroll;
}

bool WebSeries::save_replay(std::string &problem)
{
	if (engine.replay_saved)
		return true;
	engine.replay_saved = true;
	engine.replay.version = replay_version_of(kSeriesRulesRevision);
	engine.replay.game_id = MATCH_RULES_GAME_ID_OF(kNetplayGameId ^ game_assets_variant(), kSeriesRulesRevision);
	engine.replay.build = kBuildText;
	engine.replay.options = options();
	engine.replay.made = (uint64_t)time(nullptr);
	engine.replay.flags = engine.rules.fixed_stage == GAME_STAGE_PACK_ID ? REPLAY_FLAG_STAGE_PACK : 0;
	engine.replay.names[0] = player_name;
	engine.replay.names[1] = std::string("Neural ") + kModelName;
	/* (the record: the series' result and length, and what played it) */
	const double series_ms = (double)fight_frames * 1000.0 * CPS2_LINE_PIXELS * CPS2_LINES / CPS2_PIXEL_CLOCK;
	engine.replay.record = {
		{ "winner", winner == 0 ? "1" : winner == 1 ? "2" : "" },
		{ "first_to", std::to_string(target) },
		{ "games", std::to_string(wins[0]) + "-" + std::to_string(wins[1]) },
		{ "rounds", std::to_string(rounds[0]) + "-" + std::to_string(rounds[1]) },
		{ "series_frames", std::to_string(fight_frames) },
		{ "series_ms", std::to_string((uint64_t)(series_ms + 0.5)) },
		{ "ai_version", kModelName },
		{ "stage", engine.rules.fixed_stage == GAME_STAGE_PACK_ID ? "stage pack" : "random" },
		{ "app_version", SSF2T_VERSION_TEXT },
	};
	if (!player_id.empty())
		engine.replay.record["player_id"] = player_id;
	engine.replay.record["ai_seed"] = std::to_string(ai_seed);

	std::string path;
	if (!replay_save(engine.replay, kReplayFolder, path, problem))
		return false;
	std::ifstream stream(path, std::ios::binary);
	if (!stream)
	{
		problem = "the replay could not be read back";
		return false;
	}
	replay_bytes.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
	replay_name = std::filesystem::path(path).filename().string();
	return true;
}
