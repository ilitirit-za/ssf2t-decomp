/**
 *    Name:        table.cpp
 *    Description: the code the board runs by address (the vectors' handlers), the reset entry, and the tables the game loads by name
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* the registers the program keeps in memory (game.h) */
uint32_t sound_saved_d1 = 0u, sound_saved_d2 = 0u, sound_saved_d3 = 0u, sound_saved_d5 = 0u, sound_saved_a4 = 0u;

/* How call_code() runs task_8_entry from a slot that holds its address: with 0 for what it takes, and
   what it hands back dropped. */
static void call_006978(void)
{
	task_8_entry(0);
}

/* How call_code() runs scene_teardown_task from a slot that holds its address: with 0 for what it takes,
   and what it hands back dropped. */
static void call_00916A(void)
{
	scene_teardown_task(0, 0, 0);
}

/* How call_code() runs match_scene_task from a slot that holds its address: with 0 for what it takes,
   and what it hands back dropped. */
static void call_009C46(void)
{
	match_scene::task(0, 0, 0, 0);
}

/* How call_code() runs match_scene_task_b from a slot that holds its address: with 0 for what it takes,
   and what it hands back dropped. */
static void call_009D92(void)
{
	match_scene::task_b(0, 0, 0, 0);
}

/* How call_code() runs start_screen_task from a slot that holds its address: with 0 for what it takes,
   and what it hands back dropped. */
static void call_00A852(void)
{
	start_screen_task(0);
}

/* How call_code() runs game_task from a slot that holds its address: with 0 for what it takes, and what
   it hands back dropped. */
static void call_00D60C(void)
{
	game_task(0, 0, 0, 0);
}

/* How call_code() runs game_task_linked from a slot that holds its address: with 0 for what it takes,
   and what it hands back dropped. */
static void call_010EFE(void)
{
	game_task_linked(0, 0, 0, 0);
}

/* How call_code() runs game_task_linked_b from a slot that holds its address: with 0 for what it takes,
   and what it hands back dropped. */
static void call_01398A(void)
{
	game_task_linked_b(0, 0, 0, 0);
}

/* How call_code() runs test_menu_task from a slot that holds its address: with 0 for what it takes, and
   what it hands back dropped. */
static void call_0CE510(void)
{
	test_menu::task(0, 0, 0, 0);
}

/* the handlers of the vectors (the reset, the exceptions, the interrupts), by address */
const game_code_entry game_code[] =
{
	{ 0x000332u, reset },
	{ 0x000A08u, task_yield_svc },
	{ 0x000A4Cu, task_wake_svc },
	{ 0x000ADEu, task_exit_free_svc },
	{ 0x000DE2u, kernel_service_task },
	{ 0x000EB2u, worker_task_dispatch },
	{ 0x00197Cu, irq2_handler },
	{ 0x0019EAu, irq4_handler },
	{ 0x0019FEu, irq6_handler },
	{ 0x005EB8u, scene_part_dispatch },
	{ 0x00635Eu, blink_task },
	{ 0x0063C8u, task_e_entry },
	{ 0x006478u, hud::dispatch },
	{ 0x006978u, call_006978 },
	{ 0x0071C0u, task_1_entry },
	{ 0x0072A4u, task_5_entry },
	{ 0x0073A0u, task_7_entry },
	{ 0x007DE0u, task_a_entry },
	{ 0x007E04u, task_9_entry },
	{ 0x007F70u, task_b_entry },
	{ 0x007F94u, task_6_entry },
	{ 0x0080ACu, task_d_entry },
	{ 0x0080D0u, task_c_entry },
	{ 0x008F9Cu, boot_scene::task },
	{ 0x00916Au, call_00916A },
	{ 0x00932Cu, player_session_task },
	{ 0x009C46u, call_009C46 },
	{ 0x009D92u, call_009D92 },
	{ 0x00A852u, call_00A852 },
	{ 0x00D60Cu, call_00D60C },
	{ 0x010EFEu, call_010EFE },
	{ 0x01398Au, call_01398A },
	{ 0x0CE510u, call_0CE510 },
	{ 0x0E7DC0u, session_script_task_entry },
};

const size_t game_code_count = 34;

/* the code at the reset vector */
void game_entry(void)
{
	reset();
}

const void *ram_test_range_data_data;
const void *boot_ram_pattern_test_data_data;
const void *score_table_init_data_data;
const void *boot_palette_load_data_data;
const void *boot_palette_load_data_2_data;
const void *boot_palette_load_data_3_data;
const void *boot_palette_load_data_4_data;
const void *boot_palette_load_data_5_data;
const void *boot_palette_load_data_6_data;
const void *boot_palette_load_data_7_data;
const void *boot_palette_load_data_8_data;
const void *task_entry_table_data;
const void *dynamic_task0_jump_table_data;
const void *worker_layer_ctrl_set_data_data;
const void *scroll1_column_fill_data_data;
const void *frame_video_regs_dispatch_table_data;
const void *frame_video_regs_dispatch_table_2_data;
const void *raster_dispatch_table_data;
const void *raster_dispatch_table_2_data;
const void *stage_gfx_word_set_data_data;
const void *test_screens_session_script_region_offsets_as_code_data_data;
const void *direction_to_angle_data_data;
const void *motion_direction_to_angle_data_data;
const void *obj_class_dispatch_table_data;
const void *obj4_queue_table_data;
const void *obj6_queue_table_data;
const void *obj8_queue_table_data;
const void *sound_pan_from_screen_x_data_data;
const void *stage_pool_objects_alloc_table_data;
const void *pick_computer_colour_data_data;
const void *set_strength_level_data_data;
const void *owned_object_busy_test_data_data;
const void *opponent_block_check_table_data;
const void *mash_rate_opponent_data_data;
const void *mash_rate_self_data_data;
const void *tile_anim_geometry_table_data;
const void *tile_anim_geometry_table_2_data;
const void *tile_anim_geometry_table_3_data;
const void *tile_anim_geometry_table_4_data;
const void *difficulty_add_by_presses_data_data;
const void *continue_difficulty_ease_data_data;
const void *game_match_round_advance_data_data;
const void *difficulty_add_by_count_8dd8_data_data;
const void *difficulty_random_drop_data_data;
const void *scene_part_dispatch_table_data;
const void *blink_task_draw_table_data;
const void *hud_dispatch_table_data;
const void *add_score_data_data;
const void *text_score_add_score_data_data;
const void *add_score_data_2_data;
const void *add_score_data_3_data;
const void *sound_req_d5_if_akuma_data_data;
const void *obj8_type33_sub_state_start_data_data;
const void *object_text_words_step_data_data;
const void *object_text_bytes_put_and_exit_data_data;
const void *test_menu_coinage_option_step_data_2_data;
const void *match_scene_task_data_data;
const void *resync_banks_table_data;
const void *addon_counters_cap_20_table_data;
const void *addon_counters_cap_40_table_data;
const void *addon_counters_cap_28_table_data;
const void *addon_counters_cap_30_table_data;
const void *vote_counter_row_table_data;
const void *boot_scene_task_table_data;
const void *boot_scene_warning_show_task_entry_data;
const void *boot_scene_region_text_show_task_entry_data;
const void *scene_teardown_task_table_data;
const void *player_session_dispatch_table_data;
const void *session_idle_arm_table_data;
const void *session_join_arm_table_data;
const void *continue_arm_table_data;
const void *name_entry_arm_table_data;
const void *name_entry_data_data;
const void *game_over_arm_table_data;
const void *match_scene_frame_loop_table_data;
const void *match_scene_worker_pause_table_data;
const void *match_scene_link_handshake_table_data;
const void *match_scene_link_handshake_table_2_data;
const void *match_scene_worker_wait_announce_table_data;
const void *match_scene_stage_reload_table_data;
const void *match_scene_stage_reload_sound_table_data;
const void *match_scene_ranking_table_data;
const void *start_screen_task_table_data;
const void *start_screen_credits_text_post_data_data;
const void *start_screen_credits_text_post_task_entry_data;
const void *match_scene_fight_table_data;
const void *match_scene_fight_table_2_data;
const void *match_scene_fight_table_3_data;
const void *match_scene_fight_table_4_data;
const void *match_scene_demo_table_data;
const void *match_scene_demo_start_table_data;
const void *match_scene_step_6_substep_0_gamestate_0_demo_ladder_entry_data;
const void *match_scene_demo_reset_data_data;
const void *match_scene_demo_fight_table_data;
const void *match_scene_demo_fight_load_table_data;
const void *match_scene_challenger_table_data;
const void *match_scene_challenger_match_table_data;
const void *match_scene_versus_screen_table_data;
const void *match_scene_demo_table_2_data;
const void *match_scene_linked_demo_table_data;
const void *match_scene_linked_demo_fight_load_table_data;
const void *match_scene_linked_results_table_data;
const void *match_scene_linked_results_worker_table_data;
const void *match_scene_linked_winner_table_data;
const void *match_scene_linked_winner_exchange_table_data;
const void *match_scene_linked_winner_exchange_table_2_data;
const void *match_scene_linked_winner_next_table_data;
const void *game_scene_step_table_data;
const void *game_scene_play_table_data;
const void *game_match_table_data;
const void *game_match_stage_intro_table_data;
const void *game_match_round_result_table_data;
const void *game_match_versus_over_table_data;
const void *game_match_over_table_data;
const void *game_match_over_continue_data_data;
const void *game_stage_music_post_data_data;
const void *game_over_screen_table_data;
const void *game_challenger_table_data;
const void *select_dispatch_table_data;
const void *select_join_dispatch_table_data;
const void *select_akuma_code_table_data;
const void *select_choose_by_button_data_data;
const void *select_post_dispatch_table_data;
const void *select_cursor_from_character_data_data;
const void *select_character_from_cursor_data_data;
const void *game_match_start_table_data;
const void *game_match_start_show_table_data;
const void *game_match_start_leave_table_data;
const void *game_match_versus_screen_table_data;
const void *game_round_open_table_data;
const void *frame_step_dispatch_table_data;
const void *round_end_step_dispatch_table_data;
const void *round_timer_mode_dispatch_table_data;
const void *life_bars_gate_data_data;
const void *super_meter_state_dispatch_table_data;
const void *super_hud_phase_hold_data_data;
const void *super_gauge_tile_record_data_data;
const void *frame_phase_lookup_data_data;
const void *super_text_offset_data_data;
const void *super_bars_p1_gate_data_data;
const void *game_linked_scene_step_table_data;
const void *game_linked_scene_run_table_data;
const void *linked_fight_scene_table_data;
const void *linked_fight_stage_setup_table_data;
const void *linked_fight_round_setup_table_data;
const void *match_scene_second_handshake_table_data;
const void *match_scene_second_handshake_table_2_data;
const void *linked_result_scene_table_data;
const void *game_linked_scene_step_2_substep_4_gamestate_0_table_data;
const void *game_linked_scene_step_2_substep_4_gamestate_2_table_data;
const void *linked_winner_screen_sync_table_data;
const void *linked_winner_boards_sync_data_data;
const void *game_linked_scene_step_2_substep_4_gamestate_4_table_data;
const void *linked_slots_screen_sync_table_data;
const void *game_linked_scene_step_2_substep_4_gamestate_6_table_data;
const void *linked_last_match_setup_data_data;
const void *game_linked_scene_step_2_substep_4_gamestate_6_b0_screen_y_data;
const void *linked_player1_place_data_data;
const void *linked_select_scene_table_data;
const void *linked_select_screen_table_data;
const void *linked_choices_exchange_table_data;
const void *linked_choices_exchange_step_table_data;
const void *linked_choices_exchange_step_table_2_data;
const void *linked_select_step_table_data;
const void *linked_select_step_p_d0_table_data;
const void *character_to_cursor_map_data_data;
const void *linked_cursor_move_step_data_data;
const void *linked_after_match_table_data;
const void *linked_after_match_worker_table_data;
const void *linked_versus_screen_table_data;
const void *linked_versus_sync_table_data;
const void *linked_versus_sync_table_2_data;
const void *linked_next_fight_worker_table_data;
const void *linked_after_match_end_worker_table_data;
const void *linked_scores_xfer_step_table_data;
const void *linked_scores_xfer_step_xfer_step_table_data;
const void *game_linked_b_scene_step_table_data;
const void *game_linked_b_scene_run_table_data;
const void *game_linked_b_match_table_data;
const void *game_linked_b_match_stage_intro_table_data;
const void *game_linked_b_match_round_result_table_data;
const void *game_linked_b_select_table_data;
const void *game_linked_b_select_setup_table_data;
const void *game_linked_b_select_exchange_table_data;
const void *game_linked_b_exchange_table_data;
const void *game_linked_b_exchange_table_2_data;
const void *linked_b_select_step_table_data;
const void *linked_b_select_step_p_d0_table_data;
const void *linked_b_cursor_move_step_character_to_cursor_map_data_data;
const void *linked_b_cursor_move_step_data_data;
const void *game_linked_b_match_over_table_data;
const void *game_linked_b_over_ladder_table_data;
const void *game_linked_b_over_screen_table_data;
const void *linked_b_scores_xfer_step_table_data;
const void *linked_b_scores_xfer_step_xfer_step_table_data;
const void *game_linked_b_over_next_table_data;
const void *game_linked_b_over_end_table_data;
const void *select_cursor_gate_table_data;
const void *select_cell_moves_00_table_data;
const void *select_cell_moves_01_table_data;
const void *select_cell_moves_02_table_data;
const void *select_cell_moves_03_table_data;
const void *select_cell_moves_04_table_data;
const void *select_cell_moves_05_table_data;
const void *select_cell_moves_06_table_data;
const void *select_cell_moves_07_table_data;
const void *select_cell_moves_08_table_data;
const void *select_cell_moves_09_table_data;
const void *select_cell_moves_0a_table_data;
const void *select_cell_moves_0b_table_data;
const void *select_cell_moves_0c_table_data;
const void *select_cell_moves_0d_table_data;
const void *select_cell_moves_0e_table_data;
const void *select_cell_moves_0f_table_data;
const void *ending_script_select_data_data;
const void *ending_driver_table_data;
const void *char_dispatch_a_script_data;
const void *ending_driver_steps_b_table_data;
const void *ending_ryu_steps_table_data;
const void *ending_first_scene_steps_table_data;
const void *ending_ryu_steps_b2_table_data;
const void *ending_ryu_steps_b2_c0_table_data;
const void *ending_scene_arm_timeout_game_timer_d_data;
const void *ending_ryu_steps_b2_c2_table_data;
const void *ending_ryu_steps_b2_c4_table_data;
const void *ending_scene_row_scroll_arm_game_timer_d_data;
const void *ending_ryu_steps_b2_c6_table_data;
const void *ending_honda_steps_table_data;
const void *ending_honda_steps_b0_table_data;
const void *ending_honda_steps_b2_table_data;
const void *ending_honda_steps_b2_c0_table_data;
const void *ending_honda_steps_b2_c2_table_data;
const void *ending_honda_steps_b2_c4_table_data;
const void *ending_guile_steps_table_data;
const void *ending_guile_steps_b0_table_data;
const void *ending_guile_steps_b2_table_data;
const void *ending_guile_steps_b2_c0_table_data;
const void *ending_guile_steps_b2_c2_table_data;
const void *ending_guile_steps_b2_c4_table_data;
const void *ending_ken_steps_table_data;
const void *ending_ken_steps_b0_table_data;
const void *ending_ken_steps_b2_table_data;
const void *ending_ken_steps_b2_ca_table_data;
const void *ending_dhalsim_steps_table_data;
const void *ending_dhalsim_steps_b0_table_data;
const void *ending_dhalsim_steps_b2_table_data;
const void *ending_dhalsim_steps_b2_c0_table_data;
const void *ending_dhalsim_steps_b2_c2_table_data;
const void *ending_dhalsim_steps_b2_c4_table_data;
const void *ending_dhalsim_steps_b2_c6_table_data;
const void *ending_chun_steps_table_data;
const void *ending_chun_steps_b0_table_data;
const void *ending_chun_steps_b2_table_data;
const void *ending_chun_steps_b2_c0_table_data;
const void *ending_chun_steps_b2_c2_table_data;
const void *ending_chun_steps_b2_c2_d0_table_data;
const void *ending_chun_steps_b2_c2_d2_table_data;
const void *ending_chun_steps_b2_c2_d4_table_data;
const void *ending_blanka_steps_table_data;
const void *ending_blanka_steps_b0_table_data;
const void *ending_blanka_steps_b2_table_data;
const void *ending_blanka_steps_b2_c0_table_data;
const void *ending_blanka_steps_b2_c2_table_data;
const void *ending_blanka_steps_b2_c4_table_data;
const void *ending_zangief_steps_table_data;
const void *ending_zangief_steps_b0_table_data;
const void *ending_zangief_steps_b2_table_data;
const void *ending_zangief_steps_b2_c0_table_data;
const void *ending_zangief_steps_b2_c2_table_data;
const void *ending_zangief_steps_b2_c4_table_data;
const void *ending_scene_or_credits_step_table_data;
const void *ending_scene_char_steps_table_data;
const void *ending_scene_char_steps_blanka_table_data;
const void *ending_scene_char_steps_guile_table_data;
const void *ending_scene_char_steps_ken_table_data;
const void *ending_scene_char_steps_zangief_table_data;
const void *ending_scene_char_steps_cammy_table_data;
const void *ending_scene_char_steps_hawk_table_data;
const void *ending_scene_char_steps_fei_table_data;
const void *ending_scene_char_sound_data_data;
const void *ending_driver_steps_c_table_data;
const void *ending_c_step_dispatch_table_data;
const void *ending_c_setup_data_data;
const void *ending_c_setup_data_2_data;
const void *ending_c_setup_cps_layer_ctrl_data;
const void *ending_c_setup_obj_pri_data;
const void *ending_c_setup_put_bank_data;
const void *ending_driver_steps_c_table_2_data;
const void *ending_driver_steps_d_table_data;
const void *ending_c_stage_steps_table_data;
const void *ending_d_step_flicker_data_data;
const void *ending_d_flicker_tiles_data_data;
const void *credits_scene_dispatch_table_data;
const void *credits_palette_load_data_data;
const void *credits_palette_load_data_2_data;
const void *credits_palette_load_data_3_data;
const void *credits_palette_load_data_4_data;
const void *credits_palette_load_data_5_data;
const void *credits_palette_load_data_6_data;
const void *credits_palette_load_data_7_data;
const void *credits_palette_load_data_8_data;
const void *credits_obj_97_step_state_table_data;
const void *credits_obj_97_step_table_data;
const void *credits_obj_97_step_state_2_b_table_data;
const void *credits_obj_97_step_state_2_b_sub_4_table_data;
const void *credits_sprites_put_data_data;
const void *credits_palette_grey_step_data_data;
const void *ending_cammy_steps_table_data;
const void *ending_cammy_steps_b0_table_data;
const void *ending_cammy_steps_b2_table_data;
const void *ending_cammy_steps_b2_c0_table_data;
const void *ending_cammy_steps_b2_c2_table_data;
const void *ending_cammy_steps_b2_c4_table_data;
const void *ending_hawk_steps_table_data;
const void *ending_hawk_steps_b0_table_data;
const void *ending_hawk_steps_b2_table_data;
const void *ending_hawk_steps_b2_c0_table_data;
const void *ending_hawk_steps_b2_c2_table_data;
const void *ending_fei_steps_table_data;
const void *ending_fei_steps_b0_table_data;
const void *ending_fei_steps_b2_table_data;
const void *ending_fei_steps_b2_c0_table_data;
const void *ending_fei_steps_b2_c2_table_data;
const void *ending_fei_steps_b2_c4_table_data;
const void *ending_deejay_steps_table_data;
const void *ending_deejay_steps_b0_table_data;
const void *ending_deejay_steps_b2_table_data;
const void *ending_deejay_steps_b2_c0_table_data;
const void *ending_deejay_steps_b2_c2_table_data;
const void *ending_deejay_steps_b2_c4_table_data;
const void *ending_deejay_steps_b2_c6_table_data;
const void *ending_boxer_steps_table_data;
const void *ending_boxer_steps_b0_table_data;
const void *ending_boxer_steps_b2_table_data;
const void *ending_boxer_steps_b2_c0_table_data;
const void *ending_boxer_steps_b2_c2_table_data;
const void *ending_boxer_steps_b2_c4_table_data;
const void *ending_claw_steps_table_data;
const void *ending_claw_steps_b0_table_data;
const void *ending_claw_steps_b2_table_data;
const void *ending_claw_steps_b2_c0_table_data;
const void *ending_claw_steps_b2_c2_table_data;
const void *ending_claw_steps_b2_c4_table_data;
const void *ending_sagat_steps_table_data;
const void *ending_sagat_steps_b0_table_data;
const void *ending_sagat_steps_b2_table_data;
const void *ending_sagat_steps_b2_c0_table_data;
const void *ending_sagat_steps_b2_c2_table_data;
const void *ending_dictator_steps_table_data;
const void *ending_dictator_steps_b0_table_data;
const void *ending_dictator_steps_b2_table_data;
const void *ending_dictator_steps_b2_c0_table_data;
const void *ending_dictator_steps_b2_c2_table_data;
const void *ending_scene_or_credits_step_table_2_data;
const void *ending_scene_b_steps_table_data;
const void *ending_char_script_dispatch_table_data;
const void *ending_short_steps_a_table_data;
const void *ending_short_steps_b_table_data;
const void *ending_c_table_data;
const void *ending_credits_text_run_table_data;
const void *text_score_blink_text_tiles_put_data_data;
const void *sprite_text_put_data_2_data;
const void *text_score_put_list_choose_data_data;
const void *sprite_frame_put_data_data;
const void *action_lock_object_step_data_data;
const void *object_helpers_action_lock_object_step_data_data;
const void *obj8_type_table_data;
const void *guile_stage_00_step_table_data;
const void *stage_obj_01_step_table_data;
const void *stage_obj_01_start_data_data;
const void *stage_obj_01_init_unk5a_data;
const void *stage_obj_01_init_anim_record_data;
const void *stage_obj_01_run_table_data;
const void *stage_obj_01_step_state_2_variant_0_table_data;
const void *stage_obj_01_cycle_palette_data_data;
const void *stage_obj_01_step_state_2_variant_8_table_data;
const void *stage_obj_01_step_state_2_variant_8_sub_2_table_data;
const void *stage_obj_01_step_state_2_variant_1a_table_data;
const void *stage_obj_01_script_start_data_data;
const void *stage_obj_01_variant_1a_idle_anim_script_data;
const void *chun_stage_02_step_table_data;
const void *chun_stage_02_step_state_2_b_data_data;
const void *chun_stage_02_spawn_pair_data_data;
const void *chun_stage_02_step_state_table_data;
const void *ken_stage_03_step_table_data;
const void *zangief_stage_04_step_table_data;
const void *ken_stage_05_step_table_data;
const void *boxer_stage_06_step_table_data;
const void *boxer_stage_06_step_state_2_table_data;
const void *dhalsim_stage_07_step_data_data;
const void *dhalsim_stage_07_step_state_2_b_table_data;
const void *dhalsim_stage_07_set_wait_data_data;
const void *dhalsim_stage_07_step_state_4_table_data;
const void *dhalsim_stage_07_step_table_data;
const void *dhalsim_stage_07_init_data_data;
const void *dhalsim_stage_07_init_pos_x_data;
const void *dhalsim_stage_07_init_pos_y_data;
const void *dhalsim_stage_07_step_state_2_table_data;
const void *dhalsim_stage_07_step_state_2_sub_2_data_data;
const void *blanka_stage_08_step_table_data;
const void *blanka_stage_08_state_dispatch_table_data;
const void *blanka_stage_08_animate_at_random_table_data;
const void *blanka_stage_08_set_wait_data_data;
const void *blanka_stage_08_anim_pick_data_data;
const void *honda_stage_09_step_table_data;
const void *honda_stage_09_step_state_2_table_data;
const void *honda_stage_09_set_wait_data_data;
const void *honda_stage_09_spawn_by_frame_data_data;
const void *honda_stage_09_spawn_by_frame_data_2_data;
const void *honda_stage_0a_step_table_data;
const void *honda_stage_0b_step_table_data;
const void *honda_stage_0b_step_state_2_table_data;
const void *honda_stage_0b_step_state_2_sub_2_data_data;
const void *claw_stage_0c_step_table_data;
const void *dictator_stage_0d_step_table_data;
const void *honda_stage_0e_step_table_data;
const void *honda_stage_0e_step_state_2_table_data;
const void *debris_17_step_table_data;
const void *debris_17_run_table_data;
const void *debris_17_launch_data_data;
const void *debris_17_launch_vel_y_data;
const void *debris_17_launch_random_data_data;
const void *debris_17_launch_data_2_data;
const void *debris_17_launch_fall_speed_data;
const void *debris_17_bounce_data_data;
const void *boxer_stage_0f_step_table_data;
const void *boxer_stage_0f_step_state_0_table_data;
const void *boxer_stage_0f_set_up_data_data;
const void *boxer_stage_0f_step_state_0_start_timer_data;
const void *boxer_stage_0f_run_table_data;
const void *boxer_stage_0f_launch_data_data;
const void *boxer_stage_0f_step_state_2_start_vel_x_data;
const void *boxer_stage_0f_step_state_2_start_accel_x_data;
const void *boxer_stage_10_step_table_data;
const void *boxer_stage_10_init_table_data;
const void *boxer_stage_10_set_up_data_data;
const void *boxer_stage_10_step_state_0_sub_2_data_data;
const void *boxer_stage_10_step_state_2_table_data;
const void *boxer_stage_10_launch_data_data;
const void *boxer_stage_10_step_state_2_start_vel_x_data;
const void *boxer_stage_10_step_state_2_start_vel_y_data;
const void *boxer_stage_10_step_state_2_start_accel_x_data;
const void *boxer_stage_10_step_state_2_start_accel_y_data;
const void *ryu_stage_11_step_table_data;
const void *ryu_stage_11_start_data_data;
const void *ryu_stage_11_init_pos_y_data;
const void *ryu_stage_11_init_timer_data;
const void *ryu_stage_11_init_random_data_data;
const void *ryu_stage_11_step_state_2_table_data;
const void *ryu_stage_11_wait_data_data;
const void *start_screen_obj_12_dispatch_table_data;
const void *start_screen_obj_12_state_0_table_data;
const void *start_screen_obj_12_state_2_table_data;
const void *chun_stage_15_step_table_data;
const void *chun_stage_15_init_data_data;
const void *obj_type_14_step_table_data;
const void *attract_intro_1a_scene_step_table_data;
const void *obj_substate_dispatch_cull_table_data;
const void *contact_effect_18_step_table_data;
const void *contact_effect_18_init_data_data;
const void *contact_effect_18_init_pos_y_data;
const void *contact_effect_18_step_state_2_table_data;
const void *contact_effect_18_spawn_debris_data_data;
const void *split_dispatch4_read_table_data;
const void *attract_intro_16_scene_step_table_data;
const void *attract_intro_16_scene_step_state_0_table_data;
const void *attract_intro_16_scene_step_state_2_table_data;
const void *continue_obj_1b_dispatch_table_data;
const void *continue_obj_1b_state_2_table_data;
const void *continue_obj_1b_sound_post_sound_id_data;
const void *stage_obj_1c_step_table_data;
const void *stage_obj_1c_step_state_2_table_data;
const void *stage_obj_1c_launch_data_data;
const void *stage_obj_1c_step_state_2_start_vel_y_data;
const void *stage_obj_1c_step_state_2_start_random_data_data;
const void *stage_obj_1c_launch_data_2_data;
const void *stage_obj_1c_step_state_2_start_top_y_data;
const void *stage_obj_1c_step_state_2_sub_2_data_data;
const void *char_dispatch_b_script_data;
const void *player_pick_by_side_table_data;
const void *player_pick_by_side_state_2_data_data;
const void *select_player_pick_by_side_run_pos_y_data;
const void *player_pick_by_side_state_2_table_data;
const void *character_portrait_2c_step_table_data;
const void *select_obj_2e_step_table_data;
const void *select_obj_2e_step_state_0_table_data;
const void *select_obj_2e_aim_data_data;
const void *select_obj_2e_step_state_0_start_pos_y_data;
const void *select_obj_2e_step_state_0_start_target_x_data;
const void *select_obj_2e_step_state_0_start_target_y_data;
const void *select_obj_4e_step_table_data;
const void *select_obj_1e_step_table_data;
const void *select_obj_1e_step_state_0_table_data;
const void *select_obj_91_step_table_data;
const void *select_obj_91_step_state_0_table_data;
const void *select_obj_91_step_state_2_table_data;
const void *select_portrait_draw_a_data_data;
const void *select_portrait_draw_a_data_2_data;
const void *select_portrait_draw_b_data_data;
const void *select_portrait_draw_b_data_2_data;
const void *credits_obj_97_next_page_or_last_data_data;
const void *stage_ambient_spawn_data_data;
const void *round_banner_22_handler_table_data;
const void *round_banner_22_substep_step_table_data;
const void *round_banner_22_substep_step_substate_table_data;
const void *stage_prop_24_step_table_data;
const void *stage_prop_24_step_variant_0_table_data;
const void *stage_prop_24_step_variant_2_table_data;
const void *stage_prop_24_step_variant_4_table_data;
const void *stage_prop_24_step_variant_a_table_data;
const void *stage_prop_24_step_variant_a_state_2_table_data;
const void *stage_prop_24_step_variant_c_table_data;
const void *stage_prop_24_step_variant_c_state_2_table_data;
const void *stage_prop_24_switcher_switch_data_data;
const void *stage_prop_24_step_variant_e_table_data;
const void *stage_prop_24_step_variant_10_table_data;
const void *stage_prop_24_placed_start_data_data;
const void *player_effect_25_step_table_data;
const void *player_effect_25_step_variant_0_table_data;
const void *player_effect_25_step_variant_2_table_data;
const void *player_effect_25_step_variant_4_table_data;
const void *player_effect_25_step_variant_6_table_data;
const void *player_effect_25_step_variant_8_table_data;
const void *player_effect_25_step_variant_a_table_data;
const void *player_effect_25_step_variant_c_table_data;
const void *player_effect_25_step_variant_e_table_data;
const void *player_effect_25_step_variant_10_table_data;
const void *player_effect_25_step_variant_12_table_data;
const void *obj_substate_cull_a_table_data;
const void *player_effect_25_step_variant_14_table_data;
const void *player_effect_25_step_variant_14_state_2_table_data;
const void *player_effect_25_step_variant_16_table_data;
const void *player_effect_25_step_variant_16_state_0_table_data;
const void *player_effect_25_step_variant_16_state_2_table_data;
const void *player_effect_25_step_variant_18_table_data;
const void *player_effect_25_step_variant_18_state_2_table_data;
const void *player_effect_25_step_variant_1a_table_data;
const void *player_effect_25_step_variant_1c_table_data;
const void *player_effect_25_step_variant_1e_table_data;
const void *player_effect_25_step_variant_1e_state_2_table_data;
const void *player_effect_25_step_variant_20_table_data;
const void *player_effect_25_region_animated_place_table_data;
const void *player_effect_25_region_animated_first_table_data;
const void *player_effect_25_step_variant_22_table_data;
const void *player_effect_25_step_variant_22_state_2_table_data;
const void *player_effect_25_step_variant_24_table_data;
const void *player_effect_25_step_variant_26_table_data;
const void *claw_drop_28_step_table_data;
const void *claw_drop_28_step_state_2_table_data;
const void *ending_obj_2a_step_table_data;
const void *ending_obj_2a_init_data_data;
const void *ending_obj_2a_init_timer_data;
const void *obj_state_dispatch_a_table_data;
const void *obj_palette_and_anim_install_b_data_data;
const void *obj_type_2d_step_table_data;
const void *obj_type_2d_step_state_2_table_data;
const void *attract_intro_13_scene_step_table_data;
const void *attract_intro_13_scene_step_state_2_table_data;
const void *ending_obj_2f_step_table_data;
const void *obj_palette_and_anim_install_a_data_data;
const void *obj_dispatch_arms_family_table_data;
const void *obj_arms_family_init_table_data;
const void *obj_arms_family_state_2_table_data;
const void *hit_effect_20_step_table_data;
const void *hit_effect_20_init_data_data;
const void *hit_effect_20_init_data_2_data;
const void *hit_reaction_body_default_substate_arm_0_data_data;
const void *hit_effect_23_step_table_data;
const void *hit_effect_23_step_variant_0_table_data;
const void *hit_effect_23_step_variant_4_table_data;
const void *hit_effect_23_variant_4_init_table_data;
const void *hit_effect_23_step_variant_4_state_2_data_data;
const void *hit_effect_23_step_variant_6_table_data;
const void *hit_effect_23_variant_6_init_data_data;
const void *hit_effect_23_variant_6_init_data_2_data;
const void *hit_effect_23_place_by_owner_data_data;
const void *hit_effect_23_step_variant_8_table_data;
const void *hit_effect_23_random_offset_data_data;
const void *ending_obj_32_step_table_data;
const void *ending_obj_32_obj_palette_and_anim_install_b_data_data;
const void *stage_obj_33_step_table_data;
const void *stage_obj_33_start_data_data;
const void *hit_spark_spawn_timer_data;
const void *hit_spark_35_step_table_data;
const void *camera_shake_obj_36_step_table_data;
const void *camera_shake_obj_36_shake_table_data;
const void *hud_part_39_step_table_data;
const void *player_effect_3a_step_table_data;
const void *player_effect_3a_step_state_2_table_data;
const void *obj_move_family_dispatch_table_data;
const void *round_end_obj_3b_obj_move_family_init_table_data;
const void *obj_move_family_init_data_data;
const void *round_end_obj_3b_obj_move_family_init_pos_y_data;
const void *round_end_obj_3b_vital_bonus_init_bonus_bcd_data;
const void *obj_move_family_state_2_table_data;
const void *round_end_obj_3b_text_pick_data_data;
const void *round_end_obj_3b_text_pick_data_2_data;
const void *obj_type_8a_step_table_data;
const void *obj_type_8d_step_table_data;
const void *obj_type_8d_step_variant_0_table_data;
const void *cpu_entrance_3c_step_table_data;
const void *cpu_entrance_3c_step_variant_0_table_data;
const void *ending_obj_3d_step_table_data;
const void *ending_obj_3d_init_data_data;
const void *start_screen_obj_26_step_table_data;
const void *legal_text_29_step_table_data;
const void *start_screen_obj_65_step_table_data;
const void *start_screen_obj_65_step_state_2_table_data;
const void *start_screen_obj_3e_step_table_data;
const void *obj_type_41_step_table_data;
const void *obj_type_41_step_variant_0_table_data;
const void *obj_type_41_step_variant_0_init_pos_x_data;
const void *obj_type_41_step_variant_0_init_pos_y_data;
const void *obj_type_41_step_variant_0_init_vel_x_data;
const void *obj_type_41_step_variant_0_init_vel_y_data;
const void *obj_substate_friction_cull_table_data;
const void *obj_type_41_step_variant_2_table_data;
const void *obj_type_41_step_variant_2_state_2_table_data;
const void *obj_type_41_step_variant_4_table_data;
const void *obj_type_41_step_variant_4_state_2_table_data;
const void *obj_type_41_step_variant_a_table_data;
const void *obj_type_41_step_variant_a_init_pos_x_data;
const void *obj_type_41_step_variant_a_init_pos_y_data;
const void *obj_type_41_step_variant_a_init_vel_x_data;
const void *obj_type_41_step_variant_a_init_vel_y_data;
const void *obj_type_41_step_variant_a_state_2_table_data;
const void *obj_type_41_step_variant_c_table_data;
const void *obj_type_41_step_variant_c_init_pos_x_data;
const void *obj_type_41_step_variant_c_init_pos_y_data;
const void *obj_type_41_step_variant_c_init_vel_x_data;
const void *obj_type_41_step_variant_c_init_vel_y_data;
const void *obj_type_41_step_variant_c_state_2_table_data;
const void *obj_type_41_step_variant_e_table_data;
const void *obj_type_41_step_variant_e_init_data_data;
const void *obj_type_41_step_variant_e_init_pos_y_data;
const void *obj_type_41_step_variant_e_state_2_table_data;
const void *obj_type_41_step_variant_e_state_2_start_data_data;
const void *ending_fei_40_step_table_data;
const void *ending_fei_40_obj_palette_and_anim_install_b_data_data;
const void *linked_scene_obj_30_scene_step_table_data;
const void *linked_scene_obj_30_scene_step_variant_0_table_data;
const void *linked_scene_obj_30_scene_step_variant_2_table_data;
const void *linked_scene_obj_30_scene_step_variant_4_table_data;
const void *linked_scene_obj_30_scene_step_variant_6_table_data;
const void *linked_scene_obj_30_scene_step_variant_8_table_data;
const void *hud_part_51_step_table_data;
const void *hud_part_51_init_data_data;
const void *hud_part_90_step_table_data;
const void *hud_part_90_init_data_data;
const void *ending_obj_42_step_table_data;
const void *ending_obj_42_obj_palette_and_anim_install_b_data_data;
const void *round_announce_48_step_table_data;
const void *round_announce_48_sub_step_table_data;
const void *obj_type_49_step_table_data;
const void *obj_type_49_init_data_data;
const void *obj_type_49_init_pos_y_data;
const void *object_helpers_obj_type_49_init_data_data;
const void *round_end_obj_4a_step_table_data;
const void *round_end_obj_4a_step_state_2_table_data;
const void *round_end_obj_4b_step_table_data;
const void *round_end_obj_4b_init_data_data;
const void *obj8_class_dispatch_table_data;
const void *obj8_class_init_data_data;
const void *hud_part_4c_obj8_class_init_pos_y_data;
const void *hud_part_4c_obj8_class_init_tiles_ptr_data;
const void *hud_part_4c_icon_1d6_data_data;
const void *hud_part_4c_icons_200_data_data;
const void *hud_part_4c_icons_200_data_2_data;
const void *hud_part_4c_data_data;
const void *obj8_type33_table_data;
const void *obj8_type33_sub_state_table_data;
const void *hud_obj_21_sub_step_table_data;
const void *obj8_type33_state_table_data;
const void *projectile_obj_4d_step_table_data;
const void *projectile_obj_4d_start_data_data;
const void *ending_obj_45_step_table_data;
const void *ending_obj_45_obj_palette_and_anim_install_b_data_data;
const void *stage_obj_55_step_table_data;
const void *obj8_type85_frame_table_data;
const void *obj8_type85_frame_variant_1a_table_data;
const void *obj8_type85_frame_variant_1a_sub_2_data_data;
const void *obj8_type85_frame_variant_1c_table_data;
const void *obj8_type85_frame_variant_1c_sub_2_data_data;
const void *obj8_type85_frame_variant_20_table_data;
const void *obj8_type85_frame_variant_20_start_data_data;
const void *obj8_type85_frame_variant_e_table_data;
const void *obj8_type85_frame_variant_e_sub_2_data_data;
const void *ending_cammy_3f_step_table_data;
const void *ending_cammy_3f_obj_palette_and_anim_install_a_data_data;
const void *stage_prop_56_step_table_data;
const void *stage_prop_56_step_state_0_table_data;
const void *obj_type_57_step_table_data;
const void *hud_part_58_step_table_data;
const void *hud_part_58_init_data_data;
const void *hud_part_58_init_pos_y_data;
const void *hud_part_58_init_digits_dest_data;
const void *hud_part_58_step_state_2_table_data;
const void *bcd_digit_put_data_data;
const void *debug_overlay_59_step_table_data;
const void *debug_overlay_59_step_state_2_table_data;
const void *hawk_stage_5a_step_table_data;
const void *hawk_stage_5a_step_state_0_table_data;
const void *hawk_stage_5a_step_state_0_variant_4_data_data;
const void *hawk_stage_5a_init_alloc_pos_y_data;
const void *hawk_stage_5a_step_state_2_table_data;
const void *hawk_stage_5a_step_state_2_variant_4_data_data;
const void *boxer_stage_47_step_table_data;
const void *boxer_stage_47_step_state_2_table_data;
const void *boxer_stage_47_script_start_data_data;
const void *boxer_stage_47_random_frame_table_data;
const void *boxer_stage_47_data_data;
const void *deejay_stage_27_step_table_data;
const void *deejay_stage_27_step_state_0_table_data;
const void *deejay_stage_27_step_state_2_table_data;
const void *obj_type_34_step_table_data;
const void *obj_type_34_step_state_0_table_data;
const void *obj_type_34_step_state_2_table_data;
const void *obj_type_34_step_state_0_variant_0_data_data;
const void *ending_obj_46_step_table_data;
const void *ending_obj_46_step_state_0_table_data;
const void *ending_obj_46_step_state_data_data;
const void *ending_obj_46_step_state_2_variant_2_data_data;
const void *ending_obj_46_step_state_0_start_accel_y_data;
const void *ending_obj_46_step_state_2_variant_0_data_data;
const void *ending_obj_46_slide_accel_y_data;
const void *ending_obj_46_set_up_data_data;
const void *ending_obj_46_step_state_2_table_data;
const void *ending_obj_43_step_table_data;
const void *ending_obj_43_step_state_0_table_data;
const void *ending_obj_43_set_up_data_data;
const void *ending_obj_43_step_state_data_data;
const void *ending_obj_43_data_data;
const void *ending_obj_43_step_state_0_start_vel_y_data;
const void *ending_obj_43_step_state_0_start_accel_y_data;
const void *ending_obj_43_step_state_2_variant_0_data_data;
const void *ending_obj_43_slide_out_accel_y_data;
const void *ending_obj_43_step_state_2_table_data;
const void *obj_substate_dispatch_arm_32_table_data;
const void *palette_fade_37_step_table_data;
const void *palette_fade_37_step_state_0_table_data;
const void *palette_fade_37_start_data_data;
const void *palette_fade_37_step_state_0_start_timer_data;
const void *palette_fade_37_step_state_2_table_data;
const void *attract_intro_5c_step_table_data;
const void *attract_intro_5c_particle_spawn_data_data;
const void *attract_intro_5c_child_spawn_child_x_data;
const void *attract_intro_5c_child_spawn_spawn_delay_data;
const void *attract_intro_5b_step_table_data;
const void *attract_intro_66_step_table_data;
const void *attract_intro_66_step_state_0_table_data;
const void *stage_prop_67_step_table_data;
const void *stage_prop_67_step_state_0_table_data;
const void *stage_prop_67_set_delay_data_data;
const void *ending_director_5d_step_table_data;
const void *ending_director_5d_step_state_2_table_data;
const void *ending_director_5d_step_state_2_sub_4_table_data;
const void *ending_director_5d_step_state_2_sub_10_table_data;
const void *ending_director_5d_step_state_2_sub_16_table_data;
const void *attract_intro_5e_step_table_data;
const void *attract_intro_5e_step_state_2_table_data;
const void *attract_intro_6c_step_table_data;
const void *attract_intro_6c_init_data_data;
const void *attract_intro_6c_step_state_2_table_data;
const void *start_screen_obj_5f_step_table_data;
const void *start_screen_obj_5f_init_data_data;
const void *start_screen_obj_5f_init_timer_data;
const void *start_screen_obj_5f_step_state_2_table_data;
const void *start_screen_obj_5f_idle_layer3_cam_x_data;
const void *start_screen_obj_5f_idle_layer3_cam_y_data;
const void *start_screen_obj_5f_step_state_2_sub_2_data_data;
const void *start_screen_obj_5f_palette_run_data_data;
const void *hawk_stage_60_step_table_data;
const void *hawk_stage_60_init_data_data;
const void *hawk_stage_60_step_state_2_table_data;
const void *hawk_stage_60_step_state_2_sub_0_table_data;
const void *hawk_stage_60_step_state_2_sub_0_04_0_data_data;
const void *hawk_stage_60_step_anim_install_timer_data;
const void *hawk_stage_60_step_state_2_sub_2_table_data;
const void *obj_unk04_dispatch_a_table_data;
const void *hawk_stage_60_step_state_2_sub_2_04_2_table_data;
const void *hawk_stage_60_step_state_2_sub_2_04_4_table_data;
const void *attract_intro_61_step_table_data;
const void *attract_intro_61_step_state_0_table_data;
const void *attract_intro_61_step_state_2_table_data;
const void *ending_prop_63_step_table_data;
const void *obj_type_64_step_table_data;
const void *obj_type_64_step_state_0_table_data;
const void *obj_type_64_step_state_0_start_data_data;
const void *obj_type_64_step_state_0_start_plane_sel_data;
const void *obj_type_64_step_state_0_start_timer_data;
const void *obj_type_64_step_state_2_table_data;
const void *obj_type_64_step_state_2_variant_0_table_data;
const void *obj_type_64_step_state_2_variant_0_start_data_data;
const void *obj_type_64_step_state_2_variant_8_table_data;
const void *obj_type_64_run_b_animate_timer_halfword_2_data;
const void *obj_type_68_step_table_data;
const void *helper_obj_69_step_table_data;
const void *stage_prop_6b_step_table_data;
const void *player_trail_50_step_table_data;
const void *player_trail_50_start_data_data;
const void *linked_obj_70_step_table_data;
const void *linked_obj_71_step_table_data;
const void *credit_display_72_step_table_data;
const void *obj_type_73_step_table_data;
const void *obj_type_73_run_anim_table_data;
const void *credit_display_74_step_table_data;
const void *credit_display_74_variant_0_step_table_data;
const void *credit_display_74_step_variant_0_init_anim_record_data;
const void *credit_display_74_step_variant_2_table_data;
const void *credit_display_74_step_variant_4_table_data;
const void *credit_display_74_step_variant_6_table_data;
const void *credit_display_74_step_variant_8_table_data;
const void *credit_display_74_variant_8_init_anim_table_data;
const void *linked_obj_7b_step_table_data;
const void *linked_obj_7b_step_state_0_table_data;
const void *linked_obj_76_step_table_data;
const void *linked_obj_77_step_table_data;
const void *linked_obj_78_step_table_data;
const void *linked_slots_79_step_table_data;
const void *linked_slots_79_step_state_2_table_data;
const void *linked_slots_79_step_state_2_sub_4_table_data;
const void *linked_slots_79_show_anim_table_data;
const void *linked_obj_81_step_table_data;
const void *linked_obj_82_step_table_data;
const void *linked_obj_82_init_anim_record_data;
const void *linked_obj_83_step_table_data;
const void *linked_obj_84_step_table_data;
const void *linked_obj_84_init_anim_record_data;
const void *linked_obj_85_step_table_data;
const void *linked_obj_86_step_table_data;
const void *linked_obj_86_init_anim_table_data;
const void *linked_obj_75_step_table_data;
const void *linked_obj_7a_step_table_data;
const void *linked_obj_7a_step_variant_0_table_data;
const void *linked_obj_7a_step_variant_2_table_data;
const void *linked_obj_7a_step_variant_4_table_data;
const void *linked_obj_7a_step_variant_6_table_data;
const void *linked_obj_7a_step_variant_8_table_data;
const void *linked_obj_7a_step_variant_a_table_data;
const void *linked_obj_7a_step_variant_a_init_anim_record_data;
const void *linked_obj_7a_step_variant_c_table_data;
const void *ending_backdrop_7c_step_table_data;
const void *ending_backdrop_7c_step_state_2_table_data;
const void *ending_backdrop_7c_follow_scroll_anim_table_data;
const void *ending_backdrop_7c_step_state_2_sub_4_table_data;
const void *ending_backdrop_7c_anim_table_data;
const void *ending_backdrop_7c_draw_anim_anim_record_data;
const void *ending_obj_80_step_table_data;
const void *ending_obj_80_init_anim_record_data;
const void *linked_obj_7d_step_table_data;
const void *linked_obj_7d_step_variant_0_table_data;
const void *linked_obj_7d_step_variant_2_table_data;
const void *linked_obj_7d_step_variant_4_table_data;
const void *linked_obj_7d_step_variant_6_table_data;
const void *obj_type_data_data;
const void *linked_obj_87_step_table_data;
const void *linked_camera_7e_step_table_data;
const void *linked_camera_7e_step_state_2_table_data;
const void *linked_obj_7f_step_table_data;
const void *linked_name_entry_letter_put_data_data;
const void *linked_camera_7e_scroll_data_data;
const void *linked_camera_7e_step_state_2_start_target_y_data;
const void *linked_camera_7e_step_state_2_start_vel_x_data;
const void *linked_camera_7e_step_state_2_start_vel_y_data;
const void *glide_dispatch_table_data;
const void *glide_bonus_combine_data_data;
const void *ending_intro_89_step_table_data;
const void *ending_intro_89_step_variant_0_table_data;
const void *ending_intro_89_step_variant_2_table_data;
const void *ending_intro_89_step_variant_2_state_2_table_data;
const void *ending_intro_89_step_variant_4_table_data;
const void *ending_intro_89_step_variant_4_state_2_table_data;
const void *linked_obj_8b_step_table_data;
const void *linked_obj_8b_step_variant_0_table_data;
const void *linked_obj_8b_step_variant_2_table_data;
const void *linked_obj_8b_step_variant_4_table_data;
const void *linked_result_8c_step_table_data;
const void *linked_result_8c_step_state_table_data;
const void *ending_picture_8e_step_table_data;
const void *ending_picture_8e_still_init_data_data;
const void *ending_picture_8e_still_init_data_2_data;
const void *ending_picture_8e_still_init_data_3_data;
const void *ending_picture_8e_still_init_data_4_data;
const void *ending_picture_8e_still_init_data_5_data;
const void *ending_picture_8e_step_state_2_b_data_data;
const void *ending_picture_8e_draw_pos_y_data;
const void *ending_picture_8e_step_state_table_data;
const void *ending_picture_8e_step_state_2_table_data;
const void *cpu_entrance_6d_step_table_data;
const void *cpu_entrance_6d_step_state_2_table_data;
const void *trail_state_dispatch_table_data;
const void *trail_place_data_data;
const void *trail_record_dispatch_table_data;
const void *ending_hawk_44_step_table_data;
const void *ending_hawk_44_obj_palette_and_anim_install_a_data_data;
const void *ending_sagat_6e_step_table_data;
const void *ending_sagat_6e_obj_palette_and_anim_install_a_data_data;
const void *ending_obj_6f_step_table_data;
const void *ending_obj_6f_obj_palette_and_anim_install_a_data_data;
const void *start_screen_obj_52_step_table_data;
const void *start_screen_obj_52_step_state_0_table_data;
const void *start_screen_obj_52_step_state_2_table_data;
const void *start_screen_obj_53_step_table_data;
const void *start_screen_obj_53_step_state_0_table_data;
const void *dizzy_obj_6a_step_table_data;
const void *dizzy_obj_6a_init_data_data;
const void *park_on_owner_data_data;
const void *park_on_owner_data_2_data;
const void *start_screen_obj_54_step_table_data;
const void *stage_prop_92_step_table_data;
const void *stage_prop_92_draw_table_data;
const void *start_screen_obj_93_step_table_data;
const void *start_screen_obj_93_init_table_data;
const void *ending_obj_94_step_table_data;
const void *ending_obj_94_step_state_2_table_data;
const void *ending_obj_95_step_table_data;
const void *ending_obj_95_step_state_2_table_data;
const void *ending_obj_96_step_table_data;
const void *ending_obj_96_init_data_data;
const void *ending_obj_96_init_data_2_data;
const void *ending_obj_96_step_state_2_table_data;
const void *region0_screen_98_step_table_data;
const void *region0_screen_98_step_state_2_table_data;
const void *player_effect_99_step_table_data;
const void *player_effect_99_step_state_2_table_data;
const void *player_effect_99_step_state_2_variant_0_table_data;
const void *player_effect_99_step_state_2_variant_0_sub_4_table_data;
const void *player_effect_99_step_state_2_variant_2_table_data;
const void *cpu_entrance_9a_step_data_data;
const void *cpu_entrance_9a_takeover_table_data;
const void *cpu_entrance_9a_step_state_2_b_table_data;
const void *cpu_entrance_9a_set_delay_data_data;
const void *cpu_entrance_9a_random_jitter_data_data;
const void *cpu_entrance_9a_random_jitter_data_2_data;
const void *cpu_entrance_9a_step_table_data;
const void *obj_type_9b_step_table_data;
const void *obj_type_9b_init_data_data;
const void *obj_type_9b_init_list_index_data;
const void *speed_select_9c_step_table_data;
const void *speed_select_9c_step_variant_0_table_data;
const void *side_dispatch_pick_table_data;
const void *speed_select_9c_side_mode_anim_pos_x_data;
const void *speed_select_9c_side_mode_anim_pos_x_alt_data;
const void *speed_select_9c_step_variant_4_table_data;
const void *obj4_type_table_data;
const void *hadouken_00_dispatch_table_data;
const void *hadouken_00_launch_data_data;
const void *yoga_fire_01_step_table_data;
const void *yoga_fire_01_launch_data_data;
const void *yoga_flame_02_step_table_data;
const void *yoga_flame_02_fly_data_data;
const void *yoga_flame_02_fly_data_2_data;
const void *sonic_boom_03_step_table_data;
const void *sonic_boom_03_launch_data_data;
const void *tiger_shot_04_step_table_data;
const void *tiger_shot_04_launch_data_data;
const void *ryu_hadouken_05_dispatch_table_data;
const void *ryu_hadouken_05_launch_data_data;
const void *ryu_hadouken_05_launch_data_2_data;
const void *ryu_hadouken_05_fly_table_data;
const void *ryu_hadouken_05_fly_shrink_once_table_data;
const void *ryu_hadouken_05_fly_shrink_twice_table_data;
const void *kikoken_06_step_table_data;
const void *kikoken_06_launch_data_2_data;
const void *kikoken_06_launch_data_data;
const void *air_slasher_07_step_table_data;
const void *air_slasher_07_launch_data_data;
const void *shinku_hadouken_08_dispatch_table_data;
const void *shinku_hadouken_08_unk4c_steps_table_data;
const void *dhalsim_projectile_09_dispatch_table_data;
const void *dhalsim_projectile_09_follow_data_data;
const void *dhalsim_projectile_09_follow_data_2_data;
const void *gou_hadouken_0a_step_table_data;
const void *gou_hadouken_0a_launch_data_data;
const void *gou_hadouken_0b_dispatch_table_data;
const void *big_fireball_launch_data_data;
const void *big_fireball_launch_data_2_data;
const void *big_fireball_fly_table_data;
const void *obj_unk4c_dispatch_table_data;
const void *gou_hadouken_0b_fly_shrink_once_table_data;
const void *gou_hadouken_0b_fly_shrink_twice_table_data;
const void *akuma_projectile_0c_dispatch_table_data;
const void *akuma_projectile_0c_launch_data_data;
const void *akuma_projectile_0c_launch_data_2_data;
const void *akuma_projectile_0c_fly_table_data;
const void *akuma_projectile_0c_unk4c_steps_table_data;
const void *akuma_projectile_0c_fly_shrink_once_table_data;
const void *akuma_projectile_0c_fly_shrink_twice_table_data;
const void *obj6_type_table_data;
const void *blanka_stage_obj6_0_table_data;
const void *ken_stage_obj6_1_table_data;
const void *ken_stage_obj6_1_init_data_data;
const void *ken_stage_obj6_1_state_2_table_data;
const void *dictator_stage_obj6_3_table_data;
const void *guile_stage_obj6_7_table_data;
const void *guile_stage_obj6_7_state_2_table_data;
const void *guile_stage_obj6_7_state_2_sub_2_data_data;
const void *player_charge_gate_body_data_data;
const void *player_dispatch_human_table_data;
const void *player_step_arm_table_data;
const void *player_arm_stand_table_data;
const void *char_dispatch_e_reversal_entry_data;
const void *neutral_handlers_data;
const void *player_arm_crouch_table_data;
const void *player_arm_jump_table_data;
const void *player_arm_land_table_data;
const void *player_arm_block_table_data;
const void *char_dispatch_c_action_data;
const void *char_dispatch_f_reversal_state_data;
const void *player_arm_hit_table_data;
const void *hit_reaction_body_default_substate_data;
const void *hit_reaction_default_start_spawn_param_data;
const void *hit_body_0e_substate_data;
const void *player_sound_by_character_data_data;
const void *hit_shared_recovery_roll_data_data;
const void *hit_body_10_substate_data;
const void *hit_body_12_substate_data;
const void *hit_body_1a_substate_data;
const void *hit_body_1c_substate_data;
const void *hit_body_3e_substate_data;
const void *hit_body_1e_substate_data;
const void *hit_body_3a_substate_data;
const void *player_arm_winlose_table_data;
const void *winlose_fall_dispatch_a_table_data;
const void *char_dispatch_g_substate5_data;
const void *winlose_fall_dispatch_b_table_data;
const void *winlose_fall_dispatch_c_table_data;
const void *player_arm_thrown_table_data;
const void *thrown_wall_resolve_character_data_data;
const void *thrown_body_00_substate_data;
const void *thrown_body_02_substate_data;
const void *thrown_body_04_substate_data;
const void *thrown_body_06_substate_data;
const void *thrown_body_08_substate_data;
const void *thrown_body_0a_substate_data;
const void *thrown_body_0c_substate_data;
const void *thrown_body_0e_substate_data;
const void *thrown_body_10_substate_data;
const void *player_ko_dispatch_table_data;
const void *ko_arm_0_table_data;
const void *ko_arm_2_table_data;
const void *ko_arm_6_table_data;
const void *ko_arm_8_table_data;
const void *ko_arm_a_table_data;
const void *ko_arm_e_table_data;
const void *cpu_neutral_stand_dispatch_table_data;
const void *cpu_neutral_input_probe_data_data;
const void *ko_record_step_table_data;
const void *thrown_body_dispatch_table_data;
const void *hit_shared_final_recovery_dir_data;
const void *player_ko_enter_data_data;
const void *char_dispatch_h_reaction_data;
const void *char_dispatch_i_predicate_data;
const void *char_dispatch_j_predicate_data;
const void *char_dispatch_k_predicate_data;
const void *player_dispatch_cpu_table_data;
const void *cpu_state_machine_head_ai_script_phase_table_data;
const void *cpu_state_dispatch_table_data;
const void *cpu_stand_substate_dispatch_table_data;
const void *cpu_script_phase_reset_table_data;
const void *cpu_script_phase_reset_data_data;
const void *cpu_script_phase_logic_table_data;
const void *cpu_neutral_pose_dispatch_table_data;
const void *cpu_crouch_substate_dispatch_table_data;
const void *cpu_jump_substate_dispatch_table_data;
const void *char_dispatch_d_action_data;
const void *cpu_walk_substate_dispatch_table_data;
const void *cpu_block_substate_dispatch_table_data;
const void *char_dispatch_l_action_data;
const void *ai_phase1_body_table_data;
const void *ai_substage_table_dispatch_table_data;
const void *ai_phase2_body_table_data;
const void *ai_script_byte_dispatch_a_table_data;
const void *ai_phase3_body_table_data;
const void *ai_script_byte_dispatch_b_table_data;
const void *ai_phase4_body_table_data;
const void *ai_script_byte_dispatch_c_table_data;
const void *ai_script_substage_dispatch_table_data;
const void *ai_script_opcode_start_table_data;
const void *ai_op_gap_countdown_start_data_data;
const void *ai_script_opcode_arm_table_data;
const void *ai_step_substage_dispatch_table_data;
const void *ai_walk_substage_dispatch_table_data;
const void *ai_walk_pick_data_data;
const void *ai_jump_attack_dispatch_table_data;
const void *ai_punch_attack_dispatch_table_data;
const void *ai_kick_attack_dispatch_table_data;
const void *ai_gated_attack_dispatch_table_data;
const void *ai_phase_reset_tail_table_data;
const void *ai_decision_rank_gate_data_data;
const void *ai_decision_rank_probe_data_data;
const void *ai_retry_jitter_data_data;
const void *ai_mode_gate_windows_data;
const void *ai_move_gate_data_data;
const void *ai_move_gate_data_2_data;
const void *ai_threat_record_install_data_data;
const void *ai_script_slot_lookup_data_data;
const void *ai_script_slot_lookup_data_2_data;
const void *ai_script_next_table_data;
const void *ai_script_command_table_data;
const void *ai_script_command_dispatch_data_data;
const void *ai_cmd_compare_table_data;
const void *ai_script_scan_byte_table_2_data;
const void *ai_script_scan_byte_table_data;
const void *ai_reach_box_copy_data_data;
const void *ai_reach_box_copy_data_2_data;
const void *ai_reach_box_copy_data_3_data;
const void *ai_reach_box_copy_data_4_data;
const void *throw_lockout_frames_data;
const void *player_reaction_pair_load_data_data;
const void *player_reaction_pair_load_special_cancel_b_data;
const void *dizzy_accumulate_table_data;
const void *dizzy_add_by_strength_a_data_data;
const void *dizzy_add_by_strength_a_data_2_data;
const void *dizzy_add_by_strength_data_data;
const void *dizzy_add_by_strength_data_2_data;
const void *stun_points_accumulate_data_data;
const void *dizzy_jitter_accum_data_data;
const void *ryu_reversal_entry_e_table_data;
const void *ryu_tatsumaki_motion_table_data;
const void *ryu_tatsumaki_strength_pick_data_data;
const void *ryu_tatsumaki_motion_windows_data;
const void *ryu_shoryuken_motion_table_data;
const void *ryu_shoryuken_strength_pick_data_data;
const void *ryu_shoryuken_motion_windows_data;
const void *ryu_shinku_hadouken_motion_table_data;
const void *ryu_shinku_hadouken_motion_windows_data;
const void *ryu_hadouken_motion_table_data;
const void *ryu_hadouken_strength_pick_data_data;
const void *ryu_hadouken_motion_windows_data;
const void *ryu_shakunetsu_hadouken_motion_table_data;
const void *ryu_tatsumaki_strength_pick_4_data_data;
const void *ryu_shakunetsu_hadouken_motion_windows_data;
const void *ryu_input_edge_i_table_data;
const void *ryu_stand_punch_table_data;
const void *ryu_stand_kick_table_data;
const void *ryu_normal_state_table_data;
const void *ryu_normal_stand_table_data;
const void *ryu_normal_stand_punch_table_data;
const void *ryu_normal_stand_kick_table_data;
const void *ryu_normal_crouch_table_data;
const void *ryu_forward_punch_table_data;
const void *ryu_throw_step_table_data;
const void *ryu_normal_plain_table_data;
const void *ryu_normal_plain_action_phase_animation_start_b_normal_anim_group_data;
const void *ryu_special_move_state_table_data;
const void *ryu_shinku_hadouken_table_data;
const void *ryu_hadouken_table_data;
const void *ryu_shoryuken_table_data;
const void *ryu_shoryuken_start_data_data;
const void *ryu_shoryuken_start_accel_x_data;
const void *ryu_shoryuken_start_vel_y_data;
const void *ryu_shoryuken_start_accel_y_data;
const void *ryu_tatsumaki_table_data;
const void *ryu_tatsumaki_start_data_data;
const void *ryu_tatsumaki_substate_table_data;
const void *ryu_tatsumaki_start_b_vel_x_data;
const void *ryu_win_pose_table_data;
const void *honda_reversal_entry_e_table_data;
const void *honda_oicho_throw_motion_table_data;
const void *reversal_pick_98_data_data;
const void *honda_oicho_throw_motion_windows_data;
const void *honda_oni_muso_motion_table_data;
const void *honda_oni_muso_motion_windows_data;
const void *honda_motion_driver_table_data;
const void *charge_bit4_release_data_data;
const void *charge_strength_pick_90_data_data;
const void *honda_hundred_hand_slap_motion_table_data;
const void *honda_headbutt_motion_table_data;
const void *honda_headbutt_motion_windows_data;
const void *reversal_pick_8a_data_data;
const void *char_dispatch_i_arm_table_data;
const void *honda_stand_punch_pick_table_data;
const void *honda_stand_kick_pick_table_data;
const void *honda_input_edge_j_table_data;
const void *char_dispatch_k_arm_table_data;
const void *action_anim_sel_dispatch_k_a_table_data;
const void *honda_jump_kick_pick_table_data;
const void *honda_normal_state_table_data;
const void *honda_normal_stand_table_data;
const void *honda_normal_stand_punch_table_data;
const void *honda_normal_plain_table_data;
const void *honda_normal_plain_animate_or_neutral_anim_group_data;
const void *honda_hand_throw_table_data;
const void *honda_head_throw_table_data;
const void *honda_normal_stand_kick_table_data;
const void *honda_normal_crouch_table_data;
const void *honda_normal_crouch_step_table_data;
const void *honda_special_move_by_id_table_data;
const void *honda_hundred_hand_slap_table_data;
const void *honda_hundred_hand_slap_windup_vel_x_data;
const void *honda_hundred_hand_slap_windup_accel_x_data;
const void *honda_hundred_hand_slap_windup_hundred_hand_slap_press_window_length_data;
const void *honda_hundred_hand_slap_windup_hundred_hand_slap_loops_left_data;
const void *honda_hundred_hand_slap_sub_4_data_data;
const void *honda_oicho_throw_table_data;
const void *honda_oicho_throw_hit_data_data;
const void *honda_oicho_throw_hit_damage_variance_row_data;
const void *honda_oicho_throw_hit_damage_variance_row_hurt_data;
const void *honda_oicho_throw_sub_6_data_data;
const void *honda_oicho_throw_land_damage_variance_row_data;
const void *honda_oicho_throw_land_damage_variance_row_hurt_data;
const void *honda_oni_muso_table_data;
const void *honda_sumo_smash_table_data;
const void *honda_sumo_smash_start_data_data;
const void *honda_sumo_smash_start_accel_x_data;
const void *honda_sumo_smash_start_vel_y_data;
const void *honda_sumo_smash_start_accel_y_data;
const void *honda_headbutt_table_data;
const void *honda_headbutt_start_data_data;
const void *honda_headbutt_flight_data_data;
const void *honda_win_pose_table_data;
const void *blanka_ground_shave_rolling_motion_table_data;
const void *blanka_charge_windows_data;
const void *blanka_vertical_rolling_motion_table_data;
const void *blanka_vertical_rolling_motion_windows_data;
const void *blanka_strength_pick_data_data;
const void *blanka_motion_driver_table_data;
const void *blanka_charge_b_release_backstep_rolling_motion_window_data;
const void *blanka_rolling_attack_motion_table_data;
const void *move_cursor_step_seed_windows_data;
const void *blanka_electric_thunder_motion_table_data;
const void *blanka_stand_attack_start_table_data;
const void *blanka_stand_punch_pick_table_data;
const void *blanka_stand_kick_pick_table_data;
const void *blanka_input_edge_j_table_data;
const void *blanka_input_edge_k_table_data;
const void *blanka_jump_attack_pick_table_data;
const void *blanka_attack_check_k_kick_table_data;
const void *blanka_normal_state_table_data;
const void *blanka_normal_stand_table_data;
const void *blanka_normal_stand_punch_table_data;
const void *blanka_normal_plain_table_data;
const void *blanka_action_step_a_phase_animation_start_anim_group_data;
const void *blanka_throw_step_table_data;
const void *blanka_normal_stand_kick_table_data;
const void *blanka_normal_crouch_table_data;
const void *blanka_normal_crouch_punch_table_data;
const void *blanka_slide_table_data;
const void *blanka_normal_crouch_kick_table_data;
const void *blanka_special_move_state_table_data;
const void *blanka_back_hop_table_data;
const void *blanka_forward_hop_table_data;
const void *blanka_ground_shave_rolling_table_data;
const void *blanka_frame_select_table_data;
const void *blanka_segment_next_data_data;
const void *blanka_segment_next_vel_x_data;
const void *blanka_segment_next_accel_x_data;
const void *blanka_shiver_data_data;
const void *blanka_vertical_rolling_table_data;
const void *blanka_roll_land_pose_data_data;
const void *blanka_backstep_rolling_table_data;
const void *blanka_kind_move_state_86_6_start_data_data;
const void *blanka_backstep_rolling_start_accel_x_data;
const void *blanka_backstep_rolling_start_vel_y_data;
const void *blanka_backstep_rolling_start_accel_y_data;
const void *blanka_kind_move_state_86_6_sub_6_data_data;
const void *blanka_backstep_rolling_takeoff_accel_x_data;
const void *blanka_backstep_rolling_takeoff_vel_y_data;
const void *blanka_backstep_rolling_takeoff_accel_y_data;
const void *blanka_rolling_attack_table_data;
const void *blanka_rolling_attack_start_data_data;
const void *blanka_rolling_attack_sub_2_data_data;
const void *blanka_kind_move_state_86_2_table_data;
const void *blanka_kind_move_state_86_2_sub_4_data_data;
const void *blanka_win_pose_table_data;
const void *guile_double_somersault_motion_table_data;
const void *guile_charge_windows_data;
const void *guile_sonic_boom_motion_table_data;
const void *guile_sonic_boom_motion_windows_data;
const void *guile_reversal_entry_e_table_data;
const void *guile_flash_kick_motion_table_data;
const void *guile_charge_b_release_charge_window_data;
const void *guile_stand_attack_table_data;
const void *guile_stand_punch_pick_table_data;
const void *guile_stand_kick_pick_table_data;
const void *guile_input_edge_j_table_data;
const void *guile_crouch_punch_pick_table_data;
const void *guile_crouch_kick_pick_table_data;
const void *guile_input_edge_k_table_data;
const void *guile_jump_punch_pick_table_data;
const void *guile_jump_kick_pick_table_data;
const void *guile_normal_state_table_data;
const void *guile_normal_stand_table_data;
const void *guile_cpu_punch_run_table_data;
const void *guile_chain_normal_step_table_data;
const void *guile_normal_plain_4_table_data;
const void *guile_medium_throw_table_data;
const void *guile_heavy_throw_table_data;
const void *guile_normal_stand_punch_table_data;
const void *guile_slide_table_data;
const void *guile_leap_table_data;
const void *guile_hop_table_data;
const void *guile_normal_plain_table_data;
const void *guile_normal_plain_2_table_data;
const void *guile_normal_crouch_table_data;
const void *guile_cpu_crouch_kick_run_table_data;
const void *guile_mode1_step_a_start_table_data;
const void *guile_mode1_step_a_recover_table_data;
const void *guile_cpu_crouch_punch_run_table_data;
const void *guile_mode1_step_b_start_table_data;
const void *guile_mode1_step_b_recover_table_data;
const void *guile_air_throw_table_data;
const void *guile_air_punch_throw_table_data;
const void *guile_air_kick_throw_table_data;
const void *guile_special_move_state_table_data;
const void *guile_double_somersault_table_data;
const void *guile_sonic_boom_table_data;
const void *guile_flash_kick_table_data;
const void *guile_flash_kick_start_vel_x_data;
const void *guile_flash_kick_start_vel_y_data;
const void *guile_flash_kick_start_accel_y_data;
const void *guile_win_pose_table_data;
const void *winlose_character_pose_c_state_variant_4_table_data;
const void *ken_reversal_entry_e_table_data;
const void *ken_crazy_kick_1_motion_table_data;
const void *ken_crazy_kick_1_motion_windows_data;
const void *ken_motion_driver_table_data;
const void *ken_crazy_kick_2_motion_windows_data;
const void *ken_crazy_kick_3_motion_table_data;
const void *ken_crazy_kick_3_motion_windows_data;
const void *ken_tatsumaki_motion_table_data;
const void *ken_tatsumaki_strength_pick_data_data;
const void *ken_button_mash_poll_windows_data;
const void *ken_shoryuken_motion_table_data;
const void *ken_shoryuken_strength_pick_data_data;
const void *ken_dir_seq_poll_windows_data;
const void *ken_shoryureppa_motion_table_data;
const void *ken_grab_poll_windows_data;
const void *ken_hadouken_motion_table_data;
const void *ken_hadouken_strength_pick_data_data;
const void *ken_move_windows_data;
const void *ken_super_tail_table_data;
const void *ken_stand_punch_pick_table_data;
const void *ken_stand_kick_pick_table_data;
const void *ken_input_edge_k_table_data;
const void *ken_jump_kick_table_data;
const void *ken_normal_state_table_data;
const void *ken_jump_throw_table_data;
const void *ken_normal_stand_table_data;
const void *ken_normal_stand_punch_table_data;
const void *ken_normal_stand_kick_table_data;
const void *ken_normal_crouch_table_data;
const void *ken_throw_step_table_data;
const void *ken_knee_bash_table_data;
const void *ken_kick_throw_table_data;
const void *ken_step_kick_table_data;
const void *ken_normal_plain_table_data;
const void *ken_action_phase_animation_start_b_normal_anim_group_data;
const void *ken_special_move_state_table_data;
const void *ken_crazy_kick_table_data;
const void *ken_crazy_kick_chain_data_data;
const void *ken_crazy_kick_end_data_data;
const void *ken_crazy_kick_1_chain_table_data;
const void *ken_crazy_kick_1_chain_windows_data;
const void *ken_crazy_kick_2_chain_table_data;
const void *ken_crazy_kick_2_chain_windows_data;
const void *ken_crazy_kick_3_chain_table_data;
const void *ken_crazy_kick_3_chain_windows_data;
const void *ken_hadouken_table_data;
const void *ken_shoryuken_table_data;
const void *ken_shoryuken_start_data_data;
const void *ken_shoryuken_start_accel_x_data;
const void *ken_shoryuken_start_vel_y_data;
const void *ken_shoryuken_start_accel_y_data;
const void *ken_shoryureppa_table_data;
const void *ken_tatsumaki_table_data;
const void *ken_tatsumaki_start_data_data;
const void *ken_tatsumaki_substate_table_data;
const void *ken_tatsumaki_start_b_vel_x_data;
const void *ken_substate5_table_data;
const void *chun_senretsu_kyaku_motion_table_data;
const void *chun_charge_windows_data;
const void *chun_up_kicks_motion_table_data;
const void *chun_move_ba_windows_data;
const void *chun_up_kicks_strength_pick_data_data;
const void *chun_kikoken_motion_table_data;
const void *chun_move_b0_windows_data;
const void *chun_kikoken_strength_pick_data_data;
const void *chun_spinning_bird_kick_motion_table_data;
const void *chun_spinning_bird_kick_motion_window_seed_random_data_data;
const void *chun_motion_driver_table_data;
const void *chun_input_edge_i_table_data;
const void *chun_stand_punch_pick_table_data;
const void *chun_stand_kick_pick_table_data;
const void *chun_input_edge_j_table_data;
const void *chun_input_edge_k_table_data;
const void *chun_jump_punch_pick_table_data;
const void *chun_jump_kick_pick_table_data;
const void *chun_normal_state_table_data;
const void *chun_normal_stand_table_data;
const void *chun_normal_stand_punch_table_data;
const void *chun_normal_plain_table_data;
const void *chun_action_anim_set_by_mode_anim_group_data;
const void *chun_throw_step_table_data;
const void *chun_normal_stand_kick_table_data;
const void *chun_kick_hop_table_data;
const void *chun_flip_kick_table_data;
const void *chun_normal_crouch_table_data;
const void *chun_normal_crouch_punch_table_data;
const void *chun_normal_crouch_kick_table_data;
const void *chun_normal_jump_table_data;
const void *chun_air_throw_table_data;
const void *chun_special_move_state_table_data;
const void *chun_senretsu_kyaku_table_data;
const void *chun_up_kicks_table_data;
const void *chun_up_kicks_start_data_data;
const void *chun_up_kicks_start_accel_x_data;
const void *chun_up_kicks_start_vel_y_data;
const void *chun_up_kicks_start_accel_y_data;
const void *chun_kikoken_table_data;
const void *chun_spinning_bird_kick_table_data;
const void *chun_spinning_bird_kick_leap_spinning_bird_kick_speed_data;
const void *chun_spinning_bird_kick_leap_spinning_bird_kick_accel_data;
const void *chun_spinning_bird_kick_leap_spinning_bird_kick_duration_data;
const void *chun_spin_frame_set_data_data;
const void *chun_spinning_bird_kick_substate_table_data;
const void *chun_spinning_bird_kick_sub_2_data_data;
const void *chun_hyakuretsu_kyaku_table_data;
const void *chun_hyakuretsu_kyaku_sub_4_data_data;
const void *chun_substate5_g_table_data;
const void *zangief_motion_driver_table_data;
const void *zangief_strength_pick_data_data;
const void *zangief_motion_b3_windows_data;
const void *zangief_final_atomic_buster_motion_table_data;
const void *zangief_spin_dir_b_data_data;
const void *zangief_spin_dir_b_final_atomic_buster_first_dir_data_data;
const void *zangief_spin_dir_c_data_data;
const void *zangief_spin_dir_d_data_data;
const void *zangief_spin_dir_e_data_data;
const void *zangief_spin_dir_f_data_data;
const void *zangief_spin_dir_g_data_data;
const void *zangief_spin_last_dir_data_data;
const void *zangief_spin_windows_data;
const void *zangief_reversal_entry_e_table_data;
const void *zangief_spinning_pile_driver_motion_table_data;
const void *zangief_spin_second_dir_data_data;
const void *zangief_spinning_pile_driver_motion_2_spinning_pile_driver_first_dir_data_data;
const void *zangief_spin_next_dir_data_data;
const void *zangief_spinning_pile_driver_motion_6_data_data;
const void *zangief_spinning_pile_driver_strength_pick_grab_throw_id_data;
const void *zangief_spinning_pile_driver_motion_windows_data;
const void *zangief_flying_power_bomb_motion_table_data;
const void *zangief_flying_power_bomb_motion_2_data_data;
const void *zangief_flying_power_bomb_motion_2_flying_power_bomb_first_dir_data_data;
const void *zangief_flying_power_bomb_motion_4_data_data;
const void *zangief_flying_power_bomb_motion_6_data_data;
const void *zangief_throw_by_strength_flying_power_bomb_strength_data_data;
const void *zangief_flying_power_bomb_motion_flying_power_bomb_window_data;
const void *zangief_input_edge_i_table_data;
const void *zangief_stand_punch_pick_table_data;
const void *zangief_stand_kick_pick_table_data;
const void *zangief_input_edge_j_table_data;
const void *zangief_crouch_punch_pick_table_data;
const void *zangief_input_edge_k_table_data;
const void *zangief_jump_punch_pick_table_data;
const void *zangief_jump_kick_pick_table_data;
const void *zangief_normal_state_table_data;
const void *zangief_normal_stand_table_data;
const void *zangief_normal_stand_punch_table_data;
const void *zangief_normal_plain_table_data;
const void *zangief_action_anim_set_by_mode_anim_group_data;
const void *zangief_hold_throw_table_data;
const void *zangief_action_phase_a_punch_action_step_a_start_mash_counter_data;
const void *zangief_action_phase_a_punch_action_step_a_start_hold_move_mash_counter_data;
const void *zangief_action_phase_a_punch_action_step_a_start_hold_timer_data;
const void *zangief_hold_mash_data_data;
const void *zangief_hold_mash_data_2_data;
const void *zangief_hold_mash_data_3_data;
const void *zangief_hold_mash_data_4_data;
const void *zangief_hold_mash_data_5_data;
const void *zangief_action_phase_a_punch_action_step_a_start_pending_damage_class_data;
const void *zangief_action_phase_a_punch_action_step_a_start_anim_group_data;
const void *zangief_punch_slide_table_data;
const void *zangief_punch_leap_table_data;
const void *zangief_normal_stand_kick_table_data;
const void *zangief_kick_throw_table_data;
const void *zangief_normal_crouch_table_data;
const void *zangief_normal_crouch_punch_table_data;
const void *zangief_normal_crouch_kick_table_data;
const void *zangief_normal_jump_table_data;
const void *zangief_punch_air_throw_table_data;
const void *zangief_kick_air_throw_table_data;
const void *zangief_special_move_state_table_data;
const void *zangief_banishing_flat_table_data;
const void *zangief_final_atomic_buster_table_data;
const void *zangief_double_lariat_table_data;
const void *zangief_quick_double_lariat_table_data;
const void *zangief_spinning_pile_driver_table_2_data;
const void *zangief_cpu_kick_takeoff_copy_vel_x_data;
const void *zangief_cpu_kick_takeoff_copy_accel_x_data;
const void *zangief_cpu_kick_takeoff_copy_vel_y_data;
const void *zangief_cpu_kick_takeoff_copy_accel_y_data;
const void *zangief_cpu_normal_e_phase_2_sub_8_data_data;
const void *zangief_cpu_kick_hit_copy_damage_variance_row_data;
const void *zangief_cpu_kick_hit_copy_damage_variance_row_hurt_data;
const void *zangief_punch_throw_check_table_data;
const void *zangief_spinning_pile_driver_table_data;
const void *zangief_spinning_pile_driver_start_data_data;
const void *zangief_flying_power_bomb_table_data;
const void *zangief_flying_power_bomb_move_state_99_0_table_data;
const void *zangief_flying_power_bomb_by_grab_table_data;
const void *zangief_flying_power_bomb_strength_0_start_c_flying_power_bomb_timer_data;
const void *zangief_flying_power_bomb_strength_0_start_c_vel_x_data;
const void *zangief_flying_power_bomb_strength_0_start_c_accel_x_data;
const void *zangief_flying_power_bomb_strength_0_start_c_flying_power_bomb_reach_data;
const void *zangief_flying_power_bomb_move_state_99_0_sub_2_b_data_data;
const void *zangief_flying_power_bomb_by_grab_table_2_data;
const void *zangief_atomic_suplex_grab_flying_power_bomb_strength_data_data;
const void *zangief_flying_power_bomb_strength_0_takeoff_vel_x_data;
const void *zangief_flying_power_bomb_strength_0_takeoff_accel_x_data;
const void *zangief_flying_power_bomb_strength_0_takeoff_vel_y_data;
const void *zangief_flying_power_bomb_strength_0_takeoff_accel_y_data;
const void *zangief_flying_power_bomb_move_state_99_0_sub_e_data_data;
const void *zangief_atomic_suplex_slam_damage_variance_row_hurt_data;
const void *zangief_atomic_suplex_slam_data_2_data;
const void *zangief_substate5_g_table_data;
const void *zangief_win_pose_final_table_data;
const void *dhalsim_reversal_entry_e_table_data;
const void *dhalsim_yoga_teleport_motion_table_data;
const void *dhalsim_rng_pick_windows_data;
const void *dhalsim_yoga_blast_motion_table_data;
const void *dhalsim_yoga_blast_strength_pick_data_data;
const void *dhalsim_move_9a_windows_data;
const void *dhalsim_yoga_flame_motion_table_data;
const void *dhalsim_yoga_flame_strength_pick_data_data;
const void *dhalsim_move_84_data_data;
const void *dhalsim_yoga_inferno_motion_table_data;
const void *dhalsim_motion_windows_data;
const void *dhalsim_motion_driver_table_data;
const void *dhalsim_yoga_fire_strength_pick_data_data;
const void *dhalsim_motion_cs_windows_data;
const void *dhalsim_input_edge_i_table_data;
const void *dhalsim_stand_punch_pick_table_data;
const void *dhalsim_stand_kick_pick_table_data;
const void *dhalsim_input_edge_j_table_data;
const void *dhalsim_crouch_punch_pick_table_data;
const void *dhalsim_crouch_kick_pick_table_data;
const void *dhalsim_input_edge_k_table_data;
const void *dhalsim_normal_state_table_data;
const void *dhalsim_normal_stand_table_data;
const void *dhalsim_normal_stand_punch_table_data;
const void *dhalsim_action_phase_a_punch_action_step_0_table_data;
const void *action_anim_set_by_mode_c_data_data;
const void *dhalsim_action_phase_a_punch_action_step_c_table_data;
const void *dhalsim_action_phase_a_punch_action_step_e_table_data;
const void *dhalsim_normal_stand_kick_table_data;
const void *dhalsim_normal_crouch_table_data;
const void *dhalsim_normal_crouch_punch_table_data;
const void *dhalsim_normal_crouch_kick_table_data;
const void *dhalsim_action_phase_b_kick_action_step_2_table_data;
const void *dhalsim_slide_start_data_data;
const void *dhalsim_drill_table_data;
const void *dhalsim_drill_start_data_data;
const void *dhalsim_substate5_g_table_data;
const void *dhalsim_special_move_state_table_data;
const void *dhalsim_yoga_blast_table_data;
const void *dhalsim_yoga_teleport_table_data;
const void *dhalsim_offset_pick_data_data;
const void *dhalsim_yoga_fire_table_data;
const void *dhalsim_yoga_flame_table_data;
const void *dhalsim_yoga_inferno_table_data;
const void *dictator_knee_press_nightmare_motion_table_data;
const void *dictator_charge_windows_data;
const void *dictator_devil_reverse_motion_table_data;
const void *dictator_move_ac_windows_data;
const void *dictator_devil_reverse_strength_pick_data_data;
const void *dictator_psycho_crusher_motion_table_data;
const void *dictator_psycho_crusher_motion_window_seed_random_data_data;
const void *dictator_double_knee_press_motion_table_data;
const void *dictator_double_knee_press_motion_windows_data;
const void *dictator_head_stomp_motion_table_data;
const void *dictator_charge_d_release_head_stomp_motion_window_data;
const void *dictator_reversal_entry_e_table_data;
const void *dictator_input_edge_i_table_data;
const void *dictator_stand_punch_pick_table_data;
const void *dictator_stand_kick_pick_table_data;
const void *dictator_normal_state_table_data;
const void *dictator_normal_jump_table_data;
const void *dictator_normal_stand_table_data;
const void *dictator_normal_start_table_data;
const void *dictator_throw_step_table_data;
const void *dictator_slide_table_data;
const void *slide_move_launch_vel_x_data;
const void *slide_move_launch_accel_x_data;
const void *dictator_special_move_state_table_data;
const void *dictator_knee_press_nightmare_table_data;
const void *dictator_devil_reverse_table_data;
const void *dictator_psycho_crusher_table_data;
const void *dictator_psycho_crusher_start_data_data;
const void *dictator_psycho_crusher_windup_vel_x_data;
const void *dictator_psycho_crusher_windup_psycho_crusher_distance_data;
const void *dictator_psycho_crusher_windup_psycho_crusher_frames_data;
const void *dictator_double_knee_press_table_data;
const void *dictator_double_knee_press_launch_vel_x_data;
const void *dictator_double_knee_press_launch_accel_x_data;
const void *dictator_double_knee_press_launch_vel_y_data;
const void *dictator_double_knee_press_launch_accel_y_data;
const void *dictator_head_stomp_table_data;
const void *dictator_head_stomp_follow_up_table_data;
const void *dictator_head_stomp_glide_table_data;
const void *sagat_tiger_genocide_motion_table_data;
const void *sagat_motion_9e_windows_data;
const void *sagat_reversal_entry_e_table_data;
const void *sagat_tiger_knee_motion_table_data;
const void *sagat_tiger_knee_strength_pick_data_data;
const void *sagat_move_windows_data;
const void *sagat_tiger_uppercut_motion_table_data;
const void *sagat_tiger_uppercut_strength_pick_data_data;
const void *sagat_tiger_uppercut_motion_windows_data;
const void *sagat_tiger_shot_motion_table_data;
const void *sagat_strength_pick_data_data;
const void *sagat_move_88_move_state_windows_data;
const void *sagat_motion_driver_table_data;
const void *sagat_tiger_knee_strength_pick_4_data_data;
const void *sagat_motion_8c_windows_data;
const void *sagat_input_edge_i_table_data;
const void *sagat_punch_pick_table_data;
const void *sagat_normal_state_table_data;
const void *sagat_normal_stand_table_data;
const void *sagat_normal_run_table_data;
const void *sagat_throw_step_table_data;
const void *sagat_normal_crouch_table_data;
const void *sagat_special_move_state_table_data;
const void *sagat_tiger_genocide_table_data;
const void *sagat_tiger_knee_table_data;
const void *sagat_tiger_knee_start_data_data;
const void *sagat_tiger_knee_start_accel_x_data;
const void *sagat_tiger_knee_start_vel_y_data;
const void *sagat_tiger_knee_start_accel_y_data;
const void *sagat_tiger_shot_table_data;
const void *sagat_tiger_uppercut_table_data;
const void *sagat_tiger_uppercut_start_data_data;
const void *sagat_tiger_uppercut_start_accel_x_data;
const void *sagat_tiger_uppercut_start_vel_y_data;
const void *sagat_tiger_uppercut_start_accel_y_data;
const void *boxer_dash_ground_upper_motion_table_data;
const void *boxer_dash_ground_upper_motion_windows_data;
const void *boxer_dash_ground_straight_motion_table_data;
const void *boxer_move_d6_windows_data;
const void *boxer_crazy_buffalo_motion_table_data;
const void *boxer_charge_windows_data;
const void *boxer_buffalo_headbutt_motion_table_data;
const void *boxer_move_c0_windows_data;
const void *boxer_dash_straight_motion_table_data;
const void *boxer_dash_straight_motion_window_seed_random_data_data;
const void *boxer_charge_command_step_table_data;
const void *boxer_dash_upper_motion_windows_data;
const void *boxer_turn_punch_motion_table_data;
const void *boxer_motion_driver_table_data;
const void *boxer_special_commit_87_2_data_data;
const void *boxer_reversal_check_table_data;
const void *boxer_input_edge_i_table_data;
const void *boxer_attack_check_i_anim_sel_table_data;
const void *boxer_normal_step_alt_table_data;
const void *boxer_normal_plain_table_data;
const void *boxer_throw_step_table_data;
const void *boxer_special_move_state_table_data;
const void *boxer_dash_ground_table_data;
const void *boxer_dash_ground_straight_start_vel_x_data;
const void *boxer_dash_ground_straight_start_dash_ground_range_data;
const void *boxer_dash_ground_straight_start_dash_ground_start_x_data;
const void *boxer_slide_start_accel_x_data;
const void *boxer_crazy_buffalo_table_data;
const void *boxer_move_crazy_buffalo_start_vel_x_data;
const void *boxer_move_crazy_buffalo_start_crazy_buffalo_accel_data;
const void *boxer_move_crazy_buffalo_start_crazy_buffalo_range_data;
const void *boxer_buffalo_headbutt_table_data;
const void *boxer_buffalo_headbutt_start_vel_x_data;
const void *boxer_buffalo_headbutt_start_vel_y_data;
const void *boxer_buffalo_headbutt_start_accel_x_data;
const void *boxer_buffalo_headbutt_start_accel_y_data;
const void *boxer_dash_table_data;
const void *boxer_dash_straight_start_vel_x_data;
const void *boxer_dash_straight_start_dash_straight_range_data;
const void *boxer_dash_straight_dash_accel_x_data;
const void *boxer_turn_punch_table_data;
const void *boxer_turn_punch_sub_windows_data;
const void *boxer_turn_punch_hold_vel_x_data;
const void *boxer_turn_punch_hold_accel_x_data;
const void *claw_motion_driver_table_data;
const void *claw_motion_windows_data;
const void *claw_strength_pick_data_data;
const void *claw_rolling_izuna_drop_motion_table_data;
const void *claw_charge_windows_data;
const void *claw_move_dispatch_88_table_data;
const void *claw_move_88_move_state_windows_data;
const void *claw_strength_pick_3_data_data;
const void *claw_move_dispatch_8c_table_data;
const void *claw_move_8c_windows_data;
const void *claw_charge_ready_8d_data_data;
const void *claw_move_dispatch_90_table_data;
const void *claw_move_windows_data;
const void *claw_strength_pick_4_data_data;
const void *claw_reversal_entry_e_table_data;
const void *claw_input_edge_i_table_data;
const void *claw_stand_punch_pick_table_data;
const void *claw_stand_kick_pick_table_data;
const void *claw_normal_state_table_data;
const void *claw_normal_stand_table_data;
const void *claw_normal_start_table_data;
const void *claw_throw_step_table_data;
const void *claw_normal_crouch_table_data;
const void *claw_normal_crouch_table_2_data;
const void *claw_crouch_slide_table_data;
const void *claw_air_throw_table_data;
const void *claw_special_move_state_table_data;
const void *claw_scarlet_terror_table_data;
const void *claw_scarlet_terror_takeoff_vel_x_data;
const void *claw_scarlet_terror_takeoff_accel_x_data;
const void *claw_scarlet_terror_takeoff_vel_y_data;
const void *claw_scarlet_terror_takeoff_accel_y_data;
const void *claw_rolling_crystal_flash_table_data;
const void *claw_flying_barcelona_attack_table_data;
const void *claw_cpu_barcelona_jump_table_data;
const void *claw_barcelona_flight_table_data;
const void *claw_izuna_drop_table_data;
const void *claw_flying_barcelona_izuna_drop_phase_table_data;
const void *claw_sky_high_claw_table_data;
const void *claw_cpu_sky_high_claw_dive_table_data;
const void *claw_sky_high_claw_sub_2_state_variant_0_data_data;
const void *claw_sky_high_claw_launch_vel_y_data;
const void *claw_sky_high_claw_launch_accel_x_data;
const void *claw_sky_high_claw_launch_accel_y_data;
const void *claw_sky_high_claw_flight_data_data;
const void *claw_back_flip_punches_table_data;
const void *claw_back_flip_kicks_table_data;
const void *cammy_reversal_entry_e_table_data;
const void *cammy_hooligan_combination_motion_table_data;
const void *cammy_hooligan_combination_strength_pick_data_data;
const void *cammy_move_a9_windows_data;
const void *cammy_spin_drive_smasher_motion_table_data;
const void *cammy_motion_a6_windows_data;
const void *cammy_cannon_spike_motion_table_data;
const void *cammy_cannon_spike_strength_pick_data_data;
const void *cammy_move_windows_data;
const void *cammy_spiral_arrow_motion_table_data;
const void *cammy_strength_pick_data_data;
const void *cammy_spiral_arrow_motion_spiral_arrow_motion_window_data;
const void *cammy_motion_driver_table_data;
const void *cammy_spinning_knuckle_strength_pick_data_data;
const void *cammy_motion_a2_windows_data;
const void *cammy_input_edge_i_table_data;
const void *cammy_stand_punch_pick_table_data;
const void *cammy_stand_kick_pick_table_data;
const void *cammy_input_edge_k_table_data;
const void *cammy_jump_normal_pick_table_data;
const void *cammy_attack_check_k_kick_table_data;
const void *cammy_normal_state_table_data;
const void *cammy_normal_stand_table_data;
const void *cammy_normal_stand_punch_table_data;
const void *cammy_normal_step_table_data;
const void *cammy_normal_crouch_table_data;
const void *cammy_air_throw_table_data;
const void *cammy_normal_plain_table_data;
const void *cammy_normal_action_step_phase_animation_start_b_normal_anim_group_data;
const void *cammy_punch_throw_table_data;
const void *cammy_kick_throw_table_data;
const void *cammy_air_punch_throw_table_data;
const void *cammy_air_kick_throw_table_data;
const void *cammy_special_move_state_table_data;
const void *cammy_hooligan_combination_table_data;
const void *cammy_hooligan_combination_start_data_data;
const void *cammy_hooligan_combination_sub_2_data_data;
const void *cammy_hooligan_combination_takeoff_accel_x_data;
const void *cammy_hooligan_combination_takeoff_vel_y_data;
const void *cammy_hooligan_combination_takeoff_accel_y_data;
const void *cammy_hooligan_combination_grab_table_data;
const void *cammy_hooligan_combination_air_grab_table_data;
const void *cammy_hooligan_combination_slide_phase_table_data;
const void *cammy_hooligan_combination_sub_c_state_variant_0_data_data;
const void *cammy_hooligan_combination_drop_table_data;
const void *cammy_spin_drive_smasher_table_data;
const void *cammy_spiral_arrow_table_data;
const void *cammy_spiral_arrow_takeoff_vel_x_data;
const void *cammy_spiral_arrow_takeoff_accel_x_data;
const void *cammy_spiral_arrow_takeoff_vel_y_data;
const void *cammy_spiral_arrow_takeoff_accel_y_data;
const void *cammy_spiral_arrow_sub_4_data_data;
const void *cammy_spiral_arrow_land_accel_x_data;
const void *cammy_projectile_random_data_data;
const void *cammy_projectile_random_data_2_data;
const void *cammy_cannon_spike_table_data;
const void *cammy_cannon_spike_takeoff_vel_x_data;
const void *cammy_cannon_spike_takeoff_accel_x_data;
const void *cammy_cannon_spike_takeoff_vel_y_data;
const void *cammy_cannon_spike_takeoff_accel_y_data;
const void *cammy_cannon_spike_sub_2_data_data;
const void *cammy_cannon_spike_sub_4_data_data;
const void *cammy_cannon_spike_flight_vel_y_data;
const void *cammy_cannon_spike_flight_accel_y_data;
const void *cammy_cannon_spike_sub_6_data_data;
const void *cammy_spinning_knuckle_table_data;
const void *cammy_spinning_knuckle_takeoff_vel_x_data;
const void *cammy_spinning_knuckle_takeoff_accel_x_data;
const void *cammy_spinning_knuckle_takeoff_vel_y_data;
const void *cammy_spinning_knuckle_takeoff_accel_y_data;
const void *cammy_win_pose_table_data;
const void *winlose_character_pose_d_state_variant_2_table_data;
const void *winlose_character_pose_d_state_variant_4_table_data;
const void *hawk_reversal_entry_e_table_data;
const void *hawk_double_typhoon_motion_table_data;
const void *hawk_spin_second_dir_data_data;
const void *hawk_spin_dir_b_double_typhoon_rotation_data_data;
const void *hawk_spin_dir_c_data_data;
const void *hawk_spin_next_dir_data_data;
const void *hawk_spin_dir_e_data_data;
const void *hawk_spin_dir_f_data_data;
const void *hawk_spin_dir_g_data_data;
const void *hawk_spin_last_dir_data_data;
const void *hawk_spin_windows_data;
const void *hawk_tomahawk_buster_motion_table_data;
const void *hawk_tomahawk_buster_strength_pick_data_data;
const void *hawk_move_8d_windows_data;
const void *hawk_move_dispatch_92_table_data;
const void *hawk_move_92_2_data_data;
const void *hawk_mexican_typhoon_motion_2_mexican_typhoon_rotation_data_data;
const void *hawk_move_92_4_data_data;
const void *hawk_move_92_6_data_data;
const void *hawk_move_windows_data;
const void *hawk_input_edge_i_table_data;
const void *hawk_stand_punch_pick_table_data;
const void *hawk_stand_kick_pick_table_data;
const void *hawk_input_edge_j_table_data;
const void *hawk_input_edge_k_table_data;
const void *hawk_jump_punch_pick_table_data;
const void *hawk_jump_kick_pick_table_data;
const void *hawk_normal_state_table_data;
const void *hawk_normal_stand_table_data;
const void *hawk_normal_stand_punch_table_data;
const void *hawk_normal_stand_kick_table_data;
const void *hawk_normal_crouch_table_data;
const void *hawk_normal_plain_table_data;
const void *hawk_normal_action_phase_animation_start_b_normal_anim_group_data;
const void *hawk_punch_throw_table_data;
const void *hawk_hold_throw_table_data;
const void *hawk_special_move_state_table_data;
const void *hawk_double_typhoon_table_data;
const void *hawk_tomahawk_buster_table_data;
const void *hawk_tomahawk_buster_sub_2_data_data;
const void *hawk_tomahawk_buster_takeoff_accel_x_data;
const void *hawk_tomahawk_buster_takeoff_vel_y_data;
const void *hawk_tomahawk_buster_takeoff_accel_y_data;
const void *hawk_condor_dive_table_data;
const void *hawk_mexican_typhoon_table_data;
const void *hawk_mexican_typhoon_sub_2_data_data;
const void *hawk_mexican_typhoon_takeoff_accel_x_data;
const void *hawk_mexican_typhoon_takeoff_vel_y_data;
const void *hawk_mexican_typhoon_takeoff_accel_y_data;
const void *hawk_mexican_typhoon_sub_4_data_data;
const void *hawk_mexican_typhoon_ascend_accel_y_data;
const void *hawk_mexican_typhoon_sub_8_data_data;
const void *hawk_win_pose_table_data;
const void *winlose_character_pose_e_state_variant_4_table_data;
const void *fei_reversal_entry_e_table_data;
const void *fei_move_dispatch_b4_table_data;
const void *fei_strength_pick_data_data;
const void *fei_rekku_kyaku_windows_data;
const void *fei_rekka_shinken_motion_table_data;
const void *fei_motion_b0_windows_data;
const void *fei_rekkaken_motion_table_data;
const void *fei_rekkaken_strength_pick_data_data;
const void *fei_move_windows_data;
const void *fei_motion_driver_table_data;
const void *fei_shien_kyaku_strength_pick_data_data;
const void *fei_motion_windows_data;
const void *fei_input_edge_i_table_data;
const void *fei_stand_punch_pick_table_data;
const void *fei_kick_pick_table_data;
const void *fei_input_edge_j_table_data;
const void *fei_crouch_punch_pick_table_data;
const void *fei_crouch_kick_pick_table_data;
const void *fei_input_edge_k_table_data;
const void *fei_jump_punch_pick_table_data;
const void *fei_jump_kick_pick_table_data;
const void *fei_normal_state_table_data;
const void *fei_air_throw_table_data;
const void *fei_normal_stand_table_data;
const void *fei_normal_crouch_table_data;
const void *fei_normal_stand_punch_table_data;
const void *fei_normal_stand_kick_table_data;
const void *fei_crouch_step_table_data;
const void *fei_cpu_rekka_shinken_table_data;
const void *fei_normal_plain_table_data;
const void *fei_normal_action_phase_animation_start_anim_group_data;
const void *fei_cpu_rekkaken_last_hit_table_data;
const void *fei_leap_kick_table_data;
const void *fei_punch_throw_table_data;
const void *fei_kick_throw_table_data;
const void *fei_special_move_state_table_data;
const void *fei_rekku_kyaku_table_data;
const void *fei_rekku_kyaku_sub_2_data_data;
const void *fei_rekku_kyaku_takeoff_accel_x_data;
const void *fei_rekku_kyaku_takeoff_vel_y_data;
const void *fei_rekku_kyaku_takeoff_accel_y_data;
const void *fei_rekka_shinken_table_data;
const void *fei_rekka_chain_motion_table_data;
const void *fei_rekka_strength_pick_data_data;
const void *fei_motion_d_df_f_punch_move_state_a0_windows_data;
const void *fei_rekkaken_table_data;
const void *fei_rekkaken_sub_4_table_data;
const void *fei_rekkaken_sub_6_table_data;
const void *fei_rekkaken_sub_8_table_data;
const void *fei_rekkaken_sub_8_state_variant_6_data_data;
const void *fei_rekka_hit_motion_set_data_data;
const void *fei_rekka_hit_motion_set_accel_x_data;
const void *fei_rekka_hit_motion_set_rekka_phase_1_frames_data;
const void *fei_rekka_hit_motion_set_rekka_phase_2_frames_data;
const void *fei_rekka_hit_motion_set_rekka_phase_3_frames_data;
const void *fei_rekka_hit_motion_set_rekka_phase_4_frames_data;
const void *fei_shien_kyaku_table_data;
const void *fei_shien_kyaku_start_vel_x_data;
const void *fei_shien_kyaku_start_accel_x_data;
const void *fei_shien_kyaku_start_vel_y_data;
const void *fei_shien_kyaku_start_accel_y_data;
const void *fei_long_substate5_g_table_data;
const void *feilong_final_win_dispatch_table_data;
const void *deejay_reversal_entry_e_table_data;
const void *deejay_sobat_carnival_motion_table_data;
const void *deejay_charge_windows_data;
const void *deejay_double_rolling_sobat_motion_table_data;
const void *deejay_move_windows_data;
const void *deejay_double_rolling_sobat_strength_pick_data_data;
const void *deejay_jackknife_maximum_motion_table_data;
const void *deejay_move_ab_windows_data;
const void *deejay_jackknife_maximum_strength_pick_data_data;
const void *deejay_machine_gun_upper_motion_table_data;
const void *deejay_machine_gun_upper_motion_4_machine_gun_upper_motion_window_data;
const void *deejay_machine_gun_upper_strength_pick_data_data;
const void *deejay_motion_driver_table_data;
const void *deejay_charge_b_release_charge_window_data;
const void *deejay_air_slasher_strength_pick_data_data;
const void *deejay_input_edge_i_table_data;
const void *deejay_stand_punch_pick_table_data;
const void *deejay_stand_kick_pick_table_data;
const void *deejay_input_edge_j_table_data;
const void *deejay_crouch_punch_pick_table_data;
const void *deejay_crouch_kick_pick_table_data;
const void *deejay_input_edge_k_table_data;
const void *deejay_jump_punch_pick_table_data;
const void *deejay_jump_kick_pick_table_data;
const void *deejay_normal_state_table_data;
const void *deejay_normal_stand_table_data;
const void *deejay_normal_crouch_table_data;
const void *deejay_normal_stand_punch_table_data;
const void *deejay_normal_stand_kick_table_data;
const void *deejay_normal_crouch_punch_table_data;
const void *deejay_normal_crouch_kick_table_data;
const void *deejay_slide_kick_table_data;
const void *deejay_normal_plain_table_data;
const void *deejay_normal_action_phase_animation_start_anim_group_data;
const void *deejay_punch_throw_table_data;
const void *deejay_kick_throw_table_data;
const void *deejay_special_move_state_table_data;
const void *deejay_sobat_carnival_table_data;
const void *deejay_jackknife_maximum_table_data;
const void *deejay_jackknife_maximum_takeoff_vel_x_data;
const void *deejay_jackknife_maximum_takeoff_accel_x_data;
const void *deejay_jackknife_maximum_takeoff_vel_y_data;
const void *deejay_jackknife_maximum_takeoff_accel_y_data;
const void *deejay_double_rolling_sobat_table_data;
const void *deejay_double_rolling_sobat_start_vel_x_data;
const void *deejay_double_rolling_sobat_start_accel_x_data;
const void *deejay_double_rolling_sobat_start_vel_y_data;
const void *deejay_double_rolling_sobat_start_accel_y_data;
const void *deejay_machine_gun_upper_table_data;
const void *deejay_machine_gun_upper_start_machine_gun_upper_press_window_length_data;
const void *deejay_machine_gun_upper_start_machine_gun_upper_loops_left_data;
const void *deejay_machine_gun_upper_sub_2_data_data;
const void *deejay_air_slasher_table_data;
const void *deejay_win_pose_table_data;
const void *guile_recovery_pick_data_data;
const void *ken_player_anim_timer_load_data_data;
const void *chun_player_anim_timer_load_data_data;
const void *dhalsim_player_anim_timer_load_data_data;
const void *deejay_special_param_pick_data_data;
const void *honda_headbutt_motion_data_data;
const void *input_step_init_981d7_data_data;
const void *input_step_init_981d8_data_data;
const void *blanka_rolling_attack_charge_time_data;
const void *blanka_vertical_rolling_motion_data_data;
const void *blanka_charge_b_data_data;
const void *blanka_charge_data_data;
const void *guile_sonic_boom_charge_time_data;
const void *guile_flash_kick_charge_time_data;
const void *guile_double_somersault_charge_time_data;
const void *charge_select_data_data;
const void *chun_motion_wait_data_data;
const void *input_step_init_981e6_data_data;
const void *input_step_init_981e7_data_data;
const void *dictator_double_knee_press_motion_double_knee_press_charge_timer_data;
const void *dictator_psycho_crusher_charge_time_data;
const void *dictator_charge_d_data_data;
const void *dictator_devil_reverse_charge_start_data_data;
const void *dictator_charge_data_data;
const void *boxer_dash_straight_charge_time_data;
const void *boxer_dash_upper_motion_dash_upper_charge_timer_data;
const void *boxer_headbutt_charge_start_data_data;
const void *boxer_charge_data_data;
const void *boxer_move_d6_data_data;
const void *boxer_dash_ground_upper_charge_time_data;
const void *claw_move_88_move_state_88_0_data_data;
const void *claw_flying_barcelona_attack_charge_start_flying_barcelona_attack_motion_window_data;
const void *claw_move_90_0_data_data;
const void *claw_super_charge_start_data_data;
const void *claw_scarlet_terror_charge_start_data_data;
const void *deejay_double_rolling_sobat_motion_0_data_data;
const void *deejay_move_data_data;
const void *deejay_charge_b_start_data_data;
const void *deejay_charge_data_data;
const void *old_guile_recovery_pick_data_data;
const void *old_chun_player_anim_timer_load_data_data;
const void *old_dhalsim_player_anim_timer_load_data_data;
const void *old_deejay_special_param_pick_data_data;
const void *old_honda_headbutt_charge_time_data;
const void *input_step_init_983b3_data_data;
const void *old_blanka_rolling_attack_charge_time_data;
const void *old_blanka_vertical_rolling_motion_data_data;
const void *old_blanka_charge_data_data;
const void *old_guile_sonic_boom_charge_time_data;
const void *old_guile_flash_kick_charge_time_data;
const void *old_chun_spinning_bird_kick_charge_time_data;
const void *old_chun_kikoken_wait_data_data;
const void *old_dictator_double_knee_press_motion_double_knee_press_charge_timer_data;
const void *old_dictator_charge_data_data;
const void *old_dictator_charge_d_data_data;
const void *old_dictator_devil_reverse_charge_start_data_data;
const void *old_boxer_charge_data_data;
const void *old_boxer_dash_upper_motion_dash_upper_charge_timer_data;
const void *old_boxer_headbutt_charge_start_data_data;
const void *old_claw_move_88_move_state_88_0_data_data;
const void *old_claw_flying_barcelona_attack_charge_start_data_data;
const void *old_claw_move_90_0_data_data;
const void *old_deejay_reversal_latch_data_data;
const void *old_deejay_motion_wait_data_data;
const void *old_deejay_charge_b_start_data_data;
const void *old_ryu_ken_reversal_entry_e_table_data;
const void *old_ryu_tatsumaki_motion_table_data;
const void *old_ryu_tatsumaki_strength_pick_data_data;
const void *old_ryu_button_mash_poll_windows_data;
const void *old_ryu_shoryuken_motion_table_data;
const void *old_ryu_shoryuken_strength_pick_data_data;
const void *old_ryu_dir_seq_poll_windows_data;
const void *old_ryu_ken_motion_driver_table_data;
const void *old_ryu_hadouken_strength_pick_data_data;
const void *old_ryu_motion_windows_data;
const void *old_ryu_shakunetsu_hadouken_motion_dispatch_table_data;
const void *old_ryu_tatsumaki_strength_pick_4_data_data;
const void *old_ryu_shakunetsu_hadouken_motion_windows_data;
const void *old_ryu_ken_input_edge_i_table_data;
const void *old_ryu_ken_stand_punch_table_data;
const void *old_ryu_ken_stand_kick_table_data;
const void *old_ryu_normal_state_table_data;
const void *old_ryu_normal_stand_table_data;
const void *old_ryu_normal_stand_punch_table_data;
const void *old_ryu_normal_step_table_data;
const void *old_ryu_normal_step_table_2_data;
const void *old_ryu_normal_crouch_table_data;
const void *old_ryu_throw_step_table_data;
const void *old_ken_kick_throw_table_data;
const void *old_ryu_normal_plain_table_data;
const void *old_ryu_normal_step_phase_animation_start_b_normal_anim_group_data;
const void *old_ryu_special_move_state_table_data;
const void *old_ryu_hadouken_table_data;
const void *old_ryu_shoryuken_table_data;
const void *old_ryu_tatsumaki_table_data;
const void *old_ryu_tatsumaki_start_data_data;
const void *old_ryu_tatsumaki_substate_table_data;
const void *old_ryu_tatsumaki_start_b_vel_x_data;
const void *old_honda_sumo_smash_motion_table_data;
const void *old_honda_sumo_smash_motion_windows_data;
const void *old_honda_strength_pick_data_data;
const void *old_honda_headbutt_motion_table_data;
const void *old_honda_headbutt_motion_window_seed_headbutt_motion_window_data;
const void *old_honda_motion_driver_table_data;
const void *old_honda_input_edge_i_table_data;
const void *old_honda_stand_punch_pick_table_data;
const void *old_honda_stand_kick_pick_table_data;
const void *old_honda_input_edge_j_table_data;
const void *old_honda_input_edge_k_table_data;
const void *old_honda_jump_punch_pick_table_data;
const void *old_honda_jump_kick_pick_table_data;
const void *old_honda_normal_state_table_data;
const void *old_honda_normal_stand_table_data;
const void *old_honda_normal_stand_punch_table_data;
const void *old_honda_normal_plain_table_data;
const void *old_honda_normal_anim_group_data;
const void *old_honda_hand_throw_table_data;
const void *old_honda_head_throw_table_data;
const void *old_honda_normal_stand_kick_table_data;
const void *old_honda_normal_crouch_table_data;
const void *old_honda_normal_crouch_step_table_data;
const void *old_honda_special_move_state_table_data;
const void *old_honda_sumo_smash_table_data;
const void *old_honda_sumo_smash_sub_0_data_data;
const void *old_honda_sumo_smash_start_accel_x_data;
const void *old_honda_sumo_smash_start_vel_y_data;
const void *old_honda_sumo_smash_start_accel_y_data;
const void *old_honda_headbutt_table_data;
const void *old_honda_headbutt_sub_0_data_data;
const void *old_honda_hundred_hand_slap_table_data;
const void *old_honda_hyakuretsu_harite_sub_4_data_data;
const void *old_blanka_vertical_rolling_motion_table_data;
const void *old_blanka_vertical_rolling_motion_windows_data;
const void *old_blanka_strength_pick_2_data_data;
const void *old_blanka_motion_driver_table_data;
const void *old_blanka_charge_windows_data;
const void *old_blanka_rolling_attack_motion_table_data;
const void *old_blanka_rolling_attack_motion_window_seed_random_data_data;
const void *old_blanka_electric_thunder_motion_table_data;
const void *old_blanka_input_edge_i_table_data;
const void *old_blanka_stand_punch_pick_table_data;
const void *old_blanka_stand_kick_pick_table_data;
const void *old_blanka_input_edge_j_table_data;
const void *old_blanka_input_edge_k_table_data;
const void *old_blanka_jump_attack_pick_table_data;
const void *old_blanka_attack_check_k_kick_table_data;
const void *old_blanka_normal_state_table_data;
const void *old_blanka_normal_stand_table_data;
const void *old_blanka_normal_stand_punch_table_data;
const void *old_blanka_normal_plain_table_data;
const void *old_blanka_normal_anim_group_data;
const void *old_blanka_throw_step_table_data;
const void *old_blanka_stand_kick_step_table_data;
const void *old_blanka_normal_crouch_table_data;
const void *old_blanka_crouch_step_table_data;
const void *old_blanka_special_move_state_table_data;
const void *old_blanka_vertical_rolling_table_data;
const void *player_land_recover_start_data_data;
const void *old_blanka_backstep_rolling_table_data;
const void *old_blanka_kind_move_state_86_6_sub_0_data_data;
const void *old_blanka_backstep_rolling_start_accel_x_data;
const void *old_blanka_backstep_rolling_start_vel_y_data;
const void *old_blanka_backstep_rolling_start_accel_y_data;
const void *old_blanka_kind_move_state_86_6_sub_6_data_data;
const void *old_blanka_backstep_rolling_takeoff_accel_x_data;
const void *old_blanka_backstep_rolling_takeoff_vel_y_data;
const void *old_blanka_backstep_rolling_takeoff_accel_y_data;
const void *old_blanka_rolling_attack_table_data;
const void *old_blanka_rolling_attack_sub_0_data_data;
const void *old_blanka_rolling_attack_sub_2_data_data;
const void *old_blanka_kind_move_state_86_2_table_data;
const void *old_blanka_kind_move_state_86_2_sub_4_data_data;
const void *old_guile_sonic_boom_motion_table_data;
const void *old_guile_sonic_boom_motion_windows_data;
const void *old_guile_motion_driver_table_data;
const void *old_guile_charge_windows_data;
const void *old_guile_input_edge_i_table_data;
const void *old_guile_stand_punch_pick_table_data;
const void *old_guile_stand_kick_pick_table_data;
const void *old_guile_input_edge_j_table_data;
const void *old_guile_crouch_punch_pick_table_data;
const void *old_guile_crouch_kick_pick_table_data;
const void *old_guile_input_edge_k_table_data;
const void *old_guile_jump_punch_pick_table_data;
const void *old_guile_jump_kick_pick_table_data;
const void *old_guile_normal_state_table_data;
const void *old_guile_normal_stand_table_data;
const void *old_guile_normal_stand_punch_table_data;
const void *old_guile_crouch_light_punch_chain_table_data;
const void *old_guile_crouch_light_kick_chain_table_data;
const void *old_guile_medium_throw_table_data;
const void *old_guile_heavy_throw_table_data;
const void *old_guile_normal_stand_kick_table_data;
const void *old_guile_hop_table_data;
const void *old_guile_normal_plain_4_copy_b_table_data;
const void *old_guile_normal_plain_2_table_data;
const void *old_guile_normal_crouch_table_data;
const void *old_guile_normal_crouch_punch_table_data;
const void *old_guile_chain_normal_step_table_data;
const void *old_guile_stand_light_kick_chain_table_data;
const void *old_guile_normal_crouch_kick_table_data;
const void *old_guile_stand_light_punch_chain_table_data;
const void *old_guile_normal_plain_table_data;
const void *old_guile_air_throw_table_data;
const void *old_guile_air_punch_throw_table_data;
const void *old_guile_air_kick_throw_table_data;
const void *old_guile_special_move_state_table_data;
const void *old_guile_sonic_boom_table_data;
const void *old_guile_flash_kick_table_data;
const void *old_guile_flash_kick_start_vel_x_data;
const void *old_guile_flash_kick_start_vel_y_data;
const void *old_guile_flash_kick_start_accel_y_data;
const void *old_chun_kikoken_motion_table_data;
const void *old_chun_move_b0_windows_data;
const void *old_chun_kikoken_strength_pick_data_data;
const void *old_chun_spinning_bird_kick_motion_table_data;
const void *old_chun_spinning_bird_kick_motion_windows_data;
const void *old_chun_motion_driver_table_data;
const void *old_chun_input_edge_i_table_data;
const void *old_chun_stand_punch_pick_table_data;
const void *old_chun_stand_kick_pick_table_data;
const void *old_chun_input_edge_j_table_data;
const void *old_chun_input_edge_k_table_data;
const void *old_chun_jump_punch_pick_table_data;
const void *old_chun_jump_kick_pick_table_data;
const void *old_chun_normal_state_table_data;
const void *old_chun_normal_stand_table_data;
const void *old_chun_normal_stand_punch_table_data;
const void *old_chun_normal_plain_table_data;
const void *old_chun_anim_group_data;
const void *old_chun_throw_step_table_data;
const void *old_chun_normal_stand_kick_table_data;
const void *old_chun_kick_hop_table_data;
const void *old_chun_flip_kick_table_data;
const void *old_chun_normal_crouch_table_data;
const void *old_chun_normal_crouch_step_table_data;
const void *old_chun_normal_jump_table_data;
const void *old_chun_air_throw_table_data;
const void *old_chun_special_move_state_table_data;
const void *old_chun_kikoken_table_data;
const void *old_chun_spinning_bird_kick_table_data;
const void *old_chun_spinning_bird_kick_leap_spinning_bird_kick_speed_data;
const void *old_chun_spinning_bird_kick_leap_spinning_bird_kick_accel_data;
const void *old_chun_spinning_bird_kick_leap_spinning_bird_kick_duration_data;
const void *old_chun_spin_frame_set_data_data;
const void *old_chun_spinning_bird_kick_substate_table_data;
const void *old_chun_spinning_bird_kick_sub_2_data_data;
const void *old_chun_hyakuretsu_kyaku_table_data;
const void *old_chun_hyakuretsu_kyaku_sub_4_data_data;
const void *old_zangief_reversal_entry_e_table_data;
const void *old_zangief_spinning_pile_driver_motion_table_data;
const void *old_zangief_spin_second_dir_data_data;
const void *old_zangief_spinning_pile_driver_motion_2_spinning_pile_driver_first_dir_data_data;
const void *old_zangief_spin_next_dir_data_data;
const void *old_zangief_spinning_pile_driver_motion_6_data_data;
const void *old_zangief_grab_throw_id_data;
const void *old_zangief_spinning_pile_driver_motion_windows_data;
const void *old_zangief_motion_driver_table_data;
const void *old_zangief_spin_dir_b_data_data;
const void *old_zangief_spin_dir_b_flying_power_bomb_first_dir_data_data;
const void *old_zangief_spin_dir_c_data_data;
const void *old_zangief_spin_last_dir_data_data;
const void *old_zangief_flying_power_bomb_strength_data_data;
const void *old_zangief_spin_windows_data;
const void *old_zangief_input_edge_i_table_data;
const void *old_zangief_stand_punch_pick_table_data;
const void *old_zangief_crouch_punch_pick_table_data;
const void *old_zangief_input_edge_j_table_data;
const void *old_zangief_stand_kick_pick_table_data;
const void *old_zangief_input_edge_k_table_data;
const void *old_zangief_jump_punch_pick_table_data;
const void *old_zangief_jump_kick_pick_table_data;
const void *old_zangief_normal_state_table_data;
const void *old_zangief_normal_stand_table_data;
const void *old_zangief_normal_stand_punch_table_data;
const void *old_zangief_normal_plain_table_data;
const void *old_zangief_anim_group_data;
const void *old_zangief_hold_throw_table_data;
const void *old_zangief_normal_action_stand_punch_action_step_a_start_mash_counter_data;
const void *old_zangief_normal_action_stand_punch_action_step_a_start_hold_move_mash_counter_data;
const void *old_zangief_normal_action_stand_punch_action_step_a_start_hold_timer_data;
const void *old_zangief_hold_mash_data_data;
const void *old_zangief_hold_mash_data_2_data;
const void *old_zangief_hold_mash_data_3_data;
const void *old_zangief_hold_mash_data_4_data;
const void *old_zangief_hold_mash_data_5_data;
const void *old_zangief_normal_action_stand_punch_action_step_a_start_pending_damage_class_data;
const void *old_zangief_normal_action_stand_punch_action_step_a_start_anim_group_data;
const void *old_zangief_punch_leap_table_data;
const void *old_zangief_normal_stand_kick_table_data;
const void *old_zangief_kick_throw_table_data;
const void *old_zangief_normal_crouch_table_data;
const void *old_zangief_normal_crouch_punch_table_data;
const void *old_zangief_normal_crouch_kick_table_data;
const void *old_zangief_normal_jump_table_data;
const void *old_zangief_punch_air_throw_table_data;
const void *old_zangief_kick_air_throw_table_data;
const void *old_zangief_special_move_state_table_data;
const void *old_zangief_double_lariat_table_data;
const void *old_zangief_quick_double_lariat_table_data;
const void *old_zangief_spinning_pile_driver_table_2_data;
const void *old_zangief_cpu_kick_takeoff_vel_x_data;
const void *old_zangief_cpu_kick_takeoff_accel_x_data;
const void *old_zangief_cpu_kick_takeoff_vel_y_data;
const void *old_zangief_cpu_kick_takeoff_accel_y_data;
const void *old_zangief_cpu_normal_e_phase_2_sub_8_data_data;
const void *old_zangief_cpu_kick_hit_damage_variance_row_data;
const void *old_zangief_cpu_kick_hit_damage_variance_row_hurt_data;
const void *old_zangief_punch_throw_check_table_data;
const void *old_zangief_spinning_pile_driver_table_data;
const void *old_zangief_spinning_pile_driver_sub_0_data_data;
const void *old_zangief_flying_power_bomb_table_data;
const void *old_zangief_flying_power_bomb_substate_table_data;
const void *old_zangief_flying_power_bomb_by_grab_table_data;
const void *old_zangief_flying_power_bomb_strength_0_start_flying_power_bomb_timer_data;
const void *old_zangief_flying_power_bomb_strength_0_start_vel_x_data;
const void *old_zangief_flying_power_bomb_strength_0_start_accel_x_data;
const void *old_zangief_flying_power_bomb_strength_0_start_flying_power_bomb_reach_data;
const void *old_zangief_flying_power_bomb_move_state_99_0_sub_2_data_data;
const void *old_zangief_flying_power_bomb_by_grab_table_2_data;
const void *old_zangief_flying_power_bomb_move_state_99_0_sub_2_b_data_data;
const void *old_zangief_flying_power_bomb_strength_0_takeoff_vel_x_data;
const void *old_zangief_flying_power_bomb_strength_0_takeoff_accel_x_data;
const void *old_zangief_flying_power_bomb_strength_0_takeoff_vel_y_data;
const void *old_zangief_flying_power_bomb_strength_0_takeoff_accel_y_data;
const void *old_zangief_flying_power_bomb_move_state_99_0_sub_e_data_data;
const void *old_zangief_flying_power_bomb_slam_damage_variance_row_hurt_data;
const void *old_zangief_atomic_suplex_slam_data_2_data;
const void *old_dhalsim_reversal_entry_e_table_data;
const void *old_dhalsim_yoga_teleport_motion_table_data;
const void *old_dhalsim_yoga_teleport_window_pick_yoga_teleport_motion_window_data;
const void *old_dhalsim_move_dispatch_84_table_data;
const void *old_dhalsim_strength_pick_84_data_data;
const void *old_dhalsim_yoga_flame_data_data;
const void *old_dhalsim_motion_driver_table_data;
const void *old_dhalsim_strength_pick_data_data;
const void *old_dhalsim_yoga_fire_motion_windows_data;
const void *old_dhalsim_input_edge_i_table_data;
const void *old_dhalsim_stand_punch_pick_table_data;
const void *old_dhalsim_stand_kick_pick_table_data;
const void *old_dhalsim_input_edge_j_table_data;
const void *old_dhalsim_crouch_punch_pick_table_data;
const void *old_dhalsim_crouch_kick_pick_table_data;
const void *normal_action_mode_dispatch_n_table_data;
const void *old_dhalsim_normal_stand_table_data;
const void *old_dhalsim_normal_stand_punch_table_data;
const void *substate_dispatch_arm_2a_table_data;
const void *action_anim_set_by_mode_f_data_data;
const void *old_dhalsim_normal_action_stand_punch_action_step_c_table_data;
const void *old_dhalsim_normal_action_stand_punch_action_step_e_table_data;
const void *old_dhalsim_normal_stand_kick_table_data;
const void *old_dhalsim_normal_crouch_table_data;
const void *old_dhalsim_normal_crouch_punch_table_data;
const void *old_dhalsim_normal_crouch_kick_table_data;
const void *old_dhalsim_normal_action_crouch_kick_action_step_0_table_data;
const void *old_dhalsim_slide_start_data_data;
const void *old_dhalsim_drill_table_data;
const void *old_dhalsim_special_move_state_table_data;
const void *old_dhalsim_yoga_teleport_table_data;
const void *old_dhalsim_teleport_target_x_data_data;
const void *old_dhalsim_yoga_fire_table_data;
const void *old_dhalsim_yoga_flame_table_data;
const void *old_dictator_devil_reverse_motion_table_data;
const void *old_dictator_move_ac_windows_data;
const void *old_dictator_strength_pick_data_data;
const void *old_dictator_psycho_crusher_motion_table_data;
const void *old_dictator_psycho_crusher_motion_window_seed_random_data_data;
const void *old_dictator_double_knee_press_motion_table_data;
const void *old_dictator_double_knee_press_motion_windows_data;
const void *old_dictator_motion_driver_table_data;
const void *old_dictator_charge_windows_data;
const void *old_dictator_reversal_entry_e_table_data;
const void *old_dictator_input_edge_i_table_data;
const void *old_dictator_stand_punch_pick_table_data;
const void *old_dictator_stand_kick_pick_table_data;
const void *old_dictator_normal_state_table_data;
const void *old_dictator_normal_stand_table_data;
const void *old_dictator_normal_start_table_data;
const void *old_dictator_throw_step_table_data;
const void *old_dictator_slide_table_data;
const void *slide_move_launch_b_vel_x_data;
const void *slide_move_launch_b_accel_x_data;
const void *old_dictator_special_move_state_table_data;
const void *old_dictator_devil_reverse_table_data;
const void *old_dictator_devil_reverse_start_data_data;
const void *old_dictator_devil_reverse_start_accel_x_data;
const void *old_dictator_devil_reverse_start_vel_y_data;
const void *old_dictator_devil_reverse_start_accel_y_data;
const void *old_dictator_psycho_crusher_table_data;
const void *old_dictator_psycho_crusher_start_data_data;
const void *old_dictator_psycho_crusher_windup_vel_x_data;
const void *old_dictator_psycho_crusher_windup_psycho_crusher_distance_data;
const void *old_dictator_psycho_crusher_windup_psycho_crusher_frames_data;
const void *old_dictator_double_knee_press_table_data;
const void *old_dictator_double_knee_press_launch_vel_x_data;
const void *old_dictator_double_knee_press_launch_accel_x_data;
const void *old_dictator_double_knee_press_launch_vel_y_data;
const void *old_dictator_double_knee_press_launch_accel_y_data;
const void *old_dictator_head_stomp_table_data;
const void *old_dictator_head_stomp_follow_up_table_data;
const void *old_dictator_head_stomp_glide_table_data;
const void *old_sagat_reversal_entry_e_table_data;
const void *old_sagat_tiger_knee_motion_table_data;
const void *old_sagat_tiger_knee_strength_pick_data_data;
const void *old_sagat_move_windows_data;
const void *old_sagat_tiger_uppercut_motion_table_data;
const void *old_sagat_tiger_uppercut_strength_pick_data_data;
const void *old_sagat_tiger_uppercut_motion_windows_data;
const void *old_sagat_tiger_shot_motion_table_data;
const void *old_sagat_strength_pick_data_data;
const void *old_sagat_move_88_move_state_windows_data;
const void *old_sagat_motion_driver_table_data;
const void *old_sagat_tiger_knee_strength_pick_4_data_data;
const void *old_sagat_motion_8c_windows_data;
const void *old_sagat_input_edge_i_table_data;
const void *old_sagat_punch_pick_table_data;
const void *old_sagat_normal_state_table_data;
const void *old_sagat_normal_stand_table_data;
const void *old_sagat_normal_run_table_data;
const void *old_sagat_throw_step_table_data;
const void *old_sagat_normal_crouch_table_data;
const void *old_sagat_special_move_state_table_data;
const void *old_sagat_tiger_knee_table_data;
const void *old_sagat_tiger_knee_start_data_data;
const void *old_sagat_tiger_knee_start_accel_x_data;
const void *old_sagat_tiger_knee_start_vel_y_data;
const void *old_sagat_tiger_knee_start_accel_y_data;
const void *old_sagat_tiger_shot_table_data;
const void *old_sagat_tiger_uppercut_table_data;
const void *old_sagat_tiger_uppercut_start_data_data;
const void *old_sagat_tiger_uppercut_start_accel_x_data;
const void *old_sagat_tiger_uppercut_start_vel_y_data;
const void *old_sagat_tiger_uppercut_start_accel_y_data;
const void *old_boxer_buffalo_headbutt_motion_table_data;
const void *old_boxer_move_c0_windows_data;
const void *old_boxer_dash_straight_motion_table_data;
const void *old_boxer_dash_straight_motion_window_seed_random_data_data;
const void *old_boxer_charge_command_step_table_data;
const void *old_boxer_dash_upper_motion_windows_data;
const void *old_boxer_turn_punch_motion_table_data;
const void *old_boxer_motion_driver_table_data;
const void *old_boxer_reversal_check_table_data;
const void *old_boxer_input_edge_i_table_data;
const void *old_boxer_attack_check_i_uint16_t_table_data;
const void *old_boxer_normal_step_alt_table_data;
const void *old_boxer_normal_plain_table_data;
const void *old_boxer_throw_step_table_data;
const void *old_boxer_special_move_state_table_data;
const void *old_boxer_buffalo_headbutt_table_data;
const void *old_boxer_buffalo_headbutt_start_vel_x_data;
const void *old_boxer_buffalo_headbutt_start_vel_y_data;
const void *old_boxer_buffalo_headbutt_start_accel_x_data;
const void *old_boxer_buffalo_headbutt_start_accel_y_data;
const void *old_boxer_dash_table_data;
const void *old_boxer_dash_straight_start_vel_x_data;
const void *old_boxer_dash_straight_start_dash_straight_range_data;
const void *old_boxer_dash_straight_dash_accel_x_data;
const void *old_boxer_turn_punch_table_data;
const void *old_boxer_turn_punch_sub_windows_data;
const void *old_boxer_turn_punch_hold_vel_x_data;
const void *old_boxer_turn_punch_hold_accel_x_data;
const void *old_claw_move_dispatch_88_table_data;
const void *old_claw_move_88_move_state_windows_data;
const void *old_claw_strength_pick_data_data;
const void *old_claw_motion_driver_table_data;
const void *old_claw_charge_windows_data;
const void *old_claw_charge_ready_8d_data_data;
const void *old_claw_move_dispatch_90_table_data;
const void *old_claw_move_windows_data;
const void *old_claw_strength_pick_3_data_data;
const void *old_claw_reversal_entry_e_table_data;
const void *old_claw_input_edge_i_table_data;
const void *old_claw_stand_punch_pick_table_data;
const void *old_claw_stand_kick_pick_table_data;
const void *old_claw_normal_state_table_data;
const void *old_claw_normal_stand_table_data;
const void *old_claw_normal_start_table_data;
const void *old_claw_throw_step_table_data;
const void *old_claw_normal_crouch_table_data;
const void *old_claw_normal_crouch_table_2_data;
const void *old_claw_crouch_slide_table_data;
const void *old_claw_air_throw_table_data;
const void *old_claw_special_move_state_table_data;
const void *old_claw_rolling_crystal_flash_table_data;
const void *old_claw_flying_barcelona_attack_table_data;
const void *old_claw_barcelona_jump_table_data;
const void *old_claw_barcelona_flight_table_data;
const void *old_claw_izuna_drop_table_data;
const void *old_claw_sky_high_claw_table_data;
const void *old_claw_sky_high_claw_dive_table_data;
const void *old_claw_sky_high_claw_sub_2_anim_start_vel_x_data;
const void *old_claw_sky_high_claw_sub_2_anim_start_vel_y_data;
const void *old_claw_sky_high_claw_sub_2_anim_start_accel_x_data;
const void *old_claw_sky_high_claw_sub_2_anim_start_accel_y_data;
const void *old_claw_sky_high_claw_flight_data_data;
const void *old_claw_back_flip_punches_table_data;
const void *old_claw_back_flip_kicks_table_data;
const void *old_cammy_reversal_entry_e_table_data;
const void *old_cammy_cannon_spike_motion_table_data;
const void *old_cammy_cannon_spike_strength_pick_data_data;
const void *old_cammy_move_windows_data;
const void *old_cammy_spiral_arrow_motion_table_data;
const void *old_cammy_strength_pick_data_data;
const void *old_cammy_spiral_arrow_motion_spiral_arrow_motion_window_data;
const void *old_cammy_motion_driver_table_data;
const void *old_cammy_spinning_knuckle_strength_pick_data_data;
const void *old_cammy_motion_a2_windows_data;
const void *old_cammy_input_edge_i_table_data;
const void *old_cammy_stand_punch_pick_table_data;
const void *old_cammy_stand_kick_pick_table_data;
const void *old_cammy_input_edge_k_table_data;
const void *old_cammy_jump_normal_pick_table_data;
const void *old_cammy_attack_check_k_kick_table_data;
const void *old_cammy_normal_state_table_data;
const void *old_cammy_normal_stand_table_data;
const void *old_cammy_normal_stand_punch_table_data;
const void *old_cammy_normal_step_table_data;
const void *old_cammy_normal_crouch_table_data;
const void *old_cammy_air_throw_table_data;
const void *old_cammy_normal_plain_table_data;
const void *old_cammy_normal_step_phase_animation_start_b_normal_anim_group_data;
const void *old_cammy_punch_throw_table_data;
const void *old_cammy_kick_throw_table_data;
const void *old_cammy_air_punch_throw_table_data;
const void *old_cammy_air_kick_throw_table_data;
const void *old_cammy_special_move_state_table_data;
const void *old_cammy_spiral_arrow_table_data;
const void *old_cammy_spiral_arrow_takeoff_vel_x_data;
const void *old_cammy_spiral_arrow_takeoff_accel_x_data;
const void *old_cammy_spiral_arrow_takeoff_vel_y_data;
const void *old_cammy_spiral_arrow_takeoff_accel_y_data;
const void *old_cammy_spiral_arrow_sub_4_data_data;
const void *old_cammy_spiral_arrow_land_accel_x_data;
const void *old_cammy_projectile_random_data_data;
const void *old_cammy_projectile_random_data_2_data;
const void *old_cammy_cannon_spike_table_data;
const void *old_cammy_cannon_spike_takeoff_vel_x_data;
const void *old_cammy_cannon_spike_takeoff_accel_x_data;
const void *old_cammy_cannon_spike_takeoff_vel_y_data;
const void *old_cammy_cannon_spike_takeoff_accel_y_data;
const void *old_cammy_cannon_spike_sub_2_data_data;
const void *old_cammy_cannon_spike_sub_4_data_data;
const void *old_cammy_cannon_spike_flight_vel_y_data;
const void *old_cammy_cannon_spike_flight_accel_y_data;
const void *old_cammy_cannon_spike_sub_6_data_data;
const void *old_cammy_spinning_knuckle_table_data;
const void *old_cammy_spinning_knuckle_takeoff_vel_x_data;
const void *old_cammy_spinning_knuckle_takeoff_accel_x_data;
const void *old_cammy_spinning_knuckle_takeoff_vel_y_data;
const void *old_cammy_spinning_knuckle_takeoff_accel_y_data;
const void *old_hawk_reversal_entry_e_table_data;
const void *old_hawk_tomahawk_buster_motion_table_data;
const void *old_hawk_tomahawk_buster_strength_pick_data_data;
const void *old_hawk_move_windows_data;
const void *old_hawk_move_dispatch_9a_table_data;
const void *old_hawk_move_9a_2_data_data;
const void *old_hawk_mexican_typhoon_motion_2_mexican_typhoon_rotation_data_data;
const void *old_hawk_move_9a_4_data_data;
const void *old_hawk_move_9a_6_data_data;
const void *old_hawk_move_9a_windows_data;
const void *old_hawk_input_edge_i_table_data;
const void *old_hawk_stand_punch_pick_table_data;
const void *old_hawk_stand_kick_pick_table_data;
const void *old_hawk_input_edge_j_table_data;
const void *old_hawk_input_edge_k_table_data;
const void *old_hawk_jump_punch_pick_table_data;
const void *old_hawk_jump_kick_pick_table_data;
const void *old_hawk_normal_state_table_data;
const void *old_hawk_normal_stand_table_data;
const void *old_hawk_normal_stand_punch_table_data;
const void *old_hawk_normal_stand_kick_table_data;
const void *old_hawk_normal_crouch_table_data;
const void *old_hawk_normal_plain_table_data;
const void *old_hawk_normal_action_phase_animation_start_b_normal_anim_group_data;
const void *old_hawk_punch_throw_table_data;
const void *old_hawk_hold_throw_table_data;
const void *old_hawk_special_move_state_table_data;
const void *old_hawk_tomahawk_buster_table_data;
const void *old_hawk_tomahawk_buster_sub_2_data_data;
const void *old_hawk_tomahawk_buster_takeoff_accel_x_data;
const void *old_hawk_tomahawk_buster_takeoff_vel_y_data;
const void *old_hawk_tomahawk_buster_takeoff_accel_y_data;
const void *old_hawk_condor_dive_table_data;
const void *old_hawk_mexican_typhoon_table_data;
const void *old_hawk_mexican_typhoon_sub_2_data_data;
const void *old_hawk_mexican_typhoon_takeoff_accel_x_data;
const void *old_hawk_mexican_typhoon_takeoff_vel_y_data;
const void *old_hawk_mexican_typhoon_takeoff_accel_y_data;
const void *old_hawk_mexican_typhoon_sub_4_data_data;
const void *old_hawk_mexican_typhoon_ascend_accel_y_data;
const void *old_hawk_mexican_typhoon_sub_8_data_data;
const void *old_fei_reversal_entry_e_table_data;
const void *old_fei_rekkaken_motion_table_data;
const void *old_fei_rekkaken_strength_pick_data_data;
const void *old_fei_move_windows_data;
const void *old_fei_motion_driver_table_data;
const void *old_fei_strength_pick_data_data;
const void *old_fei_motion_windows_data;
const void *old_fei_input_edge_i_table_data;
const void *old_fei_punch_pick_table_data;
const void *old_fei_kick_pick_table_data;
const void *old_fei_input_edge_j_table_data;
const void *old_fei_crouch_normal_pick_table_data;
const void *old_fei_attack_check_j_kick_table_data;
const void *old_fei_input_edge_k_table_data;
const void *old_fei_jump_normal_pick_table_data;
const void *old_fei_attack_check_k_kick_table_data;
const void *old_fei_normal_state_table_data;
const void *old_fei_normal_stand_table_data;
const void *old_fei_normal_crouch_table_data;
const void *old_fei_normal_stand_punch_table_data;
const void *old_fei_normal_stand_kick_table_data;
const void *old_fei_crouch_step_table_data;
const void *old_fei_normal_action_crouch_kick_table_data;
const void *old_fei_normal_plain_table_data;
const void *character_shared_action_phase_animation_start_substate_arm_data_data;
const void *old_fei_hop_kick_table_data;
const void *old_fei_leap_kick_table_data;
const void *old_fei_punch_throw_table_data;
const void *old_fei_kick_throw_table_data;
const void *old_fei_special_move_state_table_data;
const void *old_fei_rekka_chain_motion_table_data;
const void *old_fei_rekka_strength_pick_data_data;
const void *old_fei_motion_d_df_f_punch_move_state_a0_windows_data;
const void *old_fei_rekkaken_table_data;
const void *old_fei_rekkaken_sub_4_table_data;
const void *old_fei_rekkaken_sub_6_table_data;
const void *old_fei_rekkaken_sub_8_table_data;
const void *old_fei_rekkaken_sub_8_state_variant_6_data_data;
const void *old_fei_rekka_hit_motion_set_data_data;
const void *old_fei_rekka_hit_motion_set_accel_x_data;
const void *old_fei_rekka_hit_motion_set_rekka_phase_1_frames_data;
const void *old_fei_rekka_hit_motion_set_rekka_phase_2_frames_data;
const void *old_fei_rekka_hit_motion_set_rekka_phase_3_frames_data;
const void *old_fei_rekka_hit_motion_set_rekka_phase_4_frames_data;
const void *old_fei_shien_kyaku_table_data;
const void *old_fei_shien_kyaku_start_vel_x_data;
const void *old_fei_shien_kyaku_start_accel_x_data;
const void *old_fei_shien_kyaku_start_vel_y_data;
const void *old_fei_shien_kyaku_start_accel_y_data;
const void *old_deejay_reversal_entry_e_table_data;
const void *old_deejay_double_rolling_sobat_motion_table_data;
const void *old_deejay_move_windows_data;
const void *old_deejay_double_rolling_sobat_strength_pick_data_data;
const void *old_deejay_machine_gun_upper_motion_table_data;
const void *old_deejay_machine_gun_upper_motion_4_machine_gun_upper_motion_window_data;
const void *old_deejay_machine_gun_upper_strength_pick_data_data;
const void *old_deejay_motion_driver_table_data;
const void *old_deejay_charge_windows_data;
const void *old_deejay_air_slasher_strength_pick_data_data;
const void *old_deejay_input_edge_i_table_data;
const void *old_deejay_stand_punch_pick_table_data;
const void *old_deejay_stand_kick_pick_table_data;
const void *old_deejay_input_edge_j_table_data;
const void *old_deejay_crouch_punch_pick_table_data;
const void *old_deejay_crouch_kick_pick_table_data;
const void *old_deejay_input_edge_k_table_data;
const void *old_deejay_jump_punch_pick_table_data;
const void *old_deejay_jump_kick_pick_table_data;
const void *old_deejay_normal_state_table_data;
const void *old_deejay_normal_stand_table_data;
const void *old_deejay_normal_crouch_table_data;
const void *old_deejay_normal_stand_punch_table_data;
const void *old_deejay_normal_stand_kick_table_data;
const void *old_deejay_normal_crouch_punch_table_data;
const void *old_deejay_normal_crouch_kick_table_data;
const void *old_deejay_slide_kick_table_data;
const void *old_deejay_normal_plain_table_data;
const void *old_deejay_normal_action_phase_animation_start_anim_group_data;
const void *old_deejay_punch_throw_table_data;
const void *old_deejay_kick_throw_table_data;
const void *old_deejay_special_move_state_table_data;
const void *old_deejay_double_rolling_sobat_table_data;
const void *old_deejay_double_rolling_sobat_start_vel_x_data;
const void *old_deejay_double_rolling_sobat_start_accel_x_data;
const void *old_deejay_double_rolling_sobat_start_vel_y_data;
const void *old_deejay_double_rolling_sobat_start_accel_y_data;
const void *old_deejay_machine_gun_upper_table_data;
const void *old_deejay_machine_gun_upper_start_machine_gun_upper_press_window_length_data;
const void *old_deejay_machine_gun_upper_start_machine_gun_upper_loops_left_data;
const void *old_deejay_machine_gun_upper_sub_2_data_data;
const void *old_deejay_air_slasher_table_data;
const void *akuma_reversal_entry_e_table_data;
const void *akuma_move_dispatch_9e_table_data;
const void *akuma_ashura_senku_windows_data;
const void *akuma_tatsumaki_motion_table_data;
const void *akuma_tatsumaki_strength_pick_data_data;
const void *akuma_button_mash_poll_windows_data;
const void *akuma_goshoryuken_motion_table_data;
const void *akuma_goshoryuken_strength_pick_data_data;
const void *akuma_dir_seq_poll_windows_data;
const void *akuma_motion_driver_table_data;
const void *akuma_gou_hadouken_strength_pick_data_data;
const void *akuma_motion_windows_data;
const void *akuma_shakunetsu_hadouken_motion_dispatch_table_data;
const void *akuma_tatsumaki_strength_pick_4_data_data;
const void *akuma_shakunetsu_hadouken_motion_windows_data;
const void *akuma_input_edge_i_table_data;
const void *akuma_stand_punch_pick_table_data;
const void *akuma_stand_kick_pick_table_data;
const void *akuma_input_edge_k_table_data;
const void *akuma_jump_kick_pick_table_data;
const void *akuma_normal_state_table_data;
const void *akuma_normal_stand_table_data;
const void *akuma_normal_stand_punch_table_data;
const void *akuma_normal_step_table_data;
const void *akuma_normal_crouch_table_data;
const void *akuma_throw_step_table_data;
const void *akuma_normal_plain_table_data;
const void *akuma_normal_step_phase_animation_start_b_normal_anim_group_data;
const void *akuma_special_move_state_table_data;
const void *akuma_ashura_senku_table_data;
const void *akuma_ashura_senku_glide_start_vel_x_data;
const void *akuma_ashura_senku_glide_start_accel_x_data;
const void *akuma_ashura_senku_glide_start_ashura_senku_stop_speed_data;
const void *akuma_gou_hadouken_table_data;
const void *akuma_gou_hadouken_table_2_data;
const void *akuma_goshoryuken_table_data;
const void *akuma_goshoryuken_start_data_data;
const void *akuma_goshoryuken_start_accel_x_data;
const void *akuma_goshoryuken_start_vel_y_data;
const void *akuma_goshoryuken_start_accel_y_data;
const void *akuma_tatsumaki_table_data;
const void *akuma_tatsumaki_start_data_data;
const void *akuma_tatsumaki_substate_table_data;
const void *akuma_tatsumaki_start_b_vel_x_data;
const void *akuma_win_pose_table_data;
const void *ryu_cpu_attack_table_data;
const void *ryu_cpu_stand_table_data;
const void *ryu_cpu_stand_punch_table_data;
const void *ryu_cpu_punch_light_table_data;
const void *ryu_cpu_punch_medium_table_data;
const void *ryu_cpu_punch_heavy_table_data;
const void *ryu_cpu_stand_kick_table_data;
const void *ryu_cpu_kick_light_table_data;
const void *ryu_cpu_kick_medium_table_data;
const void *ryu_cpu_kick_heavy_table_data;
const void *ryu_cpu_crouch_table_data;
const void *ryu_cpu_attack_table_2_data;
const void *ryu_cpu_shinku_hadouken_table_data;
const void *ryu_cpu_hadouken_table_data;
const void *ryu_cpu_shoryuken_table_data;
const void *ryu_cpu_shoryuken_start_data_data;
const void *stand_action_phase_4_start_accel_x_data;
const void *stand_action_phase_4_start_vel_y_data;
const void *stand_action_phase_4_start_accel_y_data;
const void *ryu_cpu_air_tatsumaki_table_data;
const void *stand_action_phase_6_start_data_data;
const void *ryu_cpu_tatsumaki_table_data;
const void *stand_action_kick_start_vel_x_data;
const void *honda_cpu_dispatch_table_data;
const void *honda_cpu_stand_normal_table_data;
const void *honda_cpu_headbutt_table_data;
const void *honda_cpu_punch_light_table_data;
const void *honda_cpu_punch_medium_table_data;
const void *honda_cpu_hand_throw_table_data;
const void *honda_cpu_punch_heavy_table_data;
const void *honda_cpu_head_throw_table_data;
const void *honda_cpu_stand_kick_table_data;
const void *honda_cpu_kick_light_table_data;
const void *honda_cpu_kick_medium_table_data;
const void *honda_cpu_kick_heavy_table_data;
const void *honda_cpu_crouch_table_data;
const void *honda_cpu_dispatch_table_2_data;
const void *honda_cpu_sumo_smash_table_data;
const void *honda_cpu_sumo_smash_start_data_data;
const void *honda_cpu_phase_4_start_accel_x_data;
const void *honda_cpu_phase_4_start_vel_y_data;
const void *honda_cpu_phase_4_start_accel_y_data;
const void *honda_cpu_punch_table_data;
const void *honda_cpu_punch_animate_oni_muso_motion_window_data;
const void *honda_cpu_punch_animate_vel_x_data;
const void *honda_cpu_punch_animate_accel_x_data;
const void *honda_cpu_punch_sub_4_data_data;
const void *honda_cpu_oicho_throw_table_data;
const void *honda_cpu_phase_8_hit_data_data;
const void *honda_cpu_phase_8_hit_damage_variance_row_data;
const void *honda_cpu_phase_8_hit_damage_variance_row_hurt_data;
const void *honda_cpu_phase_8_sub_6_data_data;
const void *honda_cpu_phase_8_land_damage_variance_row_data;
const void *honda_cpu_phase_8_land_damage_variance_row_hurt_data;
const void *honda_cpu_oni_muso_table_data;
const void *honda_cpu_kick_table_data;
const void *honda_cpu_headbutt_start_data_data;
const void *blanka_cpu_dispatch_table_data;
const void *blanka_cpu_stand_normal_table_data;
const void *blanka_cpu_punch_table_data;
const void *blanka_cpu_punch_light_table_data;
const void *blanka_cpu_punch_medium_table_data;
const void *blanka_cpu_punch_heavy_table_data;
const void *blanka_cpu_kick_0AAA62_table_data;
const void *blanka_cpu_kick_light_table_data;
const void *blanka_cpu_kick_medium_table_data;
const void *blanka_cpu_kick_heavy_table_data;
const void *blanka_cpu_crouch_normal_table_data;
const void *blanka_cpu_dispatch_table_2_data;
const void *blanka_cpu_ground_shave_rolling_table_data;
const void *blanka_cpu_frame_select_table_data;
const void *blanka_cpu_segment_next_data_data;
const void *blanka_cpu_segment_next_vel_x_data;
const void *blanka_cpu_segment_next_accel_x_data;
const void *blanka_cpu_shiver_data_data;
const void *blanka_cpu_hop_table_data;
const void *blanka_cpu_phase_8_substate_table_data;
const void *blanka_cpu_backstep_rolling_table_data;
const void *blanka_cpu_backstep_rolling_start_data_data;
const void *blanka_cpu_phase_4_start_accel_x_data;
const void *blanka_cpu_phase_4_start_vel_y_data;
const void *blanka_cpu_phase_4_start_accel_y_data;
const void *blanka_cpu_phase_4_sub_6_data_data;
const void *blanka_cpu_phase_4_takeoff_6_accel_x_data;
const void *blanka_cpu_phase_4_takeoff_6_vel_y_data;
const void *blanka_cpu_phase_4_takeoff_6_accel_y_data;
const void *blanka_cpu_vertical_rolling_table_data;
const void *blanka_cpu_kick_table_data;
const void *blanka_cpu_kick_start_data_data;
const void *blanka_cpu_kick_sub_2_data_data;
const void *player_stand_request_pose_data_data;
const void *blanka_cpu_electric_thunder_table_data;
const void *guile_cpu_dispatch_table_data;
const void *guile_cpu_stand_normal_table_data;
const void *guile_cpu_punch_table_data;
const void *guile_cpu_punch_start_table_data;
const void *guile_normal_stand_kick_table_data;
const void *guile_cpu_medium_throw_table_data;
const void *guile_cpu_heavy_throw_table_data;
const void *guile_cpu_kick_table_data;
const void *guile_cpu_kick_start_table_data;
const void *guile_cpu_kick_run_table_data;
const void *guile_cpu_leap_table_data;
const void *guile_cpu_slide_table_data;
const void *guile_cpu_crouch_normal_table_data;
const void *guile_cpu_crouch_punch_table_data;
const void *guile_cpu_crouch_start_table_data;
const void *guile_normal_crouch_punch_table_data;
const void *guile_cpu_crouch_kick_table_data;
const void *guile_cpu_crouch_kick_start_table_data;
const void *guile_normal_crouch_kick_table_data;
const void *guile_cpu_jump_attack_start_table_data;
const void *cpu_action_setup_phase_a_punch_table_data;
const void *cpu_action_setup_phase_a_kick_table_data;
const void *guile_cpu_air_throw_try_table_data;
const void *guile_cpu_jump_table_data;
const void *guile_cpu_air_punch_throw_table_data;
const void *guile_cpu_air_kick_throw_table_data;
const void *guile_cpu_dispatch_table_2_data;
const void *guile_cpu_double_somersault_table_data;
const void *guile_cpu_sonic_boom_table_data;
const void *guile_cpu_flash_kick_table_data;
const void *guile_cpu_flash_kick_start_data_data;
const void *guile_cpu_kick_start_vel_y_data;
const void *guile_cpu_kick_start_accel_y_data;
const void *ken_cpu_attack_table_data;
const void *ken_cpu_jump_throw_table_data;
const void *ken_cpu_stand_table_data;
const void *ken_cpu_punch_table_data;
const void *ken_cpu_punch_light_table_data;
const void *ken_cpu_kick_heavy_table_data;
const void *ken_cpu_punch_strong_table_data;
const void *ken_cpu_kick_table_data;
const void *ken_cpu_kick_light_table_data;
const void *ken_cpu_kick_medium_table_data;
const void *ken_stand_action_stand_kick_heavy_table_data;
const void *ken_cpu_crouch_table_data;
const void *ken_cpu_attack_table_2_data;
const void *ken_cpu_shoryureppa_table_data;
const void *ken_cpu_crazy_kick_table_data;
const void *ken_stand_action_phase_8_sub_2_data_data;
const void *ken_stand_action_phase_8_sub_4_data_data;
const void *ken_cpu_hadouken_table_data;
const void *ken_cpu_shoryuken_table_data;
const void *ken_cpu_shoryuken_start_data_data;
const void *ken_stand_action_phase_4_start_accel_x_data;
const void *ken_stand_action_phase_4_start_vel_y_data;
const void *ken_stand_action_phase_4_start_accel_y_data;
const void *ken_cpu_air_tatsumaki_table_data;
const void *ken_cpu_tatsumaki_start_0AD044_data_data;
const void *ken_cpu_tatsumaki_table_data;
const void *ken_stand_action_kick_start_vel_x_data;
const void *ken_cpu_tatsumaki_start_data_data;
const void *cpu_action_setup_phase_b_table_data;
const void *cpu_action_setup_phase_b_punch_table_data;
const void *cpu_action_setup_phase_b_kick_table_data;
const void *chun_cpu_dispatch_table_data;
const void *chun_cpu_stand_normal_table_data;
const void *chun_cpu_punch_table_data;
const void *chun_cpu_punch_light_table_data;
const void *chun_cpu_punch_medium_table_data;
const void *chun_cpu_punch_heavy_table_data;
const void *chun_cpu_kick_table_data;
const void *chun_cpu_kick_light_table_data;
const void *chun_cpu_kick_medium_table_data;
const void *chun_cpu_kick_heavy_table_data;
const void *chun_cpu_crouch_normal_table_data;
const void *chun_cpu_crouch_punch_table_data;
const void *chun_cpu_punch_medium_or_heavy_table_data;
const void *chun_cpu_plain_normal_table_data;
const void *chun_cpu_crouch_punch_heavy_table_data;
const void *chun_cpu_crouch_kick_table_data;
const void *chun_cpu_crouch_kick_light_table_data;
const void *chun_cpu_crouch_kick_medium_table_data;
const void *chun_cpu_crouch_kick_heavy_table_data;
const void *chun_cpu_jump_table_data;
const void *player_action_step_anim_sound_data_data;
const void *chun_cpu_dispatch_table_2_data;
const void *chun_cpu_senretsu_kyaku_table_data;
const void *chun_cpu_up_kicks_table_data;
const void *chun_cpu_up_kicks_start_data_data;
const void *chun_cpu_phase_8_start_accel_x_data;
const void *chun_cpu_phase_8_start_vel_y_data;
const void *chun_cpu_phase_8_start_accel_y_data;
const void *chun_cpu_kikoken_table_data;
const void *chun_cpu_spinning_bird_kick_table_data;
const void *chun_cpu_spinning_bird_kick_launch_cpu_spin_speed_data;
const void *chun_cpu_spinning_bird_kick_launch_spinning_bird_kick_duration_data;
const void *chun_cpu_spinning_bird_kick_launch_spinning_bird_kick_frame_timer_halfword_data;
const void *chun_cpu_spin_frame_set_data_data;
const void *chun_cpu_air_spinning_bird_kick_table_data;
const void *chun_cpu_hyakuretsu_kyaku_table_data;
const void *zangief_cpu_jump_attack_start_table_data;
const void *zangief_cpu_jump_attack_punch_table_data;
const void *zangief_cpu_jump_attack_kick_table_data;
const void *zangief_cpu_dispatch_table_data;
const void *zangief_cpu_stand_normal_table_data;
const void *zangief_cpu_stand_punch_table_data;
const void *zangief_cpu_stand_punch_light_table_data;
const void *zangief_cpu_stand_punch_medium_table_data;
const void *zangief_mash_setup_from_table_mash_counter_data;
const void *zangief_mash_setup_from_table_far_action_step_mash_counter_data;
const void *zangief_mash_setup_from_table_hold_timer_data;
const void *zangief_cpu_hold_mash_data_data;
const void *zangief_cpu_hold_start_data_data;
const void *zangief_cpu_hold_mash_data_2_data;
const void *zangief_cpu_hold_mash_data_3_data;
const void *zangief_cpu_hold_mash_data_4_data;
const void *zangief_cpu_hold_mash_data_5_data;
const void *zangief_cpu_stand_punch_heavy_table_data;
const void *zangief_cpu_stand_kick_table_data;
const void *zangief_cpu_stand_kick_light_table_data;
const void *zangief_cpu_stand_kick_medium_table_data;
const void *zangief_cpu_stand_kick_heavy_table_data;
const void *zangief_cpu_crouch_table_data;
const void *zangief_cpu_crouch_punch_table_data;
const void *zangief_cpu_crouch_punch_light_table_data;
const void *zangief_cpu_crouch_punch_medium_table_data;
const void *zangief_cpu_crouch_punch_heavy_table_data;
const void *zangief_cpu_crouch_kick_table_data;
const void *player_action_step_anim_data_data;
const void *zangief_cpu_jump_table_data;
const void *zangief_cpu_punch_air_throw_table_data;
const void *zangief_cpu_kick_air_throw_table_data;
const void *zangief_cpu_dispatch_table_2_data;
const void *zangief_cpu_final_atomic_buster_table_data;
const void *zangief_cpu_banishing_flat_table_data;
const void *zangief_cpu_spinning_pile_driver_table_2_data;
const void *zangief_cpu_spinning_pile_driver_start_data_data;
const void *zangief_cpu_kick_takeoff_vel_x_data;
const void *zangief_cpu_kick_takeoff_accel_x_data;
const void *zangief_cpu_kick_takeoff_vel_y_data;
const void *zangief_cpu_kick_takeoff_accel_y_data;
const void *zangief_cpu_kick_sub_8_data_data;
const void *zangief_cpu_kick_hit_damage_variance_row_data;
const void *zangief_cpu_kick_hit_damage_variance_row_hurt_data;
const void *zangief_cpu_spinning_pile_driver_table_data;
const void *zangief_cpu_spinning_pile_driver_miss_start_data_data;
const void *zangief_cpu_flying_power_bomb_table_data;
const void *zangief_cpu_atomic_suplex_table_data;
const void *zangief_cpu_phase_6_sub_2_state_variant_2_data_data;
const void *zangief_cpu_phase_6_leap_vel_x_data;
const void *zangief_cpu_phase_6_leap_accel_x_data;
const void *zangief_cpu_phase_6_leap_vel_y_data;
const void *zangief_cpu_phase_6_leap_accel_y_data;
const void *zangief_cpu_phase_6_sub_2_state_variant_e_data_data;
const void *zangief_cpu_phase_6_slam_damage_variance_row_hurt_data;
const void *zangief_cpu_atomic_suplex_slam_data_2_data;
const void *zangief_cpu_flying_power_bomb_run_table_data;
const void *zangief_cpu_phase_6_sub_4_state_variant_0_data_data;
const void *zangief_cpu_phase_6_sub_4_anim_start_vel_x_data;
const void *zangief_cpu_phase_6_sub_4_anim_start_accel_x_data;
const void *zangief_cpu_phase_6_sub_4_anim_start_cpu_fab_reach_data;
const void *zangief_cpu_phase_6_sub_4_state_variant_2_data_data;
const void *zangief_cpu_flying_power_bomb_caught_table_data;
const void *dhalsim_cpu_dispatch_table_data;
const void *dhalsim_cpu_stand_normal_table_data;
const void *dhalsim_cpu_punch_table_data;
const void *dhalsim_cpu_punch_light_table_data;
const void *dhalsim_cpu_punch_medium_table_data;
const void *dhalsim_cpu_punch_heavy_table_data;
const void *dhalsim_cpu_kick_table_data;
const void *dhalsim_cpu_stand_kick_light_table_data;
const void *dhalsim_cpu_attack_table_data;
const void *dhalsim_cpu_stand_kick_heavy_table_data;
const void *dhalsim_cpu_crouch_normal_table_data;
const void *dhalsim_cpu_crouch_punch_table_data;
const void *dhalsim_cpu_crouch_punch_light_table_data;
const void *dhalsim_cpu_crouch_punch_medium_table_data;
const void *dhalsim_cpu_crouch_punch_heavy_table_data;
const void *dhalsim_cpu_crouch_kick_table_data;
const void *dhalsim_cpu_crouch_kick_light_table_data;
const void *dhalsim_cpu_crouch_kick_slide_table_data;
const void *dhalsim_cpu_crouch_kick_heavy_table_data;
const void *action_anim_start_data_data;
const void *anim_46_velocity_by_sel_vel_x_data;
const void *dhalsim_cpu_yoga_drill_data_data;
const void *dhalsim_cpu_drill_table_data;
const void *cpu_normal_dispatch_f_table_data;
const void *dhalsim_cpu_yoga_blast_table_data;
const void *dhalsim_cpu_yoga_inferno_table_data;
const void *dhalsim_cpu_yoga_fire_table_data;
const void *dhalsim_cpu_yoga_flame_table_data;
const void *dhalsim_cpu_yoga_teleport_table_data;
const void *dhalsim_teleport_target_x_data_data;
const void *cpu_state_machine_head_table_data;
const void *dictator_cpu_table_data;
const void *dictator_cpu_stand_normal_table_data;
const void *dictator_cpu_punch_table_data;
const void *dictator_cpu_far_or_near_normal_table_data;
const void *dictator_cpu_punch_or_throw_table_data;
const void *dictator_cpu_phase_g_punch_heavy_table_data;
const void *dictator_cpu_kick_table_data;
const void *dictator_cpu_phase_g_kick_light_table_data;
const void *dictator_normal_by_substate_table_data;
const void *dictator_cpu_phase_g_kick_heavy_table_data;
const void *dictator_cpu_crouch_normal_table_data;
const void *dictator_cpu_substate_g_animate_vel_x_data;
const void *dictator_cpu_substate_g_animate_accel_x_data;
const void *dictator_cpu_dispatch_table_data;
const void *dictator_cpu_knee_press_nightmare_table_data;
const void *dictator_cpu_devil_reverse_table_data;
const void *dictator_cpu_phase_8_sub_4_data_data;
const void *dictator_cpu_psycho_crusher_table_data;
const void *dictator_cpu_punch_animate_vel_x_data;
const void *dictator_cpu_punch_animate_double_knee_press_motion_step_halfword_data;
const void *dictator_cpu_punch_animate_psycho_crusher_frames_data;
const void *action_anim_sel_start_data_data;
const void *dictator_cpu_head_stomp_table_data;
const void *dictator_cpu_head_stomp_start_data_data;
const void *dictator_cpu_head_stomp_follow_up_table_data;
const void *dictator_cpu_head_stomp_glide_table_data;
const void *dictator_cpu_double_knee_press_table_data;
const void *dictator_win_pose_table_data;
const void *sagat_win_pose_table_data;
const void *sagat_cpu_table_data;
const void *sagat_cpu_stand_normal_table_data;
const void *sagat_cpu_punch_table_data;
const void *sagat_cpu_punch_light_table_data;
const void *sagat_cpu_punch_medium_table_data;
const void *sagat_cpu_punch_heavy_table_data;
const void *sagat_cpu_kick_table_data;
const void *sagat_cpu_crouch_normal_table_data;
const void *sagat_cpu_dispatch_table_data;
const void *sagat_cpu_tiger_genocide_table_data;
const void *sagat_cpu_tiger_knee_table_data;
const void *sagat_cpu_tiger_knee_start_data_data;
const void *sagat_cpu_phase_6_start_accel_x_data;
const void *sagat_cpu_phase_6_start_vel_y_data;
const void *sagat_cpu_phase_6_start_accel_y_data;
const void *sagat_cpu_tiger_shot_table_data;
const void *sagat_cpu_tiger_uppercut_table_data;
const void *sagat_cpu_tiger_uppercut_start_data_data;
const void *sagat_cpu_phase_4_start_accel_x_data;
const void *sagat_cpu_phase_4_start_vel_y_data;
const void *sagat_cpu_phase_4_start_accel_y_data;
const void *boxer_cpu_dispatch_table_data;
const void *boxer_cpu_stand_normal_table_data;
const void *boxer_cpu_punch_table_data;
const void *boxer_cpu_punch_start_table_data;
const void *boxer_cpu_punch_run_table_data;
const void *boxer_cpu_throw_table_data;
const void *boxer_cpu_kick_table_data;
const void *boxer_cpu_kick_start_table_data;
const void *boxer_cpu_kick_run_table_data;
const void *boxer_cpu_crouch_table_data;
const void *boxer_cpu_crouch_start_table_data;
const void *boxer_cpu_crouch_run_table_data;
const void *boxer_cpu_jump_attack_start_table_data;
const void *boxer_cpu_dispatch_table_2_data;
const void *boxer_cpu_dash_ground_table_data;
const void *boxer_cpu_dash_ground_start_data_data;
const void *boxer_cpu_phase_a_start_dash_upper_motion_window_data;
const void *boxer_cpu_phase_a_start_dash_upper_strength_limit_data;
const void *boxer_cpu_slide_start_accel_x_data;
const void *boxer_cpu_crazy_buffalo_table_data;
const void *boxer_cpu_turn_punch_table_data;
const void *boxer_cpu_punch_sub_windows_data;
const void *boxer_cpu_turn_punch_start_data_data;
const void *boxer_cpu_punch_sub_2_data_data;
const void *boxer_cpu_punch_animate_accel_x_data;
const void *boxer_cpu_dash_table_data;
const void *boxer_cpu_dash_start_data_data;
const void *boxer_cpu_kick_start_dash_straight_motion_step_data;
const void *boxer_cpu_kick_slide_accel_x_data;
const void *boxer_cpu_buffalo_headbutt_table_data;
const void *boxer_cpu_headbutt_start_data_data;
const void *boxer_cpu_phase_8_start_vel_y_data;
const void *boxer_cpu_phase_8_start_accel_x_data;
const void *boxer_cpu_phase_8_start_accel_y_data;
const void *boxer_win_pose_table_data;
const void *winlose_character_pose_j_state_variant_2_table_data;
const void *winlose_character_pose_j_state_variant_2_c7_0_table_data;
const void *claw_cpu_table_data;
const void *claw_cpu_stand_normal_table_data;
const void *claw_cpu_punch_table_data;
const void *claw_cpu_crouch_punch_table_data;
const void *claw_cpu_far_or_near_normal_table_data;
const void *claw_cpu_punch_or_throw_table_data;
const void *claw_cpu_kick_table_data;
const void *claw_cpu_phase_j1_kick_light_table_data;
const void *claw_cpu_phase_j1_kick_medium_table_data;
const void *claw_cpu_phase_j1_kick_heavy_table_data;
const void *claw_cpu_crouch_normal_table_data;
const void *claw_normal_by_substate_table_data;
const void *claw_cpu_crouch_kick_table_data;
const void *claw_cpu_air_throw_table_data;
const void *claw_cpu_dispatch_table_data;
const void *claw_cpu_rolling_crystal_flash_table_data;
const void *claw_cpu_phase_e_takeoff_vel_x_data;
const void *claw_cpu_phase_e_takeoff_accel_x_data;
const void *claw_cpu_phase_e_takeoff_vel_y_data;
const void *claw_cpu_phase_e_takeoff_accel_y_data;
const void *claw_sky_high_claw_dive_table_data;
const void *claw_cpu_flying_barcelona_table_data;
const void *claw_barcelona_jump_table_data;
const void *claw_cpu_barcelona_flight_table_data;
const void *claw_cpu_izuna_drop_table_data;
const void *claw_cpu_rolling_izuna_drop_table_data;
const void *claw_cpu_sky_high_claw_table_data;
const void *claw_cpu_scarlet_terror_table_data;
const void *claw_cpu_phase_a_sub_2_anim_start_vel_x_data;
const void *claw_cpu_phase_a_sub_2_anim_start_vel_y_data;
const void *claw_cpu_phase_a_sub_2_anim_start_accel_x_data;
const void *claw_cpu_phase_a_sub_2_anim_start_accel_y_data;
const void *claw_cpu_scarlet_terror_slide_start_pos_y_data;
const void *claw_cpu_back_flip_punches_table_data;
const void *claw_cpu_back_flip_kicks_table_data;
const void *claw_win_pose_table_data;
const void *cammy_cpu_dispatch_table_data;
const void *cammy_cpu_stand_normal_table_data;
const void *cammy_cpu_punch_table_data;
const void *cammy_cpu_light_normal_table_data;
const void *cammy_cpu_stand_punch_medium_table_data;
const void *cammy_cpu_stand_punch_heavy_table_data;
const void *cammy_cpu_kick_table_data;
const void *cammy_cpu_stand_kick_light_table_data;
const void *cammy_cpu_kick_medium_or_heavy_table_data;
const void *cammy_cpu_punch_medium_or_heavy_table_data;
const void *cammy_cpu_crouch_normal_table_data;
const void *cammy_cpu_dispatch_table_2_data;
const void *cammy_cpu_hooligan_combination_table_data;
const void *cammy_cpu_phase_8_start_data_data;
const void *cammy_cpu_phase_8_sub_2_data_data;
const void *cammy_cpu_phase_8_takeoff_accel_x_data;
const void *cammy_cpu_phase_8_takeoff_vel_y_data;
const void *cammy_cpu_phase_8_takeoff_accel_y_data;
const void *cammy_cpu_hooligan_combination_grab_table_data;
const void *cammy_cpu_hooligan_combination_air_grab_table_data;
const void *cammy_cpu_hooligan_combination_slide_dispatch_table_data;
const void *cammy_cpu_phase_8_sub_c_state_variant_0_data_data;
const void *cammy_cpu_spin_drive_smasher_table_data;
const void *cammy_cpu_spiral_arrow_table_data;
const void *cammy_cpu_punch_takeoff_vel_x_data;
const void *cammy_cpu_punch_takeoff_accel_x_data;
const void *cammy_cpu_punch_takeoff_vel_y_data;
const void *cammy_cpu_punch_takeoff_accel_y_data;
const void *cammy_cpu_punch_sub_4_data_data;
const void *cammy_cpu_punch_land_accel_x_data;
const void *cammy_cpu_slide_dust_data_data;
const void *cpu_characters_cpu_projectile_random_launch_data_data;
const void *cammy_cpu_spinning_knuckle_table_data;
const void *cammy_cpu_phase_4_takeoff_vel_x_data;
const void *cammy_cpu_phase_4_takeoff_accel_x_data;
const void *cammy_cpu_phase_4_takeoff_vel_y_data;
const void *cammy_cpu_phase_4_takeoff_accel_y_data;
const void *cammy_cpu_jump_table_data;
const void *cammy_cpu_air_punch_throw_table_data;
const void *cammy_cpu_air_kick_throw_table_data;
const void *cammy_cpu_cannon_spike_table_data;
const void *cammy_cpu_kick_takeoff_vel_x_data;
const void *cammy_cpu_kick_takeoff_accel_x_data;
const void *cammy_cpu_kick_takeoff_vel_y_data;
const void *cammy_cpu_kick_takeoff_accel_y_data;
const void *cammy_cpu_kick_sub_2_data_data;
const void *cammy_cpu_kick_sub_4_data_data;
const void *cammy_cpu_cannon_spike_flight_vel_y_data;
const void *cammy_cpu_cannon_spike_flight_accel_y_data;
const void *cammy_cpu_kick_sub_6_data_data;
const void *hawk_cpu_jump_attack_start_table_data;
const void *cpu_action_phase_l_punch_table_data;
const void *hawk_cpu_dispatch_table_data;
const void *hawk_cpu_stand_normal_table_data;
const void *hawk_cpu_punch_table_data;
const void *hawk_cpu_punch_light_table_data;
const void *hawk_cpu_punch_medium_table_data;
const void *hawk_cpu_punch_heavy_table_data;
const void *hawk_cpu_kick_table_data;
const void *hawk_cpu_kick_light_table_data;
const void *hawk_cpu_kick_medium_table_data;
const void *hawk_cpu_kick_heavy_table_data;
const void *hawk_cpu_crouch_table_data;
const void *hawk_cpu_dispatch_table_2_data;
const void *hawk_cpu_double_typhoon_table_data;
const void *hawk_cpu_tomahawk_buster_table_data;
const void *hawk_cpu_punch_sub_2_data_data;
const void *hawk_cpu_punch_takeoff_accel_x_data;
const void *hawk_cpu_punch_takeoff_vel_y_data;
const void *hawk_cpu_punch_takeoff_accel_y_data;
const void *hawk_cpu_condor_dive_table_data;
const void *hawk_cpu_mexican_typhoon_table_data;
const void *hawk_cpu_kick_sub_2_data_data;
const void *hawk_cpu_kick_takeoff_accel_x_data;
const void *hawk_cpu_kick_takeoff_vel_y_data;
const void *hawk_cpu_kick_takeoff_accel_y_data;
const void *hawk_cpu_kick_sub_4_data_data;
const void *hawk_cpu_kick_ascend_accel_y_data;
const void *hawk_cpu_kick_sub_8_data_data;
const void *fei_cpu_dispatch_table_data;
const void *fei_cpu_air_throw_table_data;
const void *fei_cpu_stand_normal_table_data;
const void *fei_cpu_punch_table_data;
const void *fei_cpu_light_normal_table_data;
const void *fei_cpu_punch_medium_or_heavy_table_data;
const void *fei_cpu_stand_punch_heavy_table_data;
const void *fei_cpu_kick_table_data;
const void *fei_rekkaken_last_hit_table_data;
const void *fei_cpu_kick_medium_table_data;
const void *fei_cpu_kick_heavy_table_data;
const void *fei_cpu_crouch_normal_table_data;
const void *fei_cpu_dispatch_table_2_data;
const void *fei_cpu_rekku_kyaku_table_data;
const void *fei_cpu_phase_4_sub_2_data_data;
const void *fei_cpu_phase_4_takeoff_accel_x_data;
const void *fei_cpu_phase_4_takeoff_vel_y_data;
const void *fei_cpu_phase_4_takeoff_accel_y_data;
const void *fei_cpu_phase_6_table_data;
const void *fei_cpu_rekkaken_table_data;
const void *fei_cpu_punch_start_data_data;
const void *fei_cpu_rekkaken_hit_table_data;
const void *fei_cpu_rekkaken_hit_2_table_data;
const void *fei_cpu_rekkaken_hit_3_table_data;
const void *fei_cpu_punch_sub_8_state_variant_6_data_data;
const void *cpu_velocity_from_anim_sel_data_data;
const void *fei_cpu_velocity_from_anim_sel_accel_x_data;
const void *fei_cpu_velocity_from_anim_sel_rekka_chain_strength_data;
const void *fei_cpu_velocity_from_anim_sel_rekka_frames_data;
const void *fei_cpu_velocity_from_anim_sel_rekka_phase_1_frames_data;
const void *fei_cpu_velocity_from_anim_sel_rekka_phase_2_frames_data;
const void *fei_cpu_shien_kyaku_table_data;
const void *fei_cpu_shien_kyaku_start_data_data;
const void *fei_cpu_kick_start_accel_x_data;
const void *fei_cpu_kick_start_vel_y_data;
const void *fei_cpu_kick_start_accel_y_data;
const void *deejay_cpu_jump_attack_start_table_data;
const void *deejay_cpu_jump_punch_table_data;
const void *deejay_cpu_jump_kick_table_data;
const void *deejay_cpu_table_data;
const void *deejay_cpu_stand_normal_table_data;
const void *deejay_cpu_punch_table_data;
const void *deejay_cpu_punch_light_table_data;
const void *deejay_cpu_punch_medium_table_data;
const void *deejay_cpu_punch_heavy_table_data;
const void *deejay_cpu_kick_table_data;
const void *deejay_cpu_kick_light_table_data;
const void *deejay_cpu_kick_medium_table_data;
const void *deejay_cpu_kick_heavy_table_data;
const void *deejay_cpu_crouch_normal_table_data;
const void *deejay_cpu_slide_kick_table_data;
const void *deejay_cpu_dispatch_table_data;
const void *deejay_cpu_rolling_sobat_table_data;
const void *deejay_cpu_jackknife_maximum_table_data;
const void *deejay_cpu_phase_6_takeoff_vel_x_data;
const void *deejay_cpu_phase_6_takeoff_accel_x_data;
const void *deejay_cpu_phase_6_takeoff_vel_y_data;
const void *deejay_cpu_phase_6_takeoff_accel_y_data;
const void *deejay_cpu_air_slasher_table_data;
const void *deejay_cpu_sobat_carnival_table_data;
const void *deejay_cpu_rolling_sobat_start_data_data;
const void *deejay_cpu_kick_start_accel_x_data;
const void *deejay_cpu_kick_start_vel_y_data;
const void *deejay_cpu_kick_start_accel_y_data;
const void *deejay_cpu_machine_gun_upper_table_data;
const void *deejay_cpu_phase_4_sub_2_data_data;
const void *cpu_state_machine_head_entrance_step_table_data;
const void *cpu_state_e1_dispatch_table_data;
const void *akuma_cpu_attack_table_data;
const void *akuma_cpu_stand_table_data;
const void *akuma_cpu_punch_table_data;
const void *akuma_cpu_punch_light_table_data;
const void *akuma_cpu_strong_substate_table_data;
const void *akuma_stand_action_stand_punch_heavy_table_data;
const void *akuma_cpu_kick_table_data;
const void *akuma_cpu_kick_light_table_data;
const void *akuma_stand_action_stand_kick_medium_table_data;
const void *akuma_stand_action_stand_kick_heavy_table_data;
const void *akuma_cpu_crouch_table_data;
const void *akuma_cpu_attack_table_2_data;
const void *akuma_cpu_ashura_senku_table_data;
const void *akuma_stand_action_phase_a_animate_vel_x_data;
const void *akuma_stand_action_phase_a_animate_accel_x_data;
const void *akuma_stand_action_phase_a_animate_cpu_ashura_senku_stop_speed_data;
const void *akuma_stand_action_phase_a_animate_cpu_ashura_senku_timer_data;
const void *akuma_cpu_gou_hadouken_table_data;
const void *akuma_cpu_air_hadouken_table_data;
const void *akuma_cpu_goshoryuken_table_data;
const void *akuma_cpu_goshoryuken_start_data_data;
const void *akuma_stand_action_phase_4_start_accel_x_data;
const void *akuma_stand_action_phase_4_start_vel_y_data;
const void *akuma_stand_action_phase_4_start_accel_y_data;
const void *akuma_cpu_air_tatsumaki_table_data;
const void *akuma_cpu_tatsumaki_start_0B83E0_data_data;
const void *akuma_cpu_tatsumaki_table_data;
const void *akuma_stand_action_kick_start_vel_x_data;
const void *load_throw_box_data_data;
const void *cpu_characters_load_throw_box_old_data_data;
const void *cpu_entrance_9a_init_anim_record_data;
const void *cpu_entrance_9a_init_data_data;
const void *stage_scenery_ryu_table_data;
const void *stage_scenery_ryu_state_2_table_data;
const void *stage_scenery_ryu_show_sprite_frame_data;
const void *stage_scenery_honda_table_data;
const void *stage_scenery_honda_state_2_table_data;
const void *stage_scenery_blanka_table_data;
const void *stage_scenery_blanka_state_2_table_data;
const void *stage_scenery_guile_table_data;
const void *stage_scenery_guile_state_2_table_data;
const void *stage_scenery_guile_show_sprite_frame_data;
const void *stage_scenery_ken_table_data;
const void *stage_scenery_ken_state_2_table_data;
const void *stage_scenery_ken_show_sprite_frame_data;
const void *stage_scenery_chun_table_data;
const void *stage_scenery_chun_state_2_table_data;
const void *stage_scenery_zangief_table_data;
const void *stage_scenery_zangief_state_2_table_data;
const void *stage_scenery_zangief_show_sprite_frame_data;
const void *stage_scenery_dhalsim_table_data;
const void *stage_scenery_dhalsim_state_2_table_data;
const void *stage_scenery_dhalsim_show_sprite_frame_data;
const void *stage_scenery_dictator_table_data;
const void *stage_scenery_dictator_state_2_table_data;
const void *stage_scenery_sagat_table_data;
const void *stage_scenery_sagat_state_2_table_data;
const void *stage_scenery_sagat_show_sprite_frame_data;
const void *stage_scenery_boxer_table_data;
const void *stage_scenery_boxer_state_2_table_data;
const void *stage_scenery_boxer_show_sprite_frame_data;
const void *stage_scenery_claw_table_data;
const void *stage_scenery_claw_state_2_table_data;
const void *stage_scenery_cammy_table_data;
const void *stage_scenery_cammy_state_2_table_data;
const void *stage_scenery_cammy_show_sprite_frame_data;
const void *stage_scenery_hawk_table_data;
const void *stage_scenery_hawk_state_2_table_data;
const void *stage_scenery_fei_table_data;
const void *stage_scenery_fei_state_2_table_data;
const void *stage_scenery_fei_show_sprite_frame_data;
const void *stage_scenery_deejay_table_data;
const void *stage_scenery_deejay_state_2_table_data;
const void *deejay_show_data_data;
const void *stage_scenery_deejay_show_sprite_frame_data;
const void *stage_scenery_ryu_state_2_sub_4_table_data;
const void *stage_scenery_ryu_state_2_sub_4_04_0_data_data;
const void *stage_scenery_1d_stage_scenery_sprites_put_data_data;
const void *stage_scenery_1d_stage_scenery_sprites_put_data_2_data;
const void *stage_scenery_1d_stage_scenery_sprites_put_data_3_data;
const void *winner_quote_pick_timer_data;
const void *hit_facing_by_box_kind_table_data;
const void *hit_combo_bookkeeping_sound_id_data;
const void *hit_combo_bookkeeping_data_data;
const void *hit_bonus_award_data_data;
const void *combo_big_hit_count_update_hit_bonus_bcd_data;
const void *hit_flags_take_table_data;
const void *hit_reaction_from_box_table_data;
const void *spawn_hit_effect_variant_data_data;
const void *pick_vulnerability_box_table_data;
const void *contact_test_data_data;
const void *contact_test_sound_id_data;
const void *player_colour_table_data;
const void *screen_origin_pick_table_data;
const void *frame_lookup_data_data;
const void *emit_object_tiles_data_data;
const void *sprite_order_c0_data_data;
const void *sprite_order_c0_table_data;
const void *stage_pool_objects_alloc_data_data;
const void *obja_type_table_data;
const void *stage_obja_0_table_data;
const void *split_object_start_data_data;
const void *split_object_start_spawn_param_data;
const void *split_object_start_timer_b_data;
const void *split_object_start_accel_x_data;
const void *split_object_start_script_bank_long_data;
const void *split_dispatch7_read_table_data;
const void *split_object_frame_ptr_data_data;
const void *stage_obja_1_table_data;
const void *split_object_script_step_data_data;
const void *split_object_script_start_data_data;
const void *stage_objects_spawn_data_data;
const void *stage_objects_spawn_b_data_data;
const void *camera_state_main_table_data;
const void *camera_substate_main_table_data;
const void *camera_follow_dispatch_table_data;
const void *camera_follow_dispatch_y_table_data;
const void *camera_state_layer_a_table_data;
const void *camera_substate_layer_a_table_data;
const void *camera_layer_a_dispatch_x_table_data;
const void *camera_layer_a_dispatch_y_table_data;
const void *camera_pan_dispatch_table_data;
const void *camera_state_layer_b_table_data;
const void *camera_substate_layer_b_table_data;
const void *camera_layer_b_dispatch_x_table_data;
const void *camera_layer_b_gate_y_table_data;
const void *scroll_tiles_load_layer_a_data_2_data;
const void *scroll_tiles_load_main_data_2_data;
const void *scroll_tiles_load_layer_b_data_2_data;
const void *scene_layer_columns_put_data_data;
const void *tile_column_set_pick_table_data;
const void *camera_state_layer_c_table_data;
const void *scene_rows_step_data_data;
const void *row_scroll_buffer_step_table_data;
const void *test_menu_scene_step_table_data;
const void *test_menu_dispatch_table_data;
const void *test_menu_input_page_table_data;
const void *test_menu_addon_counters_draw_data_data;
const void *test_menu_addon_counters_draw_data_2_data;
const void *test_menu_addon_counters_draw_data_3_data;
const void *test_menu_addon_counters_draw_data_4_data;
const void *test_menu_addon_counters_draw_data_5_data;
const void *test_menu_addon_counters_draw_data_6_data;
const void *test_menu_output_page_table_data;
const void *test_menu_config_page_table_data;
const void *test_menu_config_page_run_table_data;
const void *test_menu_memory_page_table_data;
const void *test_menu_ram_check_b_data_data;
const void *test_menu_ram_pattern_check_data_data;
const void *test_menu_color_page_table_data;
const void *test_menu_grid_page_table_data;
const void *test_menu_viewer_page_table_data;
const void *test_menu_viewer_page_run_table_data;
const void *test_menu_viewer_a_table_data;
const void *test_menu_viewer_b_table_data;
const void *test_menu_viewer_c_table_data;
const void *test_menu_viewer_d_table_data;
const void *hex_digit_column_step_data_data;
const void *tilemap_band_effect_fill_data_data;
const void *test_screens_test_text_list_draw_data_data;
const void *test_menu_sound_page_table_data;
const void *row_scroll_fill_h_data_data;
const void *hit_reactions_strike_damage_variance_data_data;
const void *ladder_background_set_data_data;
const void *build_ladder_data_data;
const void *game_match_stage_intro_settle_camera_frame_tick_rate_data;
const void *blanka_throw_offsets_by_opponent_data_data;
const void *zangief_cpu_player_place_from_opponent_frame_data_2_data;
const void *claw_cpu_player_place_from_opponent_frame_data_2_data;
const void *cammy_cpu_player_place_from_opponent_frame_data_2_data;
const void *fei_cpu_player_place_from_opponent_frame_data_2_data;
const void *deejay_kick_throw_hold_data_2_data;
const void *claw_weapon_roll_data_data;
const void *player_effect_99_init_data_data;
const void *stage_prop_24_step_variant_10_init_anim_record_data;
const void *stage_prop_24_step_variant_10_init_anim_record_2_data;
const void *anim_loader_ryu_data_data;
const void *anim_loader_honda_data_data;
const void *anim_loader_blanka_data_data;
const void *anim_loader_guile_data_data;
const void *anim_loader_ken_data_data;
const void *anim_loader_chun_data_data;
const void *anim_loader_zangief_data_data;
const void *anim_load_dhalsim_table_data_data;
const void *anim_loader_dictator_data_data;
const void *anim_loader_sagat_data_data;
const void *anim_loader_boxer_data_data;
const void *anim_loader_claw_data_data;
const void *anim_loader_cammy_data_data;
const void *anim_loader_hawk_data_data;
const void *anim_loader_fei_data_data;
const void *anim_loader_deejay_data_data;
const void *anim_loader_akuma_data_data;
const void *anim_loader_akuma_cpu_data_data;
const void *anim_loader_old_ryu_data_data;
const void *anim_loader_old_honda_data_data;
const void *anim_loader_old_blanka_data_data;
const void *anim_loader_old_guile_data_data;
const void *anim_loader_old_ken_data_data;
const void *anim_loader_old_chun_data_data;
const void *anim_loader_old_zangief_data_data;
const void *anim_loader_old_dhalsim_data_data;
const void *anim_loader_old_dictator_data_data;
const void *anim_loader_old_sagat_data_data;
const void *anim_loader_old_boxer_data_data;
const void *anim_loader_old_claw_data_data;
const void *anim_loader_old_cammy_data_data;
const void *anim_loader_old_hawk_data_data;
const void *anim_loader_old_fei_data_data;
const void *anim_loader_old_deejay_data_data;
const void *hit_reactions_strike_damage_base_data_data;
const void *strike_damage_base_data_2_data;
const void *ai_reach_data_data;
const void *attract_intro_5b_orbit_place_data_data;
const void *attract_intro_5b_orbit_place_data_2_data;

/* the tables the game loads from its assets: their names, addresses, pointers and the bytes of
   their elements (the loader puts each element in the host's byte order) */
const game_table game_tables[] =
{
	{ "ram_test_range_data", 0x000772u, &ram_test_range_data_data, 4, 1 },
	{ "boot_ram_pattern_test_data", 0x0007BEu, &boot_ram_pattern_test_data_data, 2, 1 },
	{ "score_table_init_data", 0x000C02u, &score_table_init_data_data, 4, 0 },
	{ "boot_palette_load_data", 0x000CF6u, &boot_palette_load_data_data, 4, 0 },
	{ "boot_palette_load_data_2", 0x000CFAu, &boot_palette_load_data_2_data, 4, 0 },
	{ "boot_palette_load_data_3", 0x000CFEu, &boot_palette_load_data_3_data, 4, 0 },
	{ "boot_palette_load_data_4", 0x000D02u, &boot_palette_load_data_4_data, 4, 0 },
	{ "boot_palette_load_data_5", 0x000D06u, &boot_palette_load_data_5_data, 4, 0 },
	{ "boot_palette_load_data_6", 0x000D0Au, &boot_palette_load_data_6_data, 4, 0 },
	{ "boot_palette_load_data_7", 0x000D0Eu, &boot_palette_load_data_7_data, 4, 0 },
	{ "boot_palette_load_data_8", 0x000D12u, &boot_palette_load_data_8_data, 4, 0 },
	{ "task_entry_table", 0x000E54u, &task_entry_table_data, 4, 1 },
	{ "dynamic_task0_jump_table", 0x000EC2u, &dynamic_task0_jump_table_data, 2, 1 },
	{ "worker_layer_ctrl_set_data", 0x0011B8u, &worker_layer_ctrl_set_data_data, 2, 1 },
	{ "scroll1_column_fill_data", 0x001940u, &scroll1_column_fill_data_data, 2, 1 },
	{ "frame_video_regs_dispatch_table", 0x001F34u, &frame_video_regs_dispatch_table_data, 2, 1 },
	{ "frame_video_regs_dispatch_table_2", 0x001F5Cu, &frame_video_regs_dispatch_table_2_data, 2, 1 },
	{ "raster_dispatch_table", 0x002238u, &raster_dispatch_table_data, 2, 1 },
	{ "raster_dispatch_table_2", 0x002260u, &raster_dispatch_table_2_data, 2, 1 },
	{ "stage_gfx_word_set_data", 0x00289Au, &stage_gfx_word_set_data_data, 2, 1 },
	{ "test_screens_session_script_region_offsets_as_code_data", 0x002C6Du, &test_screens_session_script_region_offsets_as_code_data_data, 2, 0 },
	{ "direction_to_angle_data", 0x002FC4u, &direction_to_angle_data_data, 1, 1 },
	{ "motion_direction_to_angle_data", 0x003018u, &motion_direction_to_angle_data_data, 1, 1 },
	{ "obj_class_dispatch_table", 0x0030E4u, &obj_class_dispatch_table_data, 2, 1 },
	{ "obj4_queue_table", 0x003186u, &obj4_queue_table_data, 2, 1 },
	{ "obj6_queue_table", 0x0031B6u, &obj6_queue_table_data, 2, 1 },
	{ "obj8_queue_table", 0x0031F8u, &obj8_queue_table_data, 2, 1 },
	{ "sound_pan_from_screen_x_data", 0x00329Eu, &sound_pan_from_screen_x_data_data, 1, 1 },
	{ "stage_pool_objects_alloc_table", 0x00341Eu, &stage_pool_objects_alloc_table_data, 4, 0 },
	{ "pick_computer_colour_data", 0x003962u, &pick_computer_colour_data_data, 1, 1 },
	{ "set_strength_level_data", 0x003E96u, &set_strength_level_data_data, 1, 0 },
	{ "owned_object_busy_test_data", 0x0040C2u, &owned_object_busy_test_data_data, 2, 1 },
	{ "opponent_block_check_table", 0x00412Au, &opponent_block_check_table_data, 2, 1 },
	{ "mash_rate_opponent_data", 0x0053B8u, &mash_rate_opponent_data_data, 1, 1 },
	{ "mash_rate_self_data", 0x0053FEu, &mash_rate_self_data_data, 1, 1 },
	{ "tile_anim_geometry_table", 0x005588u, &tile_anim_geometry_table_data, 2, 1 },
	{ "tile_anim_geometry_table_2", 0x00558Eu, &tile_anim_geometry_table_2_data, 2, 1 },
	{ "tile_anim_geometry_table_3", 0x0055B0u, &tile_anim_geometry_table_3_data, 2, 1 },
	{ "tile_anim_geometry_table_4", 0x0055B6u, &tile_anim_geometry_table_4_data, 2, 1 },
	{ "difficulty_add_by_presses_data", 0x0059C6u, &difficulty_add_by_presses_data_data, 1, 1 },
	{ "continue_difficulty_ease_data", 0x005A30u, &continue_difficulty_ease_data_data, 1, 1 },
	{ "game_match_round_advance_data", 0x005B4Eu, &game_match_round_advance_data_data, 1, 1 },
	{ "difficulty_add_by_count_8dd8_data", 0x005B98u, &difficulty_add_by_count_8dd8_data_data, 1, 1 },
	{ "difficulty_random_drop_data", 0x005BC8u, &difficulty_random_drop_data_data, 2, 1 },
	{ "scene_part_dispatch_table", 0x005EC8u, &scene_part_dispatch_table_data, 2, 1 },
	{ "blink_task_draw_table", 0x0063B4u, &blink_task_draw_table_data, 4, 1 },
	{ "hud_dispatch_table", 0x006488u, &hud_dispatch_table_data, 2, 1 },
	{ "add_score_data", 0x006AB8u, &add_score_data_data, 1, 0 },
	{ "text_score_add_score_data", 0x006AB9u, &text_score_add_score_data_data, 1, 0 },
	{ "add_score_data_2", 0x006ABAu, &add_score_data_2_data, 1, 0 },
	{ "add_score_data_3", 0x006ABBu, &add_score_data_3_data, 1, 0 },
	{ "sound_req_d5_if_akuma_data", 0x007D70u, &sound_req_d5_if_akuma_data_data, 2, 1 },
	{ "obj8_type33_sub_state_start_data", 0x007DBAu, &obj8_type33_sub_state_start_data_data, 2, 1 },
	{ "object_text_words_step_data", 0x007EE6u, &object_text_words_step_data_data, 2, 1 },
	{ "object_text_bytes_put_and_exit_data", 0x0081B4u, &object_text_bytes_put_and_exit_data_data, 2, 1 },
	{ "test_menu_coinage_option_step_data_2", 0x008536u, &test_menu_coinage_option_step_data_2_data, 2, 0 },
	{ "match_scene_task_data", 0x00854Eu, &match_scene_task_data_data, 2, 0 },
	{ "resync_banks_table", 0x008982u, &resync_banks_table_data, 2, 1 },
	{ "addon_counters_cap_20_table", 0x008A1Cu, &addon_counters_cap_20_table_data, 2, 1 },
	{ "addon_counters_cap_40_table", 0x008AA8u, &addon_counters_cap_40_table_data, 2, 1 },
	{ "addon_counters_cap_28_table", 0x008B34u, &addon_counters_cap_28_table_data, 2, 1 },
	{ "addon_counters_cap_30_table", 0x008BBEu, &addon_counters_cap_30_table_data, 2, 1 },
	{ "vote_counter_row_table", 0x008C48u, &vote_counter_row_table_data, 2, 1 },
	{ "boot_scene_task_table", 0x008FB6u, &boot_scene_task_table_data, 2, 1 },
	{ "boot_scene_warning_show_task_entry", 0x00909Cu, &boot_scene_warning_show_task_entry_data, 2, 1 },
	{ "boot_scene_region_text_show_task_entry", 0x009108u, &boot_scene_region_text_show_task_entry_data, 2, 1 },
	{ "scene_teardown_task_table", 0x0091E6u, &scene_teardown_task_table_data, 2, 1 },
	{ "player_session_dispatch_table", 0x009390u, &player_session_dispatch_table_data, 2, 1 },
	{ "session_idle_arm_table", 0x0093AEu, &session_idle_arm_table_data, 2, 1 },
	{ "session_join_arm_table", 0x009456u, &session_join_arm_table_data, 2, 1 },
	{ "continue_arm_table", 0x0095D4u, &continue_arm_table_data, 2, 1 },
	{ "name_entry_arm_table", 0x009824u, &name_entry_arm_table_data, 2, 1 },
	{ "name_entry_data", 0x009B14u, &name_entry_data_data, 1, 0 },
	{ "game_over_arm_table", 0x009C16u, &game_over_arm_table_data, 2, 1 },
	{ "match_scene_frame_loop_table", 0x009DE8u, &match_scene_frame_loop_table_data, 2, 1 },
	{ "match_scene_worker_pause_table", 0x00A23Cu, &match_scene_worker_pause_table_data, 2, 1 },
	{ "match_scene_link_handshake_table", 0x00A2A0u, &match_scene_link_handshake_table_data, 2, 1 },
	{ "match_scene_link_handshake_table_2", 0x00A302u, &match_scene_link_handshake_table_2_data, 2, 1 },
	{ "match_scene_worker_wait_announce_table", 0x00A3D4u, &match_scene_worker_wait_announce_table_data, 2, 1 },
	{ "match_scene_stage_reload_table", 0x00A44Eu, &match_scene_stage_reload_table_data, 2, 1 },
	{ "match_scene_stage_reload_sound_table", 0x00A50Eu, &match_scene_stage_reload_sound_table_data, 2, 1 },
	{ "match_scene_ranking_table", 0x00A654u, &match_scene_ranking_table_data, 2, 1 },
	{ "start_screen_task_table", 0x00AA60u, &start_screen_task_table_data, 2, 1 },
	{ "start_screen_credits_text_post_data", 0x00AB26u, &start_screen_credits_text_post_data_data, 2, 1 },
	{ "start_screen_credits_text_post_task_entry", 0x00AB46u, &start_screen_credits_text_post_task_entry_data, 2, 1 },
	{ "match_scene_fight_table", 0x00B06Au, &match_scene_fight_table_data, 2, 1 },
	{ "match_scene_fight_table_2", 0x00B0AEu, &match_scene_fight_table_2_data, 2, 1 },
	{ "match_scene_fight_table_3", 0x00BE64u, &match_scene_fight_table_3_data, 2, 1 },
	{ "match_scene_fight_table_4", 0x00BEA8u, &match_scene_fight_table_4_data, 2, 1 },
	{ "match_scene_demo_table", 0x00C608u, &match_scene_demo_table_data, 2, 1 },
	{ "match_scene_demo_start_table", 0x00C61Au, &match_scene_demo_start_table_data, 2, 1 },
	{ "match_scene_step_6_substep_0_gamestate_0_demo_ladder_entry", 0x00C65Eu, &match_scene_step_6_substep_0_gamestate_0_demo_ladder_entry_data, 2, 1 },
	{ "match_scene_demo_reset_data", 0x00C86Cu, &match_scene_demo_reset_data_data, 2, 1 },
	{ "match_scene_demo_fight_table", 0x00C898u, &match_scene_demo_fight_table_data, 2, 1 },
	{ "match_scene_demo_fight_load_table", 0x00C8B6u, &match_scene_demo_fight_load_table_data, 2, 1 },
	{ "match_scene_challenger_table", 0x00C9BCu, &match_scene_challenger_table_data, 2, 1 },
	{ "match_scene_challenger_match_table", 0x00CA8Au, &match_scene_challenger_match_table_data, 2, 1 },
	{ "match_scene_versus_screen_table", 0x00CAC0u, &match_scene_versus_screen_table_data, 2, 1 },
	{ "match_scene_demo_table_2", 0x00CC84u, &match_scene_demo_table_2_data, 2, 1 },
	{ "match_scene_linked_demo_table", 0x00CE2Cu, &match_scene_linked_demo_table_data, 2, 1 },
	{ "match_scene_linked_demo_fight_load_table", 0x00CE56u, &match_scene_linked_demo_fight_load_table_data, 2, 1 },
	{ "match_scene_linked_results_table", 0x00CF68u, &match_scene_linked_results_table_data, 2, 1 },
	{ "match_scene_linked_results_worker_table", 0x00CF7Cu, &match_scene_linked_results_worker_table_data, 2, 1 },
	{ "match_scene_linked_winner_table", 0x00CFECu, &match_scene_linked_winner_table_data, 2, 1 },
	{ "match_scene_linked_winner_exchange_table", 0x00D0A8u, &match_scene_linked_winner_exchange_table_data, 2, 1 },
	{ "match_scene_linked_winner_exchange_table_2", 0x00D1BCu, &match_scene_linked_winner_exchange_table_2_data, 2, 1 },
	{ "match_scene_linked_winner_next_table", 0x00D328u, &match_scene_linked_winner_next_table_data, 2, 1 },
	{ "game_scene_step_table", 0x00D698u, &game_scene_step_table_data, 2, 1 },
	{ "game_scene_play_table", 0x00D6CEu, &game_scene_play_table_data, 2, 1 },
	{ "game_match_table", 0x00D700u, &game_match_table_data, 2, 1 },
	{ "game_match_stage_intro_table", 0x00D744u, &game_match_stage_intro_table_data, 2, 1 },
	{ "game_match_round_result_table", 0x00D906u, &game_match_round_result_table_data, 2, 1 },
	{ "game_match_versus_over_table", 0x00D96Au, &game_match_versus_over_table_data, 2, 1 },
	{ "game_match_over_table", 0x00DBAEu, &game_match_over_table_data, 2, 1 },
	{ "game_match_over_continue_data", 0x00DF5Cu, &game_match_over_continue_data_data, 2, 1 },
	{ "game_stage_music_post_data", 0x00DFA6u, &game_stage_music_post_data_data, 2, 1 },
	{ "game_over_screen_table", 0x00E012u, &game_over_screen_table_data, 2, 1 },
	{ "game_challenger_table", 0x00E108u, &game_challenger_table_data, 2, 1 },
	{ "select_dispatch_table", 0x00E21Eu, &select_dispatch_table_data, 2, 1 },
	{ "select_join_dispatch_table", 0x00E232u, &select_join_dispatch_table_data, 2, 1 },
	{ "select_akuma_code_table", 0x00E84Cu, &select_akuma_code_table_data, 2, 1 },
	{ "select_choose_by_button_data", 0x00EA7Au, &select_choose_by_button_data_data, 2, 1 },
	{ "select_post_dispatch_table", 0x00EAD4u, &select_post_dispatch_table_data, 2, 1 },
	{ "select_cursor_from_character_data", 0x00ED5Cu, &select_cursor_from_character_data_data, 1, 1 },
	{ "select_character_from_cursor_data", 0x00ED6Cu, &select_character_from_cursor_data_data, 1, 1 },
	{ "game_match_start_table", 0x00EDEAu, &game_match_start_table_data, 2, 1 },
	{ "game_match_start_show_table", 0x00F04Cu, &game_match_start_show_table_data, 2, 1 },
	{ "game_match_start_leave_table", 0x00F0C6u, &game_match_start_leave_table_data, 2, 1 },
	{ "game_match_versus_screen_table", 0x00F3ECu, &game_match_versus_screen_table_data, 2, 1 },
	{ "game_round_open_table", 0x00F548u, &game_round_open_table_data, 2, 1 },
	{ "frame_step_dispatch_table", 0x00F6E0u, &frame_step_dispatch_table_data, 2, 1 },
	{ "round_end_step_dispatch_table", 0x00F800u, &round_end_step_dispatch_table_data, 2, 1 },
	{ "round_timer_mode_dispatch_table", 0x00FEBAu, &round_timer_mode_dispatch_table_data, 2, 1 },
	{ "life_bars_gate_data", 0x0102D2u, &life_bars_gate_data_data, 2, 0 },
	{ "super_meter_state_dispatch_table", 0x010926u, &super_meter_state_dispatch_table_data, 2, 1 },
	{ "super_hud_phase_hold_data", 0x01099Eu, &super_hud_phase_hold_data_data, 2, 1 },
	{ "super_gauge_tile_record_data", 0x010A82u, &super_gauge_tile_record_data_data, 2, 1 },
	{ "frame_phase_lookup_data", 0x010BB6u, &frame_phase_lookup_data_data, 2, 1 },
	{ "super_text_offset_data", 0x010BFCu, &super_text_offset_data_data, 2, 0 },
	{ "super_bars_p1_gate_data", 0x010CDCu, &super_bars_p1_gate_data_data, 2, 0 },
	{ "game_linked_scene_step_table", 0x010FF6u, &game_linked_scene_step_table_data, 2, 1 },
	{ "game_linked_scene_run_table", 0x01101Au, &game_linked_scene_run_table_data, 2, 1 },
	{ "linked_fight_scene_table", 0x011034u, &linked_fight_scene_table_data, 2, 1 },
	{ "linked_fight_stage_setup_table", 0x011062u, &linked_fight_stage_setup_table_data, 2, 1 },
	{ "linked_fight_round_setup_table", 0x0111F6u, &linked_fight_round_setup_table_data, 2, 1 },
	{ "match_scene_second_handshake_table", 0x01131Au, &match_scene_second_handshake_table_data, 2, 1 },
	{ "match_scene_second_handshake_table_2", 0x011378u, &match_scene_second_handshake_table_2_data, 2, 1 },
	{ "linked_result_scene_table", 0x01157Au, &linked_result_scene_table_data, 2, 1 },
	{ "game_linked_scene_step_2_substep_4_gamestate_0_table", 0x01158Eu, &game_linked_scene_step_2_substep_4_gamestate_0_table_data, 2, 1 },
	{ "game_linked_scene_step_2_substep_4_gamestate_2_table", 0x011608u, &game_linked_scene_step_2_substep_4_gamestate_2_table_data, 2, 1 },
	{ "linked_winner_screen_sync_table", 0x01179Cu, &linked_winner_screen_sync_table_data, 2, 1 },
	{ "linked_winner_boards_sync_data", 0x0118DEu, &linked_winner_boards_sync_data_data, 2, 1 },
	{ "game_linked_scene_step_2_substep_4_gamestate_4_table", 0x01196Cu, &game_linked_scene_step_2_substep_4_gamestate_4_table_data, 2, 1 },
	{ "linked_slots_screen_sync_table", 0x011B32u, &linked_slots_screen_sync_table_data, 2, 1 },
	{ "game_linked_scene_step_2_substep_4_gamestate_6_table", 0x011E8Eu, &game_linked_scene_step_2_substep_4_gamestate_6_table_data, 2, 1 },
	{ "linked_last_match_setup_data", 0x011F48u, &linked_last_match_setup_data_data, 2, 1 },
	{ "game_linked_scene_step_2_substep_4_gamestate_6_b0_screen_y", 0x011F68u, &game_linked_scene_step_2_substep_4_gamestate_6_b0_screen_y_data, 2, 0 },
	{ "linked_player1_place_data", 0x01205Eu, &linked_player1_place_data_data, 2, 1 },
	{ "linked_select_scene_table", 0x01208Au, &linked_select_scene_table_data, 2, 1 },
	{ "linked_select_screen_table", 0x01209Eu, &linked_select_screen_table_data, 2, 1 },
	{ "linked_choices_exchange_table", 0x01239Au, &linked_choices_exchange_table_data, 2, 1 },
	{ "linked_choices_exchange_step_table", 0x0123EAu, &linked_choices_exchange_step_table_data, 2, 1 },
	{ "linked_choices_exchange_step_table_2", 0x01261Eu, &linked_choices_exchange_step_table_2_data, 2, 1 },
	{ "linked_select_step_table", 0x012810u, &linked_select_step_table_data, 2, 1 },
	{ "linked_select_step_p_d0_table", 0x0128D4u, &linked_select_step_p_d0_table_data, 2, 1 },
	{ "character_to_cursor_map_data", 0x012C6Eu, &character_to_cursor_map_data_data, 1, 1 },
	{ "linked_cursor_move_step_data", 0x012C7Eu, &linked_cursor_move_step_data_data, 1, 1 },
	{ "linked_after_match_table", 0x012DC8u, &linked_after_match_table_data, 2, 1 },
	{ "linked_after_match_worker_table", 0x012DE2u, &linked_after_match_worker_table_data, 2, 1 },
	{ "linked_versus_screen_table", 0x012E64u, &linked_versus_screen_table_data, 2, 1 },
	{ "linked_versus_sync_table", 0x012F18u, &linked_versus_sync_table_data, 2, 1 },
	{ "linked_versus_sync_table_2", 0x01303Cu, &linked_versus_sync_table_2_data, 2, 1 },
	{ "linked_next_fight_worker_table", 0x0132E4u, &linked_next_fight_worker_table_data, 2, 1 },
	{ "linked_after_match_end_worker_table", 0x01332Cu, &linked_after_match_end_worker_table_data, 2, 1 },
	{ "linked_scores_xfer_step_table", 0x0134DAu, &linked_scores_xfer_step_table_data, 2, 1 },
	{ "linked_scores_xfer_step_xfer_step_table", 0x013626u, &linked_scores_xfer_step_xfer_step_table_data, 2, 1 },
	{ "game_linked_b_scene_step_table", 0x013A72u, &game_linked_b_scene_step_table_data, 2, 1 },
	{ "game_linked_b_scene_run_table", 0x013A96u, &game_linked_b_scene_run_table_data, 2, 1 },
	{ "game_linked_b_match_table", 0x013AB0u, &game_linked_b_match_table_data, 2, 1 },
	{ "game_linked_b_match_stage_intro_table", 0x013AE2u, &game_linked_b_match_stage_intro_table_data, 2, 1 },
	{ "game_linked_b_match_round_result_table", 0x013C12u, &game_linked_b_match_round_result_table_data, 2, 1 },
	{ "game_linked_b_select_table", 0x013CCEu, &game_linked_b_select_table_data, 2, 1 },
	{ "game_linked_b_select_setup_table", 0x013CE2u, &game_linked_b_select_setup_table_data, 2, 1 },
	{ "game_linked_b_select_exchange_table", 0x013FDEu, &game_linked_b_select_exchange_table_data, 2, 1 },
	{ "game_linked_b_exchange_table", 0x014016u, &game_linked_b_exchange_table_data, 2, 1 },
	{ "game_linked_b_exchange_table_2", 0x01415Eu, &game_linked_b_exchange_table_2_data, 2, 1 },
	{ "linked_b_select_step_table", 0x0142CAu, &linked_b_select_step_table_data, 2, 1 },
	{ "linked_b_select_step_p_d0_table", 0x01438Eu, &linked_b_select_step_p_d0_table_data, 2, 1 },
	{ "linked_b_cursor_move_step_character_to_cursor_map_data", 0x01466Cu, &linked_b_cursor_move_step_character_to_cursor_map_data_data, 1, 1 },
	{ "linked_b_cursor_move_step_data", 0x01467Cu, &linked_b_cursor_move_step_data_data, 1, 1 },
	{ "game_linked_b_match_over_table", 0x014866u, &game_linked_b_match_over_table_data, 2, 1 },
	{ "game_linked_b_over_ladder_table", 0x014880u, &game_linked_b_over_ladder_table_data, 2, 1 },
	{ "game_linked_b_over_screen_table", 0x0148E6u, &game_linked_b_over_screen_table_data, 2, 1 },
	{ "linked_b_scores_xfer_step_table", 0x014BE6u, &linked_b_scores_xfer_step_table_data, 2, 1 },
	{ "linked_b_scores_xfer_step_xfer_step_table", 0x014CA2u, &linked_b_scores_xfer_step_xfer_step_table_data, 2, 1 },
	{ "game_linked_b_over_next_table", 0x014D62u, &game_linked_b_over_next_table_data, 2, 1 },
	{ "game_linked_b_over_end_table", 0x014DAEu, &game_linked_b_over_end_table_data, 2, 1 },
	{ "select_cursor_gate_table", 0x014EC6u, &select_cursor_gate_table_data, 2, 1 },
	{ "select_cell_moves_00_table", 0x014EF4u, &select_cell_moves_00_table_data, 2, 1 },
	{ "select_cell_moves_01_table", 0x014F7Cu, &select_cell_moves_01_table_data, 2, 1 },
	{ "select_cell_moves_02_table", 0x015004u, &select_cell_moves_02_table_data, 2, 1 },
	{ "select_cell_moves_03_table", 0x01508Cu, &select_cell_moves_03_table_data, 2, 1 },
	{ "select_cell_moves_04_table", 0x015114u, &select_cell_moves_04_table_data, 2, 1 },
	{ "select_cell_moves_05_table", 0x01519Cu, &select_cell_moves_05_table_data, 2, 1 },
	{ "select_cell_moves_06_table", 0x015224u, &select_cell_moves_06_table_data, 2, 1 },
	{ "select_cell_moves_07_table", 0x0152ACu, &select_cell_moves_07_table_data, 2, 1 },
	{ "select_cell_moves_08_table", 0x015334u, &select_cell_moves_08_table_data, 2, 1 },
	{ "select_cell_moves_09_table", 0x0153BCu, &select_cell_moves_09_table_data, 2, 1 },
	{ "select_cell_moves_0a_table", 0x015444u, &select_cell_moves_0a_table_data, 2, 1 },
	{ "select_cell_moves_0b_table", 0x0154CCu, &select_cell_moves_0b_table_data, 2, 1 },
	{ "select_cell_moves_0c_table", 0x015554u, &select_cell_moves_0c_table_data, 2, 1 },
	{ "select_cell_moves_0d_table", 0x0155DCu, &select_cell_moves_0d_table_data, 2, 1 },
	{ "select_cell_moves_0e_table", 0x015664u, &select_cell_moves_0e_table_data, 2, 1 },
	{ "select_cell_moves_0f_table", 0x0156ECu, &select_cell_moves_0f_table_data, 2, 1 },
	{ "ending_script_select_data", 0x015814u, &ending_script_select_data_data, 2, 1 },
	{ "ending_driver_table", 0x015840u, &ending_driver_table_data, 2, 1 },
	{ "char_dispatch_a_script", 0x015880u, &char_dispatch_a_script_data, 4, 1 },
	{ "ending_driver_steps_b_table", 0x0158CCu, &ending_driver_steps_b_table_data, 2, 1 },
	{ "ending_ryu_steps_table", 0x015A1Cu, &ending_ryu_steps_table_data, 2, 1 },
	{ "ending_first_scene_steps_table", 0x015A2Cu, &ending_first_scene_steps_table_data, 2, 1 },
	{ "ending_ryu_steps_b2_table", 0x015A80u, &ending_ryu_steps_b2_table_data, 2, 1 },
	{ "ending_ryu_steps_b2_c0_table", 0x015A94u, &ending_ryu_steps_b2_c0_table_data, 2, 1 },
	{ "ending_scene_arm_timeout_game_timer_d", 0x015B66u, &ending_scene_arm_timeout_game_timer_d_data, 2, 1 },
	{ "ending_ryu_steps_b2_c2_table", 0x015BB0u, &ending_ryu_steps_b2_c2_table_data, 2, 1 },
	{ "ending_ryu_steps_b2_c4_table", 0x015C72u, &ending_ryu_steps_b2_c4_table_data, 2, 1 },
	{ "ending_scene_row_scroll_arm_game_timer_d", 0x015D42u, &ending_scene_row_scroll_arm_game_timer_d_data, 2, 1 },
	{ "ending_ryu_steps_b2_c6_table", 0x015DA8u, &ending_ryu_steps_b2_c6_table_data, 2, 1 },
	{ "ending_honda_steps_table", 0x015E2Eu, &ending_honda_steps_table_data, 2, 1 },
	{ "ending_honda_steps_b0_table", 0x015E3Eu, &ending_honda_steps_b0_table_data, 2, 1 },
	{ "ending_honda_steps_b2_table", 0x015E92u, &ending_honda_steps_b2_table_data, 2, 1 },
	{ "ending_honda_steps_b2_c0_table", 0x015EA4u, &ending_honda_steps_b2_c0_table_data, 2, 1 },
	{ "ending_honda_steps_b2_c2_table", 0x015F60u, &ending_honda_steps_b2_c2_table_data, 2, 1 },
	{ "ending_honda_steps_b2_c4_table", 0x01602Au, &ending_honda_steps_b2_c4_table_data, 2, 1 },
	{ "ending_guile_steps_table", 0x0160B0u, &ending_guile_steps_table_data, 2, 1 },
	{ "ending_guile_steps_b0_table", 0x0160C0u, &ending_guile_steps_b0_table_data, 2, 1 },
	{ "ending_guile_steps_b2_table", 0x016114u, &ending_guile_steps_b2_table_data, 2, 1 },
	{ "ending_guile_steps_b2_c0_table", 0x016126u, &ending_guile_steps_b2_c0_table_data, 2, 1 },
	{ "ending_guile_steps_b2_c2_table", 0x0161ECu, &ending_guile_steps_b2_c2_table_data, 2, 1 },
	{ "ending_guile_steps_b2_c4_table", 0x0162B6u, &ending_guile_steps_b2_c4_table_data, 2, 1 },
	{ "ending_ken_steps_table", 0x01633Cu, &ending_ken_steps_table_data, 2, 1 },
	{ "ending_ken_steps_b0_table", 0x01634Cu, &ending_ken_steps_b0_table_data, 2, 1 },
	{ "ending_ken_steps_b2_table", 0x0163A0u, &ending_ken_steps_b2_table_data, 2, 1 },
	{ "ending_ken_steps_b2_ca_table", 0x01650Eu, &ending_ken_steps_b2_ca_table_data, 2, 1 },
	{ "ending_dhalsim_steps_table", 0x016594u, &ending_dhalsim_steps_table_data, 2, 1 },
	{ "ending_dhalsim_steps_b0_table", 0x0165A4u, &ending_dhalsim_steps_b0_table_data, 2, 1 },
	{ "ending_dhalsim_steps_b2_table", 0x0165F8u, &ending_dhalsim_steps_b2_table_data, 2, 1 },
	{ "ending_dhalsim_steps_b2_c0_table", 0x01660Cu, &ending_dhalsim_steps_b2_c0_table_data, 2, 1 },
	{ "ending_dhalsim_steps_b2_c2_table", 0x0166DAu, &ending_dhalsim_steps_b2_c2_table_data, 2, 1 },
	{ "ending_dhalsim_steps_b2_c4_table", 0x016736u, &ending_dhalsim_steps_b2_c4_table_data, 2, 1 },
	{ "ending_dhalsim_steps_b2_c6_table", 0x016876u, &ending_dhalsim_steps_b2_c6_table_data, 2, 1 },
	{ "ending_chun_steps_table", 0x01698Au, &ending_chun_steps_table_data, 2, 1 },
	{ "ending_chun_steps_b0_table", 0x01699Au, &ending_chun_steps_b0_table_data, 2, 1 },
	{ "ending_chun_steps_b2_table", 0x0169EEu, &ending_chun_steps_b2_table_data, 2, 1 },
	{ "ending_chun_steps_b2_c0_table", 0x0169FEu, &ending_chun_steps_b2_c0_table_data, 2, 1 },
	{ "ending_chun_steps_b2_c2_table", 0x016B64u, &ending_chun_steps_b2_c2_table_data, 2, 1 },
	{ "ending_chun_steps_b2_c2_d0_table", 0x016B76u, &ending_chun_steps_b2_c2_d0_table_data, 2, 1 },
	{ "ending_chun_steps_b2_c2_d2_table", 0x016C48u, &ending_chun_steps_b2_c2_d2_table_data, 2, 1 },
	{ "ending_chun_steps_b2_c2_d4_table", 0x016D1Au, &ending_chun_steps_b2_c2_d4_table_data, 2, 1 },
	{ "ending_blanka_steps_table", 0x016DA4u, &ending_blanka_steps_table_data, 2, 1 },
	{ "ending_blanka_steps_b0_table", 0x016DB4u, &ending_blanka_steps_b0_table_data, 2, 1 },
	{ "ending_blanka_steps_b2_table", 0x016E08u, &ending_blanka_steps_b2_table_data, 2, 1 },
	{ "ending_blanka_steps_b2_c0_table", 0x016E1Au, &ending_blanka_steps_b2_c0_table_data, 2, 1 },
	{ "ending_blanka_steps_b2_c2_table", 0x016EE0u, &ending_blanka_steps_b2_c2_table_data, 2, 1 },
	{ "ending_blanka_steps_b2_c4_table", 0x016FB2u, &ending_blanka_steps_b2_c4_table_data, 2, 1 },
	{ "ending_zangief_steps_table", 0x017038u, &ending_zangief_steps_table_data, 2, 1 },
	{ "ending_zangief_steps_b0_table", 0x017048u, &ending_zangief_steps_b0_table_data, 2, 1 },
	{ "ending_zangief_steps_b2_table", 0x01709Cu, &ending_zangief_steps_b2_table_data, 2, 1 },
	{ "ending_zangief_steps_b2_c0_table", 0x0170AEu, &ending_zangief_steps_b2_c0_table_data, 2, 1 },
	{ "ending_zangief_steps_b2_c2_table", 0x01716Cu, &ending_zangief_steps_b2_c2_table_data, 2, 1 },
	{ "ending_zangief_steps_b2_c4_table", 0x017222u, &ending_zangief_steps_b2_c4_table_data, 2, 1 },
	{ "ending_scene_or_credits_step_table", 0x0172BAu, &ending_scene_or_credits_step_table_data, 2, 1 },
	{ "ending_scene_char_steps_table", 0x017350u, &ending_scene_char_steps_table_data, 2, 1 },
	{ "ending_scene_char_steps_blanka_table", 0x01737Eu, &ending_scene_char_steps_blanka_table_data, 2, 1 },
	{ "ending_scene_char_steps_guile_table", 0x0173AAu, &ending_scene_char_steps_guile_table_data, 2, 1 },
	{ "ending_scene_char_steps_ken_table", 0x0173E4u, &ending_scene_char_steps_ken_table_data, 2, 1 },
	{ "ending_scene_char_steps_zangief_table", 0x017410u, &ending_scene_char_steps_zangief_table_data, 2, 1 },
	{ "ending_scene_char_steps_cammy_table", 0x01743Cu, &ending_scene_char_steps_cammy_table_data, 2, 1 },
	{ "ending_scene_char_steps_hawk_table", 0x017476u, &ending_scene_char_steps_hawk_table_data, 2, 1 },
	{ "ending_scene_char_steps_fei_table", 0x0174B0u, &ending_scene_char_steps_fei_table_data, 2, 1 },
	{ "ending_scene_char_sound_data", 0x017528u, &ending_scene_char_sound_data_data, 2, 1 },
	{ "ending_driver_steps_c_table", 0x01756Au, &ending_driver_steps_c_table_data, 2, 1 },
	{ "ending_c_step_dispatch_table", 0x0175B2u, &ending_c_step_dispatch_table_data, 2, 1 },
	{ "ending_c_setup_data", 0x01768Au, &ending_c_setup_data_data, 1, 1 },
	{ "ending_c_setup_data_2", 0x01768Bu, &ending_c_setup_data_2_data, 1, 1 },
	{ "ending_c_setup_cps_layer_ctrl", 0x0176AAu, &ending_c_setup_cps_layer_ctrl_data, 2, 1 },
	{ "ending_c_setup_obj_pri", 0x0176ACu, &ending_c_setup_obj_pri_data, 2, 1 },
	{ "ending_c_setup_put_bank", 0x0176AEu, &ending_c_setup_put_bank_data, 2, 1 },
	{ "ending_driver_steps_c_table_2", 0x017940u, &ending_driver_steps_c_table_2_data, 2, 1 },
	{ "ending_driver_steps_d_table", 0x017956u, &ending_driver_steps_d_table_data, 2, 1 },
	{ "ending_c_stage_steps_table", 0x017A1Eu, &ending_c_stage_steps_table_data, 2, 1 },
	{ "ending_d_step_flicker_data", 0x017CCEu, &ending_d_step_flicker_data_data, 1, 1 },
	{ "ending_d_flicker_tiles_data", 0x017DD4u, &ending_d_flicker_tiles_data_data, 1, 1 },
	{ "credits_scene_dispatch_table", 0x018050u, &credits_scene_dispatch_table_data, 2, 1 },
	{ "credits_palette_load_data", 0x0182E2u, &credits_palette_load_data_data, 4, 0 },
	{ "credits_palette_load_data_2", 0x0182E6u, &credits_palette_load_data_2_data, 4, 0 },
	{ "credits_palette_load_data_3", 0x0182EAu, &credits_palette_load_data_3_data, 4, 0 },
	{ "credits_palette_load_data_4", 0x0182EEu, &credits_palette_load_data_4_data, 4, 0 },
	{ "credits_palette_load_data_5", 0x0182F2u, &credits_palette_load_data_5_data, 4, 0 },
	{ "credits_palette_load_data_6", 0x0182F6u, &credits_palette_load_data_6_data, 4, 0 },
	{ "credits_palette_load_data_7", 0x0182FAu, &credits_palette_load_data_7_data, 4, 0 },
	{ "credits_palette_load_data_8", 0x0182FEu, &credits_palette_load_data_8_data, 4, 0 },
	{ "credits_obj_97_step_state_table", 0x01830Eu, &credits_obj_97_step_state_table_data, 2, 1 },
	{ "credits_obj_97_step_table", 0x0184ACu, &credits_obj_97_step_table_data, 2, 1 },
	{ "credits_obj_97_step_state_2_b_table", 0x0184D4u, &credits_obj_97_step_state_2_b_table_data, 2, 1 },
	{ "credits_obj_97_step_state_2_b_sub_4_table", 0x01850Cu, &credits_obj_97_step_state_2_b_sub_4_table_data, 2, 1 },
	{ "credits_sprites_put_data", 0x01858Au, &credits_sprites_put_data_data, 2, 1 },
	{ "credits_palette_grey_step_data", 0x018730u, &credits_palette_grey_step_data_data, 1, 1 },
	{ "ending_cammy_steps_table", 0x01875Cu, &ending_cammy_steps_table_data, 2, 1 },
	{ "ending_cammy_steps_b0_table", 0x01876Cu, &ending_cammy_steps_b0_table_data, 2, 1 },
	{ "ending_cammy_steps_b2_table", 0x0187C0u, &ending_cammy_steps_b2_table_data, 2, 1 },
	{ "ending_cammy_steps_b2_c0_table", 0x0187D2u, &ending_cammy_steps_b2_c0_table_data, 2, 1 },
	{ "ending_cammy_steps_b2_c2_table", 0x0188F8u, &ending_cammy_steps_b2_c2_table_data, 2, 1 },
	{ "ending_cammy_steps_b2_c4_table", 0x0189ACu, &ending_cammy_steps_b2_c4_table_data, 2, 1 },
	{ "ending_hawk_steps_table", 0x018A32u, &ending_hawk_steps_table_data, 2, 1 },
	{ "ending_hawk_steps_b0_table", 0x018A42u, &ending_hawk_steps_b0_table_data, 2, 1 },
	{ "ending_hawk_steps_b2_table", 0x018A96u, &ending_hawk_steps_b2_table_data, 2, 1 },
	{ "ending_hawk_steps_b2_c0_table", 0x018AA6u, &ending_hawk_steps_b2_c0_table_data, 2, 1 },
	{ "ending_hawk_steps_b2_c2_table", 0x018BD6u, &ending_hawk_steps_b2_c2_table_data, 2, 1 },
	{ "ending_fei_steps_table", 0x018C5Cu, &ending_fei_steps_table_data, 2, 1 },
	{ "ending_fei_steps_b0_table", 0x018C6Cu, &ending_fei_steps_b0_table_data, 2, 1 },
	{ "ending_fei_steps_b2_table", 0x018CEEu, &ending_fei_steps_b2_table_data, 2, 1 },
	{ "ending_fei_steps_b2_c0_table", 0x018D00u, &ending_fei_steps_b2_c0_table_data, 2, 1 },
	{ "ending_fei_steps_b2_c2_table", 0x018D8Eu, &ending_fei_steps_b2_c2_table_data, 2, 1 },
	{ "ending_fei_steps_b2_c4_table", 0x018EAAu, &ending_fei_steps_b2_c4_table_data, 2, 1 },
	{ "ending_deejay_steps_table", 0x018F30u, &ending_deejay_steps_table_data, 2, 1 },
	{ "ending_deejay_steps_b0_table", 0x018F40u, &ending_deejay_steps_b0_table_data, 2, 1 },
	{ "ending_deejay_steps_b2_table", 0x018F94u, &ending_deejay_steps_b2_table_data, 2, 1 },
	{ "ending_deejay_steps_b2_c0_table", 0x018FA8u, &ending_deejay_steps_b2_c0_table_data, 2, 1 },
	{ "ending_deejay_steps_b2_c2_table", 0x0190A4u, &ending_deejay_steps_b2_c2_table_data, 2, 1 },
	{ "ending_deejay_steps_b2_c4_table", 0x01916Au, &ending_deejay_steps_b2_c4_table_data, 2, 1 },
	{ "ending_deejay_steps_b2_c6_table", 0x019234u, &ending_deejay_steps_b2_c6_table_data, 2, 1 },
	{ "ending_boxer_steps_table", 0x01931Cu, &ending_boxer_steps_table_data, 2, 1 },
	{ "ending_boxer_steps_b0_table", 0x01932Cu, &ending_boxer_steps_b0_table_data, 2, 1 },
	{ "ending_boxer_steps_b2_table", 0x019380u, &ending_boxer_steps_b2_table_data, 2, 1 },
	{ "ending_boxer_steps_b2_c0_table", 0x019392u, &ending_boxer_steps_b2_c0_table_data, 2, 1 },
	{ "ending_boxer_steps_b2_c2_table", 0x01944Cu, &ending_boxer_steps_b2_c2_table_data, 2, 1 },
	{ "ending_boxer_steps_b2_c4_table", 0x019522u, &ending_boxer_steps_b2_c4_table_data, 2, 1 },
	{ "ending_claw_steps_table", 0x0195A8u, &ending_claw_steps_table_data, 2, 1 },
	{ "ending_claw_steps_b0_table", 0x0195B8u, &ending_claw_steps_b0_table_data, 2, 1 },
	{ "ending_claw_steps_b2_table", 0x01960Cu, &ending_claw_steps_b2_table_data, 2, 1 },
	{ "ending_claw_steps_b2_c0_table", 0x01961Eu, &ending_claw_steps_b2_c0_table_data, 2, 1 },
	{ "ending_claw_steps_b2_c2_table", 0x0196E4u, &ending_claw_steps_b2_c2_table_data, 2, 1 },
	{ "ending_claw_steps_b2_c4_table", 0x0197DAu, &ending_claw_steps_b2_c4_table_data, 2, 1 },
	{ "ending_sagat_steps_table", 0x019860u, &ending_sagat_steps_table_data, 2, 1 },
	{ "ending_sagat_steps_b0_table", 0x019870u, &ending_sagat_steps_b0_table_data, 2, 1 },
	{ "ending_sagat_steps_b2_table", 0x0198C4u, &ending_sagat_steps_b2_table_data, 2, 1 },
	{ "ending_sagat_steps_b2_c0_table", 0x0198D4u, &ending_sagat_steps_b2_c0_table_data, 2, 1 },
	{ "ending_sagat_steps_b2_c2_table", 0x019A04u, &ending_sagat_steps_b2_c2_table_data, 2, 1 },
	{ "ending_dictator_steps_table", 0x019A8Au, &ending_dictator_steps_table_data, 2, 1 },
	{ "ending_dictator_steps_b0_table", 0x019A9Au, &ending_dictator_steps_b0_table_data, 2, 1 },
	{ "ending_dictator_steps_b2_table", 0x019AEEu, &ending_dictator_steps_b2_table_data, 2, 1 },
	{ "ending_dictator_steps_b2_c0_table", 0x019AFEu, &ending_dictator_steps_b2_c0_table_data, 2, 1 },
	{ "ending_dictator_steps_b2_c2_table", 0x019C64u, &ending_dictator_steps_b2_c2_table_data, 2, 1 },
	{ "ending_scene_or_credits_step_table_2", 0x019CFCu, &ending_scene_or_credits_step_table_2_data, 2, 1 },
	{ "ending_scene_b_steps_table", 0x019D5Eu, &ending_scene_b_steps_table_data, 2, 1 },
	{ "ending_char_script_dispatch_table", 0x019DF8u, &ending_char_script_dispatch_table_data, 2, 1 },
	{ "ending_short_steps_a_table", 0x019E08u, &ending_short_steps_a_table_data, 2, 1 },
	{ "ending_short_steps_b_table", 0x019E64u, &ending_short_steps_b_table_data, 2, 1 },
	{ "ending_c_table", 0x019EDCu, &ending_c_table_data, 2, 1 },
	{ "ending_credits_text_run_table", 0x019F4Eu, &ending_credits_text_run_table_data, 2, 1 },
	{ "text_score_blink_text_tiles_put_data", 0x01AED0u, &text_score_blink_text_tiles_put_data_data, 2, 0 },
	{ "sprite_text_put_data_2", 0x01C4D4u, &sprite_text_put_data_2_data, 2, 0 },
	{ "text_score_put_list_choose_data", 0x01C5E0u, &text_score_put_list_choose_data_data, 2, 0 },
	{ "sprite_frame_put_data", 0x01EFBAu, &sprite_frame_put_data_data, 2, 0 },
	{ "action_lock_object_step_data", 0x028036u, &action_lock_object_step_data_data, 2, 1 },
	{ "object_helpers_action_lock_object_step_data", 0x028038u, &object_helpers_action_lock_object_step_data_data, 2, 1 },
	{ "obj8_type_table", 0x028286u, &obj8_type_table_data, 4, 1 },
	{ "guile_stage_00_step_table", 0x02850Eu, &guile_stage_00_step_table_data, 2, 1 },
	{ "stage_obj_01_step_table", 0x02870Cu, &stage_obj_01_step_table_data, 2, 1 },
	{ "stage_obj_01_start_data", 0x028736u, &stage_obj_01_start_data_data, 1, 1 },
	{ "stage_obj_01_init_unk5a", 0x028744u, &stage_obj_01_init_unk5a_data, 1, 1 },
	{ "stage_obj_01_init_anim_record", 0x028752u, &stage_obj_01_init_anim_record_data, 2, 1 },
	{ "stage_obj_01_run_table", 0x02877Cu, &stage_obj_01_run_table_data, 2, 1 },
	{ "stage_obj_01_step_state_2_variant_0_table", 0x0287A8u, &stage_obj_01_step_state_2_variant_0_table_data, 2, 1 },
	{ "stage_obj_01_cycle_palette_data", 0x0287F2u, &stage_obj_01_cycle_palette_data_data, 2, 1 },
	{ "stage_obj_01_step_state_2_variant_8_table", 0x0288C6u, &stage_obj_01_step_state_2_variant_8_table_data, 2, 1 },
	{ "stage_obj_01_step_state_2_variant_8_sub_2_table", 0x0288FAu, &stage_obj_01_step_state_2_variant_8_sub_2_table_data, 2, 1 },
	{ "stage_obj_01_step_state_2_variant_1a_table", 0x0289DEu, &stage_obj_01_step_state_2_variant_1a_table_data, 2, 1 },
	{ "stage_obj_01_script_start_data", 0x0289FCu, &stage_obj_01_script_start_data_data, 4, 1 },
	{ "stage_obj_01_variant_1a_idle_anim_script", 0x028A66u, &stage_obj_01_variant_1a_idle_anim_script_data, 4, 1 },
	{ "chun_stage_02_step_table", 0x0297C0u, &chun_stage_02_step_table_data, 2, 1 },
	{ "chun_stage_02_step_state_2_b_data", 0x0297EEu, &chun_stage_02_step_state_2_b_data_data, 2, 1 },
	{ "chun_stage_02_spawn_pair_data", 0x029892u, &chun_stage_02_spawn_pair_data_data, 2, 1 },
	{ "chun_stage_02_step_state_table", 0x0298B2u, &chun_stage_02_step_state_table_data, 2, 1 },
	{ "ken_stage_03_step_table", 0x029DBEu, &ken_stage_03_step_table_data, 2, 1 },
	{ "zangief_stage_04_step_table", 0x02A02Eu, &zangief_stage_04_step_table_data, 2, 1 },
	{ "ken_stage_05_step_table", 0x02A076u, &ken_stage_05_step_table_data, 2, 1 },
	{ "boxer_stage_06_step_table", 0x02A0DAu, &boxer_stage_06_step_table_data, 2, 1 },
	{ "boxer_stage_06_step_state_2_table", 0x02A158u, &boxer_stage_06_step_state_2_table_data, 2, 1 },
	{ "dhalsim_stage_07_step_data", 0x02AC9Eu, &dhalsim_stage_07_step_data_data, 2, 1 },
	{ "dhalsim_stage_07_step_state_2_b_table", 0x02ACF6u, &dhalsim_stage_07_step_state_2_b_table_data, 2, 1 },
	{ "dhalsim_stage_07_set_wait_data", 0x02AD0Eu, &dhalsim_stage_07_set_wait_data_data, 2, 1 },
	{ "dhalsim_stage_07_step_state_4_table", 0x02AD54u, &dhalsim_stage_07_step_state_4_table_data, 2, 1 },
	{ "dhalsim_stage_07_step_table", 0x02ADA4u, &dhalsim_stage_07_step_table_data, 2, 1 },
	{ "dhalsim_stage_07_init_data", 0x02ADD4u, &dhalsim_stage_07_init_data_data, 1, 1 },
	{ "dhalsim_stage_07_init_pos_x", 0x02ADD8u, &dhalsim_stage_07_init_pos_x_data, 2, 1 },
	{ "dhalsim_stage_07_init_pos_y", 0x02ADDAu, &dhalsim_stage_07_init_pos_y_data, 2, 1 },
	{ "dhalsim_stage_07_step_state_2_table", 0x02ADF4u, &dhalsim_stage_07_step_state_2_table_data, 2, 1 },
	{ "dhalsim_stage_07_step_state_2_sub_2_data", 0x02AE26u, &dhalsim_stage_07_step_state_2_sub_2_data_data, 2, 1 },
	{ "blanka_stage_08_step_table", 0x02B77Cu, &blanka_stage_08_step_table_data, 2, 1 },
	{ "blanka_stage_08_state_dispatch_table", 0x02BD50u, &blanka_stage_08_state_dispatch_table_data, 2, 1 },
	{ "blanka_stage_08_animate_at_random_table", 0x02BD6Au, &blanka_stage_08_animate_at_random_table_data, 2, 1 },
	{ "blanka_stage_08_set_wait_data", 0x02BD84u, &blanka_stage_08_set_wait_data_data, 2, 1 },
	{ "blanka_stage_08_anim_pick_data", 0x02BDC6u, &blanka_stage_08_anim_pick_data_data, 1, 1 },
	{ "honda_stage_09_step_table", 0x02BEC0u, &honda_stage_09_step_table_data, 2, 1 },
	{ "honda_stage_09_step_state_2_table", 0x02BEE8u, &honda_stage_09_step_state_2_table_data, 2, 1 },
	{ "honda_stage_09_set_wait_data", 0x02BF58u, &honda_stage_09_set_wait_data_data, 1, 1 },
	{ "honda_stage_09_spawn_by_frame_data", 0x02C002u, &honda_stage_09_spawn_by_frame_data_data, 2, 1 },
	{ "honda_stage_09_spawn_by_frame_data_2", 0x02C016u, &honda_stage_09_spawn_by_frame_data_2_data, 2, 1 },
	{ "honda_stage_0a_step_table", 0x02C24Cu, &honda_stage_0a_step_table_data, 2, 1 },
	{ "honda_stage_0b_step_table", 0x02C342u, &honda_stage_0b_step_table_data, 2, 1 },
	{ "honda_stage_0b_step_state_2_table", 0x02C386u, &honda_stage_0b_step_state_2_table_data, 2, 1 },
	{ "honda_stage_0b_step_state_2_sub_2_data", 0x02C3CEu, &honda_stage_0b_step_state_2_sub_2_data_data, 1, 1 },
	{ "claw_stage_0c_step_table", 0x02C64Au, &claw_stage_0c_step_table_data, 2, 1 },
	{ "dictator_stage_0d_step_table", 0x02CC58u, &dictator_stage_0d_step_table_data, 2, 1 },
	{ "honda_stage_0e_step_table", 0x02D0A6u, &honda_stage_0e_step_table_data, 2, 1 },
	{ "honda_stage_0e_step_state_2_table", 0x02D0D0u, &honda_stage_0e_step_state_2_table_data, 2, 1 },
	{ "debris_17_step_table", 0x02D22Au, &debris_17_step_table_data, 2, 1 },
	{ "debris_17_run_table", 0x02D278u, &debris_17_run_table_data, 2, 1 },
	{ "debris_17_launch_data", 0x02D2E4u, &debris_17_launch_data_data, 2, 1 },
	{ "debris_17_launch_vel_y", 0x02D2F4u, &debris_17_launch_vel_y_data, 2, 1 },
	{ "debris_17_launch_random_data", 0x02D304u, &debris_17_launch_random_data_data, 2, 1 },
	{ "debris_17_launch_data_2", 0x02D314u, &debris_17_launch_data_2_data, 2, 1 },
	{ "debris_17_launch_fall_speed", 0x02D334u, &debris_17_launch_fall_speed_data, 2, 1 },
	{ "debris_17_bounce_data", 0x02D3A2u, &debris_17_bounce_data_data, 2, 1 },
	{ "boxer_stage_0f_step_table", 0x02D494u, &boxer_stage_0f_step_table_data, 2, 1 },
	{ "boxer_stage_0f_step_state_0_table", 0x02D4A8u, &boxer_stage_0f_step_state_0_table_data, 2, 1 },
	{ "boxer_stage_0f_set_up_data", 0x02D4D4u, &boxer_stage_0f_set_up_data_data, 1, 1 },
	{ "boxer_stage_0f_step_state_0_start_timer", 0x02D4E4u, &boxer_stage_0f_step_state_0_start_timer_data, 1, 1 },
	{ "boxer_stage_0f_run_table", 0x02D536u, &boxer_stage_0f_run_table_data, 2, 1 },
	{ "boxer_stage_0f_launch_data", 0x02D560u, &boxer_stage_0f_launch_data_data, 2, 1 },
	{ "boxer_stage_0f_step_state_2_start_vel_x", 0x02D570u, &boxer_stage_0f_step_state_2_start_vel_x_data, 2, 1 },
	{ "boxer_stage_0f_step_state_2_start_accel_x", 0x02D576u, &boxer_stage_0f_step_state_2_start_accel_x_data, 2, 1 },
	{ "boxer_stage_10_step_table", 0x02D5BCu, &boxer_stage_10_step_table_data, 2, 1 },
	{ "boxer_stage_10_init_table", 0x02D5D0u, &boxer_stage_10_init_table_data, 2, 1 },
	{ "boxer_stage_10_set_up_data", 0x02D5E8u, &boxer_stage_10_set_up_data_data, 1, 1 },
	{ "boxer_stage_10_step_state_0_sub_2_data", 0x02D632u, &boxer_stage_10_step_state_0_sub_2_data_data, 1, 1 },
	{ "boxer_stage_10_step_state_2_table", 0x02D66Eu, &boxer_stage_10_step_state_2_table_data, 2, 1 },
	{ "boxer_stage_10_launch_data", 0x02D6BEu, &boxer_stage_10_launch_data_data, 1, 1 },
	{ "boxer_stage_10_step_state_2_start_vel_x", 0x02D6C6u, &boxer_stage_10_step_state_2_start_vel_x_data, 2, 1 },
	{ "boxer_stage_10_step_state_2_start_vel_y", 0x02D6D6u, &boxer_stage_10_step_state_2_start_vel_y_data, 2, 1 },
	{ "boxer_stage_10_step_state_2_start_accel_x", 0x02D6E6u, &boxer_stage_10_step_state_2_start_accel_x_data, 2, 1 },
	{ "boxer_stage_10_step_state_2_start_accel_y", 0x02D6F6u, &boxer_stage_10_step_state_2_start_accel_y_data, 2, 1 },
	{ "ryu_stage_11_step_table", 0x02D982u, &ryu_stage_11_step_table_data, 2, 1 },
	{ "ryu_stage_11_start_data", 0x02DA04u, &ryu_stage_11_start_data_data, 2, 1 },
	{ "ryu_stage_11_init_pos_y", 0x02DA06u, &ryu_stage_11_init_pos_y_data, 2, 1 },
	{ "ryu_stage_11_init_timer", 0x02DA24u, &ryu_stage_11_init_timer_data, 1, 1 },
	{ "ryu_stage_11_init_random_data", 0x02DA28u, &ryu_stage_11_init_random_data_data, 2, 1 },
	{ "ryu_stage_11_step_state_2_table", 0x02DA50u, &ryu_stage_11_step_state_2_table_data, 2, 1 },
	{ "ryu_stage_11_wait_data", 0x02DA7Au, &ryu_stage_11_wait_data_data, 1, 1 },
	{ "start_screen_obj_12_dispatch_table", 0x02DE66u, &start_screen_obj_12_dispatch_table_data, 2, 1 },
	{ "start_screen_obj_12_state_0_table", 0x02DE7Au, &start_screen_obj_12_state_0_table_data, 2, 1 },
	{ "start_screen_obj_12_state_2_table", 0x02DF0Au, &start_screen_obj_12_state_2_table_data, 2, 1 },
	{ "chun_stage_15_step_table", 0x02E166u, &chun_stage_15_step_table_data, 2, 1 },
	{ "chun_stage_15_init_data", 0x02E194u, &chun_stage_15_init_data_data, 1, 1 },
	{ "obj_type_14_step_table", 0x02E98Cu, &obj_type_14_step_table_data, 2, 1 },
	{ "attract_intro_1a_scene_step_table", 0x02ED42u, &attract_intro_1a_scene_step_table_data, 2, 1 },
	{ "obj_substate_dispatch_cull_table", 0x02EDA2u, &obj_substate_dispatch_cull_table_data, 2, 1 },
	{ "contact_effect_18_step_table", 0x02F1E8u, &contact_effect_18_step_table_data, 2, 1 },
	{ "contact_effect_18_init_data", 0x02F20Eu, &contact_effect_18_init_data_data, 2, 1 },
	{ "contact_effect_18_init_pos_y", 0x02F210u, &contact_effect_18_init_pos_y_data, 2, 1 },
	{ "contact_effect_18_step_state_2_table", 0x02F222u, &contact_effect_18_step_state_2_table_data, 2, 1 },
	{ "contact_effect_18_spawn_debris_data", 0x02F284u, &contact_effect_18_spawn_debris_data_data, 1, 1 },
	{ "split_dispatch4_read_table", 0x02F510u, &split_dispatch4_read_table_data, 2, 1 },
	{ "attract_intro_16_scene_step_table", 0x02F5E2u, &attract_intro_16_scene_step_table_data, 2, 1 },
	{ "attract_intro_16_scene_step_state_0_table", 0x02F5F6u, &attract_intro_16_scene_step_state_0_table_data, 2, 1 },
	{ "attract_intro_16_scene_step_state_2_table", 0x02F760u, &attract_intro_16_scene_step_state_2_table_data, 2, 1 },
	{ "continue_obj_1b_dispatch_table", 0x02F880u, &continue_obj_1b_dispatch_table_data, 2, 1 },
	{ "continue_obj_1b_state_2_table", 0x02F8F0u, &continue_obj_1b_state_2_table_data, 2, 1 },
	{ "continue_obj_1b_sound_post_sound_id", 0x02F9E8u, &continue_obj_1b_sound_post_sound_id_data, 2, 1 },
	{ "stage_obj_1c_step_table", 0x02FF7Eu, &stage_obj_1c_step_table_data, 2, 1 },
	{ "stage_obj_1c_step_state_2_table", 0x030018u, &stage_obj_1c_step_state_2_table_data, 2, 1 },
	{ "stage_obj_1c_launch_data", 0x0300E0u, &stage_obj_1c_launch_data_data, 2, 1 },
	{ "stage_obj_1c_step_state_2_start_vel_y", 0x0300F0u, &stage_obj_1c_step_state_2_start_vel_y_data, 2, 1 },
	{ "stage_obj_1c_step_state_2_start_random_data", 0x030100u, &stage_obj_1c_step_state_2_start_random_data_data, 2, 1 },
	{ "stage_obj_1c_launch_data_2", 0x030110u, &stage_obj_1c_launch_data_2_data, 2, 1 },
	{ "stage_obj_1c_step_state_2_start_top_y", 0x030120u, &stage_obj_1c_step_state_2_start_top_y_data, 2, 1 },
	{ "stage_obj_1c_step_state_2_sub_2_data", 0x030170u, &stage_obj_1c_step_state_2_sub_2_data_data, 2, 1 },
	{ "char_dispatch_b_script", 0x0303A0u, &char_dispatch_b_script_data, 4, 0 },
	{ "player_pick_by_side_table", 0x0305C2u, &player_pick_by_side_table_data, 2, 1 },
	{ "player_pick_by_side_state_2_data", 0x0305FAu, &player_pick_by_side_state_2_data_data, 2, 1 },
	{ "select_player_pick_by_side_run_pos_y", 0x0305FCu, &select_player_pick_by_side_run_pos_y_data, 2, 1 },
	{ "player_pick_by_side_state_2_table", 0x03067Au, &player_pick_by_side_state_2_table_data, 2, 1 },
	{ "character_portrait_2c_step_table", 0x0306CAu, &character_portrait_2c_step_table_data, 2, 1 },
	{ "select_obj_2e_step_table", 0x030A32u, &select_obj_2e_step_table_data, 2, 1 },
	{ "select_obj_2e_step_state_0_table", 0x030A46u, &select_obj_2e_step_state_0_table_data, 2, 1 },
	{ "select_obj_2e_aim_data", 0x030AD2u, &select_obj_2e_aim_data_data, 2, 1 },
	{ "select_obj_2e_step_state_0_start_pos_y", 0x030AD4u, &select_obj_2e_step_state_0_start_pos_y_data, 2, 1 },
	{ "select_obj_2e_step_state_0_start_target_x", 0x030AD6u, &select_obj_2e_step_state_0_start_target_x_data, 2, 1 },
	{ "select_obj_2e_step_state_0_start_target_y", 0x030AD8u, &select_obj_2e_step_state_0_start_target_y_data, 2, 1 },
	{ "select_obj_4e_step_table", 0x031142u, &select_obj_4e_step_table_data, 2, 1 },
	{ "select_obj_1e_step_table", 0x031272u, &select_obj_1e_step_table_data, 2, 1 },
	{ "select_obj_1e_step_state_0_table", 0x031286u, &select_obj_1e_step_state_0_table_data, 2, 1 },
	{ "select_obj_91_step_table", 0x0317DEu, &select_obj_91_step_table_data, 2, 1 },
	{ "select_obj_91_step_state_0_table", 0x0317F2u, &select_obj_91_step_state_0_table_data, 2, 1 },
	{ "select_obj_91_step_state_2_table", 0x031852u, &select_obj_91_step_state_2_table_data, 2, 1 },
	{ "select_portrait_draw_a_data", 0x03BFC6u, &select_portrait_draw_a_data_data, 2, 1 },
	{ "select_portrait_draw_a_data_2", 0x03BFE6u, &select_portrait_draw_a_data_2_data, 2, 1 },
	{ "select_portrait_draw_b_data", 0x03C0A2u, &select_portrait_draw_b_data_data, 2, 1 },
	{ "select_portrait_draw_b_data_2", 0x03C0C2u, &select_portrait_draw_b_data_2_data, 2, 1 },
	{ "credits_obj_97_next_page_or_last_data", 0x0405AEu, &credits_obj_97_next_page_or_last_data_data, 2, 0 },
	{ "stage_ambient_spawn_data", 0x046144u, &stage_ambient_spawn_data_data, 2, 1 },
	{ "round_banner_22_handler_table", 0x0468E2u, &round_banner_22_handler_table_data, 2, 1 },
	{ "round_banner_22_substep_step_table", 0x046984u, &round_banner_22_substep_step_table_data, 2, 1 },
	{ "round_banner_22_substep_step_substate_table", 0x04699Eu, &round_banner_22_substep_step_substate_table_data, 2, 1 },
	{ "stage_prop_24_step_table", 0x046F72u, &stage_prop_24_step_table_data, 2, 1 },
	{ "stage_prop_24_step_variant_0_table", 0x046F94u, &stage_prop_24_step_variant_0_table_data, 2, 1 },
	{ "stage_prop_24_step_variant_2_table", 0x04700Eu, &stage_prop_24_step_variant_2_table_data, 2, 1 },
	{ "stage_prop_24_step_variant_4_table", 0x047032u, &stage_prop_24_step_variant_4_table_data, 2, 1 },
	{ "stage_prop_24_step_variant_a_table", 0x047090u, &stage_prop_24_step_variant_a_table_data, 2, 1 },
	{ "stage_prop_24_step_variant_a_state_2_table", 0x0470C8u, &stage_prop_24_step_variant_a_state_2_table_data, 2, 1 },
	{ "stage_prop_24_step_variant_c_table", 0x04710Eu, &stage_prop_24_step_variant_c_table_data, 2, 1 },
	{ "stage_prop_24_step_variant_c_state_2_table", 0x047142u, &stage_prop_24_step_variant_c_state_2_table_data, 2, 1 },
	{ "stage_prop_24_switcher_switch_data", 0x04715Au, &stage_prop_24_switcher_switch_data_data, 1, 1 },
	{ "stage_prop_24_step_variant_e_table", 0x047180u, &stage_prop_24_step_variant_e_table_data, 2, 1 },
	{ "stage_prop_24_step_variant_10_table", 0x0471A8u, &stage_prop_24_step_variant_10_table_data, 2, 1 },
	{ "stage_prop_24_placed_start_data", 0x0471F6u, &stage_prop_24_placed_start_data_data, 2, 1 },
	{ "player_effect_25_step_table", 0x047990u, &player_effect_25_step_table_data, 2, 1 },
	{ "player_effect_25_step_variant_0_table", 0x0479C4u, &player_effect_25_step_variant_0_table_data, 2, 1 },
	{ "player_effect_25_step_variant_2_table", 0x047A1Au, &player_effect_25_step_variant_2_table_data, 2, 1 },
	{ "player_effect_25_step_variant_4_table", 0x047A3Eu, &player_effect_25_step_variant_4_table_data, 2, 1 },
	{ "player_effect_25_step_variant_6_table", 0x047C8Au, &player_effect_25_step_variant_6_table_data, 2, 1 },
	{ "player_effect_25_step_variant_8_table", 0x047CECu, &player_effect_25_step_variant_8_table_data, 2, 1 },
	{ "player_effect_25_step_variant_a_table", 0x047D6Cu, &player_effect_25_step_variant_a_table_data, 2, 1 },
	{ "player_effect_25_step_variant_c_table", 0x0480E4u, &player_effect_25_step_variant_c_table_data, 2, 1 },
	{ "player_effect_25_step_variant_e_table", 0x04825Au, &player_effect_25_step_variant_e_table_data, 2, 1 },
	{ "player_effect_25_step_variant_10_table", 0x048364u, &player_effect_25_step_variant_10_table_data, 2, 1 },
	{ "player_effect_25_step_variant_12_table", 0x048522u, &player_effect_25_step_variant_12_table_data, 2, 1 },
	{ "obj_substate_cull_a_table", 0x0485AAu, &obj_substate_cull_a_table_data, 2, 1 },
	{ "player_effect_25_step_variant_14_table", 0x04867Cu, &player_effect_25_step_variant_14_table_data, 2, 1 },
	{ "player_effect_25_step_variant_14_state_2_table", 0x048704u, &player_effect_25_step_variant_14_state_2_table_data, 2, 1 },
	{ "player_effect_25_step_variant_16_table", 0x0487BEu, &player_effect_25_step_variant_16_table_data, 2, 1 },
	{ "player_effect_25_step_variant_16_state_0_table", 0x0487D2u, &player_effect_25_step_variant_16_state_0_table_data, 2, 1 },
	{ "player_effect_25_step_variant_16_state_2_table", 0x04887Cu, &player_effect_25_step_variant_16_state_2_table_data, 2, 1 },
	{ "player_effect_25_step_variant_18_table", 0x048966u, &player_effect_25_step_variant_18_table_data, 2, 1 },
	{ "player_effect_25_step_variant_18_state_2_table", 0x0489F0u, &player_effect_25_step_variant_18_state_2_table_data, 2, 1 },
	{ "player_effect_25_step_variant_1a_table", 0x048AC4u, &player_effect_25_step_variant_1a_table_data, 2, 1 },
	{ "player_effect_25_step_variant_1c_table", 0x048C08u, &player_effect_25_step_variant_1c_table_data, 2, 1 },
	{ "player_effect_25_step_variant_1e_table", 0x048D84u, &player_effect_25_step_variant_1e_table_data, 2, 1 },
	{ "player_effect_25_step_variant_1e_state_2_table", 0x048E0Eu, &player_effect_25_step_variant_1e_state_2_table_data, 2, 1 },
	{ "player_effect_25_step_variant_20_table", 0x04907Au, &player_effect_25_step_variant_20_table_data, 2, 1 },
	{ "player_effect_25_region_animated_place_table", 0x049082u, &player_effect_25_region_animated_place_table_data, 2, 1 },
	{ "player_effect_25_region_animated_first_table", 0x0490D4u, &player_effect_25_region_animated_first_table_data, 2, 1 },
	{ "player_effect_25_step_variant_22_table", 0x04A528u, &player_effect_25_step_variant_22_table_data, 2, 1 },
	{ "player_effect_25_step_variant_22_state_2_table", 0x04A5BEu, &player_effect_25_step_variant_22_state_2_table_data, 2, 1 },
	{ "player_effect_25_step_variant_24_table", 0x04A70Eu, &player_effect_25_step_variant_24_table_data, 2, 1 },
	{ "player_effect_25_step_variant_26_table", 0x04A820u, &player_effect_25_step_variant_26_table_data, 2, 1 },
	{ "claw_drop_28_step_table", 0x04A9E2u, &claw_drop_28_step_table_data, 2, 1 },
	{ "claw_drop_28_step_state_2_table", 0x04AAD4u, &claw_drop_28_step_state_2_table_data, 2, 1 },
	{ "ending_obj_2a_step_table", 0x04AE74u, &ending_obj_2a_step_table_data, 2, 1 },
	{ "ending_obj_2a_init_data", 0x04AEFCu, &ending_obj_2a_init_data_data, 2, 1 },
	{ "ending_obj_2a_init_timer", 0x04AF08u, &ending_obj_2a_init_timer_data, 2, 1 },
	{ "obj_state_dispatch_a_table", 0x04B04Au, &obj_state_dispatch_a_table_data, 2, 1 },
	{ "obj_palette_and_anim_install_b_data", 0x04B086u, &obj_palette_and_anim_install_b_data_data, 1, 1 },
	{ "obj_type_2d_step_table", 0x04B6CEu, &obj_type_2d_step_table_data, 2, 1 },
	{ "obj_type_2d_step_state_2_table", 0x04B72Au, &obj_type_2d_step_state_2_table_data, 2, 1 },
	{ "attract_intro_13_scene_step_table", 0x04B962u, &attract_intro_13_scene_step_table_data, 2, 1 },
	{ "attract_intro_13_scene_step_state_2_table", 0x04B9DEu, &attract_intro_13_scene_step_state_2_table_data, 2, 1 },
	{ "ending_obj_2f_step_table", 0x04C3EEu, &ending_obj_2f_step_table_data, 2, 1 },
	{ "obj_palette_and_anim_install_a_data", 0x04C424u, &obj_palette_and_anim_install_a_data_data, 1, 1 },
	{ "obj_dispatch_arms_family_table", 0x04C736u, &obj_dispatch_arms_family_table_data, 2, 1 },
	{ "obj_arms_family_init_table", 0x04C754u, &obj_arms_family_init_table_data, 2, 1 },
	{ "obj_arms_family_state_2_table", 0x04C79Eu, &obj_arms_family_state_2_table_data, 2, 1 },
	{ "hit_effect_20_step_table", 0x04C8CAu, &hit_effect_20_step_table_data, 2, 1 },
	{ "hit_effect_20_init_data", 0x04C940u, &hit_effect_20_init_data_data, 2, 0 },
	{ "hit_effect_20_init_data_2", 0x04C942u, &hit_effect_20_init_data_2_data, 2, 0 },
	{ "hit_reaction_body_default_substate_arm_0_data", 0x04D0A0u, &hit_reaction_body_default_substate_arm_0_data_data, 1, 1 },
	{ "hit_effect_23_step_table", 0x04D12Au, &hit_effect_23_step_table_data, 2, 1 },
	{ "hit_effect_23_step_variant_0_table", 0x04D144u, &hit_effect_23_step_variant_0_table_data, 2, 1 },
	{ "hit_effect_23_step_variant_4_table", 0x04D1FAu, &hit_effect_23_step_variant_4_table_data, 2, 1 },
	{ "hit_effect_23_variant_4_init_table", 0x04D20Eu, &hit_effect_23_variant_4_init_table_data, 2, 1 },
	{ "hit_effect_23_step_variant_4_state_2_data", 0x04D34Au, &hit_effect_23_step_variant_4_state_2_data_data, 2, 1 },
	{ "hit_effect_23_step_variant_6_table", 0x04D35Eu, &hit_effect_23_step_variant_6_table_data, 2, 1 },
	{ "hit_effect_23_variant_6_init_data", 0x04D3CCu, &hit_effect_23_variant_6_init_data_data, 2, 1 },
	{ "hit_effect_23_variant_6_init_data_2", 0x04D3CEu, &hit_effect_23_variant_6_init_data_2_data, 2, 1 },
	{ "hit_effect_23_place_by_owner_data", 0x04D442u, &hit_effect_23_place_by_owner_data_data, 2, 1 },
	{ "hit_effect_23_step_variant_8_table", 0x04D4CEu, &hit_effect_23_step_variant_8_table_data, 2, 1 },
	{ "hit_effect_23_random_offset_data", 0x04D51Cu, &hit_effect_23_random_offset_data_data, 1, 1 },
	{ "ending_obj_32_step_table", 0x04DA62u, &ending_obj_32_step_table_data, 2, 1 },
	{ "ending_obj_32_obj_palette_and_anim_install_b_data", 0x04DA9Eu, &ending_obj_32_obj_palette_and_anim_install_b_data_data, 1, 1 },
	{ "stage_obj_33_step_table", 0x04DC02u, &stage_obj_33_step_table_data, 2, 1 },
	{ "stage_obj_33_start_data", 0x04DC42u, &stage_obj_33_start_data_data, 2, 1 },
	{ "hit_spark_spawn_timer", 0x04DE02u, &hit_spark_spawn_timer_data, 1, 1 },
	{ "hit_spark_35_step_table", 0x04DE3Cu, &hit_spark_35_step_table_data, 2, 1 },
	{ "camera_shake_obj_36_step_table", 0x04E190u, &camera_shake_obj_36_step_table_data, 2, 1 },
	{ "camera_shake_obj_36_shake_table", 0x04E216u, &camera_shake_obj_36_shake_table_data, 2, 1 },
	{ "hud_part_39_step_table", 0x04E290u, &hud_part_39_step_table_data, 2, 1 },
	{ "player_effect_3a_step_table", 0x04E770u, &player_effect_3a_step_table_data, 2, 1 },
	{ "player_effect_3a_step_state_2_table", 0x04E832u, &player_effect_3a_step_state_2_table_data, 2, 1 },
	{ "obj_move_family_dispatch_table", 0x04E9C0u, &obj_move_family_dispatch_table_data, 2, 1 },
	{ "round_end_obj_3b_obj_move_family_init_table", 0x04EA06u, &round_end_obj_3b_obj_move_family_init_table_data, 2, 1 },
	{ "obj_move_family_init_data", 0x04EA10u, &obj_move_family_init_data_data, 2, 1 },
	{ "round_end_obj_3b_obj_move_family_init_pos_y", 0x04EA12u, &round_end_obj_3b_obj_move_family_init_pos_y_data, 2, 1 },
	{ "round_end_obj_3b_vital_bonus_init_bonus_bcd", 0x04EB0Cu, &round_end_obj_3b_vital_bonus_init_bonus_bcd_data, 2, 1 },
	{ "obj_move_family_state_2_table", 0x04EBEEu, &obj_move_family_state_2_table_data, 2, 1 },
	{ "round_end_obj_3b_text_pick_data", 0x04EE0Eu, &round_end_obj_3b_text_pick_data_data, 2, 1 },
	{ "round_end_obj_3b_text_pick_data_2", 0x04EE16u, &round_end_obj_3b_text_pick_data_2_data, 4, 1 },
	{ "obj_type_8a_step_table", 0x04EE32u, &obj_type_8a_step_table_data, 2, 1 },
	{ "obj_type_8d_step_table", 0x04EF2Au, &obj_type_8d_step_table_data, 2, 1 },
	{ "obj_type_8d_step_variant_0_table", 0x04EF38u, &obj_type_8d_step_variant_0_table_data, 2, 1 },
	{ "cpu_entrance_3c_step_table", 0x04F128u, &cpu_entrance_3c_step_table_data, 2, 1 },
	{ "cpu_entrance_3c_step_variant_0_table", 0x04F136u, &cpu_entrance_3c_step_variant_0_table_data, 2, 1 },
	{ "ending_obj_3d_step_table", 0x04F26Cu, &ending_obj_3d_step_table_data, 2, 1 },
	{ "ending_obj_3d_init_data", 0x04F2CCu, &ending_obj_3d_init_data_data, 2, 1 },
	{ "start_screen_obj_26_step_table", 0x0501D8u, &start_screen_obj_26_step_table_data, 2, 1 },
	{ "legal_text_29_step_table", 0x050228u, &legal_text_29_step_table_data, 2, 1 },
	{ "start_screen_obj_65_step_table", 0x0504B8u, &start_screen_obj_65_step_table_data, 2, 1 },
	{ "start_screen_obj_65_step_state_2_table", 0x0504E8u, &start_screen_obj_65_step_state_2_table_data, 2, 1 },
	{ "start_screen_obj_3e_step_table", 0x05050Au, &start_screen_obj_3e_step_table_data, 2, 1 },
	{ "obj_type_41_step_table", 0x0513E4u, &obj_type_41_step_table_data, 2, 1 },
	{ "obj_type_41_step_variant_0_table", 0x051402u, &obj_type_41_step_variant_0_table_data, 2, 1 },
	{ "obj_type_41_step_variant_0_init_pos_x", 0x05145Au, &obj_type_41_step_variant_0_init_pos_x_data, 2, 1 },
	{ "obj_type_41_step_variant_0_init_pos_y", 0x051460u, &obj_type_41_step_variant_0_init_pos_y_data, 2, 1 },
	{ "obj_type_41_step_variant_0_init_vel_x", 0x051466u, &obj_type_41_step_variant_0_init_vel_x_data, 2, 1 },
	{ "obj_type_41_step_variant_0_init_vel_y", 0x05146Cu, &obj_type_41_step_variant_0_init_vel_y_data, 2, 1 },
	{ "obj_substate_friction_cull_table", 0x051490u, &obj_substate_friction_cull_table_data, 2, 1 },
	{ "obj_type_41_step_variant_2_table", 0x0514C2u, &obj_type_41_step_variant_2_table_data, 2, 1 },
	{ "obj_type_41_step_variant_2_state_2_table", 0x051534u, &obj_type_41_step_variant_2_state_2_table_data, 2, 1 },
	{ "obj_type_41_step_variant_4_table", 0x051566u, &obj_type_41_step_variant_4_table_data, 2, 1 },
	{ "obj_type_41_step_variant_4_state_2_table", 0x05162Eu, &obj_type_41_step_variant_4_state_2_table_data, 2, 1 },
	{ "obj_type_41_step_variant_a_table", 0x051660u, &obj_type_41_step_variant_a_table_data, 2, 1 },
	{ "obj_type_41_step_variant_a_init_pos_x", 0x0516B0u, &obj_type_41_step_variant_a_init_pos_x_data, 2, 1 },
	{ "obj_type_41_step_variant_a_init_pos_y", 0x0516B8u, &obj_type_41_step_variant_a_init_pos_y_data, 2, 1 },
	{ "obj_type_41_step_variant_a_init_vel_x", 0x0516C0u, &obj_type_41_step_variant_a_init_vel_x_data, 2, 1 },
	{ "obj_type_41_step_variant_a_init_vel_y", 0x0516C8u, &obj_type_41_step_variant_a_init_vel_y_data, 2, 1 },
	{ "obj_type_41_step_variant_a_state_2_table", 0x0516F4u, &obj_type_41_step_variant_a_state_2_table_data, 2, 1 },
	{ "obj_type_41_step_variant_c_table", 0x05173Cu, &obj_type_41_step_variant_c_table_data, 2, 1 },
	{ "obj_type_41_step_variant_c_init_pos_x", 0x05178Eu, &obj_type_41_step_variant_c_init_pos_x_data, 2, 1 },
	{ "obj_type_41_step_variant_c_init_pos_y", 0x051794u, &obj_type_41_step_variant_c_init_pos_y_data, 2, 1 },
	{ "obj_type_41_step_variant_c_init_vel_x", 0x05179Au, &obj_type_41_step_variant_c_init_vel_x_data, 2, 1 },
	{ "obj_type_41_step_variant_c_init_vel_y", 0x0517A0u, &obj_type_41_step_variant_c_init_vel_y_data, 2, 1 },
	{ "obj_type_41_step_variant_c_state_2_table", 0x0517C4u, &obj_type_41_step_variant_c_state_2_table_data, 2, 1 },
	{ "obj_type_41_step_variant_e_table", 0x0517F6u, &obj_type_41_step_variant_e_table_data, 2, 1 },
	{ "obj_type_41_step_variant_e_init_data", 0x051838u, &obj_type_41_step_variant_e_init_data_data, 2, 1 },
	{ "obj_type_41_step_variant_e_init_pos_y", 0x05183Cu, &obj_type_41_step_variant_e_init_pos_y_data, 2, 1 },
	{ "obj_type_41_step_variant_e_state_2_table", 0x05185Au, &obj_type_41_step_variant_e_state_2_table_data, 2, 1 },
	{ "obj_type_41_step_variant_e_state_2_start_data", 0x051886u, &obj_type_41_step_variant_e_state_2_start_data_data, 2, 1 },
	{ "ending_fei_40_step_table", 0x051BECu, &ending_fei_40_step_table_data, 2, 1 },
	{ "ending_fei_40_obj_palette_and_anim_install_b_data", 0x051C28u, &ending_fei_40_obj_palette_and_anim_install_b_data_data, 1, 1 },
	{ "linked_scene_obj_30_scene_step_table", 0x051DD8u, &linked_scene_obj_30_scene_step_table_data, 2, 1 },
	{ "linked_scene_obj_30_scene_step_variant_0_table", 0x051DF0u, &linked_scene_obj_30_scene_step_variant_0_table_data, 2, 1 },
	{ "linked_scene_obj_30_scene_step_variant_2_table", 0x051E34u, &linked_scene_obj_30_scene_step_variant_2_table_data, 2, 1 },
	{ "linked_scene_obj_30_scene_step_variant_4_table", 0x051E72u, &linked_scene_obj_30_scene_step_variant_4_table_data, 2, 1 },
	{ "linked_scene_obj_30_scene_step_variant_6_table", 0x051EA8u, &linked_scene_obj_30_scene_step_variant_6_table_data, 2, 1 },
	{ "linked_scene_obj_30_scene_step_variant_8_table", 0x051F8Au, &linked_scene_obj_30_scene_step_variant_8_table_data, 2, 1 },
	{ "hud_part_51_step_table", 0x053022u, &hud_part_51_step_table_data, 2, 1 },
	{ "hud_part_51_init_data", 0x053046u, &hud_part_51_init_data_data, 2, 1 },
	{ "hud_part_90_step_table", 0x053094u, &hud_part_90_step_table_data, 2, 1 },
	{ "hud_part_90_init_data", 0x0530CAu, &hud_part_90_init_data_data, 2, 1 },
	{ "ending_obj_42_step_table", 0x0533FEu, &ending_obj_42_step_table_data, 2, 1 },
	{ "ending_obj_42_obj_palette_and_anim_install_b_data", 0x05343Au, &ending_obj_42_obj_palette_and_anim_install_b_data_data, 1, 1 },
	{ "round_announce_48_step_table", 0x05382Cu, &round_announce_48_step_table_data, 2, 1 },
	{ "round_announce_48_sub_step_table", 0x0538BAu, &round_announce_48_sub_step_table_data, 2, 1 },
	{ "obj_type_49_step_table", 0x053E6Eu, &obj_type_49_step_table_data, 2, 1 },
	{ "obj_type_49_init_data", 0x053EF6u, &obj_type_49_init_data_data, 2, 0 },
	{ "obj_type_49_init_pos_y", 0x053EF8u, &obj_type_49_init_pos_y_data, 2, 0 },
	{ "object_helpers_obj_type_49_init_data", 0x053F16u, &object_helpers_obj_type_49_init_data_data, 4, 0 },
	{ "round_end_obj_4a_step_table", 0x053F62u, &round_end_obj_4a_step_table_data, 2, 1 },
	{ "round_end_obj_4a_step_state_2_table", 0x053FAEu, &round_end_obj_4a_step_state_2_table_data, 2, 1 },
	{ "round_end_obj_4b_step_table", 0x054056u, &round_end_obj_4b_step_table_data, 2, 1 },
	{ "round_end_obj_4b_init_data", 0x0540AAu, &round_end_obj_4b_init_data_data, 2, 1 },
	{ "obj8_class_dispatch_table", 0x054278u, &obj8_class_dispatch_table_data, 2, 1 },
	{ "obj8_class_init_data", 0x0542DAu, &obj8_class_init_data_data, 2, 1 },
	{ "hud_part_4c_obj8_class_init_pos_y", 0x0542DCu, &hud_part_4c_obj8_class_init_pos_y_data, 2, 1 },
	{ "hud_part_4c_obj8_class_init_tiles_ptr", 0x0542E2u, &hud_part_4c_obj8_class_init_tiles_ptr_data, 4, 1 },
	{ "hud_part_4c_icon_1d6_data", 0x054332u, &hud_part_4c_icon_1d6_data_data, 2, 1 },
	{ "hud_part_4c_icons_200_data", 0x054342u, &hud_part_4c_icons_200_data_data, 2, 1 },
	{ "hud_part_4c_icons_200_data_2", 0x0543B0u, &hud_part_4c_icons_200_data_2_data, 2, 1 },
	{ "hud_part_4c_data", 0x0543FAu, &hud_part_4c_data_data, 2, 1 },
	{ "obj8_type33_table", 0x0545B8u, &obj8_type33_table_data, 2, 1 },
	{ "obj8_type33_sub_state_table", 0x05461Au, &obj8_type33_sub_state_table_data, 2, 1 },
	{ "hud_obj_21_sub_step_table", 0x05462Eu, &hud_obj_21_sub_step_table_data, 2, 1 },
	{ "obj8_type33_state_table", 0x054826u, &obj8_type33_state_table_data, 2, 1 },
	{ "projectile_obj_4d_step_table", 0x054CE8u, &projectile_obj_4d_step_table_data, 2, 1 },
	{ "projectile_obj_4d_start_data", 0x054D58u, &projectile_obj_4d_start_data_data, 2, 0 },
	{ "ending_obj_45_step_table", 0x055002u, &ending_obj_45_step_table_data, 2, 1 },
	{ "ending_obj_45_obj_palette_and_anim_install_b_data", 0x05503Eu, &ending_obj_45_obj_palette_and_anim_install_b_data_data, 1, 1 },
	{ "stage_obj_55_step_table", 0x055626u, &stage_obj_55_step_table_data, 2, 1 },
	{ "obj8_type85_frame_table", 0x055660u, &obj8_type85_frame_table_data, 2, 1 },
	{ "obj8_type85_frame_variant_1a_table", 0x0556C6u, &obj8_type85_frame_variant_1a_table_data, 2, 1 },
	{ "obj8_type85_frame_variant_1a_sub_2_data", 0x05575Cu, &obj8_type85_frame_variant_1a_sub_2_data_data, 2, 1 },
	{ "obj8_type85_frame_variant_1c_table", 0x05581Eu, &obj8_type85_frame_variant_1c_table_data, 2, 1 },
	{ "obj8_type85_frame_variant_1c_sub_2_data", 0x0558B6u, &obj8_type85_frame_variant_1c_sub_2_data_data, 2, 1 },
	{ "obj8_type85_frame_variant_20_table", 0x0558F4u, &obj8_type85_frame_variant_20_table_data, 2, 1 },
	{ "obj8_type85_frame_variant_20_start_data", 0x05594Au, &obj8_type85_frame_variant_20_start_data_data, 2, 1 },
	{ "obj8_type85_frame_variant_e_table", 0x0559DAu, &obj8_type85_frame_variant_e_table_data, 2, 1 },
	{ "obj8_type85_frame_variant_e_sub_2_data", 0x055A4Eu, &obj8_type85_frame_variant_e_sub_2_data_data, 2, 1 },
	{ "ending_cammy_3f_step_table", 0x056C64u, &ending_cammy_3f_step_table_data, 2, 1 },
	{ "ending_cammy_3f_obj_palette_and_anim_install_a_data", 0x056C9Au, &ending_cammy_3f_obj_palette_and_anim_install_a_data_data, 1, 1 },
	{ "stage_prop_56_step_table", 0x057226u, &stage_prop_56_step_table_data, 2, 1 },
	{ "stage_prop_56_step_state_0_table", 0x05723Cu, &stage_prop_56_step_state_0_table_data, 2, 1 },
	{ "obj_type_57_step_table", 0x0579C6u, &obj_type_57_step_table_data, 2, 1 },
	{ "hud_part_58_step_table", 0x057BA4u, &hud_part_58_step_table_data, 2, 1 },
	{ "hud_part_58_init_data", 0x057BEEu, &hud_part_58_init_data_data, 2, 1 },
	{ "hud_part_58_init_pos_y", 0x057BF0u, &hud_part_58_init_pos_y_data, 2, 1 },
	{ "hud_part_58_init_digits_dest", 0x057C22u, &hud_part_58_init_digits_dest_data, 4, 1 },
	{ "hud_part_58_step_state_2_table", 0x057C9Cu, &hud_part_58_step_state_2_table_data, 2, 1 },
	{ "bcd_digit_put_data", 0x057D3Eu, &bcd_digit_put_data_data, 2, 1 },
	{ "debug_overlay_59_step_table", 0x057EDAu, &debug_overlay_59_step_table_data, 2, 1 },
	{ "debug_overlay_59_step_state_2_table", 0x057F48u, &debug_overlay_59_step_state_2_table_data, 2, 1 },
	{ "hawk_stage_5a_step_table", 0x057FFEu, &hawk_stage_5a_step_table_data, 2, 1 },
	{ "hawk_stage_5a_step_state_0_table", 0x058014u, &hawk_stage_5a_step_state_0_table_data, 2, 1 },
	{ "hawk_stage_5a_step_state_0_variant_4_data", 0x0580C0u, &hawk_stage_5a_step_state_0_variant_4_data_data, 2, 1 },
	{ "hawk_stage_5a_init_alloc_pos_y", 0x0580CCu, &hawk_stage_5a_init_alloc_pos_y_data, 2, 1 },
	{ "hawk_stage_5a_step_state_2_table", 0x0580E6u, &hawk_stage_5a_step_state_2_table_data, 2, 1 },
	{ "hawk_stage_5a_step_state_2_variant_4_data", 0x058136u, &hawk_stage_5a_step_state_2_variant_4_data_data, 2, 1 },
	{ "boxer_stage_47_step_table", 0x058D22u, &boxer_stage_47_step_table_data, 2, 1 },
	{ "boxer_stage_47_step_state_2_table", 0x058D4Au, &boxer_stage_47_step_state_2_table_data, 2, 1 },
	{ "boxer_stage_47_script_start_data", 0x058D96u, &boxer_stage_47_script_start_data_data, 2, 0 },
	{ "boxer_stage_47_random_frame_table", 0x058E4Eu, &boxer_stage_47_random_frame_table_data, 2, 1 },
	{ "boxer_stage_47_data", 0x058E84u, &boxer_stage_47_data_data, 1, 1 },
	{ "deejay_stage_27_step_table", 0x059EFAu, &deejay_stage_27_step_table_data, 2, 1 },
	{ "deejay_stage_27_step_state_0_table", 0x059F10u, &deejay_stage_27_step_state_0_table_data, 2, 1 },
	{ "deejay_stage_27_step_state_2_table", 0x059F4Eu, &deejay_stage_27_step_state_2_table_data, 2, 1 },
	{ "obj_type_34_step_table", 0x05A5D4u, &obj_type_34_step_table_data, 2, 1 },
	{ "obj_type_34_step_state_0_table", 0x05A5EAu, &obj_type_34_step_state_0_table_data, 2, 1 },
	{ "obj_type_34_step_state_2_table", 0x05A60Eu, &obj_type_34_step_state_2_table_data, 2, 1 },
	{ "obj_type_34_step_state_0_variant_0_data", 0x05A660u, &obj_type_34_step_state_0_variant_0_data_data, 2, 0 },
	{ "ending_obj_46_step_table", 0x05A8B0u, &ending_obj_46_step_table_data, 2, 1 },
	{ "ending_obj_46_step_state_0_table", 0x05A8C4u, &ending_obj_46_step_state_0_table_data, 2, 1 },
	{ "ending_obj_46_step_state_data", 0x05A91Cu, &ending_obj_46_step_state_data_data, 2, 1 },
	{ "ending_obj_46_step_state_2_variant_2_data", 0x05A91Eu, &ending_obj_46_step_state_2_variant_2_data_data, 2, 1 },
	{ "ending_obj_46_step_state_0_start_accel_y", 0x05A920u, &ending_obj_46_step_state_0_start_accel_y_data, 2, 1 },
	{ "ending_obj_46_step_state_2_variant_0_data", 0x05A924u, &ending_obj_46_step_state_2_variant_0_data_data, 2, 1 },
	{ "ending_obj_46_slide_accel_y", 0x05A928u, &ending_obj_46_slide_accel_y_data, 2, 1 },
	{ "ending_obj_46_set_up_data", 0x05A92Cu, &ending_obj_46_set_up_data_data, 2, 1 },
	{ "ending_obj_46_step_state_2_table", 0x05A93Eu, &ending_obj_46_step_state_2_table_data, 2, 1 },
	{ "ending_obj_43_step_table", 0x05AA16u, &ending_obj_43_step_table_data, 2, 1 },
	{ "ending_obj_43_step_state_0_table", 0x05AA2Au, &ending_obj_43_step_state_0_table_data, 2, 1 },
	{ "ending_obj_43_set_up_data", 0x05AAB4u, &ending_obj_43_set_up_data_data, 2, 1 },
	{ "ending_obj_43_step_state_data", 0x05AABCu, &ending_obj_43_step_state_data_data, 2, 1 },
	{ "ending_obj_43_data", 0x05AAC0u, &ending_obj_43_data_data, 2, 1 },
	{ "ending_obj_43_step_state_0_start_vel_y", 0x05AAC4u, &ending_obj_43_step_state_0_start_vel_y_data, 2, 1 },
	{ "ending_obj_43_step_state_0_start_accel_y", 0x05AACCu, &ending_obj_43_step_state_0_start_accel_y_data, 2, 1 },
	{ "ending_obj_43_step_state_2_variant_0_data", 0x05AAD4u, &ending_obj_43_step_state_2_variant_0_data_data, 2, 1 },
	{ "ending_obj_43_slide_out_accel_y", 0x05AADCu, &ending_obj_43_slide_out_accel_y_data, 2, 1 },
	{ "ending_obj_43_step_state_2_table", 0x05AAF2u, &ending_obj_43_step_state_2_table_data, 2, 1 },
	{ "obj_substate_dispatch_arm_32_table", 0x05AB98u, &obj_substate_dispatch_arm_32_table_data, 2, 1 },
	{ "palette_fade_37_step_table", 0x05BB16u, &palette_fade_37_step_table_data, 2, 1 },
	{ "palette_fade_37_step_state_0_table", 0x05BB2Au, &palette_fade_37_step_state_0_table_data, 2, 1 },
	{ "palette_fade_37_start_data", 0x05BB2Eu, &palette_fade_37_start_data_data, 1, 1 },
	{ "palette_fade_37_step_state_0_start_timer", 0x05BB32u, &palette_fade_37_step_state_0_start_timer_data, 2, 1 },
	{ "palette_fade_37_step_state_2_table", 0x05BB76u, &palette_fade_37_step_state_2_table_data, 2, 1 },
	{ "attract_intro_5c_step_table", 0x05BDBEu, &attract_intro_5c_step_table_data, 2, 1 },
	{ "attract_intro_5c_particle_spawn_data", 0x05BE88u, &attract_intro_5c_particle_spawn_data_data, 2, 1 },
	{ "attract_intro_5c_child_spawn_child_x", 0x05BE98u, &attract_intro_5c_child_spawn_child_x_data, 2, 1 },
	{ "attract_intro_5c_child_spawn_spawn_delay", 0x05BEA8u, &attract_intro_5c_child_spawn_spawn_delay_data, 2, 1 },
	{ "attract_intro_5b_step_table", 0x05BEF4u, &attract_intro_5b_step_table_data, 2, 1 },
	{ "attract_intro_66_step_table", 0x05C08Eu, &attract_intro_66_step_table_data, 2, 1 },
	{ "attract_intro_66_step_state_0_table", 0x05C0A2u, &attract_intro_66_step_state_0_table_data, 2, 1 },
	{ "stage_prop_67_step_table", 0x05C3D0u, &stage_prop_67_step_table_data, 2, 1 },
	{ "stage_prop_67_step_state_0_table", 0x05C3E4u, &stage_prop_67_step_state_0_table_data, 2, 1 },
	{ "stage_prop_67_set_delay_data", 0x05C3FAu, &stage_prop_67_set_delay_data_data, 2, 1 },
	{ "ending_director_5d_step_table", 0x05C530u, &ending_director_5d_step_table_data, 2, 1 },
	{ "ending_director_5d_step_state_2_table", 0x05C550u, &ending_director_5d_step_state_2_table_data, 2, 1 },
	{ "ending_director_5d_step_state_2_sub_4_table", 0x05C67Au, &ending_director_5d_step_state_2_sub_4_table_data, 2, 1 },
	{ "ending_director_5d_step_state_2_sub_10_table", 0x05C742u, &ending_director_5d_step_state_2_sub_10_table_data, 2, 1 },
	{ "ending_director_5d_step_state_2_sub_16_table", 0x05C7C2u, &ending_director_5d_step_state_2_sub_16_table_data, 2, 1 },
	{ "attract_intro_5e_step_table", 0x05C862u, &attract_intro_5e_step_table_data, 2, 1 },
	{ "attract_intro_5e_step_state_2_table", 0x05C898u, &attract_intro_5e_step_state_2_table_data, 2, 1 },
	{ "attract_intro_6c_step_table", 0x05CCDAu, &attract_intro_6c_step_table_data, 2, 1 },
	{ "attract_intro_6c_init_data", 0x05CD16u, &attract_intro_6c_init_data_data, 2, 1 },
	{ "attract_intro_6c_step_state_2_table", 0x05CD3Au, &attract_intro_6c_step_state_2_table_data, 2, 1 },
	{ "start_screen_obj_5f_step_table", 0x05D034u, &start_screen_obj_5f_step_table_data, 2, 1 },
	{ "start_screen_obj_5f_init_data", 0x05D076u, &start_screen_obj_5f_init_data_data, 2, 1 },
	{ "start_screen_obj_5f_init_timer", 0x05D07Au, &start_screen_obj_5f_init_timer_data, 2, 1 },
	{ "start_screen_obj_5f_step_state_2_table", 0x05D08Au, &start_screen_obj_5f_step_state_2_table_data, 2, 1 },
	{ "start_screen_obj_5f_idle_layer3_cam_x", 0x05D0BEu, &start_screen_obj_5f_idle_layer3_cam_x_data, 2, 1 },
	{ "start_screen_obj_5f_idle_layer3_cam_y", 0x05D0CCu, &start_screen_obj_5f_idle_layer3_cam_y_data, 2, 1 },
	{ "start_screen_obj_5f_step_state_2_sub_2_data", 0x05D14Au, &start_screen_obj_5f_step_state_2_sub_2_data_data, 2, 1 },
	{ "start_screen_obj_5f_palette_run_data", 0x05D15Au, &start_screen_obj_5f_palette_run_data_data, 2, 1 },
	{ "hawk_stage_60_step_table", 0x05D18Eu, &hawk_stage_60_step_table_data, 2, 1 },
	{ "hawk_stage_60_init_data", 0x05D1CAu, &hawk_stage_60_init_data_data, 2, 1 },
	{ "hawk_stage_60_step_state_2_table", 0x05D1EAu, &hawk_stage_60_step_state_2_table_data, 2, 1 },
	{ "hawk_stage_60_step_state_2_sub_0_table", 0x05D1FAu, &hawk_stage_60_step_state_2_sub_0_table_data, 2, 1 },
	{ "hawk_stage_60_step_state_2_sub_0_04_0_data", 0x05D2A4u, &hawk_stage_60_step_state_2_sub_0_04_0_data_data, 2, 1 },
	{ "hawk_stage_60_step_anim_install_timer", 0x05D2B4u, &hawk_stage_60_step_anim_install_timer_data, 2, 1 },
	{ "hawk_stage_60_step_state_2_sub_2_table", 0x05D2D0u, &hawk_stage_60_step_state_2_sub_2_table_data, 2, 1 },
	{ "obj_unk04_dispatch_a_table", 0x05D2E2u, &obj_unk04_dispatch_a_table_data, 2, 1 },
	{ "hawk_stage_60_step_state_2_sub_2_04_2_table", 0x05D32Au, &hawk_stage_60_step_state_2_sub_2_04_2_table_data, 2, 1 },
	{ "hawk_stage_60_step_state_2_sub_2_04_4_table", 0x05D39Eu, &hawk_stage_60_step_state_2_sub_2_04_4_table_data, 2, 1 },
	{ "attract_intro_61_step_table", 0x05D7B2u, &attract_intro_61_step_table_data, 2, 1 },
	{ "attract_intro_61_step_state_0_table", 0x05D7C6u, &attract_intro_61_step_state_0_table_data, 2, 1 },
	{ "attract_intro_61_step_state_2_table", 0x05D80Cu, &attract_intro_61_step_state_2_table_data, 2, 1 },
	{ "ending_prop_63_step_table", 0x05DDA2u, &ending_prop_63_step_table_data, 2, 1 },
	{ "obj_type_64_step_table", 0x05E49Cu, &obj_type_64_step_table_data, 2, 1 },
	{ "obj_type_64_step_state_0_table", 0x05E4B0u, &obj_type_64_step_state_0_table_data, 2, 1 },
	{ "obj_type_64_step_state_0_start_data", 0x05E4F4u, &obj_type_64_step_state_0_start_data_data, 1, 1 },
	{ "obj_type_64_step_state_0_start_plane_sel", 0x05E50Au, &obj_type_64_step_state_0_start_plane_sel_data, 1, 1 },
	{ "obj_type_64_step_state_0_start_timer", 0x05E520u, &obj_type_64_step_state_0_start_timer_data, 2, 1 },
	{ "obj_type_64_step_state_2_table", 0x05E560u, &obj_type_64_step_state_2_table_data, 2, 1 },
	{ "obj_type_64_step_state_2_variant_0_table", 0x05E598u, &obj_type_64_step_state_2_variant_0_table_data, 2, 1 },
	{ "obj_type_64_step_state_2_variant_0_start_data", 0x05E5B6u, &obj_type_64_step_state_2_variant_0_start_data_data, 2, 1 },
	{ "obj_type_64_step_state_2_variant_8_table", 0x05E5F8u, &obj_type_64_step_state_2_variant_8_table_data, 2, 1 },
	{ "obj_type_64_run_b_animate_timer_halfword_2", 0x05E632u, &obj_type_64_run_b_animate_timer_halfword_2_data, 2, 1 },
	{ "obj_type_68_step_table", 0x05F4ACu, &obj_type_68_step_table_data, 2, 1 },
	{ "helper_obj_69_step_table", 0x05F81Cu, &helper_obj_69_step_table_data, 2, 1 },
	{ "stage_prop_6b_step_table", 0x05FEA2u, &stage_prop_6b_step_table_data, 2, 1 },
	{ "player_trail_50_step_table", 0x060EA4u, &player_trail_50_step_table_data, 2, 1 },
	{ "player_trail_50_start_data", 0x060F7Au, &player_trail_50_start_data_data, 2, 1 },
	{ "linked_obj_70_step_table", 0x061444u, &linked_obj_70_step_table_data, 2, 1 },
	{ "linked_obj_71_step_table", 0x061492u, &linked_obj_71_step_table_data, 2, 1 },
	{ "credit_display_72_step_table", 0x0623F0u, &credit_display_72_step_table_data, 2, 1 },
	{ "obj_type_73_step_table", 0x062420u, &obj_type_73_step_table_data, 2, 1 },
	{ "obj_type_73_run_anim_table", 0x062450u, &obj_type_73_run_anim_table_data, 4, 1 },
	{ "credit_display_74_step_table", 0x062476u, &credit_display_74_step_table_data, 2, 1 },
	{ "credit_display_74_variant_0_step_table", 0x06248Cu, &credit_display_74_variant_0_step_table_data, 2, 1 },
	{ "credit_display_74_step_variant_0_init_anim_record", 0x0624BAu, &credit_display_74_step_variant_0_init_anim_record_data, 4, 1 },
	{ "credit_display_74_step_variant_2_table", 0x0624EEu, &credit_display_74_step_variant_2_table_data, 2, 1 },
	{ "credit_display_74_step_variant_4_table", 0x062552u, &credit_display_74_step_variant_4_table_data, 2, 1 },
	{ "credit_display_74_step_variant_6_table", 0x062582u, &credit_display_74_step_variant_6_table_data, 2, 1 },
	{ "credit_display_74_step_variant_8_table", 0x06266Cu, &credit_display_74_step_variant_8_table_data, 2, 1 },
	{ "credit_display_74_variant_8_init_anim_table", 0x0626A4u, &credit_display_74_variant_8_init_anim_table_data, 4, 1 },
	{ "linked_obj_7b_step_table", 0x063832u, &linked_obj_7b_step_table_data, 2, 1 },
	{ "linked_obj_7b_step_state_0_table", 0x063846u, &linked_obj_7b_step_state_0_table_data, 2, 1 },
	{ "linked_obj_76_step_table", 0x063B90u, &linked_obj_76_step_table_data, 2, 1 },
	{ "linked_obj_77_step_table", 0x063C86u, &linked_obj_77_step_table_data, 2, 1 },
	{ "linked_obj_78_step_table", 0x063CB6u, &linked_obj_78_step_table_data, 2, 1 },
	{ "linked_slots_79_step_table", 0x063CF4u, &linked_slots_79_step_table_data, 2, 1 },
	{ "linked_slots_79_step_state_2_table", 0x063D18u, &linked_slots_79_step_state_2_table_data, 2, 1 },
	{ "linked_slots_79_step_state_2_sub_4_table", 0x063D92u, &linked_slots_79_step_state_2_sub_4_table_data, 2, 1 },
	{ "linked_slots_79_show_anim_table", 0x063DE6u, &linked_slots_79_show_anim_table_data, 4, 1 },
	{ "linked_obj_81_step_table", 0x063F82u, &linked_obj_81_step_table_data, 2, 1 },
	{ "linked_obj_82_step_table", 0x06401Cu, &linked_obj_82_step_table_data, 2, 1 },
	{ "linked_obj_82_init_anim_record", 0x064066u, &linked_obj_82_init_anim_record_data, 4, 1 },
	{ "linked_obj_83_step_table", 0x06408Au, &linked_obj_83_step_table_data, 2, 1 },
	{ "linked_obj_84_step_table", 0x0640E0u, &linked_obj_84_step_table_data, 2, 1 },
	{ "linked_obj_84_init_anim_record", 0x064138u, &linked_obj_84_init_anim_record_data, 4, 1 },
	{ "linked_obj_85_step_table", 0x064164u, &linked_obj_85_step_table_data, 2, 1 },
	{ "linked_obj_86_step_table", 0x0641AAu, &linked_obj_86_step_table_data, 2, 1 },
	{ "linked_obj_86_init_anim_table", 0x064206u, &linked_obj_86_init_anim_table_data, 4, 1 },
	{ "linked_obj_75_step_table", 0x065FAAu, &linked_obj_75_step_table_data, 2, 1 },
	{ "linked_obj_7a_step_table", 0x065FE4u, &linked_obj_7a_step_table_data, 2, 1 },
	{ "linked_obj_7a_step_variant_0_table", 0x065FFEu, &linked_obj_7a_step_variant_0_table_data, 2, 1 },
	{ "linked_obj_7a_step_variant_2_table", 0x06602Eu, &linked_obj_7a_step_variant_2_table_data, 2, 1 },
	{ "linked_obj_7a_step_variant_4_table", 0x06605Eu, &linked_obj_7a_step_variant_4_table_data, 2, 1 },
	{ "linked_obj_7a_step_variant_6_table", 0x06608Eu, &linked_obj_7a_step_variant_6_table_data, 2, 1 },
	{ "linked_obj_7a_step_variant_8_table", 0x0660CAu, &linked_obj_7a_step_variant_8_table_data, 2, 1 },
	{ "linked_obj_7a_step_variant_a_table", 0x066112u, &linked_obj_7a_step_variant_a_table_data, 2, 1 },
	{ "linked_obj_7a_step_variant_a_init_anim_record", 0x066138u, &linked_obj_7a_step_variant_a_init_anim_record_data, 4, 1 },
	{ "linked_obj_7a_step_variant_c_table", 0x06624Cu, &linked_obj_7a_step_variant_c_table_data, 2, 1 },
	{ "ending_backdrop_7c_step_table", 0x066ACCu, &ending_backdrop_7c_step_table_data, 2, 1 },
	{ "ending_backdrop_7c_step_state_2_table", 0x066AF6u, &ending_backdrop_7c_step_state_2_table_data, 2, 1 },
	{ "ending_backdrop_7c_follow_scroll_anim_table", 0x066B62u, &ending_backdrop_7c_follow_scroll_anim_table_data, 4, 1 },
	{ "ending_backdrop_7c_step_state_2_sub_4_table", 0x066BB2u, &ending_backdrop_7c_step_state_2_sub_4_table_data, 2, 1 },
	{ "ending_backdrop_7c_anim_table", 0x066C24u, &ending_backdrop_7c_anim_table_data, 4, 1 },
	{ "ending_backdrop_7c_draw_anim_anim_record", 0x066C7Eu, &ending_backdrop_7c_draw_anim_anim_record_data, 4, 1 },
	{ "ending_obj_80_step_table", 0x066CACu, &ending_obj_80_step_table_data, 2, 1 },
	{ "ending_obj_80_init_anim_record", 0x066CCAu, &ending_obj_80_init_anim_record_data, 4, 1 },
	{ "linked_obj_7d_step_table", 0x067072u, &linked_obj_7d_step_table_data, 2, 1 },
	{ "linked_obj_7d_step_variant_0_table", 0x067086u, &linked_obj_7d_step_variant_0_table_data, 2, 1 },
	{ "linked_obj_7d_step_variant_2_table", 0x06712Eu, &linked_obj_7d_step_variant_2_table_data, 2, 1 },
	{ "linked_obj_7d_step_variant_4_table", 0x06715Eu, &linked_obj_7d_step_variant_4_table_data, 2, 1 },
	{ "linked_obj_7d_step_variant_6_table", 0x06718Eu, &linked_obj_7d_step_variant_6_table_data, 2, 1 },
	{ "obj_type_data", 0x0672C6u, &obj_type_data_data, 2, 0 },
	{ "linked_obj_87_step_table", 0x067BE2u, &linked_obj_87_step_table_data, 2, 1 },
	{ "linked_camera_7e_step_table", 0x0680F8u, &linked_camera_7e_step_table_data, 2, 1 },
	{ "linked_camera_7e_step_state_2_table", 0x068142u, &linked_camera_7e_step_state_2_table_data, 2, 1 },
	{ "linked_obj_7f_step_table", 0x06825Au, &linked_obj_7f_step_table_data, 2, 1 },
	{ "linked_name_entry_letter_put_data", 0x068366u, &linked_name_entry_letter_put_data_data, 1, 0 },
	{ "linked_camera_7e_scroll_data", 0x068624u, &linked_camera_7e_scroll_data_data, 2, 0 },
	{ "linked_camera_7e_step_state_2_start_target_y", 0x068626u, &linked_camera_7e_step_state_2_start_target_y_data, 2, 0 },
	{ "linked_camera_7e_step_state_2_start_vel_x", 0x068664u, &linked_camera_7e_step_state_2_start_vel_x_data, 2, 0 },
	{ "linked_camera_7e_step_state_2_start_vel_y", 0x068666u, &linked_camera_7e_step_state_2_start_vel_y_data, 2, 0 },
	{ "glide_dispatch_table", 0x068F32u, &glide_dispatch_table_data, 2, 1 },
	{ "glide_bonus_combine_data", 0x0690FAu, &glide_bonus_combine_data_data, 4, 0 },
	{ "ending_intro_89_step_table", 0x0698DCu, &ending_intro_89_step_table_data, 2, 1 },
	{ "ending_intro_89_step_variant_0_table", 0x0698EEu, &ending_intro_89_step_variant_0_table_data, 2, 1 },
	{ "ending_intro_89_step_variant_2_table", 0x06999Eu, &ending_intro_89_step_variant_2_table_data, 2, 1 },
	{ "ending_intro_89_step_variant_2_state_2_table", 0x0699DCu, &ending_intro_89_step_variant_2_state_2_table_data, 2, 1 },
	{ "ending_intro_89_step_variant_4_table", 0x069A3Au, &ending_intro_89_step_variant_4_table_data, 2, 1 },
	{ "ending_intro_89_step_variant_4_state_2_table", 0x069A78u, &ending_intro_89_step_variant_4_state_2_table_data, 2, 1 },
	{ "linked_obj_8b_step_table", 0x06A5E4u, &linked_obj_8b_step_table_data, 2, 1 },
	{ "linked_obj_8b_step_variant_0_table", 0x06A5F6u, &linked_obj_8b_step_variant_0_table_data, 2, 1 },
	{ "linked_obj_8b_step_variant_2_table", 0x06A64Eu, &linked_obj_8b_step_variant_2_table_data, 2, 1 },
	{ "linked_obj_8b_step_variant_4_table", 0x06A6D2u, &linked_obj_8b_step_variant_4_table_data, 2, 1 },
	{ "linked_result_8c_step_table", 0x06AC40u, &linked_result_8c_step_table_data, 2, 1 },
	{ "linked_result_8c_step_state_table", 0x06ACB4u, &linked_result_8c_step_state_table_data, 2, 1 },
	{ "ending_picture_8e_step_table", 0x06AD92u, &ending_picture_8e_step_table_data, 2, 1 },
	{ "ending_picture_8e_still_init_data", 0x06ADD8u, &ending_picture_8e_still_init_data_data, 1, 1 },
	{ "ending_picture_8e_still_init_data_2", 0x06ADE8u, &ending_picture_8e_still_init_data_2_data, 2, 1 },
	{ "ending_picture_8e_still_init_data_3", 0x06AE08u, &ending_picture_8e_still_init_data_3_data, 2, 1 },
	{ "ending_picture_8e_still_init_data_4", 0x06AE0Au, &ending_picture_8e_still_init_data_4_data, 2, 1 },
	{ "ending_picture_8e_still_init_data_5", 0x06AE0Cu, &ending_picture_8e_still_init_data_5_data, 2, 1 },
	{ "ending_picture_8e_step_state_2_b_data", 0x06AE88u, &ending_picture_8e_step_state_2_b_data_data, 2, 1 },
	{ "ending_picture_8e_draw_pos_y", 0x06AE8Au, &ending_picture_8e_draw_pos_y_data, 2, 1 },
	{ "ending_picture_8e_step_state_table", 0x06AEECu, &ending_picture_8e_step_state_table_data, 2, 1 },
	{ "ending_picture_8e_step_state_2_table", 0x06AF1Au, &ending_picture_8e_step_state_2_table_data, 2, 1 },
	{ "cpu_entrance_6d_step_table", 0x06B3DCu, &cpu_entrance_6d_step_table_data, 2, 1 },
	{ "cpu_entrance_6d_step_state_2_table", 0x06B472u, &cpu_entrance_6d_step_state_2_table_data, 2, 1 },
	{ "trail_state_dispatch_table", 0x06B5B6u, &trail_state_dispatch_table_data, 2, 1 },
	{ "trail_place_data", 0x06B6C4u, &trail_place_data_data, 2, 1 },
	{ "trail_record_dispatch_table", 0x06B6D6u, &trail_record_dispatch_table_data, 2, 1 },
	{ "ending_hawk_44_step_table", 0x06B764u, &ending_hawk_44_step_table_data, 2, 1 },
	{ "ending_hawk_44_obj_palette_and_anim_install_a_data", 0x06B79Au, &ending_hawk_44_obj_palette_and_anim_install_a_data_data, 1, 1 },
	{ "ending_sagat_6e_step_table", 0x06BAA6u, &ending_sagat_6e_step_table_data, 2, 1 },
	{ "ending_sagat_6e_obj_palette_and_anim_install_a_data", 0x06BADCu, &ending_sagat_6e_obj_palette_and_anim_install_a_data_data, 1, 1 },
	{ "ending_obj_6f_step_table", 0x06BECEu, &ending_obj_6f_step_table_data, 2, 1 },
	{ "ending_obj_6f_obj_palette_and_anim_install_a_data", 0x06BF04u, &ending_obj_6f_obj_palette_and_anim_install_a_data_data, 1, 1 },
	{ "start_screen_obj_52_step_table", 0x06C2A2u, &start_screen_obj_52_step_table_data, 2, 1 },
	{ "start_screen_obj_52_step_state_0_table", 0x06C2B6u, &start_screen_obj_52_step_state_0_table_data, 2, 1 },
	{ "start_screen_obj_52_step_state_2_table", 0x06C344u, &start_screen_obj_52_step_state_2_table_data, 2, 1 },
	{ "start_screen_obj_53_step_table", 0x06C450u, &start_screen_obj_53_step_table_data, 2, 1 },
	{ "start_screen_obj_53_step_state_0_table", 0x06C464u, &start_screen_obj_53_step_state_0_table_data, 2, 1 },
	{ "dizzy_obj_6a_step_table", 0x06C77Eu, &dizzy_obj_6a_step_table_data, 2, 1 },
	{ "dizzy_obj_6a_init_data", 0x06C7A4u, &dizzy_obj_6a_init_data_data, 4, 1 },
	{ "park_on_owner_data", 0x06C8D4u, &park_on_owner_data_data, 2, 1 },
	{ "park_on_owner_data_2", 0x06C8D6u, &park_on_owner_data_2_data, 2, 1 },
	{ "start_screen_obj_54_step_table", 0x06CB42u, &start_screen_obj_54_step_table_data, 2, 1 },
	{ "stage_prop_92_step_table", 0x06CC7Au, &stage_prop_92_step_table_data, 2, 1 },
	{ "stage_prop_92_draw_table", 0x06CCB2u, &stage_prop_92_draw_table_data, 2, 1 },
	{ "start_screen_obj_93_step_table", 0x06CDF8u, &start_screen_obj_93_step_table_data, 2, 1 },
	{ "start_screen_obj_93_init_table", 0x06CE1Au, &start_screen_obj_93_init_table_data, 2, 1 },
	{ "ending_obj_94_step_table", 0x06CE9Cu, &ending_obj_94_step_table_data, 2, 1 },
	{ "ending_obj_94_step_state_2_table", 0x06CEEAu, &ending_obj_94_step_state_2_table_data, 2, 1 },
	{ "ending_obj_95_step_table", 0x06D260u, &ending_obj_95_step_table_data, 2, 1 },
	{ "ending_obj_95_step_state_2_table", 0x06D2B6u, &ending_obj_95_step_state_2_table_data, 2, 1 },
	{ "ending_obj_96_step_table", 0x06D678u, &ending_obj_96_step_table_data, 2, 1 },
	{ "ending_obj_96_init_data", 0x06D6ECu, &ending_obj_96_init_data_data, 2, 1 },
	{ "ending_obj_96_init_data_2", 0x06D704u, &ending_obj_96_init_data_2_data, 2, 1 },
	{ "ending_obj_96_step_state_2_table", 0x06D728u, &ending_obj_96_step_state_2_table_data, 2, 1 },
	{ "region0_screen_98_step_table", 0x06D7F8u, &region0_screen_98_step_table_data, 2, 1 },
	{ "region0_screen_98_step_state_2_table", 0x06D880u, &region0_screen_98_step_state_2_table_data, 2, 1 },
	{ "player_effect_99_step_table", 0x06D9D4u, &player_effect_99_step_table_data, 2, 1 },
	{ "player_effect_99_step_state_2_table", 0x06DAD2u, &player_effect_99_step_state_2_table_data, 2, 1 },
	{ "player_effect_99_step_state_2_variant_0_table", 0x06DAE2u, &player_effect_99_step_state_2_variant_0_table_data, 2, 1 },
	{ "player_effect_99_step_state_2_variant_0_sub_4_table", 0x06DBC6u, &player_effect_99_step_state_2_variant_0_sub_4_table_data, 2, 1 },
	{ "player_effect_99_step_state_2_variant_2_table", 0x06DD2Au, &player_effect_99_step_state_2_variant_2_table_data, 2, 1 },
	{ "cpu_entrance_9a_step_data", 0x06DE6Au, &cpu_entrance_9a_step_data_data, 2, 1 },
	{ "cpu_entrance_9a_takeover_table", 0x06DE82u, &cpu_entrance_9a_takeover_table_data, 2, 1 },
	{ "cpu_entrance_9a_step_state_2_b_table", 0x06DF60u, &cpu_entrance_9a_step_state_2_b_table_data, 2, 1 },
	{ "cpu_entrance_9a_set_delay_data", 0x06DF7Au, &cpu_entrance_9a_set_delay_data_data, 1, 1 },
	{ "cpu_entrance_9a_random_jitter_data", 0x06E070u, &cpu_entrance_9a_random_jitter_data_data, 2, 1 },
	{ "cpu_entrance_9a_random_jitter_data_2", 0x06E090u, &cpu_entrance_9a_random_jitter_data_2_data, 2, 1 },
	{ "cpu_entrance_9a_step_table", 0x06E0BCu, &cpu_entrance_9a_step_table_data, 2, 1 },
	{ "obj_type_9b_step_table", 0x06E106u, &obj_type_9b_step_table_data, 2, 1 },
	{ "obj_type_9b_init_data", 0x06E148u, &obj_type_9b_init_data_data, 1, 1 },
	{ "obj_type_9b_init_list_index", 0x06E149u, &obj_type_9b_init_list_index_data, 1, 1 },
	{ "speed_select_9c_step_table", 0x06E56Cu, &speed_select_9c_step_table_data, 2, 1 },
	{ "speed_select_9c_step_variant_0_table", 0x06E57Eu, &speed_select_9c_step_variant_0_table_data, 2, 1 },
	{ "side_dispatch_pick_table", 0x06E5E8u, &side_dispatch_pick_table_data, 2, 1 },
	{ "speed_select_9c_side_mode_anim_pos_x", 0x06E64Au, &speed_select_9c_side_mode_anim_pos_x_data, 2, 1 },
	{ "speed_select_9c_side_mode_anim_pos_x_alt", 0x06E650u, &speed_select_9c_side_mode_anim_pos_x_alt_data, 2, 1 },
	{ "speed_select_9c_step_variant_4_table", 0x06E662u, &speed_select_9c_step_variant_4_table_data, 2, 1 },
	{ "obj4_type_table", 0x06EA7Au, &obj4_type_table_data, 4, 1 },
	{ "hadouken_00_dispatch_table", 0x06EABAu, &hadouken_00_dispatch_table_data, 2, 1 },
	{ "hadouken_00_launch_data", 0x06EB50u, &hadouken_00_launch_data_data, 4, 0 },
	{ "yoga_fire_01_step_table", 0x06EE2Eu, &yoga_fire_01_step_table_data, 2, 1 },
	{ "yoga_fire_01_launch_data", 0x06EEA8u, &yoga_fire_01_launch_data_data, 4, 1 },
	{ "yoga_flame_02_step_table", 0x06F4FCu, &yoga_flame_02_step_table_data, 2, 1 },
	{ "yoga_flame_02_fly_data", 0x06F562u, &yoga_flame_02_fly_data_data, 2, 1 },
	{ "yoga_flame_02_fly_data_2", 0x06F564u, &yoga_flame_02_fly_data_2_data, 2, 1 },
	{ "sonic_boom_03_step_table", 0x070F2Cu, &sonic_boom_03_step_table_data, 2, 1 },
	{ "sonic_boom_03_launch_data", 0x070FC2u, &sonic_boom_03_launch_data_data, 4, 0 },
	{ "tiger_shot_04_step_table", 0x071396u, &tiger_shot_04_step_table_data, 2, 1 },
	{ "tiger_shot_04_launch_data", 0x071440u, &tiger_shot_04_launch_data_data, 4, 0 },
	{ "ryu_hadouken_05_dispatch_table", 0x071FA4u, &ryu_hadouken_05_dispatch_table_data, 2, 1 },
	{ "ryu_hadouken_05_launch_data", 0x07206Au, &ryu_hadouken_05_launch_data_data, 1, 1 },
	{ "ryu_hadouken_05_launch_data_2", 0x07206Eu, &ryu_hadouken_05_launch_data_2_data, 4, 0 },
	{ "ryu_hadouken_05_fly_table", 0x0720AEu, &ryu_hadouken_05_fly_table_data, 2, 1 },
	{ "ryu_hadouken_05_fly_shrink_once_table", 0x07217Cu, &ryu_hadouken_05_fly_shrink_once_table_data, 2, 1 },
	{ "ryu_hadouken_05_fly_shrink_twice_table", 0x0721BAu, &ryu_hadouken_05_fly_shrink_twice_table_data, 2, 1 },
	{ "kikoken_06_step_table", 0x07311Au, &kikoken_06_step_table_data, 2, 1 },
	{ "kikoken_06_launch_data_2", 0x0731C6u, &kikoken_06_launch_data_2_data, 4, 0 },
	{ "kikoken_06_launch_data", 0x0731D2u, &kikoken_06_launch_data_data, 2, 1 },
	{ "air_slasher_07_step_table", 0x073B70u, &air_slasher_07_step_table_data, 2, 1 },
	{ "air_slasher_07_launch_data", 0x073C0Cu, &air_slasher_07_launch_data_data, 4, 0 },
	{ "shinku_hadouken_08_dispatch_table", 0x0741F8u, &shinku_hadouken_08_dispatch_table_data, 2, 1 },
	{ "shinku_hadouken_08_unk4c_steps_table", 0x07431Eu, &shinku_hadouken_08_unk4c_steps_table_data, 2, 1 },
	{ "dhalsim_projectile_09_dispatch_table", 0x0747DCu, &dhalsim_projectile_09_dispatch_table_data, 2, 1 },
	{ "dhalsim_projectile_09_follow_data", 0x07485Cu, &dhalsim_projectile_09_follow_data_data, 2, 1 },
	{ "dhalsim_projectile_09_follow_data_2", 0x07485Eu, &dhalsim_projectile_09_follow_data_2_data, 2, 1 },
	{ "gou_hadouken_0a_step_table", 0x075116u, &gou_hadouken_0a_step_table_data, 2, 1 },
	{ "gou_hadouken_0a_launch_data", 0x0751E0u, &gou_hadouken_0a_launch_data_data, 4, 0 },
	{ "gou_hadouken_0b_dispatch_table", 0x07569Au, &gou_hadouken_0b_dispatch_table_data, 2, 1 },
	{ "big_fireball_launch_data", 0x075768u, &big_fireball_launch_data_data, 1, 1 },
	{ "big_fireball_launch_data_2", 0x07576Cu, &big_fireball_launch_data_2_data, 4, 0 },
	{ "big_fireball_fly_table", 0x0757BCu, &big_fireball_fly_table_data, 2, 1 },
	{ "obj_unk4c_dispatch_table", 0x075838u, &obj_unk4c_dispatch_table_data, 2, 1 },
	{ "gou_hadouken_0b_fly_shrink_once_table", 0x07585Au, &gou_hadouken_0b_fly_shrink_once_table_data, 2, 1 },
	{ "gou_hadouken_0b_fly_shrink_twice_table", 0x075898u, &gou_hadouken_0b_fly_shrink_twice_table_data, 2, 1 },
	{ "akuma_projectile_0c_dispatch_table", 0x0767F8u, &akuma_projectile_0c_dispatch_table_data, 2, 1 },
	{ "akuma_projectile_0c_launch_data", 0x0768C6u, &akuma_projectile_0c_launch_data_data, 1, 1 },
	{ "akuma_projectile_0c_launch_data_2", 0x0768CAu, &akuma_projectile_0c_launch_data_2_data, 4, 0 },
	{ "akuma_projectile_0c_fly_table", 0x07691Au, &akuma_projectile_0c_fly_table_data, 2, 1 },
	{ "akuma_projectile_0c_unk4c_steps_table", 0x076996u, &akuma_projectile_0c_unk4c_steps_table_data, 2, 1 },
	{ "akuma_projectile_0c_fly_shrink_once_table", 0x0769B8u, &akuma_projectile_0c_fly_shrink_once_table_data, 2, 1 },
	{ "akuma_projectile_0c_fly_shrink_twice_table", 0x0769F6u, &akuma_projectile_0c_fly_shrink_twice_table_data, 2, 1 },
	{ "obj6_type_table", 0x077978u, &obj6_type_table_data, 4, 1 },
	{ "blanka_stage_obj6_0_table", 0x0779ACu, &blanka_stage_obj6_0_table_data, 2, 1 },
	{ "ken_stage_obj6_1_table", 0x0779D0u, &ken_stage_obj6_1_table_data, 2, 1 },
	{ "ken_stage_obj6_1_init_data", 0x077A02u, &ken_stage_obj6_1_init_data_data, 1, 1 },
	{ "ken_stage_obj6_1_state_2_table", 0x077A22u, &ken_stage_obj6_1_state_2_table_data, 2, 1 },
	{ "dictator_stage_obj6_3_table", 0x077BC8u, &dictator_stage_obj6_3_table_data, 2, 1 },
	{ "guile_stage_obj6_7_table", 0x077C62u, &guile_stage_obj6_7_table_data, 2, 1 },
	{ "guile_stage_obj6_7_state_2_table", 0x077C9Eu, &guile_stage_obj6_7_state_2_table_data, 2, 1 },
	{ "guile_stage_obj6_7_state_2_sub_2_data", 0x077D14u, &guile_stage_obj6_7_state_2_sub_2_data_data, 1, 1 },
	{ "player_charge_gate_body_data", 0x078256u, &player_charge_gate_body_data_data, 1, 1 },
	{ "player_dispatch_human_table", 0x07827Cu, &player_dispatch_human_table_data, 2, 1 },
	{ "player_step_arm_table", 0x0782E8u, &player_step_arm_table_data, 2, 1 },
	{ "player_arm_stand_table", 0x07830Au, &player_arm_stand_table_data, 2, 1 },
	{ "char_dispatch_e_reversal_entry", 0x078710u, &char_dispatch_e_reversal_entry_data, 4, 1 },
	{ "neutral_handlers", 0x078858u, &neutral_handlers_data, 2, 1 },
	{ "player_arm_crouch_table", 0x078872u, &player_arm_crouch_table_data, 2, 1 },
	{ "player_arm_jump_table", 0x078968u, &player_arm_jump_table_data, 2, 1 },
	{ "player_arm_land_table", 0x078B7Au, &player_arm_land_table_data, 2, 1 },
	{ "player_arm_block_table", 0x078C62u, &player_arm_block_table_data, 2, 1 },
	{ "char_dispatch_c_action", 0x078E18u, &char_dispatch_c_action_data, 4, 1 },
	{ "char_dispatch_f_reversal_state", 0x078ECAu, &char_dispatch_f_reversal_state_data, 4, 1 },
	{ "player_arm_hit_table", 0x078F5Au, &player_arm_hit_table_data, 2, 1 },
	{ "hit_reaction_body_default_substate", 0x078FB2u, &hit_reaction_body_default_substate_data, 2, 1 },
	{ "hit_reaction_default_start_spawn_param", 0x0790D4u, &hit_reaction_default_start_spawn_param_data, 2, 1 },
	{ "hit_body_0e_substate", 0x0792F6u, &hit_body_0e_substate_data, 2, 1 },
	{ "player_sound_by_character_data", 0x07944Au, &player_sound_by_character_data_data, 4, 1 },
	{ "hit_shared_recovery_roll_data", 0x0794B4u, &hit_shared_recovery_roll_data_data, 1, 0 },
	{ "hit_body_10_substate", 0x079584u, &hit_body_10_substate_data, 2, 1 },
	{ "hit_body_12_substate", 0x0796B4u, &hit_body_12_substate_data, 2, 1 },
	{ "hit_body_1a_substate", 0x079776u, &hit_body_1a_substate_data, 2, 1 },
	{ "hit_body_1c_substate", 0x079874u, &hit_body_1c_substate_data, 2, 1 },
	{ "hit_body_3e_substate", 0x079904u, &hit_body_3e_substate_data, 2, 1 },
	{ "hit_body_1e_substate", 0x0799ACu, &hit_body_1e_substate_data, 2, 1 },
	{ "hit_body_3a_substate", 0x079A3Cu, &hit_body_3a_substate_data, 2, 1 },
	{ "player_arm_winlose_table", 0x079AF0u, &player_arm_winlose_table_data, 2, 1 },
	{ "winlose_fall_dispatch_a_table", 0x079B04u, &winlose_fall_dispatch_a_table_data, 2, 1 },
	{ "char_dispatch_g_substate5", 0x079B66u, &char_dispatch_g_substate5_data, 4, 1 },
	{ "winlose_fall_dispatch_b_table", 0x079BC6u, &winlose_fall_dispatch_b_table_data, 2, 1 },
	{ "winlose_fall_dispatch_c_table", 0x079C22u, &winlose_fall_dispatch_c_table_data, 2, 1 },
	{ "player_arm_thrown_table", 0x079C86u, &player_arm_thrown_table_data, 2, 1 },
	{ "thrown_wall_resolve_character_data", 0x079C98u, &thrown_wall_resolve_character_data_data, 4, 0 },
	{ "thrown_body_00_substate", 0x079D32u, &thrown_body_00_substate_data, 2, 1 },
	{ "thrown_body_02_substate", 0x079DFAu, &thrown_body_02_substate_data, 2, 1 },
	{ "thrown_body_04_substate", 0x079E7Au, &thrown_body_04_substate_data, 2, 1 },
	{ "thrown_body_06_substate", 0x079EFAu, &thrown_body_06_substate_data, 2, 1 },
	{ "thrown_body_08_substate", 0x079F7Au, &thrown_body_08_substate_data, 2, 1 },
	{ "thrown_body_0a_substate", 0x079FF0u, &thrown_body_0a_substate_data, 2, 1 },
	{ "thrown_body_0c_substate", 0x07A08Eu, &thrown_body_0c_substate_data, 2, 1 },
	{ "thrown_body_0e_substate", 0x07A10Eu, &thrown_body_0e_substate_data, 2, 1 },
	{ "thrown_body_10_substate", 0x07A18Eu, &thrown_body_10_substate_data, 2, 1 },
	{ "player_ko_dispatch_table", 0x07A29Cu, &player_ko_dispatch_table_data, 2, 1 },
	{ "ko_arm_0_table", 0x07A2F2u, &ko_arm_0_table_data, 2, 1 },
	{ "ko_arm_2_table", 0x07A398u, &ko_arm_2_table_data, 2, 1 },
	{ "ko_arm_6_table", 0x07A3BAu, &ko_arm_6_table_data, 2, 1 },
	{ "ko_arm_8_table", 0x07A480u, &ko_arm_8_table_data, 2, 1 },
	{ "ko_arm_a_table", 0x07A4F8u, &ko_arm_a_table_data, 2, 1 },
	{ "ko_arm_e_table", 0x07A570u, &ko_arm_e_table_data, 2, 1 },
	{ "cpu_neutral_stand_dispatch_table", 0x07A7AAu, &cpu_neutral_stand_dispatch_table_data, 2, 1 },
	{ "cpu_neutral_input_probe_data", 0x07A87Cu, &cpu_neutral_input_probe_data_data, 1, 1 },
	{ "ko_record_step_table", 0x07A89Cu, &ko_record_step_table_data, 2, 1 },
	{ "thrown_body_dispatch_table", 0x07AA8Cu, &thrown_body_dispatch_table_data, 2, 1 },
	{ "hit_shared_final_recovery_dir", 0x07ADC4u, &hit_shared_final_recovery_dir_data, 2, 0 },
	{ "player_ko_enter_data", 0x07AE66u, &player_ko_enter_data_data, 1, 1 },
	{ "char_dispatch_h_reaction", 0x07B0B4u, &char_dispatch_h_reaction_data, 4, 1 },
	{ "char_dispatch_i_predicate", 0x07B15Eu, &char_dispatch_i_predicate_data, 4, 1 },
	{ "char_dispatch_j_predicate", 0x07B206u, &char_dispatch_j_predicate_data, 4, 1 },
	{ "char_dispatch_k_predicate", 0x07B2AEu, &char_dispatch_k_predicate_data, 4, 1 },
	{ "player_dispatch_cpu_table", 0x07BB2Eu, &player_dispatch_cpu_table_data, 2, 1 },
	{ "cpu_state_machine_head_ai_script_phase_table", 0x07BC46u, &cpu_state_machine_head_ai_script_phase_table_data, 4, 1 },
	{ "cpu_state_dispatch_table", 0x07BC64u, &cpu_state_dispatch_table_data, 2, 1 },
	{ "cpu_stand_substate_dispatch_table", 0x07BC86u, &cpu_stand_substate_dispatch_table_data, 2, 1 },
	{ "cpu_script_phase_reset_table", 0x07BD7Cu, &cpu_script_phase_reset_table_data, 2, 1 },
	{ "cpu_script_phase_reset_data", 0x07BD82u, &cpu_script_phase_reset_data_data, 2, 1 },
	{ "cpu_script_phase_logic_table", 0x07BDE4u, &cpu_script_phase_logic_table_data, 2, 1 },
	{ "cpu_neutral_pose_dispatch_table", 0x07C150u, &cpu_neutral_pose_dispatch_table_data, 2, 1 },
	{ "cpu_crouch_substate_dispatch_table", 0x07C168u, &cpu_crouch_substate_dispatch_table_data, 2, 1 },
	{ "cpu_jump_substate_dispatch_table", 0x07C28Eu, &cpu_jump_substate_dispatch_table_data, 2, 1 },
	{ "char_dispatch_d_action", 0x07C53Cu, &char_dispatch_d_action_data, 4, 1 },
	{ "cpu_walk_substate_dispatch_table", 0x07C58Eu, &cpu_walk_substate_dispatch_table_data, 2, 1 },
	{ "cpu_block_substate_dispatch_table", 0x07C6B4u, &cpu_block_substate_dispatch_table_data, 2, 1 },
	{ "char_dispatch_l_action", 0x07C848u, &char_dispatch_l_action_data, 4, 1 },
	{ "ai_phase1_body_table", 0x07CB32u, &ai_phase1_body_table_data, 2, 1 },
	{ "ai_substage_table_dispatch_table", 0x07CB62u, &ai_substage_table_dispatch_table_data, 2, 1 },
	{ "ai_phase2_body_table", 0x07CB80u, &ai_phase2_body_table_data, 2, 1 },
	{ "ai_script_byte_dispatch_a_table", 0x07CBAEu, &ai_script_byte_dispatch_a_table_data, 2, 1 },
	{ "ai_phase3_body_table", 0x07CBCCu, &ai_phase3_body_table_data, 2, 1 },
	{ "ai_script_byte_dispatch_b_table", 0x07CC06u, &ai_script_byte_dispatch_b_table_data, 2, 1 },
	{ "ai_phase4_body_table", 0x07CC58u, &ai_phase4_body_table_data, 2, 1 },
	{ "ai_script_byte_dispatch_c_table", 0x07CC78u, &ai_script_byte_dispatch_c_table_data, 2, 1 },
	{ "ai_script_substage_dispatch_table", 0x07CC94u, &ai_script_substage_dispatch_table_data, 2, 1 },
	{ "ai_script_opcode_start_table", 0x07CCBAu, &ai_script_opcode_start_table_data, 2, 1 },
	{ "ai_op_gap_countdown_start_data", 0x07CD00u, &ai_op_gap_countdown_start_data_data, 1, 1 },
	{ "ai_script_opcode_arm_table", 0x07CD7Eu, &ai_script_opcode_arm_table_data, 2, 1 },
	{ "ai_step_substage_dispatch_table", 0x07CE98u, &ai_step_substage_dispatch_table_data, 2, 1 },
	{ "ai_walk_substage_dispatch_table", 0x07CF7Cu, &ai_walk_substage_dispatch_table_data, 2, 1 },
	{ "ai_walk_pick_data", 0x07D0BAu, &ai_walk_pick_data_data, 2, 0 },
	{ "ai_jump_attack_dispatch_table", 0x07D0E6u, &ai_jump_attack_dispatch_table_data, 2, 1 },
	{ "ai_punch_attack_dispatch_table", 0x07D1EEu, &ai_punch_attack_dispatch_table_data, 2, 1 },
	{ "ai_kick_attack_dispatch_table", 0x07D374u, &ai_kick_attack_dispatch_table_data, 2, 1 },
	{ "ai_gated_attack_dispatch_table", 0x07D464u, &ai_gated_attack_dispatch_table_data, 2, 1 },
	{ "ai_phase_reset_tail_table", 0x07D5C8u, &ai_phase_reset_tail_table_data, 2, 1 },
	{ "ai_decision_rank_gate_data", 0x07D770u, &ai_decision_rank_gate_data_data, 1, 0 },
	{ "ai_decision_rank_probe_data", 0x07D7E0u, &ai_decision_rank_probe_data_data, 1, 0 },
	{ "ai_retry_jitter_data", 0x07D92Au, &ai_retry_jitter_data_data, 1, 1 },
	{ "ai_mode_gate_windows", 0x07DB7Cu, &ai_mode_gate_windows_data, 1, 1 },
	{ "ai_move_gate_data", 0x07E182u, &ai_move_gate_data_data, 2, 1 },
	{ "ai_move_gate_data_2", 0x07E184u, &ai_move_gate_data_2_data, 2, 1 },
	{ "ai_threat_record_install_data", 0x07E556u, &ai_threat_record_install_data_data, 1, 1 },
	{ "ai_script_slot_lookup_data", 0x07E582u, &ai_script_slot_lookup_data_data, 2, 1 },
	{ "ai_script_slot_lookup_data_2", 0x07E584u, &ai_script_slot_lookup_data_2_data, 2, 1 },
	{ "ai_script_next_table", 0x07E5DEu, &ai_script_next_table_data, 2, 1 },
	{ "ai_script_command_table", 0x07E6CEu, &ai_script_command_table_data, 2, 1 },
	{ "ai_script_command_dispatch_data", 0x07E6D0u, &ai_script_command_dispatch_data_data, 2, 1 },
	{ "ai_cmd_compare_table", 0x07E968u, &ai_cmd_compare_table_data, 2, 1 },
	{ "ai_script_scan_byte_table_2", 0x07EDB8u, &ai_script_scan_byte_table_2_data, 2, 1 },
	{ "ai_script_scan_byte_table", 0x07EE08u, &ai_script_scan_byte_table_data, 2, 1 },
	{ "ai_reach_box_copy_data", 0x07EFB8u, &ai_reach_box_copy_data_data, 1, 0 },
	{ "ai_reach_box_copy_data_2", 0x07EFB9u, &ai_reach_box_copy_data_2_data, 1, 0 },
	{ "ai_reach_box_copy_data_3", 0x07EFBAu, &ai_reach_box_copy_data_3_data, 1, 0 },
	{ "ai_reach_box_copy_data_4", 0x07EFBBu, &ai_reach_box_copy_data_4_data, 1, 0 },
	{ "throw_lockout_frames", 0x07EFF8u, &throw_lockout_frames_data, 1, 0 },
	{ "player_reaction_pair_load_data", 0x07F04Cu, &player_reaction_pair_load_data_data, 1, 1 },
	{ "player_reaction_pair_load_special_cancel_b", 0x07F04Du, &player_reaction_pair_load_special_cancel_b_data, 1, 1 },
	{ "dizzy_accumulate_table", 0x07F0AEu, &dizzy_accumulate_table_data, 2, 1 },
	{ "dizzy_add_by_strength_a_data", 0x07F114u, &dizzy_add_by_strength_a_data_data, 2, 1 },
	{ "dizzy_add_by_strength_a_data_2", 0x07F116u, &dizzy_add_by_strength_a_data_2_data, 2, 1 },
	{ "dizzy_add_by_strength_data", 0x07F13Cu, &dizzy_add_by_strength_data_data, 2, 1 },
	{ "dizzy_add_by_strength_data_2", 0x07F13Eu, &dizzy_add_by_strength_data_2_data, 2, 1 },
	{ "stun_points_accumulate_data", 0x07F1C6u, &stun_points_accumulate_data_data, 2, 0 },
	{ "dizzy_jitter_accum_data", 0x07F39Au, &dizzy_jitter_accum_data_data, 1, 0 },
	{ "ryu_reversal_entry_e_table", 0x07F8AEu, &ryu_reversal_entry_e_table_data, 2, 1 },
	{ "ryu_tatsumaki_motion_table", 0x07F8C6u, &ryu_tatsumaki_motion_table_data, 2, 1 },
	{ "ryu_tatsumaki_strength_pick_data", 0x07F9BAu, &ryu_tatsumaki_strength_pick_data_data, 2, 1 },
	{ "ryu_tatsumaki_motion_windows", 0x07F9D0u, &ryu_tatsumaki_motion_windows_data, 1, 1 },
	{ "ryu_shoryuken_motion_table", 0x07FA58u, &ryu_shoryuken_motion_table_data, 2, 1 },
	{ "ryu_shoryuken_strength_pick_data", 0x07FB42u, &ryu_shoryuken_strength_pick_data_data, 2, 1 },
	{ "ryu_shoryuken_motion_windows", 0x07FB58u, &ryu_shoryuken_motion_windows_data, 1, 1 },
	{ "ryu_shinku_hadouken_motion_table", 0x07FBBEu, &ryu_shinku_hadouken_motion_table_data, 2, 1 },
	{ "ryu_shinku_hadouken_motion_windows", 0x07FD24u, &ryu_shinku_hadouken_motion_windows_data, 1, 1 },
	{ "ryu_hadouken_motion_table", 0x07FD7Cu, &ryu_hadouken_motion_table_data, 2, 1 },
	{ "ryu_hadouken_strength_pick_data", 0x07FE6Cu, &ryu_hadouken_strength_pick_data_data, 2, 1 },
	{ "ryu_hadouken_motion_windows", 0x07FE82u, &ryu_hadouken_motion_windows_data, 1, 1 },
	{ "ryu_shakunetsu_hadouken_motion_table", 0x07FEE0u, &ryu_shakunetsu_hadouken_motion_table_data, 2, 1 },
	{ "ryu_tatsumaki_strength_pick_4_data", 0x08000Eu, &ryu_tatsumaki_strength_pick_4_data_data, 2, 1 },
	{ "ryu_shakunetsu_hadouken_motion_windows", 0x080024u, &ryu_shakunetsu_hadouken_motion_windows_data, 1, 1 },
	{ "ryu_input_edge_i_table", 0x080092u, &ryu_input_edge_i_table_data, 2, 1 },
	{ "ryu_stand_punch_table", 0x0800A2u, &ryu_stand_punch_table_data, 2, 1 },
	{ "ryu_stand_kick_table", 0x08019Au, &ryu_stand_kick_table_data, 2, 1 },
	{ "ryu_normal_state_table", 0x080304u, &ryu_normal_state_table_data, 2, 1 },
	{ "ryu_normal_stand_table", 0x080318u, &ryu_normal_stand_table_data, 2, 1 },
	{ "ryu_normal_stand_punch_table", 0x08032Au, &ryu_normal_stand_punch_table_data, 2, 1 },
	{ "ryu_normal_stand_kick_table", 0x08034Au, &ryu_normal_stand_kick_table_data, 2, 1 },
	{ "ryu_normal_crouch_table", 0x080366u, &ryu_normal_crouch_table_data, 2, 1 },
	{ "ryu_forward_punch_table", 0x080378u, &ryu_forward_punch_table_data, 2, 1 },
	{ "ryu_throw_step_table", 0x080454u, &ryu_throw_step_table_data, 2, 1 },
	{ "ryu_normal_plain_table", 0x0804E6u, &ryu_normal_plain_table_data, 2, 1 },
	{ "ryu_normal_plain_action_phase_animation_start_b_normal_anim_group", 0x08050Cu, &ryu_normal_plain_action_phase_animation_start_b_normal_anim_group_data, 2, 1 },
	{ "ryu_special_move_state_table", 0x0805ACu, &ryu_special_move_state_table_data, 2, 1 },
	{ "ryu_shinku_hadouken_table", 0x0805C2u, &ryu_shinku_hadouken_table_data, 2, 1 },
	{ "ryu_hadouken_table", 0x08069Au, &ryu_hadouken_table_data, 2, 1 },
	{ "ryu_shoryuken_table", 0x080768u, &ryu_shoryuken_table_data, 2, 1 },
	{ "ryu_shoryuken_start_data", 0x0807DCu, &ryu_shoryuken_start_data_data, 2, 0 },
	{ "ryu_shoryuken_start_accel_x", 0x0807DEu, &ryu_shoryuken_start_accel_x_data, 2, 0 },
	{ "ryu_shoryuken_start_vel_y", 0x0807E0u, &ryu_shoryuken_start_vel_y_data, 2, 0 },
	{ "ryu_shoryuken_start_accel_y", 0x0807E2u, &ryu_shoryuken_start_accel_y_data, 2, 0 },
	{ "ryu_tatsumaki_table", 0x08089Eu, &ryu_tatsumaki_table_data, 2, 1 },
	{ "ryu_tatsumaki_start_data", 0x080922u, &ryu_tatsumaki_start_data_data, 2, 0 },
	{ "ryu_tatsumaki_substate_table", 0x0809C0u, &ryu_tatsumaki_substate_table_data, 2, 1 },
	{ "ryu_tatsumaki_start_b_vel_x", 0x080A18u, &ryu_tatsumaki_start_b_vel_x_data, 2, 1 },
	{ "ryu_win_pose_table", 0x080ADCu, &ryu_win_pose_table_data, 2, 1 },
	{ "honda_reversal_entry_e_table", 0x080BF0u, &honda_reversal_entry_e_table_data, 2, 1 },
	{ "honda_oicho_throw_motion_table", 0x080C08u, &honda_oicho_throw_motion_table_data, 2, 1 },
	{ "reversal_pick_98_data", 0x080D1Au, &reversal_pick_98_data_data, 2, 1 },
	{ "honda_oicho_throw_motion_windows", 0x080D30u, &honda_oicho_throw_motion_windows_data, 1, 1 },
	{ "honda_oni_muso_motion_table", 0x080D9Eu, &honda_oni_muso_motion_table_data, 2, 1 },
	{ "honda_oni_muso_motion_windows", 0x080EAEu, &honda_oni_muso_motion_windows_data, 1, 1 },
	{ "honda_motion_driver_table", 0x080F0Au, &honda_motion_driver_table_data, 2, 1 },
	{ "charge_bit4_release_data", 0x080F5Cu, &charge_bit4_release_data_data, 1, 1 },
	{ "charge_strength_pick_90_data", 0x081024u, &charge_strength_pick_90_data_data, 2, 1 },
	{ "honda_hundred_hand_slap_motion_table", 0x08106Eu, &honda_hundred_hand_slap_motion_table_data, 2, 1 },
	{ "honda_headbutt_motion_table", 0x0811AAu, &honda_headbutt_motion_table_data, 2, 1 },
	{ "honda_headbutt_motion_windows", 0x0811FAu, &honda_headbutt_motion_windows_data, 1, 1 },
	{ "reversal_pick_8a_data", 0x0812B6u, &reversal_pick_8a_data_data, 1, 1 },
	{ "char_dispatch_i_arm_table", 0x08131Au, &char_dispatch_i_arm_table_data, 2, 1 },
	{ "honda_stand_punch_pick_table", 0x08132Au, &honda_stand_punch_pick_table_data, 2, 1 },
	{ "honda_stand_kick_pick_table", 0x0813BCu, &honda_stand_kick_pick_table_data, 2, 1 },
	{ "honda_input_edge_j_table", 0x081450u, &honda_input_edge_j_table_data, 2, 1 },
	{ "char_dispatch_k_arm_table", 0x08149Eu, &char_dispatch_k_arm_table_data, 2, 1 },
	{ "action_anim_sel_dispatch_k_a_table", 0x0814BEu, &action_anim_sel_dispatch_k_a_table_data, 2, 1 },
	{ "honda_jump_kick_pick_table", 0x08152Au, &honda_jump_kick_pick_table_data, 2, 1 },
	{ "honda_normal_state_table", 0x08159Cu, &honda_normal_state_table_data, 2, 1 },
	{ "honda_normal_stand_table", 0x0815FEu, &honda_normal_stand_table_data, 2, 1 },
	{ "honda_normal_stand_punch_table", 0x081610u, &honda_normal_stand_punch_table_data, 2, 1 },
	{ "honda_normal_plain_table", 0x08162Cu, &honda_normal_plain_table_data, 2, 1 },
	{ "honda_normal_plain_animate_or_neutral_anim_group", 0x08164Eu, &honda_normal_plain_animate_or_neutral_anim_group_data, 2, 1 },
	{ "honda_hand_throw_table", 0x0816BEu, &honda_hand_throw_table_data, 2, 1 },
	{ "honda_head_throw_table", 0x081790u, &honda_head_throw_table_data, 2, 1 },
	{ "honda_normal_stand_kick_table", 0x08185Au, &honda_normal_stand_kick_table_data, 2, 1 },
	{ "honda_normal_crouch_table", 0x081876u, &honda_normal_crouch_table_data, 2, 1 },
	{ "honda_normal_crouch_step_table", 0x081888u, &honda_normal_crouch_step_table_data, 2, 1 },
	{ "honda_special_move_by_id_table", 0x0818BEu, &honda_special_move_by_id_table_data, 2, 1 },
	{ "honda_hundred_hand_slap_table", 0x0818D4u, &honda_hundred_hand_slap_table_data, 2, 1 },
	{ "honda_hundred_hand_slap_windup_vel_x", 0x081958u, &honda_hundred_hand_slap_windup_vel_x_data, 2, 1 },
	{ "honda_hundred_hand_slap_windup_accel_x", 0x08195Au, &honda_hundred_hand_slap_windup_accel_x_data, 2, 1 },
	{ "honda_hundred_hand_slap_windup_hundred_hand_slap_press_window_length", 0x081964u, &honda_hundred_hand_slap_windup_hundred_hand_slap_press_window_length_data, 1, 1 },
	{ "honda_hundred_hand_slap_windup_hundred_hand_slap_loops_left", 0x081968u, &honda_hundred_hand_slap_windup_hundred_hand_slap_loops_left_data, 1, 1 },
	{ "honda_hundred_hand_slap_sub_4_data", 0x081A4Au, &honda_hundred_hand_slap_sub_4_data_data, 2, 1 },
	{ "honda_oicho_throw_table", 0x081AD0u, &honda_oicho_throw_table_data, 2, 1 },
	{ "honda_oicho_throw_hit_data", 0x081B54u, &honda_oicho_throw_hit_data_data, 2, 1 },
	{ "honda_oicho_throw_hit_damage_variance_row", 0x081B5Au, &honda_oicho_throw_hit_damage_variance_row_data, 1, 1 },
	{ "honda_oicho_throw_hit_damage_variance_row_hurt", 0x081B5Bu, &honda_oicho_throw_hit_damage_variance_row_hurt_data, 1, 1 },
	{ "honda_oicho_throw_sub_6_data", 0x081C0Cu, &honda_oicho_throw_sub_6_data_data, 2, 1 },
	{ "honda_oicho_throw_land_damage_variance_row", 0x081C12u, &honda_oicho_throw_land_damage_variance_row_data, 1, 1 },
	{ "honda_oicho_throw_land_damage_variance_row_hurt", 0x081C13u, &honda_oicho_throw_land_damage_variance_row_hurt_data, 1, 1 },
	{ "honda_oni_muso_table", 0x081C72u, &honda_oni_muso_table_data, 2, 1 },
	{ "honda_sumo_smash_table", 0x081DECu, &honda_sumo_smash_table_data, 2, 1 },
	{ "honda_sumo_smash_start_data", 0x081E3Au, &honda_sumo_smash_start_data_data, 2, 1 },
	{ "honda_sumo_smash_start_accel_x", 0x081E3Cu, &honda_sumo_smash_start_accel_x_data, 2, 1 },
	{ "honda_sumo_smash_start_vel_y", 0x081E3Eu, &honda_sumo_smash_start_vel_y_data, 2, 1 },
	{ "honda_sumo_smash_start_accel_y", 0x081E40u, &honda_sumo_smash_start_accel_y_data, 2, 1 },
	{ "honda_headbutt_table", 0x081F26u, &honda_headbutt_table_data, 2, 1 },
	{ "honda_headbutt_start_data", 0x081F32u, &honda_headbutt_start_data_data, 2, 1 },
	{ "honda_headbutt_flight_data", 0x081FE2u, &honda_headbutt_flight_data_data, 1, 1 },
	{ "honda_win_pose_table", 0x082088u, &honda_win_pose_table_data, 2, 1 },
	{ "blanka_ground_shave_rolling_motion_table", 0x082200u, &blanka_ground_shave_rolling_motion_table_data, 2, 1 },
	{ "blanka_charge_windows", 0x082352u, &blanka_charge_windows_data, 1, 1 },
	{ "blanka_vertical_rolling_motion_table", 0x082380u, &blanka_vertical_rolling_motion_table_data, 2, 1 },
	{ "blanka_vertical_rolling_motion_windows", 0x0823D6u, &blanka_vertical_rolling_motion_windows_data, 1, 1 },
	{ "blanka_strength_pick_data", 0x082490u, &blanka_strength_pick_data_data, 1, 1 },
	{ "blanka_motion_driver_table", 0x0824E2u, &blanka_motion_driver_table_data, 2, 1 },
	{ "blanka_charge_b_release_backstep_rolling_motion_window", 0x08253Au, &blanka_charge_b_release_backstep_rolling_motion_window_data, 1, 1 },
	{ "blanka_rolling_attack_motion_table", 0x082652u, &blanka_rolling_attack_motion_table_data, 2, 1 },
	{ "move_cursor_step_seed_windows", 0x0826AEu, &move_cursor_step_seed_windows_data, 1, 1 },
	{ "blanka_electric_thunder_motion_table", 0x082842u, &blanka_electric_thunder_motion_table_data, 2, 1 },
	{ "blanka_stand_attack_start_table", 0x082982u, &blanka_stand_attack_start_table_data, 2, 1 },
	{ "blanka_stand_punch_pick_table", 0x082992u, &blanka_stand_punch_pick_table_data, 2, 1 },
	{ "blanka_stand_kick_pick_table", 0x082A14u, &blanka_stand_kick_pick_table_data, 2, 1 },
	{ "blanka_input_edge_j_table", 0x082A84u, &blanka_input_edge_j_table_data, 2, 1 },
	{ "blanka_input_edge_k_table", 0x082AE0u, &blanka_input_edge_k_table_data, 2, 1 },
	{ "blanka_jump_attack_pick_table", 0x082B00u, &blanka_jump_attack_pick_table_data, 2, 1 },
	{ "blanka_attack_check_k_kick_table", 0x082B66u, &blanka_attack_check_k_kick_table_data, 2, 1 },
	{ "blanka_normal_state_table", 0x082BCCu, &blanka_normal_state_table_data, 2, 1 },
	{ "blanka_normal_stand_table", 0x082BDCu, &blanka_normal_stand_table_data, 2, 1 },
	{ "blanka_normal_stand_punch_table", 0x082BEEu, &blanka_normal_stand_punch_table_data, 2, 1 },
	{ "blanka_normal_plain_table", 0x082C0Au, &blanka_normal_plain_table_data, 2, 1 },
	{ "blanka_action_step_a_phase_animation_start_anim_group", 0x082C2Cu, &blanka_action_step_a_phase_animation_start_anim_group_data, 2, 1 },
	{ "blanka_throw_step_table", 0x082C9Cu, &blanka_throw_step_table_data, 2, 1 },
	{ "blanka_normal_stand_kick_table", 0x082DEAu, &blanka_normal_stand_kick_table_data, 2, 1 },
	{ "blanka_normal_crouch_table", 0x082E02u, &blanka_normal_crouch_table_data, 2, 1 },
	{ "blanka_normal_crouch_punch_table", 0x082E14u, &blanka_normal_crouch_punch_table_data, 2, 1 },
	{ "blanka_slide_table", 0x082E28u, &blanka_slide_table_data, 2, 1 },
	{ "blanka_normal_crouch_kick_table", 0x082EC2u, &blanka_normal_crouch_kick_table_data, 2, 1 },
	{ "blanka_special_move_state_table", 0x082EE8u, &blanka_special_move_state_table_data, 2, 1 },
	{ "blanka_back_hop_table", 0x082F0Eu, &blanka_back_hop_table_data, 2, 1 },
	{ "blanka_forward_hop_table", 0x082FEEu, &blanka_forward_hop_table_data, 2, 1 },
	{ "blanka_ground_shave_rolling_table", 0x0830C0u, &blanka_ground_shave_rolling_table_data, 2, 1 },
	{ "blanka_frame_select_table", 0x0832FCu, &blanka_frame_select_table_data, 2, 1 },
	{ "blanka_segment_next_data", 0x08337Cu, &blanka_segment_next_data_data, 1, 1 },
	{ "blanka_segment_next_vel_x", 0x083380u, &blanka_segment_next_vel_x_data, 2, 1 },
	{ "blanka_segment_next_accel_x", 0x083382u, &blanka_segment_next_accel_x_data, 2, 1 },
	{ "blanka_shiver_data", 0x0833D4u, &blanka_shiver_data_data, 1, 1 },
	{ "blanka_vertical_rolling_table", 0x0833F4u, &blanka_vertical_rolling_table_data, 2, 1 },
	{ "blanka_roll_land_pose_data", 0x0835E8u, &blanka_roll_land_pose_data_data, 1, 1 },
	{ "blanka_backstep_rolling_table", 0x083618u, &blanka_backstep_rolling_table_data, 2, 1 },
	{ "blanka_kind_move_state_86_6_start_data", 0x08377Au, &blanka_kind_move_state_86_6_start_data_data, 2, 0 },
	{ "blanka_backstep_rolling_start_accel_x", 0x08377Cu, &blanka_backstep_rolling_start_accel_x_data, 2, 0 },
	{ "blanka_backstep_rolling_start_vel_y", 0x08377Eu, &blanka_backstep_rolling_start_vel_y_data, 2, 0 },
	{ "blanka_backstep_rolling_start_accel_y", 0x083780u, &blanka_backstep_rolling_start_accel_y_data, 2, 0 },
	{ "blanka_kind_move_state_86_6_sub_6_data", 0x083792u, &blanka_kind_move_state_86_6_sub_6_data_data, 2, 0 },
	{ "blanka_backstep_rolling_takeoff_accel_x", 0x083794u, &blanka_backstep_rolling_takeoff_accel_x_data, 2, 0 },
	{ "blanka_backstep_rolling_takeoff_vel_y", 0x083796u, &blanka_backstep_rolling_takeoff_vel_y_data, 2, 0 },
	{ "blanka_backstep_rolling_takeoff_accel_y", 0x083798u, &blanka_backstep_rolling_takeoff_accel_y_data, 2, 0 },
	{ "blanka_rolling_attack_table", 0x0837C2u, &blanka_rolling_attack_table_data, 2, 1 },
	{ "blanka_rolling_attack_start_data", 0x0837CCu, &blanka_rolling_attack_start_data_data, 2, 1 },
	{ "blanka_rolling_attack_sub_2_data", 0x08387Eu, &blanka_rolling_attack_sub_2_data_data, 1, 1 },
	{ "blanka_kind_move_state_86_2_table", 0x08395Cu, &blanka_kind_move_state_86_2_table_data, 2, 1 },
	{ "blanka_kind_move_state_86_2_sub_4_data", 0x083A44u, &blanka_kind_move_state_86_2_sub_4_data_data, 1, 1 },
	{ "blanka_win_pose_table", 0x083AC0u, &blanka_win_pose_table_data, 2, 1 },
	{ "guile_double_somersault_motion_table", 0x083C1Cu, &guile_double_somersault_motion_table_data, 2, 1 },
	{ "guile_charge_windows", 0x083D3Eu, &guile_charge_windows_data, 1, 1 },
	{ "guile_sonic_boom_motion_table", 0x083D9Au, &guile_sonic_boom_motion_table_data, 2, 1 },
	{ "guile_sonic_boom_motion_windows", 0x083DFAu, &guile_sonic_boom_motion_windows_data, 1, 1 },
	{ "guile_reversal_entry_e_table", 0x083F3Cu, &guile_reversal_entry_e_table_data, 2, 1 },
	{ "guile_flash_kick_motion_table", 0x083F4Eu, &guile_flash_kick_motion_table_data, 2, 1 },
	{ "guile_charge_b_release_charge_window", 0x083FA0u, &guile_charge_b_release_charge_window_data, 1, 1 },
	{ "guile_stand_attack_table", 0x0840C6u, &guile_stand_attack_table_data, 2, 1 },
	{ "guile_stand_punch_pick_table", 0x0840D6u, &guile_stand_punch_pick_table_data, 2, 1 },
	{ "guile_stand_kick_pick_table", 0x08417Au, &guile_stand_kick_pick_table_data, 2, 1 },
	{ "guile_input_edge_j_table", 0x08423Cu, &guile_input_edge_j_table_data, 2, 1 },
	{ "guile_crouch_punch_pick_table", 0x08424Cu, &guile_crouch_punch_pick_table_data, 2, 1 },
	{ "guile_crouch_kick_pick_table", 0x084294u, &guile_crouch_kick_pick_table_data, 2, 1 },
	{ "guile_input_edge_k_table", 0x0842E4u, &guile_input_edge_k_table_data, 2, 1 },
	{ "guile_jump_punch_pick_table", 0x084320u, &guile_jump_punch_pick_table_data, 2, 1 },
	{ "guile_jump_kick_pick_table", 0x084418u, &guile_jump_kick_pick_table_data, 2, 1 },
	{ "guile_normal_state_table", 0x0844C8u, &guile_normal_state_table_data, 2, 1 },
	{ "guile_normal_stand_table", 0x0844DAu, &guile_normal_stand_table_data, 2, 1 },
	{ "guile_cpu_punch_run_table", 0x0844ECu, &guile_cpu_punch_run_table_data, 2, 1 },
	{ "guile_chain_normal_step_table", 0x08450Au, &guile_chain_normal_step_table_data, 2, 1 },
	{ "guile_normal_plain_4_table", 0x084582u, &guile_normal_plain_4_table_data, 2, 1 },
	{ "guile_medium_throw_table", 0x0845B0u, &guile_medium_throw_table_data, 2, 1 },
	{ "guile_heavy_throw_table", 0x084634u, &guile_heavy_throw_table_data, 2, 1 },
	{ "guile_normal_stand_punch_table", 0x0846D8u, &guile_normal_stand_punch_table_data, 2, 1 },
	{ "guile_slide_table", 0x0846FAu, &guile_slide_table_data, 2, 1 },
	{ "guile_leap_table", 0x084782u, &guile_leap_table_data, 2, 1 },
	{ "guile_hop_table", 0x084802u, &guile_hop_table_data, 2, 1 },
	{ "guile_normal_plain_table", 0x084892u, &guile_normal_plain_table_data, 2, 1 },
	{ "guile_normal_plain_2_table", 0x08490Au, &guile_normal_plain_2_table_data, 2, 1 },
	{ "guile_normal_crouch_table", 0x084938u, &guile_normal_crouch_table_data, 2, 1 },
	{ "guile_cpu_crouch_kick_run_table", 0x08494Au, &guile_cpu_crouch_kick_run_table_data, 2, 1 },
	{ "guile_mode1_step_a_start_table", 0x08495Cu, &guile_mode1_step_a_start_table_data, 2, 1 },
	{ "guile_mode1_step_a_recover_table", 0x0849CEu, &guile_mode1_step_a_recover_table_data, 2, 1 },
	{ "guile_cpu_crouch_punch_run_table", 0x0849FEu, &guile_cpu_crouch_punch_run_table_data, 2, 1 },
	{ "guile_mode1_step_b_start_table", 0x084A10u, &guile_mode1_step_b_start_table_data, 2, 1 },
	{ "guile_mode1_step_b_recover_table", 0x084A8Cu, &guile_mode1_step_b_recover_table_data, 2, 1 },
	{ "guile_air_throw_table", 0x084AD8u, &guile_air_throw_table_data, 2, 1 },
	{ "guile_air_punch_throw_table", 0x084AE8u, &guile_air_punch_throw_table_data, 2, 1 },
	{ "guile_air_kick_throw_table", 0x084BC2u, &guile_air_kick_throw_table_data, 2, 1 },
	{ "guile_special_move_state_table", 0x084CA2u, &guile_special_move_state_table_data, 2, 1 },
	{ "guile_double_somersault_table", 0x084CB4u, &guile_double_somersault_table_data, 2, 1 },
	{ "guile_sonic_boom_table", 0x084DFEu, &guile_sonic_boom_table_data, 2, 1 },
	{ "guile_flash_kick_table", 0x084EB4u, &guile_flash_kick_table_data, 2, 1 },
	{ "guile_flash_kick_start_vel_x", 0x084F08u, &guile_flash_kick_start_vel_x_data, 2, 1 },
	{ "guile_flash_kick_start_vel_y", 0x084F0Eu, &guile_flash_kick_start_vel_y_data, 2, 1 },
	{ "guile_flash_kick_start_accel_y", 0x084F14u, &guile_flash_kick_start_accel_y_data, 2, 1 },
	{ "guile_win_pose_table", 0x084F78u, &guile_win_pose_table_data, 2, 1 },
	{ "winlose_character_pose_c_state_variant_4_table", 0x085028u, &winlose_character_pose_c_state_variant_4_table_data, 2, 1 },
	{ "ken_reversal_entry_e_table", 0x0851E8u, &ken_reversal_entry_e_table_data, 2, 1 },
	{ "ken_crazy_kick_1_motion_table", 0x085204u, &ken_crazy_kick_1_motion_table_data, 2, 1 },
	{ "ken_crazy_kick_1_motion_windows", 0x0852DEu, &ken_crazy_kick_1_motion_windows_data, 1, 1 },
	{ "ken_motion_driver_table", 0x085336u, &ken_motion_driver_table_data, 2, 1 },
	{ "ken_crazy_kick_2_motion_windows", 0x085410u, &ken_crazy_kick_2_motion_windows_data, 1, 1 },
	{ "ken_crazy_kick_3_motion_table", 0x085468u, &ken_crazy_kick_3_motion_table_data, 2, 1 },
	{ "ken_crazy_kick_3_motion_windows", 0x085584u, &ken_crazy_kick_3_motion_windows_data, 1, 1 },
	{ "ken_tatsumaki_motion_table", 0x0855DCu, &ken_tatsumaki_motion_table_data, 2, 1 },
	{ "ken_tatsumaki_strength_pick_data", 0x0856C4u, &ken_tatsumaki_strength_pick_data_data, 2, 1 },
	{ "ken_button_mash_poll_windows", 0x0856DAu, &ken_button_mash_poll_windows_data, 1, 1 },
	{ "ken_shoryuken_motion_table", 0x08575Au, &ken_shoryuken_motion_table_data, 2, 1 },
	{ "ken_shoryuken_strength_pick_data", 0x085844u, &ken_shoryuken_strength_pick_data_data, 2, 1 },
	{ "ken_dir_seq_poll_windows", 0x08585Au, &ken_dir_seq_poll_windows_data, 1, 1 },
	{ "ken_shoryureppa_motion_table", 0x0858C0u, &ken_shoryureppa_motion_table_data, 2, 1 },
	{ "ken_grab_poll_windows", 0x085A02u, &ken_grab_poll_windows_data, 1, 1 },
	{ "ken_hadouken_motion_table", 0x085A5Au, &ken_hadouken_motion_table_data, 2, 1 },
	{ "ken_hadouken_strength_pick_data", 0x085B4Au, &ken_hadouken_strength_pick_data_data, 2, 1 },
	{ "ken_move_windows", 0x085B60u, &ken_move_windows_data, 1, 1 },
	{ "ken_super_tail_table", 0x085BCEu, &ken_super_tail_table_data, 2, 1 },
	{ "ken_stand_punch_pick_table", 0x085BDEu, &ken_stand_punch_pick_table_data, 2, 1 },
	{ "ken_stand_kick_pick_table", 0x085CB2u, &ken_stand_kick_pick_table_data, 2, 1 },
	{ "ken_input_edge_k_table", 0x085DF8u, &ken_input_edge_k_table_data, 2, 1 },
	{ "ken_jump_kick_table", 0x085E3Au, &ken_jump_kick_table_data, 2, 1 },
	{ "ken_normal_state_table", 0x085F06u, &ken_normal_state_table_data, 2, 1 },
	{ "ken_jump_throw_table", 0x085F18u, &ken_jump_throw_table_data, 2, 1 },
	{ "ken_normal_stand_table", 0x086058u, &ken_normal_stand_table_data, 2, 1 },
	{ "ken_normal_stand_punch_table", 0x08606Au, &ken_normal_stand_punch_table_data, 2, 1 },
	{ "ken_normal_stand_kick_table", 0x086086u, &ken_normal_stand_kick_table_data, 2, 1 },
	{ "ken_normal_crouch_table", 0x0860A4u, &ken_normal_crouch_table_data, 2, 1 },
	{ "ken_throw_step_table", 0x0860B6u, &ken_throw_step_table_data, 2, 1 },
	{ "ken_knee_bash_table", 0x086148u, &ken_knee_bash_table_data, 2, 1 },
	{ "ken_kick_throw_table", 0x0861D8u, &ken_kick_throw_table_data, 2, 1 },
	{ "ken_step_kick_table", 0x0862BEu, &ken_step_kick_table_data, 2, 1 },
	{ "ken_normal_plain_table", 0x0862F8u, &ken_normal_plain_table_data, 2, 1 },
	{ "ken_action_phase_animation_start_b_normal_anim_group", 0x08631Eu, &ken_action_phase_animation_start_b_normal_anim_group_data, 2, 1 },
	{ "ken_special_move_state_table", 0x0863BEu, &ken_special_move_state_table_data, 2, 1 },
	{ "ken_crazy_kick_table", 0x0863D8u, &ken_crazy_kick_table_data, 2, 1 },
	{ "ken_crazy_kick_chain_data", 0x0864D4u, &ken_crazy_kick_chain_data_data, 2, 1 },
	{ "ken_crazy_kick_end_data", 0x086510u, &ken_crazy_kick_end_data_data, 2, 1 },
	{ "ken_crazy_kick_1_chain_table", 0x086530u, &ken_crazy_kick_1_chain_table_data, 2, 1 },
	{ "ken_crazy_kick_1_chain_windows", 0x0865D8u, &ken_crazy_kick_1_chain_windows_data, 1, 1 },
	{ "ken_crazy_kick_2_chain_table", 0x086606u, &ken_crazy_kick_2_chain_table_data, 2, 1 },
	{ "ken_crazy_kick_2_chain_windows", 0x0866AEu, &ken_crazy_kick_2_chain_windows_data, 1, 1 },
	{ "ken_crazy_kick_3_chain_table", 0x0866DCu, &ken_crazy_kick_3_chain_table_data, 2, 1 },
	{ "ken_crazy_kick_3_chain_windows", 0x0867C6u, &ken_crazy_kick_3_chain_windows_data, 1, 1 },
	{ "ken_hadouken_table", 0x0867F2u, &ken_hadouken_table_data, 2, 1 },
	{ "ken_shoryuken_table", 0x0868ACu, &ken_shoryuken_table_data, 2, 1 },
	{ "ken_shoryuken_start_data", 0x08692Eu, &ken_shoryuken_start_data_data, 2, 0 },
	{ "ken_shoryuken_start_accel_x", 0x086930u, &ken_shoryuken_start_accel_x_data, 2, 0 },
	{ "ken_shoryuken_start_vel_y", 0x086932u, &ken_shoryuken_start_vel_y_data, 2, 0 },
	{ "ken_shoryuken_start_accel_y", 0x086934u, &ken_shoryuken_start_accel_y_data, 2, 0 },
	{ "ken_shoryureppa_table", 0x086A0Au, &ken_shoryureppa_table_data, 2, 1 },
	{ "ken_tatsumaki_table", 0x086BECu, &ken_tatsumaki_table_data, 2, 1 },
	{ "ken_tatsumaki_start_data", 0x086C72u, &ken_tatsumaki_start_data_data, 2, 0 },
	{ "ken_tatsumaki_substate_table", 0x086D10u, &ken_tatsumaki_substate_table_data, 2, 1 },
	{ "ken_tatsumaki_start_b_vel_x", 0x086D62u, &ken_tatsumaki_start_b_vel_x_data, 2, 1 },
	{ "ken_substate5_table", 0x086E26u, &ken_substate5_table_data, 2, 1 },
	{ "chun_senretsu_kyaku_motion_table", 0x086FB8u, &chun_senretsu_kyaku_motion_table_data, 2, 1 },
	{ "chun_charge_windows", 0x0870C8u, &chun_charge_windows_data, 1, 1 },
	{ "chun_up_kicks_motion_table", 0x087124u, &chun_up_kicks_motion_table_data, 2, 1 },
	{ "chun_move_ba_windows", 0x087176u, &chun_move_ba_windows_data, 1, 1 },
	{ "chun_up_kicks_strength_pick_data", 0x08723Eu, &chun_up_kicks_strength_pick_data_data, 2, 1 },
	{ "chun_kikoken_motion_table", 0x087280u, &chun_kikoken_motion_table_data, 2, 1 },
	{ "chun_move_b0_windows", 0x0872E0u, &chun_move_b0_windows_data, 1, 1 },
	{ "chun_kikoken_strength_pick_data", 0x0873B4u, &chun_kikoken_strength_pick_data_data, 2, 1 },
	{ "chun_spinning_bird_kick_motion_table", 0x0873F8u, &chun_spinning_bird_kick_motion_table_data, 2, 1 },
	{ "chun_spinning_bird_kick_motion_window_seed_random_data", 0x087448u, &chun_spinning_bird_kick_motion_window_seed_random_data_data, 1, 1 },
	{ "chun_motion_driver_table", 0x0875CAu, &chun_motion_driver_table_data, 2, 1 },
	{ "chun_input_edge_i_table", 0x087702u, &chun_input_edge_i_table_data, 2, 1 },
	{ "chun_stand_punch_pick_table", 0x087712u, &chun_stand_punch_pick_table_data, 2, 1 },
	{ "chun_stand_kick_pick_table", 0x0877BCu, &chun_stand_kick_pick_table_data, 2, 1 },
	{ "chun_input_edge_j_table", 0x087858u, &chun_input_edge_j_table_data, 2, 1 },
	{ "chun_input_edge_k_table", 0x087920u, &chun_input_edge_k_table_data, 2, 1 },
	{ "chun_jump_punch_pick_table", 0x087940u, &chun_jump_punch_pick_table_data, 2, 1 },
	{ "chun_jump_kick_pick_table", 0x0879EEu, &chun_jump_kick_pick_table_data, 2, 1 },
	{ "chun_normal_state_table", 0x087AC0u, &chun_normal_state_table_data, 2, 1 },
	{ "chun_normal_stand_table", 0x087AD2u, &chun_normal_stand_table_data, 2, 1 },
	{ "chun_normal_stand_punch_table", 0x087AE4u, &chun_normal_stand_punch_table_data, 2, 1 },
	{ "chun_normal_plain_table", 0x087B00u, &chun_normal_plain_table_data, 2, 1 },
	{ "chun_action_anim_set_by_mode_anim_group", 0x087B24u, &chun_action_anim_set_by_mode_anim_group_data, 2, 1 },
	{ "chun_throw_step_table", 0x087BB2u, &chun_throw_step_table_data, 2, 1 },
	{ "chun_normal_stand_kick_table", 0x087C64u, &chun_normal_stand_kick_table_data, 2, 1 },
	{ "chun_kick_hop_table", 0x087C7Cu, &chun_kick_hop_table_data, 2, 1 },
	{ "chun_flip_kick_table", 0x087CF4u, &chun_flip_kick_table_data, 2, 1 },
	{ "chun_normal_crouch_table", 0x087D60u, &chun_normal_crouch_table_data, 2, 1 },
	{ "chun_normal_crouch_punch_table", 0x087D72u, &chun_normal_crouch_punch_table_data, 2, 1 },
	{ "chun_normal_crouch_kick_table", 0x087D86u, &chun_normal_crouch_kick_table_data, 2, 1 },
	{ "chun_normal_jump_table", 0x087D9Cu, &chun_normal_jump_table_data, 2, 1 },
	{ "chun_air_throw_table", 0x087DACu, &chun_air_throw_table_data, 2, 1 },
	{ "chun_special_move_state_table", 0x087F06u, &chun_special_move_state_table_data, 2, 1 },
	{ "chun_senretsu_kyaku_table", 0x087F1Cu, &chun_senretsu_kyaku_table_data, 2, 1 },
	{ "chun_up_kicks_table", 0x087FF4u, &chun_up_kicks_table_data, 2, 1 },
	{ "chun_up_kicks_start_data", 0x08805Eu, &chun_up_kicks_start_data_data, 2, 1 },
	{ "chun_up_kicks_start_accel_x", 0x088060u, &chun_up_kicks_start_accel_x_data, 2, 1 },
	{ "chun_up_kicks_start_vel_y", 0x088062u, &chun_up_kicks_start_vel_y_data, 2, 1 },
	{ "chun_up_kicks_start_accel_y", 0x088064u, &chun_up_kicks_start_accel_y_data, 2, 1 },
	{ "chun_kikoken_table", 0x088124u, &chun_kikoken_table_data, 2, 1 },
	{ "chun_spinning_bird_kick_table", 0x0881DEu, &chun_spinning_bird_kick_table_data, 2, 1 },
	{ "chun_spinning_bird_kick_leap_spinning_bird_kick_speed", 0x0881EEu, &chun_spinning_bird_kick_leap_spinning_bird_kick_speed_data, 2, 1 },
	{ "chun_spinning_bird_kick_leap_spinning_bird_kick_accel", 0x0881F4u, &chun_spinning_bird_kick_leap_spinning_bird_kick_accel_data, 2, 1 },
	{ "chun_spinning_bird_kick_leap_spinning_bird_kick_duration", 0x0881FAu, &chun_spinning_bird_kick_leap_spinning_bird_kick_duration_data, 2, 1 },
	{ "chun_spin_frame_set_data", 0x0882A8u, &chun_spin_frame_set_data_data, 2, 1 },
	{ "chun_spinning_bird_kick_substate_table", 0x08839Eu, &chun_spinning_bird_kick_substate_table_data, 2, 1 },
	{ "chun_spinning_bird_kick_sub_2_data", 0x088446u, &chun_spinning_bird_kick_sub_2_data_data, 1, 1 },
	{ "chun_hyakuretsu_kyaku_table", 0x088516u, &chun_hyakuretsu_kyaku_table_data, 2, 1 },
	{ "chun_hyakuretsu_kyaku_sub_4_data", 0x0885E6u, &chun_hyakuretsu_kyaku_sub_4_data_data, 1, 1 },
	{ "chun_substate5_g_table", 0x088604u, &chun_substate5_g_table_data, 2, 1 },
	{ "zangief_motion_driver_table", 0x0886E0u, &zangief_motion_driver_table_data, 2, 1 },
	{ "zangief_strength_pick_data", 0x0887B4u, &zangief_strength_pick_data_data, 2, 1 },
	{ "zangief_motion_b3_windows", 0x0887CAu, &zangief_motion_b3_windows_data, 1, 1 },
	{ "zangief_final_atomic_buster_motion_table", 0x08883Cu, &zangief_final_atomic_buster_motion_table_data, 2, 1 },
	{ "zangief_spin_dir_b_data", 0x0888C6u, &zangief_spin_dir_b_data_data, 1, 1 },
	{ "zangief_spin_dir_b_final_atomic_buster_first_dir_data", 0x0888C7u, &zangief_spin_dir_b_final_atomic_buster_first_dir_data_data, 1, 1 },
	{ "zangief_spin_dir_c_data", 0x0888F2u, &zangief_spin_dir_c_data_data, 1, 1 },
	{ "zangief_spin_dir_d_data", 0x088920u, &zangief_spin_dir_d_data_data, 1, 1 },
	{ "zangief_spin_dir_e_data", 0x088952u, &zangief_spin_dir_e_data_data, 1, 1 },
	{ "zangief_spin_dir_f_data", 0x088984u, &zangief_spin_dir_f_data_data, 1, 1 },
	{ "zangief_spin_dir_g_data", 0x0889B6u, &zangief_spin_dir_g_data_data, 1, 1 },
	{ "zangief_spin_last_dir_data", 0x0889ECu, &zangief_spin_last_dir_data_data, 1, 1 },
	{ "zangief_spin_windows", 0x088AB4u, &zangief_spin_windows_data, 1, 1 },
	{ "zangief_reversal_entry_e_table", 0x088BFEu, &zangief_reversal_entry_e_table_data, 2, 1 },
	{ "zangief_spinning_pile_driver_motion_table", 0x088C56u, &zangief_spinning_pile_driver_motion_table_data, 2, 1 },
	{ "zangief_spin_second_dir_data", 0x088CD8u, &zangief_spin_second_dir_data_data, 1, 1 },
	{ "zangief_spinning_pile_driver_motion_2_spinning_pile_driver_first_dir_data", 0x088CD9u, &zangief_spinning_pile_driver_motion_2_spinning_pile_driver_first_dir_data_data, 1, 1 },
	{ "zangief_spin_next_dir_data", 0x088D04u, &zangief_spin_next_dir_data_data, 1, 1 },
	{ "zangief_spinning_pile_driver_motion_6_data", 0x088D36u, &zangief_spinning_pile_driver_motion_6_data_data, 1, 1 },
	{ "zangief_spinning_pile_driver_strength_pick_grab_throw_id", 0x088E1Eu, &zangief_spinning_pile_driver_strength_pick_grab_throw_id_data, 1, 1 },
	{ "zangief_spinning_pile_driver_motion_windows", 0x088ED0u, &zangief_spinning_pile_driver_motion_windows_data, 1, 1 },
	{ "zangief_flying_power_bomb_motion_table", 0x088EFEu, &zangief_flying_power_bomb_motion_table_data, 2, 1 },
	{ "zangief_flying_power_bomb_motion_2_data", 0x088F80u, &zangief_flying_power_bomb_motion_2_data_data, 1, 1 },
	{ "zangief_flying_power_bomb_motion_2_flying_power_bomb_first_dir_data", 0x088F81u, &zangief_flying_power_bomb_motion_2_flying_power_bomb_first_dir_data_data, 1, 1 },
	{ "zangief_flying_power_bomb_motion_4_data", 0x088FACu, &zangief_flying_power_bomb_motion_4_data_data, 1, 1 },
	{ "zangief_flying_power_bomb_motion_6_data", 0x088FDEu, &zangief_flying_power_bomb_motion_6_data_data, 1, 1 },
	{ "zangief_throw_by_strength_flying_power_bomb_strength_data", 0x0890B6u, &zangief_throw_by_strength_flying_power_bomb_strength_data_data, 1, 0 },
	{ "zangief_flying_power_bomb_motion_flying_power_bomb_window", 0x089110u, &zangief_flying_power_bomb_motion_flying_power_bomb_window_data, 1, 1 },
	{ "zangief_input_edge_i_table", 0x08914Eu, &zangief_input_edge_i_table_data, 2, 1 },
	{ "zangief_stand_punch_pick_table", 0x08915Eu, &zangief_stand_punch_pick_table_data, 2, 1 },
	{ "zangief_stand_kick_pick_table", 0x089216u, &zangief_stand_kick_pick_table_data, 2, 1 },
	{ "zangief_input_edge_j_table", 0x0892CEu, &zangief_input_edge_j_table_data, 2, 1 },
	{ "zangief_crouch_punch_pick_table", 0x0892DEu, &zangief_crouch_punch_pick_table_data, 2, 1 },
	{ "zangief_input_edge_k_table", 0x0893E8u, &zangief_input_edge_k_table_data, 2, 1 },
	{ "zangief_jump_punch_pick_table", 0x08940Cu, &zangief_jump_punch_pick_table_data, 2, 1 },
	{ "zangief_jump_kick_pick_table", 0x0894FCu, &zangief_jump_kick_pick_table_data, 2, 1 },
	{ "zangief_normal_state_table", 0x0895F0u, &zangief_normal_state_table_data, 2, 1 },
	{ "zangief_normal_stand_table", 0x089602u, &zangief_normal_stand_table_data, 2, 1 },
	{ "zangief_normal_stand_punch_table", 0x089614u, &zangief_normal_stand_punch_table_data, 2, 1 },
	{ "zangief_normal_plain_table", 0x089630u, &zangief_normal_plain_table_data, 2, 1 },
	{ "zangief_action_anim_set_by_mode_anim_group", 0x089650u, &zangief_action_anim_set_by_mode_anim_group_data, 2, 1 },
	{ "zangief_hold_throw_table", 0x0896E0u, &zangief_hold_throw_table_data, 2, 1 },
	{ "zangief_action_phase_a_punch_action_step_a_start_mash_counter", 0x089722u, &zangief_action_phase_a_punch_action_step_a_start_mash_counter_data, 1, 1 },
	{ "zangief_action_phase_a_punch_action_step_a_start_hold_move_mash_counter", 0x089726u, &zangief_action_phase_a_punch_action_step_a_start_hold_move_mash_counter_data, 1, 1 },
	{ "zangief_action_phase_a_punch_action_step_a_start_hold_timer", 0x08972Au, &zangief_action_phase_a_punch_action_step_a_start_hold_timer_data, 2, 1 },
	{ "zangief_hold_mash_data", 0x089730u, &zangief_hold_mash_data_data, 1, 1 },
	{ "zangief_hold_mash_data_2", 0x089734u, &zangief_hold_mash_data_2_data, 1, 1 },
	{ "zangief_hold_mash_data_3", 0x089738u, &zangief_hold_mash_data_3_data, 1, 1 },
	{ "zangief_hold_mash_data_4", 0x08973Cu, &zangief_hold_mash_data_4_data, 4, 1 },
	{ "zangief_hold_mash_data_5", 0x089748u, &zangief_hold_mash_data_5_data, 1, 1 },
	{ "zangief_action_phase_a_punch_action_step_a_start_pending_damage_class", 0x08974Cu, &zangief_action_phase_a_punch_action_step_a_start_pending_damage_class_data, 1, 1 },
	{ "zangief_action_phase_a_punch_action_step_a_start_anim_group", 0x089750u, &zangief_action_phase_a_punch_action_step_a_start_anim_group_data, 2, 1 },
	{ "zangief_punch_slide_table", 0x089804u, &zangief_punch_slide_table_data, 2, 1 },
	{ "zangief_punch_leap_table", 0x089900u, &zangief_punch_leap_table_data, 2, 1 },
	{ "zangief_normal_stand_kick_table", 0x089A36u, &zangief_normal_stand_kick_table_data, 2, 1 },
	{ "zangief_kick_throw_table", 0x089A52u, &zangief_kick_throw_table_data, 2, 1 },
	{ "zangief_normal_crouch_table", 0x089B64u, &zangief_normal_crouch_table_data, 2, 1 },
	{ "zangief_normal_crouch_punch_table", 0x089B76u, &zangief_normal_crouch_punch_table_data, 2, 1 },
	{ "zangief_normal_crouch_kick_table", 0x089B8Cu, &zangief_normal_crouch_kick_table_data, 2, 1 },
	{ "zangief_normal_jump_table", 0x089B9Eu, &zangief_normal_jump_table_data, 2, 1 },
	{ "zangief_punch_air_throw_table", 0x089BAEu, &zangief_punch_air_throw_table_data, 2, 1 },
	{ "zangief_kick_air_throw_table", 0x089C80u, &zangief_kick_air_throw_table_data, 2, 1 },
	{ "zangief_special_move_state_table", 0x089D50u, &zangief_special_move_state_table_data, 2, 1 },
	{ "zangief_banishing_flat_table", 0x089D68u, &zangief_banishing_flat_table_data, 2, 1 },
	{ "zangief_final_atomic_buster_table", 0x089DB8u, &zangief_final_atomic_buster_table_data, 2, 1 },
	{ "zangief_double_lariat_table", 0x08A016u, &zangief_double_lariat_table_data, 2, 1 },
	{ "zangief_quick_double_lariat_table", 0x08A0ACu, &zangief_quick_double_lariat_table_data, 2, 1 },
	{ "zangief_spinning_pile_driver_table_2", 0x08A142u, &zangief_spinning_pile_driver_table_2_data, 2, 1 },
	{ "zangief_cpu_kick_takeoff_copy_vel_x", 0x08A1A4u, &zangief_cpu_kick_takeoff_copy_vel_x_data, 2, 1 },
	{ "zangief_cpu_kick_takeoff_copy_accel_x", 0x08A1A6u, &zangief_cpu_kick_takeoff_copy_accel_x_data, 2, 1 },
	{ "zangief_cpu_kick_takeoff_copy_vel_y", 0x08A1A8u, &zangief_cpu_kick_takeoff_copy_vel_y_data, 2, 1 },
	{ "zangief_cpu_kick_takeoff_copy_accel_y", 0x08A1AAu, &zangief_cpu_kick_takeoff_copy_accel_y_data, 2, 1 },
	{ "zangief_cpu_normal_e_phase_2_sub_8_data", 0x08A270u, &zangief_cpu_normal_e_phase_2_sub_8_data_data, 1, 1 },
	{ "zangief_cpu_kick_hit_copy_damage_variance_row", 0x08A274u, &zangief_cpu_kick_hit_copy_damage_variance_row_data, 1, 1 },
	{ "zangief_cpu_kick_hit_copy_damage_variance_row_hurt", 0x08A275u, &zangief_cpu_kick_hit_copy_damage_variance_row_hurt_data, 1, 1 },
	{ "zangief_punch_throw_check_table", 0x08A2EEu, &zangief_punch_throw_check_table_data, 2, 1 },
	{ "zangief_spinning_pile_driver_table", 0x08A3A4u, &zangief_spinning_pile_driver_table_data, 2, 1 },
	{ "zangief_spinning_pile_driver_start_data", 0x08A3C8u, &zangief_spinning_pile_driver_start_data_data, 1, 1 },
	{ "zangief_flying_power_bomb_table", 0x08A404u, &zangief_flying_power_bomb_table_data, 2, 1 },
	{ "zangief_flying_power_bomb_move_state_99_0_table", 0x08A416u, &zangief_flying_power_bomb_move_state_99_0_table_data, 2, 1 },
	{ "zangief_flying_power_bomb_by_grab_table", 0x08A5B6u, &zangief_flying_power_bomb_by_grab_table_data, 2, 1 },
	{ "zangief_flying_power_bomb_strength_0_start_c_flying_power_bomb_timer", 0x08A60Au, &zangief_flying_power_bomb_strength_0_start_c_flying_power_bomb_timer_data, 1, 1 },
	{ "zangief_flying_power_bomb_strength_0_start_c_vel_x", 0x08A60Eu, &zangief_flying_power_bomb_strength_0_start_c_vel_x_data, 2, 1 },
	{ "zangief_flying_power_bomb_strength_0_start_c_accel_x", 0x08A610u, &zangief_flying_power_bomb_strength_0_start_c_accel_x_data, 2, 1 },
	{ "zangief_flying_power_bomb_strength_0_start_c_flying_power_bomb_reach", 0x08A61Au, &zangief_flying_power_bomb_strength_0_start_c_flying_power_bomb_reach_data, 2, 1 },
	{ "zangief_flying_power_bomb_move_state_99_0_sub_2_b_data", 0x08A620u, &zangief_flying_power_bomb_move_state_99_0_sub_2_b_data_data, 1, 1 },
	{ "zangief_flying_power_bomb_by_grab_table_2", 0x08A6F2u, &zangief_flying_power_bomb_by_grab_table_2_data, 2, 1 },
	{ "zangief_atomic_suplex_grab_flying_power_bomb_strength_data", 0x08A75Eu, &zangief_atomic_suplex_grab_flying_power_bomb_strength_data_data, 1, 1 },
	{ "zangief_flying_power_bomb_strength_0_takeoff_vel_x", 0x08A7D4u, &zangief_flying_power_bomb_strength_0_takeoff_vel_x_data, 2, 1 },
	{ "zangief_flying_power_bomb_strength_0_takeoff_accel_x", 0x08A7D6u, &zangief_flying_power_bomb_strength_0_takeoff_accel_x_data, 2, 1 },
	{ "zangief_flying_power_bomb_strength_0_takeoff_vel_y", 0x08A7D8u, &zangief_flying_power_bomb_strength_0_takeoff_vel_y_data, 2, 1 },
	{ "zangief_flying_power_bomb_strength_0_takeoff_accel_y", 0x08A7DAu, &zangief_flying_power_bomb_strength_0_takeoff_accel_y_data, 2, 1 },
	{ "zangief_flying_power_bomb_move_state_99_0_sub_e_data", 0x08A8D6u, &zangief_flying_power_bomb_move_state_99_0_sub_e_data_data, 1, 1 },
	{ "zangief_atomic_suplex_slam_damage_variance_row_hurt", 0x08A8D7u, &zangief_atomic_suplex_slam_damage_variance_row_hurt_data, 1, 1 },
	{ "zangief_atomic_suplex_slam_data_2", 0x08A8DCu, &zangief_atomic_suplex_slam_data_2_data, 1, 1 },
	{ "zangief_substate5_g_table", 0x08A986u, &zangief_substate5_g_table_data, 2, 1 },
	{ "zangief_win_pose_final_table", 0x08AA40u, &zangief_win_pose_final_table_data, 2, 1 },
	{ "dhalsim_reversal_entry_e_table", 0x08AD92u, &dhalsim_reversal_entry_e_table_data, 2, 1 },
	{ "dhalsim_yoga_teleport_motion_table", 0x08ADAAu, &dhalsim_yoga_teleport_motion_table_data, 2, 1 },
	{ "dhalsim_rng_pick_windows", 0x08AEFAu, &dhalsim_rng_pick_windows_data, 1, 1 },
	{ "dhalsim_yoga_blast_motion_table", 0x08AF78u, &dhalsim_yoga_blast_motion_table_data, 2, 1 },
	{ "dhalsim_yoga_blast_strength_pick_data", 0x08B0A4u, &dhalsim_yoga_blast_strength_pick_data_data, 2, 1 },
	{ "dhalsim_move_9a_windows", 0x08B0BAu, &dhalsim_move_9a_windows_data, 1, 1 },
	{ "dhalsim_yoga_flame_motion_table", 0x08B118u, &dhalsim_yoga_flame_motion_table_data, 2, 1 },
	{ "dhalsim_yoga_flame_strength_pick_data", 0x08B244u, &dhalsim_yoga_flame_strength_pick_data_data, 2, 1 },
	{ "dhalsim_move_84_data", 0x08B25Au, &dhalsim_move_84_data_data, 1, 1 },
	{ "dhalsim_yoga_inferno_motion_table", 0x08B2BEu, &dhalsim_yoga_inferno_motion_table_data, 2, 1 },
	{ "dhalsim_motion_windows", 0x08B48Cu, &dhalsim_motion_windows_data, 1, 1 },
	{ "dhalsim_motion_driver_table", 0x08B4E2u, &dhalsim_motion_driver_table_data, 2, 1 },
	{ "dhalsim_yoga_fire_strength_pick_data", 0x08B5D2u, &dhalsim_yoga_fire_strength_pick_data_data, 2, 1 },
	{ "dhalsim_motion_cs_windows", 0x08B5E8u, &dhalsim_motion_cs_windows_data, 1, 1 },
	{ "dhalsim_input_edge_i_table", 0x08B65Au, &dhalsim_input_edge_i_table_data, 2, 1 },
	{ "dhalsim_stand_punch_pick_table", 0x08B66Au, &dhalsim_stand_punch_pick_table_data, 2, 1 },
	{ "dhalsim_stand_kick_pick_table", 0x08B6F8u, &dhalsim_stand_kick_pick_table_data, 2, 1 },
	{ "dhalsim_input_edge_j_table", 0x08B766u, &dhalsim_input_edge_j_table_data, 2, 1 },
	{ "dhalsim_crouch_punch_pick_table", 0x08B776u, &dhalsim_crouch_punch_pick_table_data, 2, 1 },
	{ "dhalsim_crouch_kick_pick_table", 0x08B7D0u, &dhalsim_crouch_kick_pick_table_data, 2, 1 },
	{ "dhalsim_input_edge_k_table", 0x08B836u, &dhalsim_input_edge_k_table_data, 2, 1 },
	{ "dhalsim_normal_state_table", 0x08B8DCu, &dhalsim_normal_state_table_data, 2, 1 },
	{ "dhalsim_normal_stand_table", 0x08B8EEu, &dhalsim_normal_stand_table_data, 2, 1 },
	{ "dhalsim_normal_stand_punch_table", 0x08B900u, &dhalsim_normal_stand_punch_table_data, 2, 1 },
	{ "dhalsim_action_phase_a_punch_action_step_0_table", 0x08B91Cu, &dhalsim_action_phase_a_punch_action_step_0_table_data, 2, 1 },
	{ "action_anim_set_by_mode_c_data", 0x08B93Eu, &action_anim_set_by_mode_c_data_data, 2, 1 },
	{ "dhalsim_action_phase_a_punch_action_step_c_table", 0x08B960u, &dhalsim_action_phase_a_punch_action_step_c_table_data, 2, 1 },
	{ "dhalsim_action_phase_a_punch_action_step_e_table", 0x08B9F6u, &dhalsim_action_phase_a_punch_action_step_e_table_data, 2, 1 },
	{ "dhalsim_normal_stand_kick_table", 0x08BA84u, &dhalsim_normal_stand_kick_table_data, 2, 1 },
	{ "dhalsim_normal_crouch_table", 0x08BA9Cu, &dhalsim_normal_crouch_table_data, 2, 1 },
	{ "dhalsim_normal_crouch_punch_table", 0x08BAAEu, &dhalsim_normal_crouch_punch_table_data, 2, 1 },
	{ "dhalsim_normal_crouch_kick_table", 0x08BAC8u, &dhalsim_normal_crouch_kick_table_data, 2, 1 },
	{ "dhalsim_action_phase_b_kick_action_step_2_table", 0x08BAE0u, &dhalsim_action_phase_b_kick_action_step_2_table_data, 2, 1 },
	{ "dhalsim_slide_start_data", 0x08BB1Cu, &dhalsim_slide_start_data_data, 2, 1 },
	{ "dhalsim_drill_table", 0x08BB80u, &dhalsim_drill_table_data, 2, 1 },
	{ "dhalsim_drill_start_data", 0x08BBC0u, &dhalsim_drill_start_data_data, 1, 1 },
	{ "dhalsim_substate5_g_table", 0x08BC16u, &dhalsim_substate5_g_table_data, 2, 1 },
	{ "dhalsim_special_move_state_table", 0x08BCECu, &dhalsim_special_move_state_table_data, 2, 1 },
	{ "dhalsim_yoga_blast_table", 0x08BD02u, &dhalsim_yoga_blast_table_data, 2, 1 },
	{ "dhalsim_yoga_teleport_table", 0x08BDD0u, &dhalsim_yoga_teleport_table_data, 2, 1 },
	{ "dhalsim_offset_pick_data", 0x08BE7Au, &dhalsim_offset_pick_data_data, 2, 1 },
	{ "dhalsim_yoga_fire_table", 0x08BEF0u, &dhalsim_yoga_fire_table_data, 2, 1 },
	{ "dhalsim_yoga_flame_table", 0x08BFC4u, &dhalsim_yoga_flame_table_data, 2, 1 },
	{ "dhalsim_yoga_inferno_table", 0x08C08Eu, &dhalsim_yoga_inferno_table_data, 2, 1 },
	{ "dictator_knee_press_nightmare_motion_table", 0x08C1C8u, &dictator_knee_press_nightmare_motion_table_data, 2, 1 },
	{ "dictator_charge_windows", 0x08C2E0u, &dictator_charge_windows_data, 1, 1 },
	{ "dictator_devil_reverse_motion_table", 0x08C33Eu, &dictator_devil_reverse_motion_table_data, 2, 1 },
	{ "dictator_move_ac_windows", 0x08C39Eu, &dictator_move_ac_windows_data, 1, 1 },
	{ "dictator_devil_reverse_strength_pick_data", 0x08C474u, &dictator_devil_reverse_strength_pick_data_data, 2, 1 },
	{ "dictator_psycho_crusher_motion_table", 0x08C4C6u, &dictator_psycho_crusher_motion_table_data, 2, 1 },
	{ "dictator_psycho_crusher_motion_window_seed_random_data", 0x08C516u, &dictator_psycho_crusher_motion_window_seed_random_data_data, 1, 1 },
	{ "dictator_double_knee_press_motion_table", 0x08C634u, &dictator_double_knee_press_motion_table_data, 2, 1 },
	{ "dictator_double_knee_press_motion_windows", 0x08C684u, &dictator_double_knee_press_motion_windows_data, 1, 1 },
	{ "dictator_head_stomp_motion_table", 0x08C7A2u, &dictator_head_stomp_motion_table_data, 2, 1 },
	{ "dictator_charge_d_release_head_stomp_motion_window", 0x08C7F4u, &dictator_charge_d_release_head_stomp_motion_window_data, 1, 1 },
	{ "dictator_reversal_entry_e_table", 0x08C932u, &dictator_reversal_entry_e_table_data, 2, 1 },
	{ "dictator_input_edge_i_table", 0x08C95Au, &dictator_input_edge_i_table_data, 2, 1 },
	{ "dictator_stand_punch_pick_table", 0x08C96Au, &dictator_stand_punch_pick_table_data, 2, 1 },
	{ "dictator_stand_kick_pick_table", 0x08CA4Eu, &dictator_stand_kick_pick_table_data, 2, 1 },
	{ "dictator_normal_state_table", 0x08CBB6u, &dictator_normal_state_table_data, 2, 1 },
	{ "dictator_normal_jump_table", 0x08CBC8u, &dictator_normal_jump_table_data, 2, 1 },
	{ "dictator_normal_stand_table", 0x08CC22u, &dictator_normal_stand_table_data, 2, 1 },
	{ "dictator_normal_start_table", 0x08CC3Eu, &dictator_normal_start_table_data, 2, 1 },
	{ "dictator_throw_step_table", 0x08CD04u, &dictator_throw_step_table_data, 2, 1 },
	{ "dictator_slide_table", 0x08CDA8u, &dictator_slide_table_data, 2, 1 },
	{ "slide_move_launch_vel_x", 0x08CDF4u, &slide_move_launch_vel_x_data, 2, 1 },
	{ "slide_move_launch_accel_x", 0x08CDF6u, &slide_move_launch_accel_x_data, 2, 1 },
	{ "dictator_special_move_state_table", 0x08CE44u, &dictator_special_move_state_table_data, 2, 1 },
	{ "dictator_knee_press_nightmare_table", 0x08CE6Eu, &dictator_knee_press_nightmare_table_data, 2, 1 },
	{ "dictator_devil_reverse_table", 0x08CFAEu, &dictator_devil_reverse_table_data, 2, 1 },
	{ "dictator_psycho_crusher_table", 0x08D2A2u, &dictator_psycho_crusher_table_data, 2, 1 },
	{ "dictator_psycho_crusher_start_data", 0x08D2D4u, &dictator_psycho_crusher_start_data_data, 2, 1 },
	{ "dictator_psycho_crusher_windup_vel_x", 0x08D34Au, &dictator_psycho_crusher_windup_vel_x_data, 2, 1 },
	{ "dictator_psycho_crusher_windup_psycho_crusher_distance", 0x08D34Cu, &dictator_psycho_crusher_windup_psycho_crusher_distance_data, 2, 1 },
	{ "dictator_psycho_crusher_windup_psycho_crusher_frames", 0x08D356u, &dictator_psycho_crusher_windup_psycho_crusher_frames_data, 2, 1 },
	{ "dictator_double_knee_press_table", 0x08D40Cu, &dictator_double_knee_press_table_data, 2, 1 },
	{ "dictator_double_knee_press_launch_vel_x", 0x08D470u, &dictator_double_knee_press_launch_vel_x_data, 2, 1 },
	{ "dictator_double_knee_press_launch_accel_x", 0x08D472u, &dictator_double_knee_press_launch_accel_x_data, 2, 1 },
	{ "dictator_double_knee_press_launch_vel_y", 0x08D474u, &dictator_double_knee_press_launch_vel_y_data, 2, 1 },
	{ "dictator_double_knee_press_launch_accel_y", 0x08D476u, &dictator_double_knee_press_launch_accel_y_data, 2, 1 },
	{ "dictator_head_stomp_table", 0x08D4CEu, &dictator_head_stomp_table_data, 2, 1 },
	{ "dictator_head_stomp_follow_up_table", 0x08D7CEu, &dictator_head_stomp_follow_up_table_data, 2, 1 },
	{ "dictator_head_stomp_glide_table", 0x08D836u, &dictator_head_stomp_glide_table_data, 2, 1 },
	{ "sagat_tiger_genocide_motion_table", 0x08D9BEu, &sagat_tiger_genocide_motion_table_data, 2, 1 },
	{ "sagat_motion_9e_windows", 0x08DB00u, &sagat_motion_9e_windows_data, 1, 1 },
	{ "sagat_reversal_entry_e_table", 0x08DB54u, &sagat_reversal_entry_e_table_data, 2, 1 },
	{ "sagat_tiger_knee_motion_table", 0x08DB6Cu, &sagat_tiger_knee_motion_table_data, 2, 1 },
	{ "sagat_tiger_knee_strength_pick_data", 0x08DC56u, &sagat_tiger_knee_strength_pick_data_data, 2, 1 },
	{ "sagat_move_windows", 0x08DC6Cu, &sagat_move_windows_data, 1, 1 },
	{ "sagat_tiger_uppercut_motion_table", 0x08DCCAu, &sagat_tiger_uppercut_motion_table_data, 2, 1 },
	{ "sagat_tiger_uppercut_strength_pick_data", 0x08DDAEu, &sagat_tiger_uppercut_strength_pick_data_data, 2, 1 },
	{ "sagat_tiger_uppercut_motion_windows", 0x08DDC4u, &sagat_tiger_uppercut_motion_windows_data, 1, 1 },
	{ "sagat_tiger_shot_motion_table", 0x08DE22u, &sagat_tiger_shot_motion_table_data, 2, 1 },
	{ "sagat_strength_pick_data", 0x08DF12u, &sagat_strength_pick_data_data, 2, 1 },
	{ "sagat_move_88_move_state_windows", 0x08DF28u, &sagat_move_88_move_state_windows_data, 1, 1 },
	{ "sagat_motion_driver_table", 0x08DF86u, &sagat_motion_driver_table_data, 2, 1 },
	{ "sagat_tiger_knee_strength_pick_4_data", 0x08E076u, &sagat_tiger_knee_strength_pick_4_data_data, 2, 1 },
	{ "sagat_motion_8c_windows", 0x08E08Cu, &sagat_motion_8c_windows_data, 1, 1 },
	{ "sagat_input_edge_i_table", 0x08E0FAu, &sagat_input_edge_i_table_data, 2, 1 },
	{ "sagat_punch_pick_table", 0x08E10Au, &sagat_punch_pick_table_data, 2, 1 },
	{ "sagat_normal_state_table", 0x08E248u, &sagat_normal_state_table_data, 2, 1 },
	{ "sagat_normal_stand_table", 0x08E25Au, &sagat_normal_stand_table_data, 2, 1 },
	{ "sagat_normal_run_table", 0x08E274u, &sagat_normal_run_table_data, 2, 1 },
	{ "sagat_throw_step_table", 0x08E33Au, &sagat_throw_step_table_data, 2, 1 },
	{ "sagat_normal_crouch_table", 0x08E3AEu, &sagat_normal_crouch_table_data, 2, 1 },
	{ "sagat_special_move_state_table", 0x08E3CCu, &sagat_special_move_state_table_data, 2, 1 },
	{ "sagat_tiger_genocide_table", 0x08E3E2u, &sagat_tiger_genocide_table_data, 2, 1 },
	{ "sagat_tiger_knee_table", 0x08E5B0u, &sagat_tiger_knee_table_data, 2, 1 },
	{ "sagat_tiger_knee_start_data", 0x08E5BCu, &sagat_tiger_knee_start_data_data, 2, 1 },
	{ "sagat_tiger_knee_start_accel_x", 0x08E5BEu, &sagat_tiger_knee_start_accel_x_data, 2, 1 },
	{ "sagat_tiger_knee_start_vel_y", 0x08E5C0u, &sagat_tiger_knee_start_vel_y_data, 2, 1 },
	{ "sagat_tiger_knee_start_accel_y", 0x08E5C2u, &sagat_tiger_knee_start_accel_y_data, 2, 1 },
	{ "sagat_tiger_shot_table", 0x08E738u, &sagat_tiger_shot_table_data, 2, 1 },
	{ "sagat_tiger_uppercut_table", 0x08E806u, &sagat_tiger_uppercut_table_data, 2, 1 },
	{ "sagat_tiger_uppercut_start_data", 0x08E880u, &sagat_tiger_uppercut_start_data_data, 2, 0 },
	{ "sagat_tiger_uppercut_start_accel_x", 0x08E882u, &sagat_tiger_uppercut_start_accel_x_data, 2, 0 },
	{ "sagat_tiger_uppercut_start_vel_y", 0x08E884u, &sagat_tiger_uppercut_start_vel_y_data, 2, 0 },
	{ "sagat_tiger_uppercut_start_accel_y", 0x08E886u, &sagat_tiger_uppercut_start_accel_y_data, 2, 0 },
	{ "boxer_dash_ground_upper_motion_table", 0x08E980u, &boxer_dash_ground_upper_motion_table_data, 2, 1 },
	{ "boxer_dash_ground_upper_motion_windows", 0x08E9D0u, &boxer_dash_ground_upper_motion_windows_data, 1, 1 },
	{ "boxer_dash_ground_straight_motion_table", 0x08EADCu, &boxer_dash_ground_straight_motion_table_data, 2, 1 },
	{ "boxer_move_d6_windows", 0x08EB2Cu, &boxer_move_d6_windows_data, 1, 1 },
	{ "boxer_crazy_buffalo_motion_table", 0x08EC46u, &boxer_crazy_buffalo_motion_table_data, 2, 1 },
	{ "boxer_charge_windows", 0x08ECA2u, &boxer_charge_windows_data, 1, 1 },
	{ "boxer_buffalo_headbutt_motion_table", 0x08EDAEu, &boxer_buffalo_headbutt_motion_table_data, 2, 1 },
	{ "boxer_move_c0_windows", 0x08EE0Eu, &boxer_move_c0_windows_data, 1, 1 },
	{ "boxer_dash_straight_motion_table", 0x08EF1Cu, &boxer_dash_straight_motion_table_data, 2, 1 },
	{ "boxer_dash_straight_motion_window_seed_random_data", 0x08EF6Cu, &boxer_dash_straight_motion_window_seed_random_data_data, 1, 1 },
	{ "boxer_charge_command_step_table", 0x08F078u, &boxer_charge_command_step_table_data, 2, 1 },
	{ "boxer_dash_upper_motion_windows", 0x08F0C8u, &boxer_dash_upper_motion_windows_data, 1, 1 },
	{ "boxer_turn_punch_motion_table", 0x08F1DAu, &boxer_turn_punch_motion_table_data, 2, 1 },
	{ "boxer_motion_driver_table", 0x08F2DCu, &boxer_motion_driver_table_data, 2, 1 },
	{ "boxer_special_commit_87_2_data", 0x08F3CEu, &boxer_special_commit_87_2_data_data, 1, 1 },
	{ "boxer_reversal_check_table", 0x08F408u, &boxer_reversal_check_table_data, 2, 1 },
	{ "boxer_input_edge_i_table", 0x08F47Eu, &boxer_input_edge_i_table_data, 2, 1 },
	{ "boxer_attack_check_i_anim_sel_table", 0x08F52Au, &boxer_attack_check_i_anim_sel_table_data, 2, 1 },
	{ "boxer_normal_step_alt_table", 0x08F666u, &boxer_normal_step_alt_table_data, 2, 1 },
	{ "boxer_normal_plain_table", 0x08F6D4u, &boxer_normal_plain_table_data, 2, 1 },
	{ "boxer_throw_step_table", 0x08F77Eu, &boxer_throw_step_table_data, 2, 1 },
	{ "boxer_special_move_state_table", 0x08F834u, &boxer_special_move_state_table_data, 2, 1 },
	{ "boxer_dash_ground_table", 0x08F84Eu, &boxer_dash_ground_table_data, 2, 1 },
	{ "boxer_dash_ground_straight_start_vel_x", 0x08F8D6u, &boxer_dash_ground_straight_start_vel_x_data, 2, 1 },
	{ "boxer_dash_ground_straight_start_dash_ground_range", 0x08F8DCu, &boxer_dash_ground_straight_start_dash_ground_range_data, 2, 1 },
	{ "boxer_dash_ground_straight_start_dash_ground_start_x", 0x08F8E2u, &boxer_dash_ground_straight_start_dash_ground_start_x_data, 2, 1 },
	{ "boxer_slide_start_accel_x", 0x08F974u, &boxer_slide_start_accel_x_data, 2, 1 },
	{ "boxer_crazy_buffalo_table", 0x08F9F4u, &boxer_crazy_buffalo_table_data, 2, 1 },
	{ "boxer_move_crazy_buffalo_start_vel_x", 0x08FBF0u, &boxer_move_crazy_buffalo_start_vel_x_data, 2, 1 },
	{ "boxer_move_crazy_buffalo_start_crazy_buffalo_accel", 0x08FBF2u, &boxer_move_crazy_buffalo_start_crazy_buffalo_accel_data, 2, 1 },
	{ "boxer_move_crazy_buffalo_start_crazy_buffalo_range", 0x08FBF4u, &boxer_move_crazy_buffalo_start_crazy_buffalo_range_data, 2, 1 },
	{ "boxer_buffalo_headbutt_table", 0x08FC7Cu, &boxer_buffalo_headbutt_table_data, 2, 1 },
	{ "boxer_buffalo_headbutt_start_vel_x", 0x08FCC2u, &boxer_buffalo_headbutt_start_vel_x_data, 2, 1 },
	{ "boxer_buffalo_headbutt_start_vel_y", 0x08FCC4u, &boxer_buffalo_headbutt_start_vel_y_data, 2, 1 },
	{ "boxer_buffalo_headbutt_start_accel_x", 0x08FCC6u, &boxer_buffalo_headbutt_start_accel_x_data, 2, 1 },
	{ "boxer_buffalo_headbutt_start_accel_y", 0x08FCC8u, &boxer_buffalo_headbutt_start_accel_y_data, 2, 1 },
	{ "boxer_dash_table", 0x08FD7Au, &boxer_dash_table_data, 2, 1 },
	{ "boxer_dash_straight_start_vel_x", 0x08FDF6u, &boxer_dash_straight_start_vel_x_data, 2, 1 },
	{ "boxer_dash_straight_start_dash_straight_range", 0x08FDFCu, &boxer_dash_straight_start_dash_straight_range_data, 2, 1 },
	{ "boxer_dash_straight_dash_accel_x", 0x08FE6Eu, &boxer_dash_straight_dash_accel_x_data, 2, 1 },
	{ "boxer_turn_punch_table", 0x08FEAAu, &boxer_turn_punch_table_data, 2, 1 },
	{ "boxer_turn_punch_sub_windows", 0x08FEFEu, &boxer_turn_punch_sub_windows_data, 1, 1 },
	{ "boxer_turn_punch_hold_vel_x", 0x08FF78u, &boxer_turn_punch_hold_vel_x_data, 2, 1 },
	{ "boxer_turn_punch_hold_accel_x", 0x08FF7Au, &boxer_turn_punch_hold_accel_x_data, 2, 1 },
	{ "claw_motion_driver_table", 0x090016u, &claw_motion_driver_table_data, 2, 1 },
	{ "claw_motion_windows", 0x09007Eu, &claw_motion_windows_data, 1, 1 },
	{ "claw_strength_pick_data", 0x090142u, &claw_strength_pick_data_data, 2, 1 },
	{ "claw_rolling_izuna_drop_motion_table", 0x090196u, &claw_rolling_izuna_drop_motion_table_data, 2, 1 },
	{ "claw_charge_windows", 0x090212u, &claw_charge_windows_data, 1, 1 },
	{ "claw_move_dispatch_88_table", 0x090320u, &claw_move_dispatch_88_table_data, 2, 1 },
	{ "claw_move_88_move_state_windows", 0x090380u, &claw_move_88_move_state_windows_data, 1, 1 },
	{ "claw_strength_pick_3_data", 0x09043Au, &claw_strength_pick_3_data_data, 2, 1 },
	{ "claw_move_dispatch_8c_table", 0x090550u, &claw_move_dispatch_8c_table_data, 2, 1 },
	{ "claw_move_8c_windows", 0x0905B0u, &claw_move_8c_windows_data, 1, 1 },
	{ "claw_charge_ready_8d_data", 0x09066Au, &claw_charge_ready_8d_data_data, 2, 1 },
	{ "claw_move_dispatch_90_table", 0x0906B2u, &claw_move_dispatch_90_table_data, 2, 1 },
	{ "claw_move_windows", 0x090712u, &claw_move_windows_data, 1, 1 },
	{ "claw_strength_pick_4_data", 0x0907D6u, &claw_strength_pick_4_data_data, 2, 1 },
	{ "claw_reversal_entry_e_table", 0x090840u, &claw_reversal_entry_e_table_data, 2, 1 },
	{ "claw_input_edge_i_table", 0x09086Cu, &claw_input_edge_i_table_data, 2, 1 },
	{ "claw_stand_punch_pick_table", 0x09087Cu, &claw_stand_punch_pick_table_data, 2, 1 },
	{ "claw_stand_kick_pick_table", 0x090940u, &claw_stand_kick_pick_table_data, 2, 1 },
	{ "claw_normal_state_table", 0x090AA0u, &claw_normal_state_table_data, 2, 1 },
	{ "claw_normal_stand_table", 0x090AB4u, &claw_normal_stand_table_data, 2, 1 },
	{ "claw_normal_start_table", 0x090AD0u, &claw_normal_start_table_data, 2, 1 },
	{ "claw_throw_step_table", 0x090B96u, &claw_throw_step_table_data, 2, 1 },
	{ "claw_normal_crouch_table", 0x090C1Au, &claw_normal_crouch_table_data, 2, 1 },
	{ "claw_normal_crouch_table_2", 0x090C2Eu, &claw_normal_crouch_table_2_data, 2, 1 },
	{ "claw_crouch_slide_table", 0x090C40u, &claw_crouch_slide_table_data, 2, 1 },
	{ "claw_air_throw_table", 0x090CDCu, &claw_air_throw_table_data, 2, 1 },
	{ "claw_special_move_state_table", 0x090D6Cu, &claw_special_move_state_table_data, 2, 1 },
	{ "claw_scarlet_terror_table", 0x090D86u, &claw_scarlet_terror_table_data, 2, 1 },
	{ "claw_scarlet_terror_takeoff_vel_x", 0x090DECu, &claw_scarlet_terror_takeoff_vel_x_data, 2, 1 },
	{ "claw_scarlet_terror_takeoff_accel_x", 0x090DEEu, &claw_scarlet_terror_takeoff_accel_x_data, 2, 1 },
	{ "claw_scarlet_terror_takeoff_vel_y", 0x090DF0u, &claw_scarlet_terror_takeoff_vel_y_data, 2, 1 },
	{ "claw_scarlet_terror_takeoff_accel_y", 0x090DF2u, &claw_scarlet_terror_takeoff_accel_y_data, 2, 1 },
	{ "claw_rolling_crystal_flash_table", 0x090E50u, &claw_rolling_crystal_flash_table_data, 2, 1 },
	{ "claw_flying_barcelona_attack_table", 0x090EF6u, &claw_flying_barcelona_attack_table_data, 2, 1 },
	{ "claw_cpu_barcelona_jump_table", 0x090F0Au, &claw_cpu_barcelona_jump_table_data, 2, 1 },
	{ "claw_barcelona_flight_table", 0x091028u, &claw_barcelona_flight_table_data, 2, 1 },
	{ "claw_izuna_drop_table", 0x091232u, &claw_izuna_drop_table_data, 2, 1 },
	{ "claw_flying_barcelona_izuna_drop_phase_table", 0x091372u, &claw_flying_barcelona_izuna_drop_phase_table_data, 2, 1 },
	{ "claw_sky_high_claw_table", 0x0916FEu, &claw_sky_high_claw_table_data, 2, 1 },
	{ "claw_cpu_sky_high_claw_dive_table", 0x09170Eu, &claw_cpu_sky_high_claw_dive_table_data, 2, 1 },
	{ "claw_sky_high_claw_sub_2_state_variant_0_data", 0x09175Cu, &claw_sky_high_claw_sub_2_state_variant_0_data_data, 2, 1 },
	{ "claw_sky_high_claw_launch_vel_y", 0x09175Eu, &claw_sky_high_claw_launch_vel_y_data, 2, 1 },
	{ "claw_sky_high_claw_launch_accel_x", 0x091760u, &claw_sky_high_claw_launch_accel_x_data, 2, 1 },
	{ "claw_sky_high_claw_launch_accel_y", 0x091762u, &claw_sky_high_claw_launch_accel_y_data, 2, 1 },
	{ "claw_sky_high_claw_flight_data", 0x091774u, &claw_sky_high_claw_flight_data_data, 2, 1 },
	{ "claw_back_flip_punches_table", 0x0918ECu, &claw_back_flip_punches_table_data, 2, 1 },
	{ "claw_back_flip_kicks_table", 0x0919DAu, &claw_back_flip_kicks_table_data, 2, 1 },
	{ "cammy_reversal_entry_e_table", 0x091AC8u, &cammy_reversal_entry_e_table_data, 2, 1 },
	{ "cammy_hooligan_combination_motion_table", 0x091AE0u, &cammy_hooligan_combination_motion_table_data, 2, 1 },
	{ "cammy_hooligan_combination_strength_pick_data", 0x091BC4u, &cammy_hooligan_combination_strength_pick_data_data, 2, 1 },
	{ "cammy_move_a9_windows", 0x091C18u, &cammy_move_a9_windows_data, 1, 1 },
	{ "cammy_spin_drive_smasher_motion_table", 0x091C4Cu, &cammy_spin_drive_smasher_motion_table_data, 2, 1 },
	{ "cammy_motion_a6_windows", 0x091D9Au, &cammy_motion_a6_windows_data, 1, 1 },
	{ "cammy_cannon_spike_motion_table", 0x091DC8u, &cammy_cannon_spike_motion_table_data, 2, 1 },
	{ "cammy_cannon_spike_strength_pick_data", 0x091EB2u, &cammy_cannon_spike_strength_pick_data_data, 2, 1 },
	{ "cammy_move_windows", 0x091EC8u, &cammy_move_windows_data, 1, 1 },
	{ "cammy_spiral_arrow_motion_table", 0x091F2Cu, &cammy_spiral_arrow_motion_table_data, 2, 1 },
	{ "cammy_strength_pick_data", 0x09201Cu, &cammy_strength_pick_data_data, 2, 1 },
	{ "cammy_spiral_arrow_motion_spiral_arrow_motion_window", 0x092032u, &cammy_spiral_arrow_motion_spiral_arrow_motion_window_data, 1, 1 },
	{ "cammy_motion_driver_table", 0x092096u, &cammy_motion_driver_table_data, 2, 1 },
	{ "cammy_spinning_knuckle_strength_pick_data", 0x092180u, &cammy_spinning_knuckle_strength_pick_data_data, 2, 1 },
	{ "cammy_motion_a2_windows", 0x092196u, &cammy_motion_a2_windows_data, 1, 1 },
	{ "cammy_input_edge_i_table", 0x09220Au, &cammy_input_edge_i_table_data, 2, 1 },
	{ "cammy_stand_punch_pick_table", 0x09221Au, &cammy_stand_punch_pick_table_data, 2, 1 },
	{ "cammy_stand_kick_pick_table", 0x09230Au, &cammy_stand_kick_pick_table_data, 2, 1 },
	{ "cammy_input_edge_k_table", 0x092484u, &cammy_input_edge_k_table_data, 2, 1 },
	{ "cammy_jump_normal_pick_table", 0x0924A4u, &cammy_jump_normal_pick_table_data, 2, 1 },
	{ "cammy_attack_check_k_kick_table", 0x092552u, &cammy_attack_check_k_kick_table_data, 2, 1 },
	{ "cammy_normal_state_table", 0x092620u, &cammy_normal_state_table_data, 2, 1 },
	{ "cammy_normal_stand_table", 0x092632u, &cammy_normal_stand_table_data, 2, 1 },
	{ "cammy_normal_stand_punch_table", 0x092644u, &cammy_normal_stand_punch_table_data, 2, 1 },
	{ "cammy_normal_step_table", 0x092660u, &cammy_normal_step_table_data, 2, 1 },
	{ "cammy_normal_crouch_table", 0x09267Cu, &cammy_normal_crouch_table_data, 2, 1 },
	{ "cammy_air_throw_table", 0x09268Eu, &cammy_air_throw_table_data, 2, 1 },
	{ "cammy_normal_plain_table", 0x09269Eu, &cammy_normal_plain_table_data, 2, 1 },
	{ "cammy_normal_action_step_phase_animation_start_b_normal_anim_group", 0x0926C4u, &cammy_normal_action_step_phase_animation_start_b_normal_anim_group_data, 2, 1 },
	{ "cammy_punch_throw_table", 0x0928E2u, &cammy_punch_throw_table_data, 2, 1 },
	{ "cammy_kick_throw_table", 0x0929ACu, &cammy_kick_throw_table_data, 2, 1 },
	{ "cammy_air_punch_throw_table", 0x092AF4u, &cammy_air_punch_throw_table_data, 2, 1 },
	{ "cammy_air_kick_throw_table", 0x092BB0u, &cammy_air_kick_throw_table_data, 2, 1 },
	{ "cammy_special_move_state_table", 0x092CECu, &cammy_special_move_state_table_data, 2, 1 },
	{ "cammy_hooligan_combination_table", 0x092D02u, &cammy_hooligan_combination_table_data, 2, 1 },
	{ "cammy_hooligan_combination_start_data", 0x092D3Eu, &cammy_hooligan_combination_start_data_data, 2, 0 },
	{ "cammy_hooligan_combination_sub_2_data", 0x092DA2u, &cammy_hooligan_combination_sub_2_data_data, 2, 1 },
	{ "cammy_hooligan_combination_takeoff_accel_x", 0x092DA4u, &cammy_hooligan_combination_takeoff_accel_x_data, 2, 1 },
	{ "cammy_hooligan_combination_takeoff_vel_y", 0x092DA6u, &cammy_hooligan_combination_takeoff_vel_y_data, 2, 1 },
	{ "cammy_hooligan_combination_takeoff_accel_y", 0x092DA8u, &cammy_hooligan_combination_takeoff_accel_y_data, 2, 1 },
	{ "cammy_hooligan_combination_grab_table", 0x092E6Cu, &cammy_hooligan_combination_grab_table_data, 2, 1 },
	{ "cammy_hooligan_combination_air_grab_table", 0x092FA2u, &cammy_hooligan_combination_air_grab_table_data, 2, 1 },
	{ "cammy_hooligan_combination_slide_phase_table", 0x0930C0u, &cammy_hooligan_combination_slide_phase_table_data, 2, 1 },
	{ "cammy_hooligan_combination_sub_c_state_variant_0_data", 0x093100u, &cammy_hooligan_combination_sub_c_state_variant_0_data_data, 2, 1 },
	{ "cammy_hooligan_combination_drop_table", 0x093146u, &cammy_hooligan_combination_drop_table_data, 2, 1 },
	{ "cammy_spin_drive_smasher_table", 0x0931EAu, &cammy_spin_drive_smasher_table_data, 2, 1 },
	{ "cammy_spiral_arrow_table", 0x093484u, &cammy_spiral_arrow_table_data, 2, 1 },
	{ "cammy_spiral_arrow_takeoff_vel_x", 0x093502u, &cammy_spiral_arrow_takeoff_vel_x_data, 2, 1 },
	{ "cammy_spiral_arrow_takeoff_accel_x", 0x093504u, &cammy_spiral_arrow_takeoff_accel_x_data, 2, 1 },
	{ "cammy_spiral_arrow_takeoff_vel_y", 0x093506u, &cammy_spiral_arrow_takeoff_vel_y_data, 2, 1 },
	{ "cammy_spiral_arrow_takeoff_accel_y", 0x093508u, &cammy_spiral_arrow_takeoff_accel_y_data, 2, 1 },
	{ "cammy_spiral_arrow_sub_4_data", 0x093580u, &cammy_spiral_arrow_sub_4_data_data, 2, 1 },
	{ "cammy_spiral_arrow_land_accel_x", 0x093582u, &cammy_spiral_arrow_land_accel_x_data, 2, 1 },
	{ "cammy_projectile_random_data", 0x093618u, &cammy_projectile_random_data_data, 1, 1 },
	{ "cammy_projectile_random_data_2", 0x093620u, &cammy_projectile_random_data_2_data, 2, 1 },
	{ "cammy_cannon_spike_table", 0x09364Au, &cammy_cannon_spike_table_data, 2, 1 },
	{ "cammy_cannon_spike_takeoff_vel_x", 0x0936CAu, &cammy_cannon_spike_takeoff_vel_x_data, 2, 1 },
	{ "cammy_cannon_spike_takeoff_accel_x", 0x0936CCu, &cammy_cannon_spike_takeoff_accel_x_data, 2, 1 },
	{ "cammy_cannon_spike_takeoff_vel_y", 0x0936CEu, &cammy_cannon_spike_takeoff_vel_y_data, 2, 1 },
	{ "cammy_cannon_spike_takeoff_accel_y", 0x0936D0u, &cammy_cannon_spike_takeoff_accel_y_data, 2, 1 },
	{ "cammy_cannon_spike_sub_2_data", 0x0936E2u, &cammy_cannon_spike_sub_2_data_data, 1, 1 },
	{ "cammy_cannon_spike_sub_4_data", 0x09372Cu, &cammy_cannon_spike_sub_4_data_data, 2, 1 },
	{ "cammy_cannon_spike_flight_vel_y", 0x093732u, &cammy_cannon_spike_flight_vel_y_data, 2, 1 },
	{ "cammy_cannon_spike_flight_accel_y", 0x093734u, &cammy_cannon_spike_flight_accel_y_data, 2, 1 },
	{ "cammy_cannon_spike_sub_6_data", 0x093798u, &cammy_cannon_spike_sub_6_data_data, 2, 1 },
	{ "cammy_spinning_knuckle_table", 0x093838u, &cammy_spinning_knuckle_table_data, 2, 1 },
	{ "cammy_spinning_knuckle_takeoff_vel_x", 0x093892u, &cammy_spinning_knuckle_takeoff_vel_x_data, 2, 1 },
	{ "cammy_spinning_knuckle_takeoff_accel_x", 0x093894u, &cammy_spinning_knuckle_takeoff_accel_x_data, 2, 1 },
	{ "cammy_spinning_knuckle_takeoff_vel_y", 0x093896u, &cammy_spinning_knuckle_takeoff_vel_y_data, 2, 1 },
	{ "cammy_spinning_knuckle_takeoff_accel_y", 0x093898u, &cammy_spinning_knuckle_takeoff_accel_y_data, 2, 1 },
	{ "cammy_win_pose_table", 0x093928u, &cammy_win_pose_table_data, 2, 1 },
	{ "winlose_character_pose_d_state_variant_2_table", 0x0939C4u, &winlose_character_pose_d_state_variant_2_table_data, 2, 1 },
	{ "winlose_character_pose_d_state_variant_4_table", 0x093A02u, &winlose_character_pose_d_state_variant_4_table_data, 2, 1 },
	{ "hawk_reversal_entry_e_table", 0x093B54u, &hawk_reversal_entry_e_table_data, 2, 1 },
	{ "hawk_double_typhoon_motion_table", 0x093B72u, &hawk_double_typhoon_motion_table_data, 2, 1 },
	{ "hawk_spin_second_dir_data", 0x093BFCu, &hawk_spin_second_dir_data_data, 1, 1 },
	{ "hawk_spin_dir_b_double_typhoon_rotation_data", 0x093BFDu, &hawk_spin_dir_b_double_typhoon_rotation_data_data, 1, 1 },
	{ "hawk_spin_dir_c_data", 0x093C28u, &hawk_spin_dir_c_data_data, 1, 1 },
	{ "hawk_spin_next_dir_data", 0x093C56u, &hawk_spin_next_dir_data_data, 1, 1 },
	{ "hawk_spin_dir_e_data", 0x093C88u, &hawk_spin_dir_e_data_data, 1, 1 },
	{ "hawk_spin_dir_f_data", 0x093CBAu, &hawk_spin_dir_f_data_data, 1, 1 },
	{ "hawk_spin_dir_g_data", 0x093CECu, &hawk_spin_dir_g_data_data, 1, 1 },
	{ "hawk_spin_last_dir_data", 0x093D22u, &hawk_spin_last_dir_data_data, 1, 1 },
	{ "hawk_spin_windows", 0x093DEEu, &hawk_spin_windows_data, 1, 1 },
	{ "hawk_tomahawk_buster_motion_table", 0x093E1Cu, &hawk_tomahawk_buster_motion_table_data, 2, 1 },
	{ "hawk_tomahawk_buster_strength_pick_data", 0x093E8Cu, &hawk_tomahawk_buster_strength_pick_data_data, 2, 1 },
	{ "hawk_move_8d_windows", 0x093F3Au, &hawk_move_8d_windows_data, 1, 1 },
	{ "hawk_move_dispatch_92_table", 0x093FDEu, &hawk_move_dispatch_92_table_data, 2, 1 },
	{ "hawk_move_92_2_data", 0x094060u, &hawk_move_92_2_data_data, 1, 1 },
	{ "hawk_mexican_typhoon_motion_2_mexican_typhoon_rotation_data", 0x094061u, &hawk_mexican_typhoon_motion_2_mexican_typhoon_rotation_data_data, 1, 1 },
	{ "hawk_move_92_4_data", 0x09408Cu, &hawk_move_92_4_data_data, 1, 1 },
	{ "hawk_move_92_6_data", 0x0940BEu, &hawk_move_92_6_data_data, 1, 1 },
	{ "hawk_move_windows", 0x094168u, &hawk_move_windows_data, 1, 1 },
	{ "hawk_input_edge_i_table", 0x0941F4u, &hawk_input_edge_i_table_data, 2, 1 },
	{ "hawk_stand_punch_pick_table", 0x094204u, &hawk_stand_punch_pick_table_data, 2, 1 },
	{ "hawk_stand_kick_pick_table", 0x0942D8u, &hawk_stand_kick_pick_table_data, 2, 1 },
	{ "hawk_input_edge_j_table", 0x0943A6u, &hawk_input_edge_j_table_data, 2, 1 },
	{ "hawk_input_edge_k_table", 0x094408u, &hawk_input_edge_k_table_data, 2, 1 },
	{ "hawk_jump_punch_pick_table", 0x094428u, &hawk_jump_punch_pick_table_data, 2, 1 },
	{ "hawk_jump_kick_pick_table", 0x0944AAu, &hawk_jump_kick_pick_table_data, 2, 1 },
	{ "hawk_normal_state_table", 0x094510u, &hawk_normal_state_table_data, 2, 1 },
	{ "hawk_normal_stand_table", 0x094520u, &hawk_normal_stand_table_data, 2, 1 },
	{ "hawk_normal_stand_punch_table", 0x094532u, &hawk_normal_stand_punch_table_data, 2, 1 },
	{ "hawk_normal_stand_kick_table", 0x094550u, &hawk_normal_stand_kick_table_data, 2, 1 },
	{ "hawk_normal_crouch_table", 0x09457Cu, &hawk_normal_crouch_table_data, 2, 1 },
	{ "hawk_normal_plain_table", 0x09458Eu, &hawk_normal_plain_table_data, 2, 1 },
	{ "hawk_normal_action_phase_animation_start_b_normal_anim_group", 0x0945B4u, &hawk_normal_action_phase_animation_start_b_normal_anim_group_data, 2, 1 },
	{ "hawk_punch_throw_table", 0x094642u, &hawk_punch_throw_table_data, 2, 1 },
	{ "hawk_hold_throw_table", 0x0946AAu, &hawk_hold_throw_table_data, 2, 1 },
	{ "hawk_special_move_state_table", 0x0947ECu, &hawk_special_move_state_table_data, 2, 1 },
	{ "hawk_double_typhoon_table", 0x094800u, &hawk_double_typhoon_table_data, 2, 1 },
	{ "hawk_tomahawk_buster_table", 0x094AC6u, &hawk_tomahawk_buster_table_data, 2, 1 },
	{ "hawk_tomahawk_buster_sub_2_data", 0x094B22u, &hawk_tomahawk_buster_sub_2_data_data, 2, 1 },
	{ "hawk_tomahawk_buster_takeoff_accel_x", 0x094B24u, &hawk_tomahawk_buster_takeoff_accel_x_data, 2, 1 },
	{ "hawk_tomahawk_buster_takeoff_vel_y", 0x094B26u, &hawk_tomahawk_buster_takeoff_vel_y_data, 2, 1 },
	{ "hawk_tomahawk_buster_takeoff_accel_y", 0x094B28u, &hawk_tomahawk_buster_takeoff_accel_y_data, 2, 1 },
	{ "hawk_condor_dive_table", 0x094C0Eu, &hawk_condor_dive_table_data, 2, 1 },
	{ "hawk_mexican_typhoon_table", 0x094D90u, &hawk_mexican_typhoon_table_data, 2, 1 },
	{ "hawk_mexican_typhoon_sub_2_data", 0x094DF8u, &hawk_mexican_typhoon_sub_2_data_data, 2, 1 },
	{ "hawk_mexican_typhoon_takeoff_accel_x", 0x094DFAu, &hawk_mexican_typhoon_takeoff_accel_x_data, 2, 1 },
	{ "hawk_mexican_typhoon_takeoff_vel_y", 0x094DFCu, &hawk_mexican_typhoon_takeoff_vel_y_data, 2, 1 },
	{ "hawk_mexican_typhoon_takeoff_accel_y", 0x094DFEu, &hawk_mexican_typhoon_takeoff_accel_y_data, 2, 1 },
	{ "hawk_mexican_typhoon_sub_4_data", 0x094E10u, &hawk_mexican_typhoon_sub_4_data_data, 2, 1 },
	{ "hawk_mexican_typhoon_ascend_accel_y", 0x094E12u, &hawk_mexican_typhoon_ascend_accel_y_data, 2, 1 },
	{ "hawk_mexican_typhoon_sub_8_data", 0x094F12u, &hawk_mexican_typhoon_sub_8_data_data, 2, 1 },
	{ "hawk_win_pose_table", 0x094F78u, &hawk_win_pose_table_data, 2, 1 },
	{ "winlose_character_pose_e_state_variant_4_table", 0x09501Cu, &winlose_character_pose_e_state_variant_4_table_data, 2, 1 },
	{ "fei_reversal_entry_e_table", 0x095160u, &fei_reversal_entry_e_table_data, 2, 1 },
	{ "fei_move_dispatch_b4_table", 0x095176u, &fei_move_dispatch_b4_table_data, 2, 1 },
	{ "fei_strength_pick_data", 0x09525Au, &fei_strength_pick_data_data, 2, 1 },
	{ "fei_rekku_kyaku_windows", 0x0952B4u, &fei_rekku_kyaku_windows_data, 1, 1 },
	{ "fei_rekka_shinken_motion_table", 0x0952EAu, &fei_rekka_shinken_motion_table_data, 2, 1 },
	{ "fei_motion_b0_windows", 0x0953F0u, &fei_motion_b0_windows_data, 1, 1 },
	{ "fei_rekkaken_motion_table", 0x09544Cu, &fei_rekkaken_motion_table_data, 2, 1 },
	{ "fei_rekkaken_strength_pick_data", 0x09553Cu, &fei_rekkaken_strength_pick_data_data, 2, 1 },
	{ "fei_move_windows", 0x095552u, &fei_move_windows_data, 1, 1 },
	{ "fei_motion_driver_table", 0x0955BAu, &fei_motion_driver_table_data, 2, 1 },
	{ "fei_shien_kyaku_strength_pick_data", 0x0956AAu, &fei_shien_kyaku_strength_pick_data_data, 2, 1 },
	{ "fei_motion_windows", 0x0956C0u, &fei_motion_windows_data, 1, 1 },
	{ "fei_input_edge_i_table", 0x095730u, &fei_input_edge_i_table_data, 2, 1 },
	{ "fei_stand_punch_pick_table", 0x095740u, &fei_stand_punch_pick_table_data, 2, 1 },
	{ "fei_kick_pick_table", 0x095810u, &fei_kick_pick_table_data, 2, 1 },
	{ "fei_input_edge_j_table", 0x09591Cu, &fei_input_edge_j_table_data, 2, 1 },
	{ "fei_crouch_punch_pick_table", 0x09592Cu, &fei_crouch_punch_pick_table_data, 2, 1 },
	{ "fei_crouch_kick_pick_table", 0x095994u, &fei_crouch_kick_pick_table_data, 2, 1 },
	{ "fei_input_edge_k_table", 0x095A28u, &fei_input_edge_k_table_data, 2, 1 },
	{ "fei_jump_punch_pick_table", 0x095A38u, &fei_jump_punch_pick_table_data, 2, 1 },
	{ "fei_jump_kick_pick_table", 0x095A4Au, &fei_jump_kick_pick_table_data, 2, 1 },
	{ "fei_normal_state_table", 0x095B4Cu, &fei_normal_state_table_data, 2, 1 },
	{ "fei_air_throw_table", 0x095B5Eu, &fei_air_throw_table_data, 2, 1 },
	{ "fei_normal_stand_table", 0x095BF2u, &fei_normal_stand_table_data, 2, 1 },
	{ "fei_normal_crouch_table", 0x095C02u, &fei_normal_crouch_table_data, 2, 1 },
	{ "fei_normal_stand_punch_table", 0x095C14u, &fei_normal_stand_punch_table_data, 2, 1 },
	{ "fei_normal_stand_kick_table", 0x095C30u, &fei_normal_stand_kick_table_data, 2, 1 },
	{ "fei_crouch_step_table", 0x095C50u, &fei_crouch_step_table_data, 2, 1 },
	{ "fei_cpu_rekka_shinken_table", 0x095C64u, &fei_cpu_rekka_shinken_table_data, 2, 1 },
	{ "fei_normal_plain_table", 0x095C9Cu, &fei_normal_plain_table_data, 2, 1 },
	{ "fei_normal_action_phase_animation_start_anim_group", 0x095CBEu, &fei_normal_action_phase_animation_start_anim_group_data, 2, 1 },
	{ "fei_cpu_rekkaken_last_hit_table", 0x095D4Eu, &fei_cpu_rekkaken_last_hit_table_data, 2, 1 },
	{ "fei_leap_kick_table", 0x095E24u, &fei_leap_kick_table_data, 2, 1 },
	{ "fei_punch_throw_table", 0x095F0Eu, &fei_punch_throw_table_data, 2, 1 },
	{ "fei_kick_throw_table", 0x095F90u, &fei_kick_throw_table_data, 2, 1 },
	{ "fei_special_move_state_table", 0x096064u, &fei_special_move_state_table_data, 2, 1 },
	{ "fei_rekku_kyaku_table", 0x096084u, &fei_rekku_kyaku_table_data, 2, 1 },
	{ "fei_rekku_kyaku_sub_2_data", 0x0960F2u, &fei_rekku_kyaku_sub_2_data_data, 2, 1 },
	{ "fei_rekku_kyaku_takeoff_accel_x", 0x0960F4u, &fei_rekku_kyaku_takeoff_accel_x_data, 2, 1 },
	{ "fei_rekku_kyaku_takeoff_vel_y", 0x0960F6u, &fei_rekku_kyaku_takeoff_vel_y_data, 2, 1 },
	{ "fei_rekku_kyaku_takeoff_accel_y", 0x0960F8u, &fei_rekku_kyaku_takeoff_accel_y_data, 2, 1 },
	{ "fei_rekka_shinken_table", 0x096186u, &fei_rekka_shinken_table_data, 2, 1 },
	{ "fei_rekka_chain_motion_table", 0x0963E6u, &fei_rekka_chain_motion_table_data, 2, 1 },
	{ "fei_rekka_strength_pick_data", 0x0964AEu, &fei_rekka_strength_pick_data_data, 2, 1 },
	{ "fei_motion_d_df_f_punch_move_state_a0_windows", 0x0964D2u, &fei_motion_d_df_f_punch_move_state_a0_windows_data, 1, 1 },
	{ "fei_rekkaken_table", 0x096510u, &fei_rekkaken_table_data, 2, 1 },
	{ "fei_rekkaken_sub_4_table", 0x096578u, &fei_rekkaken_sub_4_table_data, 2, 1 },
	{ "fei_rekkaken_sub_6_table", 0x09663Au, &fei_rekkaken_sub_6_table_data, 2, 1 },
	{ "fei_rekkaken_sub_8_table", 0x09664Eu, &fei_rekkaken_sub_8_table_data, 2, 1 },
	{ "fei_rekkaken_sub_8_state_variant_6_data", 0x096690u, &fei_rekkaken_sub_8_state_variant_6_data_data, 1, 1 },
	{ "fei_rekka_hit_motion_set_data", 0x09674Cu, &fei_rekka_hit_motion_set_data_data, 2, 1 },
	{ "fei_rekka_hit_motion_set_accel_x", 0x09674Eu, &fei_rekka_hit_motion_set_accel_x_data, 2, 1 },
	{ "fei_rekka_hit_motion_set_rekka_phase_1_frames", 0x09677Cu, &fei_rekka_hit_motion_set_rekka_phase_1_frames_data, 2, 1 },
	{ "fei_rekka_hit_motion_set_rekka_phase_2_frames", 0x09677Eu, &fei_rekka_hit_motion_set_rekka_phase_2_frames_data, 2, 1 },
	{ "fei_rekka_hit_motion_set_rekka_phase_3_frames", 0x096780u, &fei_rekka_hit_motion_set_rekka_phase_3_frames_data, 2, 1 },
	{ "fei_rekka_hit_motion_set_rekka_phase_4_frames", 0x096782u, &fei_rekka_hit_motion_set_rekka_phase_4_frames_data, 2, 1 },
	{ "fei_shien_kyaku_table", 0x096824u, &fei_shien_kyaku_table_data, 2, 1 },
	{ "fei_shien_kyaku_start_vel_x", 0x096860u, &fei_shien_kyaku_start_vel_x_data, 2, 1 },
	{ "fei_shien_kyaku_start_accel_x", 0x096866u, &fei_shien_kyaku_start_accel_x_data, 2, 1 },
	{ "fei_shien_kyaku_start_vel_y", 0x09686Cu, &fei_shien_kyaku_start_vel_y_data, 2, 1 },
	{ "fei_shien_kyaku_start_accel_y", 0x096872u, &fei_shien_kyaku_start_accel_y_data, 2, 1 },
	{ "fei_long_substate5_g_table", 0x09693Au, &fei_long_substate5_g_table_data, 2, 1 },
	{ "feilong_final_win_dispatch_table", 0x0969EAu, &feilong_final_win_dispatch_table_data, 2, 1 },
	{ "deejay_reversal_entry_e_table", 0x096BCAu, &deejay_reversal_entry_e_table_data, 2, 1 },
	{ "deejay_sobat_carnival_motion_table", 0x096BEAu, &deejay_sobat_carnival_motion_table_data, 2, 1 },
	{ "deejay_charge_windows", 0x096CECu, &deejay_charge_windows_data, 1, 1 },
	{ "deejay_double_rolling_sobat_motion_table", 0x096D44u, &deejay_double_rolling_sobat_motion_table_data, 2, 1 },
	{ "deejay_move_windows", 0x096DA4u, &deejay_move_windows_data, 1, 1 },
	{ "deejay_double_rolling_sobat_strength_pick_data", 0x096E6Cu, &deejay_double_rolling_sobat_strength_pick_data_data, 2, 1 },
	{ "deejay_jackknife_maximum_motion_table", 0x096EB2u, &deejay_jackknife_maximum_motion_table_data, 2, 1 },
	{ "deejay_move_ab_windows", 0x096F12u, &deejay_move_ab_windows_data, 1, 1 },
	{ "deejay_jackknife_maximum_strength_pick_data", 0x096FDCu, &deejay_jackknife_maximum_strength_pick_data_data, 2, 1 },
	{ "deejay_machine_gun_upper_motion_table", 0x097022u, &deejay_machine_gun_upper_motion_table_data, 2, 1 },
	{ "deejay_machine_gun_upper_motion_4_machine_gun_upper_motion_window", 0x097082u, &deejay_machine_gun_upper_motion_4_machine_gun_upper_motion_window_data, 1, 1 },
	{ "deejay_machine_gun_upper_strength_pick_data", 0x09714Cu, &deejay_machine_gun_upper_strength_pick_data_data, 2, 1 },
	{ "deejay_motion_driver_table", 0x097192u, &deejay_motion_driver_table_data, 2, 1 },
	{ "deejay_charge_b_release_charge_window", 0x0971F2u, &deejay_charge_b_release_charge_window_data, 1, 1 },
	{ "deejay_air_slasher_strength_pick_data", 0x0972C6u, &deejay_air_slasher_strength_pick_data_data, 2, 1 },
	{ "deejay_input_edge_i_table", 0x09731Cu, &deejay_input_edge_i_table_data, 2, 1 },
	{ "deejay_stand_punch_pick_table", 0x09732Cu, &deejay_stand_punch_pick_table_data, 2, 1 },
	{ "deejay_stand_kick_pick_table", 0x0973FCu, &deejay_stand_kick_pick_table_data, 2, 1 },
	{ "deejay_input_edge_j_table", 0x0974DAu, &deejay_input_edge_j_table_data, 2, 1 },
	{ "deejay_crouch_punch_pick_table", 0x0974EAu, &deejay_crouch_punch_pick_table_data, 2, 1 },
	{ "deejay_crouch_kick_pick_table", 0x097564u, &deejay_crouch_kick_pick_table_data, 2, 1 },
	{ "deejay_input_edge_k_table", 0x0975F0u, &deejay_input_edge_k_table_data, 2, 1 },
	{ "deejay_jump_punch_pick_table", 0x097604u, &deejay_jump_punch_pick_table_data, 2, 1 },
	{ "deejay_jump_kick_pick_table", 0x09761Au, &deejay_jump_kick_pick_table_data, 2, 1 },
	{ "deejay_normal_state_table", 0x0976D8u, &deejay_normal_state_table_data, 2, 1 },
	{ "deejay_normal_stand_table", 0x0976E8u, &deejay_normal_stand_table_data, 2, 1 },
	{ "deejay_normal_crouch_table", 0x0976F8u, &deejay_normal_crouch_table_data, 2, 1 },
	{ "deejay_normal_stand_punch_table", 0x09770Au, &deejay_normal_stand_punch_table_data, 2, 1 },
	{ "deejay_normal_stand_kick_table", 0x097726u, &deejay_normal_stand_kick_table_data, 2, 1 },
	{ "deejay_normal_crouch_punch_table", 0x097742u, &deejay_normal_crouch_punch_table_data, 2, 1 },
	{ "deejay_normal_crouch_kick_table", 0x097756u, &deejay_normal_crouch_kick_table_data, 2, 1 },
	{ "deejay_slide_kick_table", 0x097768u, &deejay_slide_kick_table_data, 2, 1 },
	{ "deejay_normal_plain_table", 0x0977FCu, &deejay_normal_plain_table_data, 2, 1 },
	{ "deejay_normal_action_phase_animation_start_anim_group", 0x09781Eu, &deejay_normal_action_phase_animation_start_anim_group_data, 2, 1 },
	{ "deejay_punch_throw_table", 0x0978AEu, &deejay_punch_throw_table_data, 2, 1 },
	{ "deejay_kick_throw_table", 0x097920u, &deejay_kick_throw_table_data, 2, 1 },
	{ "deejay_special_move_state_table", 0x0979F6u, &deejay_special_move_state_table_data, 2, 1 },
	{ "deejay_sobat_carnival_table", 0x097A18u, &deejay_sobat_carnival_table_data, 2, 1 },
	{ "deejay_jackknife_maximum_table", 0x097C44u, &deejay_jackknife_maximum_table_data, 2, 1 },
	{ "deejay_jackknife_maximum_takeoff_vel_x", 0x097CA8u, &deejay_jackknife_maximum_takeoff_vel_x_data, 2, 1 },
	{ "deejay_jackknife_maximum_takeoff_accel_x", 0x097CAAu, &deejay_jackknife_maximum_takeoff_accel_x_data, 2, 1 },
	{ "deejay_jackknife_maximum_takeoff_vel_y", 0x097CACu, &deejay_jackknife_maximum_takeoff_vel_y_data, 2, 1 },
	{ "deejay_jackknife_maximum_takeoff_accel_y", 0x097CAEu, &deejay_jackknife_maximum_takeoff_accel_y_data, 2, 1 },
	{ "deejay_double_rolling_sobat_table", 0x097D22u, &deejay_double_rolling_sobat_table_data, 2, 1 },
	{ "deejay_double_rolling_sobat_start_vel_x", 0x097D2Eu, &deejay_double_rolling_sobat_start_vel_x_data, 2, 1 },
	{ "deejay_double_rolling_sobat_start_accel_x", 0x097D30u, &deejay_double_rolling_sobat_start_accel_x_data, 2, 1 },
	{ "deejay_double_rolling_sobat_start_vel_y", 0x097D32u, &deejay_double_rolling_sobat_start_vel_y_data, 2, 1 },
	{ "deejay_double_rolling_sobat_start_accel_y", 0x097D34u, &deejay_double_rolling_sobat_start_accel_y_data, 2, 1 },
	{ "deejay_machine_gun_upper_table", 0x097ED8u, &deejay_machine_gun_upper_table_data, 2, 1 },
	{ "deejay_machine_gun_upper_start_machine_gun_upper_press_window_length", 0x097F28u, &deejay_machine_gun_upper_start_machine_gun_upper_press_window_length_data, 1, 1 },
	{ "deejay_machine_gun_upper_start_machine_gun_upper_loops_left", 0x097F2Cu, &deejay_machine_gun_upper_start_machine_gun_upper_loops_left_data, 1, 1 },
	{ "deejay_machine_gun_upper_sub_2_data", 0x098036u, &deejay_machine_gun_upper_sub_2_data_data, 2, 1 },
	{ "deejay_air_slasher_table", 0x098062u, &deejay_air_slasher_table_data, 2, 1 },
	{ "deejay_win_pose_table", 0x0980F4u, &deejay_win_pose_table_data, 2, 1 },
	{ "guile_recovery_pick_data", 0x0981AEu, &guile_recovery_pick_data_data, 1, 0 },
	{ "ken_player_anim_timer_load_data", 0x0981B2u, &ken_player_anim_timer_load_data_data, 1, 0 },
	{ "chun_player_anim_timer_load_data", 0x0981B6u, &chun_player_anim_timer_load_data_data, 1, 0 },
	{ "dhalsim_player_anim_timer_load_data", 0x0981BAu, &dhalsim_player_anim_timer_load_data_data, 1, 0 },
	{ "deejay_special_param_pick_data", 0x0981C6u, &deejay_special_param_pick_data_data, 1, 0 },
	{ "honda_headbutt_motion_data", 0x0981D6u, &honda_headbutt_motion_data_data, 1, 0 },
	{ "input_step_init_981d7_data", 0x0981D7u, &input_step_init_981d7_data_data, 1, 0 },
	{ "input_step_init_981d8_data", 0x0981D8u, &input_step_init_981d8_data_data, 1, 0 },
	{ "blanka_rolling_attack_charge_time", 0x0981DCu, &blanka_rolling_attack_charge_time_data, 1, 0 },
	{ "blanka_vertical_rolling_motion_data", 0x0981DDu, &blanka_vertical_rolling_motion_data_data, 1, 0 },
	{ "blanka_charge_b_data", 0x0981DEu, &blanka_charge_b_data_data, 1, 0 },
	{ "blanka_charge_data", 0x0981DFu, &blanka_charge_data_data, 1, 0 },
	{ "guile_sonic_boom_charge_time", 0x0981E0u, &guile_sonic_boom_charge_time_data, 1, 0 },
	{ "guile_flash_kick_charge_time", 0x0981E1u, &guile_flash_kick_charge_time_data, 1, 0 },
	{ "guile_double_somersault_charge_time", 0x0981E2u, &guile_double_somersault_charge_time_data, 1, 0 },
	{ "charge_select_data", 0x0981E4u, &charge_select_data_data, 1, 0 },
	{ "chun_motion_wait_data", 0x0981E5u, &chun_motion_wait_data_data, 1, 0 },
	{ "input_step_init_981e6_data", 0x0981E6u, &input_step_init_981e6_data_data, 1, 0 },
	{ "input_step_init_981e7_data", 0x0981E7u, &input_step_init_981e7_data_data, 1, 0 },
	{ "dictator_double_knee_press_motion_double_knee_press_charge_timer", 0x0981E8u, &dictator_double_knee_press_motion_double_knee_press_charge_timer_data, 1, 0 },
	{ "dictator_psycho_crusher_charge_time", 0x0981E9u, &dictator_psycho_crusher_charge_time_data, 1, 0 },
	{ "dictator_charge_d_data", 0x0981EAu, &dictator_charge_d_data_data, 1, 0 },
	{ "dictator_devil_reverse_charge_start_data", 0x0981EBu, &dictator_devil_reverse_charge_start_data_data, 1, 0 },
	{ "dictator_charge_data", 0x0981ECu, &dictator_charge_data_data, 1, 0 },
	{ "boxer_dash_straight_charge_time", 0x0981EEu, &boxer_dash_straight_charge_time_data, 1, 0 },
	{ "boxer_dash_upper_motion_dash_upper_charge_timer", 0x0981EFu, &boxer_dash_upper_motion_dash_upper_charge_timer_data, 1, 0 },
	{ "boxer_headbutt_charge_start_data", 0x0981F0u, &boxer_headbutt_charge_start_data_data, 1, 0 },
	{ "boxer_charge_data", 0x0981F1u, &boxer_charge_data_data, 1, 0 },
	{ "boxer_move_d6_data", 0x0981F2u, &boxer_move_d6_data_data, 1, 0 },
	{ "boxer_dash_ground_upper_charge_time", 0x0981F3u, &boxer_dash_ground_upper_charge_time_data, 1, 0 },
	{ "claw_move_88_move_state_88_0_data", 0x0981F4u, &claw_move_88_move_state_88_0_data_data, 1, 0 },
	{ "claw_flying_barcelona_attack_charge_start_flying_barcelona_attack_motion_window", 0x0981F5u, &claw_flying_barcelona_attack_charge_start_flying_barcelona_attack_motion_window_data, 1, 0 },
	{ "claw_move_90_0_data", 0x0981F6u, &claw_move_90_0_data_data, 1, 0 },
	{ "claw_super_charge_start_data", 0x0981F7u, &claw_super_charge_start_data_data, 1, 0 },
	{ "claw_scarlet_terror_charge_start_data", 0x0981F8u, &claw_scarlet_terror_charge_start_data_data, 1, 0 },
	{ "deejay_double_rolling_sobat_motion_0_data", 0x0981FAu, &deejay_double_rolling_sobat_motion_0_data_data, 1, 0 },
	{ "deejay_move_data", 0x0981FBu, &deejay_move_data_data, 1, 0 },
	{ "deejay_charge_b_start_data", 0x0981FCu, &deejay_charge_b_start_data_data, 1, 0 },
	{ "deejay_charge_data", 0x0981FDu, &deejay_charge_data_data, 1, 0 },
	{ "old_guile_recovery_pick_data", 0x098396u, &old_guile_recovery_pick_data_data, 1, 0 },
	{ "old_chun_player_anim_timer_load_data", 0x09839Eu, &old_chun_player_anim_timer_load_data_data, 1, 0 },
	{ "old_dhalsim_player_anim_timer_load_data", 0x0983A2u, &old_dhalsim_player_anim_timer_load_data_data, 1, 0 },
	{ "old_deejay_special_param_pick_data", 0x0983AEu, &old_deejay_special_param_pick_data_data, 1, 0 },
	{ "old_honda_headbutt_charge_time", 0x0983B2u, &old_honda_headbutt_charge_time_data, 1, 0 },
	{ "input_step_init_983b3_data", 0x0983B3u, &input_step_init_983b3_data_data, 1, 0 },
	{ "old_blanka_rolling_attack_charge_time", 0x0983B4u, &old_blanka_rolling_attack_charge_time_data, 1, 0 },
	{ "old_blanka_vertical_rolling_motion_data", 0x0983B5u, &old_blanka_vertical_rolling_motion_data_data, 1, 0 },
	{ "old_blanka_charge_data", 0x0983B6u, &old_blanka_charge_data_data, 1, 0 },
	{ "old_guile_sonic_boom_charge_time", 0x0983B7u, &old_guile_sonic_boom_charge_time_data, 1, 0 },
	{ "old_guile_flash_kick_charge_time", 0x0983B8u, &old_guile_flash_kick_charge_time_data, 1, 0 },
	{ "old_chun_spinning_bird_kick_charge_time", 0x0983B9u, &old_chun_spinning_bird_kick_charge_time_data, 1, 0 },
	{ "old_chun_kikoken_wait_data", 0x0983BAu, &old_chun_kikoken_wait_data_data, 1, 0 },
	{ "old_dictator_double_knee_press_motion_double_knee_press_charge_timer", 0x0983BBu, &old_dictator_double_knee_press_motion_double_knee_press_charge_timer_data, 1, 0 },
	{ "old_dictator_charge_data", 0x0983BCu, &old_dictator_charge_data_data, 1, 0 },
	{ "old_dictator_charge_d_data", 0x0983BDu, &old_dictator_charge_d_data_data, 1, 0 },
	{ "old_dictator_devil_reverse_charge_start_data", 0x0983BEu, &old_dictator_devil_reverse_charge_start_data_data, 1, 0 },
	{ "old_boxer_charge_data", 0x0983C0u, &old_boxer_charge_data_data, 1, 0 },
	{ "old_boxer_dash_upper_motion_dash_upper_charge_timer", 0x0983C1u, &old_boxer_dash_upper_motion_dash_upper_charge_timer_data, 1, 0 },
	{ "old_boxer_headbutt_charge_start_data", 0x0983C2u, &old_boxer_headbutt_charge_start_data_data, 1, 0 },
	{ "old_claw_move_88_move_state_88_0_data", 0x0983C3u, &old_claw_move_88_move_state_88_0_data_data, 1, 0 },
	{ "old_claw_flying_barcelona_attack_charge_start_data", 0x0983C4u, &old_claw_flying_barcelona_attack_charge_start_data_data, 1, 0 },
	{ "old_claw_move_90_0_data", 0x0983C5u, &old_claw_move_90_0_data_data, 1, 0 },
	{ "old_deejay_reversal_latch_data", 0x0983C6u, &old_deejay_reversal_latch_data_data, 1, 0 },
	{ "old_deejay_motion_wait_data", 0x0983C7u, &old_deejay_motion_wait_data_data, 1, 0 },
	{ "old_deejay_charge_b_start_data", 0x0983C8u, &old_deejay_charge_b_start_data_data, 1, 0 },
	{ "old_ryu_ken_reversal_entry_e_table", 0x09842Eu, &old_ryu_ken_reversal_entry_e_table_data, 2, 1 },
	{ "old_ryu_tatsumaki_motion_table", 0x098444u, &old_ryu_tatsumaki_motion_table_data, 2, 1 },
	{ "old_ryu_tatsumaki_strength_pick_data", 0x09852Cu, &old_ryu_tatsumaki_strength_pick_data_data, 2, 1 },
	{ "old_ryu_button_mash_poll_windows", 0x098542u, &old_ryu_button_mash_poll_windows_data, 1, 1 },
	{ "old_ryu_shoryuken_motion_table", 0x0985CAu, &old_ryu_shoryuken_motion_table_data, 2, 1 },
	{ "old_ryu_shoryuken_strength_pick_data", 0x0986B4u, &old_ryu_shoryuken_strength_pick_data_data, 2, 1 },
	{ "old_ryu_dir_seq_poll_windows", 0x0986CAu, &old_ryu_dir_seq_poll_windows_data, 1, 1 },
	{ "old_ryu_ken_motion_driver_table", 0x098722u, &old_ryu_ken_motion_driver_table_data, 2, 1 },
	{ "old_ryu_hadouken_strength_pick_data", 0x098812u, &old_ryu_hadouken_strength_pick_data_data, 2, 1 },
	{ "old_ryu_motion_windows", 0x098828u, &old_ryu_motion_windows_data, 1, 1 },
	{ "old_ryu_shakunetsu_hadouken_motion_dispatch_table", 0x098880u, &old_ryu_shakunetsu_hadouken_motion_dispatch_table_data, 2, 1 },
	{ "old_ryu_tatsumaki_strength_pick_4_data", 0x0989AEu, &old_ryu_tatsumaki_strength_pick_4_data_data, 2, 1 },
	{ "old_ryu_shakunetsu_hadouken_motion_windows", 0x0989C4u, &old_ryu_shakunetsu_hadouken_motion_windows_data, 1, 1 },
	{ "old_ryu_ken_input_edge_i_table", 0x098A2Cu, &old_ryu_ken_input_edge_i_table_data, 2, 1 },
	{ "old_ryu_ken_stand_punch_table", 0x098A3Cu, &old_ryu_ken_stand_punch_table_data, 2, 1 },
	{ "old_ryu_ken_stand_kick_table", 0x098B10u, &old_ryu_ken_stand_kick_table_data, 2, 1 },
	{ "old_ryu_normal_state_table", 0x098C7Au, &old_ryu_normal_state_table_data, 2, 1 },
	{ "old_ryu_normal_stand_table", 0x098C8Au, &old_ryu_normal_stand_table_data, 2, 1 },
	{ "old_ryu_normal_stand_punch_table", 0x098C9Cu, &old_ryu_normal_stand_punch_table_data, 2, 1 },
	{ "old_ryu_normal_step_table", 0x098CC6u, &old_ryu_normal_step_table_data, 2, 1 },
	{ "old_ryu_normal_step_table_2", 0x098CD4u, &old_ryu_normal_step_table_2_data, 2, 1 },
	{ "old_ryu_normal_crouch_table", 0x098CF0u, &old_ryu_normal_crouch_table_data, 2, 1 },
	{ "old_ryu_throw_step_table", 0x098D02u, &old_ryu_throw_step_table_data, 2, 1 },
	{ "old_ken_kick_throw_table", 0x098DA0u, &old_ken_kick_throw_table_data, 2, 1 },
	{ "old_ryu_normal_plain_table", 0x098E86u, &old_ryu_normal_plain_table_data, 2, 1 },
	{ "old_ryu_normal_step_phase_animation_start_b_normal_anim_group", 0x098EACu, &old_ryu_normal_step_phase_animation_start_b_normal_anim_group_data, 2, 1 },
	{ "old_ryu_special_move_state_table", 0x098F4Cu, &old_ryu_special_move_state_table_data, 2, 1 },
	{ "old_ryu_hadouken_table", 0x098F60u, &old_ryu_hadouken_table_data, 2, 1 },
	{ "old_ryu_shoryuken_table", 0x09905Eu, &old_ryu_shoryuken_table_data, 2, 1 },
	{ "old_ryu_tatsumaki_table", 0x0992C6u, &old_ryu_tatsumaki_table_data, 2, 1 },
	{ "old_ryu_tatsumaki_start_data", 0x09934Eu, &old_ryu_tatsumaki_start_data_data, 2, 0 },
	{ "old_ryu_tatsumaki_substate_table", 0x0993ECu, &old_ryu_tatsumaki_substate_table_data, 2, 1 },
	{ "old_ryu_tatsumaki_start_b_vel_x", 0x099444u, &old_ryu_tatsumaki_start_b_vel_x_data, 2, 1 },
	{ "old_honda_sumo_smash_motion_table", 0x099586u, &old_honda_sumo_smash_motion_table_data, 2, 1 },
	{ "old_honda_sumo_smash_motion_windows", 0x0995D8u, &old_honda_sumo_smash_motion_windows_data, 1, 1 },
	{ "old_honda_strength_pick_data", 0x099694u, &old_honda_strength_pick_data_data, 2, 1 },
	{ "old_honda_headbutt_motion_table", 0x0996D8u, &old_honda_headbutt_motion_table_data, 2, 1 },
	{ "old_honda_headbutt_motion_window_seed_headbutt_motion_window", 0x09972Eu, &old_honda_headbutt_motion_window_seed_headbutt_motion_window_data, 1, 1 },
	{ "old_honda_motion_driver_table", 0x099874u, &old_honda_motion_driver_table_data, 2, 1 },
	{ "old_honda_input_edge_i_table", 0x0999A4u, &old_honda_input_edge_i_table_data, 2, 1 },
	{ "old_honda_stand_punch_pick_table", 0x0999B4u, &old_honda_stand_punch_pick_table_data, 2, 1 },
	{ "old_honda_stand_kick_pick_table", 0x099A1Cu, &old_honda_stand_kick_pick_table_data, 2, 1 },
	{ "old_honda_input_edge_j_table", 0x099AAEu, &old_honda_input_edge_j_table_data, 2, 1 },
	{ "old_honda_input_edge_k_table", 0x099AE4u, &old_honda_input_edge_k_table_data, 2, 1 },
	{ "old_honda_jump_punch_pick_table", 0x099B04u, &old_honda_jump_punch_pick_table_data, 2, 1 },
	{ "old_honda_jump_kick_pick_table", 0x099B6Au, &old_honda_jump_kick_pick_table_data, 2, 1 },
	{ "old_honda_normal_state_table", 0x099BDCu, &old_honda_normal_state_table_data, 2, 1 },
	{ "old_honda_normal_stand_table", 0x099BECu, &old_honda_normal_stand_table_data, 2, 1 },
	{ "old_honda_normal_stand_punch_table", 0x099BFEu, &old_honda_normal_stand_punch_table_data, 2, 1 },
	{ "old_honda_normal_plain_table", 0x099C14u, &old_honda_normal_plain_table_data, 2, 1 },
	{ "old_honda_normal_anim_group", 0x099C36u, &old_honda_normal_anim_group_data, 2, 1 },
	{ "old_honda_hand_throw_table", 0x099CA6u, &old_honda_hand_throw_table_data, 2, 1 },
	{ "old_honda_head_throw_table", 0x099D76u, &old_honda_head_throw_table_data, 2, 1 },
	{ "old_honda_normal_stand_kick_table", 0x099E40u, &old_honda_normal_stand_kick_table_data, 2, 1 },
	{ "old_honda_normal_crouch_table", 0x099E5Cu, &old_honda_normal_crouch_table_data, 2, 1 },
	{ "old_honda_normal_crouch_step_table", 0x099E6Eu, &old_honda_normal_crouch_step_table_data, 2, 1 },
	{ "old_honda_special_move_state_table", 0x099EA4u, &old_honda_special_move_state_table_data, 2, 1 },
	{ "old_honda_sumo_smash_table", 0x099EB6u, &old_honda_sumo_smash_table_data, 2, 1 },
	{ "old_honda_sumo_smash_sub_0_data", 0x099F02u, &old_honda_sumo_smash_sub_0_data_data, 2, 1 },
	{ "old_honda_sumo_smash_start_accel_x", 0x099F04u, &old_honda_sumo_smash_start_accel_x_data, 2, 1 },
	{ "old_honda_sumo_smash_start_vel_y", 0x099F06u, &old_honda_sumo_smash_start_vel_y_data, 2, 1 },
	{ "old_honda_sumo_smash_start_accel_y", 0x099F08u, &old_honda_sumo_smash_start_accel_y_data, 2, 1 },
	{ "old_honda_headbutt_table", 0x099FEEu, &old_honda_headbutt_table_data, 2, 1 },
	{ "old_honda_headbutt_sub_0_data", 0x099FFAu, &old_honda_headbutt_sub_0_data_data, 2, 1 },
	{ "old_honda_hundred_hand_slap_table", 0x09A148u, &old_honda_hundred_hand_slap_table_data, 2, 1 },
	{ "old_honda_hyakuretsu_harite_sub_4_data", 0x09A222u, &old_honda_hyakuretsu_harite_sub_4_data_data, 1, 1 },
	{ "old_blanka_vertical_rolling_motion_table", 0x09A2D4u, &old_blanka_vertical_rolling_motion_table_data, 2, 1 },
	{ "old_blanka_vertical_rolling_motion_windows", 0x09A32Au, &old_blanka_vertical_rolling_motion_windows_data, 1, 1 },
	{ "old_blanka_strength_pick_2_data", 0x09A3E4u, &old_blanka_strength_pick_2_data_data, 1, 1 },
	{ "old_blanka_motion_driver_table", 0x09A430u, &old_blanka_motion_driver_table_data, 2, 1 },
	{ "old_blanka_charge_windows", 0x09A488u, &old_blanka_charge_windows_data, 1, 1 },
	{ "old_blanka_rolling_attack_motion_table", 0x09A59Au, &old_blanka_rolling_attack_motion_table_data, 2, 1 },
	{ "old_blanka_rolling_attack_motion_window_seed_random_data", 0x09A5F6u, &old_blanka_rolling_attack_motion_window_seed_random_data_data, 1, 1 },
	{ "old_blanka_electric_thunder_motion_table", 0x09A756u, &old_blanka_electric_thunder_motion_table_data, 2, 1 },
	{ "old_blanka_input_edge_i_table", 0x09A890u, &old_blanka_input_edge_i_table_data, 2, 1 },
	{ "old_blanka_stand_punch_pick_table", 0x09A8A0u, &old_blanka_stand_punch_pick_table_data, 2, 1 },
	{ "old_blanka_stand_kick_pick_table", 0x09A922u, &old_blanka_stand_kick_pick_table_data, 2, 1 },
	{ "old_blanka_input_edge_j_table", 0x09A992u, &old_blanka_input_edge_j_table_data, 2, 1 },
	{ "old_blanka_input_edge_k_table", 0x09A9C8u, &old_blanka_input_edge_k_table_data, 2, 1 },
	{ "old_blanka_jump_attack_pick_table", 0x09A9E8u, &old_blanka_jump_attack_pick_table_data, 2, 1 },
	{ "old_blanka_attack_check_k_kick_table", 0x09AA4Eu, &old_blanka_attack_check_k_kick_table_data, 2, 1 },
	{ "old_blanka_normal_state_table", 0x09AAB4u, &old_blanka_normal_state_table_data, 2, 1 },
	{ "old_blanka_normal_stand_table", 0x09AAC4u, &old_blanka_normal_stand_table_data, 2, 1 },
	{ "old_blanka_normal_stand_punch_table", 0x09AAD6u, &old_blanka_normal_stand_punch_table_data, 2, 1 },
	{ "old_blanka_normal_plain_table", 0x09AAF2u, &old_blanka_normal_plain_table_data, 2, 1 },
	{ "old_blanka_normal_anim_group", 0x09AB14u, &old_blanka_normal_anim_group_data, 2, 1 },
	{ "old_blanka_throw_step_table", 0x09AB84u, &old_blanka_throw_step_table_data, 2, 1 },
	{ "old_blanka_stand_kick_step_table", 0x09ACD2u, &old_blanka_stand_kick_step_table_data, 2, 1 },
	{ "old_blanka_normal_crouch_table", 0x09ACEAu, &old_blanka_normal_crouch_table_data, 2, 1 },
	{ "old_blanka_crouch_step_table", 0x09ACFCu, &old_blanka_crouch_step_table_data, 2, 1 },
	{ "old_blanka_special_move_state_table", 0x09AD22u, &old_blanka_special_move_state_table_data, 2, 1 },
	{ "old_blanka_vertical_rolling_table", 0x09AD36u, &old_blanka_vertical_rolling_table_data, 2, 1 },
	{ "player_land_recover_start_data", 0x09AF56u, &player_land_recover_start_data_data, 1, 1 },
	{ "old_blanka_backstep_rolling_table", 0x09AF7Au, &old_blanka_backstep_rolling_table_data, 2, 1 },
	{ "old_blanka_kind_move_state_86_6_sub_0_data", 0x09B0DCu, &old_blanka_kind_move_state_86_6_sub_0_data_data, 2, 0 },
	{ "old_blanka_backstep_rolling_start_accel_x", 0x09B0DEu, &old_blanka_backstep_rolling_start_accel_x_data, 2, 0 },
	{ "old_blanka_backstep_rolling_start_vel_y", 0x09B0E0u, &old_blanka_backstep_rolling_start_vel_y_data, 2, 0 },
	{ "old_blanka_backstep_rolling_start_accel_y", 0x09B0E2u, &old_blanka_backstep_rolling_start_accel_y_data, 2, 0 },
	{ "old_blanka_kind_move_state_86_6_sub_6_data", 0x09B0F4u, &old_blanka_kind_move_state_86_6_sub_6_data_data, 2, 0 },
	{ "old_blanka_backstep_rolling_takeoff_accel_x", 0x09B0F6u, &old_blanka_backstep_rolling_takeoff_accel_x_data, 2, 0 },
	{ "old_blanka_backstep_rolling_takeoff_vel_y", 0x09B0F8u, &old_blanka_backstep_rolling_takeoff_vel_y_data, 2, 0 },
	{ "old_blanka_backstep_rolling_takeoff_accel_y", 0x09B0FAu, &old_blanka_backstep_rolling_takeoff_accel_y_data, 2, 0 },
	{ "old_blanka_rolling_attack_table", 0x09B124u, &old_blanka_rolling_attack_table_data, 2, 1 },
	{ "old_blanka_rolling_attack_sub_0_data", 0x09B12Eu, &old_blanka_rolling_attack_sub_0_data_data, 2, 1 },
	{ "old_blanka_rolling_attack_sub_2_data", 0x09B1D4u, &old_blanka_rolling_attack_sub_2_data_data, 1, 1 },
	{ "old_blanka_kind_move_state_86_2_table", 0x09B2B2u, &old_blanka_kind_move_state_86_2_table_data, 2, 1 },
	{ "old_blanka_kind_move_state_86_2_sub_4_data", 0x09B398u, &old_blanka_kind_move_state_86_2_sub_4_data_data, 1, 1 },
	{ "old_guile_sonic_boom_motion_table", 0x09B412u, &old_guile_sonic_boom_motion_table_data, 2, 1 },
	{ "old_guile_sonic_boom_motion_windows", 0x09B472u, &old_guile_sonic_boom_motion_windows_data, 1, 1 },
	{ "old_guile_motion_driver_table", 0x09B5B6u, &old_guile_motion_driver_table_data, 2, 1 },
	{ "old_guile_charge_windows", 0x09B608u, &old_guile_charge_windows_data, 1, 1 },
	{ "old_guile_input_edge_i_table", 0x09B71Au, &old_guile_input_edge_i_table_data, 2, 1 },
	{ "old_guile_stand_punch_pick_table", 0x09B72Au, &old_guile_stand_punch_pick_table_data, 2, 1 },
	{ "old_guile_stand_kick_pick_table", 0x09B7CEu, &old_guile_stand_kick_pick_table_data, 2, 1 },
	{ "old_guile_input_edge_j_table", 0x09B87Au, &old_guile_input_edge_j_table_data, 2, 1 },
	{ "old_guile_crouch_punch_pick_table", 0x09B88Au, &old_guile_crouch_punch_pick_table_data, 2, 1 },
	{ "old_guile_crouch_kick_pick_table", 0x09B8D2u, &old_guile_crouch_kick_pick_table_data, 2, 1 },
	{ "old_guile_input_edge_k_table", 0x09B922u, &old_guile_input_edge_k_table_data, 2, 1 },
	{ "old_guile_jump_punch_pick_table", 0x09B95Eu, &old_guile_jump_punch_pick_table_data, 2, 1 },
	{ "old_guile_jump_kick_pick_table", 0x09BA56u, &old_guile_jump_kick_pick_table_data, 2, 1 },
	{ "old_guile_normal_state_table", 0x09BB06u, &old_guile_normal_state_table_data, 2, 1 },
	{ "old_guile_normal_stand_table", 0x09BB18u, &old_guile_normal_stand_table_data, 2, 1 },
	{ "old_guile_normal_stand_punch_table", 0x09BB2Au, &old_guile_normal_stand_punch_table_data, 2, 1 },
	{ "old_guile_crouch_light_punch_chain_table", 0x09BB46u, &old_guile_crouch_light_punch_chain_table_data, 2, 1 },
	{ "old_guile_crouch_light_kick_chain_table", 0x09BBBEu, &old_guile_crouch_light_kick_chain_table_data, 2, 1 },
	{ "old_guile_medium_throw_table", 0x09BBECu, &old_guile_medium_throw_table_data, 2, 1 },
	{ "old_guile_heavy_throw_table", 0x09BC70u, &old_guile_heavy_throw_table_data, 2, 1 },
	{ "old_guile_normal_stand_kick_table", 0x09BD14u, &old_guile_normal_stand_kick_table_data, 2, 1 },
	{ "old_guile_hop_table", 0x09BD2Eu, &old_guile_hop_table_data, 2, 1 },
	{ "old_guile_normal_plain_4_copy_b_table", 0x09BDBEu, &old_guile_normal_plain_4_copy_b_table_data, 2, 1 },
	{ "old_guile_normal_plain_2_table", 0x09BE36u, &old_guile_normal_plain_2_table_data, 2, 1 },
	{ "old_guile_normal_crouch_table", 0x09BE64u, &old_guile_normal_crouch_table_data, 2, 1 },
	{ "old_guile_normal_crouch_punch_table", 0x09BE76u, &old_guile_normal_crouch_punch_table_data, 2, 1 },
	{ "old_guile_chain_normal_step_table", 0x09BE88u, &old_guile_chain_normal_step_table_data, 2, 1 },
	{ "old_guile_stand_light_kick_chain_table", 0x09BEFAu, &old_guile_stand_light_kick_chain_table_data, 2, 1 },
	{ "old_guile_normal_crouch_kick_table", 0x09BF2Au, &old_guile_normal_crouch_kick_table_data, 2, 1 },
	{ "old_guile_stand_light_punch_chain_table", 0x09BF3Cu, &old_guile_stand_light_punch_chain_table_data, 2, 1 },
	{ "old_guile_normal_plain_table", 0x09BFB8u, &old_guile_normal_plain_table_data, 2, 1 },
	{ "old_guile_air_throw_table", 0x09C004u, &old_guile_air_throw_table_data, 2, 1 },
	{ "old_guile_air_punch_throw_table", 0x09C014u, &old_guile_air_punch_throw_table_data, 2, 1 },
	{ "old_guile_air_kick_throw_table", 0x09C0EEu, &old_guile_air_kick_throw_table_data, 2, 1 },
	{ "old_guile_special_move_state_table", 0x09C1CEu, &old_guile_special_move_state_table_data, 2, 1 },
	{ "old_guile_sonic_boom_table", 0x09C1DEu, &old_guile_sonic_boom_table_data, 2, 1 },
	{ "old_guile_flash_kick_table", 0x09C294u, &old_guile_flash_kick_table_data, 2, 1 },
	{ "old_guile_flash_kick_start_vel_x", 0x09C2E8u, &old_guile_flash_kick_start_vel_x_data, 2, 1 },
	{ "old_guile_flash_kick_start_vel_y", 0x09C2EEu, &old_guile_flash_kick_start_vel_y_data, 2, 1 },
	{ "old_guile_flash_kick_start_accel_y", 0x09C2F4u, &old_guile_flash_kick_start_accel_y_data, 2, 1 },
	{ "old_chun_kikoken_motion_table", 0x09C38Eu, &old_chun_kikoken_motion_table_data, 2, 1 },
	{ "old_chun_move_b0_windows", 0x09C3EEu, &old_chun_move_b0_windows_data, 1, 1 },
	{ "old_chun_kikoken_strength_pick_data", 0x09C4C2u, &old_chun_kikoken_strength_pick_data_data, 2, 1 },
	{ "old_chun_spinning_bird_kick_motion_table", 0x09C4FCu, &old_chun_spinning_bird_kick_motion_table_data, 2, 1 },
	{ "old_chun_spinning_bird_kick_motion_windows", 0x09C54Cu, &old_chun_spinning_bird_kick_motion_windows_data, 1, 1 },
	{ "old_chun_motion_driver_table", 0x09C6A8u, &old_chun_motion_driver_table_data, 2, 1 },
	{ "old_chun_input_edge_i_table", 0x09C7DAu, &old_chun_input_edge_i_table_data, 2, 1 },
	{ "old_chun_stand_punch_pick_table", 0x09C7EAu, &old_chun_stand_punch_pick_table_data, 2, 1 },
	{ "old_chun_stand_kick_pick_table", 0x09C894u, &old_chun_stand_kick_pick_table_data, 2, 1 },
	{ "old_chun_input_edge_j_table", 0x09C94Eu, &old_chun_input_edge_j_table_data, 2, 1 },
	{ "old_chun_input_edge_k_table", 0x09C9C0u, &old_chun_input_edge_k_table_data, 2, 1 },
	{ "old_chun_jump_punch_pick_table", 0x09C9E0u, &old_chun_jump_punch_pick_table_data, 2, 1 },
	{ "old_chun_jump_kick_pick_table", 0x09CA8Eu, &old_chun_jump_kick_pick_table_data, 2, 1 },
	{ "old_chun_normal_state_table", 0x09CB58u, &old_chun_normal_state_table_data, 2, 1 },
	{ "old_chun_normal_stand_table", 0x09CB6Au, &old_chun_normal_stand_table_data, 2, 1 },
	{ "old_chun_normal_stand_punch_table", 0x09CB7Cu, &old_chun_normal_stand_punch_table_data, 2, 1 },
	{ "old_chun_normal_plain_table", 0x09CB98u, &old_chun_normal_plain_table_data, 2, 1 },
	{ "old_chun_anim_group", 0x09CBBCu, &old_chun_anim_group_data, 2, 1 },
	{ "old_chun_throw_step_table", 0x09CC4Au, &old_chun_throw_step_table_data, 2, 1 },
	{ "old_chun_normal_stand_kick_table", 0x09CCFCu, &old_chun_normal_stand_kick_table_data, 2, 1 },
	{ "old_chun_kick_hop_table", 0x09CD18u, &old_chun_kick_hop_table_data, 2, 1 },
	{ "old_chun_flip_kick_table", 0x09CD90u, &old_chun_flip_kick_table_data, 2, 1 },
	{ "old_chun_normal_crouch_table", 0x09CDFCu, &old_chun_normal_crouch_table_data, 2, 1 },
	{ "old_chun_normal_crouch_step_table", 0x09CE0Eu, &old_chun_normal_crouch_step_table_data, 2, 1 },
	{ "old_chun_normal_jump_table", 0x09CE20u, &old_chun_normal_jump_table_data, 2, 1 },
	{ "old_chun_air_throw_table", 0x09CE30u, &old_chun_air_throw_table_data, 2, 1 },
	{ "old_chun_special_move_state_table", 0x09CF8Au, &old_chun_special_move_state_table_data, 2, 1 },
	{ "old_chun_kikoken_table", 0x09CF9Cu, &old_chun_kikoken_table_data, 2, 1 },
	{ "old_chun_spinning_bird_kick_table", 0x09D056u, &old_chun_spinning_bird_kick_table_data, 2, 1 },
	{ "old_chun_spinning_bird_kick_leap_spinning_bird_kick_speed", 0x09D066u, &old_chun_spinning_bird_kick_leap_spinning_bird_kick_speed_data, 2, 1 },
	{ "old_chun_spinning_bird_kick_leap_spinning_bird_kick_accel", 0x09D06Cu, &old_chun_spinning_bird_kick_leap_spinning_bird_kick_accel_data, 2, 1 },
	{ "old_chun_spinning_bird_kick_leap_spinning_bird_kick_duration", 0x09D072u, &old_chun_spinning_bird_kick_leap_spinning_bird_kick_duration_data, 2, 1 },
	{ "old_chun_spin_frame_set_data", 0x09D120u, &old_chun_spin_frame_set_data_data, 2, 1 },
	{ "old_chun_spinning_bird_kick_substate_table", 0x09D216u, &old_chun_spinning_bird_kick_substate_table_data, 2, 1 },
	{ "old_chun_spinning_bird_kick_sub_2_data", 0x09D2BEu, &old_chun_spinning_bird_kick_sub_2_data_data, 1, 1 },
	{ "old_chun_hyakuretsu_kyaku_table", 0x09D38Eu, &old_chun_hyakuretsu_kyaku_table_data, 2, 1 },
	{ "old_chun_hyakuretsu_kyaku_sub_4_data", 0x09D45Eu, &old_chun_hyakuretsu_kyaku_sub_4_data_data, 1, 1 },
	{ "old_zangief_reversal_entry_e_table", 0x09D5B4u, &old_zangief_reversal_entry_e_table_data, 2, 1 },
	{ "old_zangief_spinning_pile_driver_motion_table", 0x09D606u, &old_zangief_spinning_pile_driver_motion_table_data, 2, 1 },
	{ "old_zangief_spin_second_dir_data", 0x09D688u, &old_zangief_spin_second_dir_data_data, 1, 1 },
	{ "old_zangief_spinning_pile_driver_motion_2_spinning_pile_driver_first_dir_data", 0x09D689u, &old_zangief_spinning_pile_driver_motion_2_spinning_pile_driver_first_dir_data_data, 1, 1 },
	{ "old_zangief_spin_next_dir_data", 0x09D6B4u, &old_zangief_spin_next_dir_data_data, 1, 1 },
	{ "old_zangief_spinning_pile_driver_motion_6_data", 0x09D6E6u, &old_zangief_spinning_pile_driver_motion_6_data_data, 1, 1 },
	{ "old_zangief_grab_throw_id", 0x09D7C8u, &old_zangief_grab_throw_id_data, 1, 1 },
	{ "old_zangief_spinning_pile_driver_motion_windows", 0x09D87Au, &old_zangief_spinning_pile_driver_motion_windows_data, 1, 1 },
	{ "old_zangief_motion_driver_table", 0x09D8A8u, &old_zangief_motion_driver_table_data, 2, 1 },
	{ "old_zangief_spin_dir_b_data", 0x09D92Au, &old_zangief_spin_dir_b_data_data, 1, 1 },
	{ "old_zangief_spin_dir_b_flying_power_bomb_first_dir_data", 0x09D92Bu, &old_zangief_spin_dir_b_flying_power_bomb_first_dir_data_data, 1, 1 },
	{ "old_zangief_spin_dir_c_data", 0x09D956u, &old_zangief_spin_dir_c_data_data, 1, 1 },
	{ "old_zangief_spin_last_dir_data", 0x09D988u, &old_zangief_spin_last_dir_data_data, 1, 1 },
	{ "old_zangief_flying_power_bomb_strength_data", 0x09DA56u, &old_zangief_flying_power_bomb_strength_data_data, 1, 1 },
	{ "old_zangief_spin_windows", 0x09DAB0u, &old_zangief_spin_windows_data, 1, 1 },
	{ "old_zangief_input_edge_i_table", 0x09DAEEu, &old_zangief_input_edge_i_table_data, 2, 1 },
	{ "old_zangief_stand_punch_pick_table", 0x09DAFEu, &old_zangief_stand_punch_pick_table_data, 2, 1 },
	{ "old_zangief_crouch_punch_pick_table", 0x09DBA2u, &old_zangief_crouch_punch_pick_table_data, 2, 1 },
	{ "old_zangief_input_edge_j_table", 0x09DC5Au, &old_zangief_input_edge_j_table_data, 2, 1 },
	{ "old_zangief_stand_kick_pick_table", 0x09DC6Au, &old_zangief_stand_kick_pick_table_data, 2, 1 },
	{ "old_zangief_input_edge_k_table", 0x09DD74u, &old_zangief_input_edge_k_table_data, 2, 1 },
	{ "old_zangief_jump_punch_pick_table", 0x09DD98u, &old_zangief_jump_punch_pick_table_data, 2, 1 },
	{ "old_zangief_jump_kick_pick_table", 0x09DE88u, &old_zangief_jump_kick_pick_table_data, 2, 1 },
	{ "old_zangief_normal_state_table", 0x09DF7Cu, &old_zangief_normal_state_table_data, 2, 1 },
	{ "old_zangief_normal_stand_table", 0x09DF8Eu, &old_zangief_normal_stand_table_data, 2, 1 },
	{ "old_zangief_normal_stand_punch_table", 0x09DFA0u, &old_zangief_normal_stand_punch_table_data, 2, 1 },
	{ "old_zangief_normal_plain_table", 0x09DFB8u, &old_zangief_normal_plain_table_data, 2, 1 },
	{ "old_zangief_anim_group", 0x09DFD8u, &old_zangief_anim_group_data, 2, 1 },
	{ "old_zangief_hold_throw_table", 0x09E068u, &old_zangief_hold_throw_table_data, 2, 1 },
	{ "old_zangief_normal_action_stand_punch_action_step_a_start_mash_counter", 0x09E0AAu, &old_zangief_normal_action_stand_punch_action_step_a_start_mash_counter_data, 1, 1 },
	{ "old_zangief_normal_action_stand_punch_action_step_a_start_hold_move_mash_counter", 0x09E0AEu, &old_zangief_normal_action_stand_punch_action_step_a_start_hold_move_mash_counter_data, 1, 1 },
	{ "old_zangief_normal_action_stand_punch_action_step_a_start_hold_timer", 0x09E0B2u, &old_zangief_normal_action_stand_punch_action_step_a_start_hold_timer_data, 2, 1 },
	{ "old_zangief_hold_mash_data", 0x09E0B8u, &old_zangief_hold_mash_data_data, 1, 1 },
	{ "old_zangief_hold_mash_data_2", 0x09E0BCu, &old_zangief_hold_mash_data_2_data, 1, 1 },
	{ "old_zangief_hold_mash_data_3", 0x09E0C0u, &old_zangief_hold_mash_data_3_data, 1, 1 },
	{ "old_zangief_hold_mash_data_4", 0x09E0C4u, &old_zangief_hold_mash_data_4_data, 4, 1 },
	{ "old_zangief_hold_mash_data_5", 0x09E0D0u, &old_zangief_hold_mash_data_5_data, 1, 1 },
	{ "old_zangief_normal_action_stand_punch_action_step_a_start_pending_damage_class", 0x09E0D4u, &old_zangief_normal_action_stand_punch_action_step_a_start_pending_damage_class_data, 1, 1 },
	{ "old_zangief_normal_action_stand_punch_action_step_a_start_anim_group", 0x09E0D8u, &old_zangief_normal_action_stand_punch_action_step_a_start_anim_group_data, 2, 1 },
	{ "old_zangief_punch_leap_table", 0x09E18Cu, &old_zangief_punch_leap_table_data, 2, 1 },
	{ "old_zangief_normal_stand_kick_table", 0x09E2C2u, &old_zangief_normal_stand_kick_table_data, 2, 1 },
	{ "old_zangief_kick_throw_table", 0x09E2DEu, &old_zangief_kick_throw_table_data, 2, 1 },
	{ "old_zangief_normal_crouch_table", 0x09E3F0u, &old_zangief_normal_crouch_table_data, 2, 1 },
	{ "old_zangief_normal_crouch_punch_table", 0x09E402u, &old_zangief_normal_crouch_punch_table_data, 2, 1 },
	{ "old_zangief_normal_crouch_kick_table", 0x09E418u, &old_zangief_normal_crouch_kick_table_data, 2, 1 },
	{ "old_zangief_normal_jump_table", 0x09E42Au, &old_zangief_normal_jump_table_data, 2, 1 },
	{ "old_zangief_punch_air_throw_table", 0x09E43Au, &old_zangief_punch_air_throw_table_data, 2, 1 },
	{ "old_zangief_kick_air_throw_table", 0x09E50Cu, &old_zangief_kick_air_throw_table_data, 2, 1 },
	{ "old_zangief_special_move_state_table", 0x09E5DCu, &old_zangief_special_move_state_table_data, 2, 1 },
	{ "old_zangief_double_lariat_table", 0x09E5F0u, &old_zangief_double_lariat_table_data, 2, 1 },
	{ "old_zangief_quick_double_lariat_table", 0x09E686u, &old_zangief_quick_double_lariat_table_data, 2, 1 },
	{ "old_zangief_spinning_pile_driver_table_2", 0x09E71Cu, &old_zangief_spinning_pile_driver_table_2_data, 2, 1 },
	{ "old_zangief_cpu_kick_takeoff_vel_x", 0x09E77Eu, &old_zangief_cpu_kick_takeoff_vel_x_data, 2, 1 },
	{ "old_zangief_cpu_kick_takeoff_accel_x", 0x09E780u, &old_zangief_cpu_kick_takeoff_accel_x_data, 2, 1 },
	{ "old_zangief_cpu_kick_takeoff_vel_y", 0x09E782u, &old_zangief_cpu_kick_takeoff_vel_y_data, 2, 1 },
	{ "old_zangief_cpu_kick_takeoff_accel_y", 0x09E784u, &old_zangief_cpu_kick_takeoff_accel_y_data, 2, 1 },
	{ "old_zangief_cpu_normal_e_phase_2_sub_8_data", 0x09E84Au, &old_zangief_cpu_normal_e_phase_2_sub_8_data_data, 1, 1 },
	{ "old_zangief_cpu_kick_hit_damage_variance_row", 0x09E84Eu, &old_zangief_cpu_kick_hit_damage_variance_row_data, 1, 1 },
	{ "old_zangief_cpu_kick_hit_damage_variance_row_hurt", 0x09E84Fu, &old_zangief_cpu_kick_hit_damage_variance_row_hurt_data, 1, 1 },
	{ "old_zangief_punch_throw_check_table", 0x09E8C8u, &old_zangief_punch_throw_check_table_data, 2, 1 },
	{ "old_zangief_spinning_pile_driver_table", 0x09E97Eu, &old_zangief_spinning_pile_driver_table_data, 2, 1 },
	{ "old_zangief_spinning_pile_driver_sub_0_data", 0x09E99Cu, &old_zangief_spinning_pile_driver_sub_0_data_data, 1, 1 },
	{ "old_zangief_flying_power_bomb_table", 0x09E9D8u, &old_zangief_flying_power_bomb_table_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_substate_table", 0x09E9EAu, &old_zangief_flying_power_bomb_substate_table_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_by_grab_table", 0x09EB8Au, &old_zangief_flying_power_bomb_by_grab_table_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_strength_0_start_flying_power_bomb_timer", 0x09EBDEu, &old_zangief_flying_power_bomb_strength_0_start_flying_power_bomb_timer_data, 1, 1 },
	{ "old_zangief_flying_power_bomb_strength_0_start_vel_x", 0x09EBE2u, &old_zangief_flying_power_bomb_strength_0_start_vel_x_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_strength_0_start_accel_x", 0x09EBE4u, &old_zangief_flying_power_bomb_strength_0_start_accel_x_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_strength_0_start_flying_power_bomb_reach", 0x09EBEEu, &old_zangief_flying_power_bomb_strength_0_start_flying_power_bomb_reach_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_move_state_99_0_sub_2_data", 0x09EBF4u, &old_zangief_flying_power_bomb_move_state_99_0_sub_2_data_data, 1, 1 },
	{ "old_zangief_flying_power_bomb_by_grab_table_2", 0x09ECBAu, &old_zangief_flying_power_bomb_by_grab_table_2_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_move_state_99_0_sub_2_b_data", 0x09ED26u, &old_zangief_flying_power_bomb_move_state_99_0_sub_2_b_data_data, 1, 1 },
	{ "old_zangief_flying_power_bomb_strength_0_takeoff_vel_x", 0x09ED9Cu, &old_zangief_flying_power_bomb_strength_0_takeoff_vel_x_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_strength_0_takeoff_accel_x", 0x09ED9Eu, &old_zangief_flying_power_bomb_strength_0_takeoff_accel_x_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_strength_0_takeoff_vel_y", 0x09EDA0u, &old_zangief_flying_power_bomb_strength_0_takeoff_vel_y_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_strength_0_takeoff_accel_y", 0x09EDA2u, &old_zangief_flying_power_bomb_strength_0_takeoff_accel_y_data, 2, 1 },
	{ "old_zangief_flying_power_bomb_move_state_99_0_sub_e_data", 0x09EE9Eu, &old_zangief_flying_power_bomb_move_state_99_0_sub_e_data_data, 1, 1 },
	{ "old_zangief_flying_power_bomb_slam_damage_variance_row_hurt", 0x09EE9Fu, &old_zangief_flying_power_bomb_slam_damage_variance_row_hurt_data, 1, 1 },
	{ "old_zangief_atomic_suplex_slam_data_2", 0x09EEA4u, &old_zangief_atomic_suplex_slam_data_2_data, 1, 1 },
	{ "old_dhalsim_reversal_entry_e_table", 0x09EF9Au, &old_dhalsim_reversal_entry_e_table_data, 2, 1 },
	{ "old_dhalsim_yoga_teleport_motion_table", 0x09EFAEu, &old_dhalsim_yoga_teleport_motion_table_data, 2, 1 },
	{ "old_dhalsim_yoga_teleport_window_pick_yoga_teleport_motion_window", 0x09F0FEu, &old_dhalsim_yoga_teleport_window_pick_yoga_teleport_motion_window_data, 1, 1 },
	{ "old_dhalsim_move_dispatch_84_table", 0x09F176u, &old_dhalsim_move_dispatch_84_table_data, 2, 1 },
	{ "old_dhalsim_strength_pick_84_data", 0x09F2A2u, &old_dhalsim_strength_pick_84_data_data, 2, 1 },
	{ "old_dhalsim_yoga_flame_data", 0x09F2B8u, &old_dhalsim_yoga_flame_data_data, 1, 1 },
	{ "old_dhalsim_motion_driver_table", 0x09F30Eu, &old_dhalsim_motion_driver_table_data, 2, 1 },
	{ "old_dhalsim_strength_pick_data", 0x09F3FEu, &old_dhalsim_strength_pick_data_data, 2, 1 },
	{ "old_dhalsim_yoga_fire_motion_windows", 0x09F414u, &old_dhalsim_yoga_fire_motion_windows_data, 1, 1 },
	{ "old_dhalsim_input_edge_i_table", 0x09F47Cu, &old_dhalsim_input_edge_i_table_data, 2, 1 },
	{ "old_dhalsim_stand_punch_pick_table", 0x09F48Cu, &old_dhalsim_stand_punch_pick_table_data, 2, 1 },
	{ "old_dhalsim_stand_kick_pick_table", 0x09F518u, &old_dhalsim_stand_kick_pick_table_data, 2, 1 },
	{ "old_dhalsim_input_edge_j_table", 0x09F588u, &old_dhalsim_input_edge_j_table_data, 2, 1 },
	{ "old_dhalsim_crouch_punch_pick_table", 0x09F598u, &old_dhalsim_crouch_punch_pick_table_data, 2, 1 },
	{ "old_dhalsim_crouch_kick_pick_table", 0x09F5EAu, &old_dhalsim_crouch_kick_pick_table_data, 2, 1 },
	{ "normal_action_mode_dispatch_n_table", 0x09F68Cu, &normal_action_mode_dispatch_n_table_data, 2, 1 },
	{ "old_dhalsim_normal_stand_table", 0x09F69Eu, &old_dhalsim_normal_stand_table_data, 2, 1 },
	{ "old_dhalsim_normal_stand_punch_table", 0x09F6B0u, &old_dhalsim_normal_stand_punch_table_data, 2, 1 },
	{ "substate_dispatch_arm_2a_table", 0x09F6CCu, &substate_dispatch_arm_2a_table_data, 2, 1 },
	{ "action_anim_set_by_mode_f_data", 0x09F6EEu, &action_anim_set_by_mode_f_data_data, 2, 1 },
	{ "old_dhalsim_normal_action_stand_punch_action_step_c_table", 0x09F710u, &old_dhalsim_normal_action_stand_punch_action_step_c_table_data, 2, 1 },
	{ "old_dhalsim_normal_action_stand_punch_action_step_e_table", 0x09F7A6u, &old_dhalsim_normal_action_stand_punch_action_step_e_table_data, 2, 1 },
	{ "old_dhalsim_normal_stand_kick_table", 0x09F834u, &old_dhalsim_normal_stand_kick_table_data, 2, 1 },
	{ "old_dhalsim_normal_crouch_table", 0x09F84Cu, &old_dhalsim_normal_crouch_table_data, 2, 1 },
	{ "old_dhalsim_normal_crouch_punch_table", 0x09F85Eu, &old_dhalsim_normal_crouch_punch_table_data, 2, 1 },
	{ "old_dhalsim_normal_crouch_kick_table", 0x09F876u, &old_dhalsim_normal_crouch_kick_table_data, 2, 1 },
	{ "old_dhalsim_normal_action_crouch_kick_action_step_0_table", 0x09F88Cu, &old_dhalsim_normal_action_crouch_kick_action_step_0_table_data, 2, 1 },
	{ "old_dhalsim_slide_start_data", 0x09F8C8u, &old_dhalsim_slide_start_data_data, 2, 1 },
	{ "old_dhalsim_drill_table", 0x09F92Cu, &old_dhalsim_drill_table_data, 2, 1 },
	{ "old_dhalsim_special_move_state_table", 0x09F9D8u, &old_dhalsim_special_move_state_table_data, 2, 1 },
	{ "old_dhalsim_yoga_teleport_table", 0x09F9EAu, &old_dhalsim_yoga_teleport_table_data, 2, 1 },
	{ "old_dhalsim_teleport_target_x_data", 0x09FA94u, &old_dhalsim_teleport_target_x_data_data, 2, 1 },
	{ "old_dhalsim_yoga_fire_table", 0x09FB0Au, &old_dhalsim_yoga_fire_table_data, 2, 1 },
	{ "old_dhalsim_yoga_flame_table", 0x09FBDEu, &old_dhalsim_yoga_flame_table_data, 2, 1 },
	{ "old_dictator_devil_reverse_motion_table", 0x09FCE2u, &old_dictator_devil_reverse_motion_table_data, 2, 1 },
	{ "old_dictator_move_ac_windows", 0x09FD42u, &old_dictator_move_ac_windows_data, 1, 1 },
	{ "old_dictator_strength_pick_data", 0x09FE0Cu, &old_dictator_strength_pick_data_data, 2, 1 },
	{ "old_dictator_psycho_crusher_motion_table", 0x09FE52u, &old_dictator_psycho_crusher_motion_table_data, 2, 1 },
	{ "old_dictator_psycho_crusher_motion_window_seed_random_data", 0x09FEA2u, &old_dictator_psycho_crusher_motion_window_seed_random_data_data, 1, 1 },
	{ "old_dictator_double_knee_press_motion_table", 0x09FFAEu, &old_dictator_double_knee_press_motion_table_data, 2, 1 },
	{ "old_dictator_double_knee_press_motion_windows", 0x09FFFEu, &old_dictator_double_knee_press_motion_windows_data, 1, 1 },
	{ "old_dictator_motion_driver_table", 0x0A0116u, &old_dictator_motion_driver_table_data, 2, 1 },
	{ "old_dictator_charge_windows", 0x0A0168u, &old_dictator_charge_windows_data, 1, 1 },
	{ "old_dictator_reversal_entry_e_table", 0x0A028Eu, &old_dictator_reversal_entry_e_table_data, 2, 1 },
	{ "old_dictator_input_edge_i_table", 0x0A02B4u, &old_dictator_input_edge_i_table_data, 2, 1 },
	{ "old_dictator_stand_punch_pick_table", 0x0A02C4u, &old_dictator_stand_punch_pick_table_data, 2, 1 },
	{ "old_dictator_stand_kick_pick_table", 0x0A03A8u, &old_dictator_stand_kick_pick_table_data, 2, 1 },
	{ "old_dictator_normal_state_table", 0x0A04F2u, &old_dictator_normal_state_table_data, 2, 1 },
	{ "old_dictator_normal_stand_table", 0x0A0504u, &old_dictator_normal_stand_table_data, 2, 1 },
	{ "old_dictator_normal_start_table", 0x0A0520u, &old_dictator_normal_start_table_data, 2, 1 },
	{ "old_dictator_throw_step_table", 0x0A05E6u, &old_dictator_throw_step_table_data, 2, 1 },
	{ "old_dictator_slide_table", 0x0A068Au, &old_dictator_slide_table_data, 2, 1 },
	{ "slide_move_launch_b_vel_x", 0x0A06D6u, &slide_move_launch_b_vel_x_data, 2, 1 },
	{ "slide_move_launch_b_accel_x", 0x0A06D8u, &slide_move_launch_b_accel_x_data, 2, 1 },
	{ "old_dictator_special_move_state_table", 0x0A0726u, &old_dictator_special_move_state_table_data, 2, 1 },
	{ "old_dictator_devil_reverse_table", 0x0A074Eu, &old_dictator_devil_reverse_table_data, 2, 1 },
	{ "old_dictator_devil_reverse_start_data", 0x0A079Cu, &old_dictator_devil_reverse_start_data_data, 2, 1 },
	{ "old_dictator_devil_reverse_start_accel_x", 0x0A07BCu, &old_dictator_devil_reverse_start_accel_x_data, 2, 1 },
	{ "old_dictator_devil_reverse_start_vel_y", 0x0A07DCu, &old_dictator_devil_reverse_start_vel_y_data, 2, 1 },
	{ "old_dictator_devil_reverse_start_accel_y", 0x0A07E2u, &old_dictator_devil_reverse_start_accel_y_data, 2, 1 },
	{ "old_dictator_psycho_crusher_table", 0x0A0902u, &old_dictator_psycho_crusher_table_data, 2, 1 },
	{ "old_dictator_psycho_crusher_start_data", 0x0A0928u, &old_dictator_psycho_crusher_start_data_data, 2, 1 },
	{ "old_dictator_psycho_crusher_windup_vel_x", 0x0A099Eu, &old_dictator_psycho_crusher_windup_vel_x_data, 2, 1 },
	{ "old_dictator_psycho_crusher_windup_psycho_crusher_distance", 0x0A09A0u, &old_dictator_psycho_crusher_windup_psycho_crusher_distance_data, 2, 1 },
	{ "old_dictator_psycho_crusher_windup_psycho_crusher_frames", 0x0A09AAu, &old_dictator_psycho_crusher_windup_psycho_crusher_frames_data, 2, 1 },
	{ "old_dictator_double_knee_press_table", 0x0A0A60u, &old_dictator_double_knee_press_table_data, 2, 1 },
	{ "old_dictator_double_knee_press_launch_vel_x", 0x0A0AC4u, &old_dictator_double_knee_press_launch_vel_x_data, 2, 1 },
	{ "old_dictator_double_knee_press_launch_accel_x", 0x0A0AC6u, &old_dictator_double_knee_press_launch_accel_x_data, 2, 1 },
	{ "old_dictator_double_knee_press_launch_vel_y", 0x0A0AC8u, &old_dictator_double_knee_press_launch_vel_y_data, 2, 1 },
	{ "old_dictator_double_knee_press_launch_accel_y", 0x0A0ACAu, &old_dictator_double_knee_press_launch_accel_y_data, 2, 1 },
	{ "old_dictator_head_stomp_table", 0x0A0B22u, &old_dictator_head_stomp_table_data, 2, 1 },
	{ "old_dictator_head_stomp_follow_up_table", 0x0A0E0Eu, &old_dictator_head_stomp_follow_up_table_data, 2, 1 },
	{ "old_dictator_head_stomp_glide_table", 0x0A0E76u, &old_dictator_head_stomp_glide_table_data, 2, 1 },
	{ "old_sagat_reversal_entry_e_table", 0x0A0FC0u, &old_sagat_reversal_entry_e_table_data, 2, 1 },
	{ "old_sagat_tiger_knee_motion_table", 0x0A0FD6u, &old_sagat_tiger_knee_motion_table_data, 2, 1 },
	{ "old_sagat_tiger_knee_strength_pick_data", 0x0A10C0u, &old_sagat_tiger_knee_strength_pick_data_data, 2, 1 },
	{ "old_sagat_move_windows", 0x0A10D6u, &old_sagat_move_windows_data, 1, 1 },
	{ "old_sagat_tiger_uppercut_motion_table", 0x0A112Eu, &old_sagat_tiger_uppercut_motion_table_data, 2, 1 },
	{ "old_sagat_tiger_uppercut_strength_pick_data", 0x0A1212u, &old_sagat_tiger_uppercut_strength_pick_data_data, 2, 1 },
	{ "old_sagat_tiger_uppercut_motion_windows", 0x0A1228u, &old_sagat_tiger_uppercut_motion_windows_data, 1, 1 },
	{ "old_sagat_tiger_shot_motion_table", 0x0A1280u, &old_sagat_tiger_shot_motion_table_data, 2, 1 },
	{ "old_sagat_strength_pick_data", 0x0A1370u, &old_sagat_strength_pick_data_data, 2, 1 },
	{ "old_sagat_move_88_move_state_windows", 0x0A1386u, &old_sagat_move_88_move_state_windows_data, 1, 1 },
	{ "old_sagat_motion_driver_table", 0x0A13DEu, &old_sagat_motion_driver_table_data, 2, 1 },
	{ "old_sagat_tiger_knee_strength_pick_4_data", 0x0A14CEu, &old_sagat_tiger_knee_strength_pick_4_data_data, 2, 1 },
	{ "old_sagat_motion_8c_windows", 0x0A14E4u, &old_sagat_motion_8c_windows_data, 1, 1 },
	{ "old_sagat_input_edge_i_table", 0x0A154Cu, &old_sagat_input_edge_i_table_data, 2, 1 },
	{ "old_sagat_punch_pick_table", 0x0A155Cu, &old_sagat_punch_pick_table_data, 2, 1 },
	{ "old_sagat_normal_state_table", 0x0A169Au, &old_sagat_normal_state_table_data, 2, 1 },
	{ "old_sagat_normal_stand_table", 0x0A16ACu, &old_sagat_normal_stand_table_data, 2, 1 },
	{ "old_sagat_normal_run_table", 0x0A16C6u, &old_sagat_normal_run_table_data, 2, 1 },
	{ "old_sagat_throw_step_table", 0x0A178Cu, &old_sagat_throw_step_table_data, 2, 1 },
	{ "old_sagat_normal_crouch_table", 0x0A1800u, &old_sagat_normal_crouch_table_data, 2, 1 },
	{ "old_sagat_special_move_state_table", 0x0A181Eu, &old_sagat_special_move_state_table_data, 2, 1 },
	{ "old_sagat_tiger_knee_table", 0x0A1832u, &old_sagat_tiger_knee_table_data, 2, 1 },
	{ "old_sagat_tiger_knee_start_data", 0x0A183Eu, &old_sagat_tiger_knee_start_data_data, 2, 1 },
	{ "old_sagat_tiger_knee_start_accel_x", 0x0A1840u, &old_sagat_tiger_knee_start_accel_x_data, 2, 1 },
	{ "old_sagat_tiger_knee_start_vel_y", 0x0A1842u, &old_sagat_tiger_knee_start_vel_y_data, 2, 1 },
	{ "old_sagat_tiger_knee_start_accel_y", 0x0A1844u, &old_sagat_tiger_knee_start_accel_y_data, 2, 1 },
	{ "old_sagat_tiger_shot_table", 0x0A19BAu, &old_sagat_tiger_shot_table_data, 2, 1 },
	{ "old_sagat_tiger_uppercut_table", 0x0A1A88u, &old_sagat_tiger_uppercut_table_data, 2, 1 },
	{ "old_sagat_tiger_uppercut_start_data", 0x0A1B02u, &old_sagat_tiger_uppercut_start_data_data, 2, 0 },
	{ "old_sagat_tiger_uppercut_start_accel_x", 0x0A1B04u, &old_sagat_tiger_uppercut_start_accel_x_data, 2, 0 },
	{ "old_sagat_tiger_uppercut_start_vel_y", 0x0A1B06u, &old_sagat_tiger_uppercut_start_vel_y_data, 2, 0 },
	{ "old_sagat_tiger_uppercut_start_accel_y", 0x0A1B08u, &old_sagat_tiger_uppercut_start_accel_y_data, 2, 0 },
	{ "old_boxer_buffalo_headbutt_motion_table", 0x0A1BF6u, &old_boxer_buffalo_headbutt_motion_table_data, 2, 1 },
	{ "old_boxer_move_c0_windows", 0x0A1C56u, &old_boxer_move_c0_windows_data, 1, 1 },
	{ "old_boxer_dash_straight_motion_table", 0x0A1D5Eu, &old_boxer_dash_straight_motion_table_data, 2, 1 },
	{ "old_boxer_dash_straight_motion_window_seed_random_data", 0x0A1DAEu, &old_boxer_dash_straight_motion_window_seed_random_data_data, 1, 1 },
	{ "old_boxer_charge_command_step_table", 0x0A1EAEu, &old_boxer_charge_command_step_table_data, 2, 1 },
	{ "old_boxer_dash_upper_motion_windows", 0x0A1EFEu, &old_boxer_dash_upper_motion_windows_data, 1, 1 },
	{ "old_boxer_turn_punch_motion_table", 0x0A200Au, &old_boxer_turn_punch_motion_table_data, 2, 1 },
	{ "old_boxer_motion_driver_table", 0x0A210Cu, &old_boxer_motion_driver_table_data, 2, 1 },
	{ "old_boxer_reversal_check_table", 0x0A2212u, &old_boxer_reversal_check_table_data, 2, 1 },
	{ "old_boxer_input_edge_i_table", 0x0A2262u, &old_boxer_input_edge_i_table_data, 2, 1 },
	{ "old_boxer_attack_check_i_uint16_t_table", 0x0A230Eu, &old_boxer_attack_check_i_uint16_t_table_data, 2, 1 },
	{ "old_boxer_normal_step_alt_table", 0x0A240Cu, &old_boxer_normal_step_alt_table_data, 2, 1 },
	{ "old_boxer_normal_plain_table", 0x0A2426u, &old_boxer_normal_plain_table_data, 2, 1 },
	{ "old_boxer_throw_step_table", 0x0A24D0u, &old_boxer_throw_step_table_data, 2, 1 },
	{ "old_boxer_special_move_state_table", 0x0A2586u, &old_boxer_special_move_state_table_data, 2, 1 },
	{ "old_boxer_buffalo_headbutt_table", 0x0A259Au, &old_boxer_buffalo_headbutt_table_data, 2, 1 },
	{ "old_boxer_buffalo_headbutt_start_vel_x", 0x0A25E0u, &old_boxer_buffalo_headbutt_start_vel_x_data, 2, 1 },
	{ "old_boxer_buffalo_headbutt_start_vel_y", 0x0A25E2u, &old_boxer_buffalo_headbutt_start_vel_y_data, 2, 1 },
	{ "old_boxer_buffalo_headbutt_start_accel_x", 0x0A25E4u, &old_boxer_buffalo_headbutt_start_accel_x_data, 2, 1 },
	{ "old_boxer_buffalo_headbutt_start_accel_y", 0x0A25E6u, &old_boxer_buffalo_headbutt_start_accel_y_data, 2, 1 },
	{ "old_boxer_dash_table", 0x0A2698u, &old_boxer_dash_table_data, 2, 1 },
	{ "old_boxer_dash_straight_start_vel_x", 0x0A2714u, &old_boxer_dash_straight_start_vel_x_data, 2, 1 },
	{ "old_boxer_dash_straight_start_dash_straight_range", 0x0A271Au, &old_boxer_dash_straight_start_dash_straight_range_data, 2, 1 },
	{ "old_boxer_dash_straight_dash_accel_x", 0x0A2784u, &old_boxer_dash_straight_dash_accel_x_data, 2, 1 },
	{ "old_boxer_turn_punch_table", 0x0A27C0u, &old_boxer_turn_punch_table_data, 2, 1 },
	{ "old_boxer_turn_punch_sub_windows", 0x0A2814u, &old_boxer_turn_punch_sub_windows_data, 1, 1 },
	{ "old_boxer_turn_punch_hold_vel_x", 0x0A288Eu, &old_boxer_turn_punch_hold_vel_x_data, 2, 1 },
	{ "old_boxer_turn_punch_hold_accel_x", 0x0A2890u, &old_boxer_turn_punch_hold_accel_x_data, 2, 1 },
	{ "old_claw_move_dispatch_88_table", 0x0A2924u, &old_claw_move_dispatch_88_table_data, 2, 1 },
	{ "old_claw_move_88_move_state_windows", 0x0A2984u, &old_claw_move_88_move_state_windows_data, 1, 1 },
	{ "old_claw_strength_pick_data", 0x0A2A38u, &old_claw_strength_pick_data_data, 2, 1 },
	{ "old_claw_motion_driver_table", 0x0A2B3Cu, &old_claw_motion_driver_table_data, 2, 1 },
	{ "old_claw_charge_windows", 0x0A2B9Cu, &old_claw_charge_windows_data, 1, 1 },
	{ "old_claw_charge_ready_8d_data", 0x0A2C56u, &old_claw_charge_ready_8d_data_data, 2, 1 },
	{ "old_claw_move_dispatch_90_table", 0x0A2C9Eu, &old_claw_move_dispatch_90_table_data, 2, 1 },
	{ "old_claw_move_windows", 0x0A2CFEu, &old_claw_move_windows_data, 1, 1 },
	{ "old_claw_strength_pick_3_data", 0x0A2DC2u, &old_claw_strength_pick_3_data_data, 2, 1 },
	{ "old_claw_reversal_entry_e_table", 0x0A2E1Cu, &old_claw_reversal_entry_e_table_data, 2, 1 },
	{ "old_claw_input_edge_i_table", 0x0A2E44u, &old_claw_input_edge_i_table_data, 2, 1 },
	{ "old_claw_stand_punch_pick_table", 0x0A2E54u, &old_claw_stand_punch_pick_table_data, 2, 1 },
	{ "old_claw_stand_kick_pick_table", 0x0A2F18u, &old_claw_stand_kick_pick_table_data, 2, 1 },
	{ "old_claw_normal_state_table", 0x0A3078u, &old_claw_normal_state_table_data, 2, 1 },
	{ "old_claw_normal_stand_table", 0x0A308Cu, &old_claw_normal_stand_table_data, 2, 1 },
	{ "old_claw_normal_start_table", 0x0A30A8u, &old_claw_normal_start_table_data, 2, 1 },
	{ "old_claw_throw_step_table", 0x0A316Eu, &old_claw_throw_step_table_data, 2, 1 },
	{ "old_claw_normal_crouch_table", 0x0A31F2u, &old_claw_normal_crouch_table_data, 2, 1 },
	{ "old_claw_normal_crouch_table_2", 0x0A3206u, &old_claw_normal_crouch_table_2_data, 2, 1 },
	{ "old_claw_crouch_slide_table", 0x0A3218u, &old_claw_crouch_slide_table_data, 2, 1 },
	{ "old_claw_air_throw_table", 0x0A32B4u, &old_claw_air_throw_table_data, 2, 1 },
	{ "old_claw_special_move_state_table", 0x0A3344u, &old_claw_special_move_state_table_data, 2, 1 },
	{ "old_claw_rolling_crystal_flash_table", 0x0A335Au, &old_claw_rolling_crystal_flash_table_data, 2, 1 },
	{ "old_claw_flying_barcelona_attack_table", 0x0A3400u, &old_claw_flying_barcelona_attack_table_data, 2, 1 },
	{ "old_claw_barcelona_jump_table", 0x0A3412u, &old_claw_barcelona_jump_table_data, 2, 1 },
	{ "old_claw_barcelona_flight_table", 0x0A3530u, &old_claw_barcelona_flight_table_data, 2, 1 },
	{ "old_claw_izuna_drop_table", 0x0A3718u, &old_claw_izuna_drop_table_data, 2, 1 },
	{ "old_claw_sky_high_claw_table", 0x0A3858u, &old_claw_sky_high_claw_table_data, 2, 1 },
	{ "old_claw_sky_high_claw_dive_table", 0x0A3868u, &old_claw_sky_high_claw_dive_table_data, 2, 1 },
	{ "old_claw_sky_high_claw_sub_2_anim_start_vel_x", 0x0A38B0u, &old_claw_sky_high_claw_sub_2_anim_start_vel_x_data, 2, 1 },
	{ "old_claw_sky_high_claw_sub_2_anim_start_vel_y", 0x0A38B2u, &old_claw_sky_high_claw_sub_2_anim_start_vel_y_data, 2, 1 },
	{ "old_claw_sky_high_claw_sub_2_anim_start_accel_x", 0x0A38B4u, &old_claw_sky_high_claw_sub_2_anim_start_accel_x_data, 2, 1 },
	{ "old_claw_sky_high_claw_sub_2_anim_start_accel_y", 0x0A38B6u, &old_claw_sky_high_claw_sub_2_anim_start_accel_y_data, 2, 1 },
	{ "old_claw_sky_high_claw_flight_data", 0x0A38C8u, &old_claw_sky_high_claw_flight_data_data, 2, 1 },
	{ "old_claw_back_flip_punches_table", 0x0A3A40u, &old_claw_back_flip_punches_table_data, 2, 1 },
	{ "old_claw_back_flip_kicks_table", 0x0A3B2Eu, &old_claw_back_flip_kicks_table_data, 2, 1 },
	{ "old_cammy_reversal_entry_e_table", 0x0A3C04u, &old_cammy_reversal_entry_e_table_data, 2, 1 },
	{ "old_cammy_cannon_spike_motion_table", 0x0A3C18u, &old_cammy_cannon_spike_motion_table_data, 2, 1 },
	{ "old_cammy_cannon_spike_strength_pick_data", 0x0A3D02u, &old_cammy_cannon_spike_strength_pick_data_data, 2, 1 },
	{ "old_cammy_move_windows", 0x0A3D18u, &old_cammy_move_windows_data, 1, 1 },
	{ "old_cammy_spiral_arrow_motion_table", 0x0A3D76u, &old_cammy_spiral_arrow_motion_table_data, 2, 1 },
	{ "old_cammy_strength_pick_data", 0x0A3E66u, &old_cammy_strength_pick_data_data, 2, 1 },
	{ "old_cammy_spiral_arrow_motion_spiral_arrow_motion_window", 0x0A3E7Cu, &old_cammy_spiral_arrow_motion_spiral_arrow_motion_window_data, 1, 1 },
	{ "old_cammy_motion_driver_table", 0x0A3ED6u, &old_cammy_motion_driver_table_data, 2, 1 },
	{ "old_cammy_spinning_knuckle_strength_pick_data", 0x0A3FC0u, &old_cammy_spinning_knuckle_strength_pick_data_data, 2, 1 },
	{ "old_cammy_motion_a2_windows", 0x0A3FD6u, &old_cammy_motion_a2_windows_data, 1, 1 },
	{ "old_cammy_input_edge_i_table", 0x0A4044u, &old_cammy_input_edge_i_table_data, 2, 1 },
	{ "old_cammy_stand_punch_pick_table", 0x0A4054u, &old_cammy_stand_punch_pick_table_data, 2, 1 },
	{ "old_cammy_stand_kick_pick_table", 0x0A4144u, &old_cammy_stand_kick_pick_table_data, 2, 1 },
	{ "old_cammy_input_edge_k_table", 0x0A42BEu, &old_cammy_input_edge_k_table_data, 2, 1 },
	{ "old_cammy_jump_normal_pick_table", 0x0A42DEu, &old_cammy_jump_normal_pick_table_data, 2, 1 },
	{ "old_cammy_attack_check_k_kick_table", 0x0A436Au, &old_cammy_attack_check_k_kick_table_data, 2, 1 },
	{ "old_cammy_normal_state_table", 0x0A4416u, &old_cammy_normal_state_table_data, 2, 1 },
	{ "old_cammy_normal_stand_table", 0x0A4428u, &old_cammy_normal_stand_table_data, 2, 1 },
	{ "old_cammy_normal_stand_punch_table", 0x0A443Au, &old_cammy_normal_stand_punch_table_data, 2, 1 },
	{ "old_cammy_normal_step_table", 0x0A4456u, &old_cammy_normal_step_table_data, 2, 1 },
	{ "old_cammy_normal_crouch_table", 0x0A4472u, &old_cammy_normal_crouch_table_data, 2, 1 },
	{ "old_cammy_air_throw_table", 0x0A4484u, &old_cammy_air_throw_table_data, 2, 1 },
	{ "old_cammy_normal_plain_table", 0x0A4494u, &old_cammy_normal_plain_table_data, 2, 1 },
	{ "old_cammy_normal_step_phase_animation_start_b_normal_anim_group", 0x0A44BAu, &old_cammy_normal_step_phase_animation_start_b_normal_anim_group_data, 2, 1 },
	{ "old_cammy_punch_throw_table", 0x0A46D8u, &old_cammy_punch_throw_table_data, 2, 1 },
	{ "old_cammy_kick_throw_table", 0x0A47A2u, &old_cammy_kick_throw_table_data, 2, 1 },
	{ "old_cammy_air_punch_throw_table", 0x0A48EAu, &old_cammy_air_punch_throw_table_data, 2, 1 },
	{ "old_cammy_air_kick_throw_table", 0x0A49A6u, &old_cammy_air_kick_throw_table_data, 2, 1 },
	{ "old_cammy_special_move_state_table", 0x0A4AE2u, &old_cammy_special_move_state_table_data, 2, 1 },
	{ "old_cammy_spiral_arrow_table", 0x0A4AF4u, &old_cammy_spiral_arrow_table_data, 2, 1 },
	{ "old_cammy_spiral_arrow_takeoff_vel_x", 0x0A4B72u, &old_cammy_spiral_arrow_takeoff_vel_x_data, 2, 1 },
	{ "old_cammy_spiral_arrow_takeoff_accel_x", 0x0A4B74u, &old_cammy_spiral_arrow_takeoff_accel_x_data, 2, 1 },
	{ "old_cammy_spiral_arrow_takeoff_vel_y", 0x0A4B76u, &old_cammy_spiral_arrow_takeoff_vel_y_data, 2, 1 },
	{ "old_cammy_spiral_arrow_takeoff_accel_y", 0x0A4B78u, &old_cammy_spiral_arrow_takeoff_accel_y_data, 2, 1 },
	{ "old_cammy_spiral_arrow_sub_4_data", 0x0A4BF0u, &old_cammy_spiral_arrow_sub_4_data_data, 2, 1 },
	{ "old_cammy_spiral_arrow_land_accel_x", 0x0A4BF2u, &old_cammy_spiral_arrow_land_accel_x_data, 2, 1 },
	{ "old_cammy_projectile_random_data", 0x0A4C88u, &old_cammy_projectile_random_data_data, 1, 1 },
	{ "old_cammy_projectile_random_data_2", 0x0A4C90u, &old_cammy_projectile_random_data_2_data, 2, 1 },
	{ "old_cammy_cannon_spike_table", 0x0A4CBAu, &old_cammy_cannon_spike_table_data, 2, 1 },
	{ "old_cammy_cannon_spike_takeoff_vel_x", 0x0A4D3Au, &old_cammy_cannon_spike_takeoff_vel_x_data, 2, 1 },
	{ "old_cammy_cannon_spike_takeoff_accel_x", 0x0A4D3Cu, &old_cammy_cannon_spike_takeoff_accel_x_data, 2, 1 },
	{ "old_cammy_cannon_spike_takeoff_vel_y", 0x0A4D3Eu, &old_cammy_cannon_spike_takeoff_vel_y_data, 2, 1 },
	{ "old_cammy_cannon_spike_takeoff_accel_y", 0x0A4D40u, &old_cammy_cannon_spike_takeoff_accel_y_data, 2, 1 },
	{ "old_cammy_cannon_spike_sub_2_data", 0x0A4D52u, &old_cammy_cannon_spike_sub_2_data_data, 1, 1 },
	{ "old_cammy_cannon_spike_sub_4_data", 0x0A4D9Cu, &old_cammy_cannon_spike_sub_4_data_data, 2, 1 },
	{ "old_cammy_cannon_spike_flight_vel_y", 0x0A4DA2u, &old_cammy_cannon_spike_flight_vel_y_data, 2, 1 },
	{ "old_cammy_cannon_spike_flight_accel_y", 0x0A4DA4u, &old_cammy_cannon_spike_flight_accel_y_data, 2, 1 },
	{ "old_cammy_cannon_spike_sub_6_data", 0x0A4E08u, &old_cammy_cannon_spike_sub_6_data_data, 2, 1 },
	{ "old_cammy_spinning_knuckle_table", 0x0A4E9Cu, &old_cammy_spinning_knuckle_table_data, 2, 1 },
	{ "old_cammy_spinning_knuckle_takeoff_vel_x", 0x0A4EF6u, &old_cammy_spinning_knuckle_takeoff_vel_x_data, 2, 1 },
	{ "old_cammy_spinning_knuckle_takeoff_accel_x", 0x0A4EF8u, &old_cammy_spinning_knuckle_takeoff_accel_x_data, 2, 1 },
	{ "old_cammy_spinning_knuckle_takeoff_vel_y", 0x0A4EFAu, &old_cammy_spinning_knuckle_takeoff_vel_y_data, 2, 1 },
	{ "old_cammy_spinning_knuckle_takeoff_accel_y", 0x0A4EFCu, &old_cammy_spinning_knuckle_takeoff_accel_y_data, 2, 1 },
	{ "old_hawk_reversal_entry_e_table", 0x0A4FD8u, &old_hawk_reversal_entry_e_table_data, 2, 1 },
	{ "old_hawk_tomahawk_buster_motion_table", 0x0A4FECu, &old_hawk_tomahawk_buster_motion_table_data, 2, 1 },
	{ "old_hawk_tomahawk_buster_strength_pick_data", 0x0A505Cu, &old_hawk_tomahawk_buster_strength_pick_data_data, 2, 1 },
	{ "old_hawk_move_windows", 0x0A5104u, &old_hawk_move_windows_data, 1, 1 },
	{ "old_hawk_move_dispatch_9a_table", 0x0A51A2u, &old_hawk_move_dispatch_9a_table_data, 2, 1 },
	{ "old_hawk_move_9a_2_data", 0x0A5224u, &old_hawk_move_9a_2_data_data, 1, 1 },
	{ "old_hawk_mexican_typhoon_motion_2_mexican_typhoon_rotation_data", 0x0A5225u, &old_hawk_mexican_typhoon_motion_2_mexican_typhoon_rotation_data_data, 1, 1 },
	{ "old_hawk_move_9a_4_data", 0x0A5250u, &old_hawk_move_9a_4_data_data, 1, 1 },
	{ "old_hawk_move_9a_6_data", 0x0A5282u, &old_hawk_move_9a_6_data_data, 1, 1 },
	{ "old_hawk_move_9a_windows", 0x0A532Cu, &old_hawk_move_9a_windows_data, 1, 1 },
	{ "old_hawk_input_edge_i_table", 0x0A53B2u, &old_hawk_input_edge_i_table_data, 2, 1 },
	{ "old_hawk_stand_punch_pick_table", 0x0A53C2u, &old_hawk_stand_punch_pick_table_data, 2, 1 },
	{ "old_hawk_stand_kick_pick_table", 0x0A5496u, &old_hawk_stand_kick_pick_table_data, 2, 1 },
	{ "old_hawk_input_edge_j_table", 0x0A5564u, &old_hawk_input_edge_j_table_data, 2, 1 },
	{ "old_hawk_input_edge_k_table", 0x0A55C6u, &old_hawk_input_edge_k_table_data, 2, 1 },
	{ "old_hawk_jump_punch_pick_table", 0x0A55E6u, &old_hawk_jump_punch_pick_table_data, 2, 1 },
	{ "old_hawk_jump_kick_pick_table", 0x0A5668u, &old_hawk_jump_kick_pick_table_data, 2, 1 },
	{ "old_hawk_normal_state_table", 0x0A56CEu, &old_hawk_normal_state_table_data, 2, 1 },
	{ "old_hawk_normal_stand_table", 0x0A56DEu, &old_hawk_normal_stand_table_data, 2, 1 },
	{ "old_hawk_normal_stand_punch_table", 0x0A56F0u, &old_hawk_normal_stand_punch_table_data, 2, 1 },
	{ "old_hawk_normal_stand_kick_table", 0x0A570Eu, &old_hawk_normal_stand_kick_table_data, 2, 1 },
	{ "old_hawk_normal_crouch_table", 0x0A573Au, &old_hawk_normal_crouch_table_data, 2, 1 },
	{ "old_hawk_normal_plain_table", 0x0A574Cu, &old_hawk_normal_plain_table_data, 2, 1 },
	{ "old_hawk_normal_action_phase_animation_start_b_normal_anim_group", 0x0A5772u, &old_hawk_normal_action_phase_animation_start_b_normal_anim_group_data, 2, 1 },
	{ "old_hawk_punch_throw_table", 0x0A5800u, &old_hawk_punch_throw_table_data, 2, 1 },
	{ "old_hawk_hold_throw_table", 0x0A5868u, &old_hawk_hold_throw_table_data, 2, 1 },
	{ "old_hawk_special_move_state_table", 0x0A59AAu, &old_hawk_special_move_state_table_data, 2, 1 },
	{ "old_hawk_tomahawk_buster_table", 0x0A59BCu, &old_hawk_tomahawk_buster_table_data, 2, 1 },
	{ "old_hawk_tomahawk_buster_sub_2_data", 0x0A5A18u, &old_hawk_tomahawk_buster_sub_2_data_data, 2, 1 },
	{ "old_hawk_tomahawk_buster_takeoff_accel_x", 0x0A5A1Au, &old_hawk_tomahawk_buster_takeoff_accel_x_data, 2, 1 },
	{ "old_hawk_tomahawk_buster_takeoff_vel_y", 0x0A5A1Cu, &old_hawk_tomahawk_buster_takeoff_vel_y_data, 2, 1 },
	{ "old_hawk_tomahawk_buster_takeoff_accel_y", 0x0A5A1Eu, &old_hawk_tomahawk_buster_takeoff_accel_y_data, 2, 1 },
	{ "old_hawk_condor_dive_table", 0x0A5B04u, &old_hawk_condor_dive_table_data, 2, 1 },
	{ "old_hawk_mexican_typhoon_table", 0x0A5C86u, &old_hawk_mexican_typhoon_table_data, 2, 1 },
	{ "old_hawk_mexican_typhoon_sub_2_data", 0x0A5CEEu, &old_hawk_mexican_typhoon_sub_2_data_data, 2, 1 },
	{ "old_hawk_mexican_typhoon_takeoff_accel_x", 0x0A5CF0u, &old_hawk_mexican_typhoon_takeoff_accel_x_data, 2, 1 },
	{ "old_hawk_mexican_typhoon_takeoff_vel_y", 0x0A5CF2u, &old_hawk_mexican_typhoon_takeoff_vel_y_data, 2, 1 },
	{ "old_hawk_mexican_typhoon_takeoff_accel_y", 0x0A5CF4u, &old_hawk_mexican_typhoon_takeoff_accel_y_data, 2, 1 },
	{ "old_hawk_mexican_typhoon_sub_4_data", 0x0A5D06u, &old_hawk_mexican_typhoon_sub_4_data_data, 2, 1 },
	{ "old_hawk_mexican_typhoon_ascend_accel_y", 0x0A5D08u, &old_hawk_mexican_typhoon_ascend_accel_y_data, 2, 1 },
	{ "old_hawk_mexican_typhoon_sub_8_data", 0x0A5E08u, &old_hawk_mexican_typhoon_sub_8_data_data, 2, 1 },
	{ "old_fei_reversal_entry_e_table", 0x0A5EBEu, &old_fei_reversal_entry_e_table_data, 2, 1 },
	{ "old_fei_rekkaken_motion_table", 0x0A5ED0u, &old_fei_rekkaken_motion_table_data, 2, 1 },
	{ "old_fei_rekkaken_strength_pick_data", 0x0A5FB4u, &old_fei_rekkaken_strength_pick_data_data, 2, 1 },
	{ "old_fei_move_windows", 0x0A5FCAu, &old_fei_move_windows_data, 1, 1 },
	{ "old_fei_motion_driver_table", 0x0A602Cu, &old_fei_motion_driver_table_data, 2, 1 },
	{ "old_fei_strength_pick_data", 0x0A611Cu, &old_fei_strength_pick_data_data, 2, 1 },
	{ "old_fei_motion_windows", 0x0A6132u, &old_fei_motion_windows_data, 1, 1 },
	{ "old_fei_input_edge_i_table", 0x0A619Cu, &old_fei_input_edge_i_table_data, 2, 1 },
	{ "old_fei_punch_pick_table", 0x0A61ACu, &old_fei_punch_pick_table_data, 2, 1 },
	{ "old_fei_kick_pick_table", 0x0A627Cu, &old_fei_kick_pick_table_data, 2, 1 },
	{ "old_fei_input_edge_j_table", 0x0A6372u, &old_fei_input_edge_j_table_data, 2, 1 },
	{ "old_fei_crouch_normal_pick_table", 0x0A6382u, &old_fei_crouch_normal_pick_table_data, 2, 1 },
	{ "old_fei_attack_check_j_kick_table", 0x0A63EAu, &old_fei_attack_check_j_kick_table_data, 2, 1 },
	{ "old_fei_input_edge_k_table", 0x0A6464u, &old_fei_input_edge_k_table_data, 2, 1 },
	{ "old_fei_jump_normal_pick_table", 0x0A6478u, &old_fei_jump_normal_pick_table_data, 2, 1 },
	{ "old_fei_attack_check_k_kick_table", 0x0A648Eu, &old_fei_attack_check_k_kick_table_data, 2, 1 },
	{ "old_fei_normal_state_table", 0x0A6534u, &old_fei_normal_state_table_data, 2, 1 },
	{ "old_fei_normal_stand_table", 0x0A6544u, &old_fei_normal_stand_table_data, 2, 1 },
	{ "old_fei_normal_crouch_table", 0x0A6554u, &old_fei_normal_crouch_table_data, 2, 1 },
	{ "old_fei_normal_stand_punch_table", 0x0A6566u, &old_fei_normal_stand_punch_table_data, 2, 1 },
	{ "old_fei_normal_stand_kick_table", 0x0A6582u, &old_fei_normal_stand_kick_table_data, 2, 1 },
	{ "old_fei_crouch_step_table", 0x0A65A2u, &old_fei_crouch_step_table_data, 2, 1 },
	{ "old_fei_normal_action_crouch_kick_table", 0x0A65B6u, &old_fei_normal_action_crouch_kick_table_data, 2, 1 },
	{ "old_fei_normal_plain_table", 0x0A65EEu, &old_fei_normal_plain_table_data, 2, 1 },
	{ "character_shared_action_phase_animation_start_substate_arm_data", 0x0A6610u, &character_shared_action_phase_animation_start_substate_arm_data_data, 2, 1 },
	{ "old_fei_hop_kick_table", 0x0A66A0u, &old_fei_hop_kick_table_data, 2, 1 },
	{ "old_fei_leap_kick_table", 0x0A674Eu, &old_fei_leap_kick_table_data, 2, 1 },
	{ "old_fei_punch_throw_table", 0x0A6838u, &old_fei_punch_throw_table_data, 2, 1 },
	{ "old_fei_kick_throw_table", 0x0A68BAu, &old_fei_kick_throw_table_data, 2, 1 },
	{ "old_fei_special_move_state_table", 0x0A698Eu, &old_fei_special_move_state_table_data, 2, 1 },
	{ "old_fei_rekka_chain_motion_table", 0x0A69A0u, &old_fei_rekka_chain_motion_table_data, 2, 1 },
	{ "old_fei_rekka_strength_pick_data", 0x0A6A68u, &old_fei_rekka_strength_pick_data_data, 2, 1 },
	{ "old_fei_motion_d_df_f_punch_move_state_a0_windows", 0x0A6A8Cu, &old_fei_motion_d_df_f_punch_move_state_a0_windows_data, 1, 1 },
	{ "old_fei_rekkaken_table", 0x0A6ACAu, &old_fei_rekkaken_table_data, 2, 1 },
	{ "old_fei_rekkaken_sub_4_table", 0x0A6B32u, &old_fei_rekkaken_sub_4_table_data, 2, 1 },
	{ "old_fei_rekkaken_sub_6_table", 0x0A6BEEu, &old_fei_rekkaken_sub_6_table_data, 2, 1 },
	{ "old_fei_rekkaken_sub_8_table", 0x0A6C02u, &old_fei_rekkaken_sub_8_table_data, 2, 1 },
	{ "old_fei_rekkaken_sub_8_state_variant_6_data", 0x0A6C44u, &old_fei_rekkaken_sub_8_state_variant_6_data_data, 1, 1 },
	{ "old_fei_rekka_hit_motion_set_data", 0x0A6D00u, &old_fei_rekka_hit_motion_set_data_data, 2, 1 },
	{ "old_fei_rekka_hit_motion_set_accel_x", 0x0A6D02u, &old_fei_rekka_hit_motion_set_accel_x_data, 2, 1 },
	{ "old_fei_rekka_hit_motion_set_rekka_phase_1_frames", 0x0A6D30u, &old_fei_rekka_hit_motion_set_rekka_phase_1_frames_data, 2, 1 },
	{ "old_fei_rekka_hit_motion_set_rekka_phase_2_frames", 0x0A6D32u, &old_fei_rekka_hit_motion_set_rekka_phase_2_frames_data, 2, 1 },
	{ "old_fei_rekka_hit_motion_set_rekka_phase_3_frames", 0x0A6D34u, &old_fei_rekka_hit_motion_set_rekka_phase_3_frames_data, 2, 1 },
	{ "old_fei_rekka_hit_motion_set_rekka_phase_4_frames", 0x0A6D36u, &old_fei_rekka_hit_motion_set_rekka_phase_4_frames_data, 2, 1 },
	{ "old_fei_shien_kyaku_table", 0x0A6DD8u, &old_fei_shien_kyaku_table_data, 2, 1 },
	{ "old_fei_shien_kyaku_start_vel_x", 0x0A6E14u, &old_fei_shien_kyaku_start_vel_x_data, 2, 1 },
	{ "old_fei_shien_kyaku_start_accel_x", 0x0A6E1Au, &old_fei_shien_kyaku_start_accel_x_data, 2, 1 },
	{ "old_fei_shien_kyaku_start_vel_y", 0x0A6E20u, &old_fei_shien_kyaku_start_vel_y_data, 2, 1 },
	{ "old_fei_shien_kyaku_start_accel_y", 0x0A6E26u, &old_fei_shien_kyaku_start_accel_y_data, 2, 1 },
	{ "old_deejay_reversal_entry_e_table", 0x0A6F3Au, &old_deejay_reversal_entry_e_table_data, 2, 1 },
	{ "old_deejay_double_rolling_sobat_motion_table", 0x0A6F4Eu, &old_deejay_double_rolling_sobat_motion_table_data, 2, 1 },
	{ "old_deejay_move_windows", 0x0A6FAEu, &old_deejay_move_windows_data, 1, 1 },
	{ "old_deejay_double_rolling_sobat_strength_pick_data", 0x0A7070u, &old_deejay_double_rolling_sobat_strength_pick_data_data, 2, 1 },
	{ "old_deejay_machine_gun_upper_motion_table", 0x0A70B0u, &old_deejay_machine_gun_upper_motion_table_data, 2, 1 },
	{ "old_deejay_machine_gun_upper_motion_4_machine_gun_upper_motion_window", 0x0A7110u, &old_deejay_machine_gun_upper_motion_4_machine_gun_upper_motion_window_data, 1, 1 },
	{ "old_deejay_machine_gun_upper_strength_pick_data", 0x0A71DAu, &old_deejay_machine_gun_upper_strength_pick_data_data, 2, 1 },
	{ "old_deejay_motion_driver_table", 0x0A721Au, &old_deejay_motion_driver_table_data, 2, 1 },
	{ "old_deejay_charge_windows", 0x0A727Au, &old_deejay_charge_windows_data, 1, 1 },
	{ "old_deejay_air_slasher_strength_pick_data", 0x0A734Eu, &old_deejay_air_slasher_strength_pick_data_data, 2, 1 },
	{ "old_deejay_input_edge_i_table", 0x0A739Eu, &old_deejay_input_edge_i_table_data, 2, 1 },
	{ "old_deejay_stand_punch_pick_table", 0x0A73AEu, &old_deejay_stand_punch_pick_table_data, 2, 1 },
	{ "old_deejay_stand_kick_pick_table", 0x0A747Eu, &old_deejay_stand_kick_pick_table_data, 2, 1 },
	{ "old_deejay_input_edge_j_table", 0x0A755Cu, &old_deejay_input_edge_j_table_data, 2, 1 },
	{ "old_deejay_crouch_punch_pick_table", 0x0A756Cu, &old_deejay_crouch_punch_pick_table_data, 2, 1 },
	{ "old_deejay_crouch_kick_pick_table", 0x0A75E6u, &old_deejay_crouch_kick_pick_table_data, 2, 1 },
	{ "old_deejay_input_edge_k_table", 0x0A7672u, &old_deejay_input_edge_k_table_data, 2, 1 },
	{ "old_deejay_jump_punch_pick_table", 0x0A7686u, &old_deejay_jump_punch_pick_table_data, 2, 1 },
	{ "old_deejay_jump_kick_pick_table", 0x0A769Cu, &old_deejay_jump_kick_pick_table_data, 2, 1 },
	{ "old_deejay_normal_state_table", 0x0A775Au, &old_deejay_normal_state_table_data, 2, 1 },
	{ "old_deejay_normal_stand_table", 0x0A776Au, &old_deejay_normal_stand_table_data, 2, 1 },
	{ "old_deejay_normal_crouch_table", 0x0A777Au, &old_deejay_normal_crouch_table_data, 2, 1 },
	{ "old_deejay_normal_stand_punch_table", 0x0A778Cu, &old_deejay_normal_stand_punch_table_data, 2, 1 },
	{ "old_deejay_normal_stand_kick_table", 0x0A77A8u, &old_deejay_normal_stand_kick_table_data, 2, 1 },
	{ "old_deejay_normal_crouch_punch_table", 0x0A77C4u, &old_deejay_normal_crouch_punch_table_data, 2, 1 },
	{ "old_deejay_normal_crouch_kick_table", 0x0A77D8u, &old_deejay_normal_crouch_kick_table_data, 2, 1 },
	{ "old_deejay_slide_kick_table", 0x0A77EAu, &old_deejay_slide_kick_table_data, 2, 1 },
	{ "old_deejay_normal_plain_table", 0x0A787Eu, &old_deejay_normal_plain_table_data, 2, 1 },
	{ "old_deejay_normal_action_phase_animation_start_anim_group", 0x0A78A0u, &old_deejay_normal_action_phase_animation_start_anim_group_data, 2, 1 },
	{ "old_deejay_punch_throw_table", 0x0A7930u, &old_deejay_punch_throw_table_data, 2, 1 },
	{ "old_deejay_kick_throw_table", 0x0A79A2u, &old_deejay_kick_throw_table_data, 2, 1 },
	{ "old_deejay_special_move_state_table", 0x0A7A78u, &old_deejay_special_move_state_table_data, 2, 1 },
	{ "old_deejay_double_rolling_sobat_table", 0x0A7A96u, &old_deejay_double_rolling_sobat_table_data, 2, 1 },
	{ "old_deejay_double_rolling_sobat_start_vel_x", 0x0A7AA2u, &old_deejay_double_rolling_sobat_start_vel_x_data, 2, 1 },
	{ "old_deejay_double_rolling_sobat_start_accel_x", 0x0A7AA4u, &old_deejay_double_rolling_sobat_start_accel_x_data, 2, 1 },
	{ "old_deejay_double_rolling_sobat_start_vel_y", 0x0A7AA6u, &old_deejay_double_rolling_sobat_start_vel_y_data, 2, 1 },
	{ "old_deejay_double_rolling_sobat_start_accel_y", 0x0A7AA8u, &old_deejay_double_rolling_sobat_start_accel_y_data, 2, 1 },
	{ "old_deejay_machine_gun_upper_table", 0x0A7C4Cu, &old_deejay_machine_gun_upper_table_data, 2, 1 },
	{ "old_deejay_machine_gun_upper_start_machine_gun_upper_press_window_length", 0x0A7C9Cu, &old_deejay_machine_gun_upper_start_machine_gun_upper_press_window_length_data, 1, 1 },
	{ "old_deejay_machine_gun_upper_start_machine_gun_upper_loops_left", 0x0A7CA0u, &old_deejay_machine_gun_upper_start_machine_gun_upper_loops_left_data, 1, 1 },
	{ "old_deejay_machine_gun_upper_sub_2_data", 0x0A7DAEu, &old_deejay_machine_gun_upper_sub_2_data_data, 2, 1 },
	{ "old_deejay_air_slasher_table", 0x0A7DDAu, &old_deejay_air_slasher_table_data, 2, 1 },
	{ "akuma_reversal_entry_e_table", 0x0A7EC0u, &akuma_reversal_entry_e_table_data, 2, 1 },
	{ "akuma_move_dispatch_9e_table", 0x0A7ED8u, &akuma_move_dispatch_9e_table_data, 2, 1 },
	{ "akuma_ashura_senku_windows", 0x0A7FF8u, &akuma_ashura_senku_windows_data, 1, 1 },
	{ "akuma_tatsumaki_motion_table", 0x0A8050u, &akuma_tatsumaki_motion_table_data, 2, 1 },
	{ "akuma_tatsumaki_strength_pick_data", 0x0A8144u, &akuma_tatsumaki_strength_pick_data_data, 2, 1 },
	{ "akuma_button_mash_poll_windows", 0x0A815Au, &akuma_button_mash_poll_windows_data, 1, 1 },
	{ "akuma_goshoryuken_motion_table", 0x0A81DCu, &akuma_goshoryuken_motion_table_data, 2, 1 },
	{ "akuma_goshoryuken_strength_pick_data", 0x0A82C6u, &akuma_goshoryuken_strength_pick_data_data, 2, 1 },
	{ "akuma_dir_seq_poll_windows", 0x0A82DCu, &akuma_dir_seq_poll_windows_data, 1, 1 },
	{ "akuma_motion_driver_table", 0x0A8334u, &akuma_motion_driver_table_data, 2, 1 },
	{ "akuma_gou_hadouken_strength_pick_data", 0x0A8420u, &akuma_gou_hadouken_strength_pick_data_data, 2, 1 },
	{ "akuma_motion_windows", 0x0A8470u, &akuma_motion_windows_data, 1, 1 },
	{ "akuma_shakunetsu_hadouken_motion_dispatch_table", 0x0A84CCu, &akuma_shakunetsu_hadouken_motion_dispatch_table_data, 2, 1 },
	{ "akuma_tatsumaki_strength_pick_4_data", 0x0A8600u, &akuma_tatsumaki_strength_pick_4_data_data, 2, 1 },
	{ "akuma_shakunetsu_hadouken_motion_windows", 0x0A8616u, &akuma_shakunetsu_hadouken_motion_windows_data, 1, 1 },
	{ "akuma_input_edge_i_table", 0x0A8682u, &akuma_input_edge_i_table_data, 2, 1 },
	{ "akuma_stand_punch_pick_table", 0x0A8692u, &akuma_stand_punch_pick_table_data, 2, 1 },
	{ "akuma_stand_kick_pick_table", 0x0A8766u, &akuma_stand_kick_pick_table_data, 2, 1 },
	{ "akuma_input_edge_k_table", 0x0A88B0u, &akuma_input_edge_k_table_data, 2, 1 },
	{ "akuma_jump_kick_pick_table", 0x0A88F2u, &akuma_jump_kick_pick_table_data, 2, 1 },
	{ "akuma_normal_state_table", 0x0A897Au, &akuma_normal_state_table_data, 2, 1 },
	{ "akuma_normal_stand_table", 0x0A898Eu, &akuma_normal_stand_table_data, 2, 1 },
	{ "akuma_normal_stand_punch_table", 0x0A89A0u, &akuma_normal_stand_punch_table_data, 2, 1 },
	{ "akuma_normal_step_table", 0x0A89BCu, &akuma_normal_step_table_data, 2, 1 },
	{ "akuma_normal_crouch_table", 0x0A89D8u, &akuma_normal_crouch_table_data, 2, 1 },
	{ "akuma_throw_step_table", 0x0A89EAu, &akuma_throw_step_table_data, 2, 1 },
	{ "akuma_normal_plain_table", 0x0A8A7Cu, &akuma_normal_plain_table_data, 2, 1 },
	{ "akuma_normal_step_phase_animation_start_b_normal_anim_group", 0x0A8AA2u, &akuma_normal_step_phase_animation_start_b_normal_anim_group_data, 2, 1 },
	{ "akuma_special_move_state_table", 0x0A8B42u, &akuma_special_move_state_table_data, 2, 1 },
	{ "akuma_ashura_senku_table", 0x0A8B58u, &akuma_ashura_senku_table_data, 2, 1 },
	{ "akuma_ashura_senku_glide_start_vel_x", 0x0A8BE6u, &akuma_ashura_senku_glide_start_vel_x_data, 2, 1 },
	{ "akuma_ashura_senku_glide_start_accel_x", 0x0A8BE8u, &akuma_ashura_senku_glide_start_accel_x_data, 2, 1 },
	{ "akuma_ashura_senku_glide_start_ashura_senku_stop_speed", 0x0A8BF6u, &akuma_ashura_senku_glide_start_ashura_senku_stop_speed_data, 2, 1 },
	{ "akuma_gou_hadouken_table", 0x0A8C78u, &akuma_gou_hadouken_table_data, 2, 1 },
	{ "akuma_gou_hadouken_table_2", 0x0A8D4Cu, &akuma_gou_hadouken_table_2_data, 2, 1 },
	{ "akuma_goshoryuken_table", 0x0A8DF0u, &akuma_goshoryuken_table_data, 2, 1 },
	{ "akuma_goshoryuken_start_data", 0x0A8E64u, &akuma_goshoryuken_start_data_data, 2, 0 },
	{ "akuma_goshoryuken_start_accel_x", 0x0A8E66u, &akuma_goshoryuken_start_accel_x_data, 2, 0 },
	{ "akuma_goshoryuken_start_vel_y", 0x0A8E68u, &akuma_goshoryuken_start_vel_y_data, 2, 0 },
	{ "akuma_goshoryuken_start_accel_y", 0x0A8E6Au, &akuma_goshoryuken_start_accel_y_data, 2, 0 },
	{ "akuma_tatsumaki_table", 0x0A8F26u, &akuma_tatsumaki_table_data, 2, 1 },
	{ "akuma_tatsumaki_start_data", 0x0A8FA6u, &akuma_tatsumaki_start_data_data, 2, 0 },
	{ "akuma_tatsumaki_substate_table", 0x0A9044u, &akuma_tatsumaki_substate_table_data, 2, 1 },
	{ "akuma_tatsumaki_start_b_vel_x", 0x0A909Au, &akuma_tatsumaki_start_b_vel_x_data, 2, 1 },
	{ "akuma_win_pose_table", 0x0A915Eu, &akuma_win_pose_table_data, 2, 1 },
	{ "ryu_cpu_attack_table", 0x0A9278u, &ryu_cpu_attack_table_data, 2, 1 },
	{ "ryu_cpu_stand_table", 0x0A9288u, &ryu_cpu_stand_table_data, 2, 1 },
	{ "ryu_cpu_stand_punch_table", 0x0A9298u, &ryu_cpu_stand_punch_table_data, 2, 1 },
	{ "ryu_cpu_punch_light_table", 0x0A92AAu, &ryu_cpu_punch_light_table_data, 2, 1 },
	{ "ryu_cpu_punch_medium_table", 0x0A9314u, &ryu_cpu_punch_medium_table_data, 2, 1 },
	{ "ryu_cpu_punch_heavy_table", 0x0A9476u, &ryu_cpu_punch_heavy_table_data, 2, 1 },
	{ "ryu_cpu_stand_kick_table", 0x0A94EAu, &ryu_cpu_stand_kick_table_data, 2, 1 },
	{ "ryu_cpu_kick_light_table", 0x0A94FCu, &ryu_cpu_kick_light_table_data, 2, 1 },
	{ "ryu_cpu_kick_medium_table", 0x0A9534u, &ryu_cpu_kick_medium_table_data, 2, 1 },
	{ "ryu_cpu_kick_heavy_table", 0x0A9660u, &ryu_cpu_kick_heavy_table_data, 2, 1 },
	{ "ryu_cpu_crouch_table", 0x0A96C8u, &ryu_cpu_crouch_table_data, 2, 1 },
	{ "ryu_cpu_attack_table_2", 0x0A97B6u, &ryu_cpu_attack_table_2_data, 2, 1 },
	{ "ryu_cpu_shinku_hadouken_table", 0x0A97CCu, &ryu_cpu_shinku_hadouken_table_data, 2, 1 },
	{ "ryu_cpu_hadouken_table", 0x0A989Eu, &ryu_cpu_hadouken_table_data, 2, 1 },
	{ "ryu_cpu_shoryuken_table", 0x0A997Au, &ryu_cpu_shoryuken_table_data, 2, 1 },
	{ "ryu_cpu_shoryuken_start_data", 0x0A99F4u, &ryu_cpu_shoryuken_start_data_data, 2, 0 },
	{ "stand_action_phase_4_start_accel_x", 0x0A99F6u, &stand_action_phase_4_start_accel_x_data, 2, 0 },
	{ "stand_action_phase_4_start_vel_y", 0x0A99F8u, &stand_action_phase_4_start_vel_y_data, 2, 0 },
	{ "stand_action_phase_4_start_accel_y", 0x0A99FAu, &stand_action_phase_4_start_accel_y_data, 2, 0 },
	{ "ryu_cpu_air_tatsumaki_table", 0x0A9AAAu, &ryu_cpu_air_tatsumaki_table_data, 2, 1 },
	{ "stand_action_phase_6_start_data", 0x0A9B38u, &stand_action_phase_6_start_data_data, 2, 0 },
	{ "ryu_cpu_tatsumaki_table", 0x0A9BDEu, &ryu_cpu_tatsumaki_table_data, 2, 1 },
	{ "stand_action_kick_start_vel_x", 0x0A9C38u, &stand_action_kick_start_vel_x_data, 2, 1 },
	{ "honda_cpu_dispatch_table", 0x0A9DD8u, &honda_cpu_dispatch_table_data, 2, 1 },
	{ "honda_cpu_stand_normal_table", 0x0A9DE8u, &honda_cpu_stand_normal_table_data, 2, 1 },
	{ "honda_cpu_headbutt_table", 0x0A9DF8u, &honda_cpu_headbutt_table_data, 2, 1 },
	{ "honda_cpu_punch_light_table", 0x0A9E0Au, &honda_cpu_punch_light_table_data, 2, 1 },
	{ "honda_cpu_punch_medium_table", 0x0A9E44u, &honda_cpu_punch_medium_table_data, 2, 1 },
	{ "honda_cpu_hand_throw_table", 0x0A9EAEu, &honda_cpu_hand_throw_table_data, 2, 1 },
	{ "honda_cpu_punch_heavy_table", 0x0A9F58u, &honda_cpu_punch_heavy_table_data, 2, 1 },
	{ "honda_cpu_head_throw_table", 0x0A9FB0u, &honda_cpu_head_throw_table_data, 2, 1 },
	{ "honda_cpu_stand_kick_table", 0x0AA07Au, &honda_cpu_stand_kick_table_data, 2, 1 },
	{ "honda_cpu_kick_light_table", 0x0AA08Cu, &honda_cpu_kick_light_table_data, 2, 1 },
	{ "honda_cpu_kick_medium_table", 0x0AA0C6u, &honda_cpu_kick_medium_table_data, 2, 1 },
	{ "honda_cpu_kick_heavy_table", 0x0AA10Cu, &honda_cpu_kick_heavy_table_data, 2, 1 },
	{ "honda_cpu_crouch_table", 0x0AA172u, &honda_cpu_crouch_table_data, 2, 1 },
	{ "honda_cpu_dispatch_table_2", 0x0AA1FAu, &honda_cpu_dispatch_table_2_data, 2, 1 },
	{ "honda_cpu_sumo_smash_table", 0x0AA210u, &honda_cpu_sumo_smash_table_data, 2, 1 },
	{ "honda_cpu_sumo_smash_start_data", 0x0AA264u, &honda_cpu_sumo_smash_start_data_data, 2, 1 },
	{ "honda_cpu_phase_4_start_accel_x", 0x0AA266u, &honda_cpu_phase_4_start_accel_x_data, 2, 1 },
	{ "honda_cpu_phase_4_start_vel_y", 0x0AA268u, &honda_cpu_phase_4_start_vel_y_data, 2, 1 },
	{ "honda_cpu_phase_4_start_accel_y", 0x0AA26Au, &honda_cpu_phase_4_start_accel_y_data, 2, 1 },
	{ "honda_cpu_punch_table", 0x0AA32Au, &honda_cpu_punch_table_data, 2, 1 },
	{ "honda_cpu_punch_animate_oni_muso_motion_window", 0x0AA3A0u, &honda_cpu_punch_animate_oni_muso_motion_window_data, 1, 1 },
	{ "honda_cpu_punch_animate_vel_x", 0x0AA3A4u, &honda_cpu_punch_animate_vel_x_data, 2, 1 },
	{ "honda_cpu_punch_animate_accel_x", 0x0AA3A6u, &honda_cpu_punch_animate_accel_x_data, 2, 1 },
	{ "honda_cpu_punch_sub_4_data", 0x0AA41Cu, &honda_cpu_punch_sub_4_data_data, 2, 1 },
	{ "honda_cpu_oicho_throw_table", 0x0AA49Eu, &honda_cpu_oicho_throw_table_data, 2, 1 },
	{ "honda_cpu_phase_8_hit_data", 0x0AA538u, &honda_cpu_phase_8_hit_data_data, 2, 1 },
	{ "honda_cpu_phase_8_hit_damage_variance_row", 0x0AA53Eu, &honda_cpu_phase_8_hit_damage_variance_row_data, 1, 1 },
	{ "honda_cpu_phase_8_hit_damage_variance_row_hurt", 0x0AA53Fu, &honda_cpu_phase_8_hit_damage_variance_row_hurt_data, 1, 1 },
	{ "honda_cpu_phase_8_sub_6_data", 0x0AA5F0u, &honda_cpu_phase_8_sub_6_data_data, 2, 1 },
	{ "honda_cpu_phase_8_land_damage_variance_row", 0x0AA5F6u, &honda_cpu_phase_8_land_damage_variance_row_data, 1, 1 },
	{ "honda_cpu_phase_8_land_damage_variance_row_hurt", 0x0AA5F7u, &honda_cpu_phase_8_land_damage_variance_row_hurt_data, 1, 1 },
	{ "honda_cpu_oni_muso_table", 0x0AA656u, &honda_cpu_oni_muso_table_data, 2, 1 },
	{ "honda_cpu_kick_table", 0x0AA7CEu, &honda_cpu_kick_table_data, 2, 1 },
	{ "honda_cpu_headbutt_start_data", 0x0AA7DAu, &honda_cpu_headbutt_start_data_data, 2, 1 },
	{ "blanka_cpu_dispatch_table", 0x0AA95Au, &blanka_cpu_dispatch_table_data, 2, 1 },
	{ "blanka_cpu_stand_normal_table", 0x0AA96Au, &blanka_cpu_stand_normal_table_data, 2, 1 },
	{ "blanka_cpu_punch_table", 0x0AA97Au, &blanka_cpu_punch_table_data, 2, 1 },
	{ "blanka_cpu_punch_light_table", 0x0AA98Cu, &blanka_cpu_punch_light_table_data, 2, 1 },
	{ "blanka_cpu_punch_medium_table", 0x0AA9C8u, &blanka_cpu_punch_medium_table_data, 2, 1 },
	{ "blanka_cpu_punch_heavy_table", 0x0AAA10u, &blanka_cpu_punch_heavy_table_data, 2, 1 },
	{ "blanka_cpu_kick_0AAA62_table", 0x0AAA6Eu, &blanka_cpu_kick_0AAA62_table_data, 2, 1 },
	{ "blanka_cpu_kick_light_table", 0x0AAA80u, &blanka_cpu_kick_light_table_data, 2, 1 },
	{ "blanka_cpu_kick_medium_table", 0x0AAABCu, &blanka_cpu_kick_medium_table_data, 2, 1 },
	{ "blanka_cpu_kick_heavy_table", 0x0AAAF8u, &blanka_cpu_kick_heavy_table_data, 2, 1 },
	{ "blanka_cpu_crouch_normal_table", 0x0AAB32u, &blanka_cpu_crouch_normal_table_data, 2, 1 },
	{ "blanka_cpu_dispatch_table_2", 0x0AAC76u, &blanka_cpu_dispatch_table_2_data, 2, 1 },
	{ "blanka_cpu_ground_shave_rolling_table", 0x0AAC8Eu, &blanka_cpu_ground_shave_rolling_table_data, 2, 1 },
	{ "blanka_cpu_frame_select_table", 0x0AAED4u, &blanka_cpu_frame_select_table_data, 2, 1 },
	{ "blanka_cpu_segment_next_data", 0x0AAF54u, &blanka_cpu_segment_next_data_data, 1, 1 },
	{ "blanka_cpu_segment_next_vel_x", 0x0AAF58u, &blanka_cpu_segment_next_vel_x_data, 2, 1 },
	{ "blanka_cpu_segment_next_accel_x", 0x0AAF5Au, &blanka_cpu_segment_next_accel_x_data, 2, 1 },
	{ "blanka_cpu_shiver_data", 0x0AAFACu, &blanka_cpu_shiver_data_data, 1, 1 },
	{ "blanka_cpu_hop_table", 0x0AAFC8u, &blanka_cpu_hop_table_data, 2, 1 },
	{ "blanka_cpu_phase_8_substate_table", 0x0AB07Au, &blanka_cpu_phase_8_substate_table_data, 2, 1 },
	{ "blanka_cpu_backstep_rolling_table", 0x0AB14Eu, &blanka_cpu_backstep_rolling_table_data, 2, 1 },
	{ "blanka_cpu_backstep_rolling_start_data", 0x0AB2B0u, &blanka_cpu_backstep_rolling_start_data_data, 2, 0 },
	{ "blanka_cpu_phase_4_start_accel_x", 0x0AB2B2u, &blanka_cpu_phase_4_start_accel_x_data, 2, 0 },
	{ "blanka_cpu_phase_4_start_vel_y", 0x0AB2B4u, &blanka_cpu_phase_4_start_vel_y_data, 2, 0 },
	{ "blanka_cpu_phase_4_start_accel_y", 0x0AB2B6u, &blanka_cpu_phase_4_start_accel_y_data, 2, 0 },
	{ "blanka_cpu_phase_4_sub_6_data", 0x0AB2C8u, &blanka_cpu_phase_4_sub_6_data_data, 2, 0 },
	{ "blanka_cpu_phase_4_takeoff_6_accel_x", 0x0AB2CAu, &blanka_cpu_phase_4_takeoff_6_accel_x_data, 2, 0 },
	{ "blanka_cpu_phase_4_takeoff_6_vel_y", 0x0AB2CCu, &blanka_cpu_phase_4_takeoff_6_vel_y_data, 2, 0 },
	{ "blanka_cpu_phase_4_takeoff_6_accel_y", 0x0AB2CEu, &blanka_cpu_phase_4_takeoff_6_accel_y_data, 2, 0 },
	{ "blanka_cpu_vertical_rolling_table", 0x0AB2ECu, &blanka_cpu_vertical_rolling_table_data, 2, 1 },
	{ "blanka_cpu_kick_table", 0x0AB4BEu, &blanka_cpu_kick_table_data, 2, 1 },
	{ "blanka_cpu_kick_start_data", 0x0AB4C8u, &blanka_cpu_kick_start_data_data, 2, 1 },
	{ "blanka_cpu_kick_sub_2_data", 0x0AB588u, &blanka_cpu_kick_sub_2_data_data, 1, 1 },
	{ "player_stand_request_pose_data", 0x0AB6A6u, &player_stand_request_pose_data_data, 1, 1 },
	{ "blanka_cpu_electric_thunder_table", 0x0AB6CAu, &blanka_cpu_electric_thunder_table_data, 2, 1 },
	{ "guile_cpu_dispatch_table", 0x0AB7C2u, &guile_cpu_dispatch_table_data, 2, 1 },
	{ "guile_cpu_stand_normal_table", 0x0AB7D4u, &guile_cpu_stand_normal_table_data, 2, 1 },
	{ "guile_cpu_punch_table", 0x0AB7E4u, &guile_cpu_punch_table_data, 2, 1 },
	{ "guile_cpu_punch_start_table", 0x0AB808u, &guile_cpu_punch_start_table_data, 2, 1 },
	{ "guile_normal_stand_kick_table", 0x0AB8B0u, &guile_normal_stand_kick_table_data, 2, 1 },
	{ "guile_cpu_medium_throw_table", 0x0AB90Eu, &guile_cpu_medium_throw_table_data, 2, 1 },
	{ "guile_cpu_heavy_throw_table", 0x0AB96Cu, &guile_cpu_heavy_throw_table_data, 2, 1 },
	{ "guile_cpu_kick_table", 0x0AB9E0u, &guile_cpu_kick_table_data, 2, 1 },
	{ "guile_cpu_kick_start_table", 0x0ABA04u, &guile_cpu_kick_start_table_data, 2, 1 },
	{ "guile_cpu_kick_run_table", 0x0ABAD0u, &guile_cpu_kick_run_table_data, 2, 1 },
	{ "guile_cpu_leap_table", 0x0ABAF2u, &guile_cpu_leap_table_data, 2, 1 },
	{ "guile_cpu_slide_table", 0x0ABB7Au, &guile_cpu_slide_table_data, 2, 1 },
	{ "guile_cpu_crouch_normal_table", 0x0ABC84u, &guile_cpu_crouch_normal_table_data, 2, 1 },
	{ "guile_cpu_crouch_punch_table", 0x0ABC94u, &guile_cpu_crouch_punch_table_data, 2, 1 },
	{ "guile_cpu_crouch_start_table", 0x0ABCB8u, &guile_cpu_crouch_start_table_data, 2, 1 },
	{ "guile_normal_crouch_punch_table", 0x0ABCF6u, &guile_normal_crouch_punch_table_data, 2, 1 },
	{ "guile_cpu_crouch_kick_table", 0x0ABD44u, &guile_cpu_crouch_kick_table_data, 2, 1 },
	{ "guile_cpu_crouch_kick_start_table", 0x0ABD68u, &guile_cpu_crouch_kick_start_table_data, 2, 1 },
	{ "guile_normal_crouch_kick_table", 0x0ABDA6u, &guile_normal_crouch_kick_table_data, 2, 1 },
	{ "guile_cpu_jump_attack_start_table", 0x0ABE20u, &guile_cpu_jump_attack_start_table_data, 2, 1 },
	{ "cpu_action_setup_phase_a_punch_table", 0x0ABE3Cu, &cpu_action_setup_phase_a_punch_table_data, 2, 1 },
	{ "cpu_action_setup_phase_a_kick_table", 0x0ABEA8u, &cpu_action_setup_phase_a_kick_table_data, 2, 1 },
	{ "guile_cpu_air_throw_try_table", 0x0ABF18u, &guile_cpu_air_throw_try_table_data, 2, 1 },
	{ "guile_cpu_jump_table", 0x0ABF94u, &guile_cpu_jump_table_data, 2, 1 },
	{ "guile_cpu_air_punch_throw_table", 0x0ABFA4u, &guile_cpu_air_punch_throw_table_data, 2, 1 },
	{ "guile_cpu_air_kick_throw_table", 0x0AC07Au, &guile_cpu_air_kick_throw_table_data, 2, 1 },
	{ "guile_cpu_dispatch_table_2", 0x0AC13Eu, &guile_cpu_dispatch_table_2_data, 2, 1 },
	{ "guile_cpu_double_somersault_table", 0x0AC150u, &guile_cpu_double_somersault_table_data, 2, 1 },
	{ "guile_cpu_sonic_boom_table", 0x0AC29Au, &guile_cpu_sonic_boom_table_data, 2, 1 },
	{ "guile_cpu_flash_kick_table", 0x0AC350u, &guile_cpu_flash_kick_table_data, 2, 1 },
	{ "guile_cpu_flash_kick_start_data", 0x0AC3A8u, &guile_cpu_flash_kick_start_data_data, 2, 1 },
	{ "guile_cpu_kick_start_vel_y", 0x0AC3AEu, &guile_cpu_kick_start_vel_y_data, 2, 1 },
	{ "guile_cpu_kick_start_accel_y", 0x0AC3B4u, &guile_cpu_kick_start_accel_y_data, 2, 1 },
	{ "ken_cpu_attack_table", 0x0AC442u, &ken_cpu_attack_table_data, 2, 1 },
	{ "ken_cpu_jump_throw_table", 0x0AC454u, &ken_cpu_jump_throw_table_data, 2, 1 },
	{ "ken_cpu_stand_table", 0x0AC5B0u, &ken_cpu_stand_table_data, 2, 1 },
	{ "ken_cpu_punch_table", 0x0AC5C0u, &ken_cpu_punch_table_data, 2, 1 },
	{ "ken_cpu_punch_light_table", 0x0AC5D2u, &ken_cpu_punch_light_table_data, 2, 1 },
	{ "ken_cpu_kick_heavy_table", 0x0AC63Cu, &ken_cpu_kick_heavy_table_data, 2, 1 },
	{ "ken_cpu_punch_strong_table", 0x0AC710u, &ken_cpu_punch_strong_table_data, 2, 1 },
	{ "ken_cpu_kick_table", 0x0AC76Eu, &ken_cpu_kick_table_data, 2, 1 },
	{ "ken_cpu_kick_light_table", 0x0AC780u, &ken_cpu_kick_light_table_data, 2, 1 },
	{ "ken_cpu_kick_medium_table", 0x0AC7B8u, &ken_cpu_kick_medium_table_data, 2, 1 },
	{ "ken_stand_action_stand_kick_heavy_table", 0x0AC956u, &ken_stand_action_stand_kick_heavy_table_data, 2, 1 },
	{ "ken_cpu_crouch_table", 0x0AC9DEu, &ken_cpu_crouch_table_data, 2, 1 },
	{ "ken_cpu_attack_table_2", 0x0ACB24u, &ken_cpu_attack_table_2_data, 2, 1 },
	{ "ken_cpu_shoryureppa_table", 0x0ACB3Cu, &ken_cpu_shoryureppa_table_data, 2, 1 },
	{ "ken_cpu_crazy_kick_table", 0x0ACD34u, &ken_cpu_crazy_kick_table_data, 2, 1 },
	{ "ken_stand_action_phase_8_sub_2_data", 0x0ACDD8u, &ken_stand_action_phase_8_sub_2_data_data, 2, 1 },
	{ "ken_stand_action_phase_8_sub_4_data", 0x0ACE02u, &ken_stand_action_phase_8_sub_4_data_data, 2, 1 },
	{ "ken_cpu_hadouken_table", 0x0ACE14u, &ken_cpu_hadouken_table_data, 2, 1 },
	{ "ken_cpu_shoryuken_table", 0x0ACED4u, &ken_cpu_shoryuken_table_data, 2, 1 },
	{ "ken_cpu_shoryuken_start_data", 0x0ACF5Au, &ken_cpu_shoryuken_start_data_data, 2, 0 },
	{ "ken_stand_action_phase_4_start_accel_x", 0x0ACF5Cu, &ken_stand_action_phase_4_start_accel_x_data, 2, 0 },
	{ "ken_stand_action_phase_4_start_vel_y", 0x0ACF5Eu, &ken_stand_action_phase_4_start_vel_y_data, 2, 0 },
	{ "ken_stand_action_phase_4_start_accel_y", 0x0ACF60u, &ken_stand_action_phase_4_start_accel_y_data, 2, 0 },
	{ "ken_cpu_air_tatsumaki_table", 0x0AD03Eu, &ken_cpu_air_tatsumaki_table_data, 2, 1 },
	{ "ken_cpu_tatsumaki_start_0AD044_data", 0x0AD0D0u, &ken_cpu_tatsumaki_start_0AD044_data_data, 2, 0 },
	{ "ken_cpu_tatsumaki_table", 0x0AD176u, &ken_cpu_tatsumaki_table_data, 2, 1 },
	{ "ken_stand_action_kick_start_vel_x", 0x0AD1D4u, &ken_stand_action_kick_start_vel_x_data, 2, 1 },
	{ "ken_cpu_tatsumaki_start_data", 0x0AD1DAu, &ken_cpu_tatsumaki_start_data_data, 1, 1 },
	{ "cpu_action_setup_phase_b_table", 0x0AD334u, &cpu_action_setup_phase_b_table_data, 2, 1 },
	{ "cpu_action_setup_phase_b_punch_table", 0x0AD348u, &cpu_action_setup_phase_b_punch_table_data, 2, 1 },
	{ "cpu_action_setup_phase_b_kick_table", 0x0AD3A6u, &cpu_action_setup_phase_b_kick_table_data, 2, 1 },
	{ "chun_cpu_dispatch_table", 0x0AD474u, &chun_cpu_dispatch_table_data, 2, 1 },
	{ "chun_cpu_stand_normal_table", 0x0AD486u, &chun_cpu_stand_normal_table_data, 2, 1 },
	{ "chun_cpu_punch_table", 0x0AD496u, &chun_cpu_punch_table_data, 2, 1 },
	{ "chun_cpu_punch_light_table", 0x0AD4A8u, &chun_cpu_punch_light_table_data, 2, 1 },
	{ "chun_cpu_punch_medium_table", 0x0AD4DEu, &chun_cpu_punch_medium_table_data, 2, 1 },
	{ "chun_cpu_punch_heavy_table", 0x0AD55Au, &chun_cpu_punch_heavy_table_data, 2, 1 },
	{ "chun_cpu_kick_table", 0x0AD64Cu, &chun_cpu_kick_table_data, 2, 1 },
	{ "chun_cpu_kick_light_table", 0x0AD65Eu, &chun_cpu_kick_light_table_data, 2, 1 },
	{ "chun_cpu_kick_medium_table", 0x0AD698u, &chun_cpu_kick_medium_table_data, 2, 1 },
	{ "chun_cpu_kick_heavy_table", 0x0AD766u, &chun_cpu_kick_heavy_table_data, 2, 1 },
	{ "chun_cpu_crouch_normal_table", 0x0AD82Au, &chun_cpu_crouch_normal_table_data, 2, 1 },
	{ "chun_cpu_crouch_punch_table", 0x0AD83Au, &chun_cpu_crouch_punch_table_data, 2, 1 },
	{ "chun_cpu_punch_medium_or_heavy_table", 0x0AD84Cu, &chun_cpu_punch_medium_or_heavy_table_data, 2, 1 },
	{ "chun_cpu_plain_normal_table", 0x0AD882u, &chun_cpu_plain_normal_table_data, 2, 1 },
	{ "chun_cpu_crouch_punch_heavy_table", 0x0AD8B8u, &chun_cpu_crouch_punch_heavy_table_data, 2, 1 },
	{ "chun_cpu_crouch_kick_table", 0x0AD8EEu, &chun_cpu_crouch_kick_table_data, 2, 1 },
	{ "chun_cpu_crouch_kick_light_table", 0x0AD900u, &chun_cpu_crouch_kick_light_table_data, 2, 1 },
	{ "chun_cpu_crouch_kick_medium_table", 0x0AD936u, &chun_cpu_crouch_kick_medium_table_data, 2, 1 },
	{ "chun_cpu_crouch_kick_heavy_table", 0x0AD96Cu, &chun_cpu_crouch_kick_heavy_table_data, 2, 1 },
	{ "chun_cpu_jump_table", 0x0ADA54u, &chun_cpu_jump_table_data, 2, 1 },
	{ "player_action_step_anim_sound_data", 0x0ADB7Au, &player_action_step_anim_sound_data_data, 2, 1 },
	{ "chun_cpu_dispatch_table_2", 0x0ADBDAu, &chun_cpu_dispatch_table_2_data, 2, 1 },
	{ "chun_cpu_senretsu_kyaku_table", 0x0ADBF2u, &chun_cpu_senretsu_kyaku_table_data, 2, 1 },
	{ "chun_cpu_up_kicks_table", 0x0ADCC8u, &chun_cpu_up_kicks_table_data, 2, 1 },
	{ "chun_cpu_up_kicks_start_data", 0x0ADD38u, &chun_cpu_up_kicks_start_data_data, 2, 1 },
	{ "chun_cpu_phase_8_start_accel_x", 0x0ADD3Au, &chun_cpu_phase_8_start_accel_x_data, 2, 1 },
	{ "chun_cpu_phase_8_start_vel_y", 0x0ADD3Cu, &chun_cpu_phase_8_start_vel_y_data, 2, 1 },
	{ "chun_cpu_phase_8_start_accel_y", 0x0ADD3Eu, &chun_cpu_phase_8_start_accel_y_data, 2, 1 },
	{ "chun_cpu_kikoken_table", 0x0ADDFEu, &chun_cpu_kikoken_table_data, 2, 1 },
	{ "chun_cpu_spinning_bird_kick_table", 0x0ADEB6u, &chun_cpu_spinning_bird_kick_table_data, 2, 1 },
	{ "chun_cpu_spinning_bird_kick_launch_cpu_spin_speed", 0x0ADF72u, &chun_cpu_spinning_bird_kick_launch_cpu_spin_speed_data, 2, 1 },
	{ "chun_cpu_spinning_bird_kick_launch_spinning_bird_kick_duration", 0x0ADF78u, &chun_cpu_spinning_bird_kick_launch_spinning_bird_kick_duration_data, 2, 1 },
	{ "chun_cpu_spinning_bird_kick_launch_spinning_bird_kick_frame_timer_halfword", 0x0ADF7Eu, &chun_cpu_spinning_bird_kick_launch_spinning_bird_kick_frame_timer_halfword_data, 2, 1 },
	{ "chun_cpu_spin_frame_set_data", 0x0ADFB2u, &chun_cpu_spin_frame_set_data_data, 2, 1 },
	{ "chun_cpu_air_spinning_bird_kick_table", 0x0AE0A6u, &chun_cpu_air_spinning_bird_kick_table_data, 2, 1 },
	{ "chun_cpu_hyakuretsu_kyaku_table", 0x0AE21Cu, &chun_cpu_hyakuretsu_kyaku_table_data, 2, 1 },
	{ "zangief_cpu_jump_attack_start_table", 0x0AE32Au, &zangief_cpu_jump_attack_start_table_data, 2, 1 },
	{ "zangief_cpu_jump_attack_punch_table", 0x0AE33Au, &zangief_cpu_jump_attack_punch_table_data, 2, 1 },
	{ "zangief_cpu_jump_attack_kick_table", 0x0AE3BAu, &zangief_cpu_jump_attack_kick_table_data, 2, 1 },
	{ "zangief_cpu_dispatch_table", 0x0AE440u, &zangief_cpu_dispatch_table_data, 2, 1 },
	{ "zangief_cpu_stand_normal_table", 0x0AE452u, &zangief_cpu_stand_normal_table_data, 2, 1 },
	{ "zangief_cpu_stand_punch_table", 0x0AE462u, &zangief_cpu_stand_punch_table_data, 2, 1 },
	{ "zangief_cpu_stand_punch_light_table", 0x0AE474u, &zangief_cpu_stand_punch_light_table_data, 2, 1 },
	{ "zangief_cpu_stand_punch_medium_table", 0x0AE4AAu, &zangief_cpu_stand_punch_medium_table_data, 2, 1 },
	{ "zangief_mash_setup_from_table_mash_counter", 0x0AE562u, &zangief_mash_setup_from_table_mash_counter_data, 1, 1 },
	{ "zangief_mash_setup_from_table_far_action_step_mash_counter", 0x0AE566u, &zangief_mash_setup_from_table_far_action_step_mash_counter_data, 1, 1 },
	{ "zangief_mash_setup_from_table_hold_timer", 0x0AE56Au, &zangief_mash_setup_from_table_hold_timer_data, 2, 1 },
	{ "zangief_cpu_hold_mash_data", 0x0AE572u, &zangief_cpu_hold_mash_data_data, 1, 1 },
	{ "zangief_cpu_hold_start_data", 0x0AE576u, &zangief_cpu_hold_start_data_data, 1, 1 },
	{ "zangief_cpu_hold_mash_data_2", 0x0AE57Au, &zangief_cpu_hold_mash_data_2_data, 1, 1 },
	{ "zangief_cpu_hold_mash_data_3", 0x0AE57Eu, &zangief_cpu_hold_mash_data_3_data, 1, 1 },
	{ "zangief_cpu_hold_mash_data_4", 0x0AE582u, &zangief_cpu_hold_mash_data_4_data, 1, 1 },
	{ "zangief_cpu_hold_mash_data_5", 0x0AE586u, &zangief_cpu_hold_mash_data_5_data, 4, 1 },
	{ "zangief_cpu_stand_punch_heavy_table", 0x0AE824u, &zangief_cpu_stand_punch_heavy_table_data, 2, 1 },
	{ "zangief_cpu_stand_kick_table", 0x0AE8AAu, &zangief_cpu_stand_kick_table_data, 2, 1 },
	{ "zangief_cpu_stand_kick_light_table", 0x0AE8BCu, &zangief_cpu_stand_kick_light_table_data, 2, 1 },
	{ "zangief_cpu_stand_kick_medium_table", 0x0AE8F2u, &zangief_cpu_stand_kick_medium_table_data, 2, 1 },
	{ "zangief_cpu_stand_kick_heavy_table", 0x0AEA40u, &zangief_cpu_stand_kick_heavy_table_data, 2, 1 },
	{ "zangief_cpu_crouch_table", 0x0AEAA6u, &zangief_cpu_crouch_table_data, 2, 1 },
	{ "zangief_cpu_crouch_punch_table", 0x0AEAB6u, &zangief_cpu_crouch_punch_table_data, 2, 1 },
	{ "zangief_cpu_crouch_punch_light_table", 0x0AEAC8u, &zangief_cpu_crouch_punch_light_table_data, 2, 1 },
	{ "zangief_cpu_crouch_punch_medium_table", 0x0AEAFEu, &zangief_cpu_crouch_punch_medium_table_data, 2, 1 },
	{ "zangief_cpu_crouch_punch_heavy_table", 0x0AEB64u, &zangief_cpu_crouch_punch_heavy_table_data, 2, 1 },
	{ "zangief_cpu_crouch_kick_table", 0x0AEBCAu, &zangief_cpu_crouch_kick_table_data, 2, 1 },
	{ "player_action_step_anim_data", 0x0AEC56u, &player_action_step_anim_data_data, 2, 1 },
	{ "zangief_cpu_jump_table", 0x0AECB6u, &zangief_cpu_jump_table_data, 2, 1 },
	{ "zangief_cpu_punch_air_throw_table", 0x0AECC6u, &zangief_cpu_punch_air_throw_table_data, 2, 1 },
	{ "zangief_cpu_kick_air_throw_table", 0x0AEDA0u, &zangief_cpu_kick_air_throw_table_data, 2, 1 },
	{ "zangief_cpu_dispatch_table_2", 0x0AEE6Eu, &zangief_cpu_dispatch_table_2_data, 2, 1 },
	{ "zangief_cpu_final_atomic_buster_table", 0x0AEE86u, &zangief_cpu_final_atomic_buster_table_data, 2, 1 },
	{ "zangief_cpu_banishing_flat_table", 0x0AF0F2u, &zangief_cpu_banishing_flat_table_data, 2, 1 },
	{ "zangief_cpu_spinning_pile_driver_table_2", 0x0AF276u, &zangief_cpu_spinning_pile_driver_table_2_data, 2, 1 },
	{ "zangief_cpu_spinning_pile_driver_start_data", 0x0AF2D4u, &zangief_cpu_spinning_pile_driver_start_data_data, 1, 1 },
	{ "zangief_cpu_kick_takeoff_vel_x", 0x0AF314u, &zangief_cpu_kick_takeoff_vel_x_data, 2, 1 },
	{ "zangief_cpu_kick_takeoff_accel_x", 0x0AF316u, &zangief_cpu_kick_takeoff_accel_x_data, 2, 1 },
	{ "zangief_cpu_kick_takeoff_vel_y", 0x0AF318u, &zangief_cpu_kick_takeoff_vel_y_data, 2, 1 },
	{ "zangief_cpu_kick_takeoff_accel_y", 0x0AF31Au, &zangief_cpu_kick_takeoff_accel_y_data, 2, 1 },
	{ "zangief_cpu_kick_sub_8_data", 0x0AF3E0u, &zangief_cpu_kick_sub_8_data_data, 1, 1 },
	{ "zangief_cpu_kick_hit_damage_variance_row", 0x0AF3E4u, &zangief_cpu_kick_hit_damage_variance_row_data, 1, 1 },
	{ "zangief_cpu_kick_hit_damage_variance_row_hurt", 0x0AF3E5u, &zangief_cpu_kick_hit_damage_variance_row_hurt_data, 1, 1 },
	{ "zangief_cpu_spinning_pile_driver_table", 0x0AF42Eu, &zangief_cpu_spinning_pile_driver_table_data, 2, 1 },
	{ "zangief_cpu_spinning_pile_driver_miss_start_data", 0x0AF454u, &zangief_cpu_spinning_pile_driver_miss_start_data_data, 1, 1 },
	{ "zangief_cpu_flying_power_bomb_table", 0x0AF492u, &zangief_cpu_flying_power_bomb_table_data, 2, 1 },
	{ "zangief_cpu_atomic_suplex_table", 0x0AF4BAu, &zangief_cpu_atomic_suplex_table_data, 2, 1 },
	{ "zangief_cpu_phase_6_sub_2_state_variant_2_data", 0x0AF538u, &zangief_cpu_phase_6_sub_2_state_variant_2_data_data, 1, 1 },
	{ "zangief_cpu_phase_6_leap_vel_x", 0x0AF5AEu, &zangief_cpu_phase_6_leap_vel_x_data, 2, 1 },
	{ "zangief_cpu_phase_6_leap_accel_x", 0x0AF5B0u, &zangief_cpu_phase_6_leap_accel_x_data, 2, 1 },
	{ "zangief_cpu_phase_6_leap_vel_y", 0x0AF5B2u, &zangief_cpu_phase_6_leap_vel_y_data, 2, 1 },
	{ "zangief_cpu_phase_6_leap_accel_y", 0x0AF5B4u, &zangief_cpu_phase_6_leap_accel_y_data, 2, 1 },
	{ "zangief_cpu_phase_6_sub_2_state_variant_e_data", 0x0AF6AEu, &zangief_cpu_phase_6_sub_2_state_variant_e_data_data, 1, 1 },
	{ "zangief_cpu_phase_6_slam_damage_variance_row_hurt", 0x0AF6AFu, &zangief_cpu_phase_6_slam_damage_variance_row_hurt_data, 1, 1 },
	{ "zangief_cpu_atomic_suplex_slam_data_2", 0x0AF6B4u, &zangief_cpu_atomic_suplex_slam_data_2_data, 1, 1 },
	{ "zangief_cpu_flying_power_bomb_run_table", 0x0AF75Eu, &zangief_cpu_flying_power_bomb_run_table_data, 2, 1 },
	{ "zangief_cpu_phase_6_sub_4_state_variant_0_data", 0x0AF7B6u, &zangief_cpu_phase_6_sub_4_state_variant_0_data_data, 1, 1 },
	{ "zangief_cpu_phase_6_sub_4_anim_start_vel_x", 0x0AF7BAu, &zangief_cpu_phase_6_sub_4_anim_start_vel_x_data, 2, 1 },
	{ "zangief_cpu_phase_6_sub_4_anim_start_accel_x", 0x0AF7BCu, &zangief_cpu_phase_6_sub_4_anim_start_accel_x_data, 2, 1 },
	{ "zangief_cpu_phase_6_sub_4_anim_start_cpu_fab_reach", 0x0AF7C6u, &zangief_cpu_phase_6_sub_4_anim_start_cpu_fab_reach_data, 2, 1 },
	{ "zangief_cpu_phase_6_sub_4_state_variant_2_data", 0x0AF7CCu, &zangief_cpu_phase_6_sub_4_state_variant_2_data_data, 1, 1 },
	{ "zangief_cpu_flying_power_bomb_caught_table", 0x0AF886u, &zangief_cpu_flying_power_bomb_caught_table_data, 2, 1 },
	{ "dhalsim_cpu_dispatch_table", 0x0AFA2Eu, &dhalsim_cpu_dispatch_table_data, 2, 1 },
	{ "dhalsim_cpu_stand_normal_table", 0x0AFA40u, &dhalsim_cpu_stand_normal_table_data, 2, 1 },
	{ "dhalsim_cpu_punch_table", 0x0AFA50u, &dhalsim_cpu_punch_table_data, 2, 1 },
	{ "dhalsim_cpu_punch_light_table", 0x0AFA62u, &dhalsim_cpu_punch_light_table_data, 2, 1 },
	{ "dhalsim_cpu_punch_medium_table", 0x0AFA92u, &dhalsim_cpu_punch_medium_table_data, 2, 1 },
	{ "dhalsim_cpu_punch_heavy_table", 0x0AFB7Au, &dhalsim_cpu_punch_heavy_table_data, 2, 1 },
	{ "dhalsim_cpu_kick_table", 0x0AFC52u, &dhalsim_cpu_kick_table_data, 2, 1 },
	{ "dhalsim_cpu_stand_kick_light_table", 0x0AFC64u, &dhalsim_cpu_stand_kick_light_table_data, 2, 1 },
	{ "dhalsim_cpu_attack_table", 0x0AFCACu, &dhalsim_cpu_attack_table_data, 2, 1 },
	{ "dhalsim_cpu_stand_kick_heavy_table", 0x0AFCF4u, &dhalsim_cpu_stand_kick_heavy_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_normal_table", 0x0AFD3Cu, &dhalsim_cpu_crouch_normal_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_punch_table", 0x0AFD4Cu, &dhalsim_cpu_crouch_punch_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_punch_light_table", 0x0AFD5Eu, &dhalsim_cpu_crouch_punch_light_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_punch_medium_table", 0x0AFD96u, &dhalsim_cpu_crouch_punch_medium_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_punch_heavy_table", 0x0AFDDEu, &dhalsim_cpu_crouch_punch_heavy_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_kick_table", 0x0AFE26u, &dhalsim_cpu_crouch_kick_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_kick_light_table", 0x0AFE38u, &dhalsim_cpu_crouch_kick_light_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_kick_slide_table", 0x0AFE8Eu, &dhalsim_cpu_crouch_kick_slide_table_data, 2, 1 },
	{ "dhalsim_cpu_crouch_kick_heavy_table", 0x0AFEE2u, &dhalsim_cpu_crouch_kick_heavy_table_data, 2, 1 },
	{ "action_anim_start_data", 0x0AFF48u, &action_anim_start_data_data, 2, 1 },
	{ "anim_46_velocity_by_sel_vel_x", 0x0AFF92u, &anim_46_velocity_by_sel_vel_x_data, 2, 1 },
	{ "dhalsim_cpu_yoga_drill_data", 0x0B0092u, &dhalsim_cpu_yoga_drill_data_data, 1, 1 },
	{ "dhalsim_cpu_drill_table", 0x0B00E0u, &dhalsim_cpu_drill_table_data, 2, 1 },
	{ "cpu_normal_dispatch_f_table", 0x0B0140u, &cpu_normal_dispatch_f_table_data, 2, 1 },
	{ "dhalsim_cpu_yoga_blast_table", 0x0B0156u, &dhalsim_cpu_yoga_blast_table_data, 2, 1 },
	{ "dhalsim_cpu_yoga_inferno_table", 0x0B022Au, &dhalsim_cpu_yoga_inferno_table_data, 2, 1 },
	{ "dhalsim_cpu_yoga_fire_table", 0x0B031Cu, &dhalsim_cpu_yoga_fire_table_data, 2, 1 },
	{ "dhalsim_cpu_yoga_flame_table", 0x0B0404u, &dhalsim_cpu_yoga_flame_table_data, 2, 1 },
	{ "dhalsim_cpu_yoga_teleport_table", 0x0B04E2u, &dhalsim_cpu_yoga_teleport_table_data, 2, 1 },
	{ "dhalsim_teleport_target_x_data", 0x0B0590u, &dhalsim_teleport_target_x_data_data, 2, 1 },
	{ "cpu_state_machine_head_table", 0x0B0606u, &cpu_state_machine_head_table_data, 2, 1 },
	{ "dictator_cpu_table", 0x0B06DAu, &dictator_cpu_table_data, 2, 1 },
	{ "dictator_cpu_stand_normal_table", 0x0B06EAu, &dictator_cpu_stand_normal_table_data, 2, 1 },
	{ "dictator_cpu_punch_table", 0x0B06FAu, &dictator_cpu_punch_table_data, 2, 1 },
	{ "dictator_cpu_far_or_near_normal_table", 0x0B070Cu, &dictator_cpu_far_or_near_normal_table_data, 2, 1 },
	{ "dictator_cpu_punch_or_throw_table", 0x0B0776u, &dictator_cpu_punch_or_throw_table_data, 2, 1 },
	{ "dictator_cpu_phase_g_punch_heavy_table", 0x0B0830u, &dictator_cpu_phase_g_punch_heavy_table_data, 2, 1 },
	{ "dictator_cpu_kick_table", 0x0B08ACu, &dictator_cpu_kick_table_data, 2, 1 },
	{ "dictator_cpu_phase_g_kick_light_table", 0x0B08BEu, &dictator_cpu_phase_g_kick_light_table_data, 2, 1 },
	{ "dictator_normal_by_substate_table", 0x0B08F8u, &dictator_normal_by_substate_table_data, 2, 1 },
	{ "dictator_cpu_phase_g_kick_heavy_table", 0x0B0932u, &dictator_cpu_phase_g_kick_heavy_table_data, 2, 1 },
	{ "dictator_cpu_crouch_normal_table", 0x0B096Cu, &dictator_cpu_crouch_normal_table_data, 2, 1 },
	{ "dictator_cpu_substate_g_animate_vel_x", 0x0B09FCu, &dictator_cpu_substate_g_animate_vel_x_data, 2, 1 },
	{ "dictator_cpu_substate_g_animate_accel_x", 0x0B09FEu, &dictator_cpu_substate_g_animate_accel_x_data, 2, 1 },
	{ "dictator_cpu_dispatch_table", 0x0B0A7Eu, &dictator_cpu_dispatch_table_data, 2, 1 },
	{ "dictator_cpu_knee_press_nightmare_table", 0x0B0AA8u, &dictator_cpu_knee_press_nightmare_table_data, 2, 1 },
	{ "dictator_cpu_devil_reverse_table", 0x0B0BE8u, &dictator_cpu_devil_reverse_table_data, 2, 1 },
	{ "dictator_cpu_phase_8_sub_4_data", 0x0B0D42u, &dictator_cpu_phase_8_sub_4_data_data, 1, 1 },
	{ "dictator_cpu_psycho_crusher_table", 0x0B0EDCu, &dictator_cpu_psycho_crusher_table_data, 2, 1 },
	{ "dictator_cpu_punch_animate_vel_x", 0x0B0F6Cu, &dictator_cpu_punch_animate_vel_x_data, 2, 1 },
	{ "dictator_cpu_punch_animate_double_knee_press_motion_step_halfword", 0x0B0F6Eu, &dictator_cpu_punch_animate_double_knee_press_motion_step_halfword_data, 2, 1 },
	{ "dictator_cpu_punch_animate_psycho_crusher_frames", 0x0B0F78u, &dictator_cpu_punch_animate_psycho_crusher_frames_data, 2, 1 },
	{ "action_anim_sel_start_data", 0x0B0FFAu, &action_anim_sel_start_data_data, 2, 1 },
	{ "dictator_cpu_head_stomp_table", 0x0B1012u, &dictator_cpu_head_stomp_table_data, 2, 1 },
	{ "dictator_cpu_head_stomp_start_data", 0x0B110Eu, &dictator_cpu_head_stomp_start_data_data, 2, 1 },
	{ "dictator_cpu_head_stomp_follow_up_table", 0x0B12C0u, &dictator_cpu_head_stomp_follow_up_table_data, 2, 1 },
	{ "dictator_cpu_head_stomp_glide_table", 0x0B12FCu, &dictator_cpu_head_stomp_glide_table_data, 2, 1 },
	{ "dictator_cpu_double_knee_press_table", 0x0B1398u, &dictator_cpu_double_knee_press_table_data, 2, 1 },
	{ "dictator_win_pose_table", 0x0B143Cu, &dictator_win_pose_table_data, 2, 1 },
	{ "sagat_win_pose_table", 0x0B14C2u, &sagat_win_pose_table_data, 2, 1 },
	{ "sagat_cpu_table", 0x0B159Cu, &sagat_cpu_table_data, 2, 1 },
	{ "sagat_cpu_stand_normal_table", 0x0B15ACu, &sagat_cpu_stand_normal_table_data, 2, 1 },
	{ "sagat_cpu_punch_table", 0x0B15BCu, &sagat_cpu_punch_table_data, 2, 1 },
	{ "sagat_cpu_punch_light_table", 0x0B15CEu, &sagat_cpu_punch_light_table_data, 2, 1 },
	{ "sagat_cpu_punch_medium_table", 0x0B1638u, &sagat_cpu_punch_medium_table_data, 2, 1 },
	{ "sagat_cpu_punch_heavy_table", 0x0B16F8u, &sagat_cpu_punch_heavy_table_data, 2, 1 },
	{ "sagat_cpu_kick_table", 0x0B1768u, &sagat_cpu_kick_table_data, 2, 1 },
	{ "sagat_cpu_crouch_normal_table", 0x0B1796u, &sagat_cpu_crouch_normal_table_data, 2, 1 },
	{ "sagat_cpu_dispatch_table", 0x0B180Au, &sagat_cpu_dispatch_table_data, 2, 1 },
	{ "sagat_cpu_tiger_genocide_table", 0x0B1820u, &sagat_cpu_tiger_genocide_table_data, 2, 1 },
	{ "sagat_cpu_tiger_knee_table", 0x0B19EEu, &sagat_cpu_tiger_knee_table_data, 2, 1 },
	{ "sagat_cpu_tiger_knee_start_data", 0x0B19FAu, &sagat_cpu_tiger_knee_start_data_data, 2, 1 },
	{ "sagat_cpu_phase_6_start_accel_x", 0x0B19FCu, &sagat_cpu_phase_6_start_accel_x_data, 2, 1 },
	{ "sagat_cpu_phase_6_start_vel_y", 0x0B19FEu, &sagat_cpu_phase_6_start_vel_y_data, 2, 1 },
	{ "sagat_cpu_phase_6_start_accel_y", 0x0B1A00u, &sagat_cpu_phase_6_start_accel_y_data, 2, 1 },
	{ "sagat_cpu_tiger_shot_table", 0x0B1B7Cu, &sagat_cpu_tiger_shot_table_data, 2, 1 },
	{ "sagat_cpu_tiger_uppercut_table", 0x0B1C42u, &sagat_cpu_tiger_uppercut_table_data, 2, 1 },
	{ "sagat_cpu_tiger_uppercut_start_data", 0x0B1C98u, &sagat_cpu_tiger_uppercut_start_data_data, 2, 0 },
	{ "sagat_cpu_phase_4_start_accel_x", 0x0B1C9Au, &sagat_cpu_phase_4_start_accel_x_data, 2, 0 },
	{ "sagat_cpu_phase_4_start_vel_y", 0x0B1C9Cu, &sagat_cpu_phase_4_start_vel_y_data, 2, 0 },
	{ "sagat_cpu_phase_4_start_accel_y", 0x0B1C9Eu, &sagat_cpu_phase_4_start_accel_y_data, 2, 0 },
	{ "boxer_cpu_dispatch_table", 0x0B1D94u, &boxer_cpu_dispatch_table_data, 2, 1 },
	{ "boxer_cpu_stand_normal_table", 0x0B1DA6u, &boxer_cpu_stand_normal_table_data, 2, 1 },
	{ "boxer_cpu_punch_table", 0x0B1DB6u, &boxer_cpu_punch_table_data, 2, 1 },
	{ "boxer_cpu_punch_start_table", 0x0B1DDAu, &boxer_cpu_punch_start_table_data, 2, 1 },
	{ "boxer_cpu_punch_run_table", 0x0B1E60u, &boxer_cpu_punch_run_table_data, 2, 1 },
	{ "boxer_cpu_throw_table", 0x0B1EBAu, &boxer_cpu_throw_table_data, 2, 1 },
	{ "boxer_cpu_kick_table", 0x0B1F5Eu, &boxer_cpu_kick_table_data, 2, 1 },
	{ "boxer_cpu_kick_start_table", 0x0B1F82u, &boxer_cpu_kick_start_table_data, 2, 1 },
	{ "boxer_cpu_kick_run_table", 0x0B1FDCu, &boxer_cpu_kick_run_table_data, 2, 1 },
	{ "boxer_cpu_crouch_table", 0x0B2032u, &boxer_cpu_crouch_table_data, 2, 1 },
	{ "boxer_cpu_crouch_start_table", 0x0B2060u, &boxer_cpu_crouch_start_table_data, 2, 1 },
	{ "boxer_cpu_crouch_run_table", 0x0B209Eu, &boxer_cpu_crouch_run_table_data, 2, 1 },
	{ "boxer_cpu_jump_attack_start_table", 0x0B210Eu, &boxer_cpu_jump_attack_start_table_data, 2, 1 },
	{ "boxer_cpu_dispatch_table_2", 0x0B2198u, &boxer_cpu_dispatch_table_2_data, 2, 1 },
	{ "boxer_cpu_dash_ground_table", 0x0B21B2u, &boxer_cpu_dash_ground_table_data, 2, 1 },
	{ "boxer_cpu_dash_ground_start_data", 0x0B223Cu, &boxer_cpu_dash_ground_start_data_data, 2, 1 },
	{ "boxer_cpu_phase_a_start_dash_upper_motion_window", 0x0B2242u, &boxer_cpu_phase_a_start_dash_upper_motion_window_data, 2, 1 },
	{ "boxer_cpu_phase_a_start_dash_upper_strength_limit", 0x0B2248u, &boxer_cpu_phase_a_start_dash_upper_strength_limit_data, 2, 1 },
	{ "boxer_cpu_slide_start_accel_x", 0x0B22D0u, &boxer_cpu_slide_start_accel_x_data, 2, 1 },
	{ "boxer_cpu_crazy_buffalo_table", 0x0B2350u, &boxer_cpu_crazy_buffalo_table_data, 2, 1 },
	{ "boxer_cpu_turn_punch_table", 0x0B25F4u, &boxer_cpu_turn_punch_table_data, 2, 1 },
	{ "boxer_cpu_punch_sub_windows", 0x0B2658u, &boxer_cpu_punch_sub_windows_data, 1, 1 },
	{ "boxer_cpu_turn_punch_start_data", 0x0B2678u, &boxer_cpu_turn_punch_start_data_data, 1, 1 },
	{ "boxer_cpu_punch_sub_2_data", 0x0B26D6u, &boxer_cpu_punch_sub_2_data_data, 2, 1 },
	{ "boxer_cpu_punch_animate_accel_x", 0x0B26D8u, &boxer_cpu_punch_animate_accel_x_data, 2, 1 },
	{ "boxer_cpu_dash_table", 0x0B271Au, &boxer_cpu_dash_table_data, 2, 1 },
	{ "boxer_cpu_dash_start_data", 0x0B2794u, &boxer_cpu_dash_start_data_data, 2, 1 },
	{ "boxer_cpu_kick_start_dash_straight_motion_step", 0x0B279Au, &boxer_cpu_kick_start_dash_straight_motion_step_data, 2, 1 },
	{ "boxer_cpu_kick_slide_accel_x", 0x0B27FAu, &boxer_cpu_kick_slide_accel_x_data, 2, 1 },
	{ "boxer_cpu_buffalo_headbutt_table", 0x0B2856u, &boxer_cpu_buffalo_headbutt_table_data, 2, 1 },
	{ "boxer_cpu_headbutt_start_data", 0x0B28A4u, &boxer_cpu_headbutt_start_data_data, 2, 1 },
	{ "boxer_cpu_phase_8_start_vel_y", 0x0B28A6u, &boxer_cpu_phase_8_start_vel_y_data, 2, 1 },
	{ "boxer_cpu_phase_8_start_accel_x", 0x0B28A8u, &boxer_cpu_phase_8_start_accel_x_data, 2, 1 },
	{ "boxer_cpu_phase_8_start_accel_y", 0x0B28AAu, &boxer_cpu_phase_8_start_accel_y_data, 2, 1 },
	{ "boxer_win_pose_table", 0x0B295Cu, &boxer_win_pose_table_data, 2, 1 },
	{ "winlose_character_pose_j_state_variant_2_table", 0x0B29BEu, &winlose_character_pose_j_state_variant_2_table_data, 2, 1 },
	{ "winlose_character_pose_j_state_variant_2_c7_0_table", 0x0B29CEu, &winlose_character_pose_j_state_variant_2_c7_0_table_data, 2, 1 },
	{ "claw_cpu_table", 0x0B2ABCu, &claw_cpu_table_data, 2, 1 },
	{ "claw_cpu_stand_normal_table", 0x0B2ACEu, &claw_cpu_stand_normal_table_data, 2, 1 },
	{ "claw_cpu_punch_table", 0x0B2ADEu, &claw_cpu_punch_table_data, 2, 1 },
	{ "claw_cpu_crouch_punch_table", 0x0B2AF0u, &claw_cpu_crouch_punch_table_data, 2, 1 },
	{ "claw_cpu_far_or_near_normal_table", 0x0B2B5Au, &claw_cpu_far_or_near_normal_table_data, 2, 1 },
	{ "claw_cpu_punch_or_throw_table", 0x0B2C2Cu, &claw_cpu_punch_or_throw_table_data, 2, 1 },
	{ "claw_cpu_kick_table", 0x0B2CA8u, &claw_cpu_kick_table_data, 2, 1 },
	{ "claw_cpu_phase_j1_kick_light_table", 0x0B2CBAu, &claw_cpu_phase_j1_kick_light_table_data, 2, 1 },
	{ "claw_cpu_phase_j1_kick_medium_table", 0x0B2CF4u, &claw_cpu_phase_j1_kick_medium_table_data, 2, 1 },
	{ "claw_cpu_phase_j1_kick_heavy_table", 0x0B2D2Eu, &claw_cpu_phase_j1_kick_heavy_table_data, 2, 1 },
	{ "claw_cpu_crouch_normal_table", 0x0B2D68u, &claw_cpu_crouch_normal_table_data, 2, 1 },
	{ "claw_normal_by_substate_table", 0x0B2D78u, &claw_normal_by_substate_table_data, 2, 1 },
	{ "claw_cpu_crouch_kick_table", 0x0B2DA6u, &claw_cpu_crouch_kick_table_data, 2, 1 },
	{ "claw_cpu_air_throw_table", 0x0B2E7Au, &claw_cpu_air_throw_table_data, 2, 1 },
	{ "claw_cpu_dispatch_table", 0x0B2F70u, &claw_cpu_dispatch_table_data, 2, 1 },
	{ "claw_cpu_rolling_crystal_flash_table", 0x0B2F8Cu, &claw_cpu_rolling_crystal_flash_table_data, 2, 1 },
	{ "claw_cpu_phase_e_takeoff_vel_x", 0x0B2FF2u, &claw_cpu_phase_e_takeoff_vel_x_data, 2, 1 },
	{ "claw_cpu_phase_e_takeoff_accel_x", 0x0B2FF4u, &claw_cpu_phase_e_takeoff_accel_x_data, 2, 1 },
	{ "claw_cpu_phase_e_takeoff_vel_y", 0x0B2FF6u, &claw_cpu_phase_e_takeoff_vel_y_data, 2, 1 },
	{ "claw_cpu_phase_e_takeoff_accel_y", 0x0B2FF8u, &claw_cpu_phase_e_takeoff_accel_y_data, 2, 1 },
	{ "claw_sky_high_claw_dive_table", 0x0B3056u, &claw_sky_high_claw_dive_table_data, 2, 1 },
	{ "claw_cpu_flying_barcelona_table", 0x0B30FCu, &claw_cpu_flying_barcelona_table_data, 2, 1 },
	{ "claw_barcelona_jump_table", 0x0B3110u, &claw_barcelona_jump_table_data, 2, 1 },
	{ "claw_cpu_barcelona_flight_table", 0x0B3224u, &claw_cpu_barcelona_flight_table_data, 2, 1 },
	{ "claw_cpu_izuna_drop_table", 0x0B33B4u, &claw_cpu_izuna_drop_table_data, 2, 1 },
	{ "claw_cpu_rolling_izuna_drop_table", 0x0B34FAu, &claw_cpu_rolling_izuna_drop_table_data, 2, 1 },
	{ "claw_cpu_sky_high_claw_table", 0x0B3898u, &claw_cpu_sky_high_claw_table_data, 2, 1 },
	{ "claw_cpu_scarlet_terror_table", 0x0B38A8u, &claw_cpu_scarlet_terror_table_data, 2, 1 },
	{ "claw_cpu_phase_a_sub_2_anim_start_vel_x", 0x0B38F8u, &claw_cpu_phase_a_sub_2_anim_start_vel_x_data, 2, 1 },
	{ "claw_cpu_phase_a_sub_2_anim_start_vel_y", 0x0B38FAu, &claw_cpu_phase_a_sub_2_anim_start_vel_y_data, 2, 1 },
	{ "claw_cpu_phase_a_sub_2_anim_start_accel_x", 0x0B38FCu, &claw_cpu_phase_a_sub_2_anim_start_accel_x_data, 2, 1 },
	{ "claw_cpu_phase_a_sub_2_anim_start_accel_y", 0x0B38FEu, &claw_cpu_phase_a_sub_2_anim_start_accel_y_data, 2, 1 },
	{ "claw_cpu_scarlet_terror_slide_start_pos_y", 0x0B3910u, &claw_cpu_scarlet_terror_slide_start_pos_y_data, 2, 1 },
	{ "claw_cpu_back_flip_punches_table", 0x0B3A54u, &claw_cpu_back_flip_punches_table_data, 2, 1 },
	{ "claw_cpu_back_flip_kicks_table", 0x0B3B4Au, &claw_cpu_back_flip_kicks_table_data, 2, 1 },
	{ "claw_win_pose_table", 0x0B3BDCu, &claw_win_pose_table_data, 2, 1 },
	{ "cammy_cpu_dispatch_table", 0x0B3D44u, &cammy_cpu_dispatch_table_data, 2, 1 },
	{ "cammy_cpu_stand_normal_table", 0x0B3D56u, &cammy_cpu_stand_normal_table_data, 2, 1 },
	{ "cammy_cpu_punch_table", 0x0B3D66u, &cammy_cpu_punch_table_data, 2, 1 },
	{ "cammy_cpu_light_normal_table", 0x0B3D78u, &cammy_cpu_light_normal_table_data, 2, 1 },
	{ "cammy_cpu_stand_punch_medium_table", 0x0B3DF6u, &cammy_cpu_stand_punch_medium_table_data, 2, 1 },
	{ "cammy_cpu_stand_punch_heavy_table", 0x0B3E5Eu, &cammy_cpu_stand_punch_heavy_table_data, 2, 1 },
	{ "cammy_cpu_kick_table", 0x0B3F88u, &cammy_cpu_kick_table_data, 2, 1 },
	{ "cammy_cpu_stand_kick_light_table", 0x0B3F9Au, &cammy_cpu_stand_kick_light_table_data, 2, 1 },
	{ "cammy_cpu_kick_medium_or_heavy_table", 0x0B4062u, &cammy_cpu_kick_medium_or_heavy_table_data, 2, 1 },
	{ "cammy_cpu_punch_medium_or_heavy_table", 0x0B40CEu, &cammy_cpu_punch_medium_or_heavy_table_data, 2, 1 },
	{ "cammy_cpu_crouch_normal_table", 0x0B413Au, &cammy_cpu_crouch_normal_table_data, 2, 1 },
	{ "cammy_cpu_dispatch_table_2", 0x0B434Au, &cammy_cpu_dispatch_table_2_data, 2, 1 },
	{ "cammy_cpu_hooligan_combination_table", 0x0B4360u, &cammy_cpu_hooligan_combination_table_data, 2, 1 },
	{ "cammy_cpu_phase_8_start_data", 0x0B439Au, &cammy_cpu_phase_8_start_data_data, 2, 0 },
	{ "cammy_cpu_phase_8_sub_2_data", 0x0B43FEu, &cammy_cpu_phase_8_sub_2_data_data, 2, 1 },
	{ "cammy_cpu_phase_8_takeoff_accel_x", 0x0B4400u, &cammy_cpu_phase_8_takeoff_accel_x_data, 2, 1 },
	{ "cammy_cpu_phase_8_takeoff_vel_y", 0x0B4402u, &cammy_cpu_phase_8_takeoff_vel_y_data, 2, 1 },
	{ "cammy_cpu_phase_8_takeoff_accel_y", 0x0B4404u, &cammy_cpu_phase_8_takeoff_accel_y_data, 2, 1 },
	{ "cammy_cpu_hooligan_combination_grab_table", 0x0B448Eu, &cammy_cpu_hooligan_combination_grab_table_data, 2, 1 },
	{ "cammy_cpu_hooligan_combination_air_grab_table", 0x0B45C4u, &cammy_cpu_hooligan_combination_air_grab_table_data, 2, 1 },
	{ "cammy_cpu_hooligan_combination_slide_dispatch_table", 0x0B46E2u, &cammy_cpu_hooligan_combination_slide_dispatch_table_data, 2, 1 },
	{ "cammy_cpu_phase_8_sub_c_state_variant_0_data", 0x0B4722u, &cammy_cpu_phase_8_sub_c_state_variant_0_data_data, 2, 1 },
	{ "cammy_cpu_spin_drive_smasher_table", 0x0B47C6u, &cammy_cpu_spin_drive_smasher_table_data, 2, 1 },
	{ "cammy_cpu_spiral_arrow_table", 0x0B4A76u, &cammy_cpu_spiral_arrow_table_data, 2, 1 },
	{ "cammy_cpu_punch_takeoff_vel_x", 0x0B4AFEu, &cammy_cpu_punch_takeoff_vel_x_data, 2, 1 },
	{ "cammy_cpu_punch_takeoff_accel_x", 0x0B4B00u, &cammy_cpu_punch_takeoff_accel_x_data, 2, 1 },
	{ "cammy_cpu_punch_takeoff_vel_y", 0x0B4B02u, &cammy_cpu_punch_takeoff_vel_y_data, 2, 1 },
	{ "cammy_cpu_punch_takeoff_accel_y", 0x0B4B04u, &cammy_cpu_punch_takeoff_accel_y_data, 2, 1 },
	{ "cammy_cpu_punch_sub_4_data", 0x0B4B7Cu, &cammy_cpu_punch_sub_4_data_data, 2, 1 },
	{ "cammy_cpu_punch_land_accel_x", 0x0B4B7Eu, &cammy_cpu_punch_land_accel_x_data, 2, 1 },
	{ "cammy_cpu_slide_dust_data", 0x0B4C14u, &cammy_cpu_slide_dust_data_data, 1, 1 },
	{ "cpu_characters_cpu_projectile_random_launch_data", 0x0B4C1Cu, &cpu_characters_cpu_projectile_random_launch_data_data, 2, 1 },
	{ "cammy_cpu_spinning_knuckle_table", 0x0B4C46u, &cammy_cpu_spinning_knuckle_table_data, 2, 1 },
	{ "cammy_cpu_phase_4_takeoff_vel_x", 0x0B4CA6u, &cammy_cpu_phase_4_takeoff_vel_x_data, 2, 1 },
	{ "cammy_cpu_phase_4_takeoff_accel_x", 0x0B4CA8u, &cammy_cpu_phase_4_takeoff_accel_x_data, 2, 1 },
	{ "cammy_cpu_phase_4_takeoff_vel_y", 0x0B4CAAu, &cammy_cpu_phase_4_takeoff_vel_y_data, 2, 1 },
	{ "cammy_cpu_phase_4_takeoff_accel_y", 0x0B4CACu, &cammy_cpu_phase_4_takeoff_accel_y_data, 2, 1 },
	{ "cammy_cpu_jump_table", 0x0B4D3Cu, &cammy_cpu_jump_table_data, 2, 1 },
	{ "cammy_cpu_air_punch_throw_table", 0x0B4D4Cu, &cammy_cpu_air_punch_throw_table_data, 2, 1 },
	{ "cammy_cpu_air_kick_throw_table", 0x0B4E1Cu, &cammy_cpu_air_kick_throw_table_data, 2, 1 },
	{ "cammy_cpu_cannon_spike_table", 0x0B4F4Au, &cammy_cpu_cannon_spike_table_data, 2, 1 },
	{ "cammy_cpu_kick_takeoff_vel_x", 0x0B4FD0u, &cammy_cpu_kick_takeoff_vel_x_data, 2, 1 },
	{ "cammy_cpu_kick_takeoff_accel_x", 0x0B4FD2u, &cammy_cpu_kick_takeoff_accel_x_data, 2, 1 },
	{ "cammy_cpu_kick_takeoff_vel_y", 0x0B4FD4u, &cammy_cpu_kick_takeoff_vel_y_data, 2, 1 },
	{ "cammy_cpu_kick_takeoff_accel_y", 0x0B4FD6u, &cammy_cpu_kick_takeoff_accel_y_data, 2, 1 },
	{ "cammy_cpu_kick_sub_2_data", 0x0B4FE8u, &cammy_cpu_kick_sub_2_data_data, 1, 1 },
	{ "cammy_cpu_kick_sub_4_data", 0x0B5032u, &cammy_cpu_kick_sub_4_data_data, 2, 1 },
	{ "cammy_cpu_cannon_spike_flight_vel_y", 0x0B5038u, &cammy_cpu_cannon_spike_flight_vel_y_data, 2, 1 },
	{ "cammy_cpu_cannon_spike_flight_accel_y", 0x0B503Au, &cammy_cpu_cannon_spike_flight_accel_y_data, 2, 1 },
	{ "cammy_cpu_kick_sub_6_data", 0x0B509Eu, &cammy_cpu_kick_sub_6_data_data, 2, 1 },
	{ "hawk_cpu_jump_attack_start_table", 0x0B51D8u, &hawk_cpu_jump_attack_start_table_data, 2, 1 },
	{ "cpu_action_phase_l_punch_table", 0x0B51E8u, &cpu_action_phase_l_punch_table_data, 2, 1 },
	{ "hawk_cpu_dispatch_table", 0x0B52A0u, &hawk_cpu_dispatch_table_data, 2, 1 },
	{ "hawk_cpu_stand_normal_table", 0x0B52B0u, &hawk_cpu_stand_normal_table_data, 2, 1 },
	{ "hawk_cpu_punch_table", 0x0B52C0u, &hawk_cpu_punch_table_data, 2, 1 },
	{ "hawk_cpu_punch_light_table", 0x0B52D2u, &hawk_cpu_punch_light_table_data, 2, 1 },
	{ "hawk_cpu_punch_medium_table", 0x0B530Au, &hawk_cpu_punch_medium_table_data, 2, 1 },
	{ "hawk_cpu_punch_heavy_table", 0x0B5368u, &hawk_cpu_punch_heavy_table_data, 2, 1 },
	{ "hawk_cpu_kick_table", 0x0B53C8u, &hawk_cpu_kick_table_data, 2, 1 },
	{ "hawk_cpu_kick_light_table", 0x0B53DAu, &hawk_cpu_kick_light_table_data, 2, 1 },
	{ "hawk_cpu_kick_medium_table", 0x0B5416u, &hawk_cpu_kick_medium_table_data, 2, 1 },
	{ "hawk_cpu_kick_heavy_table", 0x0B5450u, &hawk_cpu_kick_heavy_table_data, 2, 1 },
	{ "hawk_cpu_crouch_table", 0x0B54AEu, &hawk_cpu_crouch_table_data, 2, 1 },
	{ "hawk_cpu_dispatch_table_2", 0x0B566Eu, &hawk_cpu_dispatch_table_2_data, 2, 1 },
	{ "hawk_cpu_double_typhoon_table", 0x0B5682u, &hawk_cpu_double_typhoon_table_data, 2, 1 },
	{ "hawk_cpu_tomahawk_buster_table", 0x0B5958u, &hawk_cpu_tomahawk_buster_table_data, 2, 1 },
	{ "hawk_cpu_punch_sub_2_data", 0x0B59BAu, &hawk_cpu_punch_sub_2_data_data, 2, 1 },
	{ "hawk_cpu_punch_takeoff_accel_x", 0x0B59BCu, &hawk_cpu_punch_takeoff_accel_x_data, 2, 1 },
	{ "hawk_cpu_punch_takeoff_vel_y", 0x0B59BEu, &hawk_cpu_punch_takeoff_vel_y_data, 2, 1 },
	{ "hawk_cpu_punch_takeoff_accel_y", 0x0B59C0u, &hawk_cpu_punch_takeoff_accel_y_data, 2, 1 },
	{ "hawk_cpu_condor_dive_table", 0x0B5AA4u, &hawk_cpu_condor_dive_table_data, 2, 1 },
	{ "hawk_cpu_mexican_typhoon_table", 0x0B5C40u, &hawk_cpu_mexican_typhoon_table_data, 2, 1 },
	{ "hawk_cpu_kick_sub_2_data", 0x0B5CC8u, &hawk_cpu_kick_sub_2_data_data, 2, 1 },
	{ "hawk_cpu_kick_takeoff_accel_x", 0x0B5CCAu, &hawk_cpu_kick_takeoff_accel_x_data, 2, 1 },
	{ "hawk_cpu_kick_takeoff_vel_y", 0x0B5CCCu, &hawk_cpu_kick_takeoff_vel_y_data, 2, 1 },
	{ "hawk_cpu_kick_takeoff_accel_y", 0x0B5CCEu, &hawk_cpu_kick_takeoff_accel_y_data, 2, 1 },
	{ "hawk_cpu_kick_sub_4_data", 0x0B5CE0u, &hawk_cpu_kick_sub_4_data_data, 2, 1 },
	{ "hawk_cpu_kick_ascend_accel_y", 0x0B5CE2u, &hawk_cpu_kick_ascend_accel_y_data, 2, 1 },
	{ "hawk_cpu_kick_sub_8_data", 0x0B5DE2u, &hawk_cpu_kick_sub_8_data_data, 2, 1 },
	{ "fei_cpu_dispatch_table", 0x0B5F18u, &fei_cpu_dispatch_table_data, 2, 1 },
	{ "fei_cpu_air_throw_table", 0x0B5F2Au, &fei_cpu_air_throw_table_data, 2, 1 },
	{ "fei_cpu_stand_normal_table", 0x0B5FD6u, &fei_cpu_stand_normal_table_data, 2, 1 },
	{ "fei_cpu_punch_table", 0x0B5FE6u, &fei_cpu_punch_table_data, 2, 1 },
	{ "fei_cpu_light_normal_table", 0x0B5FF8u, &fei_cpu_light_normal_table_data, 2, 1 },
	{ "fei_cpu_punch_medium_or_heavy_table", 0x0B6032u, &fei_cpu_punch_medium_or_heavy_table_data, 2, 1 },
	{ "fei_cpu_stand_punch_heavy_table", 0x0B6090u, &fei_cpu_stand_punch_heavy_table_data, 2, 1 },
	{ "fei_cpu_kick_table", 0x0B6166u, &fei_cpu_kick_table_data, 2, 1 },
	{ "fei_rekkaken_last_hit_table", 0x0B6178u, &fei_rekkaken_last_hit_table_data, 2, 1 },
	{ "fei_cpu_kick_medium_table", 0x0B61B4u, &fei_cpu_kick_medium_table_data, 2, 1 },
	{ "fei_cpu_kick_heavy_table", 0x0B622Eu, &fei_cpu_kick_heavy_table_data, 2, 1 },
	{ "fei_cpu_crouch_normal_table", 0x0B64EAu, &fei_cpu_crouch_normal_table_data, 2, 1 },
	{ "fei_cpu_dispatch_table_2", 0x0B6556u, &fei_cpu_dispatch_table_2_data, 2, 1 },
	{ "fei_cpu_rekku_kyaku_table", 0x0B656Cu, &fei_cpu_rekku_kyaku_table_data, 2, 1 },
	{ "fei_cpu_phase_4_sub_2_data", 0x0B65E0u, &fei_cpu_phase_4_sub_2_data_data, 2, 1 },
	{ "fei_cpu_phase_4_takeoff_accel_x", 0x0B65E2u, &fei_cpu_phase_4_takeoff_accel_x_data, 2, 1 },
	{ "fei_cpu_phase_4_takeoff_vel_y", 0x0B65E4u, &fei_cpu_phase_4_takeoff_vel_y_data, 2, 1 },
	{ "fei_cpu_phase_4_takeoff_accel_y", 0x0B65E6u, &fei_cpu_phase_4_takeoff_accel_y_data, 2, 1 },
	{ "fei_cpu_phase_6_table", 0x0B6668u, &fei_cpu_phase_6_table_data, 2, 1 },
	{ "fei_cpu_rekkaken_table", 0x0B68C6u, &fei_cpu_rekkaken_table_data, 2, 1 },
	{ "fei_cpu_punch_start_data", 0x0B696Au, &fei_cpu_punch_start_data_data, 1, 1 },
	{ "fei_cpu_rekkaken_hit_table", 0x0B6992u, &fei_cpu_rekkaken_hit_table_data, 2, 1 },
	{ "fei_cpu_rekkaken_hit_2_table", 0x0B6A3Au, &fei_cpu_rekkaken_hit_2_table_data, 2, 1 },
	{ "fei_cpu_rekkaken_hit_3_table", 0x0B6A4Eu, &fei_cpu_rekkaken_hit_3_table_data, 2, 1 },
	{ "fei_cpu_punch_sub_8_state_variant_6_data", 0x0B6A90u, &fei_cpu_punch_sub_8_state_variant_6_data_data, 1, 1 },
	{ "cpu_velocity_from_anim_sel_data", 0x0B6B40u, &cpu_velocity_from_anim_sel_data_data, 2, 1 },
	{ "fei_cpu_velocity_from_anim_sel_accel_x", 0x0B6B42u, &fei_cpu_velocity_from_anim_sel_accel_x_data, 2, 1 },
	{ "fei_cpu_velocity_from_anim_sel_rekka_chain_strength", 0x0B6B70u, &fei_cpu_velocity_from_anim_sel_rekka_chain_strength_data, 2, 1 },
	{ "fei_cpu_velocity_from_anim_sel_rekka_frames", 0x0B6B72u, &fei_cpu_velocity_from_anim_sel_rekka_frames_data, 2, 1 },
	{ "fei_cpu_velocity_from_anim_sel_rekka_phase_1_frames", 0x0B6B74u, &fei_cpu_velocity_from_anim_sel_rekka_phase_1_frames_data, 2, 1 },
	{ "fei_cpu_velocity_from_anim_sel_rekka_phase_2_frames", 0x0B6B76u, &fei_cpu_velocity_from_anim_sel_rekka_phase_2_frames_data, 2, 1 },
	{ "fei_cpu_shien_kyaku_table", 0x0B6C0Cu, &fei_cpu_shien_kyaku_table_data, 2, 1 },
	{ "fei_cpu_shien_kyaku_start_data", 0x0B6C4Eu, &fei_cpu_shien_kyaku_start_data_data, 2, 1 },
	{ "fei_cpu_kick_start_accel_x", 0x0B6C54u, &fei_cpu_kick_start_accel_x_data, 2, 1 },
	{ "fei_cpu_kick_start_vel_y", 0x0B6C5Au, &fei_cpu_kick_start_vel_y_data, 2, 1 },
	{ "fei_cpu_kick_start_accel_y", 0x0B6C60u, &fei_cpu_kick_start_accel_y_data, 2, 1 },
	{ "deejay_cpu_jump_attack_start_table", 0x0B6D46u, &deejay_cpu_jump_attack_start_table_data, 2, 1 },
	{ "deejay_cpu_jump_punch_table", 0x0B6D5Au, &deejay_cpu_jump_punch_table_data, 2, 1 },
	{ "deejay_cpu_jump_kick_table", 0x0B6DB8u, &deejay_cpu_jump_kick_table_data, 2, 1 },
	{ "deejay_cpu_table", 0x0B6E36u, &deejay_cpu_table_data, 2, 1 },
	{ "deejay_cpu_stand_normal_table", 0x0B6E46u, &deejay_cpu_stand_normal_table_data, 2, 1 },
	{ "deejay_cpu_punch_table", 0x0B6E56u, &deejay_cpu_punch_table_data, 2, 1 },
	{ "deejay_cpu_punch_light_table", 0x0B6E68u, &deejay_cpu_punch_light_table_data, 2, 1 },
	{ "deejay_cpu_punch_medium_table", 0x0B6EA2u, &deejay_cpu_punch_medium_table_data, 2, 1 },
	{ "deejay_cpu_punch_heavy_table", 0x0B6F00u, &deejay_cpu_punch_heavy_table_data, 2, 1 },
	{ "deejay_cpu_kick_table", 0x0B6FACu, &deejay_cpu_kick_table_data, 2, 1 },
	{ "deejay_cpu_kick_light_table", 0x0B6FBEu, &deejay_cpu_kick_light_table_data, 2, 1 },
	{ "deejay_cpu_kick_medium_table", 0x0B6FFAu, &deejay_cpu_kick_medium_table_data, 2, 1 },
	{ "deejay_cpu_kick_heavy_table", 0x0B705Au, &deejay_cpu_kick_heavy_table_data, 2, 1 },
	{ "deejay_cpu_crouch_normal_table", 0x0B7172u, &deejay_cpu_crouch_normal_table_data, 2, 1 },
	{ "deejay_cpu_slide_kick_table", 0x0B71BEu, &deejay_cpu_slide_kick_table_data, 2, 1 },
	{ "deejay_cpu_dispatch_table", 0x0B7272u, &deejay_cpu_dispatch_table_data, 2, 1 },
	{ "deejay_cpu_rolling_sobat_table", 0x0B7296u, &deejay_cpu_rolling_sobat_table_data, 2, 1 },
	{ "deejay_cpu_jackknife_maximum_table", 0x0B74C2u, &deejay_cpu_jackknife_maximum_table_data, 2, 1 },
	{ "deejay_cpu_phase_6_takeoff_vel_x", 0x0B752Cu, &deejay_cpu_phase_6_takeoff_vel_x_data, 2, 1 },
	{ "deejay_cpu_phase_6_takeoff_accel_x", 0x0B752Eu, &deejay_cpu_phase_6_takeoff_accel_x_data, 2, 1 },
	{ "deejay_cpu_phase_6_takeoff_vel_y", 0x0B7530u, &deejay_cpu_phase_6_takeoff_vel_y_data, 2, 1 },
	{ "deejay_cpu_phase_6_takeoff_accel_y", 0x0B7532u, &deejay_cpu_phase_6_takeoff_accel_y_data, 2, 1 },
	{ "deejay_cpu_air_slasher_table", 0x0B75AEu, &deejay_cpu_air_slasher_table_data, 2, 1 },
	{ "deejay_cpu_sobat_carnival_table", 0x0B765Au, &deejay_cpu_sobat_carnival_table_data, 2, 1 },
	{ "deejay_cpu_rolling_sobat_start_data", 0x0B7666u, &deejay_cpu_rolling_sobat_start_data_data, 2, 1 },
	{ "deejay_cpu_kick_start_accel_x", 0x0B7668u, &deejay_cpu_kick_start_accel_x_data, 2, 1 },
	{ "deejay_cpu_kick_start_vel_y", 0x0B766Au, &deejay_cpu_kick_start_vel_y_data, 2, 1 },
	{ "deejay_cpu_kick_start_accel_y", 0x0B766Cu, &deejay_cpu_kick_start_accel_y_data, 2, 1 },
	{ "deejay_cpu_machine_gun_upper_table", 0x0B7806u, &deejay_cpu_machine_gun_upper_table_data, 2, 1 },
	{ "deejay_cpu_phase_4_sub_2_data", 0x0B78C0u, &deejay_cpu_phase_4_sub_2_data_data, 2, 1 },
	{ "cpu_state_machine_head_entrance_step_table", 0x0B79ACu, &cpu_state_machine_head_entrance_step_table_data, 2, 1 },
	{ "cpu_state_e1_dispatch_table", 0x0B7A20u, &cpu_state_e1_dispatch_table_data, 2, 1 },
	{ "akuma_cpu_attack_table", 0x0B7BC0u, &akuma_cpu_attack_table_data, 2, 1 },
	{ "akuma_cpu_stand_table", 0x0B7BD0u, &akuma_cpu_stand_table_data, 2, 1 },
	{ "akuma_cpu_punch_table", 0x0B7BE0u, &akuma_cpu_punch_table_data, 2, 1 },
	{ "akuma_cpu_punch_light_table", 0x0B7BF2u, &akuma_cpu_punch_light_table_data, 2, 1 },
	{ "akuma_cpu_strong_substate_table", 0x0B7C5Cu, &akuma_cpu_strong_substate_table_data, 2, 1 },
	{ "akuma_stand_action_stand_punch_heavy_table", 0x0B7D30u, &akuma_stand_action_stand_punch_heavy_table_data, 2, 1 },
	{ "akuma_cpu_kick_table", 0x0B7D8Eu, &akuma_cpu_kick_table_data, 2, 1 },
	{ "akuma_cpu_kick_light_table", 0x0B7DA0u, &akuma_cpu_kick_light_table_data, 2, 1 },
	{ "akuma_stand_action_stand_kick_medium_table", 0x0B7DD8u, &akuma_stand_action_stand_kick_medium_table_data, 2, 1 },
	{ "akuma_stand_action_stand_kick_heavy_table", 0x0B7E34u, &akuma_stand_action_stand_kick_heavy_table_data, 2, 1 },
	{ "akuma_cpu_crouch_table", 0x0B7E92u, &akuma_cpu_crouch_table_data, 2, 1 },
	{ "akuma_cpu_attack_table_2", 0x0B7FB6u, &akuma_cpu_attack_table_2_data, 2, 1 },
	{ "akuma_cpu_ashura_senku_table", 0x0B7FCEu, &akuma_cpu_ashura_senku_table_data, 2, 1 },
	{ "akuma_stand_action_phase_a_animate_vel_x", 0x0B805Cu, &akuma_stand_action_phase_a_animate_vel_x_data, 2, 1 },
	{ "akuma_stand_action_phase_a_animate_accel_x", 0x0B805Eu, &akuma_stand_action_phase_a_animate_accel_x_data, 2, 1 },
	{ "akuma_stand_action_phase_a_animate_cpu_ashura_senku_stop_speed", 0x0B806Cu, &akuma_stand_action_phase_a_animate_cpu_ashura_senku_stop_speed_data, 2, 1 },
	{ "akuma_stand_action_phase_a_animate_cpu_ashura_senku_timer", 0x0B8074u, &akuma_stand_action_phase_a_animate_cpu_ashura_senku_timer_data, 1, 1 },
	{ "akuma_cpu_gou_hadouken_table", 0x0B80EAu, &akuma_cpu_gou_hadouken_table_data, 2, 1 },
	{ "akuma_cpu_air_hadouken_table", 0x0B81C6u, &akuma_cpu_air_hadouken_table_data, 2, 1 },
	{ "akuma_cpu_goshoryuken_table", 0x0B82B0u, &akuma_cpu_goshoryuken_table_data, 2, 1 },
	{ "akuma_cpu_goshoryuken_start_data", 0x0B8324u, &akuma_cpu_goshoryuken_start_data_data, 2, 0 },
	{ "akuma_stand_action_phase_4_start_accel_x", 0x0B8326u, &akuma_stand_action_phase_4_start_accel_x_data, 2, 0 },
	{ "akuma_stand_action_phase_4_start_vel_y", 0x0B8328u, &akuma_stand_action_phase_4_start_vel_y_data, 2, 0 },
	{ "akuma_stand_action_phase_4_start_accel_y", 0x0B832Au, &akuma_stand_action_phase_4_start_accel_y_data, 2, 0 },
	{ "akuma_cpu_air_tatsumaki_table", 0x0B83DAu, &akuma_cpu_air_tatsumaki_table_data, 2, 1 },
	{ "akuma_cpu_tatsumaki_start_0B83E0_data", 0x0B845Eu, &akuma_cpu_tatsumaki_start_0B83E0_data_data, 2, 0 },
	{ "akuma_cpu_tatsumaki_table", 0x0B8504u, &akuma_cpu_tatsumaki_table_data, 2, 1 },
	{ "akuma_stand_action_kick_start_vel_x", 0x0B8566u, &akuma_stand_action_kick_start_vel_x_data, 2, 1 },
	{ "load_throw_box_data", 0x0B868Cu, &load_throw_box_data_data, 2, 1 },
	{ "cpu_characters_load_throw_box_old_data", 0x0B887Eu, &cpu_characters_load_throw_box_old_data_data, 2, 1 },
	{ "cpu_entrance_9a_init_anim_record", 0x0B982Au, &cpu_entrance_9a_init_anim_record_data, 2, 0 },
	{ "cpu_entrance_9a_init_data", 0x0B987Au, &cpu_entrance_9a_init_data_data, 2, 0 },
	{ "stage_scenery_ryu_table", 0x0BDA3Au, &stage_scenery_ryu_table_data, 2, 1 },
	{ "stage_scenery_ryu_state_2_table", 0x0BDA7Cu, &stage_scenery_ryu_state_2_table_data, 2, 1 },
	{ "stage_scenery_ryu_show_sprite_frame", 0x0BDAD8u, &stage_scenery_ryu_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_honda_table", 0x0BDAF8u, &stage_scenery_honda_table_data, 2, 1 },
	{ "stage_scenery_honda_state_2_table", 0x0BDB1Eu, &stage_scenery_honda_state_2_table_data, 2, 1 },
	{ "stage_scenery_blanka_table", 0x0BDB62u, &stage_scenery_blanka_table_data, 2, 1 },
	{ "stage_scenery_blanka_state_2_table", 0x0BDB90u, &stage_scenery_blanka_state_2_table_data, 2, 1 },
	{ "stage_scenery_guile_table", 0x0BDBD4u, &stage_scenery_guile_table_data, 2, 1 },
	{ "stage_scenery_guile_state_2_table", 0x0BDC0Au, &stage_scenery_guile_state_2_table_data, 2, 1 },
	{ "stage_scenery_guile_show_sprite_frame", 0x0BDC4Cu, &stage_scenery_guile_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_ken_table", 0x0BDC6Cu, &stage_scenery_ken_table_data, 2, 1 },
	{ "stage_scenery_ken_state_2_table", 0x0BDC9Au, &stage_scenery_ken_state_2_table_data, 2, 1 },
	{ "stage_scenery_ken_show_sprite_frame", 0x0BDCDCu, &stage_scenery_ken_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_chun_table", 0x0BDCFCu, &stage_scenery_chun_table_data, 2, 1 },
	{ "stage_scenery_chun_state_2_table", 0x0BDD28u, &stage_scenery_chun_state_2_table_data, 2, 1 },
	{ "stage_scenery_zangief_table", 0x0BDD74u, &stage_scenery_zangief_table_data, 2, 1 },
	{ "stage_scenery_zangief_state_2_table", 0x0BDDAAu, &stage_scenery_zangief_state_2_table_data, 2, 1 },
	{ "stage_scenery_zangief_show_sprite_frame", 0x0BDDECu, &stage_scenery_zangief_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_dhalsim_table", 0x0BDE0Cu, &stage_scenery_dhalsim_table_data, 2, 1 },
	{ "stage_scenery_dhalsim_state_2_table", 0x0BDE42u, &stage_scenery_dhalsim_state_2_table_data, 2, 1 },
	{ "stage_scenery_dhalsim_show_sprite_frame", 0x0BDE84u, &stage_scenery_dhalsim_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_dictator_table", 0x0BDEA4u, &stage_scenery_dictator_table_data, 2, 1 },
	{ "stage_scenery_dictator_state_2_table", 0x0BDECAu, &stage_scenery_dictator_state_2_table_data, 2, 1 },
	{ "stage_scenery_sagat_table", 0x0BDF0Eu, &stage_scenery_sagat_table_data, 2, 1 },
	{ "stage_scenery_sagat_state_2_table", 0x0BDF44u, &stage_scenery_sagat_state_2_table_data, 2, 1 },
	{ "stage_scenery_sagat_show_sprite_frame", 0x0BDF86u, &stage_scenery_sagat_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_boxer_table", 0x0BDFA6u, &stage_scenery_boxer_table_data, 2, 1 },
	{ "stage_scenery_boxer_state_2_table", 0x0BDFDCu, &stage_scenery_boxer_state_2_table_data, 2, 1 },
	{ "stage_scenery_boxer_show_sprite_frame", 0x0BE01Eu, &stage_scenery_boxer_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_claw_table", 0x0BE03Eu, &stage_scenery_claw_table_data, 2, 1 },
	{ "stage_scenery_claw_state_2_table", 0x0BE064u, &stage_scenery_claw_state_2_table_data, 2, 1 },
	{ "stage_scenery_cammy_table", 0x0BE0A8u, &stage_scenery_cammy_table_data, 2, 1 },
	{ "stage_scenery_cammy_state_2_table", 0x0BE0D6u, &stage_scenery_cammy_state_2_table_data, 2, 1 },
	{ "stage_scenery_cammy_show_sprite_frame", 0x0BE118u, &stage_scenery_cammy_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_hawk_table", 0x0BE138u, &stage_scenery_hawk_table_data, 2, 1 },
	{ "stage_scenery_hawk_state_2_table", 0x0BE15Eu, &stage_scenery_hawk_state_2_table_data, 2, 1 },
	{ "stage_scenery_fei_table", 0x0BE1A2u, &stage_scenery_fei_table_data, 2, 1 },
	{ "stage_scenery_fei_state_2_table", 0x0BE1D8u, &stage_scenery_fei_state_2_table_data, 2, 1 },
	{ "stage_scenery_fei_show_sprite_frame", 0x0BE21Au, &stage_scenery_fei_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_deejay_table", 0x0BE23Au, &stage_scenery_deejay_table_data, 2, 1 },
	{ "stage_scenery_deejay_state_2_table", 0x0BE278u, &stage_scenery_deejay_state_2_table_data, 2, 1 },
	{ "deejay_show_data", 0x0BE2D6u, &deejay_show_data_data, 2, 1 },
	{ "stage_scenery_deejay_show_sprite_frame", 0x0BE2DEu, &stage_scenery_deejay_show_sprite_frame_data, 2, 1 },
	{ "stage_scenery_ryu_state_2_sub_4_table", 0x0BE2FEu, &stage_scenery_ryu_state_2_sub_4_table_data, 2, 1 },
	{ "stage_scenery_ryu_state_2_sub_4_04_0_data", 0x0BE330u, &stage_scenery_ryu_state_2_sub_4_04_0_data_data, 1, 1 },
	{ "stage_scenery_1d_stage_scenery_sprites_put_data", 0x0BE3BEu, &stage_scenery_1d_stage_scenery_sprites_put_data_data, 2, 1 },
	{ "stage_scenery_1d_stage_scenery_sprites_put_data_2", 0x0BE3DEu, &stage_scenery_1d_stage_scenery_sprites_put_data_2_data, 2, 1 },
	{ "stage_scenery_1d_stage_scenery_sprites_put_data_3", 0x0BE3FEu, &stage_scenery_1d_stage_scenery_sprites_put_data_3_data, 2, 1 },
	{ "winner_quote_pick_timer", 0x0BE43Cu, &winner_quote_pick_timer_data, 1, 1 },
	{ "hit_facing_by_box_kind_table", 0x0BE7B2u, &hit_facing_by_box_kind_table_data, 2, 1 },
	{ "hit_combo_bookkeeping_sound_id", 0x0BE956u, &hit_combo_bookkeeping_sound_id_data, 2, 1 },
	{ "hit_combo_bookkeeping_data", 0x0BE958u, &hit_combo_bookkeeping_data_data, 2, 1 },
	{ "hit_bonus_award_data", 0x0BE9B8u, &hit_bonus_award_data_data, 4, 1 },
	{ "combo_big_hit_count_update_hit_bonus_bcd", 0x0BEA08u, &combo_big_hit_count_update_hit_bonus_bcd_data, 2, 0 },
	{ "hit_flags_take_table", 0x0BEED8u, &hit_flags_take_table_data, 2, 1 },
	{ "hit_reaction_from_box_table", 0x0BEFCAu, &hit_reaction_from_box_table_data, 2, 1 },
	{ "spawn_hit_effect_variant_data", 0x0BF37Eu, &spawn_hit_effect_variant_data_data, 1, 1 },
	{ "pick_vulnerability_box_table", 0x0BF434u, &pick_vulnerability_box_table_data, 2, 1 },
	{ "contact_test_data", 0x0BF93Eu, &contact_test_data_data, 2, 1 },
	{ "contact_test_sound_id", 0x0BF940u, &contact_test_sound_id_data, 2, 1 },
	{ "player_colour_table", 0x0BFAF2u, &player_colour_table_data, 2, 0 },
	{ "screen_origin_pick_table", 0x0C7410u, &screen_origin_pick_table_data, 2, 1 },
	{ "frame_lookup_data", 0x0C74E4u, &frame_lookup_data_data, 4, 1 },
	{ "emit_object_tiles_data", 0x0C7BEEu, &emit_object_tiles_data_data, 1, 0 },
	{ "sprite_order_c0_data", 0x0C7D9Au, &sprite_order_c0_data_data, 2, 1 },
	{ "sprite_order_c0_table", 0x0C7E02u, &sprite_order_c0_table_data, 2, 1 },
	{ "stage_pool_objects_alloc_data", 0x0C845Cu, &stage_pool_objects_alloc_data_data, 4, 1 },
	{ "obja_type_table", 0x0C8E48u, &obja_type_table_data, 4, 1 },
	{ "stage_obja_0_table", 0x0C8E5Cu, &stage_obja_0_table_data, 2, 1 },
	{ "split_object_start_data", 0x0C8EA6u, &split_object_start_data_data, 1, 1 },
	{ "split_object_start_spawn_param", 0x0C8EC4u, &split_object_start_spawn_param_data, 1, 1 },
	{ "split_object_start_timer_b", 0x0C8EE2u, &split_object_start_timer_b_data, 1, 1 },
	{ "split_object_start_accel_x", 0x0C8F00u, &split_object_start_accel_x_data, 1, 1 },
	{ "split_object_start_script_bank_long", 0x0C8F1Eu, &split_object_start_script_bank_long_data, 2, 0 },
	{ "split_dispatch7_read_table", 0x0C9024u, &split_dispatch7_read_table_data, 2, 1 },
	{ "split_object_frame_ptr_data", 0x0C909Cu, &split_object_frame_ptr_data_data, 4, 1 },
	{ "stage_obja_1_table", 0x0C9150u, &stage_obja_1_table_data, 2, 1 },
	{ "split_object_script_step_data", 0x0C91D2u, &split_object_script_step_data_data, 4, 1 },
	{ "split_object_script_start_data", 0x0C91E2u, &split_object_script_start_data_data, 2, 1 },
	{ "stage_objects_spawn_data", 0x0CABFAu, &stage_objects_spawn_data_data, 4, 1 },
	{ "stage_objects_spawn_b_data", 0x0CBF94u, &stage_objects_spawn_b_data_data, 4, 1 },
	{ "camera_state_main_table", 0x0CC42Eu, &camera_state_main_table_data, 2, 1 },
	{ "camera_substate_main_table", 0x0CC43Eu, &camera_substate_main_table_data, 2, 1 },
	{ "camera_follow_dispatch_table", 0x0CC4DEu, &camera_follow_dispatch_table_data, 2, 1 },
	{ "camera_follow_dispatch_y_table", 0x0CC62Cu, &camera_follow_dispatch_y_table_data, 2, 1 },
	{ "camera_state_layer_a_table", 0x0CC6F8u, &camera_state_layer_a_table_data, 2, 1 },
	{ "camera_substate_layer_a_table", 0x0CC708u, &camera_substate_layer_a_table_data, 2, 1 },
	{ "camera_layer_a_dispatch_x_table", 0x0CC7DCu, &camera_layer_a_dispatch_x_table_data, 2, 1 },
	{ "camera_layer_a_dispatch_y_table", 0x0CC868u, &camera_layer_a_dispatch_y_table_data, 2, 1 },
	{ "camera_pan_dispatch_table", 0x0CC900u, &camera_pan_dispatch_table_data, 2, 1 },
	{ "camera_state_layer_b_table", 0x0CC9ACu, &camera_state_layer_b_table_data, 2, 1 },
	{ "camera_substate_layer_b_table", 0x0CC9BCu, &camera_substate_layer_b_table_data, 2, 1 },
	{ "camera_layer_b_dispatch_x_table", 0x0CCA28u, &camera_layer_b_dispatch_x_table_data, 2, 1 },
	{ "camera_layer_b_gate_y_table", 0x0CCA62u, &camera_layer_b_gate_y_table_data, 2, 1 },
	{ "scroll_tiles_load_layer_a_data_2", 0x0CCB2Cu, &scroll_tiles_load_layer_a_data_2_data, 2, 1 },
	{ "scroll_tiles_load_main_data_2", 0x0CCB9Cu, &scroll_tiles_load_main_data_2_data, 2, 1 },
	{ "scroll_tiles_load_layer_b_data_2", 0x0CCC0Cu, &scroll_tiles_load_layer_b_data_2_data, 2, 1 },
	{ "scene_layer_columns_put_data", 0x0CD0F0u, &scene_layer_columns_put_data_data, 2, 1 },
	{ "tile_column_set_pick_table", 0x0CD5E8u, &tile_column_set_pick_table_data, 2, 1 },
	{ "camera_state_layer_c_table", 0x0CDAC0u, &camera_state_layer_c_table_data, 2, 1 },
	{ "scene_rows_step_data", 0x0CDC22u, &scene_rows_step_data_data, 4, 1 },
	{ "row_scroll_buffer_step_table", 0x0CDCDEu, &row_scroll_buffer_step_table_data, 2, 1 },
	{ "test_menu_scene_step_table", 0x0CE5BCu, &test_menu_scene_step_table_data, 2, 1 },
	{ "test_menu_dispatch_table", 0x0CE6E0u, &test_menu_dispatch_table_data, 2, 1 },
	{ "test_menu_input_page_table", 0x0CE6FEu, &test_menu_input_page_table_data, 2, 1 },
	{ "test_menu_addon_counters_draw_data", 0x0CE95Eu, &test_menu_addon_counters_draw_data_data, 1, 0 },
	{ "test_menu_addon_counters_draw_data_2", 0x0CE95Fu, &test_menu_addon_counters_draw_data_2_data, 1, 0 },
	{ "test_menu_addon_counters_draw_data_3", 0x0CE960u, &test_menu_addon_counters_draw_data_3_data, 1, 0 },
	{ "test_menu_addon_counters_draw_data_4", 0x0CE961u, &test_menu_addon_counters_draw_data_4_data, 1, 0 },
	{ "test_menu_addon_counters_draw_data_5", 0x0CE962u, &test_menu_addon_counters_draw_data_5_data, 1, 0 },
	{ "test_menu_addon_counters_draw_data_6", 0x0CE963u, &test_menu_addon_counters_draw_data_6_data, 1, 0 },
	{ "test_menu_output_page_table", 0x0CEA72u, &test_menu_output_page_table_data, 2, 1 },
	{ "test_menu_config_page_table", 0x0CEB5Au, &test_menu_config_page_table_data, 2, 1 },
	{ "test_menu_config_page_run_table", 0x0CEBE6u, &test_menu_config_page_run_table_data, 2, 1 },
	{ "test_menu_memory_page_table", 0x0CF078u, &test_menu_memory_page_table_data, 2, 1 },
	{ "test_menu_ram_check_b_data", 0x0CF134u, &test_menu_ram_check_b_data_data, 2, 1 },
	{ "test_menu_ram_pattern_check_data", 0x0CF202u, &test_menu_ram_pattern_check_data_data, 2, 1 },
	{ "test_menu_color_page_table", 0x0CF256u, &test_menu_color_page_table_data, 2, 1 },
	{ "test_menu_grid_page_table", 0x0CF2E6u, &test_menu_grid_page_table_data, 2, 1 },
	{ "test_menu_viewer_page_table", 0x0CF40Eu, &test_menu_viewer_page_table_data, 2, 1 },
	{ "test_menu_viewer_page_run_table", 0x0CF496u, &test_menu_viewer_page_run_table_data, 2, 1 },
	{ "test_menu_viewer_a_table", 0x0CF4F2u, &test_menu_viewer_a_table_data, 2, 1 },
	{ "test_menu_viewer_b_table", 0x0CF918u, &test_menu_viewer_b_table_data, 2, 1 },
	{ "test_menu_viewer_c_table", 0x0CFB8Cu, &test_menu_viewer_c_table_data, 2, 1 },
	{ "test_menu_viewer_d_table", 0x0CFDECu, &test_menu_viewer_d_table_data, 2, 1 },
	{ "hex_digit_column_step_data", 0x0D00A8u, &hex_digit_column_step_data_data, 2, 1 },
	{ "tilemap_band_effect_fill_data", 0x0D06BAu, &tilemap_band_effect_fill_data_data, 2, 0 },
	{ "test_screens_test_text_list_draw_data", 0x0D1F86u, &test_screens_test_text_list_draw_data_data, 2, 0 },
	{ "test_menu_sound_page_table", 0x0D24AAu, &test_menu_sound_page_table_data, 2, 1 },
	{ "row_scroll_fill_h_data", 0x0E06E6u, &row_scroll_fill_h_data_data, 2, 0 },
	{ "hit_reactions_strike_damage_variance_data", 0x0E7996u, &hit_reactions_strike_damage_variance_data_data, 1, 0 },
	{ "ladder_background_set_data", 0x0E8756u, &ladder_background_set_data_data, 1, 0 },
	{ "build_ladder_data", 0x0E87F6u, &build_ladder_data_data, 1, 0 },
	{ "game_match_stage_intro_settle_camera_frame_tick_rate", 0x0E992Cu, &game_match_stage_intro_settle_camera_frame_tick_rate_data, 2, 1 },
	{ "blanka_throw_offsets_by_opponent_data", 0x100230u, &blanka_throw_offsets_by_opponent_data_data, 4, 0 },
	{ "zangief_cpu_player_place_from_opponent_frame_data_2", 0x100240u, &zangief_cpu_player_place_from_opponent_frame_data_2_data, 4, 0 },
	{ "claw_cpu_player_place_from_opponent_frame_data_2", 0x100254u, &claw_cpu_player_place_from_opponent_frame_data_2_data, 4, 0 },
	{ "cammy_cpu_player_place_from_opponent_frame_data_2", 0x100258u, &cammy_cpu_player_place_from_opponent_frame_data_2_data, 4, 0 },
	{ "fei_cpu_player_place_from_opponent_frame_data_2", 0x100260u, &fei_cpu_player_place_from_opponent_frame_data_2_data, 4, 0 },
	{ "deejay_kick_throw_hold_data_2", 0x100264u, &deejay_kick_throw_hold_data_2_data, 4, 0 },
	{ "claw_weapon_roll_data", 0x10026Cu, &claw_weapon_roll_data_data, 4, 0 },
	{ "player_effect_99_init_data", 0x1002ACu, &player_effect_99_init_data_data, 4, 0 },
	{ "stage_prop_24_step_variant_10_init_anim_record", 0x1002FCu, &stage_prop_24_step_variant_10_init_anim_record_data, 4, 0 },
	{ "stage_prop_24_step_variant_10_init_anim_record_2", 0x100300u, &stage_prop_24_step_variant_10_init_anim_record_2_data, 4, 0 },
	{ "anim_loader_ryu_data", 0x10FF46u, &anim_loader_ryu_data_data, 2, 1 },
	{ "anim_loader_honda_data", 0x1165F6u, &anim_loader_honda_data_data, 2, 1 },
	{ "anim_loader_blanka_data", 0x11EA44u, &anim_loader_blanka_data_data, 2, 1 },
	{ "anim_loader_guile_data", 0x128292u, &anim_loader_guile_data_data, 2, 1 },
	{ "anim_loader_ken_data", 0x130C14u, &anim_loader_ken_data_data, 2, 1 },
	{ "anim_loader_chun_data", 0x138BACu, &anim_loader_chun_data_data, 2, 1 },
	{ "anim_loader_zangief_data", 0x1423F4u, &anim_loader_zangief_data_data, 2, 1 },
	{ "anim_load_dhalsim_table_data", 0x14B750u, &anim_load_dhalsim_table_data_data, 2, 1 },
	{ "anim_loader_dictator_data", 0x1531ECu, &anim_loader_dictator_data_data, 2, 1 },
	{ "anim_loader_sagat_data", 0x15B564u, &anim_loader_sagat_data_data, 2, 1 },
	{ "anim_loader_boxer_data", 0x1609CEu, &anim_loader_boxer_data_data, 2, 1 },
	{ "anim_loader_claw_data", 0x167F22u, &anim_loader_claw_data_data, 2, 1 },
	{ "anim_loader_cammy_data", 0x16EED0u, &anim_loader_cammy_data_data, 2, 1 },
	{ "anim_loader_hawk_data", 0x177946u, &anim_loader_hawk_data_data, 2, 1 },
	{ "anim_loader_fei_data", 0x17E8F4u, &anim_loader_fei_data_data, 2, 1 },
	{ "anim_loader_deejay_data", 0x186478u, &anim_loader_deejay_data_data, 2, 1 },
	{ "anim_loader_akuma_data", 0x18F402u, &anim_loader_akuma_data_data, 2, 1 },
	{ "anim_loader_akuma_cpu_data", 0x193DF8u, &anim_loader_akuma_cpu_data_data, 2, 1 },
	{ "anim_loader_old_ryu_data", 0x1A7840u, &anim_loader_old_ryu_data_data, 2, 1 },
	{ "anim_loader_old_honda_data", 0x1AD9D6u, &anim_loader_old_honda_data_data, 2, 1 },
	{ "anim_loader_old_blanka_data", 0x1B523Cu, &anim_loader_old_blanka_data_data, 2, 1 },
	{ "anim_loader_old_guile_data", 0x1BDE2Cu, &anim_loader_old_guile_data_data, 2, 1 },
	{ "anim_loader_old_ken_data", 0x1C5E42u, &anim_loader_old_ken_data_data, 2, 1 },
	{ "anim_loader_old_chun_data", 0x1CCB9Eu, &anim_loader_old_chun_data_data, 2, 1 },
	{ "anim_loader_old_zangief_data", 0x1D5A6Au, &anim_loader_old_zangief_data_data, 2, 1 },
	{ "anim_loader_old_dhalsim_data", 0x1DE46Cu, &anim_loader_old_dhalsim_data_data, 2, 1 },
	{ "anim_loader_old_dictator_data", 0x1E5166u, &anim_loader_old_dictator_data_data, 2, 1 },
	{ "anim_loader_old_sagat_data", 0x1ECD1Au, &anim_loader_old_sagat_data_data, 2, 1 },
	{ "anim_loader_old_boxer_data", 0x1F1F7Cu, &anim_loader_old_boxer_data_data, 2, 1 },
	{ "anim_loader_old_claw_data", 0x1F8A80u, &anim_loader_old_claw_data_data, 2, 1 },
	{ "anim_loader_old_cammy_data", 0x1FF4A8u, &anim_loader_old_cammy_data_data, 2, 1 },
	{ "anim_loader_old_hawk_data", 0x207536u, &anim_loader_old_hawk_data_data, 2, 1 },
	{ "anim_loader_old_fei_data", 0x20E258u, &anim_loader_old_fei_data_data, 2, 1 },
	{ "anim_loader_old_deejay_data", 0x2156E6u, &anim_loader_old_deejay_data_data, 2, 1 },
	{ "hit_reactions_strike_damage_base_data", 0x24EA54u, &hit_reactions_strike_damage_base_data_data, 2, 0 },
	{ "strike_damage_base_data_2", 0x24EA76u, &strike_damage_base_data_2_data, 2, 0 },
	{ "ai_reach_data", 0x24EB2Cu, &ai_reach_data_data, 4, 0 },
	{ "attract_intro_5b_orbit_place_data", 0x2F9874u, &attract_intro_5b_orbit_place_data_data, 2, 0 },
	{ "attract_intro_5b_orbit_place_data_2", 0x2F9876u, &attract_intro_5b_orbit_place_data_2_data, 2, 0 },
};

const size_t game_table_count = 3469;
