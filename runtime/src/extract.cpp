/**
 *    Name:        extract.cpp
 *    Description: ssf2t_extract: the game's data from the player's ROM set into the files the game runs from
 *                 (game/assets.h)
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    Usage: ssf2t_extract ROMSET FOLDER    (ROMSET: MAME's ssf2t, a .zip or a folder, with dl-1425.bin as
 *                                           game_rom_set_load looks for it)
 */
#include "game/assets.h"
#include "game/data.h"

#include <cstdio>

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		std::fprintf(stderr, "Usage: ssf2t_extract ROMSET FOLDER\n");
		return 1;
	}
	if (const char *problem = game_rom_set_load(argv[1]))
	{
		std::fprintf(stderr, "The ROM set in %s cannot be read: %s\n", argv[1], problem);
		return 1;
	}
	if (const char *problem = game_assets_write(argv[2]))
	{
		std::fprintf(stderr, "%s\n", problem);
		return 1;
	}
	std::printf("The game's data is in %s: the ROM set is no longer needed.\n", argv[2]);
	return 0;
}
