/**
 *    Name:        invite_code.h
 *    Description: a room's invite: self-contained text to copy and paste ("ssf2t1:" and Crockford base32) holding the
 *                 game's build, the room's secret, an expiry and the host's candidate addresses; no server looks it up
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    The record, before base32 (integers little-endian):
 *        u8 version (1), u32 game id, 16 bytes secret, u32 expiry (Unix seconds, 0: none), u8 flags (0),
 *        u8 candidate count (1 .. max_candidates), each: u8 family (4 or 6), 4 or 16 address bytes, u16 port,
 *        u32 checksum: the low half of SipHash-2-4 over everything before it, under a fixed key (not a secret: it
 *        catches a code cut short or mistyped, not a forged one)
 *    The base32 is Crockford's (0-9, A-Z without I, L, O, U); decoding takes either case, ignores spaces, dashes and
 *    line breaks, and reads O as 0 and I or L as 1. Whoever has the code has the secret: it is the room's key.
 */
#ifndef NETPLAY_INVITE_CODE_H
#define NETPLAY_INVITE_CODE_H

#include "netplay/siphash.h"
#include "netplay/transport.h"

#include <cstdint>
#include <string>
#include <vector>

namespace netplay
{

constexpr const char *invite_prefix = "ssf2t1:";
constexpr uint8_t invite_version = 1;
constexpr size_t invite_max_candidates = 8;

struct invite
{
	uint32_t game_id = 0;
	hash_key secret{};
	uint64_t expires = 0;                 // Unix seconds (0: never)
	std::vector<address> candidates;      // the host's: numeric "a.b.c.d:port" / "[v6]:port"
};

enum class invite_problem
{
	none,
	not_a_code,       // no "ssf2t1:" prefix (another game's, or not a code at all)
	malformed,        // a character base32 lacks, or too short, or the record does not parse
	bad_checksum,     // mistyped or cut short
	newer_version,    // made by a newer build of the game
	wrong_game,       // made by another build: the two would not play together
	expired,
	no_candidates     // no address to reach the host at
};

const char *invite_problem_text(invite_problem problem);

// The code for an invite (candidates that are not numeric addresses are left out; at most invite_max_candidates)
std::string encode_invite(const invite &made);

// The invite in 'text' (whitespace and anything before the prefix ignored), checked against this build's game id and
// the time now (Unix seconds); 'problem' says why not
bool decode_invite(const std::string &text, uint32_t game_id, uint64_t now_unix, invite &got, invite_problem &problem);

// Unix seconds now, by the system clock
uint64_t unix_now();

// Crockford base32, for the tests and the code
std::string base32_encode(const std::vector<uint8_t> &bytes);
bool base32_decode(const std::string &text, std::vector<uint8_t> &bytes);

} // namespace netplay

#endif
