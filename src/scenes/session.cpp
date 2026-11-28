/**
 *    Name:        scenes/session.cpp
 *    Description: the scene teardown task, and the players' sessions (task slot 3): each side's arms (idle,
 *                 join, continue, name entry, game over), its labels, the continue countdown, the high score
 *                 name entry and the high score table's ranks
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{

/* each arm's steps (player->session_step) */
enum : uint8_t { IDLE_SHOW = 0, IDLE_BLINK = 2, IDLE_WAIT_ROUND = 4 };
enum : uint8_t { JOIN_LABEL = 0, JOIN_CHECK = 2 };
enum : uint8_t { CONTINUE_START = 0, CONTINUE_COUNTDOWN = 2, CONTINUE_ACCEPT = 4, CONTINUE_ACCEPT_AFTER_ROUND = 6 };
enum : uint8_t { NAME_ENTRY_START = 0, NAME_ENTRY_STEP = 2 };
enum : uint8_t { GAME_OVER_START = 0, GAME_OVER_COUNTDOWN = 2 };
/* the teardown task's steps (scene_step) */
enum : uint8_t { TEARDOWN_START = 0, TEARDOWN_SPAWN_NEXT = 2, TEARDOWN_REBOOT = 4 };

/* the name entry's letters past the alphabet (player->name_entry_char): the back and end marks */
enum : uint8_t { NAME_CHAR_BACK = 0x1C, NAME_CHAR_END = 0x1D };
constexpr uint32_t NAME_BLANK = 0x20202020u;    /* "    " */

void scene_teardown_start(uint32_t &task_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer);
void scene_teardown_spawn_next(uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &last_block);
void scene_teardown_reboot_match(uint16_t arg0, uint16_t arg1);
void player_session_dispatch(ram_ptr<struct player> player);
void put_player_side_label(ram_ptr<struct player> player);
void session_wait_credit_show(ram_ptr<struct player> player);
void session_wait_credit_blink(ram_ptr<struct player> player);
void session_play_wait_round(ram_ptr<struct player> player);
void session_join_arm(ram_ptr<struct player> player);
void session_join_label(ram_ptr<struct player> player);
void session_join_check(ram_ptr<struct player> player);
void session_join(ram_ptr<struct player> player);
void session_label_blink(ram_ptr<struct player> player);
void session_label_put(uint8_t base, ram_ptr<struct player> player);
void session_three_button_clear(ram_ptr<struct player> player);
void continue_arm(ram_ptr<struct player> player);
void continue_start(ram_ptr<struct player> player);
void continue_count_set(ram_ptr<struct player> player);
void continue_credit_check(ram_ptr<struct player> player);
void continue_countdown(ram_ptr<struct player> player);
void continue_accept(ram_ptr<struct player> player);
void continue_accept_after_round(ram_ptr<struct player> player);
void continue_count_show(ram_ptr<struct player> player);
void continue_label_check(ram_ptr<struct player> player);
void continue_take(ram_ptr<struct player> player);
void continue_count_speedup(ram_ptr<struct player> player);
bool session_join_if_credit(ram_ptr<struct player> player);
bool session_start_button_check(ram_ptr<struct player> player);
void name_entry_arm(ram_ptr<struct player> player);
void name_entry_start(ram_ptr<struct player> player);
void name_entry_step(ram_ptr<struct player> player);
void name_entry_idle_step(ram_ptr<struct player> player);
void name_entry_cursor_move(ram_ptr<struct player> player);
void name_entry_letter_take(ram_ptr<struct player> player);
void name_entry_draw(ram_ptr<struct player> player);
void name_entry_rank_text(ram_ptr<struct player> player);
void name_entry_rank_refresh(ram_ptr<struct player> player);
uint32_t high_score_rank_find(ram_ptr<struct player> player);
void high_score_insert(ram_ptr<struct player> player);
void player_input_read(ram_ptr<struct player> player, uint16_t &p_pressed, uint16_t &p_held);
void game_over_arm(ram_ptr<struct player> player);
void game_over_start(ram_ptr<struct player> player);
void game_over_countdown(ram_ptr<struct player> player);

} // namespace

/* Clears the scene's and the game's step words and timers and the gamestate, creates task 0x20 with d1, d2
   and the code at a0, and exits the calling (boot) task. 'entry' the task's code (the original's A0). */
void scene_reset_and_boot_task(uint16_t arg0, uint16_t arg1, uint32_t entry)
{
	uint32_t task_code = 0;
	task_code = entry;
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
	cycles(150);
	task_create(0x20u, arg0, arg1, task_code, 0u);
	boot_pending = 0u;
	cycles(26);
	uint32_t ignored = 0, ignored_2 = 0;
	task_exit(ignored, ignored_2);
}

/* The scene teardown task (always slot 0): clears the coin outputs and the link's transmit flags, kills tasks
   0xE0, 0x60, 0xA0, 0x80 and 0x20, resets the spawn queue and kills the dynamic tasks; then each frame runs its
   step (start, spawn the next scene, or restart the match scene) until, with no link test or link scene
   request, the panel's bit 0x40 is set, and starts task 0xE0's scene exit. 'kept_pan' second word handed through to
   the teardown steps (the original's D2). 'kept_third' third word handed through to the teardown steps (the
   original's D3). 'kept_pointer' pointer handed to the task kills and teardown steps (the original's A4). */
void scene_teardown_task(uint32_t kept_pan, uint32_t kept_third, uint32_t kept_pointer)
{
	uint32_t work = 0, carried_pan = 0, carried_third = 0, task_blocks = 0;
	carried_pan = kept_pan;
	carried_third = kept_third;
	task_blocks = kept_pointer;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(20);
	coin_outputs_clear_c();
	link_tx_full = 0u;
	link_tx_1_full = 0u;
	link_tx_2_full = 0u;
	link_tx_3_full = 0u;
	cycles(90);
	task_blocks = task_kill(0xE0u, work);
	cycles(26);
	task_blocks = task_kill(0x60u, work);
	cycles(26);
	task_blocks = task_kill(0xA0u, work);
	cycles(26);
	task_blocks = task_kill(0x80u, work);
	cycles(26);
	task_blocks = task_kill(0x20u, work);
	cycles(18);
	work = spawn_queue_reset();
	cycles(18);
	task_blocks = task_kill_dynamic(task_blocks);
	scene_step = 0u;
	cycles(38);
	task_sleep(1u);
	for (;;)
	{
		const int16_t step = (int16_t)scene_step;
		work = (work & ~0xFFFFu) | scene_teardown_task_table[step / 2];
		cycles(48);
		switch (step)
		{
		case TEARDOWN_START:
			scene_teardown_start(work, carried_pan, carried_third, task_blocks);
			break;
		case TEARDOWN_SPAWN_NEXT:
			scene_teardown_spawn_next(carried_pan, carried_third, task_blocks);
			break;
		case TEARDOWN_REBOOT:
			/* (d1 the table's entry, 0x72, as the original hands it to the new task) */
			scene_teardown_reboot_match((uint16_t)work, (uint16_t)carried_pan);
			break;
		default:
			invalid_jump(scene_teardown_task_table_ADDRESS + (int16_t)work);
		}
		cycles(22);
		task_sleep(1u);
		const uint8_t test_request = link_test_request;
		cycles((test_request != 0u) ? 22 : 20);
		if (test_request != 0u)
			continue;
		const uint8_t scene_request = link_scene_request;
		cycles((scene_request == 2u) ? 26 : 24);
		if (scene_request == 2u)
			continue;
		const uint8_t panel = (uint8_t)(panel_state >> 24u);
		cycles((panel & 0x40u) == 0u ? 26 : 24);
		if ((panel & 0x40u) != 0u)
			break;
	}
	cycles(10);
	scene_exit_start_task_e0((uint16_t)carried_pan, work, task_blocks);
}

