/**
 *    Name:        shadow.h
 *    Description: the Shadow: an opponent that plays as the players it has watched, after Killer Instinct's
 *                 Shadow AI (case-based: the situation now looked up among the situations a player was in, and
 *                 what that player did next done again), one model for each character against each opponent, in
 *                 a profile (a person's, or one they were given)
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    09-12-2026
 *
 *    license:BSD-3-Clause
 *    Experimental. It learns from every side a person controls in Arcade Mode and VS Mode, and from the sides that
 *    are theirs in the replays they watch; in VS Mode it can take player 2's side, or both (the Shadow against
 *    itself, or one profile's against another's). What it learns is kept in a shadow folder beside settings.ini,
 *    a folder for each profile (settings' shadow_profile, "default" to begin with: a friend's can be copied in and
 *    played against), a file in it for each character against each opponent (ryu_vs_ken.dat, shadow_model.h). A
 *    person's play adds to the model; the Shadow's own play changes only how much what it did is thought of.
 */
#ifndef SSF2T_SDL2_SHADOW_H
#define SSF2T_SDL2_SHADOW_H

#include <SDL.h>

#include <stdbool.h>
#include <stdint.h>

/* VS Mode's sides the Shadow plays: none, player 2, or both (the settings' shadow, or --shadow's) */
enum
{
	SHADOW_OFF, SHADOW_PLAYER2, SHADOW_BOTH, SHADOW_CHOICES
};

#define SHADOW_PROFILE_SIZE 32
#define SHADOW_PROFILES_MOST 32

/* The window's --shadow (a test's): the settings' choice passed over; -1 the settings' again */
void shadow_force(int choice);
/* The choice in force (the settings', or --shadow's) */
int shadow_choice(void);
/* (the modes, each frame of Arcade Mode or VS Mode, after the controls are read into the board's inputs) the sides
   a person controls watched, the Shadow's controls into its sides ('versus': VS Mode, where it may play) */
void shadow_frame(bool versus);
/* (a replay's playback, before each new frame runs) the sides of 'learn' (bit 0 player 1, bit 1 player 2) watched,
   given the frame's controls */
void shadow_replay_frame(int learn, uint16_t pad1, uint16_t pad2);
/* The window's --learn-side: a replay's side (1 or 2) learnt from whatever its names; 0 by the names */
void shadow_force_learn(int side);
int shadow_forced_learn(void);
/* The window's --profile: the profile learnt into and played by, the settings' passed over (NULL: the settings') */
void shadow_force_profile(const char *name);
/* The window's --learn-capture: a capture of a match played elsewhere (one line a step of the game's own memory,
   the two inputs included) learnt from, the sides of 'learn' (bit 0
   player 1, bit 1 player 2), each into a profile named after its player where the capture names them ("# players:
   A vs B"), else the settings' or --profile's; false (and why) if the file cannot be read */
bool shadow_learn_capture(const char *path, int learn, char *problem, int size);
/* The frame just run as one line of a capture of the second kind (the globals, the two inputs, then each player's
   fields, the dizzy byte last): a replay played back turned into a capture, to be learnt from or looked into as
   any capture is. Into 'out', at most 'size' bytes, without a newline */
void shadow_capture_line(char *out, int size);
/* The capture's own head, its two lines (the players' names, then what the fields are) */
void shadow_capture_head(char *out, int size, const char *player1, const char *player2);
/* The mode (or the replay) is over, or the window closes: what is being watched finished, and the models written */
void shadow_stop(void);
/* Whether the Shadow learns (true unless told): watches the sides it does not play, and writes its models. The
   training environment says false, so that what plays against its Shadow is not learnt into the model it plays
   from, and the profiles on disk are left as they were (its own chunks' worths still move, in memory) */
void shadow_learning(bool on);
/* Whether a side's play changes its model (true unless told): false, what that side does (a person's play, or a
   Shadow's own, whose worths would otherwise move) is not settled into any model, not even in memory. For a
   measurement between Shadows that must stay the same throughout */
void shadow_side_learning(int player, bool on);
/* The move the Shadow takes the player to be doing (shadow_model.h's SHADOW_MOVE_*) and where in it
   (SHADOW_PHASE_*): for checking that it names moves rightly */
int shadow_seen_move(int player, int *phase);
/* The Shadow's readout over the picture (its place in the window): what each Shadow chose, and why, when the
   settings ask for it */
void shadow_draw(SDL_Rect place);
/* The profiles there are (the folders under shadow/), at most 'most' names: how many */
int shadow_profiles(char names[][SHADOW_PROFILE_SIZE], int most);

#define SHADOW_MODELS_MOST 512

/* A model there is to play against: whose it is, which character it is of, which character it was learnt
   against, and how much of it there is. A character is the game's own number, with its version beside it. */
struct shadow_model_item
{
	char profile[SHADOW_PROFILE_SIZE];
	int character, old, akuma;              /* the side the model is of: the Shadow plays this */
	int against, against_old, against_akuma;    /* the side it was learnt against: the person plays this */
	int chunks;                             /* the situations in it (its file's own count) */
};

/* Every model of every profile, at most 'most' of them, the fullest first: how many. Cheap: a model's count is
   read from its file's head, not its chunks. */
int shadow_models(struct shadow_model_item *out, int most);
/* A model's name as its file is named ("ryu_old_vs_ken"), the text after the profile's folder */
const char *shadow_model_name(const struct shadow_model_item *model);
/* A Shadow Battle (the menu's): player 2's Shadow plays 'player2' from its profile, and player 1 is a person
   playing the side that model was learnt against ('player1' NULL) or another Shadow playing 'player1'. Both
   characters are chosen for them on the select screen. Both NULL: no battle, VS Mode as it was */
void shadow_force_battle(const struct shadow_model_item *player2, const struct shadow_model_item *player1);
/* The Shadow Battle screen's choice of the neural Ryu (neural.h) rather than a Shadow: the window takes it up and
   runs that battle as an online match of its own (main.cpp's run_neural_battle), ending this one with
   shadow_force_battle(NULL, NULL) */
void shadow_force_neural_battle(void);
/* Whether the battle in force is the neural Ryu's */
bool shadow_neural_battle(void);
/* The battle in force, NULL with none; 'player' 0 or 1 for the side ('player 1' is NULL where a person plays) */
const struct shadow_model_item *shadow_battle(int player);
#endif
