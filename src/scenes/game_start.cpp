/**
 *    Name:        scenes/game_start.cpp
 *    Description: the match scene's exit test, frame sleep and link sync, the linked start, the credits a
 *                 start takes, the demo's players, the start screen's task, a game's start, and the coin
 *                 counters' display
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{

/* the credit counts a start takes from, as the original addresses them: credits, and with separate credits
   the second side's (0xFF834B) */
constexpr uint32_t CREDITS_P1 = 0xFFFF82E9u;
constexpr uint32_t CREDITS_P2 = 0xFFFF834Bu;

/* the start screen task's steps (scene_step) */
enum : uint8_t { START_SCREEN_TEXTS = 0, START_SCREEN_SPAWN = 2, START_SCREEN_GAME_START = 4 };

/* The exit request shared by the match scene and the start screen: outside the service mode the panel's bit
   0x40, or in the debug mode debug switch 0x80 off. */
bool scene_exit_requested(void)
{
	const uint8_t service = service_mode_enable;
	cycles((service != 0u) ? 22 : 20);
	if (service == 0u)
	{
		const uint8_t panel = (uint8_t)(panel_state >> 24u);
		cycles((panel & 0x40u) != 0u ? 26 : 24);
		if ((panel & 0x40u) != 0u)
			return true;
	}
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_a;
		cycles((switches & 0x80u) == 0u ? 26 : 24);
		if ((switches & 0x80u) == 0u)
			return true;
	}
	return false;
}

/* Clears the scene's and the game's step words and timers and the gamestate. */
void game_steps_clear(void)
{
	scene_step = 0u;
	scene_timer = 0u;
	scene_substep = 0u;
	scene_timer_b = 0u;
	curr_gamestate = 0u;
	curr_gamestate_timer = 0u;
	game_step_b = 0u;
	game_timer_b = 0u;
	game_step_c = 0u;
	game_timer_c = 0u;
	game_step_d = 0u;
	game_timer_d = 0u;
}

/* Resets both players' records for a new game: their sessions (held by hold), control, selections, win
   streaks, indexes, opponents, characters (Ryu, none saved). */
void players_reset(uint8_t hold)
{
	players[0]->session_arm = 0u;
	players[0]->session_step = 0u;
	players[0]->session_word = 0u;
	players[1]->session_arm = 0u;
	players[1]->session_step = 0u;
	players[1]->session_word = 0u;
	players[0]->session_hold = hold;
	players[1]->session_hold = hold;
	players[0]->credit_wait = 0u;
	players[1]->credit_wait = 0u;
	players[0]->human_controlled = 0u;
	players[1]->human_controlled = 0u;
	players[0]->formerly_human = 0u;
	players[1]->formerly_human = 0u;
	players[0]->select_locked = 0u;
	players[1]->select_locked = 0u;
	players[0]->colour = 0u;
	players[1]->colour = 0u;
	players[0]->char_old = 0u;
	players[1]->char_old = 0u;
	players[0]->char_akuma = 0u;
	players[0]->versus_win_streak = 0u;
	players[0]->akuma_eligible = 0u;
	players[1]->versus_win_streak = 0u;
	players[1]->akuma_eligible = 0u;
	players[1]->char_akuma = 0u;
	players[0]->challenged = 0u;
	players[1]->challenged = 0u;
	players[0]->index = PLAYER_1;
	players[1]->index = PLAYER_2;
	players[0]->opponent = 0x884Eu;
	players[1]->opponent = 0x844Eu;
	players[0]->character = CHAR_RYU;
	players[1]->character = CHAR_RYU;
	players[0]->char_saved = 0xFFu;
	players[1]->char_saved = 0xFFu;
	players[0]->restore_saved_char = 0u;
	players[1]->restore_saved_char = 0u;
}

/* Takes the start message (byte 1) from a link channel and empties it: false when the channel is empty or
   holds another byte. test_cycles the empty test's charge (2 more when empty). */
bool link_take_start(uint8_t &full, uint8_t &message, unsigned test_cycles)
{
	const uint8_t is_full = full;
	cycles((is_full == 0u) ? test_cycles + 2u : test_cycles);
	if (is_full == 0u)
		return false;
	const uint8_t byte = message;
	cycles((byte != 1u) ? 26 : 24);
	if (byte != 1u)
		return false;
	full = 0u;
	cycles(26);
	return true;
}

/* Takes count times the start's cost (start_cost_less_1 + 1, BCD) from the credits at 'counter' (credits_take_game,
   the original's copy for game_start, does the same on CREDITS_P1 by name). Returns 0 with p_zero true when taken
   (or with free play, which takes nothing), 1 with p_zero false when they are too few (the original's D3).
   'counter' the BCD credit count's address (the original's A1). 'credits_rest' what the subtraction left, in its
   low byte (the original's D4). */
uint32_t credits_take(uint16_t count, uint32_t counter, uint32_t &credits_rest, bool &p_zero)
{
	const uint8_t free = free_play;
	cycles((free != 0u) ? 22 : 20);
	if (free != 0u)
	{
		cycles(20);
		p_zero = true;
		return 0u;
	}
	const uint8_t have = mem_read8(counter);
	uint8_t cost = (uint8_t)(uint16_t)(start_cost_less_1 + 1u);
	cycles(mulu_cycles(count));
	cost = (uint8_t)((uint32_t)cost * count);
	const bool extend = false;    /* (the original clears X first: andi #$EF, ccr) */
	const bool short_of = m68k_sbcd_cy(have, cost, extend);
	const uint8_t left = m68k_sbcd(have, cost, extend);
	cycles(short_of ? 102 : 100);
	if (short_of)
	{
		cycles(20);
		set_low_byte(credits_rest, left);
		p_zero = false;
		return 1u;
	}
	mem_write8(counter, left);
	cycles(8);
	cycles(20);
	set_low_byte(credits_rest, left);
	p_zero = true;
	return 0u;
}