namespace
{

/* The teardown's first step: requests the sound command and graphics mode 0, loads the tiles at 0x900400,
   spawns task 0x820, sets the layers, the object priority, the put bank and the scroll 1 camera, then posts
   spawn request 0xC10 and sleeps until it is taken. 'task_word' handed to the sound and tiles load, left as the
   spawned task's argument (the original's D1). 'kept_pan' second word handed through to the requests and task spawn
   (the original's D2). 'kept_third' third word handed through to the sound request and task spawn (the original's
   D3). 'kept_pointer' pointer handed through to the sound and spawn requests (the original's A4). */
void scene_teardown_start(uint32_t &task_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	scene_step += 2u;
	cycles(34);
	sound_req_command(task_word, kept_pan, kept_third, kept_pointer);
	cycles(18);
	spawn_request_c00_gfx_mode0(task_word, kept_pan, kept_pointer);
	cycles(18);
	task_word = gfxram_900400_tiles_load(task_word);
	set_low_word(task_word, 0x100u);
	cycles(34);
	task_spawn_when_free(0x820u, (uint16_t)task_word, kept_pan, kept_third);
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	teardown_done = 1u;
	cycles(106);
	spawn_busy = 1u;
	set_low_word(task_word, 3u);
	cycles(50);
	spawn_request_post(0xC10u, (uint16_t)task_word, kept_pan, kept_pointer);
	uint8_t busy = 0;
	do
	{
		cycles(26);
		task_sleep(1u);
		busy = spawn_busy;
		cycles((busy != 0u) ? 22 : 20);
	} while (busy != 0u);
	cycles(16);
}

/* Unless the link asks for scene 1: moves on, kills the tagged tasks and spawns the next scene's task
   (0x400 | 0x2F + the link board's id). 'entry_offset' cleared, left as the task spawn leaves it (the original's
   D2). */
void scene_teardown_spawn_next(uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &last_block)
{

	const uint8_t scene_request = link_scene_request;
	cycles((scene_request == 1u) ? 26 : 24);
	if (scene_request == 1u)
	{
		cycles(16);
		return;
	}
	scene_step += 2u;
	kill_tag_request = 1u;
	cycles(50);
	uint32_t ignored = 0;
	task_kill_tagged(ignored, last_block);
	const uint16_t task_entry = (uint16_t)(0x400u | (uint8_t)(0x2Fu + link_board_id));
	cycles(38);
	entry_offset = 0;
	task_spawn_when_free(task_entry, 0x100u, entry_offset, kept_entry);
}

/* Without a link scene request: resets the score table and restarts the match scene's task. */
void scene_teardown_reboot_match(uint16_t arg0, uint16_t arg1)
{
	const uint8_t scene_request = link_scene_request;
	cycles((scene_request != 0u) ? 22 : 20);
	if (scene_request != 0u)
	{
		cycles(16);
		return;
	}
	cycles(18);
	score_table_init();
	cycles(10);
	cycles(22);
	scene_reset_and_boot_task(arg0, arg1, match_scene_task_ADDRESS);
}

} // namespace

/* Copies the 160 bytes at 0x928C into the graphics RAM at 0x900400, eight longwords a pass. count's low word
   as the loop leaves it (0xFFFF). */
