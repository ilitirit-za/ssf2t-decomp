/**
 *    Name:        shadow_dump.cpp
 *    Description: what is in a Shadow model (ports/sdl2/shadow_model.h): its chunks and specials, how often each was
 *                 done and how it went, by what the side was doing and how far away, and the chunks most done
 *    Version:     0.1.0
 *    Created:     09-12-2026
 *    Modified:    09-12-2026
 *
 *    license:BSD-3-Clause
 *    Usage: shadow_dump FILE.dat [--chunks N] [--compact] [--only-specials]
 *    --chunks N: the N chunks done most, each with its situation and controls; --compact: like chunks merged and the
 *    file written back (an older file's, or one made by an older build); --only-specials: the file written back with
 *    its specials alone (a test's)
 */
#include "shadow_model.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

static const char *const doing_names[] = { "stand", "crouch", "guard", "air", "move", "attack", "guard stun", "hit stun",
	"held", "other" };
static const char *const did_names[] = { "?", "nothing", "walk in", "walk out", "crouch", "jump", "attack", "special" };
static const char *const attack_names[] = { "-", "low", "mid", "air" };

static std::string pads_text(const shadow_chunk &chunk)
{
	std::string text;
	uint16_t last = 0xFFFF;
	int run = 0;

	for (size_t index = 0; index <= chunk.pads.size(); index++)
	{
		const uint16_t pad = index < chunk.pads.size() ? chunk.pads[index] : 0xFFFF;

		if (pad == last)
		{
			run++;
			continue;
		}
		if (last != 0xFFFF)
		{
			static const char *const buttons[6] = { "LP", "MP", "HP", "LK", "MK", "HK" };
			char numpad = '5';
			const bool up = last & 0x8, down = last & 0x4, left = last & 0x2, right = last & 0x1;

			numpad = up ? (left ? '7' : right ? '9' : '8') : down ? (left ? '1' : right ? '3' : '2') : left ? '4' : right ? '6' : '5';
			text += numpad;
			for (int button = 0; button < 6; button++)
				if (last & (0x10 << button))
					text += buttons[button];
			if (run > 1)
				text += "x" + std::to_string(run);
			text += " ";
		}
		last = pad;
		run = 1;
	}
	return text;
}