/* For the start buttons newly pressed (0x10, 0x20), takes the credits (with separate credits, each side's from its
   own count); p_zero true when taken. 'buttons' the newly pressed start buttons in its low byte (the original's D1).
   'start_sides' which sides start (1, 2, 3, or 4 when the second side is short) (the original's D2). 'short_flag' 1
   when no credits can be taken, 0 when the second side is short (the original's D3). 'credits_rest' the credits left
   after the take, in its low byte (the original's D4). */
void link_start_credits_take(uint32_t &buttons, uint32_t &start_sides, uint32_t &short_flag, uint32_t &credits_rest, bool &p_zero)
{
	uint32_t sides = start_sides;
	uint32_t credits_left = credits_rest;

	const uint8_t starts = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u) & 0x30u;

	/* one side's start: player 2's from its own count, else player 1's */
	const auto take_one_side = [&] {
		sides = 2u;
		cycles((starts & 0x20u) != 0u ? 36 : 34);
		if ((starts & 0x20u) != 0u)
			short_flag = credits_take(1u, CREDITS_P2, credits_left, p_zero);
		else
		{
			sides = 1u;
			cycles(16);
			short_flag = credits_take(1u, CREDITS_P1, credits_left, p_zero);
		}
	};

	cycles((starts == 0u) ? 46 : 44);
	if (starts == 0u)
	{
		p_zero = false;
		short_flag = 1u;
		cycles(20);
	}
	else
	{
		const uint8_t separate = separate_credits;
		cycles((separate != 0u) ? 22 : 20);
		if (separate != 0u)
		{
			cycles((starts != 0x30u) ? 18 : 16);
			if (starts != 0x30u)
				take_one_side();
			else
			{
				sides = 3u;
				cycles(34);
				credits_take(1u, CREDITS_P1, credits_left, p_zero);
				cycles((!p_zero) ? 10 : 12);
				if (!p_zero)
					take_one_side();
				else
				{
					cycles(26);
					credits_take(1u, CREDITS_P2, credits_left, p_zero);
					cycles(p_zero ? 10 : 8);
					if (!p_zero)
					{
						sides = 4u;
						cycles(14);
					}
					p_zero = true;
					short_flag = 0u;
					cycles(20);
				}
			}
		}
		else
		{
			sides = 3u;
			cycles((starts == 0x30u) ? 34 : 32);
			if (starts == 0x30u)
				short_flag = credits_take(2u, CREDITS_P1, credits_left, p_zero);
			else
			{
				sides = 2u;
				cycles((starts & 0x20u) != 0u ? 28 : 26);
				if ((starts & 0x20u) != 0u)
					short_flag = credits_take(1u, CREDITS_P1, credits_left, p_zero);
				else
				{
					sides = 1u;
					cycles(18);
					short_flag = credits_take(1u, CREDITS_P1, credits_left, p_zero);
				}
			}
		}
	}
	set_low_byte(buttons, starts);
	start_sides = sides;
	set_low_byte(credits_rest, credits_left);
}

/* Gives the side its session: held in the continue arm, as a human (player_session_grant and _p2 in the
   original, one for each record). */
void player_session_grant(ram_ptr<struct player> player)
{
	player->session_hold = 2u;
	player->session_arm = session_arms::CONTINUE;
	player->human_controlled = 1u;
	cycles(64);
}

} // namespace

/* The match scene's exit test (each frame of match_scene::frame_loop, 0x009DA6): on an exit request starts
   task 0xE0's scene exit; linked, on the link's scene request brings the scene up, else on a pending exit
   starts the scene exit. 'task_arg' the created tasks' first argument (what the world reset leaves) (the original's
   D1). */
void scene_exit_test(uint16_t arg1, uint32_t &task_arg, uint32_t &task_blocks)
{
	if (scene_exit_requested())
	{
		cycles(10);
		scene_exit_start_task_e0(arg1, task_arg, task_blocks);
		return;
	}
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked == 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t scene_request = link_scene_request;
	cycles((scene_request != 0u) ? 22 : 20);
	if (scene_request != 0u)
	{
		uint32_t bringup_word = 0, bringup_ptr = 0;
		cycles(10);
		scene_bringup((uint16_t)task_arg, arg1, bringup_word, bringup_ptr);
		return;
	}
	const uint8_t pending = scene_exit_pending;
	cycles((pending != 0u) ? 22 : 20);
	if (pending != 0u)
	{
		cycles(10);
		scene_exit_start_task_e0(arg1, task_arg, task_blocks);
		return;
	}
	cycles(16);
}

/* Linked: the match start's handshake. Board 0 sleeps 0x3C frames, sends 1 on channel 1 and waits for slot 2
   to drain; without net_link_flag_b also sends 2 and 3 and waits for the channel's commands; then posts 5 and
   waits. The other board waits for its slot to drain, sends its slot number + 1, and waits for slot 5.
   'wanted' the slot last waited for, handed back in its low byte (the
   original's D1). 'last_ring' the link ring's pointer the waits keep (the original's A4). */
