/**
 *    Name:        shadow_model.cpp
 *    Description: unit test of the Shadow's models (ports/sdl2/shadow_model.h): alike chunks merged with their
 *                 counts and numbers averaged, unlike ones kept apart, the oldest trimmed, a file read back as
 *                 written, an older version's file read (and merged), a file cut short refused, what a chunk
 *                 did told from its controls, and version 7's knockdown, dizzy, walls and moves compared only
 *                 where both chunks know them
 *    Version:     0.1.0
 *    Created:     09-12-2026
 *    Modified:    09-12-2026
 *
 *    license:BSD-3-Clause
 *    Usage: shadow_model (its files in a folder of its own under the system's temporary one)
 */
#include "shadow_model.h"

#include "check.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

static std::string g_scratch;

static shadow_chunk chunk_of(std::vector<uint16_t> pads, int16_t gap, int16_t doing = SHADOW_DOING_STAND)
{
	shadow_chunk made = shadow_chunk_none();

	made.pads = std::move(pads);
	made.at.gap = gap;
	made.at.doing = doing;
	made.at.opponent_doing = SHADOW_DOING_STAND;
	return made;
}

TEST(alike_chunks_merge_with_their_counts_and_numbers_averaged)
{
	shadow_model model;
	shadow_chunk a = chunk_of({ 0x4, 0x5, 0x11 }, 100), b = chunk_of({ 0x4, 0x5, 0x11 }, 110);

	a.worth = 1.0f;
	b.worth = 0.0f;
	const int first = shadow_model_add(model, std::move(a));
	const int second = shadow_model_add(model, std::move(b));
	CHECK(first == 0 && second == 0);
	CHECK(model.chunks.size() == 1);
	CHECK(model.chunks[0].count == 2);
	CHECK(model.chunks[0].at.gap == 105);
	CHECK(model.chunks[0].worth > 0.49f && model.chunks[0].worth < 0.51f);
}

TEST(unlike_chunks_are_kept_apart)
{
	shadow_model model;

	shadow_model_add(model, chunk_of({ 0x4, 0x5, 0x11 }, 100));
	shadow_model_add(model, chunk_of({ 0x4, 0x5, 0x11 }, 140));                       /* too far */
	shadow_model_add(model, chunk_of({ 0x4, 0x5, 0x12 }, 100));                       /* other controls */
	shadow_model_add(model, chunk_of({ 0x4, 0x5, 0x11 }, 100, SHADOW_DOING_CROUCH));  /* other doing */
	CHECK(model.chunks.size() == 4);
	CHECK(model.chunks[0].count == 1);
}

TEST(the_distance_is_zero_for_the_same_and_grows_with_the_difference)
{
	const shadow_chunk a = chunk_of({ 0 }, 100), b = chunk_of({ 0 }, 124), c = chunk_of({ 0 }, 100, SHADOW_DOING_AIR);

	CHECK(shadow_distance(a.at, a.at) == 0.0f);
	CHECK(shadow_distance(a.at, b.at) > 0.9f && shadow_distance(a.at, b.at) < 1.1f);
	CHECK(shadow_distance(a.at, c.at) > 3.9f);
	/* (an unknown stun or did costs nothing against anything) */
	shadow_chunk d = chunk_of({ 0 }, 100);
	d.at.stun_left = 12;
	d.at.did = SHADOW_DID_WALK_IN;
	CHECK(shadow_distance(a.at, d.at) == 0.0f);
}

