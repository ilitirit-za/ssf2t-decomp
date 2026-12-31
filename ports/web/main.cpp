/**
 *    Name:        main.cpp
 *    Description: the browser port's page-side game: the series of web_series, a 2D canvas and
 *                 SDL's audio device, on the arcade's 59.64 frames a second
 *    Version:     0.1.0
 *    license:BSD-3-Clause
 *
 *    No SDL window and no WebGL: the board's frame is drawn into a 384 x 224 ArrayBuffer (the game's own software
 *    renderer) and copied into a 2D canvas by the page. The title screen and the controls are the page's HTML.
 */
#include "web_series.h"

#include "board_io.h"
#include "cps2/machine.h"
#include "csound.h"
#include "sound_watch.h"
#include "game/audio_tweaks.h"
#include "game/data.h"
#include "game/video.h"

#include <SDL.h>
#include <emscripten.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
constexpr double kFramePeriodMs = 1000.0 * (double)CPS2_LINE_PIXELS * CPS2_LINES / CPS2_PIXEL_CLOCK;
constexpr int kBootFramesPerTurn = 128;
constexpr size_t kAudioFramesAhead = 6;
constexpr int kCatchUpFramesMost = 4;       /* the most due frames run at once */
constexpr double kBacklogMostMs = 250.0;    /* further behind than this (a hidden tab), the backlog is dropped */
constexpr double kRefreshLateMs = 12.0;     /* a frame this long due without a refresh is run by the timer */
constexpr int kAudioCushionMs = 50;         /* silence queued ahead of the sound when the queue has run dry */

WebSeries series;
SDL_AudioDeviceID audio;
SDL_AudioStream *to_output;
std::vector<int16_t> heard;
double next_frame_ms;
bool picture_ready;    /* a frame has been run that the canvas does not show yet */
std::string replay_problem;
bool music_on = true;
bool paused;    /* the page's pause menu is up: no frames run, the sound held */
uint32_t music_voices;    /* the voices the game's music was last seen on (sound_watch.h) */

/* (game_music_voices_hook) with the music off, the voices the game's music plays on silenced, as the window's
   soundtrack mutes them: a voice's effect track kept, its music track not. Only the chip's mixing hears it: the
   game and the sound program run as they would */
uint32_t silenced_music(void)
{
	for (int voice = 0; voice < 16; voice++)
	{
		if (sound_watch_track_active(voice))
			music_voices &= ~(1u << voice);
		else if (sound_watch_track_active(16 + voice))
			music_voices |= 1u << voice;
	}
	return music_on ? 0u : music_voices;
}

EM_JS(int, js_read_pad, (), {
	const api = globalThis.SSF2TWeb;
	return api && api.readPad ? api.readPad() & 0xFFFF : 0;
});

EM_JS(void, js_present, (const uint32_t *pixels, int width, int height), {
	const api = globalThis.SSF2TWeb;
	if (api && api.presentFrame)
		api.presentFrame(pixels, width, height);
});

/* The timer that runs the game when the browser's refresh callbacks stop coming: one at a time, the latest asked for */
EM_JS(void, js_run_after, (double ms), {
	clearTimeout(globalThis.SSF2TWebTimer);
	globalThis.SSF2TWebTimer = setTimeout(function () { Module["_web_timer"](); }, ms);
});

void ensure_audio(void)
{
	if (audio)
		return;
	if (SDL_Init(SDL_INIT_AUDIO) != 0)
	{
		fprintf(stderr, "audio: %s\n", SDL_GetError());
		return;
	}
	SDL_AudioSpec wanted;
	SDL_zero(wanted);
	wanted.freq = 48000;
	wanted.format = AUDIO_S16SYS;
	wanted.channels = 2;
	wanted.samples = 1024;
	audio = SDL_OpenAudioDevice(NULL, 0, &wanted, NULL, 0);
	if (!audio)
	{
		fprintf(stderr, "audio: %s\n", SDL_GetError());
		return;
	}
	SDL_PauseAudioDevice(audio, 0);
	if (to_output)
		SDL_FreeAudioStream(to_output);
	to_output = SDL_NewAudioStream(AUDIO_S16SYS, 2, (int)cs_mix_rate(), AUDIO_S16SYS, 2, 48000);
	heard.clear();
}

void reset_audio_queue(void)
{
	if (!audio)
		return;
	SDL_ClearQueuedAudio(audio);
	if (to_output)
		SDL_AudioStreamClear(to_output);
	heard.clear();
}