void net_link_match_sync(uint16_t arg1, uint32_t &wanted, uint32_t &last_ring)
{
	uint16_t slot = (uint16_t)wanted;
	uint32_t ignored = 0;

	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 20);
	if (board == 0u)
	{
		cycles(26);
		task_sleep(0x3Cu);
		link_tx_1_byte = 1u;
		link_tx_1_full = 1u;
		set_low_byte(slot, 2u);
		cycles(58);
		net_slot_drain_wait_1(slot, arg1, ignored, last_ring);
		const uint8_t flag_b = net_link_flag_b;
		cycles((flag_b != 0u) ? 22 : 20);
		if (flag_b == 0u)
		{
			link_tx_2_byte = 2u;
			link_tx_2_full = 1u;
			set_low_byte(slot, 3u);
			cycles(58);
			last_ring = channel_wait_command(slot, arg1, last_ring);
			link_tx_3_byte = 3u;
			link_tx_3_full = 1u;
			set_low_byte(slot, 4u);
			cycles(58);
			channel_wait_command_b(slot, arg1, ignored, last_ring);
		}
		cycles(14);
		net_link_post_and_wait(5u);
		set_low_byte(wanted, slot);
		return;
	}
	uint32_t number = 0;
	set_low_byte(slot, link_board_id);
	cycles(30);
	net_slot_drain_wait_4(slot, arg1, number, last_ring);
	link_tx_byte = number + 1u;
	link_tx_full = 1u;
	set_low_byte(slot, 5u);
	cycles(50);
	net_slot_drain_wait_4(slot, arg1, ignored, last_ring);
	set_low_byte(wanted, slot);
}

/* The match's frame sleep: in the debug mode with debug switch 1, ten frames; with the frame heartbeat, a
   frame (the task's scratch_1c count cleared); without it, a frame only every fourth call. */
void match_frame_sleep(void)
{
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_a;
		cycles((switches & 1u) == 0u ? 26 : 24);
		if ((switches & 1u) != 0u)
		{
			cycles(18);
			task_sleep(0xAu);
			return;
		}
	}
	const uint8_t heartbeat = frame_heartbeat;
	cycles((heartbeat == 0u) ? 22 : 20);
	if (heartbeat == 0u)
	{
		const ram_ptr<struct task> task = pointer_to(curr_tcb);
		task->scratch_1c++;
		cycles((task->scratch_1c == 4u) ? 58 : 56);
		if (task->scratch_1c == 4u)
		{
			task->scratch_1c = 0u;
			cycles(30);
			task_sleep(1u);
			return;
		}
		cycles(16);
		return;
	}
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	cycles(16);
	task->scratch_1c = 0u;
	cycles(30);
	task_sleep(1u);
}

/* The match scene's start check. Linked: on the starts taken (link_start_credits_take) or the other board's
   start message (board 0: channel 2, else, without net_link_flag_b, channel 3 or 4; the other board: channel
   1), answers it (board 0 posts 1, the other sends 1), kills task 0xA0 and the dynamic tasks, resets the game
   and both players (held, their link slots from the board's id), gives the sides in play their sessions, and
   creates the linked game task (game_task_linked_b with net_link_flag_b) in slot 4 and exits. Not linked:
   with free play, game_start; with credits, resets the steps and creates the start screen's task (slot 2)
   and exits. 'work' the start buttons, then the task kill's and spawns' work word and the link slots (the original's
   D1). 'start_sides' which sides start, then the spawns' and task's second word (the original's D2). 'credits_rest'
   the credits left after the take (the original's D4). 'ring' the task blocks' and spawn ring's pointer (the
   original's A4). */
void match_link_players_update(uint32_t &work, uint32_t &start_sides, uint32_t &short_flag, uint32_t &credits_rest, uint32_t &ring)
{
	uint32_t ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;
	bool taken = false;

	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 20);
	if (linked != 0u)
	{
		const uint8_t board = link_board_id;
		cycles((board == 0u) ? 22 : 20);
		if (board == 0u)
		{
			cycles(18);
			link_start_credits_take(work, start_sides, short_flag, credits_rest, taken);
			cycles((!taken) ? 10 : 8);
			if (!taken)
			{
				players_in_play = 0u;
				if (!link_take_start(link_ch2_full, link_ch2_byte, 36u))
				{
					const uint8_t flag_b = net_link_flag_b;
					cycles((flag_b != 0u) ? 22 : 20);
					if (flag_b != 0u)
					{
						cycles(16);
						return;
					}
					if (!link_take_start(link_ch3_full, link_ch3_byte, 20u) && !link_take_start(link_ch4_full, link_ch4_byte, 20u))
					{
						cycles(16);
						return;
					}
				}
			}
			else
			{
				players_in_play = start_sides;
				cycles(12);
			}
			cycles(26);
			net_link_post(1u);
			cycles(10);
		}
		else
		{
			cycles(18);
			link_start_credits_take(work, start_sides, short_flag, credits_rest, taken);
			cycles((!taken) ? 10 : 8);
			if (!taken)
			{
				players_in_play = 0u;
				if (!link_take_start(link_ch1_full, link_ch1_byte, 36u))
				{
					cycles(16);
					return;
				}
			}
			else
			{
				players_in_play = start_sides;
				cycles(22);
			}
			link_tx_byte = 1u;
			link_tx_full = 1u;
			cycles(42);
		}
		cycles(26);
		ring = task_kill(0xA0u, work);
		cycles(18);
		work = spawn_queue_reset();
		cycles(18);
		task_kill_dynamic(ignored_2);
		game_steps_clear();
		joins_closed = 0u;
		ladder_final_fight = 0u;
		ending_fight = 0u;
		ending_pending = 0u;
		demo_input_mode = 0u;
		player_sides = 0u;
		credits_shown = 0u;
		slot_pair_side = 0u;
		linked_match_count = 0u;
		players_reset(2u);
		players[0]->linked_slot = 0u;
		players[1]->linked_slot = 0u;
		set_low_byte(work, link_board_id);
		set_low_byte(work, work * 2u);
		players[0]->link_slot = work;
		set_low_byte(work, work + 1u);
		players[1]->link_slot = work;
		const uint8_t in_play = players_in_play;
		cycles((in_play & 1u) == 0u ? 810 : 808);
		if ((in_play & 1u) != 0u)
		{
			players[0]->session_arm = session_arms::CONTINUE;
			players[0]->human_controlled = 1u;
			cycles(32);
		}
		const uint8_t in_play_2 = players_in_play;
		cycles((in_play_2 & 2u) == 0u ? 26 : 24);
		if ((in_play_2 & 2u) != 0u)
		{
			players[1]->session_arm = session_arms::CONTINUE;
			players[1]->human_controlled = 1u;
			cycles(32);
		}
		cycles(18);
		spawn_request_c00_gfx_mode0(work, start_sides, ring);
		uint32_t task = game_task_linked_ADDRESS;
		const uint8_t flag_b = net_link_flag_b;
		cycles((flag_b == 0u) ? 42 : 40);
		if (flag_b != 0u)
		{
			task = game_task_linked_b_ADDRESS;
			cycles(12);
		}
		cycles(18);
		task_create(0x80u, (uint16_t)work, (uint16_t)start_sides, task, 0u);
		cycles(10);
		task_exit(ignored_3, ignored_4);
		return;
	}
	const uint8_t free = free_play;
	cycles((free != 0u) ? 22 : 20);
	if (free != 0u)
	{
		cycles(10);
		game_start(work, start_sides, short_flag, credits_rest, ring);
		return;
	}
	const uint8_t have = credits;
	cycles((have == 0u) ? 22 : 20);
	if (have == 0u)
	{
		cycles(16);
		return;
	}
	game_steps_clear();
	cycles(166);
	work = spawn_queue_reset();
	cycles(18);
	ring = task_kill_dynamic(ring);
	cycles(18);
	sound_req_ff05_ff03(work, start_sides, short_flag, ring);
	cycles(38);
	task_create(0x40u, (uint16_t)work, (uint16_t)start_sides, start_screen_task_ADDRESS, 0u);
	cycles(10);
	task_exit(ignored_3, ignored_4);
}

