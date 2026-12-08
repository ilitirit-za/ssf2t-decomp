/**
 *    Name:        soundtrack.h
 *    Description: custom music: the stages' music from the player's own files (music/ and music.ini), the arcade's,
 *                 or none of the game's music
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    music.ini, beside settings.ini, is "name=value" lines ('#' at a line's start or after a space starts a comment):
 *      mode      custom, original (the default) or mute: custom plays each stage's choice below; original the arcade's
 *                music everywhere; mute none of the game's music on any screen (its effects and voices kept), the
 *                stages' choices aside
 *      on_error  original (the default) or mute: a stage whose file cannot be played has the arcade's music, or none
 *      volume    the custom music's loudness, 0-200 percent (100 the default)
 *      a stage   (ryu, honda, blanka, guile, ken, chunli, zangief, dhalsim, bison, sagat, balrog, vega, cammy, thawk,
 *                feilong, deejay, and akuma for M. Bison's stage with Akuma) original (also a stage not given),
 *                random (any file in music/), "random: a.ogg, b.ogg" (one of those), or the name of a file in music/
 *    A random choice is made as the stage's music starts and kept while it plays (through a match's rounds). Nothing
 *    here changes the game: its music is followed by the requests the sound program takes and silenced by its voices,
 *    and the file's sound is mixed into the frame's before it is queued.
 */
#ifndef SSF2T_SDL2_SOUNDTRACK_H
#define SSF2T_SDL2_SOUNDTRACK_H

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#define SOUNDTRACK_STAGES 17    /* the 16 stages, then Akuma's (M. Bison's stage with Akuma) */

typedef enum { SOUNDTRACK_ORIGINAL, SOUNDTRACK_CUSTOM, SOUNDTRACK_MUTE } soundtrack_mode;
typedef enum { SOUNDTRACK_STAGE_ORIGINAL, SOUNDTRACK_STAGE_FILE, SOUNDTRACK_STAGE_RANDOM } soundtrack_stage_kind;

typedef struct
{
	soundtrack_stage_kind kind;
	std::vector<std::string> files;    /* the file (FILE), or the ones to choose from (RANDOM; none: any) */
} soundtrack_stage;

typedef struct
{
	soundtrack_mode mode;
	bool error_mutes;    /* on_error: mute, not original */
	int volume;          /* percent */
	soundtrack_stage stages[SOUNDTRACK_STAGES];
} soundtrack_config;

extern soundtrack_config soundtrack;

/* The stages' names as music.ini has them, and as a person reads them */
extern const char *const soundtrack_stage_keys[SOUNDTRACK_STAGES];
extern const char *const soundtrack_stage_names[SOUNDTRACK_STAGES];

/* Where music.ini and music/ are ('folder': the game's own folder, with its separator), the output's rate, and
   music.ini read (a missing or unreadable one: the defaults, the arcade's music) */
void soundtrack_start(const char *folder, int rate);
/* The music folder's files again (the options page's) */
void soundtrack_rescan(void);
const std::vector<std::string> &soundtrack_files(void);
/* music.ini written from soundtrack: false (and why in 'error') when it cannot be */
bool soundtrack_save(std::string &error);
/* Why a file cannot be played ("" if it can, or it was not tried), as the last attempt found */
std::string soundtrack_file_error(const std::string &name);
/* The same, the file tried now if it was not yet (the options page's, for the file chosen) */
std::string soundtrack_check_file(const std::string &name);
/* The settings changed (the options page): the file playing is chosen again, from the next frame */
void soundtrack_changed(void);

/* Off for the checkers (--plain): the arcade's music whatever music.ini says */
void soundtrack_enable(bool on);

/* A frame's sound, before it is queued (count: its samples, left and right in turn): the game's music followed, and
   the custom music mixed in. Called for each frame heard */
void soundtrack_frame(int16_t *samples, size_t count);

#endif
