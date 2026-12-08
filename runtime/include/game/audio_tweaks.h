/**
 *    Name:        audio_tweaks.h
 *    Description: a port's changes to the QSound chip's mixing: the voices heard, how wide they are placed, the
 *                 filter, the echo and the levels
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    The chip (runtime/src/qsound_hle.h) works each of its samples out of 19 voices: their own volumes, a pair of
 *    volume tables its ROM holds (the placing), a 95-tap FIR over the 'wet' bus, an echo with feedback, and a short
 *    delay line and attenuation on each of the two outputs. Everything here scales one of those steps as the sample
 *    is made: nothing is written back into the chip's registers, so the sound program and the 68000 see what they
 *    always did, the chip's answers and its timing do not change, and the work RAM is the same byte for byte (the
 *    game's state cannot hear this). The chip's own picture of itself does differ (its echo and filter lines hold
 *    other sound), so the checkers run with it off and the window turns it off in netplay.
 *    'on' 0 (the default): the chip's own sound, every other value below unread.
 *    The percentages are of the chip's own: 100 is the board's.
 */
#ifndef GAME_AUDIO_TWEAKS_H
#define GAME_AUDIO_TWEAKS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GAME_AUDIO_VOICES 19    /* the chip's: 16 of samples, then its 3 of ADPCM */

typedef struct game_audio_tweaks
{
	int on;                  /* 0: the chip's own sound */
	uint32_t voices_off;     /* a bit a voice (0-18): silenced, and sends nothing to the echo */
	int solo;                /* -1 none, else the only voice heard */
	int pan_width;           /* 0 every voice centred (mono), 100 the board's placing, 200 twice as wide */
	int filter_off;          /* the wet bus taken unfiltered (no 95-tap FIR: a flat stereo) */
	int echo_feedback;       /* how much of the echo returns to it */
	int echo_length;         /* how long its delay line is */
	int wet;                 /* the filtered bus */
	int dry;                 /* the unfiltered bus */
	int volume;              /* both outputs, after their delay lines */
} game_audio_tweaks;

extern game_audio_tweaks game_audio;

/* (a port's custom music, apart from the DSP panel's and on whatever it says) asked by the chip every
   GAME_MUSIC_VOICES_EVERY samples: a bit a voice (0-15), the voices to silence as game_audio's are (the game's music's,
   read from the sound program's state). NULL, as in the checkers: none */
#define GAME_MUSIC_VOICES_EVERY 32
typedef uint32_t (*game_music_voices_fn)(void);
extern game_music_voices_fn game_music_voices_hook;
extern uint32_t game_music_voices_off;    /* (the chip's: the hook's last answer) */

/* The settings that leave the chip's sound as it is */
static inline void game_audio_tweaks_none(game_audio_tweaks *into)
{
	into->on = 0;
	into->voices_off = 0;
	into->solo = -1;
	into->pan_width = 100;
	into->filter_off = 0;
	into->echo_feedback = 100;
	into->echo_length = 100;
	into->wet = 100;
	into->dry = 100;
	into->volume = 100;
}

/* Whether the voice (0-18) is silenced: the solo, else its own mute. ('which', not 'voice': the sound
   program's own headers make that one a macro of its RAM) */
static inline int game_audio_voice_off(int which)
{
	if (game_audio.solo >= 0)
		return which != game_audio.solo;
	return (game_audio.voices_off >> which & 1u) != 0u;
}

/* Whether the chip leaves the voice out of its mixing: the DSP panel's (when on) or the custom music's */
static inline int game_audio_voice_silenced(int which)
{
	return (game_audio.on && game_audio_voice_off(which)) || (game_music_voices_off >> which & 1u) != 0u;
}

/* A value by a percentage of itself, held inside a long's range */
static inline int32_t game_audio_scale(int32_t value, int percent)
{
	int64_t scaled;

	if (percent == 100)
		return value;
	scaled = (int64_t)value * percent / 100;
	if (scaled > 0x7FFFFFFF)
		return 0x7FFFFFFF;
	if (scaled < -0x7FFFFFFF)
		return -0x7FFFFFFF;
	return (int32_t)scaled;
}

/* A voice's place, its distance from the centre of the chip's tables scaled (the tables hold 0x10 either side) */
static inline uint16_t game_audio_pan(uint16_t pan, uint16_t centre)
{
	int place;

	if (game_audio.pan_width == 100 || pan < centre - 0x10u || pan > centre + 0x10u)
		return pan;    /* (what the chip's tables do not cover is left alone) */
	place = ((int)pan - (int)centre) * game_audio.pan_width / 100;
	if (place < -0x10)
		place = -0x10;
	if (place > 0x10)
		place = 0x10;
	return (uint16_t)((int)centre + place);
}

/* The echo's feedback and the length of its delay line, as the chip would use them */
static inline int16_t game_audio_echo_feedback(int16_t feedback)
{
	return (int16_t)game_audio_scale(feedback, game_audio.echo_feedback);
}

static inline int16_t game_audio_echo_length(int16_t length)
{
	int32_t scaled;

	if (length <= 0)
		return length;    /* (no echo of the chip's own: none here either) */
	scaled = game_audio_scale(length, game_audio.echo_length);

	if (scaled > 1024)
		scaled = 1024;
	if (scaled < 1)
		scaled = 1;
	return (int16_t)scaled;
}

#ifdef __cplusplus
}
#endif

#endif
