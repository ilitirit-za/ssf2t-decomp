/**
 *    Name:        game_runner.cpp
 *    Description: the game a frame at a time (game/runner.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "game/runner.h"

#include "cps2/machine.h"
#include "csound.h"
#include "game/program.h"
#include "game/video.h"

void (*game_runner_frame_end)(void) = nullptr;

namespace
{

void frame_done()
{
	cs_end_frame(cps2_board.cycles);
	if (game_runner_frame_end)
		game_runner_frame_end();
	program_stop();    // (back to the port's task: the frame is done)
}

} // namespace

extern "C" void game_runner_drawing(int drawing)
{
	program_vblank_start = drawing ? video_draw : nullptr;
	program_raster_line = drawing ? video_draw_to_line : nullptr;
}

extern "C" void game_runner_start(int drawing)
{
	program_reset();
	program_frame_done = frame_done;
	game_runner_drawing(drawing);
}

extern "C" uint64_t game_runner_frame(const game_inputs *inputs)
{
	cps2_board.in0 = inputs->in0;
	cps2_board.in1 = inputs->in1;
	cps2_board.in2 = inputs->in2;
	program_run();
	return cps2_board.frame;
}
