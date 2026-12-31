/**
 *    Name:        replay.h
 *    Description: a netplay match kept as a replay: the host's options, the two players' names and colour sets, the
 *                 frames run before the match and every confirmed frame's inputs; written, read and listed here
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    28-12-2026
 *
 *    license:BSD-3-Clause
 *    A match starts from the board's power-on with the host's options (the netplay screens' frontend_online_power_on),
 *    run a number of frames with nobody pressing anything to the players' character choice, then the match's frames
 *    on both players' inputs, the online match's rules at each frame's start (main.cpp's netplay_rules_frame). All of
 *    it is deterministic, so a replay keeps no state of the game (a saved state loads only into the process that saved
 *    it, game/state.h): the options, that number of frames and the inputs make the match again, frame for frame. The
 *    board's state hash every REPLAY_HASH_INTERVAL frames is kept too, so that a replay played on a build that runs
 *    otherwise says where it parted.
 *    The file (little endian): "SSF2TRPL", u16 version (1, 2 or 3: the match rules' revision 0, 1 or 2, match_rules.h), u32 the netplay game id (the build's game and its tables),
 *    a text (u16 length, bytes) the build's version, u32 the host's options, u8 flags, i32 the frames before the
 *    match, u64 Unix seconds it was made, two names (texts), two colour sets (u32 length, bytes), u32 frames, then
 *    4 bytes a frame (player 1's controls' word, player 2's), u32 hashes and that many (i32 frame, u64 hash).
 *    Names: the netplay names, or P1 and P2 where a player has none; in the file's name too.
 *    After the hashes, for the record (the browser build's: the series' result and length), a block of named texts:
 *    "META", u16 its version (1), u16 count, and that many (text name, text value). A build before it stops reading
 *    at the hashes and so plays such a replay as any other; a replay without it has no record.
 */
#ifndef SSF2T_SDL2_REPLAY_H
#define SSF2T_SDL2_REPLAY_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#define REPLAY_EXTENSION   ".ssf2trp"
#define REPLAY_FLAG_TEST_FIGHT 1    /* (the rooms' test aid: player 2's life cut now and then, which a replay does too) */
#define REPLAY_FLAG_STAGE_PACK 2    /* (every match on the stage pack's stage, match_rules_fix_stage: the browser's) */

struct replay_data
{
	uint16_t version = 3;                   /* the file's: the match rules' revision it is played by, plus one
	                                           (match_rules.h; replay_rules_revision) */
	uint32_t game_id = 0;
	std::string build;
	uint32_t options = 0;
	uint8_t flags = 0;
	int32_t preroll = 0;                    /* the frames run before the match, nobody pressing anything */
	uint64_t made = 0;
	std::string names[2];                   /* empty: P1, P2 */
	std::vector<uint8_t> colours[2];        /* each side's colour sets (colours_encode's) */
	std::vector<uint8_t> inputs;            /* 4 bytes a frame */
	std::map<int32_t, uint64_t> hashes;     /* after these frames */
	std::map<std::string, std::string> record;    /* the named texts after the hashes (none: not written) */

	int32_t frames() const { return int32_t(inputs.size() / 4); }
};

/* The match rules' revision (match_rules.h) a replay of the file version given is played by */
inline int replay_rules_revision(int version)
{
	return version - 1;
}

/* The file version of a replay played by the match rules' revision given */
inline uint16_t replay_version_of(int revision)
{
	return uint16_t(revision + 1);
}

/* A side's name as a replay shows it: its own, or P1 / P2 */
std::string replay_name(const replay_data &replay, int side);

/* Writes the replay into 'folder' (made if missing) as "YYYY-MM-DD_HH-MM-SS_P1name_vs_P2name.ssf2trp" (the names
   with what a file name cannot hold left out); 'path' the file written. False, and 'problem', if it cannot be */
bool replay_save(const replay_data &replay, const std::string &folder, std::string &path, std::string &problem);

/* Reads a replay: false, and 'problem', if it is not one or is cut short */
bool replay_load(const std::string &path, replay_data &replay, std::string &problem);

/* The replays in 'folder', newest first: each file's path, its two names, its frames and when it was made */
struct replay_entry
{
	std::string path;
	std::string names[2];
	int32_t frames = 0;
	uint64_t made = 0;
};
std::vector<replay_entry> replay_list(const std::string &folder);

#endif
