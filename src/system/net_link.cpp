/**
 *    Name:        system/net_link.cpp
 *    Description: the linked boards' session and channels: the session's start, the posts to the other
 *                 board, the four receive channels (256-byte rings drained a byte at a time into a mailbox)
 *                 and the waits for a byte on them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The link's block at 0xFFE356 (64 bytes) holds the mailboxes, each a (full, byte) pair: the three
 *    transmit ones at 0xFFE370 (link_tx_1..3), the receive channels 2, 3, 4 at 0xFFE376, 0xFFE378, 0xFFE37A
 *    and channel 1 at 0xFFE37E (link_ch1..4). channel_pump moves a byte from a channel's ring into its
 *    mailbox when the mailbox is empty; channel_pop_blocking takes it out.
 */
#include "game.h"

/* Starts the link's session if the network is present and the session not already up (net_link_active
   set and net_link_flag_b clear): the link's block cleared, net_link_active set and net_link_flag_b
   cleared. */
void net_link_session(void)
{
	const uint8_t present = network_present;
	cycles((present == 0u) ? 22 : 20);
	if (present == 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t active = net_link_active;
	cycles((active == 0u) ? 22 : 20);
	if (active != 0u)
	{
		const uint8_t flag_b = net_link_flag_b;
		cycles((flag_b == 0u) ? 22 : 20);
		if (flag_b != 0u)
		{
			cycles(18);
			net_link_buffer_clear();
			net_link_active = 1u;
			net_link_flag_b = 0u;
			cycles(32);
		}
		cycles(16);
		return;
	}
	cycles(18);
	net_link_buffer_clear();
	net_link_active = 1u;
	net_link_flag_b = 0u;
	cycles(32);
	cycles(16);
}

/* Clears the link's 64 bytes at 0xFFE356 with the interrupts held off (level 1, then back to 0). */
void net_link_buffer_clear(void)
{
	uint32_t level = 1u;
	cycles(22);
	task_set_ipl(level);
	uint32_t at = 0xFFFFE356u;
	uint16_t count = 0xFu;
	const uint32_t zero = 0u;
	uint16_t remaining = 0;
	cycles(20);
	do
	{
		mem_write32(at, zero);
		remaining = count - 1u;
		count = remaining;
		at += 4u;
		cycles((remaining != 0xFFFFu) ? 22 : 26);
	} while (remaining != 0xFFFFu);
	level = 0u;
	cycles(14);
	task_set_ipl(level);
}

/* Posts 'command' to the other board: into the first transmit mailbox only with net_link_flag_b set,
   else into all three; each marked full. */
void net_link_post(uint8_t command)
{
	const uint8_t flag_b = net_link_flag_b;
	cycles((flag_b != 0u) ? 22 : 20);
	if (flag_b != 0u)
	{
		link_tx_1_byte = command;
		link_tx_1_full = 1u;
		cycles(44);
		return;
	}
	link_tx_1_byte = command;
	link_tx_2_byte = command;
	link_tx_3_byte = command;
	link_tx_1_full = 1u;
	link_tx_2_full = 1u;
	link_tx_3_full = 1u;
	cycles(100);
}

/* Posts 'command' (net_link_post), keeps it in net_post_byte, and sleeps a frame at a time until the
   mailboxes it went into are taken (empty). Returns net_post_byte. */
uint32_t net_link_post_and_wait(uint32_t command)
{
	cycles(18);
	net_link_post((uint8_t)command);
	net_post_byte = command;
	const uint8_t flag_b = net_link_flag_b;
	cycles((flag_b != 0u) ? 34 : 32);
	if (flag_b != 0u)
	{
		uint8_t full = 0;
		do
		{
			const uint32_t sleep_frames = 1u;
			cycles(26);
			task_sleep((uint16_t)sleep_frames);
			full = link_tx_1_full;
			cycles((full != 0u) ? 22 : 20);
		} while (full != 0u);
		const uint32_t posted = net_post_byte;
		cycles(28);
		return posted;
	}
	uint8_t full_count = 0;
	do
	{
		const uint32_t sleep_frames = 1u;
		cycles(26);
		task_sleep((uint16_t)sleep_frames);
		uint32_t full_sum = link_tx_1_full;
		full_sum = (uint8_t)(full_sum + link_tx_2_full);
		full_count = full_sum + link_tx_3_full;
		cycles((full_count != 0u) ? 46 : 44);
	} while (full_count != 0u);
	const uint32_t posted = net_post_byte;
	cycles(28);
	return posted;
}

/* Pops receive channel 1 (the mailbox at 0xFFE37E/7F) until the byte it pops is 'wanted' (see
   channel_pop_blocking). D0 the last byte popped. 'popped' the last byte popped (the original's D0). */
void net_slot_drain_wait_4(uint16_t wanted, uint16_t arg1, uint32_t &popped, uint32_t &last_ring)
{
	uint32_t full = 0xFFFFE37Eu;
	uint32_t byte = 0xFFFFE37Fu;
	cycles(26);
	do
	{
		cycles(18);
		channel_pop_blocking(wanted, arg1, popped, full, byte, last_ring);
		cycles((uint8_t)wanted != popped ? 14 : 12);
	} while ((uint8_t)wanted != popped);
	cycles(16);
}

/* Pops receive channel 2 (the mailbox at 0xFFE376/77) until the byte it pops is 'wanted' (see
   channel_pop_blocking). D0 the last byte popped. 'popped' the last byte popped (the original's D0). */
void net_slot_drain_wait_1(uint16_t wanted, uint16_t arg1, uint32_t &popped, uint32_t &last_ring)
{
	uint32_t full = 0xFFFFE376u;
	uint32_t byte = 0xFFFFE377u;
	cycles(26);
	do
	{
		cycles(18);
		channel_pop_blocking(wanted, arg1, popped, full, byte, last_ring);
		cycles((uint8_t)wanted != popped ? 14 : 12);
	} while ((uint8_t)wanted != popped);
	cycles(16);
}

/* Pops receive channel 3 (the mailbox at 0xFFE378/79) until the byte it pops is 'wanted' (see
   channel_pop_blocking). Returns A4 as channel_pump leaves it. 'last_ring' the pointer channel_pump leaves (the
   original's A4). */
uint32_t channel_wait_command(uint16_t wanted, uint16_t arg1, uint32_t last_ring)
{
	uint32_t ring = 0;
	ring = last_ring;
	uint32_t full = 0xFFFFE378u;
	uint32_t byte = 0xFFFFE379u;
	uint32_t popped = 0;
	cycles(26);
	do
	{
		cycles(18);
		channel_pop_blocking(wanted, arg1, popped, full, byte, ring);
		cycles((uint8_t)wanted != popped ? 14 : 12);
	} while ((uint8_t)wanted != popped);
	cycles(16);
	return ring;
}

/* Pops receive channel 4 (the mailbox at 0xFFE37A/7B) until the byte it pops is 'wanted' (see
   channel_pop_blocking). D0 the last byte popped. 'popped' the last byte popped (the original's D0). */
void channel_wait_command_b(uint16_t wanted, uint16_t arg1, uint32_t &popped, uint32_t &last_ring)
{
	uint32_t full = 0xFFFFE37Au;
	uint32_t byte = 0xFFFFE37Bu;
	cycles(20);
	do
	{
		cycles(18);
		channel_pop_blocking(wanted, arg1, popped, full, byte, last_ring);
		cycles((uint8_t)wanted != popped ? 14 : 12);
	} while ((uint8_t)wanted != popped);
	cycles(16);
}

/* Takes the next byte from a receive channel's mailbox (its full flag at A0, its byte at A1) into
   D0, sleeping a frame and pumping the channels (channel_pump) while it is empty. When the other board
   asks for a scene (link_scene_request), it brings the scene up instead (scene_bringup, with 'arg0' and
   'arg1' for the teardown task's arguments), which ends the task. 'popped' the byte popped (the original's D0).
   'byte_address' the channel's mailbox byte (the original's A1). */
void channel_pop_blocking(uint16_t arg0, uint16_t arg1, uint32_t &popped, uint32_t &address, uint32_t &byte_address, uint32_t &last_ring)
{
	uint32_t ignored = 0;
	uint8_t full = 0;

	do
	{
		const uint8_t scene_request = link_scene_request;
		cycles((scene_request != 0u) ? 22 : 24);
		if (scene_request != 0u)
		{
			address = scene_bringup(arg0, arg1, popped, byte_address);
			return;
		}
		const uint16_t sleep_frames = 1u;
		cycles(22);
		task_sleep(sleep_frames);
		cycles(18);
		ignored = channel_pump(last_ring);
		full = mem_read8(address);
		cycles((full == 0u) ? 18 : 16);
	} while (full == 0u);
	mem_write8(address, 0u);
	popped = mem_read8(byte_address);
	cycles(36);
}

/* Moves the next byte of each receive channel's ring (link_chN_ring, from its read cursor up to its write
   cursor) into its mailbox when the mailbox is empty, with the interrupts held off: on board 0 channels 2,
   3 and 4 (3 and 4 only without net_link_flag_b), on the other board channel 1. D0 0 (the level it
   leaves); A4 the ring last read, else as it came. 'ipl_left' the interrupt level it leaves (0) (the original's D0).
   'last_ring' the ring last read, else as it came (the original's A4). */
uint32_t channel_pump(uint32_t &last_ring)
{
	uint32_t ipl_left = 0;
	uint32_t ring = last_ring;
	uint16_t read_cursor = 0;
	uint32_t level = 0;

	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 20);
	if (board == 0u)
	{
		level = 1u;
		cycles(26);
		task_set_ipl(level);
		const uint8_t ch2_full = link_ch2_full;
		cycles((ch2_full != 0u) ? 22 : 20);
		if (ch2_full == 0u)
		{
			read_cursor = link_ch2_rcur;
			const uint8_t write_cursor = link_ch2_wcur;
			cycles((read_cursor == write_cursor) ? 34 : 32);
			if (read_cursor != write_cursor)
			{
				link_ch2_full = 1u;
				ring = 0xFFFF1CE4u;
				link_ch2_byte = link_ch2_ring(read_cursor);
				read_cursor = (uint8_t)(read_cursor + 1u);
				link_ch2_rcur = (uint8_t)read_cursor;
				cycles(62);
			}
		}
		const uint8_t flag_b = net_link_flag_b;
		cycles((flag_b != 0u) ? 22 : 20);
		if (flag_b == 0u)
		{
			const uint8_t ch3_full = link_ch3_full;
			cycles((ch3_full != 0u) ? 22 : 20);
			if (ch3_full == 0u)
			{
				read_cursor = link_ch3_rcur;
				const uint8_t write_cursor = link_ch3_wcur;
				cycles((read_cursor == write_cursor) ? 34 : 32);
				if (read_cursor != write_cursor)
				{
					link_ch3_full = 1u;
					ring = 0xFFFF1DE4u;
					link_ch3_byte = link_ch3_ring(read_cursor);
					read_cursor = (uint8_t)(read_cursor + 1u);
					link_ch3_rcur = (uint8_t)read_cursor;
					cycles(62);
				}
			}
			/* A quirk of the original: channel 4 waits for channel 2's mailbox to be empty, not its
			   own. */
			const uint8_t ch2_full_again = link_ch2_full;
			cycles((ch2_full_again != 0u) ? 22 : 20);
			if (ch2_full_again == 0u)
			{
				read_cursor = link_ch4_rcur;
				const uint8_t write_cursor = link_ch4_wcur;
				cycles((read_cursor == write_cursor) ? 34 : 32);
				if (read_cursor != write_cursor)
				{
					link_ch4_full = 1u;
					ring = 0xFFFF1EE4u;
					link_ch4_byte = link_ch4_ring(read_cursor);
					link_ch4_rcur = read_cursor + 1u;
					cycles(62);
				}
			}
		}
		level = 0u;
		cycles(14);
		task_set_ipl(level);
	}
	else
	{
		level = 1u;
		cycles(22);
		task_set_ipl(level);
		read_cursor = 0u;
		const uint8_t ch1_full = link_ch1_full;
		cycles((ch1_full != 0u) ? 26 : 24);
		if (ch1_full == 0u)
		{
			read_cursor = link_ch1_rcur;
			const uint8_t write_cursor = link_ch1_wcur;
			cycles((read_cursor == write_cursor) ? 34 : 32);
			if (read_cursor != write_cursor)
			{
				ring = 0xFFFF1BE4u;
				link_ch1_full = 1u;
				link_ch1_byte = link_ch1_ring(read_cursor);
				link_ch1_rcur = read_cursor + 1u;
				cycles(62);
			}
		}
		level = 0u;
		cycles(14);
		task_set_ipl(level);
	}
	ipl_left = level;
	last_ring = ring;
	return ipl_left;
}