/* Sets both players up for the match scene's demo: player 1 the character given, on screen at (0x280,
   0x28), facing right, computer-controlled, Vega's attack records for Vega; its animation reset, and both
   portraits loaded. Returns set_animation_reset's result (the original's A4). */
uint32_t demo_players_setup(uint8_t character)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	slowdown = 0u;
	throw_hold_mask = 0u;
	const ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);    /* player 1's record */
	players[0]->character = character;
	players[0]->obj_status = 1u;
	players[0]->onscreen = 1u;
	players[0]->facing = FACING_RIGHT;
	players[0]->facing_latch = 1u;
	players[0]->human_controlled = 0u;
	players[0]->index = PLAYER_1;
	players[0]->colour = 0u;
	players[0]->char_old = 0u;
	players[0]->versus_win_streak = 0u;
	players[0]->char_akuma = 0u;
	players[0]->pos_x = 0x280;
	players[0]->pos_y = 0x28;
	players[0]->winlose_pose = 6u;
	cycles((players[0]->character != CHAR_CLAW) ? 294 : 292);
	if (players[0]->character == CHAR_CLAW)
	{
		player->attack_record_table_ptr = 0xB8EECu;
		player->claw_flag = 1u;
		cycles(40);
	}
	uint32_t anim_group = 2u;
	cycles(26);
	const uint32_t anim_loader = set_animation_reset(character, player, anim_group, ignored, ignored_2);
	cycles(12);
	player_colours_load(ignored_3, ignored);
	return anim_loader;
}