uint32_t gfxram_900400_tiles_load(uint32_t count)
{
	uint32_t dest = GFX_RAM_900400;
	uint32_t source = 0x928Cu;
	uint16_t left = 0;

	set_low_word(count, 4u);
	cycles(28);
	do
	{
		for (int i = 0; i < 8; i++)
		{
			io_write32(dest, DATA32(source));
			dest += 4u;
			source += 4u;
		}
		left = count - 1u;
		set_low_word(count, left);
		cycles((left != 0xFFFFu) ? 170 : 174);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* The players' session task (slot 3): each frame updates the coin outputs and, unless the overlay's pause is
   on, runs each side's session, then sleeps. */
void player_session_task(void)
{
	TASK(curr_tcb)->scratch_1f = 1u;
	cycles(32);
	for (;;)
	{
		cycles(18);
		coin_outputs_update();
		const uint8_t paused = overlay_pause;
		cycles((paused != 0u) ? 22 : 20);
		if (paused == 0u)
		{
			cycles(26);
			player_session_dispatch(pointer_to(0xFFFF844Eu));    /* player 1's record */
			cycles(26);
			player_session_dispatch(pointer_to(0xFFFF884Eu));    /* player 2's */
		}
		cycles(18);
		session_sleep_tick();
		cycles(10);
	}
}

namespace
{

/* Draws the side's label (put list 0x80 + its index), but for player 1 not while side_labels_off is set. */
void put_player_side_label(ram_ptr<struct player> player)
{
	cycles((player->index != PLAYER_1) ? 22 : 20);
	if (player->index == PLAYER_1)
	{
		const uint8_t off = side_labels_off;
		cycles((off != 0u) ? 22 : 20);
		if (off != 0u)
		{
			cycles(16);
			return;
		}
	}
	uint32_t label = (uint8_t)(0x80u + player->index), ignored = 0, ignored_2 = 0;
	cycles(30);
	ignored_2 = put_list_override(label, ignored);
}

/* Puts the label (a put list): once the game is cleared, the side's label in its place. */
void label_put(uint32_t label, ram_ptr<struct player> player)
{
	const uint8_t cleared = game_cleared;
	cycles((cleared != 0u) ? 22 : 20);
	if (cleared != 0u)
	{
		put_player_side_label(player);
		return;
	}
	cycles(10);
	uint32_t ignored = 0, ignored_2 = 0;
	ignored_2 = put_list_override(label, ignored);
}

/* The side moves on to its next arm. */
void session_next_arm(ram_ptr<struct player> player)
{
	player->session_arm += 2u;
	player->session_step = 0u;
	cycles(48);
}

/* The side leaves play: its label, out of players_in_play, back to the idle arm. */
void session_leave(ram_ptr<struct player> player)
{
	cycles(18);
	put_player_side_label(player);
	players_in_play &= ~shl32(1u, (int)(player->index & 7u));
	player->session_arm = session_arms::IDLE;
	player->session_step = 0u;
	cycles(60);
}

/* The label of a side whose opponent waits for a credit: clears the opponent's wait when it holds the six
   buttons, and alternates its two labels (0x1F, 0x21) by session_label_toggle. */
uint32_t opponent_waiting_label(ram_ptr<struct player> player, ram_ptr<struct player> opponent)
{
	cycles(18);
	session_three_button_clear(opponent);
	player->session_label_toggle ^= 1u;
	cycles((player->session_label_toggle == 0u) ? 34 : 32);
	if (player->session_label_toggle != 0u)
	{
		cycles(4);
		return 0x21u;
	}
	return 0x1Fu;
}

/* Arm IDLE: with the joins open, its step (show the insert coin label, blink it, wait for the round to end);
   else the side leaves play. */
void session_idle_arm(ram_ptr<struct player> player)
{
	const uint8_t closed = joins_closed;
	cycles((closed != 0u) ? 22 : 24);
	if (closed == 0u)
	{
		const uint8_t step = player->session_step;
		const uint16_t offset = session_idle_arm_table[step / 2u];
		cycles(40);
		switch (step)
		{
		case IDLE_SHOW:
			session_wait_credit_show(player);
			return;
		case IDLE_BLINK:
			session_wait_credit_blink(player);
			return;
		case IDLE_WAIT_ROUND:
			session_play_wait_round(player);
			return;
		default:
			invalid_jump(session_idle_arm_table_ADDRESS + (int16_t)offset);
		}
	}
	session_leave(player);
}

/* Runs the side's session arm (the table at 0x009390), unless its session_hold is set. */
void player_session_dispatch(ram_ptr<struct player> player)
{
	cycles((player->session_hold != 0u) ? 22 : 20);
	if (player->session_hold != 0u)
	{
		cycles(16);
		return;
	}
	const uint32_t arm = player->session_arm;
	const uint16_t offset = player_session_dispatch_table[arm / 2u];
	cycles(44);
	switch (arm)
	{
	case session_arms::IDLE:
		session_idle_arm(player);
		return;
	case session_arms::JOIN:
		session_join_arm(player);
		return;
	case session_arms::CONTINUE:
		continue_arm(player);
		return;
	case session_arms::NAME_ENTRY:
		name_entry_arm(player);
		return;
	case session_arms::GAME_OVER:
		game_over_arm(player);
		return;
	default:
		invalid_jump(player_session_dispatch_table_ADDRESS + (int16_t)offset);
	}
}

/* Step IDLE_SHOW: with credits or free play the side moves on to the join arm; else it moves on to the blink
   and shows its insert coin label (put list its index). */
void session_wait_credit_show(ram_ptr<struct player> player)
{
	const uint8_t paid = free_play | credits;
	cycles((paid != 0u) ? 34 : 32);
	if (paid != 0u)
	{
		session_next_arm(player);
		return;
	}
	player->session_step += 2u;
	player->session_blink_timer = 0u;
	const uint32_t label = player->index;
	cycles(58);
	label_put(label, player);
}

/* Step IDLE_BLINK: with credits or free play the side moves on to the join arm; else every eighth frame its
   label: by bit 0x20 of its blink timer, the insert coin label, or 0x80 on (the opponent waiting for a credit:
   opponent_waiting_label's). */
void session_wait_credit_blink(ram_ptr<struct player> player)
{
	player->session_blink_timer++;
	const uint8_t paid = free_play | credits;
	cycles((paid != 0u) ? 50 : 48);
	if (paid != 0u)
	{
		session_next_arm(player);
		return;
	}
	cycles((player->session_blink_timer & 7u) != 0u ? 30 : 28);
	if ((player->session_blink_timer & 7u) != 0u)
	{
		cycles(16);
		return;
	}
	uint32_t label = 0u;
	cycles((player->session_blink_timer & 0x20u) == 0u ? 30 : 28);
	if ((player->session_blink_timer & 0x20u) != 0u)
	{
		label = 0x80u;
		const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
		cycles((opponent->credit_wait == 0u) ? 42 : 40);
		if (opponent->credit_wait != 0u)
			label = opponent_waiting_label(player, opponent);
	}
	label = (uint8_t)(label + player->index);
	cycles(22);
	label_put(label, player);
}

/* Step IDLE_WAIT_ROUND: once the round is no longer decided, the side joins. */
void session_play_wait_round(ram_ptr<struct player> player)
{
	const uint8_t decided = round_decided;
	cycles((decided != 0u) ? 22 : 20);
	if (decided != 0u)
	{
		cycles(16);
		return;
	}
	player->session_step = 0u;
	cycles(26);
	session_join(player);
}

/* Arm JOIN: with the joins closed the side leaves play; without credits or free play it goes back to the idle
   arm; else its step (the label, then the join check). */
void session_join_arm(ram_ptr<struct player> player)
{
	const uint8_t closed = joins_closed;
	cycles((closed != 0u) ? 22 : 24);
	if (closed != 0u)
	{
		session_leave(player);
		return;
	}
	const uint8_t paid = free_play | credits;
	cycles((paid == 0u) ? 34 : 32);
	if (paid == 0u)
	{
		player->session_arm = session_arms::IDLE;
		player->session_step = 0u;
		cycles(32);
		return;
	}
	const uint32_t step = player->session_step;
	const uint16_t offset = session_join_arm_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case JOIN_LABEL:
		session_join_label(player);
		return;
	case JOIN_CHECK:
		session_join_check(player);
		return;
	default:
		invalid_jump(session_join_arm_table_ADDRESS + (int16_t)offset);
	}
}

/* Step JOIN_LABEL: moves on and shows the side's label. */
void session_join_label(ram_ptr<struct player> player)
{
	player->session_step += 2u;
	player->session_blink_timer = 0u;
	cycles(46);
	session_label_put(0u, player);
}

/* Once the round is no longer decided the side joins; else it waits in the idle arm (IDLE_WAIT_ROUND). */
void session_join_after_round(ram_ptr<struct player> player)
{
	const uint8_t decided = round_decided;
	cycles((decided == 0u) ? 22 : 20);
	if (decided == 0u)
	{
		session_join(player);
		return;
	}
	player->session_arm = session_arms::IDLE;
	player->session_step = IDLE_WAIT_ROUND;
	cycles(42);
	put_player_side_label(player);
}

/* Step JOIN_CHECK: blinks the label; unless the game is cleared, on the side's start button counts the play,
   raises the difficulty, and with free play or the start's cost in credits (taken, in BCD) joins. */
void session_join_check(ram_ptr<struct player> player)
{
	cycles(18);
	session_label_blink(player);
	const uint8_t cleared = game_cleared;
	cycles((cleared != 0u) ? 22 : 24);
	if (cleared != 0u)
	{
		cycles(16);
		return;
	}
	cycles(18);
	const bool released = session_start_button_check(player);
	cycles(released ? 10 : 12);
	if (released)
	{
		cycles(16);
		return;
	}
	play_count++;
	cycles(34);
	difficulty_escalate_half_rate();
	const uint8_t free = free_play;
	cycles((free != 0u) ? 22 : 20);
	if (free == 0u)
	{
		const bool extend = false;    /* (the original clears X first: andi #$EF, ccr) */
		const uint8_t have = credits;
		const uint8_t cost = (uint8_t)(1u + start_cost_less_1);
		const bool short_of = m68k_sbcd_cy(have, cost, extend);
		const uint8_t left = m68k_sbcd(have, cost, extend);
		cycles(short_of ? 64 : 62);
		if (short_of)
		{
			cycles(16);
			return;
		}
		credits = left;
		cycles(12);
	}
	session_join_after_round(player);
}

/* The side joins: into play (players_joining, players_in_play), held in the continue arm, its label; add_score
   with the opponent's index and its own, and the add-on's counters. */
void session_join(ram_ptr<struct player> player)
{
	const uint8_t index = player->index;
	ending_select_1 = 1u;
	players_joining |= shl32(1u, (int)(index & 7u));
	players_in_play |= shl32(1u, (int)(index & 7u));
	player->restore_saved_char = 0u;
	player->session_hold = 2u;
	player->credit_wait = 0u;
	player->session_arm = session_arms::CONTINUE;
	player->session_step = 0u;
	player->session_word = 0u;
	cycles(174);
	put_player_side_label(player);
	player_joined = 1u;
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	const uint8_t opponent_index = opponent->index;
	cycles(58);
	add_score(opponent_index);
	cycles(30);
	add_score(player->index);
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon == 0u)
	{
		cycles(16);
		return;
	}
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;
	cycles(16);
	addon_counters_producer(1u, ignored, ignored_2, ignored_3, ignored_4);
}

/* Every eighth frame of its blink timer, the side's label: by bit 0x10, its join label (session_label_put),
   or 0x80 on (the opponent waiting for a credit: opponent_waiting_label's). */
void session_label_blink(ram_ptr<struct player> player)
{
	player->session_blink_timer++;
	cycles((player->session_blink_timer & 7u) != 0u ? 46 : 44);
	if ((player->session_blink_timer & 7u) != 0u)
	{
		cycles(16);
		return;
	}
	cycles((player->session_blink_timer & 0x10u) == 0u ? 30 : 28);
	if ((player->session_blink_timer & 0x10u) == 0u)
	{
		cycles(10);
		session_label_put(0u, player);
		return;
	}
	const ram_ptr<struct player> opponent = pointer_to((int16_t)player->opponent);
	cycles((opponent->credit_wait == 0u) ? 42 : 40);
	if (opponent->credit_wait == 0u)
	{
		cycles(10);
		session_label_put(0x80u, player);
		return;
	}
	const uint32_t label = (uint8_t)(opponent_waiting_label(player, opponent) + player->index);
	cycles(22);
	label_put(label, player);
}

/* Puts the side's join label, base plus: 2 with free play; 4 for one credit's start or two credits; else 6. */
void session_label_put(uint8_t base, ram_ptr<struct player> player)
{
	const uint8_t free = free_play;
	cycles((free != 0u) ? 22 : 20);
	if (free != 0u)
	{
		const uint32_t label = (uint8_t)(base + 2u + player->index);
		cycles(30);
		label_put(label, player);
		return;
	}
	const uint8_t cost_less_1 = start_cost_less_1;
	cycles((cost_less_1 != 0u) ? 22 : 24);
	if (cost_less_1 != 0u)
	{
		const uint8_t have = credits;
		cycles((have >= 2u) ? 26 : 24);
		if (have < 2u)
		{
			const uint32_t label = (uint8_t)(base + 6u + player->index);
			cycles(30);
			label_put(label, player);
			return;
		}
	}
	const uint32_t label = (uint8_t)(base + 4u + player->index);
	cycles(26);
	label_put(label, player);
}

/* Clears the side's credit_wait when it holds all six buttons (0x770). */
void session_three_button_clear(ram_ptr<struct player> player)
{
	uint16_t input = p1_input;
	cycles((player->index == PLAYER_1) ? 34 : 32);
	if (player->index != PLAYER_1)
	{
		input = p2_input;
		cycles(12);
	}
	input &= 0x770u;
	cycles((input != 0x770u) ? 26 : 24);
	if (input == 0x770u)
	{
		player->credit_wait = 0u;
		cycles(16);
	}
	cycles(16);
}

/* Arm CONTINUE (the side is in it while it plays, held by session_hold): with the joins closed, the game
   cleared or continues off, the side moves on to the name entry; else its step (start, countdown, accept,
   accept once the round is over). */
void continue_arm(ram_ptr<struct player> player)
{
	const uint8_t closed = joins_closed;
	cycles((closed != 0u) ? 22 : 24);
	if (closed != 0u)
	{
		session_next_arm(player);
		return;
	}
	const uint8_t cleared = game_cleared;
	cycles((cleared != 0u) ? 22 : 20);
	if (cleared != 0u)
	{
		session_next_arm(player);
		return;
	}
	const uint8_t enabled = continue_enable;
	cycles((enabled == 0u) ? 22 : 20);
	if (enabled == 0u)
	{
		session_next_arm(player);
		return;
	}
	const uint32_t step = player->session_step;
	const uint16_t offset = continue_arm_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case CONTINUE_START:
		continue_start(player);
		return;
	case CONTINUE_COUNTDOWN:
		continue_countdown(player);
		return;
	case CONTINUE_ACCEPT:
		continue_accept(player);
		return;
	case CONTINUE_ACCEPT_AFTER_ROUND:
		continue_accept_after_round(player);
		return;
	default:
		invalid_jump(continue_arm_table_ADDRESS + (int16_t)offset);
	}
}

