/**
 *    Name:        shadow_model.cpp
 *    Description: the Shadow's models (shadow_model.h)
 *    Version:     0.1.0
 *    Created:     09-12-2026
 *    Modified:    09-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "shadow_model.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{

const char kMagic[8] = { 'S', 'S', 'F', '2', 'T', 'S', 'H', 'D' };
const uint32_t kVersion = 10;
const size_t kChunkMost = 100000;

/* the controls, PAD_* of board_io.h */
const uint16_t kStick = 0x00F, kButtons = 0x3F0, kRight = 0x001, kLeft = 0x002, kDown = 0x004, kUp = 0x008;

uint64_t hash_of(const shadow_chunk &chunk)
{
	uint64_t hash = 1469598103934665603ull;

	for (uint16_t pad : chunk.pads)
		hash = (hash ^ pad) * 1099511628211ull;
	hash = (hash ^ chunk.action) * 1099511628211ull;
	hash = (hash ^ chunk.charge) * 1099511628211ull;
	return hash;
}

int averaged(int16_t a, uint32_t weight_a, int16_t b, uint32_t weight_b)
{
	return (int)(((long long)a * weight_a + (long long)b * weight_b) / (long long)(weight_a + weight_b));
}

FILE *open_file(const std::filesystem::path &path, bool writing)
{
#ifdef _WIN32
	return _wfopen(path.c_str(), writing ? L"wb" : L"rb");
#else
	return fopen(path.c_str(), writing ? "wb" : "rb");
#endif
}

} // namespace

shadow_chunk shadow_chunk_none(void)
{
	shadow_chunk none;

	memset(&none.at, 0, sizeof(none.at));
	none.at.shot = SHADOW_NONE_NEAR;
	none.at.stun_left = SHADOW_UNKNOWN;
	none.at.opponent_stun_left = SHADOW_UNKNOWN;
	none.at.down = none.at.opponent_down = SHADOW_UNKNOWN;
	none.at.dizzy = none.at.opponent_dizzy = SHADOW_UNKNOWN;
	none.at.wall = none.at.opponent_wall = SHADOW_UNKNOWN;
	none.at.move = none.at.opponent_move = SHADOW_UNKNOWN;
	none.at.phase = none.at.opponent_phase = SHADOW_UNKNOWN;
	none.at.own_shot_at = SHADOW_NONE_NEAR;
	none.at.shot_speed = none.at.own_shot_speed = SHADOW_SPEED_UNKNOWN;
	none.at.meter_level = none.at.opponent_meter_level = SHADOW_UNKNOWN;
	none.worth = 0.0f;
	none.count = 1;
	none.uses = 0;
	none.action = none.charge = none.super = 0;
	return none;
}

