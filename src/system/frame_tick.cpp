/**
 *    Name:        system/frame_tick.cpp
 *    Description: the frame tick the kernel's housekeeping task polls: the frame skip, the players' inputs and
 *                 the sleeping tasks' count-down
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Whether a frame has come for the game: false while the tick is off or the frame skip holds it back (the
   skip counter counts up to 'frameskip'); else it reads the players' inputs (the previous kept, the
   joysticks and punches from 0x804000, the kicks from 0x804010, player 2's third kick from 0x804020),
   counts the sleeping tasks down (waking each whose count runs out), clears sprite_pass_done and says
   true. */
bool frame_tick_poll(void)
{
	const uint8_t enabled = frame_tick_enabled;
	cycles((enabled == 0u) ? 30 : 28);
	if (enabled == 0u)
	{
		cycles(20);
		return false;
	}
	const uint8_t skip_count = frameskip_counter;
	const uint8_t skip = frameskip;
	cycles((skip < skip_count) ? 34 : 32);
	if (skip_count <= skip)
	{
		frameskip_counter++;
		cycles(16);
		cycles(20);
		return false;
	}
	frameskip_counter = 0u;
	p1_input_prev = p1_input;
	p2_input_prev = p2_input;
	const uint8_t p2_kick_3 = (((uint16_t)~io_read16(IO_804020) >> 8) >> 4) & 4u;
	const uint16_t sticks_punches = (uint16_t)~io_read16(IO_804000);
	p2_input = (p2_input & 0xFF00u) | (sticks_punches >> 8 & 0xFFu);
	p1_input = (p1_input & 0xFF00u) | (sticks_punches & 0xFFu);
	const uint8_t kicks = (uint8_t)(uint16_t)~io_read16(IO_804010);
	p1_input = (p1_input & 0xFFu) | ((kicks & 7u & 0xFFu) << 8u);
	p2_input = (p2_input & 0xFFu) | ((((kicks & 0x30u) >> 4) | p2_kick_3 & 0xFFu) << 8u);
	ram_ptr<struct task> task = pointer_to(0xFFFF0000u);
	uint16_t count = 0xFu;
	uint16_t remaining = 0;
	cycles(288);
	do
	{
		const uint8_t state = task->state;
		cycles((state != TASK_SLEEPING) ? 26 : 24);
		if (state == TASK_SLEEPING)
		{
			const uint8_t sleep_count = task->sleep_count;
			task->sleep_count = sleep_count - 1u;
			cycles((sleep_count != 1u) ? 26 : 24);
			if (sleep_count == 1u)
			{
				task->state = TASK_RUNNABLE;
				cycles(16);
			}
		}
		remaining = count - 1u;
		count = remaining;
		task = task + 1;
		cycles((remaining != 0xFFFFu) ? 18 : 22);
	} while (remaining != 0xFFFFu);
	sprite_pass_done = 0u;
	cycles(32);
	return true;
}
