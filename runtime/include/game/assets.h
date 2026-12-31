/**
 *    Name:        assets.h
 *    Description: the game's data as files extracted once from the player's ROM set, which the game then runs from
 *                 instead of the set: what the C reads of the programs (their instructions left out), the graphics,
 *                 the samples and the QSound chip's tables
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    ssf2t_extract ROMSET FOLDER reads the set (game_rom_set_load: checked, the program deciphered with the key) and
 *    writes FOLDER: program.bin (the 68000 program as data), fetch.bin (as it fetches it, deciphered: the
 *    PC-relative tables), sound.bin (the Z80's program and banks), graphics.bin, samples.bin, qsound.bin, and
 *    assets.txt, their sizes and CRC-32s. game_assets_load fills game/data.h's regions from FOLDER as
 *    game_rom_set_load does from the set, the key aside, which nothing needs once the program is deciphered.
 *    The programs go whole, their instructions too, though the C replaces those: the game reads some of them as data
 *    (super_text_offset indexes its table at 0x010BFC from before its start, into the code ahead of it), and which
 *    an index can reach no analysis bounds. No byte of the game is in this repository: the files come from the
 *    player's own set.
 *    FOLDER/tables, if there is one, holds the program's tables as text (tools/extract_tables.py writes them):
 *    game_assets_load writes them over the program it loaded, so that a table changed there changes the game.
 */
#ifndef GAME_ASSETS_H
#define GAME_ASSETS_H

#include <stddef.h>
#include <stdint.h>

#include "game/table_files.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The regions as game_rom_set_load left them into FOLDER (made if missing): NULL, or what went wrong */
const char *game_assets_write(const char *folder);

/* The regions from FOLDER's files, checked against assets.txt, then the tables of FOLDER/tables written over the
   program if there are any (game/table_files.h): NULL, or what is wrong (beginning "the tables: " when it is a
   table file) */
const char *game_assets_load(const char *folder);

/* The folder the data was last loaded from ("" before one load) */
const char *game_assets_folder(void);

/* The tables the last game_assets_load read from FOLDER/tables, and the bytes of the program they changed */
game_table_counts game_assets_tables(void);

/* 0 when the program is the ROM set's; else a number of what the tables made of it, which differs (all but
   surely) between two programs that differ, for netplay to tell a peer's changed game from its own */
uint32_t game_assets_variant(void);

#ifdef __cplusplus
}
#endif

#endif