float shadow_distance_under(const shadow_situation &a, const shadow_situation &b, float limit)
{
	/* (the parts that tell most first, so that a chunk far off is given up soonest) */
	float d = 0.0f;

	if (a.doing != b.doing)
	{
		const bool both_ground_free = (a.doing == SHADOW_DOING_STAND || a.doing == SHADOW_DOING_CROUCH || a.doing == SHADOW_DOING_GUARD)
			&& (b.doing == SHADOW_DOING_STAND || b.doing == SHADOW_DOING_CROUCH || b.doing == SHADOW_DOING_GUARD);
		const bool both_stunned = (a.doing == SHADOW_DOING_HIT_STUN || a.doing == SHADOW_DOING_GUARD_STUN)
			&& (b.doing == SHADOW_DOING_HIT_STUN || b.doing == SHADOW_DOING_GUARD_STUN);
		d += both_ground_free ? 1.5f : both_stunned ? 2.0f : 4.0f;
		if (d > limit)
			return d;
	}
	/* (version 7's: where either is unknown, no distance. The opponent dizzy or down is a different game from
	   the opponent standing, as much as a different doing is) */
	if (a.opponent_dizzy != SHADOW_UNKNOWN && b.opponent_dizzy != SHADOW_UNKNOWN && a.opponent_dizzy != b.opponent_dizzy)
		d += 4.0f;
	if (a.opponent_down != SHADOW_UNKNOWN && b.opponent_down != SHADOW_UNKNOWN && a.opponent_down != b.opponent_down)
		d += 3.0f;
	/* (the opponent's move: another move tells most, another strength of the same special a little; and a move
	   starting is not the same move recovering, which is what a punish is) */
	if (a.opponent_move != SHADOW_UNKNOWN && b.opponent_move != SHADOW_UNKNOWN && a.opponent_move != b.opponent_move)
		d += SHADOW_MOVE_KIND(a.opponent_move) == SHADOW_MOVE_KIND(b.opponent_move) ? 0.75f : 2.5f;
	if (a.opponent_phase != SHADOW_UNKNOWN && b.opponent_phase != SHADOW_UNKNOWN && a.opponent_phase != b.opponent_phase)
		d += 2.0f;
	/* (the opponent's meter: a super in hand is another game, and the rest of the bar a little) */
	if (a.opponent_meter_level != SHADOW_UNKNOWN && b.opponent_meter_level != SHADOW_UNKNOWN)
		d += ((a.opponent_meter_level >= SHADOW_METER_FULL) != (b.opponent_meter_level >= SHADOW_METER_FULL) ? 1.5f : 0.0f)
			+ std::fabs((float)(a.opponent_meter_level - b.opponent_meter_level)) / 24.0f;
	if (d > limit)
		return d;
	if (a.opponent_doing != b.opponent_doing)
	{
		const bool both_ground_free = (a.opponent_doing == SHADOW_DOING_STAND || a.opponent_doing == SHADOW_DOING_CROUCH || a.opponent_doing == SHADOW_DOING_GUARD)
			&& (b.opponent_doing == SHADOW_DOING_STAND || b.opponent_doing == SHADOW_DOING_CROUCH || b.opponent_doing == SHADOW_DOING_GUARD);
		const bool both_busy = (a.opponent_doing == SHADOW_DOING_MOVE || a.opponent_doing == SHADOW_DOING_ATTACK)
			&& (b.opponent_doing == SHADOW_DOING_MOVE || b.opponent_doing == SHADOW_DOING_ATTACK);
		d += both_ground_free ? 1.0f : both_busy ? 1.5f : 3.0f;
	}
	/* (close in, where a throw's range is a few pixels, the distance tells three times as much) */
	const bool close = std::abs(a.gap) <= SHADOW_CLOSE && std::abs(b.gap) <= SHADOW_CLOSE;
	d += std::fabs((float)(a.gap - b.gap)) / (close ? 8.0f : 24.0f);
	if (d > limit)
		return d;
	if ((a.shot == SHADOW_NONE_NEAR) != (b.shot == SHADOW_NONE_NEAR))
		d += 3.0f;
	else if (a.shot != SHADOW_NONE_NEAR)
		d += std::fabs((float)(a.shot - b.shot)) / 32.0f;
	/* (version 9's: how fast it comes, and where one's own is; a speed not known is no distance) */
	if (a.shot != SHADOW_NONE_NEAR && b.shot != SHADOW_NONE_NEAR && a.shot_speed != SHADOW_SPEED_UNKNOWN
		&& b.shot_speed != SHADOW_SPEED_UNKNOWN)
		d += std::fabs((float)(a.shot_speed - b.shot_speed)) / 3.0f;
	if (a.own_shot_at != SHADOW_NONE_NEAR && b.own_shot_at != SHADOW_NONE_NEAR)
		d += std::fabs((float)(a.own_shot_at - b.own_shot_at)) / 48.0f;
	if (a.own_shot_at != SHADOW_NONE_NEAR && b.own_shot_at != SHADOW_NONE_NEAR
		&& a.own_shot_speed != SHADOW_SPEED_UNKNOWN && b.own_shot_speed != SHADOW_SPEED_UNKNOWN)
		d += std::fabs((float)(a.own_shot_speed - b.own_shot_speed)) / 6.0f;
	d += std::fabs((float)(a.height - b.height)) / 24.0f + std::fabs((float)(a.opponent_height - b.opponent_height)) / 24.0f;
	d += a.attack != b.attack ? 1.5f : 0.0f;
	if (d > limit)
		return d;
	d += a.own_shot != b.own_shot ? 1.0f : 0.0f;
	d += std::fabs((float)(std::min<int>(a.room, 200) - std::min<int>(b.room, 200))) / 64.0f;
	d += std::fabs((float)(a.lead - b.lead)) / 40.0f;
	d += a.meter != b.meter ? 0.5f : 0.0f;
	if (a.meter_level != SHADOW_UNKNOWN && b.meter_level != SHADOW_UNKNOWN)
		d += std::fabs((float)(a.meter_level - b.meter_level)) / 48.0f;
	if (a.wall != SHADOW_UNKNOWN && b.wall != SHADOW_UNKNOWN)
		d += std::fabs((float)(std::min<int>(a.wall, SHADOW_WALL_FAR) - std::min<int>(b.wall, SHADOW_WALL_FAR))) / 64.0f;
	if (a.opponent_wall != SHADOW_UNKNOWN && b.opponent_wall != SHADOW_UNKNOWN)
		d += std::fabs((float)(std::min<int>(a.opponent_wall, SHADOW_WALL_FAR)
			- std::min<int>(b.opponent_wall, SHADOW_WALL_FAR))) / 64.0f;
	if (a.down != SHADOW_UNKNOWN && b.down != SHADOW_UNKNOWN && a.down != b.down)
		d += 2.0f;
	if (a.dizzy != SHADOW_UNKNOWN && b.dizzy != SHADOW_UNKNOWN && a.dizzy != b.dizzy)
		d += 2.0f;
	if (a.move != SHADOW_UNKNOWN && b.move != SHADOW_UNKNOWN && a.move != b.move)
		d += SHADOW_MOVE_KIND(a.move) == SHADOW_MOVE_KIND(b.move) ? 0.5f : 1.5f;
	if (a.phase != SHADOW_UNKNOWN && b.phase != SHADOW_UNKNOWN && a.phase != b.phase)
		d += 1.0f;
	/* (version 3's: where either is unknown, no distance) */
	if (a.speed != SHADOW_SPEED_UNKNOWN && b.speed != SHADOW_SPEED_UNKNOWN)
		d += std::fabs((float)(a.speed - b.speed)) / 2.0f;
	d += std::fabs((float)(a.opponent_speed - b.opponent_speed)) / 2.0f;
	if (a.stun_left != SHADOW_UNKNOWN && b.stun_left != SHADOW_UNKNOWN)
		d += std::fabs((float)(a.stun_left - b.stun_left)) / 4.0f;
	if (a.opponent_stun_left != SHADOW_UNKNOWN && b.opponent_stun_left != SHADOW_UNKNOWN)
		d += std::fabs((float)(a.opponent_stun_left - b.opponent_stun_left)) / 3.0f;
	if (a.did != SHADOW_DID_UNKNOWN && b.did != SHADOW_DID_UNKNOWN && a.did != b.did)
		d += 1.0f;
	if (a.did2 != SHADOW_DID_UNKNOWN && b.did2 != SHADOW_DID_UNKNOWN && a.did2 != b.did2)
		d += 0.6f;
	if (a.did3 != SHADOW_DID_UNKNOWN && b.did3 != SHADOW_DID_UNKNOWN && a.did3 != b.did3)
		d += 0.3f;
	return d;
}