TEST(close_in_with_a_press_the_distance_is_told_finely)
{
	/* (a throw's range: ten pixels apart, far enough apart to be two chunks, and three times the distance) */
	shadow_model model;
	shadow_chunk a = chunk_of({ 0x11 }, 30), b = chunk_of({ 0x11 }, 40), far = chunk_of({ 0x11 }, 200), far_too = chunk_of({ 0x11 }, 210);

	CHECK(shadow_distance(a.at, b.at) > 1.2f && shadow_distance(a.at, b.at) < 1.3f);
	CHECK(shadow_distance(far.at, far_too.at) > 0.4f && shadow_distance(far.at, far_too.at) < 0.5f);
	shadow_model_add(model, std::move(a));
	shadow_model_add(model, std::move(b));
	shadow_model_add(model, std::move(far));
	shadow_model_add(model, std::move(far_too));
	CHECK(model.chunks.size() == 3);
	/* (without a press, as before: within twelve) */
	shadow_model_add(model, chunk_of({ 0x1 }, 30));
	shadow_model_add(model, chunk_of({ 0x1 }, 40));
	CHECK(model.chunks.size() == 4);
	/* (the opponent's stun left, known in both, counts; unknown in one, not) */
	shadow_chunk c = chunk_of({ 0 }, 100), d = chunk_of({ 0 }, 100);
	c.at.opponent_stun_left = 3;
	d.at.opponent_stun_left = 9;
	CHECK(shadow_distance(c.at, d.at) > 1.9f && shadow_distance(c.at, d.at) < 2.1f);
	d.at.opponent_stun_left = SHADOW_UNKNOWN;
	CHECK(shadow_distance(c.at, d.at) == 0.0f);
}

TEST(the_oldest_are_trimmed_and_the_index_rebuilt)
{
	shadow_model model;

	for (int16_t gap = 0; gap < 100; gap++)
		shadow_model_add(model, chunk_of({ (uint16_t)(gap + 1) }, gap));
	CHECK(model.chunks.size() == 100);
	shadow_model_trim(model, 10);
	CHECK(model.chunks.size() == 10);
	CHECK(model.chunks[0].at.gap == 90);
	/* (the newest still found as alike) */
	shadow_model_add(model, chunk_of({ 100 }, 99));
	CHECK(model.chunks.size() == 10 && model.chunks[9].count == 2);
}

