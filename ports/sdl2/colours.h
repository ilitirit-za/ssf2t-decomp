/**
 *    Name:        colours.h
 *    Description: the players' colour sets: the game's own colours of a character's colour (the button it was chosen
 *                 with) changed as the player likes, drawn in place of the game's, kept in the assets' palettes
 *                 folder and sent to the other players in netplay
 *    Version:     0.1.0
 *    Created:     25-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    The game gives each character a record of colours for each colour index (the player record's colour, 0-5 the
 *    buttons, 6 Start, 7 the held button, 8-9 the old version's, 10-11 the computer's): five palettes of sixteen,
 *    which it copies into the object palettes 1-5 (player 1) and 0x10-0x14 (player 2) as a fight loads, from the
 *    table src/system/camera.cpp's colour_record reads. A set changes some of those colours. It is applied as the
 *    picture's colours are made (game/video.h's hook), never in the game: for each side, each of its five palettes
 *    that still holds the record's colours (12 of the 16 or more, by red, green and blue: a fade changes only the
 *    brightness, which is kept; a flash or an effect's colours do not match, and pass) has the set's colours in place
 *    of the record's where they still match. So the game, its states, the checkers and netplay's checksums are as
 *    without it.
 *    A file for each character, palettes/<name>.txt in the assets' folder (the colour editor writes them):
 *        colour 3
 *        palette 0: --- 000 FDB ... (sixteen: red, green and blue as hex digits, or --- for the game's own)
 *    In netplay each side's colours are those of the player who plays it (its sets, sent with the match: the
 *    session's or the room's attachment, colours_encode); the local player's are this one's.
 */
#ifndef SSF2T_SDL2_COLOURS_H
#define SSF2T_SDL2_COLOURS_H

#include <stdbool.h>
#include <stdint.h>

#include <vector>

#define COLOURS_CHARACTERS 17    /* the sixteen, then Akuma */
#define COLOURS_INDICES    12
#define COLOURS_PALETTES   5
#define COLOURS_ENTRIES    16
#define COLOURS_KEEP       0xFFFF    /* (a set's entry: the game's own colour) */

/* The sets of FOLDER/palettes (the assets' folder), and the hook on: every side's from them until said otherwise */
void colours_load(const char *folder);

/* The character's file written from its sets (none: the file removed): false when it cannot be */
bool colours_save(int character);

const char *colours_character_name(int character);

/* What a side plays as now: its character (0-15, 16 Akuma) and colour index, false out of range */
bool colours_side_slot(int side, int *character, int *colour);

/* How many of the five palettes the game's record of the character's colour has (0: no such colour) */
int colours_rows(int character, int colour);
/* The game's own colour (brightness, red, green, blue) of a record's entry, 0 when there is none */
uint16_t colours_game(int character, int colour, int palette, int entry);
/* A set's colour for the entry (red, green, blue, 0x000-0xFFF), or COLOURS_KEEP */
uint16_t colours_get(int character, int colour, int palette, int entry);
void colours_set(int character, int colour, int palette, int entry, uint16_t rgb);

/* The character's sets as its file has them again (what was changed and not saved let go) */
void colours_revert(int character);

/* Netplay: this player's sets as bytes; a side's colours from a peer's bytes (NULL or bad: the game's own), or
   from this player's own sets (colours_side_local) */
std::vector<uint8_t> colours_encode(void);
void colours_side_from(int side, const std::vector<uint8_t> *bytes);
void colours_side_local(int side);

#endif