float shadow_distance(const shadow_situation &a, const shadow_situation &b)
{
	return shadow_distance_under(a, b, 1e30f);
}

bool shadow_alike(const shadow_chunk &a, const shadow_chunk &b)
{
	const shadow_situation &p = a.at, &q = b.at;

	if (a.pads != b.pads || a.action != b.action || a.charge != b.charge || a.super != b.super)
		return false;
	if (p.doing != q.doing || p.opponent_doing != q.opponent_doing || p.meter != q.meter || p.own_shot != q.own_shot
		|| p.attack != q.attack || p.did != q.did || p.did2 != q.did2 || p.did3 != q.did3)
		return false;
	/* (close in with a press, a throw's range: within a few pixels) */
	const bool pressing = std::any_of(a.pads.begin(), a.pads.end(), [](uint16_t pad) { return (pad & kButtons) != 0; });
	const int gap_near = std::abs(p.gap) <= SHADOW_CLOSE && std::abs(q.gap) <= SHADOW_CLOSE && pressing ? 4 : 12;
	if (std::abs(p.gap - q.gap) > gap_near || std::abs(p.height - q.height) > 8 || std::abs(p.opponent_height - q.opponent_height) > 8)
		return false;
	if ((p.shot == SHADOW_NONE_NEAR) != (q.shot == SHADOW_NONE_NEAR) || (p.shot != SHADOW_NONE_NEAR && std::abs(p.shot - q.shot) > 24))
		return false;
	if (std::abs(std::min<int>(p.room, 200) - std::min<int>(q.room, 200)) > 24 || std::abs(p.lead - q.lead) > 16)
		return false;
	/* (where one of them never sampled its own speed, that field says nothing and is not compared: the one
	   that knows it hands it over in the merge below, so an older chunk learns its speed by being used again
	   rather than a new one being kept beside it) */
	if ((p.speed != SHADOW_SPEED_UNKNOWN && q.speed != SHADOW_SPEED_UNKNOWN && std::abs(p.speed - q.speed) > 1)
		|| std::abs(p.opponent_speed - q.opponent_speed) > 1)
		return false;
	if ((p.stun_left == SHADOW_UNKNOWN) != (q.stun_left == SHADOW_UNKNOWN)
		|| (p.stun_left != SHADOW_UNKNOWN && std::abs(p.stun_left - q.stun_left) > 2))
		return false;
	if ((p.opponent_stun_left == SHADOW_UNKNOWN) != (q.opponent_stun_left == SHADOW_UNKNOWN)
		|| (p.opponent_stun_left != SHADOW_UNKNOWN && std::abs(p.opponent_stun_left - q.opponent_stun_left) > 2))
		return false;
	/* (version 7's, as the speed is: not compared where either does not know it, and handed over in the merge) */
	const auto differ = [](int16_t one, int16_t other) {
		return one != SHADOW_UNKNOWN && other != SHADOW_UNKNOWN && one != other;
	};
	const auto apart = [](int16_t one, int16_t other) {
		return one != SHADOW_UNKNOWN && other != SHADOW_UNKNOWN
			&& std::abs(std::min<int>(one, SHADOW_WALL_FAR) - std::min<int>(other, SHADOW_WALL_FAR)) > 24;
	};
	if (differ(p.down, q.down) || differ(p.opponent_down, q.opponent_down) || differ(p.dizzy, q.dizzy)
		|| differ(p.opponent_dizzy, q.opponent_dizzy) || apart(p.wall, q.wall) || apart(p.opponent_wall, q.opponent_wall)
		|| differ(p.move, q.move) || differ(p.opponent_move, q.opponent_move) || differ(p.phase, q.phase)
		|| differ(p.opponent_phase, q.opponent_phase))
		return false;
	const auto quicker = [](int16_t one, int16_t other) {
		return one != SHADOW_SPEED_UNKNOWN && other != SHADOW_SPEED_UNKNOWN && std::abs(one - other) > 2;
	};
	if (quicker(p.shot_speed, q.shot_speed) || quicker(p.own_shot_speed, q.own_shot_speed))
		return false;
	const auto fuller = [](int16_t one, int16_t other) {
		return one != SHADOW_UNKNOWN && other != SHADOW_UNKNOWN
			&& ((one >= SHADOW_METER_FULL) != (other >= SHADOW_METER_FULL) || std::abs(one - other) > 8);
	};
	if (fuller(p.meter_level, q.meter_level) || fuller(p.opponent_meter_level, q.opponent_meter_level))
		return false;
	if (p.own_shot_at != SHADOW_NONE_NEAR && q.own_shot_at != SHADOW_NONE_NEAR && std::abs(p.own_shot_at - q.own_shot_at) > 24)
		return false;
	return true;
}