void queue_sound(void)
{
	if (!audio)
		return;
	size_t count = 0;
	const int16_t *samples = cs_frame_mix(&count);
	if (!to_output)
		to_output = SDL_NewAudioStream(AUDIO_S16SYS, 2, (int)cs_mix_rate(), AUDIO_S16SYS, 2, 48000);
	heard.clear();
	if (to_output && count && SDL_AudioStreamPut(to_output, samples, (int)(count * sizeof(int16_t))) == 0)
	{
		heard.resize((size_t)SDL_AudioStreamAvailable(to_output) / sizeof(int16_t) & ~(size_t)1);
		if (!heard.empty())
			SDL_AudioStreamGet(to_output, heard.data(), (int)(heard.size() * sizeof(int16_t)));
	}
	count = heard.size();
	if (!count)
		return;
	const Uint32 queued = SDL_GetQueuedAudioSize(audio);
	if (queued > kAudioFramesAhead * count * sizeof(int16_t))
		return;
	if (queued == 0)
	{
		/* (the start, or the queue run dry: without a cushion the next late frame would be heard as another gap) */
		static const std::vector<int16_t> silence((size_t)(48000 * kAudioCushionMs / 1000) * 2, 0);
		SDL_QueueAudio(audio, silence.data(), (Uint32)(silence.size() * sizeof(int16_t)));
	}
	SDL_QueueAudio(audio, heard.data(), (Uint32)(count * sizeof(int16_t)));
}

/* The game frames due by now, a few at most, and the timer set for the next should no refresh come for it */
void run_due_frames(void)
{
	const double now = emscripten_get_now();
	if (now - next_frame_ms > kBacklogMostMs)
		next_frame_ms = now;    /* (a hidden tab does not run a burst of frames afterwards) */
	for (int ran = 0; ran < kCatchUpFramesMost && now >= next_frame_ms; ran++)
	{
		series.step_fight((uint16_t)js_read_pad());
		queue_sound();
		picture_ready = true;
		next_frame_ms += kFramePeriodMs;
		if (series.phase == WebSeriesPhase::Finished)
		{
			std::string problem;
			if (!series.save_replay(problem))
				replay_problem = problem;
			return;
		}
	}
	const double wait = next_frame_ms + kRefreshLateMs - emscripten_get_now();
	js_run_after(wait > 0.0 ? wait : 0.0);
}

/* Every refresh of the browser: the frames due, and the latest picture shown. The game does not depend on it for its
   time: a browser can stop calling for some tens of milliseconds with the page itself idle (Firefox does, in bursts),
   and web_timer runs the frames due meanwhile. */
void web_loop(void)
{
	if (series.phase == WebSeriesPhase::Boot || series.phase == WebSeriesPhase::Select)
	{
		series.step_bootstrap(kBootFramesPerTurn);
		if (series.phase == WebSeriesPhase::Fight)
		{
			next_frame_ms = emscripten_get_now();
			js_run_after(kRefreshLateMs);
		}
		return;
	}
	if (series.phase == WebSeriesPhase::Fight && !paused)
		run_due_frames();
	if (picture_ready)
	{
		js_present(video_frame(), VIDEO_WIDTH, VIDEO_HEIGHT);
		picture_ready = false;
	}
}
}