TEST(a_file_reads_back_as_written)
{
	const std::filesystem::path path = std::filesystem::path(g_scratch) / "ryu_vs_ken.dat";
	shadow_model model, read;
	std::string problem;

	shadow_chunk special = chunk_of({ 0x4, 0x5, 0x11 }, 90);
	special.action = 1;
	special.super = 1;
	special.at.speed = 2;
	special.at.stun_left = 7;
	special.at.did = SHADOW_DID_CROUCH;
	special.at.did2 = SHADOW_DID_WALK_IN;
	special.at.did3 = SHADOW_DID_JUMP;
	special.at.opponent_stun_left = 9;
	special.at.down = 0;
	special.at.opponent_down = 1;
	special.at.dizzy = 0;
	special.at.opponent_dizzy = 1;
	special.at.wall = 40;
	special.at.opponent_wall = 500;
	special.at.move = SHADOW_MOVE_NONE;
	special.at.opponent_move = SHADOW_MOVE_SPECIAL(4, 2);
	special.at.phase = SHADOW_PHASE_NONE;
	special.at.opponent_phase = SHADOW_PHASE_RECOVERY;
	special.at.own_shot_at = 120;
	special.at.shot_speed = 15;
	special.at.own_shot_speed = 25;
	special.at.meter_level = 12;
	special.at.opponent_meter_level = SHADOW_METER_FULL;
	shadow_chunk again = special;
	again.at.gap = 92;
	shadow_model_add(model, std::move(special));
	shadow_chunk charged = chunk_of(std::vector<uint16_t>(72, 0x2), 150);
	charged.charge = 70;
	charged.worth = -0.25f;
	charged.uses = 3;
	shadow_model_add(model, std::move(charged));
	shadow_model_add(model, std::move(again));    /* (merges with the first) */
	CHECK(shadow_model_write(path, model, problem));
	CHECK(shadow_model_read(path, read, problem));
	CHECK(read.whole);
	CHECK(read.chunks.size() == 2);
	CHECK(read.chunks[0].count == 2 && read.chunks[0].action == 1 && read.chunks[0].super == 1);
	CHECK(read.chunks[0].at.speed == 2 && read.chunks[0].at.stun_left == 7 && read.chunks[0].at.did == SHADOW_DID_CROUCH);
	CHECK(read.chunks[0].at.did2 == SHADOW_DID_WALK_IN && read.chunks[0].at.did3 == SHADOW_DID_JUMP);
	CHECK(read.chunks[0].at.opponent_stun_left == 9);
	CHECK(read.chunks[0].at.down == 0 && read.chunks[0].at.opponent_down == 1);
	CHECK(read.chunks[0].at.dizzy == 0 && read.chunks[0].at.opponent_dizzy == 1);
	CHECK(read.chunks[0].at.wall == 40 && read.chunks[0].at.opponent_wall == 500);
	CHECK(read.chunks[0].at.opponent_move == SHADOW_MOVE_SPECIAL(4, 2) && read.chunks[0].at.move == SHADOW_MOVE_NONE);
	CHECK(read.chunks[0].at.opponent_phase == SHADOW_PHASE_RECOVERY && read.chunks[0].at.phase == SHADOW_PHASE_NONE);
	CHECK(read.chunks[0].at.own_shot_at == 120 && read.chunks[0].at.shot_speed == 15);
	CHECK(read.chunks[0].at.own_shot_speed == 25);
	CHECK(read.chunks[0].at.meter_level == 12 && read.chunks[0].at.opponent_meter_level == SHADOW_METER_FULL);
	CHECK(read.chunks[1].at.opponent_meter_level == SHADOW_UNKNOWN);
	CHECK(read.chunks[1].at.own_shot_at == SHADOW_NONE_NEAR && read.chunks[1].at.shot_speed == SHADOW_SPEED_UNKNOWN);
	CHECK(read.chunks[1].at.down == SHADOW_UNKNOWN && read.chunks[1].at.wall == SHADOW_UNKNOWN);
	CHECK(read.chunks[1].charge == 70 && read.chunks[1].uses == 3 && read.chunks[1].pads.size() == 72);
	CHECK(read.chunks[1].worth > -0.26f && read.chunks[1].worth < -0.24f);
	CHECK(read.by_pads.size() == 2);
}

/* A version 2 file by hand: the first ten fields a situation, no count */
static void write_v2(const std::filesystem::path &path, int copies)
{
	std::ofstream out(path, std::ios::binary);
	const char magic[8] = { 'S', 'S', 'F', '2', 'T', 'S', 'H', 'D' };
	const uint32_t version = 2, count = (uint32_t)copies;

	out.write(magic, 8);
	out.write((const char *)&version, 4);
	out.write((const char *)&count, 4);
	for (int index = 0; index < copies; index++)
	{
		const int16_t situation[SHADOW_FIELDS_V2] = { (int16_t)(100 + index), 40, 40, 0, 0, SHADOW_NONE_NEAR, 0, 50, 0, 0 };
		const float worth = 0.5f;
		const uint16_t uses = 0;
		const uint8_t length = 2, pads[4] = { 0x11, 0, 0x11, 0 }, extras[3] = { 0, 0, 0 };

		out.write((const char *)situation, sizeof(situation));
		out.write((const char *)&worth, 4);
		out.write((const char *)&uses, 2);
		out.write((const char *)&length, 1);
		out.write((const char *)pads, 4);
		out.write((const char *)extras, 3);
	}
}