int main(int argc, char **argv)
{
	int most = 0;
	bool compact = false, only_specials = false;
	const char *path = nullptr;

	for (int index = 1; index < argc; index++)
	{
		if (!strcmp(argv[index], "--chunks") && index + 1 < argc)
			most = atoi(argv[++index]);
		else if (!strcmp(argv[index], "--compact"))
			compact = true;
		else if (!strcmp(argv[index], "--only-specials"))
			only_specials = true;
		else
			path = argv[index];
	}
	if (!path)
	{
		std::fprintf(stderr, "Usage: shadow_dump FILE.dat [--chunks N] [--compact] [--only-specials]\n");
		return 2;
	}
	shadow_model model;
	std::string problem;
	const bool whole = shadow_model_read(path, model, problem);
	if (!whole && model.chunks.empty())
	{
		std::fprintf(stderr, "%s: %s\n", path, problem.c_str());
		return 1;
	}
	if (!whole)
		std::printf("(%s: what could be read)\n", problem.c_str());

	uint64_t done = 0, uses = 0, specials = 0, specials_done = 0;
	std::map<int, uint64_t> by_doing, by_did, by_attack;
	std::map<int, uint64_t> by_gap;
	std::map<int, std::pair<uint64_t, float>> by_action;    /* (done, worth summed) */
	std::map<int, uint64_t> used_action;
	float worth_sum = 0.0f;
	int worth_positive = 0, worth_negative = 0, unknown_stun = 0, unknown_did = 0;
	size_t frames = 0;

	for (const shadow_chunk &chunk : model.chunks)
	{
		done += chunk.count;
		uses += chunk.uses;
		frames += chunk.pads.size();
		by_doing[chunk.at.doing] += chunk.count;
		by_did[chunk.at.did] += chunk.count;
		by_attack[chunk.at.attack] += chunk.count;
		by_gap[std::min(chunk.at.gap / 48, 6)] += chunk.count;
		worth_sum += chunk.worth * (float)chunk.count;
		worth_positive += chunk.worth > 0.05f;
		worth_negative += chunk.worth < -0.05f;
		unknown_stun += chunk.at.stun_left == SHADOW_UNKNOWN && (chunk.at.doing == SHADOW_DOING_HIT_STUN || chunk.at.doing == SHADOW_DOING_GUARD_STUN);
		unknown_did += chunk.at.did == SHADOW_DID_UNKNOWN;
		if (chunk.action)
		{
			specials++;
			specials_done += chunk.count;
			by_action[chunk.action - 1].first += chunk.count;
			by_action[chunk.action - 1].second += chunk.worth * (float)chunk.count;
			used_action[chunk.action - 1] += chunk.uses;
		}
	}
	std::printf("%s\n", path);
	std::printf("  %zu chunks, done %llu times (%.1f each), used by the Shadow %llu times; %.1f frames a chunk\n",
		model.chunks.size(), (unsigned long long)done, model.chunks.empty() ? 0.0 : (double)done / (double)model.chunks.size(),
		(unsigned long long)uses, model.chunks.empty() ? 0.0 : (double)frames / (double)model.chunks.size());
	std::printf("  %llu specials (done %llu times)\n", (unsigned long long)specials, (unsigned long long)specials_done);
	for (const auto &[id, each] : by_action)
		std::printf("    special id %d: done %llu times, worth %+.2f, used by the Shadow %llu times\n", id,
			(unsigned long long)each.first, each.first ? each.second / (float)each.first : 0.0f,
			(unsigned long long)used_action[id]);
	std::printf("  worth: %+.3f on average, %d chunks positive, %d negative\n", done ? worth_sum / (float)done : 0.0f,
		worth_positive, worth_negative);
	std::printf("  unknown: stun left in %d stunned chunks, did in %d\n", unknown_stun, unknown_did);
	std::printf("  by what the side was doing:");
	for (const auto &[doing, count] : by_doing)
		std::printf(" %s %llu", doing < 10 ? doing_names[doing] : "?", (unsigned long long)count);
	std::printf("\n  by what it did before:");
	for (const auto &[did, count] : by_did)
		std::printf(" %s %llu", did < 8 ? did_names[did] : "?", (unsigned long long)count);
	std::printf("\n  by the opponent's attack:");
	for (const auto &[attack, count] : by_attack)
		std::printf(" %s %llu", attack < 4 ? attack_names[attack] : "?", (unsigned long long)count);
	std::printf("\n  by the distance (48 pixel bands):");
	for (const auto &[band, count] : by_gap)
		std::printf(" %d-%d: %llu", band * 48, band * 48 + 47, (unsigned long long)count);
	std::printf("\n");
	if (most > 0)
	{
		std::vector<const shadow_chunk *> order;

		for (const shadow_chunk &chunk : model.chunks)
			order.push_back(&chunk);
		std::sort(order.begin(), order.end(), [](const shadow_chunk *a, const shadow_chunk *b) { return a->count > b->count; });
		std::printf("  the %d done most:\n", std::min<int>(most, (int)order.size()));
		for (int index = 0; index < most && index < (int)order.size(); index++)
		{
			const shadow_chunk &c = *order[(size_t)index];

			std::printf("    x%u worth %+.2f uses %u | %s, opp %s%s, gap %d, h %d/%d, shot %s, lead %d%s, did %s < %s < %s, stun %d/%d, speed %d/%d, down %d/%d, dizzy %d/%d, wall %d/%d, move %d/%d, phase %d/%d, own shot %d, shot speed %d/%d, meter %d/%d\n",
				c.count, c.worth, c.uses, doing_names[std::min<int>(c.at.doing, 9)], doing_names[std::min<int>(c.at.opponent_doing, 9)],
				c.at.attack ? (std::string(" (") + attack_names[std::min<int>(c.at.attack, 3)] + ")").c_str() : "", c.at.gap,
				c.at.height, c.at.opponent_height, c.at.shot == SHADOW_NONE_NEAR ? "-" : std::to_string(c.at.shot).c_str(),
				c.at.lead, c.at.meter ? ", meter" : "", did_names[std::min<int>(c.at.did, 7)], did_names[std::min<int>(c.at.did2, 7)],
				did_names[std::min<int>(c.at.did3, 7)], c.at.stun_left, c.at.opponent_stun_left, c.at.speed, c.at.opponent_speed,
				c.at.down, c.at.opponent_down, c.at.dizzy, c.at.opponent_dizzy, c.at.wall, c.at.opponent_wall,
				c.at.move, c.at.opponent_move, c.at.phase, c.at.opponent_phase, c.at.own_shot_at, c.at.own_shot_speed,
				c.at.shot_speed, c.at.meter_level, c.at.opponent_meter_level);
			std::printf("      %s%s\n", c.action ? ("special " + std::to_string(c.action - 1) + ": ").c_str() : "",
				pads_text(c).c_str());
		}
	}
	if (only_specials && whole)
	{
		shadow_model specials_only;

		for (shadow_chunk &chunk : model.chunks)
			if (chunk.action)
				specials_only.chunks.push_back(std::move(chunk));
		if (!shadow_model_write(path, specials_only, problem))
		{
			std::fprintf(stderr, "%s: %s\n", path, problem.c_str());
			return 1;
		}
		std::printf("  written back with its %zu specials alone\n", specials_only.chunks.size());
		return 0;
	}
	if (compact && whole)
	{
		const size_t before = model.chunks.size();

		shadow_model_compact(model);
		if (!shadow_model_write(path, model, problem))
		{
			std::fprintf(stderr, "%s: %s\n", path, problem.c_str());
			return 1;
		}
		std::printf("  compacted: %zu chunks to %zu\n", before, model.chunks.size());
	}
	return 0;
}
