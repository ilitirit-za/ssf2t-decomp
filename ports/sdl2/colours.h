/**
 *    Name:        colours.h
 *    Description: the players' colour sets: the game's own colours of a character's colour (the button it was chosen
 *                 with) changed as the player likes, and custom colours of the player's own, any of which the player
 *                 chooses for a character on the select screen; drawn in place of the game's, kept in the assets'
 *                 palettes folder and sent to the other players in netplay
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
 *    The colours a side is drawn in: a human player's custom colour where the player has chosen one for the
 *    character (palette_choice.h), whatever button chose it; else the set of the colour index the button chose; the
 *    computer's sides never take a custom colour.
 *    A custom colour is a set of its own, named, made from one of the character's colours (its base: the colours it
 *    leaves as they are, --- in its file, are the base's).
 *    The files, in the assets' folder (the colour editor writes them):
 *        palettes/<name>.txt            the buttons' sets:  colour 3 / palette 0: --- 000 FDB ... (sixteen: red,
 *                                       green and blue as hex digits, or --- for the game's own)
 *        palettes/<name>/<custom>.txt   a custom colour:    base 3 / palette 0: ...
 *        palettes/chosen.txt            each player's custom colour for each character: player 1 ryu Snow
 *    In netplay each side's colours are those of the player who plays it (its sets, its custom colours and its
 *    choices, sent with the match: the session's or the room's attachment, colours_encode); this window's own are
 *    player 1's choices.
 *    Where a function takes a 'slot', it is a colour index (0-11) or COLOURS_INDICES and on a custom colour's index.
 */
#ifndef SSF2T_SDL2_COLOURS_H
#define SSF2T_SDL2_COLOURS_H

#include <stdbool.h>
#include <stdint.h>

#include <vector>

struct palette_choice_state;

#define COLOURS_CHARACTERS 17    /* the sixteen, then Akuma */
#define COLOURS_INDICES    12
#define COLOURS_PALETTES   5
#define COLOURS_ENTRIES    16
#define COLOURS_KEEP       0xFFFF    /* (a set's entry: the game's own colour) */
#define COLOURS_NAME_MOST  24        /* a custom colour's name, its characters at most */

/* The sets of FOLDER/palettes (the assets' folder), and the hook on: every side's from them until said otherwise */
void colours_load(const char *folder);

/* The character's files written from its sets and its custom colours (none: the file removed): false when one
   cannot be */
bool colours_save(int character);

/* The character's sets and custom colours as its files have them again (what was not saved let go) */
void colours_revert(int character);

const char *colours_character_name(int character);

/* What a side plays as now: its character (0-15, 16 Akuma) and colour index, false out of range */
bool colours_side_slot(int side, int *character, int *colour);

/* The colour index a slot's colours come from (a custom colour's base) */
int colours_slot_base(int character, int slot);
/* How many of the five palettes the game's record of the slot's colour has (0: no such colour) */
int colours_rows(int character, int slot);
/* The game's own colour (brightness, red, green, blue) of a record's entry, 0 when there is none */
uint16_t colours_game(int character, int slot, int palette, int entry);
/* A set's colour for the entry (red, green, blue, 0x000-0xFFF), or COLOURS_KEEP */
uint16_t colours_get(int character, int slot, int palette, int entry);
void colours_set(int character, int slot, int palette, int entry, uint16_t rgb);

/* The character's custom colours, in the order of their names */
int colours_custom_count(int character);
const char *colours_custom_name(int character, int index);
/* A new custom colour of the slot's colours as they are shown (the set's, else the game's), named "Custom N": its
   index */
int colours_custom_add(int character, int from_slot);
/* A custom colour's new name (letters, digits, spaces, - and _; not another's): its index, -1 when it cannot be */
int colours_custom_rename(int character, int index, const char *name);
void colours_custom_remove(int character, int index);

/* A player's (0, 1) choice for the character: the custom colour's index, -1 none */
int colours_chosen(int player, int character);
/* The player's choice moved by 'steps' (through none and the custom colours, round), and palettes/chosen.txt
   written */
void colours_choose_steps(int player, int character, int steps);

/* The select screen's steps of the players' choices (palette_choice.h): NULL none */
void colours_choice_state(const palette_choice_state *state);
const palette_choice_state *colours_choice_current(void);
/* The custom colour a side is drawn in now (its name), NULL none */
const char *colours_side_custom(int side);
/* The custom colour a side is drawn in now, its colours whole (red, green, blue: the base's where it keeps them),
   false none */
bool colours_side_custom_rgb(int side, uint16_t rgb[COLOURS_PALETTES * COLOURS_ENTRIES]);
/* How many custom colours the side's player has for the character */
int colours_side_custom_count(int side, int character);

/* Netplay: this player's sets as bytes; a side's colours from a peer's bytes (NULL or bad: the game's own), or
   from this window's own, as player 'player''s (colours_side_local) */
std::vector<uint8_t> colours_encode(void);
void colours_side_from(int side, const std::vector<uint8_t> *bytes);
void colours_side_local(int side, int player);

#endif
