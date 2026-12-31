/**
 *    Name:        web_series.h
 *    Description: the browser port's game: a first-to-five or first-to-ten series of Ryu mirror matches against the AI Ryu,
 *                 the board from power-on, the character choices made automatically, and the replay kept
 *    Version:     0.1.0
 *    license:BSD-3-Clause
 *
 *    This is the part a window and a browser share: the board, the match rules, the neural network on player 2,
 *    the automatic Ryu choice of player 1, the count of match wins and the .ssf2trp recording. It does not draw,
 *    make a sound device or read a keyboard; the caller does those at its own pace.
 */
#ifndef SSF2T_WEB_SERIES_H
#define SSF2T_WEB_SERIES_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

enum class WebSeriesPhase
{
	Idle,       /* initialised, no series running */
	Boot,       /* from power-on to the character choice */
	Select,     /* choosing Ryu and running the select/VS screens at once, recording the series */
	Fight,      /* the first match's stage intro and round opening, fights, and rematches */
	Finished,   /* one player has the match wins the series is to */
	Error
};

struct WebSeries
{
	WebSeriesPhase phase = WebSeriesPhase::Idle;
	std::string error;
	bool finished = false;
	int wins[2] = { 0, 0 };
	int winner = -1;            /* 0 or 1 when finished */
	int target = 10;            /* the first to this many match wins */
	std::string player_name = "Player";    /* player 1's name in the replay (the page's) */
	std::string player_id;                 /* the browser's own random id (the page's): one player's series told apart */
	int rounds[2] = { 0, 0 };   /* the rounds each has won in the series (a drawn round, as the game has it, both) */
	uint64_t fight_frames = 0;  /* the series' frames from the first match's intro to the last's decision */
	int rounds_seen[2] = { 0, 0 };    /* (each one's round wins in the match being fought, as last seen) */

	/* What save_replay found. The caller may copy them into its own response. */
	std::vector<uint8_t> replay_bytes;
	std::string replay_name;

	/* The game's data and the network, read once. 'assets' and 'model' are sysroot paths in Emscripten. */
	bool init(const char *assets, const char *model, std::string &problem);

	/* Start a fresh series to 'first_to' match wins (power-on, blank EEPROM, the board's boot screens). */
	void begin_series(int first_to);

	/* The same, the network's choices drawn from 'seed' (begin_series draws one at random): what
	   tools/replay_check.cpp plays a series again from. The seed is in the replay's record (ai_seed) */
	void begin_series_seeded(int first_to, uint32_t seed);
	uint32_t ai_seed = 0;

	/* Advance at most 'most' frames through Boot and Select; returns once either finishes or the batch is used.
	   A set may call this repeatedly from its frame loop while phase is Boot/Select. */
	void step_bootstrap(int most);

	/* One frame of the series, player 1 on 'pad1' (CPS2_PAD_* bits), player 2 on the network. */
	void step_fight(uint16_t pad1);

	/* Write the recorded series as an .ssf2trp file and keep its bytes. Called after Finished. */
	bool save_replay(std::string &problem);

	/* The match rules' phase (match_rules.h's), for a test's report */
	int rules_phase() const;

	/* What has been recorded so far (tools/replay_check.cpp holds it against a replay as it goes): 4 bytes a frame,
	   player 1's pad and player 2's; the state hashes; the frames run before the recording began */
	const std::vector<uint8_t> &recorded_inputs() const;
	const std::map<int32_t, uint64_t> &recorded_hashes() const;
	int32_t recorded_preroll() const;

	/* Copy of the replay name for the JS side. */
	const char *replay_file_name() const { return replay_name.c_str(); }
};

#endif
