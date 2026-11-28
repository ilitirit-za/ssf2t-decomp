/* Unit tests of the table files (game/table_files.h): each element width written big-endian into the view its
   comment names, a table the same as the program's changing nothing, negative and hexadecimal values, comments
   among the values, and every way a file is refused (a wrong count, a value too wide, no address, past the end, not
   an array) */
#define CHECK_MAIN
#include "check.h"

#include "game/table_files.h"

#include <string>
#include <vector>

namespace
{

struct images
{
	std::vector<uint8_t> data = std::vector<uint8_t>(64, 0);
	std::vector<uint8_t> deciphered = std::vector<uint8_t>(64, 0);
	game_table_counts counts = {};

	const char *apply(const std::string &text)
	{
		return game_table_text_apply(text.c_str(), "test.h", data.data(), deciphered.data(), 64u, &counts);
	}
};

} // namespace

TEST(widths_go_big_endian_into_the_named_view)
{
	images made;
	CHECK(made.apply("/* header */\n"
		"/* 0x000010, 4 bytes, read as data */\nconst uint8_t a[4] =\n{\n\t1, 2, 3, 255\n};\n"
		"/* 0x000020, 4 bytes, read PC-relative (the deciphered program) */\nconst uint16_t b[2] = { 0x1234, 0xABCD };\n"
		"/* 0x000030, 4 bytes, read as data */\nconst uint32_t c[1] = { 0x01020304, };\n") == nullptr);
	CHECK_EQ(made.counts.tables, 3u);
	CHECK_EQ(made.counts.changed, 12u);
	CHECK_EQ(made.data[0x10], 1);
	CHECK_EQ(made.data[0x13], 255);
	CHECK_EQ(made.deciphered[0x20], 0x12);
	CHECK_EQ(made.deciphered[0x21], 0x34);
	CHECK_EQ(made.deciphered[0x23], 0xCD);
	CHECK_EQ(made.data[0x20], 0);
	CHECK_EQ(made.data[0x30], 1);
	CHECK_EQ(made.data[0x33], 4);
}

TEST(the_same_values_change_nothing)
{
	images made;
	made.data[8] = 7;
	CHECK(made.apply("/* 0x000008, 2 bytes, read as data */ const uint8_t a[2] = { 7, 0 };") == nullptr);
	CHECK_EQ(made.counts.tables, 1u);
	CHECK_EQ(made.counts.changed, 0u);
}

TEST(negative_values_and_comments_among_them)
{
	images made;
	CHECK(made.apply("/* 0x000000, read as data */\nconst uint16_t a[3] = { -1, /* a note */ -32768, // more\n 2 };") == nullptr);
	CHECK_EQ(made.data[0], 0xFF);
	CHECK_EQ(made.data[1], 0xFF);
	CHECK_EQ(made.data[2], 0x80);
	CHECK_EQ(made.data[3], 0x00);
	CHECK_EQ(made.data[5], 2);
}

TEST(bad_files_are_refused_with_their_line)
{
	images made;
	const char *wrong = made.apply("/* 0x000000 */\nconst uint8_t a[3] = { 1, 2 };");
	CHECK(wrong != nullptr && std::string(wrong).find("test.h:2") != std::string::npos);
	CHECK(made.apply("/* 0x000000 */ const uint8_t a[1] = { 256 };") != nullptr);
	CHECK(made.apply("/* 0x000000 */ const int8_t a[1] = { 1 };") != nullptr);
	CHECK(made.apply("/* no address */ const uint8_t a[1] = { 1 };") != nullptr);
	CHECK(made.apply("/* 0x00003F */ const uint16_t a[1] = { 1 };") != nullptr);
	CHECK(made.apply("int a = 1;") != nullptr);
	CHECK(made.apply("/* 0x000000 */ const uint8_t a[2] = { 1 2 };") != nullptr);
}

TEST(no_folder_is_no_tables)
{
	images made;
	CHECK(game_table_folder_apply("no such folder", made.data.data(), made.deciphered.data(), 64u, &made.counts) == nullptr);
	CHECK_EQ(made.counts.tables, 0u);
}