TEST(an_older_files_chunks_are_read_and_merged)
{
	const std::filesystem::path path = std::filesystem::path(g_scratch) / "old.dat";
	shadow_model read;
	std::string problem;

	write_v2(path, 5);
	CHECK(shadow_model_read(path, read, problem));
	CHECK(read.whole);
	CHECK(read.chunks.size() == 1);
	CHECK(read.chunks[0].count == 5);
	CHECK(read.chunks[0].at.stun_left == SHADOW_UNKNOWN && read.chunks[0].at.did == SHADOW_DID_UNKNOWN);
	CHECK(read.chunks[0].at.opponent_down == SHADOW_UNKNOWN && read.chunks[0].at.opponent_dizzy == SHADOW_UNKNOWN);
	CHECK(read.chunks[0].at.opponent_wall == SHADOW_UNKNOWN);
	CHECK(read.changed);
}

TEST(knockdown_dizzy_and_walls_count_only_where_both_know_them)
{
	shadow_chunk standing = chunk_of({ 0x4 }, 60), down = chunk_of({ 0x4 }, 60), unknown = chunk_of({ 0x4 }, 60);

	standing.at.opponent_down = standing.at.opponent_dizzy = 0;
	down.at.opponent_down = 1;
	down.at.opponent_dizzy = 0;
	CHECK(shadow_distance(standing.at, down.at) >= 3.0f);
	CHECK(!shadow_alike(standing, down));
	/* (a chunk that never knew: no nearer or further for it, and merged with either) */
	CHECK(shadow_distance(standing.at, unknown.at) == 0.0f);
	CHECK(shadow_alike(standing, unknown) && shadow_alike(down, unknown));
	down.at.opponent_dizzy = 1;
	CHECK(shadow_distance(standing.at, down.at) >= 7.0f);

	/* (a wall far off is as good as none: past SHADOW_WALL_FAR, no further) */
	shadow_chunk cornered = chunk_of({ 0x4 }, 60), open = chunk_of({ 0x4 }, 60), wide = chunk_of({ 0x4 }, 60);
	cornered.at.opponent_wall = 0;
	open.at.opponent_wall = SHADOW_WALL_FAR;
	wide.at.opponent_wall = 700;
	CHECK(shadow_distance(cornered.at, open.at) > 4.0f);
	CHECK(shadow_distance(open.at, wide.at) == 0.0f);
	CHECK(!shadow_alike(cornered, open) && shadow_alike(open, wide));

	/* (the opponent's move: another strength of one special a little, another move more, and the move starting
	   is another thing from the move recovering) */
	shadow_chunk light = chunk_of({ 0x4 }, 60), heavy = chunk_of({ 0x4 }, 60), sweep = chunk_of({ 0x4 }, 60);
	light.at.opponent_move = SHADOW_MOVE_SPECIAL(4, 0);
	heavy.at.opponent_move = SHADOW_MOVE_SPECIAL(4, 2);
	sweep.at.opponent_move = SHADOW_MOVE_NORMAL(SHADOW_STANCE_CROUCH, 5);
	CHECK(shadow_distance(light.at, heavy.at) < shadow_distance(light.at, sweep.at));
	CHECK(!shadow_alike(light, heavy));
	light.at.opponent_phase = SHADOW_PHASE_STARTUP;
	shadow_chunk punished = light;
	punished.at.opponent_phase = SHADOW_PHASE_RECOVERY;
	CHECK(shadow_distance(light.at, punished.at) >= 2.0f && !shadow_alike(light, punished));
	/* (a high special id is not taken for another: the codes are compared whole) */
	shadow_chunk one = chunk_of({ 0x4 }, 60), other = chunk_of({ 0x4 }, 60);
	one.at.opponent_move = SHADOW_MOVE_SPECIAL(40, 0);
	other.at.opponent_move = SHADOW_MOVE_SPECIAL(41, 0);
	CHECK(!shadow_alike(one, other));

	/* (a fireball coming fast is not one coming slowly, where both are out and both speeds known) */
	shadow_chunk slow = chunk_of({ 0x4 }, 60), fast = chunk_of({ 0x4 }, 60);
	slow.at.shot = fast.at.shot = 150;
	slow.at.shot_speed = 12;
	fast.at.shot_speed = 25;
	CHECK(shadow_distance(slow.at, fast.at) > 4.0f && !shadow_alike(slow, fast));
	fast.at.shot_speed = SHADOW_SPEED_UNKNOWN;
	CHECK(shadow_distance(slow.at, fast.at) == 0.0f && shadow_alike(slow, fast));

	/* (the opponent with a super in hand is not the opponent a little short of one) */
	shadow_chunk short_of = chunk_of({ 0x4 }, 60), super_ready = chunk_of({ 0x4 }, 60), empty = chunk_of({ 0x4 }, 60);
	short_of.at.opponent_meter_level = SHADOW_METER_FULL - 4;
	super_ready.at.opponent_meter_level = SHADOW_METER_FULL;
	empty.at.opponent_meter_level = 0;
	CHECK(shadow_distance(short_of.at, super_ready.at) > 1.5f && !shadow_alike(short_of, super_ready));
	CHECK(shadow_distance(empty.at, short_of.at) > 1.5f);

	/* (the merge hands what is known to a chunk that did not know it) */
	shadow_model model;
	shadow_model_add(model, std::move(unknown));
	shadow_model_add(model, std::move(down));
	CHECK(model.chunks.size() == 1 && model.chunks[0].count == 2);
	CHECK(model.chunks[0].at.opponent_down == 1 && model.chunks[0].at.opponent_dizzy == 1);
}