int shadow_model_add(shadow_model &model, shadow_chunk &&made)
{
	const uint64_t hash = hash_of(made);
	std::vector<int> &alike = model.by_pads[hash];

	for (int index : alike)
	{
		shadow_chunk &kept = model.chunks[(size_t)index];

		if (!shadow_alike(kept, made))
			continue;
		const uint32_t had = kept.count, more = made.count ? made.count : 1;
		shadow_situation &p = kept.at;
		const shadow_situation &q = made.at;

		p.gap = (int16_t)averaged(p.gap, had, q.gap, more);
		p.height = (int16_t)averaged(p.height, had, q.height, more);
		p.opponent_height = (int16_t)averaged(p.opponent_height, had, q.opponent_height, more);
		if (p.shot != SHADOW_NONE_NEAR)
			p.shot = (int16_t)averaged(p.shot, had, q.shot, more);
		p.room = (int16_t)averaged(p.room, had, q.room, more);
		p.lead = (int16_t)averaged(p.lead, had, q.lead, more);
		if (p.speed == SHADOW_SPEED_UNKNOWN)
			p.speed = q.speed;    /* (an older chunk taking the speed of the first that knew it) */
		else if (q.speed != SHADOW_SPEED_UNKNOWN)
			p.speed = (int16_t)averaged(p.speed, had, q.speed, more);
		p.opponent_speed = (int16_t)averaged(p.opponent_speed, had, q.opponent_speed, more);
		if (p.stun_left != SHADOW_UNKNOWN)
			p.stun_left = (int16_t)averaged(p.stun_left, had, q.stun_left, more);
		if (p.opponent_stun_left != SHADOW_UNKNOWN)
			p.opponent_stun_left = (int16_t)averaged(p.opponent_stun_left, had, q.opponent_stun_left, more);
		for (int16_t shadow_situation::*known : { &shadow_situation::down, &shadow_situation::opponent_down,
			&shadow_situation::dizzy, &shadow_situation::opponent_dizzy, &shadow_situation::move,
			&shadow_situation::opponent_move, &shadow_situation::phase, &shadow_situation::opponent_phase })
			if (p.*known == SHADOW_UNKNOWN)
				p.*known = q.*known;
		if (p.own_shot_at != SHADOW_NONE_NEAR && q.own_shot_at != SHADOW_NONE_NEAR)
			p.own_shot_at = (int16_t)averaged(p.own_shot_at, had, q.own_shot_at, more);
		else if (p.own_shot_at == SHADOW_NONE_NEAR)
			p.own_shot_at = q.own_shot_at;
		for (int16_t shadow_situation::*speed : { &shadow_situation::shot_speed, &shadow_situation::own_shot_speed })
			if (p.*speed == SHADOW_SPEED_UNKNOWN)
				p.*speed = q.*speed;
			else if (q.*speed != SHADOW_SPEED_UNKNOWN)
				p.*speed = (int16_t)averaged(p.*speed, had, q.*speed, more);
		for (int16_t shadow_situation::*place : { &shadow_situation::wall, &shadow_situation::opponent_wall,
			&shadow_situation::meter_level, &shadow_situation::opponent_meter_level })
			if (p.*place == SHADOW_UNKNOWN)
				p.*place = q.*place;
			else if (q.*place != SHADOW_UNKNOWN)
				p.*place = (int16_t)averaged(p.*place, had, q.*place, more);
		kept.worth = (kept.worth * (float)had + made.worth * (float)more) / (float)(had + more);
		kept.count = had + more;
		kept.uses = (uint16_t)std::min<uint32_t>(0xFFFF, (uint32_t)kept.uses + made.uses);
		model.changed = true;
		return index;
	}
	if (made.count == 0)
		made.count = 1;
	model.chunks.push_back(std::move(made));
	alike.push_back((int)model.chunks.size() - 1);
	model.changed = true;
	return (int)model.chunks.size() - 1;
}