/* Step CONTINUE_START: moves on, notes the credits and the side's pending continue, and starts the count. */
void continue_start(ram_ptr<struct player> player)
{
	player->session_step += 2u;
	player->continue_credits = credits;
	continue_pending |= shl32(1u, (int)(player->index & 7u));
	cycles(64);
	continue_count_set(player);
}

/* Sets the continue count to 9 and its frame timer (0x5A, 0x50 outside region 2), and shows it. */
void continue_count_set(ram_ptr<struct player> player)
{
	player->continue_counter = 9u;
	player->continue_timer = 0x5Au;
	const uint16_t board_region = region;
	cycles((board_region == 2u) ? 58 : 56);
	if (board_region != 2u)
	{
		player->continue_timer = 0x50u;
		cycles(16);
	}
	cycles(10);
	continue_count_show(player);
}

/* When the credits went up since the last check (compared signed, as the original does), notes them and
   restarts the count. */
void continue_credit_check(ram_ptr<struct player> player)
{
	const uint8_t now = credits;
	cycles((int8_t)now <= (int8_t)player->continue_credits ? 34 : 32);
	if ((int8_t)now <= (int8_t)player->continue_credits)
	{
		cycles(16);
		return;
	}
	player->continue_credits = now;
	cycles(22);
	continue_count_set(player);
}

