/**
 *    Name:        neural.h
 *    Description: the neural Ryu: a network taught by playing itself in the training environment
 *                 (runtime/src/env.cpp, and the learner in ~/src/shadow-ml), played here against a person
 *    Version:     0.1.0
 *    Created:     17-12-2026
 *    Modified:    17-12-2026
 *
 *    license:BSD-3-Clause
 *    What it is given and how it acts are the environment's, to the frame, or it would not be the thing that was
 *    taught: every frame the same 39 numbers of each side (env.cpp's features_of), the last 8 frames of them with
 *    the newest 4 held back (it reads a move coming rather than answering it on the frame it lands), a decision
 *    every 4 frames, and the decision one of the environment's 40 actions (a few frames of controls, the stick
 *    turned toward the opponent), a new one taken up only once the last is done. The network is two layers of 256
 *    and a choice of the 40, its weights in a file of their own (neural/ryu_vs_ryu.nrl beside settings.ini, written
 *    by the learner's export.py), whose actions must be these, in this order, or it is not loaded. It has only ever
 *    played Ryu against Ryu.
 *    A network may instead play raw controls, as env.cpp's --raw taught it: a stick and a button every 2 frames
 *    from 63, nothing worked out for it, shown its own controls at once, a twitch of a few fields 'twitch' frames
 *    late and the whole picture 'decide' frames late (env.cpp's raw_view_of, copied).
 *    The file (little endian): "SSF2TNRL", u32 version (1, or 2), u32 fields, width, actions, history, features,
 *    delay, and in version 2 u32 raw (1 raw controls, 2 with the specials beside them), twitch, decide; then each action's name (u8 length, its
 *    letters), then f32 weights: the first layer (width rows of fields), its bias, the second (width of width), its
 *    bias, the choice (actions of width), its bias.
 */
#ifndef SSF2T_SDL2_NEURAL_H
#define SSF2T_SDL2_NEURAL_H

#include <stdbool.h>
#include <stdint.h>

/* Where the network chosen is kept ("" where the folder cannot be had): neural/NAME.nrl beside settings.ini,
   ryu_vs_ryu unless neural_choose says otherwise */
const char *neural_path(void);
/* The networks there are (the .nrl files in that folder, by their names without it, ryu_vs_ryu first), at most
   'most' of them: how many */
int neural_networks(char names[][64], int most);
/* Which of them neural_path names from now on */
void neural_choose(const char *name);
/* Its name */
const char *neural_chosen(void);
/* The network read from 'path' (NULL: neural_path()): false, and why, where it cannot be */
bool neural_load(const char *path, char *problem, int size);
/* Whether a network is loaded */
bool neural_loaded(void);

/* Its choices' randomness begun again from 'seed', and no round under way: the same seed, the same game and the same
   player 1 make the same choices again (a browser's series checked by playing it again, tools/replay_check.cpp) */
void neural_seed(uint32_t seed);
/* A frame, before it runs: 'player' (0 or 1) played by the network while a round is fought, its controls written
   for the frame; between rounds nothing is done and the next round begins afresh */
void neural_frame(int player);
/* The same, the controls given back rather than written (a battle run as an online match is, main.cpp's
   run_neural_battle, hands each frame's controls to the runner): the network's while a round is fought, the walk
   to Ryu and the choice of him on the select screen, nothing otherwise */
uint16_t neural_controls(int player);
/* The network's choice for a view of HISTORY frames of FEATURES (already held back): its 'actions' scores into
   'out' (for checking that it is the learner's network); how many */
int neural_scores(const float *seen, float *out);
/* What 'player' sees of the frame now, its newest frames held back as the network is given them, into 'out'
   (its fields' worth): for checking */
int neural_view(int player, float *out);
/* A side's facts for the set record (set_record.h), the frame now: for a tool that keeps one of its own */
struct set_facts;
void neural_facts(int player, struct set_facts *out);
/* Whether the frame neural_frame (or neural_controls) was last given made a decision (a raw network working a
   special makes none): for checking */
bool neural_decided(void);
/* A frame of a battle against the network kept, after neural_frame has run for it: both players' controls for the
   frame ('pad1' the person's, 'pad2' the network's) and what each side is shown of the game before it, each frame
   of each round, so that the person's play can be learnt from as the network sees it. Into a file a session under
   neural/recordings/ beside settings.ini ("SSF2TNRC": u32 version 1, u32 features, history, delay, decision frames,
   i64 Unix seconds; then a frame: u32 its frame of the round, u16 the round of the session, u8 flags (1 player 1
   faces right, 2 player 2 does), u8 nothing, u16 player 1's controls, u16 player 2's (PAD_*, as pressed, not
   turned), f32 player 1's features, f32 player 2's). */
void neural_record_frame(uint16_t pad1, uint16_t pad2);
/* The session's recording finished (the battle is over): the next begins a new file */
void neural_record_close(void);

#endif
