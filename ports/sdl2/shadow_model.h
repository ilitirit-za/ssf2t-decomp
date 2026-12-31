/**
 *    Name:        shadow_model.h
 *    Description: the Shadow's models (shadow.h): what a side was in (a situation), what it did from there (a
 *                 chunk), and a file of those for a character against an opponent, read, written, merged and
 *                 compared here. Nothing of the game or of SDL: the shadow_dump tool reads the files with this too
 *    Version:     0.1.0
 *    Created:     09-12-2026
 *    Modified:    09-12-2026
 *
 *    license:BSD-3-Clause
 *    A file (little endian): "SSF2TSHD", u32 version, u32 chunks, then each chunk: the situation (SHADOW_FIELDS
 *    i16), f32 worth, u32 count (version 3 on), u16 uses, u8 length, that many u16 controls, u8 action, u8 charge,
 *    u8 super (version 2 on). Version 1 and 2 situations have the first SHADOW_FIELDS_V2 fields, version 3's the
 *    first SHADOW_FIELDS_V3, version 4's the first SHADOW_FIELDS_V4, versions 5 and 6's the first SHADOW_FIELDS_V6,
 *    version 7's the first SHADOW_FIELDS_V7, version 8's the first SHADOW_FIELDS_V8, version 9's the first
 *    SHADOW_FIELDS_V9; the rest read as unknown. A chunk done again in a like situation is
 *    merged into the one kept (its count up, its numbers averaged), so a model holds what was done and how often,
 *    not every time.
 */
#ifndef SSF2T_SDL2_SHADOW_MODEL_H
#define SSF2T_SDL2_SHADOW_MODEL_H

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#define SHADOW_NONE_NEAR  1000    /* shot: no projectile */
#define SHADOW_UNKNOWN    (-1)    /* stun_left: not known (an older file's, or a stun not seen before) */
/* speed: not known. A side's own speed was sampled as nought in every file written before version 6, the
   history having moved on before the situation was taken, so those chunks say nothing about it rather than
   saying it stood still. Not SHADOW_UNKNOWN, which is a speed a side can really have. */
#define SHADOW_SPEED_UNKNOWN (-128)
#define SHADOW_FIELDS     33
#define SHADOW_FIELDS_V9  31
#define SHADOW_FIELDS_V8  28
#define SHADOW_FIELDS_V7  24
#define SHADOW_FIELDS_V6  18
#define SHADOW_FIELDS_V4  17
#define SHADOW_FIELDS_V3  15
#define SHADOW_FIELDS_V2  10

/* what a side is doing (doing, opponent_doing) */
enum
{
	SHADOW_DOING_STAND, SHADOW_DOING_CROUCH, SHADOW_DOING_GUARD, SHADOW_DOING_AIR, SHADOW_DOING_MOVE,
	SHADOW_DOING_ATTACK, SHADOW_DOING_GUARD_STUN, SHADOW_DOING_HIT_STUN, SHADOW_DOING_HELD, SHADOW_DOING_OTHER
};
/* the opponent's attack, by where its box is (attack) */
enum
{
	SHADOW_ATTACK_NONE, SHADOW_ATTACK_LOW, SHADOW_ATTACK_MID, SHADOW_ATTACK_AIR
};
/* the move a side is doing (move, opponent_move): a normal by where it was done and its button, a special by the
   game's id for it (moves.h) and its button. The button is a PAD_* order index, LP MP HP LK MK HK, or
   SHADOW_BUTTON_UNKNOWN where no press was seen as it began */
enum { SHADOW_STANCE_STAND, SHADOW_STANCE_CROUCH, SHADOW_STANCE_AIR };
#define SHADOW_MOVE_NONE          0
#define SHADOW_BUTTON_UNKNOWN     6
#define SHADOW_MOVE_NORMAL(stance, button) (1 + (stance) * 7 + (button))
#define SHADOW_MOVE_SPECIALS      32
#define SHADOW_MOVE_SPECIAL(id, button) (SHADOW_MOVE_SPECIALS + ((id) & 0x3F) * 8 + (button))
/* which move it is, its strength aside: a special's id, a normal as it is */
#define SHADOW_MOVE_KIND(move) ((move) >= SHADOW_MOVE_SPECIALS ? (move) & ~7 : (move))
/* where in it the side is (phase, opponent_phase): before its attack is out, while it is, and after */
enum { SHADOW_PHASE_NONE, SHADOW_PHASE_STARTUP, SHADOW_PHASE_ACTIVE, SHADOW_PHASE_RECOVERY };
/* what the side did just before (did): its last chunk's kind */
enum
{
	SHADOW_DID_UNKNOWN, SHADOW_DID_NOTHING, SHADOW_DID_WALK_IN, SHADOW_DID_WALK_OUT, SHADOW_DID_CROUCH, SHADOW_DID_JUMP,
	SHADOW_DID_ATTACK, SHADOW_DID_SPECIAL
};