/* Step CONTINUE_COUNTDOWN: a button speeds the count, new credits restart it, start takes the continue; every
   0x5A frames (0x50 outside region 2) the count goes down by one (BCD) and is shown, and past 0 the side moves
   to the name entry. */
void continue_countdown(ram_ptr<struct player> player)
{
	cycles(18);
	continue_count_speedup(player);
	cycles(18);
	continue_credit_check(player);
	cycles(18);
	continue_take(player);
	const uint16_t timer = player->continue_timer;
	player->continue_timer = timer - 1u;
	cycles((timer != 1u) ? 30 : 28);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	cycles((player->continue_counter == 0u) ? 22 : 20);
	if (player->continue_counter == 0u)
	{
		continue_pending &= ~shl32(1u, (int)(player->index & 7u));
		player->session_arm = session_arms::NAME_ENTRY;
		player->session_step = 0u;
		cycles(60);
		cycles(16);
		return;
	}
	player->continue_timer = 0x5Au;
	const uint16_t board_region = region;
	cycles((board_region == 2u) ? 42 : 40);
	if (board_region != 2u)
	{
		player->continue_timer = 0x50u;
		cycles(16);
	}
	const bool extend = false;    /* (the original clears X first: andi #$EF, ccr) */
	const uint32_t count = player->continue_counter;
	player->continue_counter = (count & ~0xFFu) | m68k_sbcd((uint8_t)count, 1u, extend);
	cycles(64);
	continue_count_show(player);
}

/* Steps CONTINUE_ACCEPT: the side continues: back into play with its saved character, held, its label. */
void continue_accept(ram_ptr<struct player> player)
{
	ending_select_1 = 1u;
	const uint8_t index = player->index;
	continue_pending &= ~shl32(1u, (int)(index & 7u));
	players_joining |= shl32(1u, (int)(index & 7u));
	players_in_play |= shl32(1u, (int)(index & 7u));
	player->restore_saved_char = 1u;
	player->session_hold = 2u;
	player->session_step = 0u;
	player->session_word = 0u;
	cycles(150);
	put_player_side_label(player);
}

/* Step CONTINUE_ACCEPT_AFTER_ROUND: the continue, once the round is no longer decided. */
void continue_accept_after_round(ram_ptr<struct player> player)
{
	const uint8_t decided = round_decided;
	cycles((decided == 0u) ? 22 : 20);
	if (decided == 0u)
	{
		continue_accept(player);
		return;
	}
	cycles(16);
}

/* Writes a sprite into both object RAM buffers (addr, and addr + 0x207050): its header (0xE000 or'ed into its
   first word), its tile and a zero word. */
void object_ram_sprite_put(uint32_t addr, uint32_t header, uint16_t tile)
{
	io_write32(addr, header);
	io_write16(addr, io_read16(addr) | 0xE000u);
	io_write16(addr + 4u, tile);
	io_write16(addr + 6u, 0u);
	addr += 0x207050u;
	io_write32(addr, header);
	io_write16(addr, io_read16(addr) | 0xE000u);
	io_write16(addr + 4u, tile);
	io_write16(addr + 6u, 0u);
}

/* Shows the continue count: the CONTINUE text (when missing) and label 0xC + side, and the count's digit as a
   sprite on the side's place; once the game is cleared, only the side's label. */
void continue_count_show(ram_ptr<struct player> player)
{
	const uint8_t cleared = game_cleared;
	cycles((cleared != 0u) ? 22 : 24);
	if (cleared != 0u)
	{
		put_player_side_label(player);
		return;
	}
	cycles(18);
	continue_label_check(player);
	uint32_t label = (uint8_t)(0xCu + player->index), ignored = 0, ignored_2 = 0;
	cycles(34);
	ignored_2 = put_list_override(label, ignored);
	uint32_t x = 0x68u;
	uint16_t y = 0xF0u;
	uint16_t sprite_offset = 0x30u;
	cycles((player->index == PLAYER_1) ? 46 : 44);
	if (player->index != PLAYER_1)
	{
		x = 0x168u;
		y = 0xF0u;
		sprite_offset = 0x68u;
		cycles(24);
	}
	cycles(18);
	const uint32_t header = sprite::header(x, y);
	const uint16_t tile = (uint16_t)(player->continue_counter - 0x7F80u);
	object_ram_sprite_put(0x708FB0u + sprite_offset, header, tile);
	cycles(182);
	objram_copy_req_post();
}

/* When the side's object words (0x709082, 0x7090CA for player 2) still hold the longword at 0x9750 (0x9754),
   puts the CONTINUE text 0x80 plus twice the side's index. */
void continue_label_check(ram_ptr<struct player> player)
{
	uint32_t words = 0x709082u;
	uint32_t expected = 0x9750u;
	cycles((player->index == PLAYER_1) ? 42 : 40);
	if (player->index != PLAYER_1)
	{
		words = 0x7090CAu;
		expected = 0x9754u;
		cycles(20);
	}
	const uint32_t want = DATA32(expected);
	const uint32_t have = io_read32(words);
	cycles((want != have) ? 36 : 34);
	if (want != have)
	{
		cycles(16);
		return;
	}
	const uint16_t text = (uint8_t)(0x80u + player->index + player->index);
	cycles(42);
	put_bank_override = 0xE000u;
	cycles(26);
	sprite::text_put(text);
}

/* On the side's start button with credits (or free play), takes the continue: counts it, eases the difficulty,
   takes a credit (BCD, without free play), scores it for both sides' indexes and the add-on's counters, moves
   on to accept it (once the round is over when it is decided) and shows the side's label. */