extern "C"
{
EMSCRIPTEN_KEEPALIVE void web_timer(void)
{
	if (series.phase == WebSeriesPhase::Fight && !paused)
		run_due_frames();
}

/* The fight held (the page's pause menu) or let go again, from where it was: the frames due are counted from the
   moment it goes on, so that none are run at once for the time it was held */
EMSCRIPTEN_KEEPALIVE void web_set_paused(int on)
{
	if ((on != 0) == paused)
		return;
	paused = on != 0;
	if (audio)
		SDL_PauseAudioDevice(audio, paused ? 1 : 0);
	if (!paused && series.phase == WebSeriesPhase::Fight)
	{
		next_frame_ms = emscripten_get_now();
		js_run_after(kRefreshLateMs);
	}
}

/* Back to the main menu: the series being played, or just finished, left (one left unfinished saves no replay) */
EMSCRIPTEN_KEEPALIVE void web_quit(void)
{
	if (series.phase == WebSeriesPhase::Idle || series.phase == WebSeriesPhase::Error)
		return;
	web_set_paused(0);
	series.phase = WebSeriesPhase::Idle;
	reset_audio_queue();
	picture_ready = false;
}

EMSCRIPTEN_KEEPALIVE int web_phase(void)
{
	return (int)series.phase;
}

EMSCRIPTEN_KEEPALIVE int web_wins(int side)
{
	return side == 0 || side == 1 ? series.wins[side] : 0;
}

EMSCRIPTEN_KEEPALIVE int web_rounds(int side)
{
	return side == 0 || side == 1 ? series.rounds[side] : 0;
}

/* The series' length in the game's own time: its frames at the arcade's rate, in milliseconds */
EMSCRIPTEN_KEEPALIVE double web_series_ms(void)
{
	return (double)series.fight_frames * kFramePeriodMs;
}

EMSCRIPTEN_KEEPALIVE int web_winner(void)
{
	return series.winner;
}

EMSCRIPTEN_KEEPALIVE const char *web_error_text(void)
{
	return !series.error.empty() ? series.error.c_str() : replay_problem.c_str();
}

/* The browser's id for the replays from now on: a random one the page made once and keeps, so that one player's
   series can be put together (a Shadow of them) without knowing who they are; letters, digits and -, at most 40 */
EMSCRIPTEN_KEEPALIVE void web_set_player_id(const char *id)
{
	std::string kept;
	for (const char *at = id; at && *at && kept.size() < 40; at++)
		if ((*at >= 'a' && *at <= 'z') || (*at >= 'A' && *at <= 'Z') || (*at >= '0' && *at <= '9') || *at == '-')
			kept += *at;
	series.player_id = kept;
}

/* The game's background music heard or not (the effects and the voices always) */
EMSCRIPTEN_KEEPALIVE void web_set_music(int on)
{
	music_on = on != 0;
	game_music_voices_hook = silenced_music;
}

/* Player 1's name for the replays from now on: the page's, its letters, digits, - and _, at most 16 */
EMSCRIPTEN_KEEPALIVE void web_set_player_name(const char *name)
{
	std::string kept;
	for (const char *at = name; at && *at && kept.size() < 16; at++)
		if ((*at >= 'A' && *at <= 'Z') || (*at >= 'a' && *at <= 'z') || (*at >= '0' && *at <= '9') || *at == '-'
			|| *at == '_')
			kept += *at;
	series.player_name = kept.empty() ? "Player" : kept;
}

EMSCRIPTEN_KEEPALIVE void web_start(int first_to)
{
	if (first_to < 1)
		return;
	if (series.phase != WebSeriesPhase::Idle && series.phase != WebSeriesPhase::Finished)
		return;
	ensure_audio();
	reset_audio_queue();
	replay_problem.clear();
	next_frame_ms = 0.0;
	picture_ready = false;
	series.begin_series(first_to);
}

EMSCRIPTEN_KEEPALIVE int web_replay_size(void)
{
	return (int)series.replay_bytes.size();
}

EMSCRIPTEN_KEEPALIVE const uint8_t *web_replay_ptr(void)
{
	return series.replay_bytes.data();
}

EMSCRIPTEN_KEEPALIVE const char *web_replay_name(void)
{
	return series.replay_file_name();
}

/* The game's own letters for the page (as ports/sdl2/letters.cpp reads them): the 8x8 font of its text layer (tile
   0x20000 + the character), or with 'large' the name entry's 16x16 (object tile 0x8080 + the character), 16 cells a
   row from 20h to 7Fh; a byte a pixel, its pen (15 see-through) */
EMSCRIPTEN_KEEPALIVE const uint8_t *web_font(int large)
{
	static std::vector<uint8_t> sheets[2];
	const int size = large ? 16 : 8;
	std::vector<uint8_t> &sheet = sheets[large ? 1 : 0];
	sheet.assign((size_t)16 * size * 6 * size, 15);
	for (int index = 0; index < 0x60; index++)
	{
		const uint32_t tile = large ? 0x8080u + 0x20u + (uint32_t)index : 0x20000u + 0x20u + (uint32_t)index;
		for (int y = 0; y < size; y++)
			for (int x = 0; x < size; x++)
			{
				/* (an 8x8 of the text layer's, or a 16x16 object's: the planes 24, 16, 8 and 0 bits on) */
				const uint64_t at = (uint64_t)tile * (size == 8 ? 512u : 1024u) + (uint64_t)y * 64u
					+ (uint32_t)(x / 8) * 32u + (uint32_t)(x % 8);
				int pen = 0;
				for (int plane = 0; plane < 4; plane++)
				{
					const uint64_t bit = at + (uint32_t)(24 - 8 * plane);
					if (game_graphics[bit / 8] & (0x80 >> (bit % 8)))
						pen |= 8 >> plane;
				}
				sheet[(size_t)((index / 16) * size + y) * 16 * size + (index % 16) * size + x] = (uint8_t)pen;
			}
	}
	return sheet.data();
}

/* (a test aid: the stage and its owner the board is showing) */
EMSCRIPTEN_KEEPALIVE int web_stage(void)
{
	return ram16(RAM_STAGE_NUMBER);
}
}

int main()
{
	std::string problem;
	if (!series.init("/assets", "/neural/" SSF2T_WEB_MODEL_NAME ".nrl", problem))
		fprintf(stderr, "web: %s\n", problem.c_str());
	EM_ASM({
		const api = globalThis.SSF2TWeb;
		if (api)
		{
			api.module = Module;
			if (api.onReady)
				api.onReady();
		}
	});
	emscripten_set_main_loop(web_loop, 0, 1);
	return 0;
}