namespace
{

/* Posts the spawn request of text base (base + 1 in regions 6 and 0xA) with argument 0. 'text_arg' the text
   request's argument (0) (the original's D1). 'ring_cursor' the spawn ring's write cursor left (the original's D2).
   'spawn_ring' the spawn request ring (the original's A4). */
void text_post_by_region(uint16_t base, uint32_t &text_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	uint16_t text = base;
	ring_cursor = 0;

	const uint16_t board_region = region;
	cycles((board_region == 6u) ? 34 : 32);
	if (board_region != 6u)
	{
		const uint16_t board_region_2 = region;
		cycles((board_region_2 != 0xAu) ? 26 : 24);
		if (board_region_2 == 0xAu)
		{
			text = base + 1u;
			cycles(8);
		}
	}
	else
	{
		text = base + 1u;
		cycles(8);
	}
	cycles(10);
	text_arg = 0u;
	cycles(4);
	spawn_request_post(text, (uint16_t)text_arg, ring_cursor, spawn_ring);
}

/* Posts the start screen's prompt: text 0x418 with two credits or more or free play, else 0x416 (each one more
   in regions 6 and 0xA). 'text_arg' the text request's argument (0) (the original's D1). 'ring_cursor' the spawn
   ring's write cursor left (the original's D2). 'spawn_ring' the spawn request ring (the original's A4). */
void start_screen_prompt_post(uint32_t &text_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	const uint8_t have = credits;
	cycles((have > 1u) ? 26 : 24);
	if (have > 1u)
	{
		text_post_by_region(0x418u, text_arg, ring_cursor, spawn_ring);
		return;
	}
	const uint8_t free = cfg_free_play;
	cycles((free != 0u) ? 22 : 20);
	text_post_by_region((free != 0u) ? 0x418u : 0x416u, text_arg, ring_cursor, spawn_ring);
}

/* Posts the credits text for a start costing more than one: from 4 credits on as start_screen_prompt_post's
   0x418; else the count's text (start_screen_credits_text_post_data, _task_entry with free play; 4 entries on
   in regions 6 and 0xA). 'text_arg' the text request's argument (0) (the original's D1). 'ring_cursor' the spawn
   ring's write cursor left (the original's D2). 'spawn_ring' the spawn request ring (the original's A4). */
void start_screen_credits_text_post(uint32_t &text_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	uint16_t index = credits;
	cycles((index >= 4u) ? 34 : 32);
	if (index >= 4u)
	{
		text_post_by_region(0x418u, text_arg, ring_cursor, spawn_ring);
		return;
	}
	index = (uint16_t)(index * 2u);
	const uint16_t board_region = region;
	cycles((board_region == 6u) ? 30 : 28);
	if (board_region == 6u)
	{
		index += 8u;
		cycles(8);
	}
	else
	{
		const uint16_t board_region_2 = region;
		cycles((board_region_2 != 0xAu) ? 26 : 24);
		if (board_region_2 == 0xAu)
		{
			index += 8u;
			cycles(8);
		}
	}
	const uint8_t free = cfg_free_play;
	cycles((free != 0u) ? 22 : 20);
	const uint16_t text = (free != 0u) ? start_screen_credits_text_post_task_entry[index / 2u] : start_screen_credits_text_post_data[index / 2u];
	cycles(24);
	text_arg = 0u;
	cycles(4);
	ring_cursor = 0;
	spawn_request_post(text, (uint16_t)text_arg, ring_cursor, spawn_ring);
}

/* The start screen's frame: when the credits changed, notes them and posts the credits text (a start costing
   more than one) or the prompt. 'text_arg' the posted text's argument (the original's D1). 'ring_cursor' the spawn
   ring's write cursor, handed back in its low word (the original's D2). */
void start_screen_step(uint32_t &text_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	uint32_t write_cursor = 0;

	const uint8_t cost_less_1 = start_cost_less_1;
	cycles((cost_less_1 != 0u) ? 22 : 20);
	if (cost_less_1 != 0u)
	{
		text_arg = 0u;
		const uint8_t have = credits;
		const uint8_t shown = credits_shown;
		cycles((have == shown) ? 38 : 36);
		if (have == shown)
		{
			cycles(16);
			return;
		}
		credits_shown = have;
		cycles(12);
		start_screen_credits_text_post(text_arg, write_cursor, spawn_ring);
		set_low_word(ring_cursor, write_cursor);
		return;
	}
	const uint8_t have = credits;
	const uint8_t shown = credits_shown;
	cycles((have == shown) ? 34 : 32);
	if (have == shown)
	{
		cycles(16);
		return;
	}
	credits_shown = have;
	cycles(12);
	start_screen_prompt_post(text_arg, write_cursor, spawn_ring);
	set_low_word(ring_cursor, write_cursor);
}

/* Step START_SCREEN_TEXTS (entry 0 of start_screen_task's table at 0x00AA60): moves on, notes the credits and
   posts their text or the prompt. 'ring_cursor' cleared, then the spawn ring's write cursor left (the original's
   D2). */
void start_screen_task_post_texts(uint32_t &text_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	ring_cursor = 0;

	scene_step += 2u;
	credits_shown = credits;
	const uint8_t cost_less_1 = start_cost_less_1;
	cycles((cost_less_1 != 0u) ? 58 : 60);
	if (cost_less_1 != 0u)
		start_screen_credits_text_post(text_arg, ring_cursor, spawn_ring);
	else
	{
		cycles(10);
		start_screen_prompt_post(text_arg, ring_cursor, spawn_ring);
	}
}

/* Step START_SCREEN_SPAWN: moves on, posts spawn request 0x1000 (with request_arg's low word) and 0xC10 (1), and
   sleeps until the latter is taken. 'request_arg' the first request's argument, then 1 (the original's D1).
   'ring_cursor' the spawn ring's write cursor left (the original's D2). 'spawn_ring' the spawn request ring (the
   original's A4). */
void start_screen_task_spawn_and_sleep(uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	ring_cursor = 0;
	uint32_t ignored = 0, ignored_2 = 0;

	scene_step += 2u;
	cycles(42);
	spawn_request_post(0x1000u, (uint16_t)request_arg, ignored, ignored_2);
	cycles(14);
	spawn_busy = 1u;
	cycles(46);
	spawn_request_post(0xC10u, 1u, ring_cursor, spawn_ring);
	cycles(10);
	uint8_t busy = 0;
	do
	{
		cycles(26);
		task_sleep(1u);
		busy = spawn_busy;
		cycles((busy != 0u) ? 22 : 20);
	} while (busy != 0u);
	cycles(16);
	set_low_word(request_arg, 1u);
}

} // namespace

/* The start screen's task (slot 2, with credits in): posts spawn request 0 and waits for the worker, sets the
   screen up (layers, world, sound, common blocks, scroll tiles of scene 0x14), spawns its objects (0x12, 0x93
   outside region 0, 0x52, the legal text, 0x53, 0x54, 0x5F) and draws its planes; then each frame, until an
   exit request, its step (post the texts, spawn and sleep, game_start), the overlay passes, the coin outputs
   and start_screen_step; then starts task 0xE0's scene exit. 'short_flag' the caller's word, then the set-up's and
   the start's third word (the original's D3). */