void continue_take(ram_ptr<struct player> player)
{
	cycles(18);
	const bool refused = session_join_if_credit(player);
	cycles(refused ? 10 : 8);
	if (refused)
	{
		cycles(16);
		return;
	}
	continue_count++;
	cycles(34);
	continue_difficulty_ease();
	const uint8_t free = free_play;
	cycles((free != 0u) ? 22 : 20);
	if (free == 0u)
	{
		const bool extend = false;    /* (the original clears X first: andi #$EF, ccr) */
		credits = m68k_sbcd(credits, 1u, extend);
		cycles(54);
	}
	const uint8_t opponent_index = player->index ^ 1u;
	cycles(38);
	add_score(opponent_index);
	cycles(30);
	add_score(player->index);
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon != 0u)
	{
		uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;
		cycles(24);
		addon_counters_producer(1u, ignored, ignored_2, ignored_3, ignored_4);
	}
	player->session_step = CONTINUE_ACCEPT;
	const uint8_t decided = round_decided;
	cycles((decided == 0u) ? 38 : 36);
	if (decided != 0u)
	{
		player->session_step = CONTINUE_ACCEPT_AFTER_ROUND;
		cycles(16);
	}
	player->continue_timer = 2u;
	cycles(26);
	put_player_side_label(player);
}

/* Below 7, a newly pressed button ends the count's current second at once (its timer to 1). */
void continue_count_speedup(ram_ptr<struct player> player)
{
	cycles((player->continue_counter >= 7u) ? 26 : 24);
	if (player->continue_counter >= 7u)
	{
		cycles(16);
		return;
	}
	uint32_t pressed = p1_input_prev;
	pressed = (uint16_t)~pressed;
	pressed &= p1_input;
	cycles((player->index == PLAYER_1) ? 50 : 48);
	if (player->index != PLAYER_1)
	{
		pressed = p2_input_prev;
		pressed = (uint16_t)~pressed;
		pressed &= p2_input;
		cycles(28);
	}
	const uint16_t buttons = pressed & 0x770u;
	cycles((buttons == 0u) ? 18 : 16);
	if (buttons != 0u)
	{
		player->continue_timer = 1u;
		cycles(16);
	}
	cycles(16);
}

/* True (refused) without free play and credits; else session_start_button_check's answer. */
bool session_join_if_credit(ram_ptr<struct player> player)
{
	const uint8_t free = free_play;
	cycles((free != 0u) ? 22 : 20);
	if (free == 0u)
	{
		const uint8_t have = credits;
		cycles((have == 0u) ? 22 : 20);
		if (have == 0u)
		{
			cycles(16);
			return true;
		}
	}
	return session_start_button_check(player);
}

/* True unless the side's start button (panel bit 4, 5 for player 2) is down. */
bool session_start_button_check(ram_ptr<struct player> player)
{
	uint8_t bit = 4u;
	cycles((player->index == PLAYER_1) ? 26 : 24);
	if (player->index != PLAYER_1)
	{
		bit = 5u;
		cycles(4);
	}
	const uint8_t panel = (uint8_t)(panel_state >> 24u);
	const bool released = (panel & shl32(1u, (int)bit)) == 0u;
	cycles(released ? 28 : 26);
	if (!released)
		cycles(4);
	cycles(16);
	return released;
}

/* Arm NAME_ENTRY (reached when the continue count runs out): while an ending is pending, only the side's
   label; else its step (start, then the entry's frames). */
void name_entry_arm(ram_ptr<struct player> player)
{
	const uint8_t ending = ending_pending;
	cycles((ending == 0u) ? 22 : 20);
	if (ending != 0u)
	{
		cycles(10);
		put_player_side_label(player);
		return;
	}
	const uint8_t step = player->session_step;
	const uint16_t offset = name_entry_arm_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case NAME_ENTRY_START:
		name_entry_start(player);
		return;
	case NAME_ENTRY_STEP:
		name_entry_step(player);
		return;
	default:
		invalid_jump(name_entry_arm_table_ADDRESS + (int16_t)offset);
	}
}

/* Step NAME_ENTRY_START: moves on, the side's label, the entry's cursor, timers (0xE10, idle 0x2D0) and blank
   name, and its rank; off the table (rank 5) the side moves on to the game over with its score cleared. */
void name_entry_start(ram_ptr<struct player> player)
{
	player->session_step += 2u;
	cycles(34);
	put_player_side_label(player);
	player->name_entry_slot = 0u;
	player->name_entry_char = 0u;
	player->name_entry_repeat = 0u;
	player->name_entry_name = NAME_BLANK;
	player->name_entry_timer = 0xE10u;
	player->name_entry_idle = 0x2D0u;
	cycles(114);
	const uint32_t rank = high_score_rank_find(player);
	cycles((rank >= 5u) ? 18 : 16);
	if (rank < 5u)
	{
		player->name_entry_rank = rank;
		cycles(26);
		name_entry_rank_text(player);
		return;
	}
	player->session_arm += 2u;
	player->session_step = 0u;
	player->score = 0u;
	player->name_entry_name = NAME_BLANK;
	cycles(96);
}

/* Step NAME_ENTRY_STEP: the cursor, the letters, the rank and the idle timer; until the side's start button or
   the timer's end, draws the entry; then moves on to the game over and enters the name in the high score table
   ("CAP " for a blank one or "SEX "; else with the cursor's letter in its slot), and clears the score. */
void name_entry_step(ram_ptr<struct player> player)
{
	cycles(18);
	name_entry_cursor_move(player);
	cycles(18);
	name_entry_letter_take(player);
	cycles(18);
	name_entry_rank_refresh(player);
	cycles(18);
	name_entry_idle_step(player);
	const uint8_t pressed = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u);
	uint8_t start = 0x10u;
	cycles((player->index == PLAYER_1) ? 58 : 56);
	if (player->index != PLAYER_1)
	{
		start = 0x20u;
		cycles(8);
	}
	const uint8_t start_pressed = pressed & start;
	cycles((start_pressed != 0u) ? 14 : 12);
	if (start_pressed == 0u)
	{
		const uint16_t timer = player->name_entry_timer;
		player->name_entry_timer = timer - 1u;
		cycles((timer == 1u) ? 26 : 24);
		if (timer != 1u)
		{
			cycles(18);
			name_entry_draw(player);
			cycles(16);
			return;
		}
	}
	player->session_arm += 2u;
	player->session_step = 0u;
	player->session_word &= 0xFFu;
	bool replace = player->name_entry_name == 0x53455820u;    /* "SEX " */
	cycles(replace ? 82 : 80);
	if (!replace)
	{
		cycles((player->name_entry_name != NAME_BLANK) ? 34 : 32);
		replace = player->name_entry_name == NAME_BLANK;
		if (!replace)
		{
			cycles((player->name_entry_char >= NAME_CHAR_BACK) ? 26 : 24);
			if (player->name_entry_char < NAME_CHAR_BACK)
			{
				/* the cursor's letter into its slot of name_entry_name (at +0x3E8): after the test above */
				mem_write8(address_of(player) + 0x3E8u + player->name_entry_slot, name_entry_data[player->name_entry_char]);
				cycles(72);
			}
		}
	}
	if (replace)
	{
		player->name_entry_name = 0x43415020u;    /* "CAP " */
		cycles(34);
	}
	cycles(18);
	high_score_insert(player);
	player->score = 0u;
	player->name_entry_name = NAME_BLANK;
	cycles(64);
}