void shadow_model_compact(shadow_model &model)
{
	std::vector<shadow_chunk> were = std::move(model.chunks);

	model.chunks.clear();
	model.by_pads.clear();
	model.chunks.reserve(were.size());
	for (shadow_chunk &each : were)
		shadow_model_add(model, std::move(each));
}

void shadow_model_trim(shadow_model &model, size_t most)
{
	if (model.chunks.size() <= most)
		return;
	model.chunks.erase(model.chunks.begin(), model.chunks.end() - (ptrdiff_t)most);
	model.by_pads.clear();
	for (size_t index = 0; index < model.chunks.size(); index++)
		model.by_pads[hash_of(model.chunks[index])].push_back((int)index);
	model.changed = true;
}

bool shadow_model_read(const std::filesystem::path &path, shadow_model &model, std::string &problem)
{
	FILE *file = open_file(path, false);

	model.chunks.clear();
	model.by_pads.clear();
	model.loaded = true;
	model.whole = true;
	if (!file)
	{
		problem = "not there";
		return false;
	}
	char magic[8];
	uint32_t version = 0, count = 0;
	if (fread(magic, 1, 8, file) != 8 || memcmp(magic, kMagic, 8) || fread(&version, 4, 1, file) != 1
		|| version < 1 || version > kVersion || fread(&count, 4, 1, file) != 1)
	{
		fclose(file);
		problem = "not a model";
		model.whole = false;
		return false;
	}
	model.chunks.reserve(std::min<size_t>(count, kChunkMost));
	for (uint32_t index = 0; index < count; index++)
	{
		shadow_chunk read = shadow_chunk_none();
		uint8_t length = 0;
		const size_t fields = version >= 10 ? SHADOW_FIELDS : version == 9 ? SHADOW_FIELDS_V9 : version == 8 ? SHADOW_FIELDS_V8 : version == 7 ? SHADOW_FIELDS_V7 : version >= 5 ? SHADOW_FIELDS_V6 : version == 4 ? SHADOW_FIELDS_V4 : version == 3 ? SHADOW_FIELDS_V3
			: SHADOW_FIELDS_V2;
		bool good = fread(&read.at, 2, fields, file) == fields && fread(&read.worth, 4, 1, file) == 1;

		if (good && version >= 3)
			good = fread(&read.count, 4, 1, file) == 1;
		good = good && fread(&read.uses, 2, 1, file) == 1 && fread(&length, 1, 1, file) == 1 && length != 0;
		if (good)
		{
			read.pads.resize(length);
			good = fread(read.pads.data(), 2, length, file) == length;
		}
		if (good && version >= 2)
			good = fread(&read.action, 1, 1, file) == 1 && fread(&read.charge, 1, 1, file) == 1
				&& fread(&read.super, 1, 1, file) == 1;
		if (!good)
		{
			fclose(file);
			problem = "cut short";
			model.whole = false;
			return false;
		}
		if (version < 6)
			read.at.speed = SHADOW_SPEED_UNKNOWN;
		if (read.count == 0)
			read.count = 1;
		model.chunks.push_back(std::move(read));
	}
	fclose(file);
	/* (an older file: its like chunks merged now; a current one is kept merged as it is written) */
	if (version < kVersion)
	{
		shadow_model_compact(model);
		model.changed = true;
	}
	else
		for (size_t index = 0; index < model.chunks.size(); index++)
			model.by_pads[hash_of(model.chunks[index])].push_back((int)index);
	return true;
}