void start_screen_task(uint32_t short_flag)
{
	uint32_t work = 0, carried_pan = 0, carried_third = short_flag, spawn_ring = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_5 = 0, ignored_6 = 0;
	ram_ptr<struct object> object;
	bool none_free = false;

	worker_done = 0u;
	cycles(50);
	spawn_request_post(0u, 1u, ignored, ignored_2);
	uint16_t done = 0;
	do
	{
		cycles(18);
		spawn_request_c00_gfx_mode0(work, carried_pan, spawn_ring);
		cycles(26);
		task_sleep(1u);
		done = worker_done;
		cycles((done == 0u) ? 22 : 20);
	} while (done == 0u);
	cycles(18);
	fill_setup76_bc(ignored_3, carried_pan);
	cycles(26);
	task_sleep(1u);
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	layer3_cam_x = 0u;
	layer3_cam_y = 0u;
	cycles(130);
	world_reset(work, object.address);
	cycles(18);
	sound_req_ff05_ff03(work, carried_pan, carried_third, object.address);
	cycles(18);
	gfxram::common_blocks_load();
	stage_number = 0x14u;
	scroll_tiles_scene = 0x14u;
	stage_number_shown = 0x14u;
	cycles(68);
	work = scroll_tiles_scene_layer_a(work);
	scene_cue = 0u;

	/* allocates an object of the type (true when there was a slot), charging hit_cycles when there was */
	const auto spawn = [&](uint8_t type, unsigned hit_cycles) {
		obj8_alloc(ignored_5, object.address, none_free);
		cycles(none_free ? 10 : hit_cycles);
		if (none_free)
			return false;
		object->active = 1u;
		object->obj_type = type;
		return true;
	};
	/* the screen's objects and planes, up to the first allocation that fails */
	const auto spawn_objects = [&] {
		cycles(34);
		if (!spawn(OBJ_START_SCREEN_OBJ_12, 12u))
			return;
		const uint16_t board_region = region;
		cycles((board_region == 0u) ? 54 : 52);
		if (board_region != 0u)
		{
			cycles(18);
			if (spawn(OBJ_START_SCREEN_OBJ_93, 8u))
				cycles(32);
		}
		cycles(18);
		if (!spawn(OBJ_START_SCREEN_OBJ_52, 12u))
			return;
		cycles(50);
		if (!spawn(OBJ_LEGAL_TEXT_29, 12u))
			return;
		cycles(50);
		if (!spawn(OBJ_START_SCREEN_OBJ_53, 12u))
			return;
		cycles(50);
		if (!spawn(OBJ_START_SCREEN_OBJ_54, 12u))
			return;
		cycles(50);
		if (!spawn(OBJ_START_SCREEN_OBJ_5F, 12u))
			return;
		screen_x = 0x400u;
		screen_y = 0x400u;
		cycles(92);
		plane_main_redraw(pointer_to(0xFFFF8ECEu), ignored_3, carried_third, ignored_6);
		/* plane B in eight blocks of the camera at 0xFFFF8F4E (the last call hands work where the others pass
		   a scratch, as the original does) */
		static const uint16_t blocks[8][2] = { { 0x400u, 0x400u }, { 0x400u, 0x500u }, { 0x400u, 0x600u }, { 0x400u, 0x700u },
			{ 0x600u, 0x400u }, { 0x600u, 0x500u }, { 0x600u, 0x600u }, { 0x600u, 0x700u } };
		for (int i = 0; i < 8; i++)
		{
			stage_cam_x1 = blocks[i][0];
			stage_cam_y1 = blocks[i][1];
			cycles((i == 0) ? 60 : 52);
			plane_b_redraw(pointer_to(0xFFFF8F4Eu), (i == 7) ? work : ignored_3, carried_third, ignored_6);
		}
	};
	spawn_objects();

	while (!scene_exit_requested())
	{
		const int16_t step = (int16_t)scene_step;
		set_low_word(work, start_screen_task_table[step / 2]);
		cycles(48);
		switch (step)
		{
		case START_SCREEN_TEXTS:
			start_screen_task_post_texts(work, carried_pan, object.address);
			break;
		case START_SCREEN_SPAWN:
			start_screen_task_spawn_and_sleep(work, carried_pan, object.address);
			break;
		case START_SCREEN_GAME_START:
			game_start(work, carried_pan, carried_third, ignored_6, object.address);
			break;
		default:
			invalid_jump(start_screen_task_table_ADDRESS + (int16_t)work);
		}
		cycles(20);
		overlay_announce_obj8(work, carried_pan, carried_third, ignored_6, object.address);
		cycles(20);
		overlay_announce_obj10(work, carried_pan, carried_third);
		cycles(20);
		overlay_announce_sprite_pass(work, carried_pan, carried_third, ignored_6, object.address);
		cycles(18);
		coin_outputs_update();
		cycles(18);
		start_screen_step(work, carried_pan, object.address);
		cycles(18);
		scroll1_column_restore(work, carried_pan);
		cycles(26);
		task_sleep(1u);
		cycles(10);
	}
	cycles(10);
	scene_exit_start_task_e0((uint16_t)carried_pan, work, spawn_ring);
}

/* Starts a game on the start buttons newly pressed: with cfg_free_play by the buttons (both: 2 credits), else player
   2's first (2 credits for both sides, then player 1's alone when they are too few), takes the credits (credits_take,
   which takes none with free play); then sets the sides in play, kills task 0xA0 and the dynamic tasks, resets the
   game and both players, gives the sides in play their sessions, the add-on's counters, and creates the players'
   session task (slot 3) and game_task (slot 4) and exits. 'buttons' the newly pressed start buttons in its low word,
   the spawn queue's word once a game starts (the original's D1). 'start_sides' which sides start (players_in_play),
   then the spawns' second word (the original's D2). 'credits_rest' the credits left after the take (the original's
   D4). */