/* Any input held resets the entry's idle timer (0x12C); else it counts down, and at its end ends the entry
   (its timer to 1). */
void name_entry_idle_step(ram_ptr<struct player> player)
{
	uint16_t pressed = 0, held = 0;

	cycles(18);
	player_input_read(player, pressed, held);
	cycles((held != 0u) ? 14 : 12);
	if (held != 0u)
	{
		player->name_entry_idle = 0x12Cu;
		cycles(32);
		return;
	}
	const uint16_t idle = player->name_entry_idle;
	player->name_entry_idle = idle - 1u;
	cycles((idle != 1u) ? 26 : 24);
	if (idle == 1u)
	{
		player->name_entry_timer = 1u;
		cycles(16);
	}
	cycles(16);
}

/* Counts the held stick's repeat: true on its first frame, its twentieth and every sixth after. */
bool name_entry_repeat_due(ram_ptr<struct player> player)
{
	player->name_entry_repeat++;
	cycles((player->name_entry_repeat == 1u) ? 42 : 40);
	if (player->name_entry_repeat != 1u)
	{
		cycles((player->name_entry_repeat != 0x14u) ? 26 : 24);
		if (player->name_entry_repeat != 0x14u)
		{
			cycles(16);
			return false;
		}
		player->name_entry_repeat = 0xEu;
		cycles(16);
	}
	return true;
}

/* Moves the entry's letter by the stick held (left: back, right: on, with their repeat; round the 0x1E
   letters); in the slot past the third, between the back and end marks. */
void name_entry_cursor_move(ram_ptr<struct player> player)
{
	uint16_t pressed = 0, held = 0;

	cycles(18);
	player_input_read(player, pressed, held);
	cycles((held == 0u) ? 14 : 16);
	if (held == 0u)
	{
		player->name_entry_repeat = 0u;
		cycles(32);
		return;
	}
	cycles((held & 2u) != 0u ? 20 : 22);
	if ((held & 2u) != 0u)
	{
		if (!name_entry_repeat_due(player))
			return;
		cycles((player->name_entry_slot == 3u) ? 26 : 28);
		if (player->name_entry_slot == 3u)
		{
			player->name_entry_char ^= 1u;
			cycles(36);
			return;
		}
		const uint8_t letter = player->name_entry_char - 1u;
		player->name_entry_char = letter;
		cycles((int8_t)letter >= 0 ? 26 : 28);
		if ((int8_t)letter >= 0)
		{
			cycles(16);
			return;
		}
		player->name_entry_char = NAME_CHAR_END;
		cycles(32);
		return;
	}
	cycles((held & 1u) != 0u ? 20 : 22);
	if ((held & 1u) == 0u)
	{
		cycles(10);
		player->name_entry_repeat = 0u;
		cycles(32);
		return;
	}
	if (!name_entry_repeat_due(player))
		return;
	cycles((player->name_entry_slot == 3u) ? 26 : 24);
	if (player->name_entry_slot == 3u)
	{
		player->name_entry_char ^= 1u;
		cycles(36);
		return;
	}
	player->name_entry_char++;
	cycles((player->name_entry_char < 0x1Eu) ? 42 : 40);
	if (player->name_entry_char < 0x1Eu)
	{
		cycles(16);
		return;
	}
	player->name_entry_char = 0u;
	cycles(16);
	cycles(16);
}

/* A button pressed takes the letter into the name and moves to the next slot (to the end mark after the
   third); on the back mark, back a slot, blanking it; on the end mark, ends the entry (its timer to 1). */
void name_entry_letter_take(ram_ptr<struct player> player)
{
	uint16_t pressed = 0, held = 0;

	cycles(18);
	player_input_read(player, pressed, held);
	const uint16_t buttons = pressed & 0x770u;
	cycles((buttons == 0u) ? 18 : 20);
	if (buttons == 0u)
	{
		cycles(16);
		return;
	}
	cycles((player->name_entry_char == NAME_CHAR_BACK) ? 26 : 28);
	if (player->name_entry_char == NAME_CHAR_BACK)
	{
		/* (draws the letter before the mark in the slot it leaves) */
		player->name_entry_char = 0x1Bu;
		cycles(34);
		name_entry_draw(player);
		player->name_entry_char = NAME_CHAR_BACK;
		const uint8_t slot = player->name_entry_slot - 1u;
		player->name_entry_slot = slot;
		cycles((int8_t)slot >= 0 ? 42 : 40);
		if ((int8_t)slot < 0)
		{
			player->name_entry_slot = 0u;
			cycles(16);
		}
		mem_write8(address_of(player) + 0x3E8u + player->name_entry_slot, 0x20u);
		cycles(58);
		return;
	}
	cycles((player->name_entry_char == NAME_CHAR_END) ? 26 : 28);
	if (player->name_entry_char == NAME_CHAR_END)
	{
		player->name_entry_timer = 1u;
		cycles(16);
		name_entry_draw(player);
		return;
	}
	cycles(18);
	name_entry_draw(player);
	mem_write8(address_of(player) + 0x3E8u + player->name_entry_slot, name_entry_data[player->name_entry_char]);
	player->name_entry_slot++;
	cycles((player->name_entry_slot != 3u) ? 114 : 116);
	if (player->name_entry_slot == 3u)
	{
		player->name_entry_char = NAME_CHAR_END;
		cycles(16);
	}
	cycles(16);
}

/* Draws the entry's letter in its slot as a sprite (0xC apart, from x 0x24, 0x108 further for player 2): lit
   while a button or left or right is held, else blinking by bit 0x10 of the entry's timer. */