bool shadow_model_write(const std::filesystem::path &path, const shadow_model &model, std::string &problem)
{
	std::filesystem::path temporary = path;

	temporary += ".new";
	FILE *file = open_file(temporary, true);
	if (!file)
	{
		problem = "cannot be opened for writing";
		return false;
	}
	const uint32_t count = (uint32_t)model.chunks.size();
	fwrite(kMagic, 1, 8, file);
	fwrite(&kVersion, 4, 1, file);
	fwrite(&count, 4, 1, file);
	for (const shadow_chunk &each : model.chunks)
	{
		const uint8_t length = (uint8_t)std::min<size_t>(each.pads.size(), 255);

		fwrite(&each.at, 2, SHADOW_FIELDS, file);
		fwrite(&each.worth, 4, 1, file);
		fwrite(&each.count, 4, 1, file);
		fwrite(&each.uses, 2, 1, file);
		fwrite(&length, 1, 1, file);
		fwrite(each.pads.data(), 2, length, file);
		fwrite(&each.action, 1, 1, file);
		fwrite(&each.charge, 1, 1, file);
		fwrite(&each.super, 1, 1, file);
	}
	const bool written = ferror(file) == 0;
	fclose(file);
	if (!written)
	{
		problem = "cannot be written";
		return false;
	}
	std::error_code error;
	std::filesystem::rename(temporary, path, error);
	if (error)
	{
		problem = "cannot be put in place: " + error.message();
		return false;
	}
	return true;
}

int shadow_did(const shadow_chunk &chunk)
{
	int down = 0, in = 0, out = 0, up = 0, buttons = 0;

	if (chunk.pads.empty())
		return SHADOW_DID_UNKNOWN;
	if (chunk.action)
		return SHADOW_DID_SPECIAL;
	for (uint16_t pad : chunk.pads)
	{
		buttons += (pad & kButtons) != 0;
		up += (pad & kUp) != 0;
		down += (pad & kDown) != 0;
		in += (pad & kRight) != 0;
		out += (pad & kLeft) != 0;
	}
	const int frames = (int)chunk.pads.size();
	if (buttons)
		return SHADOW_DID_ATTACK;
	if (up)
		return SHADOW_DID_JUMP;
	if (down * 2 > frames)
		return SHADOW_DID_CROUCH;
	if (in * 2 > frames)
		return SHADOW_DID_WALK_IN;
	if (out * 2 > frames)
		return SHADOW_DID_WALK_OUT;
	return SHADOW_DID_NOTHING;
}