void game_start(uint32_t &buttons, uint32_t &start_sides, uint32_t &short_flag, uint32_t &credits_rest, uint32_t &ring)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;
	bool taken = false;

	set_low_byte(buttons, panel_state >> 16u);
	set_low_byte(buttons, (uint8_t)~buttons);
	buttons = buttons & ((uint8_t)(panel_state >> 24u) | 0xFFFFFF00u);
	const uint16_t starts = buttons & 0x30u;
	set_low_word(buttons, starts);
	cycles((starts == 0u) ? 46 : 48);
	if (starts == 0u)
	{
		cycles(16);
		return;
	}
	/* no game: the take refused */
	const auto refused = [&] {
		cycles(16);
	};
	const uint8_t cfg_free = cfg_free_play;
	cycles((cfg_free != 0u) ? 30 : 28);
	if (cfg_free != 0u)
	{
		start_sides = 3u;
		uint16_t count = 2u;
		cycles((uint8_t)buttons == 0x30u ? 26 : 24);
		if ((uint8_t)buttons != 0x30u)
		{
			start_sides = 2u;
			count = 1u;
			cycles((buttons & 0x20u) != 0u ? 28 : 26);
			if ((buttons & 0x20u) == 0u)
			{
				start_sides = 1u;
				count = 1u;
				cycles(8);
			}
		}
		cycles(18);
		short_flag = credits_take(count, CREDITS_P1, credits_rest, taken);
		cycles(taken ? 10 : 8);
		if (!taken)
		{
			refused();
			return;
		}
	}
	else
	{
		cycles((buttons & 0x20u) == 0u ? 20 : 18);
		if ((buttons & 0x20u) == 0u)
		{
			cycles((buttons & 0x10u) == 0u ? 20 : 18);
			if ((buttons & 0x10u) == 0u)
			{
				refused();
				return;
			}
			start_sides = 1u;
			cycles(26);
			short_flag = credits_take(1u, CREDITS_P1, credits_rest, taken);
			cycles(taken ? 10 : 8);
			if (!taken)
			{
				refused();
				return;
			}
		}
		else
		{
			start_sides = 3u;
			cycles(26);
			short_flag = credits_take(2u, CREDITS_P1, credits_rest, taken);
			cycles(taken ? 10 : 8);
			if (!taken)
			{
				cycles((buttons & 0x10u) == 0u ? 20 : 18);
				if ((buttons & 0x10u) == 0u)
				{
					refused();
					return;
				}
				start_sides = 1u;
				cycles(26);
				short_flag = credits_take(1u, CREDITS_P1, credits_rest, taken);
				cycles(taken ? 10 : 8);
				if (!taken)
				{
					refused();
					return;
				}
			}
		}
	}
	players_in_play = start_sides;
	cycles(38);
	ignored_2 = task_kill(0xA0u, ignored);
	cycles(18);
	uint32_t queue_word = spawn_queue_reset();
	cycles(18);
	task_kill_dynamic(ignored_2);
	game_steps_clear();
	joins_closed = 0u;
	ladder_final_fight = 0u;
	ending_fight = 0u;
	ending_pending = 0u;
	demo_input_mode = 0u;
	player_sides = 0u;
	credits_shown = 0u;
	round_decided = 1u;
	players_reset(0u);
	const uint8_t in_play = players_in_play;
	cycles((in_play & 1u) == 0u ? 726 : 724);
	if ((in_play & 1u) != 0u)
	{
		cycles(18);
		player_session_grant(players[0]);
	}
	const uint8_t in_play_2 = players_in_play;
	cycles((in_play_2 & 2u) == 0u ? 26 : 24);
	if ((in_play_2 & 2u) != 0u)
	{
		cycles(18);
		player_session_grant(players[1]);
	}
	cycles(18);
	spawn_request_c00_gfx_mode0(queue_word, start_sides, ring);
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon != 0u)
	{
		uint32_t sides = 1u;
		const uint8_t in_play_3 = players_in_play;
		cycles((in_play_3 != 3u) ? 30 : 28);
		if (in_play_3 == 3u)
		{
			sides = 2u;
			cycles(4);
		}
		cycles(20);
		addon_counters_producer(sides, queue_word, start_sides, short_flag, credits_rest);
	}
	/* (A1 still the credits' address the take was handed) */
	cycles(38);
	task_create(0x60u, (uint16_t)queue_word, (uint16_t)start_sides, player_session_task_ADDRESS, CREDITS_P1);
	cycles(38);
	task_create(0x80u, (uint16_t)queue_word, (uint16_t)start_sides, game_task_ADDRESS, CREDITS_P1);
	cycles(10);
	task_exit(ignored_3, ignored_4);
	buttons = queue_word;
}