TEST(a_file_cut_short_is_refused_but_what_was_read_kept)
{
	const std::filesystem::path whole = std::filesystem::path(g_scratch) / "whole.dat";
	const std::filesystem::path cut = std::filesystem::path(g_scratch) / "cut.dat";
	shadow_model model, read;
	std::string problem;

	for (int16_t gap = 0; gap < 4; gap++)
		shadow_model_add(model, chunk_of({ (uint16_t)(0x10 << gap) }, gap));
	CHECK(shadow_model_write(whole, model, problem));
	std::ifstream in(whole, std::ios::binary);
	std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	bytes.resize(bytes.size() - 5);
	std::ofstream(cut, std::ios::binary).write(bytes.data(), (std::streamsize)bytes.size());
	CHECK(!shadow_model_read(cut, read, problem));
	CHECK(!read.whole);
	CHECK(read.chunks.size() == 3);
	CHECK(problem == "cut short");
	CHECK(!shadow_model_read(std::filesystem::path(g_scratch) / "none.dat", read, problem));
	CHECK(problem == "not there");
}

TEST(what_a_chunk_did_is_told_from_its_controls)
{
	CHECK(shadow_did(chunk_of({ 0, 0, 0 }, 0)) == SHADOW_DID_NOTHING);
	CHECK(shadow_did(chunk_of({ 0x1, 0x1, 0x1, 0 }, 0)) == SHADOW_DID_WALK_IN);
	CHECK(shadow_did(chunk_of({ 0x2, 0x2, 0x2 }, 0)) == SHADOW_DID_WALK_OUT);
	CHECK(shadow_did(chunk_of({ 0x6, 0x6, 0x4 }, 0)) == SHADOW_DID_CROUCH);
	CHECK(shadow_did(chunk_of({ 0x9, 0x9 }, 0)) == SHADOW_DID_JUMP);
	CHECK(shadow_did(chunk_of({ 0x4, 0x5, 0x11 }, 0)) == SHADOW_DID_ATTACK);
	shadow_chunk special = chunk_of({ 0x4, 0x5, 0x11 }, 0);
	special.action = 1;
	CHECK(shadow_did(special) == SHADOW_DID_SPECIAL);
}

int main(int argc, char **argv)
{
	(void)argc;
	g_scratch = (std::filesystem::temp_directory_path() / "ssf2t_shadow_model_test").string();
	std::filesystem::remove_all(g_scratch);
	std::filesystem::create_directories(g_scratch);
	const int result = check::run_all(1, argv);
	std::filesystem::remove_all(g_scratch);
	return result;
}
