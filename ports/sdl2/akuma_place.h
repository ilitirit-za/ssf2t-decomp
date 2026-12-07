/**
 *    Name:        akuma_place.h
 *    Description: Akuma's place on the character select screen: a cell of the grid's own, right of M. Bison's, with
 *                 his portrait as the game draws it (its silhouette) shrunk to the size of the others
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    The grid is two rows of 8 (select_cursor_from_character_data), M. Bison's the bottom row's last; the place is the
 *    column past it, at (320, 192) of the game's 384 x 224: 32 x 32, the grid's 1-pixel border round a 30 x 30
 *    picture. The picture is Akuma's large portrait as the game draws it on the right (select_portrait_draw_data_4:
 *    its tile map entries, 16 x 16 tiles of the second layer; object_helpers_palette_bank_pick_data: its palettes,
 *    the silhouette's), its top square shrunk by averaging, each pixel then the nearest of the portrait's own
 *    colours. The arcade has no other picture of him: the select screen and the versus screen both show this one.
 *    Nor has it a name for him: under a portrait in Akuma's colours the game puts a strip of blank tiles where the
 *    others' names go. His is made of the game's own letters, the small capitals of the other names (a and k cut
 *    from Blanka's strip, u from Ryu's, m from Cammy's: each between the cheapest cuts through the letters'
 *    outlines, its largest piece alone), set as close as the font's own k and a in Blanka's, and drawn under the
 *    side's portrait centred where a six-tile name is, in the names' palette (the objects' 13). The names start
 *    with a large capital; none of them starts with an A, so his is small capitals throughout.
 *    It is drawn into the game's frame as the frame's pixels are made (video.h's overlay: over the tile layers, under
 *    the objects, so a cursor is over it, and through the window's shaders like the rest), in the frame's brightness
 *    (a fade's), only while the grid is shown (the grid's border colour where the grid has its border tells) and
 *    not in a netplay match whose host does not allow Akuma. A side's cursor stands there (game/select_place.h) while
 *    akuma_choice.h's rule has the side on it, or once the side has chosen Akuma. Nothing here changes the game's
 *    state but through the cursor hook, which answers from the game's state and the rule's alone; nothing uses SDL.
 */
#ifndef SSF2T_SDL2_AKUMA_PLACE_H
#define SSF2T_SDL2_AKUMA_PLACE_H

/* The place on (the overlay and the cursor hook set: the window's, but for --plain) or off (the game's own screen) */
void akuma_place_enable(bool on);

#endif