namespace
{

/* The total's two-digit BCD byte 'bcd_byte', a digit at a time (coin_counter_digit_put), at 'screen_at' on;
   'bcd_byte''s low word left with the byte's low digit and 'kept_byte''s with the byte. */
void coin_counter_byte_put(uint16_t attribute, uint32_t &bcd_byte, uint32_t &kept_byte, uint32_t &screen_at);

/* Adds into the BCD total at 0xFF1BAE (cleared first) the six-byte BCD rows of 0x00B766 whose bits are set in
   row_bits, by test_menu::bcd_add6 (the original has a copy of it here). 'row_bits' the bits of the rows of 0x00B766
   to add (bit 0 the first) (the original's D0). */
void coin_counter_bcd_total(uint32_t row_bits)
{
	coin_counter_bcd = 0u;
	coin_counter_bcd_b = 0u;
	uint32_t row = 0xB766u;
	uint32_t total = 0xFFFF1BB4u;
	uint16_t count = 0x1Fu;
	uint16_t left = 0;
	cycles(56);
	do
	{
		const bool bit = row_bits & 1u;
		row_bits = row_bits >> 1;
		cycles((!bit) ? 20 : 18);
		if (bit)
		{
			cycles(18);
			test_menu::bcd_add6(row, total);
		}
		left = count - 1u;
		count = left;
		row += 6u;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* Puts the total's low four BCD digits (at most 9999) a column on (0x100) from 'place'. 'place' the graphics RAM
   address of the digits (the original's A0). 'last_digit' the last digit put, left in its low word (the original's
   D1). 'last_byte' the last BCD byte put, left in its low word (the original's D2). */
void coin_counter_4_digits_put(uint16_t attribute, uint32_t place, uint32_t &last_digit, uint32_t &last_byte)
{
	uint32_t ignored = 0; last_digit = 0; last_byte = 0;

	uint32_t total = AT32(coin_counter_bcd, -2);
	place += 0x100u;
	cycles((total < 0x9999u) ? 44 : 42);
	if (total >= 0x9999u)
	{
		total = 0x9999u;
		cycles(22);
	}
	last_digit = (uint16_t)total >> 8;
	cycles(44);
	coin_counter_byte_put(attribute, last_digit, ignored, place);
	last_digit = (uint16_t)total;
	cycles(4);
	coin_counter_byte_put(attribute, last_digit, last_byte, place);
}

/* Puts the total's six BCD digits at 'place'. 'place' the graphics RAM address of the digits (the original's A0). */
void coin_counter_6_digits_put(uint16_t attribute, uint32_t place)
{
	uint32_t bcd_byte = 0, kept_byte = 0;

	uint32_t total = AT32(coin_counter_bcd, -2);
	total = (total << 16) | (total >> 16);
	bcd_byte = (uint16_t)total;
	cycles(38);
	coin_counter_byte_put(attribute, bcd_byte, kept_byte, place);
	total = (total << 16) | (total >> 16);
	bcd_byte = (uint16_t)total >> 8;
	cycles(48);
	coin_counter_byte_put(attribute, bcd_byte, kept_byte, place);
	bcd_byte = (uint16_t)total;
	cycles(4);
	coin_counter_byte_put(attribute, bcd_byte, kept_byte, place);
}

/* Puts the low digit of 'number' (left there) with the attribute at 'screen_at', and moves it down a row (0x80).
   'number' the
   number whose low digit is put, left as the digit (the original's D1). 'screen_at' where the digit goes, moved down
   a row (the original's A0). */
void coin_counter_digit_put(uint16_t attribute, uint32_t &number, uint32_t &screen_at)
{
	const uint16_t digit = (uint16_t)number & 0xFu;
	io_write16(screen_at, digit);
	io_write16(screen_at + 2u, attribute);
	screen_at += 0x80u;
	cycles(60);
	set_low_word(number, digit);
}

void coin_counter_byte_put(uint16_t attribute, uint32_t &bcd_byte, uint32_t &kept_byte, uint32_t &screen_at)
{
	const uint16_t byte = (uint16_t)bcd_byte;
	uint32_t high = bcd_byte >> 4;
	cycles(36);
	coin_counter_digit_put(attribute, high, screen_at);
	uint32_t low = byte;
	cycles(4);
	coin_counter_digit_put(attribute, low, screen_at);
	set_low_word(bcd_byte, low);
	set_low_word(kept_byte, byte);
}

} // namespace

/* The coin counters' display (with rom_option_5, and the add-on or rom_option_3): while player 1 holds button 0x10,
   puts them on the text layer at 0x90C35C once (the add-on's counters 0x20 and 0x28, or coin_count_a and _b; and the
   add-on's counter 0x40 in region 2 or with rom_option_6); released, clears them. 'last_digit' the last digit put, as
   the counters leave it (the original's D1). 'last_byte' the last BCD byte put, as the counters leave it (the
   original's D2). 'attr_word' the counters' attribute in its low word (the original's D4). */
void coin_counters_show(uint32_t &last_digit, uint32_t &last_byte, uint32_t &attr_word)
{
	const uint8_t option_5 = rom_option_5;
	cycles((option_5 == 0u) ? 22 : 20);
	if (option_5 == 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t addon = addon_present;
	cycles((addon != 0u) ? 22 : 20);
	if (addon == 0u)
	{
		const uint8_t option_3 = rom_option_3;
		cycles((option_3 != 0u) ? 22 : 20);
		if (option_3 == 0u)
		{
			cycles(16);
			return;
		}
	}
	const uint8_t input = (uint8_t)p1_input;
	cycles((input & 0x10u) == 0u ? 32 : 34);
	if ((input & 0x10u) == 0u)
	{
		/* blanks five rows of three characters */
		coin_counters_shown = 0u;
		uint32_t row = 0x90C35Cu;
		uint16_t count = 5u;
		uint16_t left = 0;
		cycles(36);
		do
		{
			io_write16(row, 0x20u);
			io_write16(row + 2u, 0u);
			io_write16(row + 4u, 0x20u);
			io_write16(row + 6u, 0u);
			io_write16(row + 8u, 0x20u);
			io_write16(row + 10u, 0u);
			row += 0x80u;
			left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 94 : 98);
		} while (left != 0xFFFFu);
		cycles(16);
		return;
	}
	const uint8_t shown = coin_counters_shown;
	cycles((shown != 0u) ? 22 : 20);
	if (shown != 0u)
	{
		cycles(16);
		return;
	}
	coin_counters_shown = 1u;
	const uint16_t attribute = 0u;
	last_byte = 0;
	uint32_t counter = addon_counter_20;
	const uint8_t addon_2 = addon_present;
	cycles((addon_2 != 0u) ? 74 : 72);
	if (addon_2 == 0u)
	{
		counter = coin_count_a;
		cycles(16);
	}
	cycles(18);
	coin_counter_bcd_total(counter);
	cycles(26);
	coin_counter_6_digits_put(attribute, 0x90C35Cu);
	counter = addon_counter_28;
	const uint8_t addon_3 = addon_present;
	cycles((addon_3 != 0u) ? 50 : 48);
	if (addon_3 == 0u)
	{
		counter = coin_count_b;
		cycles(16);
	}
	cycles(18);
	coin_counter_bcd_total(counter);
	last_digit = 0u;    /* (the original's total leaves D1 0) */
	cycles(26);
	coin_counter_4_digits_put(attribute, 0x90C360u, last_digit, last_byte);
	const uint16_t board_region = region;
	cycles((board_region == 2u) ? 26 : 24);
	if (board_region != 2u)
	{
		const uint8_t option_6 = rom_option_6;
		cycles((option_6 != 0u) ? 22 : 20);
		if (option_6 == 0u)
		{
			cycles(16);
			set_low_word(attr_word, attribute);
			return;
		}
	}
	counter = addon_counter_40;
	cycles(46);
	coin_counter_bcd_total(counter);
	last_digit = 0u;
	cycles(18);
	coin_counter_4_digits_put(attribute, 0x90C364u, last_digit, last_byte);
	set_low_word(attr_word, attribute);
}
