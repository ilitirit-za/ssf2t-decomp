/**
 *    Name:        table_files.h
 *    Description: the program's tables as text files (tools/extract_tables.py writes them into assets/tables), read
 *                 back over the program the game runs, so that a table changed there changes the game
 *    Version:     0.1.0
 *    Created:     25-11-2026
 *    Modified:    25-11-2026
 *
 *    license:BSD-3-Clause
 *    A file holds C arrays, each after a comment that gives its place in the program and which of the program's
 *    two views the code reads it from:
 *
 *      / * 0x07FE82, 32 bytes, read PC-relative (the deciphered program) * /
 *      const uint8_t ryu_hadouken_motion_windows[32] =
 *      {
 *          10, 8, 8, 11, ...
 *      };
 *
 *    The address is the comment's first 0x number; "PC-relative" in it means the deciphered view (fetch.bin), else
 *    the data view (program.bin). The element is uint8_t, uint16_t or uint32_t, written big-endian, as the program
 *    has it; a value is decimal, 0x hexadecimal or negative, and must fit the element. The array must hold as many
 *    values as its declared length. Other comments anywhere are allowed. A table the same as the program's changes
 *    nothing; the files of the game's data are not changed (the tables are written over the loaded program).
 */
#ifndef GAME_TABLE_FILES_H
#define GAME_TABLE_FILES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* What the tables read made of the program: how many there were and how many bytes they changed */
typedef struct
{
	uint32_t tables;
	uint32_t changed;
} game_table_counts;

/* The arrays of TEXT (named WHERE in what goes wrong) written into DATA or DECIPHERED (SIZE bytes each): NULL, or
   what is wrong, with WHERE's line. Nothing is written past an error's table */
const char *game_table_text_apply(const char *text, const char *where, uint8_t *data, uint8_t *deciphered,
	uint32_t size, game_table_counts *counts);

/* Every .h file under FOLDER (and its folders, in the order of their paths) applied as game_table_text_apply:
   NULL (also when there is no FOLDER), or what is wrong */
const char *game_table_folder_apply(const char *folder, uint8_t *data, uint8_t *deciphered, uint32_t size,
	game_table_counts *counts);

#ifdef __cplusplus
}
#endif

#endif