struct shadow_situation
{
	int16_t gap;                /* to the opponent, forward positive */
	int16_t height, opponent_height;
	int16_t doing, opponent_doing;
	int16_t shot;               /* the opponent's projectile, forward positive; SHADOW_NONE_NEAR none */
	int16_t own_shot;           /* 1: its own projectile is out */
	int16_t room;               /* behind it, to the screen's edge */
	int16_t lead;               /* its life less the opponent's */
	int16_t meter;              /* 1: full */
	/* (version 3) */
	int16_t speed;              /* its own, pixels a frame, towards the opponent positive; SHADOW_SPEED_UNKNOWN
	                               in a file older than version 6, where it was never sampled */
	int16_t opponent_speed;     /* the opponent's, towards it positive */
	int16_t attack;             /* the opponent's attack: SHADOW_ATTACK_* */
	int16_t stun_left;          /* frames of its stun left, SHADOW_UNKNOWN out of one or not known */
	int16_t did;                /* what it did just before: SHADOW_DID_* */
	/* (version 4) */
	int16_t did2, did3;         /* and before that, and before that */
	/* (version 5) */
	int16_t opponent_stun_left; /* frames of the opponent's stun left, SHADOW_UNKNOWN out of one or not known */
	/* (version 7, and the moves version 8: each SHADOW_UNKNOWN in an older file, or where what it was learnt from
	   did not say) */
	int16_t down, opponent_down;     /* 1: knocked down, from the moment it is sent off the floor until it is up */
	int16_t dizzy, opponent_dizzy;   /* 1: dizzy, from the hit that did it until it is up or hit again */
	int16_t wall;                    /* its back to the stage's wall, its corner (room is to the screen's edge) */
	int16_t opponent_wall;           /* the opponent's back to its wall */
	int16_t move, opponent_move;     /* the move each is doing: SHADOW_MOVE_* */
	int16_t phase, opponent_phase;   /* and where in it: SHADOW_PHASE_* */
	/* (version 9: SHADOW_SPEED_UNKNOWN, and SHADOW_NONE_NEAR, in an older file) */
	int16_t own_shot_at;             /* its own projectile, forward positive; SHADOW_NONE_NEAR none */
	int16_t shot_speed;              /* the opponent's projectile, pixels in SHADOW_SHOT_FRAMES towards it positive;
	                                    0 none (or just thrown) */
	int16_t own_shot_speed;          /* its own, away from it positive */
	/* (version 10: SHADOW_UNKNOWN in an older file) */
	int16_t meter_level;             /* its super meter, 0 to SHADOW_METER_FULL (meter: whether it is full) */
	int16_t opponent_meter_level;    /* the opponent's, as it is (not seen late, as the rest of the opponent is) */
};
#define SHADOW_METER_FULL 48         /* a super meter full: a super can be done */
#define SHADOW_SHOT_FRAMES 4         /* a projectile's speed over this many frames, as positions are whole pixels */
#define SHADOW_WALL_FAR 300   /* a wall further than this behind a side: as good as no wall, told no more finely */
#define SHADOW_CLOSE 60        /* within this many pixels: throw range and the like, told finely */

struct shadow_chunk
{
	shadow_situation at;
	float worth;                   /* how it went, -1 to 1 */
	uint32_t count;                /* times a person did it (from this situation) */
	uint16_t uses;                 /* times the Shadow did it */
	std::vector<uint16_t> pads;    /* the controls frame by frame, forward = right */
	uint8_t action;                /* a special's: its id (moves.h) + 1; 0 a chunk of play */
	uint8_t charge;                /* its first frames that only charge (a charge move's) */
	uint8_t super;                 /* 1: a super (a full meter wanted) */
};

struct shadow_model
{
	std::vector<shadow_chunk> chunks;
	bool loaded = false, changed = false;
	bool whole = true;             /* read to its end (a file cut short is not written over) */
	std::unordered_map<uint64_t, std::vector<int>> by_pads;    /* the chunks with each controls' hash */
};

/* A chunk with nothing set */
shadow_chunk shadow_chunk_none(void);
/* The distance between two situations: 0 the same, about 4 for a different doing */
float shadow_distance(const shadow_situation &a, const shadow_situation &b);
/* The same, given up (a number past 'limit' handed back) as soon as it is past 'limit': a chunk that cannot be
   among the nearest is not measured to the end */
float shadow_distance_under(const shadow_situation &a, const shadow_situation &b, float limit);
/* Whether two chunks are the one thing done in like situations: merged if so */
bool shadow_alike(const shadow_chunk &a, const shadow_chunk &b);
/* The chunk into the model: merged into one alike (its count added, its numbers averaged), or added; its index */
int shadow_model_add(shadow_model &model, shadow_chunk &&made);
/* Every chunk merged with those alike (an older file's, kept one by one) */
void shadow_model_compact(shadow_model &model);
/* The oldest chunks dropped past 'most' */
void shadow_model_trim(shadow_model &model, size_t most);
/* The file read: false (and why) if it is none or cut short (what was read is kept, model.whole false) */
bool shadow_model_read(const std::filesystem::path &path, shadow_model &model, std::string &problem);
/* The model written (through a temporary file beside it): false (and why) if it cannot be */
bool shadow_model_write(const std::filesystem::path &path, const shadow_model &model, std::string &problem);
/* What was done in the chunk, by its controls: SHADOW_DID_* */
int shadow_did(const shadow_chunk &chunk);

#endif
