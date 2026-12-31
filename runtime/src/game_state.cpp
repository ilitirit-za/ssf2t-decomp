/**
 *    Name:        game_state.cpp
 *    Description: save states of the whole game between two frames (game/state.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    A state is its parts one after the other, each with its size: the board (cps2/machine.h, whole: its function
 *    pointers are this process's and stay what they are), the program's (game_program.cpp), its kernel's (kernel.cpp),
 *    the tasks' contexts and stacks (host/tasks.h), the sound board's (csound.h), the drawing's (game/video.h) and the
 *    computer player's reaction ages (game/ai_reaction.h).
 */
#include "game/state.h"

#include "cps2/machine.h"
#include "game/ai_reaction.h"
#include "csound.h"
#include "game/video.h"
#include "host/tasks.h"
#include "sound/board.h"

#include <cstring>

extern "C" size_t program_state_save(void *into, size_t room);
extern "C" void program_state_load(const void *from);
extern "C" size_t kernel_state_save(void *into, size_t room);
extern "C" void kernel_state_load(const void *from);

namespace
{

size_t board_state_save(void *into, size_t room)
{
	if (into && sizeof(cps2_board) <= room)
		std::memcpy(into, &cps2_board, sizeof(cps2_board));
	return sizeof(cps2_board);
}

void board_state_load(const void *from)
{
	std::memcpy(&cps2_board, from, sizeof(cps2_board));
}

struct part
{
	size_t (*save)(void *into, size_t room);
	void (*load)(const void *from);
};

const part kParts[] = {
	{ board_state_save, board_state_load },
	{ program_state_save, program_state_load },
	{ kernel_state_save, kernel_state_load },
	{ host_tasks_save, host_tasks_load },
	{ cs_state_save, cs_state_load },
	{ video_state_save, video_state_load },
	{ ai_reaction_state_save, ai_reaction_state_load },
};

} // namespace

extern "C" bool game_state_supported(void)
{
	return host_tasks_can_save() && sound_board_chosen() == SOUND_SEQUENCER;
}

extern "C" size_t game_state_save(void *into, size_t room)
{
	unsigned char *out = static_cast<unsigned char *>(into);
	size_t size = 0;

	for (const part &each : kParts)
	{
		// (each part's size first, then the part, when all of it fits)
		const size_t need = each.save(nullptr, 0);
		const bool fits = out && size + sizeof(need) + need <= room;
		if (fits)
		{
			std::memcpy(out + size, &need, sizeof(need));
			each.save(out + size + sizeof(need), need);
		}
		size += sizeof(need) + need;
	}
	return size;
}

extern "C" void game_state_load(const void *from)
{
	const unsigned char *in = static_cast<const unsigned char *>(from);

	for (const part &each : kParts)
	{
		size_t size;
		std::memcpy(&size, in, sizeof(size));
		each.load(in + sizeof(size));
		in += sizeof(size) + size;
	}
	if (game_state_loaded_hook)
		game_state_loaded_hook();
}