void name_entry_draw(ram_ptr<struct player> player)
{
	uint32_t sprite = 0x708FC8u;
	cycles((player->index == PLAYER_1) ? 34 : 32);
	if (player->index != PLAYER_1)
	{
		sprite = 0x709000u;
		cycles(12);
	}
	uint16_t offset = 0u;
	uint32_t x = 0x24u;
	const uint16_t slot = player->name_entry_slot;
	uint16_t count = slot;
	uint16_t left = 0;
	cycles(32);
	do
	{
		offset += 0xCu;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	x = (uint16_t)(x + offset);
	sprite += (uint16_t)((uint32_t)slot << 3);
	cycles((player->index == PLAYER_1) ? 58 : 56);
	if (player->index != PLAYER_1)
	{
		x = (uint16_t)(x + 0x108u);
		cycles(8);
	}
	cycles(18);
	const uint32_t header = sprite::header(x, 0xF0u);
	uint16_t pressed = 0, held = 0;
	cycles(18);
	player_input_read(player, pressed, held);
	const uint16_t steering = held & 0x773u;
	cycles((steering != 0u) ? 18 : 16);
	if (steering != 0u)
	{
		object_ram_sprite_put(sprite, header, (uint16_t)(name_entry_data[player->name_entry_char] - 0x7F80u));
		cycles(200);
		objram_copy_req_post();
		return;
	}
	const uint8_t timer = (uint8_t)player->name_entry_timer;
	cycles((timer & 0x10u) != 0u ? 32 : 30);
	if ((timer & 0x10u) != 0u)
	{
		object_ram_sprite_put(sprite, header, (uint16_t)(name_entry_data[player->name_entry_char] - 0x7F80u));
		cycles(200);
		objram_copy_req_post();
		return;
	}
	io_write32(sprite, 0u);
	io_write32(sprite + 4u, 0u);
	sprite += 0x207050u;
	io_write32(sprite, 0u);
	io_write32(sprite + 4u, 0u);
	cycles(122);
	objram_copy_req_post();
}

/* Shows the rank's text (twice the rank plus 3, plus the side). */
void name_entry_rank_text(ram_ptr<struct player> player)
{
	uint16_t text = (uint16_t)(player->name_entry_rank * 2u + 3u);
	text = (uint16_t)((text & ~0xFFu) | (uint8_t)(text + player->index));
	cycles(42);
	put_bank_override = 0xE000u;
	cycles(26);
	sprite::text_put(text);
}

/* Works out the score's rank again (at most 5) and shows it. */
void name_entry_rank_refresh(ram_ptr<struct player> player)
{
	cycles(18);
	uint32_t rank = high_score_rank_find(player);
	cycles((rank < 5u) ? 18 : 16);
	if (rank >= 5u)
	{
		rank = 5u;
		cycles(4);
	}
	player->name_entry_rank = rank;
	cycles(22);
	name_entry_rank_text(player);
}

/* The rank of the side's score among the high score table's five (from the lowest, at 0xFFD6C2, up) and the
   other side's score, from 0; 5 and on: off the table. */
uint32_t high_score_rank_find(ram_ptr<struct player> player)
{
	uint32_t count = 4u;
	uint32_t entry = 0xFFFFD6C2u;
	uint16_t left = 0;

	const uint32_t score = player->score;
	cycles(28);
	do
	{
		const uint32_t entry_score = mem_read32(entry);
		cycles((score < entry_score) ? 28 : 26);
		if (score < entry_score)
			break;
		left = count - 1u;
		count = left;
		entry -= 8u;
		cycles((left != 0xFFFFu) ? 26 : 30);
	} while (left != 0xFFFFu);
	ram_ptr<struct player> other = pointer_to(0xFFFF844Eu);
	cycles((player->index != PLAYER_1) ? 30 : 28);
	if (player->index == PLAYER_1)
	{
		other = pointer_to(0xFFFF884Eu);
		cycles(8);
	}
	const uint32_t other_score = other->score;
	cycles((other_score <= score) ? 28 : 26);
	if (score < other_score)
	{
		count = (uint16_t)(count + 1u);
		cycles(4);
	}
	count = (uint16_t)(count + 1u);
	cycles(20);
	return count;
}

/* Enters the side's score and name in the high score table: as its sixth entry (hiscore_new_score/_name),
   swapped up past each entry it is not below. */
void high_score_insert(ram_ptr<struct player> player)
{
	hiscore_new_score = player->score;
	hiscore_new_name = player->name_entry_name;
	uint16_t count = 4u;
	uint16_t left = 0;
	uint32_t entry = hiscore_new_score_ADDRESS | 0xFF000000u;
	cycles(68);
	do
	{
		const uint32_t above = entry - 8u;
		const uint32_t above_score = mem_read32(above);
		const uint32_t entry_score = mem_read32(entry);
		cycles((entry_score < above_score) ? 64 : 62);
		if (above_score <= entry_score)
		{
			uint32_t swap = mem_read32(entry);
			mem_write32(entry, mem_read32(above));
			mem_write32(above, swap);
			swap = mem_read32(entry + 4u);
			mem_write32(entry + 4u, mem_read32(above + 4u));
			mem_write32(above + 4u, swap);
			cycles(120);
		}
		left = count - 1u;
		count = left;
		entry -= 8u;
		cycles((left != 0xFFFFu) ? 26 : 30);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* The side's input: newly pressed since the last frame (p_pressed) and held (p_held). */
void player_input_read(ram_ptr<struct player> player, uint16_t &p_pressed, uint16_t &p_held)
{
	cycles((player->index != PLAYER_1) ? 22 : 20);
	if (player->index != PLAYER_1)
	{
		p_held = p2_input;
		p_pressed = ~p2_input_prev & p2_input;
		cycles(56);
		return;
	}
	p_held = p1_input;
	p_pressed = ~p1_input_prev & p1_input;
	cycles(56);
}

/* Arm GAME_OVER: with the joins open and the game not cleared, its step (show, count down); else the side
   leaves play. */
void game_over_arm(ram_ptr<struct player> player)
{
	const uint8_t closed = joins_closed;
	cycles((closed != 0u) ? 22 : 24);
	if (closed == 0u)
	{
		const uint8_t cleared = game_cleared;
		cycles((cleared != 0u) ? 22 : 20);
		if (cleared == 0u)
		{
			const uint8_t step = player->session_step;
			const uint16_t offset = game_over_arm_table[step / 2u];
			cycles(40);
			switch (step)
			{
			case GAME_OVER_START:
				game_over_start(player);
				return;
			case GAME_OVER_COUNTDOWN:
				game_over_countdown(player);
				return;
			default:
				invalid_jump(game_over_arm_table_ADDRESS + (int16_t)offset);
			}
		}
	}
	session_leave(player);
}

/* Step GAME_OVER_START: moves on and shows the side's game over label (8 + side) for 0x80 frames. */
void game_over_start(ram_ptr<struct player> player)
{
	player->session_step += 2u;
	player->continue_counter = 0x80u;
	const uint32_t label = (uint8_t)(8u + player->index);
	cycles(58);
	label_put(label, player);
}

/* Step GAME_OVER_COUNTDOWN: counts the game over down, then the side's label, out of play, the idle arm. */
void game_over_countdown(ram_ptr<struct player> player)
{
	const uint16_t count = player->continue_counter;
	player->continue_counter = count - 1u;
	cycles((count != 1u) ? 26 : 24);
	if (count == 1u)
	{
		cycles(18);
		put_player_side_label(player);
		players_in_play &= ~shl32(1u, (int)(player->index & 7u));
		player->session_arm = session_arms::IDLE;
		player->session_step = 0u;
		cycles(44);
	}
	cycles(16);
}

} // namespace
