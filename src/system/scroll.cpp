/**
 *    Name:        system/scroll.cpp
 *    Description: the scroll layers: the cameras' y steps, layer A's opening pan and layer B's camera, the stages'
 *                 tile sets and cameras, the tile columns copied into the three scroll planes, and the row
 *                 scroll tables each stage fills every frame
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The loops count as the 68000's dbra does: count+1 times, the last pass 4 cycles dearer than the others.
 *    A camera's y is kept as 16.16 fixed point (the word before stage_cam_y0/stage_cam_y1 holds its fraction),
 *    and so are the row scroll values, whose whole part is what a row holds.
 */
#include "game.h"

namespace {

/* Layer A's opening pan (layer_a_pan_dispatch). */
enum : uint8_t { PAN_ARM = 0, PAN_DELAY = 2, PAN_STEP = 4 };

/* Layer B's camera (layer_b_state, layer_b_substate). */
enum : uint8_t { LAYER_B_SETUP = 0, LAYER_B_RUN = 2 };
enum : uint8_t { SETUP_CLEAR = 0, SETUP_REFRESH = 2, SETUP_WAIT = 4, SETUP_NEXT = 6 };

/* How layer B's x follows (layer_b_x_dispatch) and how its y does (layer_b_y_dispatch). */
enum : uint8_t { X_FROM_MAIN = 0, X_NONE = 2 };
enum : uint8_t
{
	Y_NONE = 0, Y_WHOLE = 2, Y_THREE_QUARTERS = 4, Y_HALF = 6, Y_SEVEN_EIGHTHS = 8, Y_FIVE_FOURTHS = 10,
	Y_SNAP = 12, Y_QUARTER = 14
};

/* The middle of the camera's travel on the stage pack's stage (its bounds, 0x100 to 0x280): where its rows' depth
   factors leave them all at the plane's own scroll. */
constexpr uint16_t STAGE_PACK_MIDDLE_X = 0x1C0u;

/* The row scroll layer (row_scroll_state). */
enum : uint8_t { ROWS_START = 0, ROWS_RUN = 2 };

/* The camera's y step this frame as 16.16 fixed point. */
uint32_t y_step_fixed(void)
{
	const uint32_t step = screen_y_step;

	return (step << 16) | (step >> 16);
}

/* Adds seven eighths of the y step to a camera's y (16.16); hands back the eighth. */
uint32_t add_seven_eighths_of_y_step(uint32_t &camera_y)
{
	const uint32_t step = y_step_fixed();
	const uint32_t eighth = (int32_t)step >> 3;

	camera_y += step - eighth;
	cycles(82);
	return eighth;
}

/* Adds a quarter of the y step to a camera's y (16.16). */
void add_quarter_of_y_step(uint32_t &camera_y)
{
	camera_y += (int32_t)y_step_fixed() >> 2;
	cycles(68);
}

/* Copies count+1 tile entries (long words) from source to dest, adding tile_offset to each one's tile code:
   50 cycles an entry, 54 the last. */
void copy_tile_entries(uint32_t &dest, uint32_t source, uint16_t count, uint16_t tile_offset)
{
	if (stage_pack_windows_held())
		return;    /* the packed stage's windows are written whole at its load */
	do
	{
		io_write32(dest, mem_read32(source));
		io_write16(dest, io_read16(dest) + tile_offset);
		dest += 4u;
		source += 4u;
		cycles((count != 0u) ? 50 : 54);
	} while (count-- != 0u);
}

/* Copies count+1 tile entries of a column into a plane (tile_offset 0x2000 for scroll 2, 0x5600 for scroll 3);
   hands back where it stopped. The original has it twice, the same but for the offset: 0x0CD77C for scroll 2
   (copy_lwords_add_2000) and 0x0CD816 for scroll 3 (tile_column_c_copy). */
uint32_t copy_tile_column(uint16_t count, uint32_t dest, uint32_t source, uint16_t tile_offset)
{
	copy_tile_entries(dest, source, count, tile_offset);
	cycles(16);
	return dest;
}

/* Copies count+1 tile entries of a row into a plane, stride apart (0x40 and 0x2000 for scroll 2, 0x20 and 0x5600
   for scroll 3); hands back where it stopped. The original has it twice, the same but for the stride and the
   offset: 0x0CD99A (tile_columns_copy_2000) and 0x0CDA44 (layer_b_row_copy). */
uint32_t copy_tile_row(uint16_t count, uint32_t dest, uint32_t source, uint32_t stride, uint16_t tile_offset)
{
	if (stage_pack_windows_held())
		return dest;    /* the packed stage's windows are written whole */
	do
	{
		io_write32(dest, mem_read32(source));
		io_write16(dest, io_read16(dest) + tile_offset);
		dest += stride;
		source += stride;
		cycles((count != 0u) ? 62 : 66);
	} while (count-- != 0u);
	cycles(16);
	return dest;
}

/* A scroll 2 (16x16 tiles) plane's entry for the column x and the inverted row y, in the plane at base: 0x904000
   for the main layer, 0x918000 for the scene's copy (the original has it twice, 0x0CD4BC and 0x0CD506). */
uint32_t scroll2_entry_address(uint32_t base, uint16_t x, uint16_t y)
{
	const uint32_t address = base + (int16_t)((((uint32_t)x << 2) & 0xFC0u) + ((((uint8_t)y & 0xF0u) >> 2) + ((y & 0x300u) << 4)));

	cycles(114);
	return address;
}

/* A scroll 3 (32x32 tiles) plane's entry for the column x and the inverted row y, in the plane at base: 0x908000
   for layer B, 0x91C000 for the scene's copy (the original has it twice, 0x0CD4E2 and 0x0CD52C). */
uint32_t scroll3_entry_address(uint32_t base, uint16_t x, uint16_t y)
{
	const uint32_t address = base + (int16_t)(((y & 0x700u) << 3) + (((uint8_t)y & 0xE0u) >> 3) + (x & 0x7E0u));

	cycles(104);
	return address;
}

/* A row scroll value's whole part, what a row holds. */
uint16_t row_value(uint32_t value)
{
	return (uint16_t)(value >> 16);
}

/* Flips the row scroll's double buffer (the CPS-A's other base by 0x10, the table by 0x1000, each within four),
   hands the camera's y to the row scroll and hands back the address of the buffer's last screen x (0x0CDC22 on,
   by row_scroll_buffer). */
uint32_t row_scroll_flip(void)
{
	cps_other_base = (cps_other_base & 0xFF00u) | (((uint8_t)cps_other_base + 0x10u) & 0xFFu);
	cps_other_base &= 0xFF30u;
	set_low_word(row_scroll_ptr, (uint16_t)row_scroll_ptr + 0x1000u);
	row_scroll_ptr &= 0xFFFF3000u;
	const uint32_t last_x_address = PROGRAM32(scene_rows_step_data_ADDRESS + (int16_t)row_scroll_buffer);
	row_scroll_buffer += 4u;
	row_scroll_buffer &= 0xCu;
	AT16(row_scroll_camera_y_accum, 2) = screen_y;
	rowscroll_cam_y = (uint16_t)(row_scroll_camera_y_accum >> 16u);
	return last_x_address;
}

/* The rows' slope this frame: row_scroll_slope times the screen x's distance from the pivot (the multiply's
   cycles charged before it). */
uint32_t row_scroll_slope_now(uint32_t last_x_address)
{
	const uint16_t distance = (uint16_t)(row_scroll_pivot_x - mem_read16(last_x_address));
	const uint32_t slope = row_scroll_slope;

	cycles(muls_cycles(distance));
	return (uint32_t)(int16_t)slope * (int16_t)distance;
}

/* Writes count+1 rows on from row, each value's whole part, then value less slope: 34 cycles a row, 38 the
   last. */
void rows_slope_on(uint32_t &row, uint32_t &value, uint32_t slope, uint16_t count)
{
	do
	{
		mem_write16(row, row_value(value));
		value -= slope;
		row += 2u;
		cycles((count != 0u) ? 34 : 38);
	} while (count-- != 0u);
}

/* Writes count+1 rows back from row: value plus slope, then the row before its whole part: 34 cycles a row, 38
   the last (a slope of 0 - s goes down by s). */
void rows_slope_back(uint32_t &row, uint32_t &value, uint32_t slope, uint16_t count)
{
	do
	{
		value += slope;
		row -= 2u;
		mem_write16(row, row_value(value));
		cycles((count != 0u) ? 34 : 38);
	} while (count-- != 0u);
}

/* Writes count+1 rows on from row, each word: row_cycles a row, 4 more the last. */
void rows_fill_on(uint32_t &row, uint16_t word, uint16_t count, uint32_t row_cycles)
{
	do
	{
		mem_write16(row, word);
		row += 2u;
		cycles((count != 0u) ? row_cycles : row_cycles + 4u);
	} while (count-- != 0u);
}

/* Writes count+1 rows back from row, each word: 18 cycles a row, 22 the last. */
void rows_fill_back(uint32_t &row, uint16_t word, uint16_t count)
{
	do
	{
		row -= 2u;
		mem_write16(row, word);
		cycles((count != 0u) ? 18 : 22);
	} while (count-- != 0u);
}

/* Adds slope to value count+1 times, writing nothing (rows a layer's own scroll stands for): 18 cycles each, 22
   the last. */
void slope_skip(uint32_t &value, uint32_t slope, uint16_t count)
{
	do
	{
		value += slope;
		cycles((count != 0u) ? 18 : 22);
	} while (count-- != 0u);
}

} // namespace

/* Layer A's y follows seven eighths of the camera's y step; hands back the eighth. */
uint32_t camera_layer_a_accumulate_seven_eighths(void)
{
	return add_seven_eighths_of_y_step(AT32(stage_cam_y0, -2));
}

/* Layer A's y follows five eighths of the camera's y step; hands back the eighth. */
uint32_t camera_layer_a_accumulate_five_eighths(void)
{
	const uint32_t half = (int32_t)y_step_fixed() >> 1;
	const uint32_t eighth = (int32_t)half >> 2;

	AT32(stage_cam_y0, -2) += half + eighth;
	cycles(90);
	return eighth;
}

/* Layer A's y follows the camera's y step whole (its word only). */
void camera_layer_a_accumulate_word(void)
{
	stage_cam_y0 += screen_y_step;
	cycles(44);
}

/* Layer A's y follows a quarter of the camera's y step. */
void camera_layer_a_accumulate_quarter(void)
{
	add_quarter_of_y_step(AT32(stage_cam_y0, -2));
}

/* Layer A's opening pan, by its state (0x0CC900): arm it, wait, pan up until it lands. 'sound_id' jump-table word,
   saved across the pan's sound request (the original's D1). 'third' third sound register, saved across the pan's
   sound request (the original's D3). 'kept_pointer' pointer kept across the sound request, left with the shake
   object (the original's A4). */
void camera_pan_dispatch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t state = layer_a_pan_dispatch;

	set_low_word(sound_id, camera_pan_dispatch_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case PAN_ARM:
		camera_pan_arm();
		return;
	case PAN_DELAY:
		camera_pan_delay();
		return;
	case PAN_STEP:
		camera_pan_step(sound_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(camera_pan_dispatch_table_ADDRESS + (int16_t)sound_id);
	}
}

/* In the first round, unless the pan was done already, arms it to wait 0x1E frames; otherwise ends it: layer A's
   y follows the camera (dispatch 2) from the camera's y. */
void camera_pan_arm(void)
{
	const uint16_t round = match_round;
	cycles((round != 0u) ? 22 : 24);
	if (round == 0u)
	{
		const uint8_t done = camera_pan_done;
		cycles((done != 0u) ? 22 : 24);
		if (done == 0u)
		{
			layer_a_pan_dispatch += 2u;
			camera_pan_delay_frames = 0x1Eu;
			cycles(48);
			return;
		}
	}
	layer_a_pan_dispatch = 0u;
	layer_a_y_dispatch = 2u;
	cycles(42);
	camera_snap_y();
}

/* Counts the pan's delay down; at its end starts the pan at speed 0, accelerating by 0x30. */
void camera_pan_delay(void)
{
	const uint8_t frames = camera_pan_delay_frames;
	camera_pan_delay_frames = frames - 1u;
	cycles((frames != 1u) ? 26 : 24);
	if (frames == 1u)
	{
		layer_a_pan_dispatch += 2u;
		camera_pan_speed = 0u;
		camera_pan_accel = 0x30u;
		cycles(48);
	}
	cycles(16);
}

/* Pans layer A up, faster each frame (marking it done past 0x180); at 0x200 it lands: sound 0x196, a camera
   shake, and layer A's y follows the camera (dispatch 2) from the camera's y. 'third' third sound register, saved
   across the sound request (the original's D3). 'shake_object' pointer kept across the sound request, left with the
   camera shake object (the original's A4). */
void camera_pan_step(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &shake_object)
{
	camera_pan_speed += camera_pan_accel;
	AT32(stage_cam_y0, -2) += (uint32_t)(int16_t)camera_pan_speed << 8;
	const uint8_t done = camera_pan_done;
	cycles((done != 0u) ? 122 : 120);
	if (done == 0u)
	{
		const uint16_t y = stage_cam_y0;
		cycles((y < 0x180u) ? 26 : 24);
		if (y >= 0x180u)
		{
			camera_pan_done = 1u;
			cycles(16);
		}
	}
	const uint16_t landing_y = stage_cam_y0;
	cycles((landing_y < 0x200u) ? 26 : 24);
	if (landing_y < 0x200u)
	{
		cycles(16);
		return;
	}
	cycles(18);
	sound_req_save(sound_id, sound_pan, third, 0u, shake_object);
	cycles(46);
	sound_req_post(0x196u, 0x71010u, (third & ~0xFFFFu) | 0x78u, shake_object);
	cycles(18);
	third = 0; uint32_t kept_word = 0; shake_object = 0;
	sound_request_restore(sound_id, sound_pan, third, kept_word, shake_object);
	cycles(20);
	shake_object = address_of(object_methods(pointer_to(shake_object)).camera_shake_object_spawn());
	layer_a_pan_dispatch = 0u;
	layer_a_y_dispatch = 2u;
	cycles(42);
	camera_snap_y();
}

/* Layer B's camera, by its state (0x0CC9AC): its setup, then a frame's step. 'dispatch_word' word the state leaves
   (the original's D1). 'copy_count' low word left with the refresh's copy count (the original's D2). */
void camera_state_layer_b(uint32_t &dispatch_word, uint32_t &copy_count, uint32_t &column_offset)
{
	uint32_t jump_word = dispatch_word;
	const uint16_t state = layer_b_state;

	set_low_word(jump_word, camera_state_layer_b_table[state / 2u]);
	cycles(44);
	switch (state)
	{
	case LAYER_B_SETUP:
		camera_substate_layer_b(jump_word, copy_count, column_offset);
		break;
	case LAYER_B_RUN:
		jump_word = camera_step_frame_layer_b(jump_word);
		break;
	default:
		invalid_jump(camera_state_layer_b_table_ADDRESS + (int16_t)jump_word);
	}
	dispatch_word = jump_word;
}

/* Layer B's setup, by its substate (0x0CC9BC): clear, draw the plane, wait a frame, run. 'dispatch_word' low word
   left with the substate's jump word or the refresh's column count (the original's D1). 'copy_count' low word left
   with the refresh's copy count (the original's D2). */
void camera_substate_layer_b(uint32_t &dispatch_word, uint32_t &copy_count, uint32_t &column_offset)
{
	const uint8_t substate = layer_b_substate;
	uint32_t jump_word = camera_substate_layer_b_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case SETUP_CLEAR:
		camera_setup_layer_b_clear();
		break;
	case SETUP_REFRESH:
		column_offset = camera_setup_refresh_layer_b(jump_word, copy_count);
		break;
	case SETUP_WAIT:
		camera_setup_wait_layer_b();
		break;
	case SETUP_NEXT:
		camera_setup_next_state_layer_b();
		break;
	default:
		invalid_jump(camera_substate_layer_b_table_ADDRESS + (int16_t)jump_word);
	}
	set_low_word(dispatch_word, jump_word);
}

/* Clears layer B's column and row phases, its follow modes and the takeover's camera hold. */
void camera_setup_layer_b_clear(void)
{
	layer_b_substate += 2u;
	layer_b_column_phase = 0u;
	layer_b_row_phase = 0u;
	layer_b_follow_mode = 0u;
	layer_b_follow_mode_y = 0u;
	takeover_camera_hold = 0u;
	cycles(96);
}

/* Publishes layer B's camera and draws its plane: four columns at 0x909800 and four at 0x90B800 from its map,
   0x80 entries at 0x908800 from 0x319600, and 0x120 blank entries at 0x909000. 'columns_left' low word left with the
   second column refresh's count (the original's D1). 'copy_count' low word left with the copy loop's count (the
   original's D2). */
uint32_t camera_setup_refresh_layer_b(uint32_t &columns_left, uint32_t &copy_count)
{
	layer_b_substate += 2u;
	cycles(26);
	layer3_cam_x = stage_cam_x1;
	layer3_cam_y = stage_cam_y1;
	if (stage_pack_windows_held())
		return 0u;    /* the packed stage's windows are written whole */
	uint32_t map_offset = 0u;
	uint32_t columns = 3u;
	cycles(82);
	plane_refresh_layer_b_column(0x909800u, map_offset, columns);
	uint32_t columns_2 = 3u;
	cycles(38);
	const uint32_t column_offset = plane_refresh_layer_b_column(0x90B800u, map_offset, columns_2);
	uint32_t source = 0x319600u;
	uint32_t dest = 0x908800u;
	uint16_t count = 0x7Fu;
	cycles(36);
	do
	{
		io_write32(dest, DATA32(source));
		io_write16(dest, io_read16(dest) + 0x5600u);
		dest += 4u;
		source += 4u;
		cycles((count != 0u) ? 50 : 54);
	} while (count-- != 0u);
	dest = 0x909000u;
	uint16_t blanks = 0x11Fu;
	cycles(20);
	do
	{
		io_write32(dest, 0x56010000u);
		dest += 4u;
		cycles((blanks != 0u) ? 30 : 34);
	} while (blanks-- != 0u);
	cycles(16);
	set_low_word(columns_left, columns_2);
	set_low_word(copy_count, count);
	return column_offset;
}

/* Waits the setup a frame. */
void camera_setup_wait_layer_b(void)
{
	layer_b_substate += 2u;
	cycles(32);
}

/* Ends the setup: layer B runs. */
void camera_setup_next_state_layer_b(void)
{
	layer_b_state += 2u;
	layer_b_substate = 0u;
	cycles(48);
}

/* A frame of layer B's camera: its x, its y, and (unless a takeover holds it) publishes it. 'dispatch_word'
   jump-table word, returned as the x and y dispatches leave it (the original's D1). */
uint32_t camera_step_frame_layer_b(uint32_t dispatch_word)
{
	cycles(18);
	dispatch_word = camera_layer_b_dispatch_x(dispatch_word);
	cycles(18);
	dispatch_word = camera_layer_b_gate_y(dispatch_word);
	const uint8_t hold = takeover_camera_hold;
	cycles((hold != 0u) ? 22 : 20);
	if (hold == 0u)
	{
		layer3_cam_x = stage_cam_x1;
		layer3_cam_y = stage_cam_y1;
		cycles(40);
	}
	cycles(16);
	return dispatch_word;
}

/* Layer B's x, by its x dispatch (0x0CCA28): from the main camera's, or left. 'dispatch_word' jump-table word,
   returned (the original's D1). */
uint32_t camera_layer_b_dispatch_x(uint32_t dispatch_word)
{
	layer_b_follow_mode = camera_follow_mode;
	const uint8_t dispatch = layer_b_x_dispatch;
	set_low_word(dispatch_word, camera_layer_b_dispatch_x_table[dispatch / 2u]);
	cycles(64);
	switch (dispatch)
	{
	case X_FROM_MAIN:
		camera_layer_b_from_main();
		return dispatch_word;
	case X_NONE:
		camera_layer_b_x_nop();
		return dispatch_word;
	default:
		invalid_jump(camera_layer_b_dispatch_x_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Layer B's x is the screen's x less 0xC0 plus the whole part of its row scroll value. Its follow mode is set
   again here (the caller set it already). */
void camera_layer_b_from_main(void)
{
	layer_b_follow_mode = camera_follow_mode;
	stage_cam_x1 = screen_x;
	stage_cam_x1 += (uint16_t)(layer_b_scroll_accum >> 16u) - 0xC0u;
	cycles(92);
}

/* Does nothing (an empty entry of camera_layer_b_dispatch_x). */
void camera_layer_b_x_nop(void)
{
	cycles(16);
}

/* Layer B's y, by its y dispatch (0x0CCA62), unless the camera shakes in y: a share of the camera's y step, or the
   screen's y less its shake. 'dispatch_word' returned unchanged, or the accumulate's result (the original's D1). */
uint32_t camera_layer_b_gate_y(uint32_t dispatch_word)
{
	const uint16_t shake = camera_shake_y;
	cycles((shake != 0u) ? 22 : 20);
	if (shake != 0u)
	{
		camera_layer_b_y_nop();
		return dispatch_word;
	}
	layer_b_follow_mode_y = camera_follow_mode_y;
	const uint8_t dispatch = layer_b_y_dispatch;
	const uint32_t offset = camera_layer_b_gate_y_table[dispatch / 2u];
	cycles(64);
	switch (dispatch)
	{
	case Y_NONE:
		camera_layer_b_y_nop();
		return dispatch_word;
	case Y_WHOLE:
		camera_layer_b_accumulate_whole();
		return dispatch_word;
	case Y_THREE_QUARTERS:
		return camera_layer_b_accumulate_three_quarters();
	case Y_HALF:
		camera_layer_b_accumulate_half();
		return dispatch_word;
	case Y_SEVEN_EIGHTHS:
		return camera_layer_b_accumulate_seven_eighths();
	case Y_FIVE_FOURTHS:
		return camera_layer_b_accumulate_five_fourths();
	case Y_SNAP:
		camera_layer_b_snap_y_less_shake();
		return dispatch_word;
	case Y_QUARTER:
		camera_layer_b_accumulate_quarter();
		return dispatch_word;
	default:
		invalid_jump(camera_layer_b_gate_y_table_ADDRESS + (int16_t)offset);
	}
}

/* Layer B's y follows the camera's y step whole (it runs on into camera_layer_b_y_nop). */
void camera_layer_b_accumulate_whole(void)
{
	AT32(stage_cam_y1, -2) += y_step_fixed();
	cycles(40);
	camera_layer_b_y_nop();
}

/* Does nothing (an empty entry of camera_layer_b_gate_y). */
void camera_layer_b_y_nop(void)
{
	cycles(16);
}

/* Layer B's y follows three quarters of the camera's y step; hands back the half. */
uint32_t camera_layer_b_accumulate_three_quarters(void)
{
	const uint32_t half = (int32_t)y_step_fixed() >> 1;

	AT32(stage_cam_y1, -2) += ((int32_t)half >> 1) + half;
	cycles(88);
	return half;
}

/* Layer B's y follows half the camera's y step. */
void camera_layer_b_accumulate_half(void)
{
	AT32(stage_cam_y1, -2) += (int32_t)y_step_fixed() >> 1;
	cycles(66);
}

/* Layer B's y follows seven eighths of the camera's y step; hands back the eighth. */
uint32_t camera_layer_b_accumulate_seven_eighths(void)
{
	return add_seven_eighths_of_y_step(AT32(stage_cam_y1, -2));
}

/* Layer B's y follows five fourths of the camera's y step; hands back the step. */
uint32_t camera_layer_b_accumulate_five_fourths(void)
{
	const uint32_t step = y_step_fixed();

	AT32(stage_cam_y1, -2) += ((int32_t)step >> 2) + step;
	cycles(80);
	return step;
}

/* Layer B's y is the screen's y less its shake, which it clears. */
void camera_layer_b_snap_y_less_shake(void)
{
	stage_cam_y1 = screen_y;
	stage_cam_y1 -= layer_b_shake;
	layer_b_shake = 0u;
	cycles(80);
}

/* Layer B's y follows a quarter of the camera's y step. */
void camera_layer_b_accumulate_quarter(void)
{
	add_quarter_of_y_step(AT32(stage_cam_y1, -2));
}

/* Loads the scene's tile sets (scroll_tiles_scene) for layer A, the main layer and layer B; hands back
   'dispatch_word' with the low word layer B's tile set times four. */
uint32_t scroll_tiles_scene_layer_a(uint32_t dispatch_word)
{
	const uint16_t scene = scroll_tiles_scene;
	cycles(30);
	scroll_tiles_load_layer_a(scene);
	return scroll_tiles_scene_main(dispatch_word);
}

/* Loads the scene's tile sets (scroll_tiles_scene) for the main layer and layer B; hands back 'dispatch_word'
   with the low word layer B's tile set times four. */
uint32_t scroll_tiles_scene_main(uint32_t dispatch_word)
{
	const uint16_t scene = scroll_tiles_scene;
	cycles(30);
	scroll_tiles_load_main(scene);
	const uint16_t scene_again = scroll_tiles_scene;
	cycles(22);
	return scroll_tiles_load_layer_b(scene_again, dispatch_word);
}

/* Loads the stage's tile set for layer A. */
void scroll_tiles_stage_layer_a(void)
{
	/* (the packed stage: its reference stage's tile sets, whose uploads are gated off) */
	const uint16_t stage = stage_pack_row(stage_number);
	cycles(12);
	scroll_tiles_load_layer_a(stage);
}

/* Loads layer A's tile set for a stage or scene: its map, its parameters and their wrap. */
void scroll_tiles_load_layer_a(uint16_t scene)
{
	const uint16_t scene_x2 = (uint16_t)(scene * 2u);
	const uint16_t tile_set = scroll_tiles_load_layer_a_data_2[(int16_t)scene_x2 / 2];
	layer_a_tile_set = tile_set;
	const uint16_t tile_set_x4 = (uint16_t)((uint32_t)tile_set << 2);
	layer_a_map_params = TABLE32(scroll_tiles_load_data, (uint32_t)(int16_t)tile_set_x4);
	layer_a_map_wrap_params = TABLE32(scroll_tiles_load_layer_a_map_wrap_params, (uint32_t)(int16_t)tile_set_x4);
	layer_a_map = TABLE32(scroll_tiles_load_layer_a_data, (uint32_t)(int16_t)(scene_x2 * 2u));
	cycles(170);
}

/* Loads the stage's tile set for the main layer. */
void scroll_tiles_stage_main(void)
{
	/* (the packed stage: its reference stage's tile sets, whose uploads are gated off) */
	const uint16_t stage = stage_pack_row(stage_number);
	cycles(12);
	scroll_tiles_load_main(stage);
}

/* Loads the main layer's tile set for a stage or scene: its map, its parameters and their wrap. */
void scroll_tiles_load_main(uint16_t scene)
{
	const uint16_t scene_x2 = (uint16_t)(scene * 2u);
	const uint16_t tile_set = scroll_tiles_load_main_data_2[(int16_t)scene_x2 / 2];
	camera_tile_set = tile_set;
	const uint16_t tile_set_x4 = (uint16_t)((uint32_t)tile_set << 2);
	camera_map_params = TABLE32(scroll_tiles_load_data, (uint32_t)(int16_t)tile_set_x4);
	const uint32_t wrap = TABLE32(scroll_tiles_load_layer_a_map_wrap_params, (uint32_t)(int16_t)tile_set_x4);
	camera_map_wrap = (uint16_t)(wrap >> 16u);
	camera_map_keep = (uint16_t)wrap;
	camera_map = TABLE32(scroll_tiles_load_main_data, (uint32_t)(int16_t)(scene_x2 * 2u));
	cycles(170);
}

/* Loads the stage's tile set for layer B. */
void scroll_tiles_stage_layer_b(void)
{
	/* (the packed stage: its reference stage's tile sets, whose uploads are gated off) */
	const uint16_t stage = stage_pack_row(stage_number);
	cycles(12);
	scroll_tiles_load_layer_b(stage, 0u);
}

/* Loads layer B's tile set for a stage or scene: its map, its parameters and their wrap; hands back
   'dispatch_word' with the low word the tile set times four. */
uint32_t scroll_tiles_load_layer_b(uint16_t scene, uint32_t dispatch_word)
{
	const uint16_t scene_x2 = (uint16_t)(scene * 2u);
	uint32_t tile_set = (dispatch_word & ~0xFFFFu) | scroll_tiles_load_layer_b_data_2[(int16_t)scene_x2 / 2];
	layer_b_tile_set = tile_set;
	set_low_word(tile_set, tile_set << 2);
	layer_b_map_params = TABLE32(scroll_tiles_load_data, (uint32_t)(int16_t)tile_set);
	const uint32_t wrap = TABLE32(scroll_tiles_load_layer_a_map_wrap_params, (uint32_t)(int16_t)tile_set);
	layer_b_map_wrap = (uint16_t)(wrap >> 16u);
	layer_b_map_keep = (uint16_t)wrap;
	layer_b_map = TABLE32(scroll_tiles_load_layer_b_data, (uint32_t)(int16_t)(scene_x2 * 2u));
	cycles(170);
	return tile_set;
}

/* Sets the stage's layer control, object priority and put bank from its entry (0x0CCF58), and the stage shown. */
void stage_layer_control_set(void)
{
	const uint16_t stage = stage_number;
	stage_number_shown = stage;
	if (stage_pack_is(stage))
	{
		/* the stage made outside the ROM: its layer control, object priority and put bank */
		cps_layer_ctrl = (cps_layer_ctrl & 0xFu) | stage_pack_layer_ctrl();
		obj_pri = stage_pack_obj_pri();
		put_bank = stage_pack_put_bank();
		cycles(150);
		return;
	}
	const uint16_t offset = (uint16_t)((uint32_t)stage << 3);
	cps_layer_ctrl = (cps_layer_ctrl & 0xFu) | TABLE16(stage_layer_control_set_data, (uint32_t)(int16_t)offset);
	obj_pri = TABLE16(stage_layer_control_set_obj_pri, (uint32_t)(int16_t)offset);
	put_bank = TABLE16(stage_layer_control_set_put_bank, (uint32_t)(int16_t)offset);
	cycles(150);
}

/* Loads the stage's 12-byte camera record: the cameras' and the screen's starting x and y. Hands back 'stage_x4' with
   the low word the stage times four. 'stage_x4' low word left with the stage number times 4 (the original's D1). */
uint32_t stage_camera_load(uint32_t stage_x4)
{
	const uint16_t stage = stage_number;
	set_low_word(stage_x4, stage);
	set_low_word(stage_x4, stage_x4 << 2);
	stage_pack_stage_changed(stage);
	if (stage_pack_is(stage))
	{
		/* the stage made outside the ROM: its record (its tiles and windows put in place above) */
		const uint16_t *record = stage_pack_camera();

		stage_cam_x0 = record[0];
		stage_cam_y0 = record[1];
		screen_x = record[2];
		screen_y = record[3];
		stage_cam_x1 = record[4];
		stage_cam_y1 = record[5];
		cycles(198);
		return stage_x4;
	}
	const uint16_t offset = (uint16_t)(((uint32_t)stage << 3) + stage_x4);
	stage_cam_x0 = TABLE16(stage_camera_load_data, (uint32_t)(int16_t)offset);
	stage_cam_y0 = TABLE16(stage_camera_load_stage_cam_y0, (uint32_t)(int16_t)offset);
	screen_x = TABLE16(stage_camera_load_screen_x, (uint32_t)(int16_t)offset);
	screen_y = TABLE16(stage_camera_load_screen_y, (uint32_t)(int16_t)offset);
	stage_cam_x1 = TABLE16(stage_camera_load_stage_cam_x1, (uint32_t)(int16_t)offset);
	stage_cam_y1 = TABLE16(stage_camera_load_stage_cam_y1, (uint32_t)(int16_t)offset);
	cycles(198);
	return stage_x4;
}

/* Loads the stage's bounds and its ground's y. */
void stage_bounds_load(void)
{
	if (stage_pack_is(stage_number))
	{
		/* the stage made outside the ROM: its bounds and its ground's y */
		const uint16_t *bounds = stage_pack_bounds();

		stage_bound_x_min = bounds[0];
		stage_bound_x_max = bounds[1];
		stage_bound_y_min = bounds[2];
		stage_bound_y_max = bounds[3];
		stage_ground_y = bounds[4];
		cycles(182);
		return;
	}
	const uint16_t offset = (uint16_t)((uint32_t)stage_number << 3);
	stage_bound_x_min = TABLE16(stage_bounds_load_data, (uint32_t)(int16_t)offset);
	stage_bound_x_max = TABLE16(stage_bounds_load_stage_bound_x_max, (uint32_t)(int16_t)offset);
	stage_bound_y_min = TABLE16(stage_bounds_load_stage_bound_y_min, (uint32_t)(int16_t)offset);
	stage_bound_y_max = TABLE16(stage_bounds_load_stage_bound_y_max, (uint32_t)(int16_t)offset);
	stage_ground_y = TABLE16(stage_bounds_load_stage_ground_y, (uint32_t)(int16_t)(stage_number * 2u));
	cycles(182);
}

/* Sets how the stage's layers follow the camera (0xFF8E78 on) from its 6-byte entry (0x0CCD28). */
void stage_plane_params_set(void)
{
	const uint16_t stage = stage_number;
	if (stage_pack_is(stage))
	{
		/* the stage made outside the ROM: its follow dispatch ids */
		const uint8_t *params = stage_pack_plane();

		layer_a_x_dispatch = params[0];
		layer_a_y_dispatch = params[1];
		camera_x_dispatch = params[2];
		camera_y_dispatch = params[3];
		layer_b_x_dispatch = params[4];
		layer_b_y_dispatch = params[5];
		cycles(190);
		return;
	}
	const uint16_t offset = (uint16_t)(stage * 2u + ((uint32_t)stage << 2));
	layer_a_x_dispatch = TABLE8(stage_plane_params_set_data, (uint32_t)(int16_t)offset);
	layer_a_y_dispatch = TABLE8(stage_plane_params_set_layer_a_y_dispatch, (uint32_t)(int16_t)offset);
	camera_x_dispatch = TABLE8(stage_plane_params_set_camera_x_dispatch, (uint32_t)(int16_t)offset);
	camera_y_dispatch = TABLE8(stage_plane_params_set_camera_y_dispatch, (uint32_t)(int16_t)offset);
	layer_b_x_dispatch = TABLE8(stage_plane_params_set_layer_b_x_dispatch, (uint32_t)(int16_t)offset);
	layer_b_y_dispatch = TABLE8(stage_plane_params_set_layer_b_y_dispatch, (uint32_t)(int16_t)offset);
	cycles(190);
}

/* Writes the stage's row scroll offset (0x0CD024) to the CPS-B, mirrored about 0x80 on a flipped screen (but
   0x106, which stays). */
void stage_row_scroll_offset_set(void)
{
	if (stage_pack_is(stage_number_shown))
	{
		/* the stage made outside the ROM: the neutral row scroll offset */
		const uint16_t offset = stage_pack_rowscroll();

		cycles(54);
		io_write16(IO_804152, offset);
		cycles(32);
		return;
	}
	uint16_t offset = TABLE16(stage_row_scroll_offset_set_data, (uint32_t)(int16_t)(stage_number_shown * 2u));
	cycles((offset == 0x106u) ? 56 : 54);
	if (offset != 0x106u)
	{
		const uint8_t flipped = cfg_flip_screen;
		cycles((flipped == 0u) ? 22 : 20);
		if (flipped != 0u)
		{
			offset = (uint16_t)(0u - (offset - 0x80u) + 0x80u);
			cycles(20);
		}
	}
	io_write16(IO_804152, offset);
	cycles(32);
}

/* Sets the main layer's camera to the screen's x less 0xC0 and puts four 0x100-entry columns of its map (by the
   screen's y, 0x0CD0F0) at 0x907000; returns the last column's tile offset (the original's D3). 'spent_count' 0xFFFF
   in its low word (the original's D2). */
uint32_t scene_layer_columns_put(uint32_t &spent_count)
{
	uint32_t column_offset = 0;
	layer2_cam_x = screen_x - 0xC0u;
	layer2_cam_y = 0u;
	uint32_t dest = 0x907000u;
	uint16_t map_offset = scene_layer_columns_put_data[(int16_t)screen_y / 2];
	uint16_t columns = 3u;
	cycles(94);
	do
	{
		column_offset = ((uint32_t)mem_read16(camera_map + (int16_t)map_offset) << 8) << 2;
		uint32_t source = 0x320000u + column_offset;
		cycles(110);
		copy_tile_entries(dest, source, 0xFFu, 0x2000u);
		map_offset += 2u;
		cycles((columns != 0u) ? 14 : 18);
	} while (columns-- != 0u);
	cycles(16);
	set_low_word(spent_count, 0xFFFFu);
	return column_offset;
}

/* Puts p_count+1 columns of 0x40 entries of layer B's map, from 'map_cursor' on, at 'dest' (scroll 3's tiles,
   0x310000); returns the last column's tile offset (the original's D3). 'dest' the plane's address the columns go
   to (the original's A0). 'map_cursor' the map offset of the first column, past the last on return (the original's
   D0). 'p_count' the columns less one, 0xFFFF in its low word on return. */
uint32_t plane_refresh_layer_b_column(uint32_t dest, uint32_t &map_cursor, uint32_t &p_count)
{
	uint32_t column_offset = 0;
	uint16_t map_offset = (uint16_t)map_cursor;
	uint16_t columns = (uint16_t)p_count;

	do
	{
		column_offset = (uint32_t)mem_read16(layer_b_map + (int16_t)map_offset) << 8;
		uint32_t source = 0x310000u + column_offset;
		cycles(98);
		copy_tile_entries(dest, source, 0x3Fu, 0x5600u);
		map_offset += 2u;
		cycles((columns != 0u) ? 14 : 18);
	} while (columns-- != 0u);
	cycles(16);
	set_low_word(map_cursor, map_offset);
	set_low_word(p_count, columns);
	return column_offset;
}

/* Redraws the A scroll plane's 16 columns from the stage camera (published to the screen's x and y),
   starting 0x40 left of it. 'layer_camera' camera whose map is redrawn (the original's A6). 'last_run' left with the
   last column's final run (the original's D0). 'rows_put' low word left with the last column's rows done (the
   original's D3). */
void scroll_a_redraw(ram_ptr<struct camera> layer_camera, uint32_t &last_run, uint32_t &block_offset, uint32_t &rows_put, uint32_t &p_count)
{
	uint16_t x = stage_cam_x0;
	layer1_cam_x = x;
	x -= 0x40u;
	uint16_t y = stage_cam_y0;
	layer1_cam_y = y;
	y = (uint16_t)~(y + 0x160u);
	uint16_t columns = 0xFu;
	rows_put = 0;
	cycles(76);
	do
	{
		cycles(18);
		const uint32_t dest = tile_column_address90_c(x, y);
		cycles(18);
		const uint32_t source = tile_column_rows30_e(x, y, layer_camera);
		cycles(18);
		tile_column_last((uint8_t)y, dest, source, layer_camera, last_run, block_offset, rows_put);
		x += 0x20u;
		cycles((columns != 0u) ? 18 : 22);
	} while (columns-- != 0u);
	cycles(16);
	set_low_word(p_count, columns);
}

/* Redraws the whole main scroll plane: 0x2A columns from the camera's x and y (published to 0xFF8036/0xFF8038),
   starting 0x90 left of it. 'rows_put' low word left with the last column's rows done (the original's D3). */
void plane_main_redraw(ram_ptr<struct camera> camera, uint32_t &page_bits, uint32_t &rows_put, uint32_t &p_count)
{
	uint16_t columns = 0x29u;
	uint16_t x = camera->x;
	layer2_cam_x = x;
	x -= 0x90u;
	uint16_t y = camera->y;
	layer2_cam_y = y;
	y = (uint16_t)~(y + 0x180u);
	rows_put = 0;
	cycles(76);
	do
	{
		cycles(18);
		const uint32_t dest = scroll2_entry_address(0x904000u, x, y);
		cycles(18);
		const uint32_t source = tile_column_rows320(x, y, camera);
		cycles(18);
		page_bits = tile_column_b((uint8_t)y, dest, source, camera, rows_put);
		x += 0x10u;
		cycles((columns != 0u) ? 18 : 22);
	} while (columns-- != 0u);
	cycles(16);
	set_low_word(p_count, columns);
}

/* Redraws the main plane's edge as the screen moves: a column when the 0x10 bit of the screen's x changes, a row
   (in up to four runs, wrapping in the plane and the map) when that of its y does. 'camera_address' the address of
   the camera whose plane is drawn (the original's A6). 'page_bits' phase byte compares, then the column's page bits
   (the original's D1). 'row_count' low word left with the row copy's rows done (the original's D2). 'rows_put' low
   word left with the column's rows done (the original's D3). */
void plane_main_columns_step(uint32_t camera_address, uint32_t &page_bits, uint32_t &row_count, uint32_t &rows_put)
{
	const ram_ptr<struct camera> camera = pointer_to(camera_address);
	uint16_t rows_done = (uint16_t)row_count;
	uint32_t x = 0, y = 0;

	layer2_cam_x = screen_x;
	layer2_cam_y = screen_y;
	set_low_byte(page_bits, camera_column_phase);
	const uint8_t column_unchanged = ((uint8_t)screen_x & 0x10u) ^ page_bits;
	cycles((column_unchanged != 0u) ? 86 : 84);
	if (column_unchanged == 0u)
	{
		camera_column_phase ^= 0x10u;
		const uint8_t follow_mode = camera_follow_mode;
		cycles(50);
		plane_column_origin(follow_mode, x, y);
		cycles(18);
		const uint32_t dest = scroll2_entry_address(0x904000u, (uint16_t)x, (uint16_t)y);
		cycles(18);
		const uint32_t source = tile_column_rows320((uint16_t)x, (uint16_t)y, camera);
		cycles(18);
		page_bits = tile_column_b((uint8_t)y, dest, source, camera, rows_put);
	}
	set_low_byte(page_bits, camera_row_phase);
	const uint8_t row_unchanged = ((uint8_t)screen_y & 0x10u) ^ page_bits;
	cycles((row_unchanged != 0u) ? 46 : 44);
	if (row_unchanged != 0u)
		cycles(16);
	else
	{
		camera_row_phase ^= 0x10u;
		const uint8_t follow_mode = camera_follow_mode_y;
		cycles(50);
		plane_column_origin(follow_mode, x, y);
		cycles(18);
		uint32_t dest = scroll2_entry_address(0x904000u, (uint16_t)x, (uint16_t)y);
		cycles(18);
		uint32_t source = tile_column_rows320((uint16_t)x, (uint16_t)y, camera);
		cycles(10);
		uint16_t run = (~x & 0xF0u) >> 4;
		rows_done = run;
		cycles(52);
		dest = copy_tile_row(run, dest, source, 0x40u, 0x2000u);
		cycles(18);
		uint32_t ignored = 0;
		plane_column_wrap_copy(ignored, dest, source);
		cycles(26);
		dest = copy_tile_row(0xFu, dest, source, 0x40u, 0x2000u);
		cycles(18);
		plane_column_wrap_copy(page_bits, dest, source);
		rows_done += 0x11u;
		run = (uint16_t)(0x29u - rows_done);
		cycles((run <= 0xFu) ? 38 : 36);
		if (run <= 0xFu)
			copy_tile_row(run, dest, source, 0x40u, 0x2000u);
		else
		{
			rows_done = run;
			cycles(30);
			dest = copy_tile_row(0xFu, dest, source, 0x40u, 0x2000u);
			cycles(18);
			plane_column_wrap_copy(page_bits, dest, source);
			rows_done -= 0x10u;
			cycles(12);
			copy_tile_row(rows_done, dest, source, 0x40u, 0x2000u);
		}
	}
	set_low_word(row_count, rows_done);
}

/* Redraws the whole back scroll plane: 0x16 columns from the camera's x and y (published to 0xFF803A/0xFF803C),
   starting 0xA0 left of it. 'last_run' the length of the column's last run (the original's D0). 'plane_page' the
   plane page bits of the column's last move (the original's D1). 'rows_put' the rows of the column put, in its low
   word (the original's D3). */
uint32_t plane_b_redraw(ram_ptr<struct camera> camera, uint32_t &plane_page, uint32_t &rows_put, uint32_t &p_count)
{
	uint32_t last_run = 0;
	uint16_t columns = 0x15u;
	uint16_t x = camera->x;
	layer3_cam_x = x;
	x -= 0xA0u;
	uint16_t y = camera->y;
	layer3_cam_y = y;
	y = (uint16_t)~(y + 0x180u);
	uint32_t column_rows = 0;
	cycles(76);
	do
	{
		cycles(18);
		const uint32_t dest = scroll3_entry_address(0x908000u, x, y);
		cycles(18);
		const uint32_t source = tile_column_rows310(x, y, camera);
		cycles(18);
		last_run = tile_column_c((uint8_t)y, dest, source, camera, plane_page, column_rows);
		x += 0x20u;
		cycles((columns != 0u) ? 18 : 22);
	} while (columns-- != 0u);
	cycles(16);
	set_low_word(rows_put, column_rows);
	set_low_word(p_count, columns);
	return last_run;
}

/* Publishes layer B's camera and redraws its plane's edge as it moves: a column when the 0x20 bit of its x
   changes, a row (in up to four runs, wrapping in the plane and the map) when that of its y does. 'camera_address'
   the address of layer B's camera (the original's A6). 'plane_page' phase byte compares, then the column's plane
   page (the original's D1). 'row_count' low word left with the row copy's rows done (the original's D2). */
void layer_b_tiles(uint32_t camera_address, uint32_t &plane_page, uint32_t &row_count, uint32_t &rows_put)
{
	const ram_ptr<struct camera> camera = pointer_to(camera_address);
	uint16_t rows_done = (uint16_t)row_count;
	uint32_t x = 0, y = 0;

	layer3_cam_x = stage_cam_x1;
	layer3_cam_y = stage_cam_y1;
	set_low_byte(plane_page, layer_b_column_phase);
	const uint8_t column_unchanged = ((uint8_t)stage_cam_x1 & 0x20u) ^ plane_page;
	cycles((column_unchanged != 0u) ? 86 : 84);
	if (column_unchanged == 0u)
	{
		layer_b_column_phase ^= 0x20u;
		const uint8_t follow_mode = layer_b_follow_mode;
		cycles(50);
		tile_column_setup_alt(follow_mode, camera, x, y);
		cycles(18);
		const uint32_t dest = scroll3_entry_address(0x908000u, (uint16_t)x, (uint16_t)y);
		cycles(18);
		const uint32_t source = tile_column_rows310((uint16_t)x, (uint16_t)y, camera);
		cycles(18);
		tile_column_c((uint8_t)y, dest, source, camera, plane_page, rows_put);
	}
	set_low_byte(plane_page, layer_b_row_phase);
	const uint8_t row_unchanged = ((uint8_t)stage_cam_y1 & 0x20u) ^ plane_page;
	cycles((row_unchanged != 0u) ? 46 : 44);
	if (row_unchanged != 0u)
		cycles(16);
	else
	{
		layer_b_row_phase ^= 0x20u;
		const uint8_t follow_mode = layer_b_follow_mode_y;
		cycles(50);
		tile_column_setup_alt(follow_mode, camera, x, y);
		cycles(18);
		uint32_t dest = scroll3_entry_address(0x908000u, (uint16_t)x, (uint16_t)y);
		cycles(18);
		uint32_t source = tile_column_rows310((uint16_t)x, (uint16_t)y, camera);
		cycles(10);
		uint16_t run = (~x & 0xE0u) >> 5;
		rows_done = run;
		cycles(54);
		dest = copy_tile_row(run, dest, source, 0x20u, 0x5600u);
		cycles(18);
		uint32_t ignored = 0;
		layer_b_row_step(ignored, dest, source);
		cycles(26);
		dest = copy_tile_row(7u, dest, source, 0x20u, 0x5600u);
		cycles(18);
		layer_b_row_step(plane_page, dest, source);
		rows_done += 9u;
		run = (uint16_t)(0x15u - rows_done);
		cycles((run <= 7u) ? 38 : 36);
		if (run <= 7u)
			copy_tile_row(run, dest, source, 0x20u, 0x5600u);
		else
		{
			rows_done = run;
			cycles(30);
			dest = copy_tile_row(7u, dest, source, 0x20u, 0x5600u);
			cycles(18);
			layer_b_row_step(plane_page, dest, source);
			rows_done -= 8u;
			cycles(12);
			copy_tile_row(rows_done, dest, source, 0x20u, 0x5600u);
		}
	}
	set_low_word(row_count, rows_done);
}

/* Publishes the main layer's camera from the screen's x and y and puts sixteen columns of it into the scene's
   copy of the plane (0x918000). 'layer_camera' camera whose columns are put (the original's A6). */
void scene_layer_a_columns_put(ram_ptr<struct camera> layer_camera)
{
	uint16_t columns = 0xFu;
	uint16_t x = screen_x;
	layer2_cam_x = x;
	uint16_t y = screen_y;
	layer2_cam_y = y;
	y = (uint16_t)~(y + 0x180u);
	uint32_t rows_put = 0;
	cycles(68);
	do
	{
		cycles(18);
		const uint32_t dest = scroll2_entry_address(0x918000u, x, y);
		cycles(18);
		const uint32_t source = tile_column_rows320(x, y, layer_camera);
		cycles(18);
		tile_column_b((uint8_t)y, dest, source, layer_camera, rows_put);
		x += 0x10u;
		cycles((columns != 0u) ? 18 : 22);
	} while (columns-- != 0u);
	cycles(16);
}

/* Publishes layer B's camera from stage_cam_x1/stage_cam_y1 and puts twenty-two columns of it, from 0xA0 left of
   it, into the scene's copy of the plane (0x91C000). 'layer_camera' camera whose columns are put (the original's
   A6). */
void scene_layer_b_columns_put(ram_ptr<struct camera> layer_camera)
{
	uint16_t columns = 0x15u;
	uint16_t x = stage_cam_x1;
	layer3_cam_x = x;
	x -= 0xA0u;
	uint16_t y = stage_cam_y1;
	layer3_cam_y = y;
	y = (uint16_t)~(y + 0x180u);
	uint32_t plane_page = 0, rows_put = 0;
	cycles(76);
	do
	{
		cycles(18);
		const uint32_t dest = scroll3_entry_address(0x91C000u, x, y);
		cycles(18);
		const uint32_t source = tile_column_rows310(x, y, layer_camera);
		cycles(18);
		tile_column_c((uint8_t)y, dest, source, layer_camera, plane_page, rows_put);
		x += 0x20u;
		cycles((columns != 0u) ? 18 : 22);
	} while (columns-- != 0u);
	cycles(16);
}

/* A plane column's origin: the camera's x and y and the offset for the follow mode. 'follow_mode' the follow mode
   whose offset is added (the original's D0). 'column' low word left with the column origin x (the original's D5).
   'row' low word left with the column origin y (the original's D6). */
void tile_column_setup(uint8_t follow_mode, ram_ptr<struct camera> camera, uint32_t &column, uint32_t &row)
{
	uint32_t x = camera->x;
	uint32_t y = camera->y;

	cycles(24);
	tile_column_setup_regs(follow_mode, x, y);
	set_low_word(column, x);
	set_low_word(row, y);
}

/* Adds the offset for the follow mode 'follow_mode' (0x0CD42E) to x, and to y inverting it. 'follow_mode' the follow
   mode whose offset is added (the original's D0). 'column_x' the column's x, offset in place (the original's D5).
   'row_y' the row's y, offset and inverted in place (the original's D6). */
void tile_column_setup_regs(uint8_t follow_mode, uint32_t &column_x, uint32_t &row_y)
{
	const uint32_t offset = 0xCD42Eu + (follow_mode & 0xFu);
	const uint16_t x = (uint16_t)((uint16_t)column_x + DATA16(offset));
	const uint16_t y = (uint16_t)~((uint16_t)row_y + DATA16(offset + 2u));

	cycles(64);
	set_low_word(column_x, x);
	set_low_word(row_y, y);
}

/* The main plane column's origin: the screen's x and y plus the offset for the follow mode (0x0CD45A), y
   inverted. 'column_x' the column's x in its low word (the original's D5). 'row_y' the inverted row y in its low
   word (the original's D6). */
void plane_column_origin(uint8_t follow_mode, uint32_t &column_x, uint32_t &row_y)
{
	const uint32_t offset = 0xCD45Au + (follow_mode & 0xFu);
	const uint16_t x = (uint16_t)(screen_x + DATA16(offset));
	const uint16_t y = (uint16_t)~(screen_y + DATA16(offset + 2u));

	cycles(88);
	set_low_word(column_x, x);
	set_low_word(row_y, y);
}

/* Layer B's column origin: the camera's x and y plus the offset for the follow mode (0x0CD486), y inverted.
   'column_x' the column's x in its low word (the original's D5). 'row_y' the inverted row y in its low word (the
   original's D6). */
void tile_column_setup_alt(uint8_t follow_mode, ram_ptr<struct camera> camera, uint32_t &column_x, uint32_t &row_y)
{
	const uint32_t offset = 0xCD486u + (follow_mode & 0xFu);
	const uint16_t x = (uint16_t)(camera->x + DATA16(offset));
	const uint16_t y = (uint16_t)~(camera->y + DATA16(offset + 2u));

	cycles(88);
	set_low_word(column_x, x);
	set_low_word(row_y, y);
}

/* Scroll 1's (8x8 tiles, drawn by 32x32 blocks) entry at 0x90C000 for the column x and the inverted row y. 'x' the
   column's x (the original's D5). 'y' the inverted row y (the original's D6). */
uint32_t tile_column_address90_c(uint16_t x, uint16_t y)
{
	const uint32_t address = 0x90C000u + (int16_t)((((uint32_t)x << 4) & 0x1E00u) + ((((uint8_t)y & 0xE0u) >> 1) + ((y & 0x100u) << 5)));

	cycles(118);
	return address;
}

/* Where scroll 1's block for the column x and the inverted row y starts in its tiles (0x30E000), by the
   camera's map; keeps the block's place in it in the camera. 'x' the column's x (the original's D5). 'y' the
   inverted row y (the original's D6). */
uint32_t tile_column_rows30_e(uint16_t x, uint16_t y, ram_ptr<struct camera> camera)
{
	cycles(18);
	const uint32_t block = tile_column_set_pick(x, y, camera);
	uint32_t source = 0x30E000u + (block << 7);
	const uint16_t tile_y = ((uint8_t)y & 0xE0u) >> 4;
	camera->tile_y = tile_y;
	const uint16_t tile_x = ((uint8_t)x & 0xE0u) >> 1;
	camera->tile_x = tile_x;
	source += (uint16_t)(tile_y + tile_x);
	cycles(144);
	return source;
}

/* Where scroll 2's block for the column x and the inverted row y starts in its tiles (0x320000), by the
   camera's map; keeps the block's place in it in the camera. 'x' the column's x (the original's D5). 'y' the
   inverted row y (the original's D6). */
uint32_t tile_column_rows320(uint16_t x, uint16_t y, ram_ptr<struct camera> camera)
{
	cycles(18);
	const uint32_t block = tile_column_set_pick(x, y, camera);
	uint32_t source = 0x320000u + ((block << 8) << 2);
	const uint16_t tile_y = ((uint8_t)y & 0xF0u) >> 2;
	camera->tile_y = tile_y;
	const uint16_t tile_x = (uint16_t)(((uint8_t)x & 0xF0u) << 2);
	camera->tile_x = tile_x;
	source += (uint16_t)(tile_y + tile_x);
	cycles(156);
	return source;
}

/* Where scroll 3's block for the column x and the inverted row y starts in its tiles (0x310000), by the
   camera's map; keeps the block's place in it in the camera. 'x' the column's x (the original's D5). 'y' the
   inverted row y (the original's D6). */
uint32_t tile_column_rows310(uint16_t x, uint16_t y, ram_ptr<struct camera> camera)
{
	cycles(18);
	const uint32_t block = tile_column_set_pick(x, y, camera);
	uint32_t source = 0x310000u + (block << 8);
	const uint16_t tile_y = ((uint8_t)y & 0xE0u) >> 3;
	camera->tile_y = tile_y;
	const uint16_t tile_x = (uint8_t)x & 0xE0u;
	camera->tile_x = tile_x;
	source += (uint16_t)(tile_y + tile_x);
	cycles(136);
	return source;
}

/* The camera's map block for the column x and the inverted row y, by the map's shape (its tile set, 0x0CD5E8):
   a narrow map or a wide one. 'x' the column's x (the original's D5). 'y' the inverted row y (the original's D6). */
uint32_t tile_column_set_pick(uint16_t x, uint16_t y, ram_ptr<struct camera> camera)
{
	const uint32_t tile_set = camera->tile_set;
	const uint32_t offset = tile_column_set_pick_table[(int16_t)tile_set / 2];

	cycles(44);
	switch (tile_set)
	{
	case 0:
		return tile_column_set_narrow(x, y, camera);
	case 2:
		return tile_column_set_wide(x, y, camera);
	default:
		invalid_jump(tile_column_set_pick_table_ADDRESS + (int16_t)offset);
	}
}

/* A narrow map's block (two rows of four): keeps its index as the camera's map index and its start. 'x' the column's
   x (the original's D5). 'y' the inverted row y (the original's D6). */
uint32_t tile_column_set_narrow(uint16_t x, uint16_t y, ram_ptr<struct camera> camera)
{
	const uint32_t map = camera->map;
	const uint16_t index = (uint16_t)(((y & 0x100u) >> 5) + ((x & 0x300u) >> 7));

	camera->map_index = index;
	camera->map_index_start = index;
	const uint16_t block = mem_read16(map + index);
	cycles(134);
	return block;
}

/* A wide map's block (eight rows of eight): keeps its index as the camera's map index and its start. 'x' the
   column's x (the original's D5). 'y' the inverted row y (the original's D6). */
uint32_t tile_column_set_wide(uint16_t x, uint16_t y, ram_ptr<struct camera> camera)
{
	const uint32_t map = camera->map;
	const uint16_t index = (uint16_t)(((y & 0x700u) >> 4) + ((x & 0x700u) >> 7));

	camera->map_index = index;
	camera->map_index_start = index;
	const uint16_t block = mem_read16(map + index);
	cycles(132);
	return block;
}

/* Puts a scroll 1 column of 15 blocks' rows: the rest of the first block from the inverted row y, then the
   next blocks of the map (by its stride) down to the plane's end, in up to three runs. 'y' the inverted row y the
   first block is cut from (the original's D6). 'first_entry' scroll 1's entry the column starts at (the original's
   A0). 'first_block' where the first block's rows start in scroll 1's tiles (the original's A1). 'last_run' left
   with the final run copied (the original's D0). 'rows_put' low word left with the rows done (the original's D3). */
void tile_column_last(uint8_t y, uint32_t first_entry, uint32_t first_block, ram_ptr<struct camera> camera, uint32_t &last_run, uint32_t &block_offset, uint32_t &rows_put)
{
	if (stage_pack_windows_held())
		return;    /* the packed stage's windows are written whole */
	uint32_t dest = first_entry;
	uint32_t run = (~y & 0xE0u) >> 5;
	uint16_t rows_done = (uint16_t)run;

	cycles(54);
	tile_column_copy(first_block, run, dest);
	cycles(18);
	uint32_t source = tile_column_next(camera, dest);
	set_low_word(run, 0xEu);
	set_low_word(run, run - rows_done);
	cycles((uint16_t)run <= 7u ? 30 : 28);
	if ((uint16_t)run <= 7u)
		block_offset = tile_column_copy(source, run, dest);
	else
	{
		rows_done = (uint16_t)run;
		run = 7u;
		cycles(30);
		tile_column_copy(source, run, dest);
		cycles(18);
		source = tile_column_next(camera, dest);
		rows_done -= 8u;
		set_low_word(run, rows_done);
		cycles(12);
		block_offset = tile_column_copy(source, run, dest);
	}
	last_run = run;
	set_low_word(rows_put, rows_done);
}

/* Copies p_count+1 rows of 8x8 tiles' blocks (4x4 tiles each, by the map words at 'map_words') into scroll 1 at
   'plane_at'; returns the last block's tile offset (the original's D1). 'map_words' the map words the rows' blocks
   come from (the original's A1). 'plane_at' scroll 1's entry, past the rows on return (the original's A0). */
uint32_t tile_column_copy(uint32_t map_words, uint32_t &p_count, uint32_t &plane_at)
{
	uint32_t block_offset = 0;
	uint16_t count = (uint16_t)p_count;
	uint32_t dest = plane_at;

	do
	{
		block_offset = (uint32_t)mem_read16(map_words) << 6;
		uint32_t source = 0x300000u + block_offset;
		io_write32(dest, mem_read32(source));
		source += 4u;
		io_write32(dest + 4u, mem_read32(source));
		source += 4u;
		io_write32(dest + 8u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0xCu, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x80u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x84u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x88u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x8Cu, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x100u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x104u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x108u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x10Cu, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x180u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x184u, mem_read32(source));
		source += 4u;
		io_write32(dest + 0x188u, mem_read32(source));
		io_write32(dest + 0x18Cu, mem_read32(source + 4u));
		map_words += 2u;
		dest += 0x10u;
		cycles((count != 0u) ? 466 : 470);
	} while (count-- != 0u);
	cycles(16);
	set_low_word(p_count, count);
	plane_at = dest;
	return block_offset;
}

/* Moves scroll 1's column on to the plane's next 0x1000 page and the camera's map on by its stride; hands back
   where the next block's rows start (the original's A1). 'plane_at' scroll 1's entry, moved to the next page (the
   original's A0). */
uint32_t tile_column_next(ram_ptr<struct camera> camera, uint32_t &plane_at)
{
	const uint32_t dest = ((plane_at - 0x10u) & ~0x307Fu) | ((plane_at + 0x1FF0u) & 0x3000u);
	const uint32_t map = camera->map;
	const uint16_t map_index = (camera->map_index + camera->map_stride) & camera->map_mask;

	camera->map_index = map_index;
	const uint32_t block_rows = 0x30E000u + ((uint32_t)mem_read16(map + (int16_t)map_index) << 7) + (int16_t)camera->tile_x;
	cycles(256);
	plane_at = dest;
	return block_rows;
}

/* Puts a scroll 2 column of 0x20 entries: the rest of the first block from the inverted row y, a whole block,
   and the rest in up to two runs, the map moving on by its stride between. 'y' the inverted row y the first block is
   cut from (the original's D6). 'dest' scroll 2's entry the column is put at (the original's A0). 'first_block'
   where the first block's rows start in scroll 2's tiles (the original's A1). 'rows_put' low word left with the rows
   done (the original's D3). */
uint32_t tile_column_b(uint8_t y, uint32_t dest, uint32_t first_block, ram_ptr<struct camera> camera, uint32_t &rows_put)
{
	if (stage_pack_windows_held())
		return 0;    /* the packed stage's windows are written whole */
	uint32_t page_bits = 0;
	uint16_t run = (~y & 0xF0u) >> 4;
	uint16_t rows_done = run;
	uint32_t source = 0, ignored = 0;

	cycles(52);
	dest = copy_tile_column(run, dest, first_block, 0x2000u);
	cycles(18);
	tile_column_b_next(camera, ignored, dest, source);
	cycles(26);
	dest = copy_tile_column(0xFu, dest, source, 0x2000u);
	cycles(18);
	tile_column_b_next(camera, page_bits, dest, source);
	rows_done += 0x10u;
	run = (uint16_t)(0x20u - rows_done);
	cycles((run <= 0xFu) ? 38 : 36);
	if (run <= 0xFu)
		copy_tile_column(run, dest, source, 0x2000u);
	else
	{
		cycles(26);
		dest = copy_tile_column(0xFu, dest, source, 0x2000u);
		cycles(18);
		tile_column_b_next(camera, page_bits, dest, source);
		cycles(4);
		copy_tile_column(0u, dest, source, 0x2000u);
	}
	set_low_word(rows_put, rows_done);
	return page_bits;
}

/* Moves scroll 2's column on to the plane's next 0x1000 page and the camera's map on by its stride; hands back
   where the next block's rows start. 'page_bits' the next page's bits (the original's D1). 'plane_at' scroll 2's
   entry, moved to the next page (the original's A0). 'block_rows' where the next block's rows start (the original's
   A1). */
void tile_column_b_next(ram_ptr<struct camera> camera, uint32_t &page_bits, uint32_t &plane_at, uint32_t &block_rows)
{
	const uint32_t last = plane_at - 4u;
	page_bits = (last + 0x1000u) & 0x3000u;
	plane_at = (last & ~0x303Cu) | page_bits;
	const uint32_t map = camera->map;
	const uint16_t map_index = (camera->map_index + camera->map_stride) & camera->map_mask;
	camera->map_index = map_index;
	block_rows = 0x320000u + (((uint32_t)mem_read16(map + (int16_t)map_index) << 8) << 2) + (int16_t)camera->tile_x;
	cycles(270);
}

/* Puts a scroll 3 column of 0x10 entries: the rest of the first block from the inverted row y, a whole block,
   and the rest in up to two runs, the map moving on by its stride between. 'y' the inverted row y the first block is
   cut from (the original's D6). 'dest' scroll 3's entry the column is put at (the original's A0). 'first_block'
   where the first block's rows start in scroll 3's tiles (the original's A1). Returns the length of the column's
   last run (the original's D0). 'plane_page' the plane page bits of the column's last move (the original's D1).
   'rows_put' the rows of the column put, in its low word (the original's D3). */
uint32_t tile_column_c(uint8_t y, uint32_t dest, uint32_t first_block, ram_ptr<struct camera> camera, uint32_t &plane_page, uint32_t &rows_put)
{
	if (stage_pack_windows_held())
		return 0;    /* the packed stage's windows are written whole */
	const uint16_t first_run = (~y & 0xE0u) >> 5;
	uint16_t rows_done = first_run;
	uint32_t source = 0, run = 0, ignored = 0, ignored_2 = 0;

	cycles(54);
	dest = copy_tile_column(first_run, dest, first_block, 0x5600u);
	cycles(18);
	tile_column_c_next(camera, ignored, ignored_2, dest, source);
	cycles(26);
	dest = copy_tile_column(7u, dest, source, 0x5600u);
	cycles(18);
	tile_column_c_next(camera, run, plane_page, dest, source);
	rows_done += 8u;
	set_low_word(run, 0x10u);
	set_low_word(run, run - rows_done);
	cycles((uint16_t)run <= 7u ? 38 : 36);
	if ((uint16_t)run <= 7u)
		copy_tile_column((uint16_t)run, dest, source, 0x5600u);
	else
	{
		cycles(26);
		dest = copy_tile_column(7u, dest, source, 0x5600u);
		cycles(18);
		tile_column_c_next(camera, run, plane_page, dest, source);
		run &= ~0xFFFFu;
		cycles(4);
		copy_tile_column((uint16_t)run, dest, source, 0x5600u);
	}
	set_low_word(rows_put, rows_done);
	return run;
}

/* Moves scroll 3's column on to the plane's next 0x800 page and the camera's map on by its stride; hands back
   where the next block's rows start. 'map_block' left with the next map block's offset and tile x (the original's
   D0). 'plane_page' left with the wrapped page bits (the original's D1). 'dest' entry address, wrapped to the next
   page (the original's A0). 'source' left with the next block's tile source (the original's A1). */
void tile_column_c_next(ram_ptr<struct camera> camera, uint32_t &map_block, uint32_t &plane_page, uint32_t &dest, uint32_t &source)
{
	const uint32_t last = dest - 4u;
	plane_page = (last + 0x800u) & 0x3800u;
	dest = (last & ~0x381Cu) | plane_page;
	const uint32_t map = camera->map;
	const uint16_t map_index = (camera->map_index + camera->map_stride) & camera->map_mask;
	camera->map_index = map_index;
	uint32_t block = (uint32_t)mem_read16(map + (int16_t)map_index) << 8;
	source = 0x310000u + block;
	set_low_word(block, camera->tile_x);
	source += (int16_t)block;
	cycles(258);
	map_block = block;
}

/* Moves the main plane's row on within its 0x1000 page and the main map on to the next block of the row
   (wrapping by camera_map_wrap, keeping camera_map_keep); hands back where its rows start. 'kept_bits' the map
   index's kept bits (the original's D1). 'plane_at' the main plane's row, moved on (the original's A0). 'block_rows'
   where the next block's rows start (the original's A1). */
void plane_column_wrap_copy(uint32_t &kept_bits, uint32_t &plane_at, uint32_t &block_rows)
{
	const uint32_t last = plane_at - 0x40u;
	const uint32_t in_page = (last + 0x40u) & 0xFFFu;
	plane_at = (last & ~0xFFFu) | in_page;
	const uint32_t map = camera_map;
	uint16_t index = camera_map_index_start;
	const uint32_t kept = index & camera_map_keep;
	index = ((index + 2u) & camera_map_wrap) | kept;
	camera_map_index_start = index;
	const uint32_t source = 0x320000u + (((uint32_t)mem_read16(map + (int16_t)index) << 8) << 2) + (int16_t)camera_tile_y;
	cycles(278);
	kept_bits = kept;
	block_rows = source;
}

/* Moves layer B's plane row on within its 0x800 page and its map on to the next block of the row (wrapping by
   layer_b_map_wrap, keeping layer_b_map_keep); hands back where its rows start. 'kept_bits' the map index's kept
   bits (the original's D1). 'plane_at' layer B's plane row, moved on (the original's A0). 'block_rows' where the
   next block's rows start (the original's A1). */
void layer_b_row_step(uint32_t &kept_bits, uint32_t &plane_at, uint32_t &block_rows)
{
	const uint32_t last = plane_at - 0x20u;
	const uint32_t in_page = (last + 0x20u) & 0x7FFu;
	plane_at = (last & ~0x7FFu) | in_page;
	const uint32_t map = layer_b_map;
	uint16_t index = layer_b_map_index_start;
	const uint32_t kept = index & layer_b_map_keep;
	index = ((index + 2u) & layer_b_map_wrap) | kept;
	layer_b_map_index_start = index;
	const uint32_t source = 0x310000u + ((uint32_t)mem_read16(map + (int16_t)index) << 8) + (int16_t)layer_b_tile_y;
	cycles(266);
	kept_bits = kept;
	block_rows = source;
}

/* The row scroll layer, by its state (0x0CDAC0): its start, then each frame's table. 'last_value' jump-table word,
   then the row scroll's last value (the original's D1). 'row_count' low word left with the row scroll's count (the
   original's D2). 'start_row' row scroll's start row, as the stage's step leaves it (the original's D3). 'layer_row'
   low word left with the layer A row (Honda's stage) (the original's D4). */
void camera_state_layer_c(uint32_t &last_value, uint32_t &row_count, uint32_t &start_row, uint32_t &layer_row)
{
	const uint8_t state = row_scroll_state;

	set_low_word(last_value, camera_state_layer_c_table[state / 2u]);
	cycles(52);
	switch (state)
	{
	case ROWS_START:
		row_scroll_layer_start();
		return;
	case ROWS_RUN:
		row_scroll_buffer_step(last_value, row_count, start_row, layer_row);
		return;
	default:
		invalid_jump(camera_state_layer_c_table_ADDRESS + (int16_t)last_value);
	}
}

/* Starts the row scroll layer: its parameters for the stage (0x0CDB04 on) and its table at 0x921000. */
void row_scroll_layer_start(void)
{
	row_scroll_state += 2u;
	const uint16_t stage_x2 = (uint16_t)(stage_pack_row(stage_number) * 2u);
	row_scroll_pivot_x = TABLE16(row_scroll_layer_start_data, (uint32_t)(int16_t)stage_x2);
	row_scroll_slope = TABLE16(row_scroll_layer_start_row_scroll_slope, (uint32_t)(int16_t)stage_x2);
	row_scroll_first_row = TABLE16(row_scroll_layer_start_row_scroll_first_row, (uint32_t)(int16_t)stage_x2);
	cps_other_base = 0x9200u;
	row_scroll_ptr = 0x921000u;
	row_scroll_buffer = 0u;
	row_scroll_fill_phase = 0u;
	cycles(210);
}

/* Sets the scene's row scroll (pivot 0x1C0, slope 0x13B, first row 0x650; other base 0x9200, table 0x921000) and
   steps it twice, filling both buffers; returns 'count' as the steps leave it. */
uint32_t scene_rows_setup(uint32_t count)
{
	uint32_t last_value = 0, start_row = 0;

	row_scroll_pivot_x = 0x1C0u;
	row_scroll_slope = 0x13Bu;
	row_scroll_first_row = 0x650u;
	cps_other_base = 0x9200u;
	row_scroll_ptr = 0x921000u;
	row_scroll_buffer = 0u;
	row_scroll_fill_phase = 0u;
	cycles(138);
	scene_rows_step(last_value, start_row, count);
	scene_rows_step(last_value, start_row, count);
	return count;
}

/* Flips the row scroll buffer and, if the screen's x moved since that buffer was filled, fills it: 0xC0 rows on
   from the first row by the slope. 'last_value' left with the slope's last row value (the original's D1).
   'start_row' low word left with the first row offset (the original's D3). 'p_count' 0xFFFF in its low word when
   it fills (the original's D2). */
void scene_rows_step(uint32_t &last_value, uint32_t &start_row, uint32_t &p_count)
{
	const uint32_t last_x_address = row_scroll_flip();
	const uint16_t x = screen_x;
	const uint16_t last_x = mem_read16(last_x_address);
	cycles((x == last_x) ? 220 : 218);
	if (x == last_x)
	{
		cycles(16);
		return;
	}
	const uint32_t buffer = row_scroll_ptr;
	mem_write16(last_x_address, x);
	cycles(38);
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0xBFu);
	cycles(16);
	last_value = value;
	set_low_word(p_count, 0xFFFFu);
	set_low_word(start_row, first_row);
}

/* Flips the row scroll buffer and, if the screen's x moved since that buffer was filled (on Cammy's stage every
   frame: its rows wave), fills it by the stage's own shape (0x0CDCDE). 'row_count' low word left with the row
   scroll's count (the original's D2). 'start_row' row scroll's start row, as the stage's step leaves it (the
   original's D3). 'layer_row' low word left with the layer A row (Honda's stage) (the original's D4). */
void row_scroll_buffer_step(uint32_t &last_value, uint32_t &row_count, uint32_t &start_row, uint32_t &layer_row)
{
	const uint32_t last_x_address = row_scroll_flip();
	const uint16_t x = screen_x;
	const uint16_t stage = stage_number;
	if (stage_pack_is(stage))
	{
		/* the stage made outside the ROM: each row of the buffer its depth factor's way from the plane's own
		   scroll, by the camera's distance from the middle of its travel (all at the plane's own, flat, for a pack
		   without factors; written every frame: the four buffers' kept x's are the stage before's), and layer B's
		   x the main camera's */
		const int16_t from_middle = (int16_t)(x - STAGE_PACK_MIDDLE_X);
		for (uint32_t row = 0; row < 0x400u; row++)
			io_write16(row_scroll_ptr + row * 2u, stage_pack_row_scroll(row, from_middle));
		layer_b_scroll_accum = 0u;
		layer_a_scroll_accum = 0u;
		cycles(222);
		return;
	}
	cycles((stage == STAGE_CAMMY) ? 224 : 222);
	if (stage != STAGE_CAMMY)
	{
		const uint16_t last_x = mem_read16(last_x_address);
		cycles((x == last_x) ? 22 : 20);
		if (x == last_x)
		{
			cycles(16);
			return;
		}
	}
	const uint32_t buffer = row_scroll_ptr;
	mem_write16(last_x_address, x);
	cycles(38);
	const int16_t stage_now = (int16_t)(stage_number * 2u) / 2;
	const uint16_t offset = row_scroll_buffer_step_table[stage_now];
	uint32_t count = 0;
	cycles(44);
	switch (stage_now)
	{
	case STAGE_RYU:
		row_scroll_ryu(buffer, last_x_address, last_value, start_row, count);
		break;
	case STAGE_HONDA:
	{
		uint32_t layer_a_row = 0;
		last_value = row_scroll_honda(buffer, last_x_address, start_row, layer_a_row, count);
		set_low_word(row_count, count);
		set_low_word(layer_row, layer_a_row);
		return;
	}
	case STAGE_BLANKA:
		last_value = row_scroll_blanka(buffer, last_x_address, start_row, count);
		break;
	case STAGE_GUILE:
		row_scroll_guile(buffer, last_x_address, last_value, start_row, count);
		break;
	case STAGE_KEN:
		last_value = row_scroll_ken(buffer, last_x_address, start_row, count);
		break;
	case STAGE_CHUN:
		last_value = row_scroll_chun(buffer, last_x_address, start_row, count);
		break;
	case STAGE_ZANGIEF:
		row_scroll_zangief(buffer, last_x_address, last_value, start_row, count);
		break;
	case STAGE_DHALSIM:
		last_value = row_scroll_dhalsim(buffer, last_x_address, start_row, count);
		break;
	case STAGE_DICTATOR:
		row_scroll_dictator(buffer, last_x_address, last_value, start_row, count);
		break;
	case STAGE_SAGAT:
		last_value = row_scroll_sagat(buffer, last_x_address, start_row, count);
		break;
	case STAGE_BOXER:
		row_scroll_boxer(buffer, last_x_address, last_value, start_row, count);
		break;
	case STAGE_CLAW:
		last_value = row_scroll_claw(buffer, last_x_address, start_row, count);
		break;
	case STAGE_CAMMY:
		last_value = row_scroll_cammy(buffer, last_x_address, start_row, count);
		break;
	case STAGE_HAWK:
		row_scroll_hawk(buffer, last_x_address, last_value, start_row, count);
		break;
	case STAGE_FEI:
		row_scroll_fei(buffer, last_x_address, last_value, start_row, count);
		break;
	case STAGE_DEEJAY:
		last_value = row_scroll_deejay(buffer, last_x_address, start_row, count);
		break;
	default:
		invalid_jump(row_scroll_buffer_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(row_count, count);
}

/* The stages' row scroll tables. Each fills the buffer from the stage's first row: the rows on from it down by
   the slope, then the rows back from it up by the slope, with flat runs where the stage has them; between, it
   keeps the scroll values of layer A and layer B (layer_a_scroll_accum, layer_b_scroll_accum) at the heights
   their planes stand for. Each leaves the last value (returned or in 'last_value') and p_count's low word 0xFFFF
   (every loop's end). */

/* Ryu's stage (0x0CDCFE): a flat run past the rows on; layer B's and layer A's values far back, and a long word
   between written past the rows on. 'last_value' the last row scroll value (the original's D1). 'far_value' the far
   layer's scroll value (the original's D3). */
void row_scroll_ryu(uint32_t buffer, uint32_t last_x_address, uint32_t &last_value, uint32_t &far_value, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0xBu);
	cycles(8);
	rows_fill_on(row, row_value(value), 0xBu, 26u);
	const uint32_t past_rows = row;
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(36);
	rows_slope_back(row, value, slope, 0x17u);
	cycles(8);
	slope_skip(value, slope, 0xFu);
	uint32_t far = value;
	cycles(12);
	slope_skip(far, slope, 0xFu);
	layer_b_scroll_accum = far;
	cycles(24);
	slope_skip(far, slope, 7u);
	mem_write32(past_rows, far);
	cycles(24);
	slope_skip(far, slope, 7u);
	layer_a_scroll_accum = far;
	cycles(28);
	rows_fill_back(row, row_value(value), 0xCFu);
	cycles(20);
	last_value = value;
	set_low_word(p_count, 0xFFFFu);
	far_value = far;
}

/* E. Honda's stage (0x0CDD9A): layer A's value 0x18 rows back, 0x10 rows more, a flat run, five rows at layer A's
   height, 0xF rows on from layer A's value, then a long flat run at the height the 0x10 rows reached (layer B's
   value) and 0x40 rows down from it; returns the last row scroll value (the original's D1). 'start_row' the stage's
   first row in its low word (the original's D3). 'layer_a_height' layer A's row in its low word (the original's
   D4). */
uint32_t row_scroll_honda(uint32_t buffer, uint32_t last_x_address, uint32_t &start_row, uint32_t &layer_a_height, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 0x17u);
	layer_a_scroll_accum = value;
	cycles(24);
	rows_slope_back(row, value, slope, 0xFu);
	cycles(12);
	rows_fill_back(row, row_value(value), 0xFu);
	const uint16_t layer_a_row = (uint16_t)(layer_a_scroll_accum >> 16u);
	cycles(24);
	rows_fill_back(row, layer_a_row, 4u);
	layer_b_scroll_accum = value;
	value = layer_a_scroll_accum;
	cycles(40);
	rows_slope_back(row, value, slope, 0xEu);
	value = layer_b_scroll_accum;
	cycles(28);
	rows_fill_back(row, row_value(value), 0x5Bu);
	cycles(12);
	rows_slope_back(row, value, 0u - slope, 0x3Fu);
	cycles(16);
	set_low_word(p_count, 0xFFFFu);
	set_low_word(start_row, first_row);
	set_low_word(layer_a_height, layer_a_row);
	return value;
}

/* Blanka's stage (0x0CDE4C): layer B's value 0x18 rows back, layer A's 0x10 further; returns the slope's last row
   value (the original's D1). Quirk: the original sums the 0x10 rows into 'start_row' from value's low word (its high
   word the caller's) and leaves the sum there; layer A takes value itself. 'start_row' left with the first row
   offset, low word as the skip leaves it (the original's D3). */
uint32_t row_scroll_blanka(uint32_t buffer, uint32_t last_x_address, uint32_t &start_row, uint32_t &p_count)
{
	uint32_t row_offset = start_row;
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	set_low_word(row_offset, row_scroll_first_row);
	uint32_t row = buffer + (int16_t)row_offset;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)row_offset;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 0x17u);
	layer_b_scroll_accum = value;
	cycles(24);
	slope_skip(value, slope, 0xFu);
	set_low_word(row_offset, value);
	cycles(12);
	slope_skip(row_offset, slope, 0xFu);
	layer_a_scroll_accum = value;
	cycles(28);
	rows_fill_back(row, row_value(value), 0xCFu);
	cycles(20);
	set_low_word(p_count, 0xFFFFu);
	start_row = row_offset;
	return value;
}

/* Guile's stage (0x0CDEC0): layer B's value 8 rows back, 0x12 rows more, layer A's value 0x10 rows past them (left in
   'far_value'), a flat run and 0x50 rows down from it. 'last_value' the last row scroll value (the original's D1).
   'far_value' the far layer's scroll value (the original's D3). */
void row_scroll_guile(uint32_t buffer, uint32_t last_x_address, uint32_t &last_value, uint32_t &far_value, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 7u);
	layer_b_scroll_accum = value;
	cycles(24);
	rows_slope_back(row, value, slope, 0x11u);
	uint32_t far = value;
	cycles(12);
	slope_skip(far, slope, 0xFu);
	layer_a_scroll_accum = far;
	cycles(28);
	rows_fill_back(row, row_value(value), 0x7Du);
	cycles(12);
	rows_slope_back(row, value, 0u - slope, 0x4Fu);
	cycles(16);
	last_value = value;
	set_low_word(p_count, 0xFFFFu);
	far_value = far;
}

/* Ken's stage (0x0CDF4A): layer A's value 0x10 rows on and a flat run past it; layer B's 0x28 rows back, and a
   flat run 0x10 rows past it. Returns the last row scroll value (the original's D1). 'start_row' the stage's
   first row in its low word (the original's D3). */
uint32_t row_scroll_ken(uint32_t buffer, uint32_t last_x_address, uint32_t &start_row, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0xFu);
	layer_a_scroll_accum = value;
	cycles(24);
	rows_fill_on(row, row_value(value), 7u, 26u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 0x27u);
	layer_b_scroll_accum = value;
	cycles(24);
	slope_skip(value, slope, 0xFu);
	cycles(12);
	rows_fill_back(row, row_value(value), 0xBFu);
	cycles(20);
	set_low_word(p_count, 0xFFFFu);
	set_low_word(start_row, first_row);
	return value;
}

/* Chun-Li's stage (0x0CDFC0): layer A's value 0x18 rows on, layer B's 0x28 rows back. Returns the last row
   scroll value (the original's D1). 'start_row' the stage's first row in its low word (the original's D3). */
uint32_t row_scroll_chun(uint32_t buffer, uint32_t last_x_address, uint32_t &start_row, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	layer_a_scroll_accum = value;
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(48);
	rows_slope_back(row, value, slope, 0x27u);
	layer_b_scroll_accum = value;
	cycles(28);
	rows_fill_back(row, row_value(value), 0xBFu);
	cycles(20);
	set_low_word(p_count, 0xFFFFu);
	set_low_word(start_row, first_row);
	return value;
}

/* Zangief's stage (0x0CE01E): layer A's value 0x18 rows on; 0x22 rows back, a flat run, and layer B's value 0x20 rows
   past them (left in 'far_value'). 'last_value' the last row scroll value (the original's D1). 'far_value' the far
   layer's scroll value (the original's D3). */
void row_scroll_zangief(uint32_t buffer, uint32_t last_x_address, uint32_t &last_value, uint32_t &far_value, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	layer_a_scroll_accum = value;
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(48);
	rows_slope_back(row, value, slope, 0x21u);
	uint32_t far = value;
	cycles(12);
	slope_skip(far, slope, 0x1Fu);
	layer_b_scroll_accum = far;
	cycles(28);
	rows_fill_back(row, row_value(value), 0xBFu);
	cycles(20);
	last_value = value;
	set_low_word(p_count, 0xFFFFu);
	far_value = far;
}

/* Dhalsim's stage (0x0CE088): layer A's value the first row's (0xC00000), layer B's 0x18 rows back. Returns the last
   row scroll value (the original's D1). 'start_row' the stage's first row in its low word (the original's D3). */
uint32_t row_scroll_dhalsim(uint32_t buffer, uint32_t last_x_address, uint32_t &start_row, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	layer_a_scroll_accum = 0xC00000u;
	cycles(48);
	rows_slope_back(row, value, slope, 0x17u);
	layer_b_scroll_accum = value;
	cycles(24);
	rows_slope_back(row, value, slope, 0xFu);
	cycles(12);
	rows_fill_back(row, row_value(value), 0xBFu);
	cycles(20);
	set_low_word(p_count, 0xFFFFu);
	set_low_word(start_row, first_row);
	return value;
}

/* M. Bison's stage (0x0CE0F6): layer A's value 8 rows back, layer B's 0x10 further, 0x10 rows more (their last value
   kept in 'kept_value', which it leaves so), a flat run 0x20 rows past them and 0x40 rows down from the kept value.
   'last_value' the last row scroll value (the original's D1). 'kept_value' the value kept 0x10 rows past layer B's
   (the original's D3). */
void row_scroll_dictator(uint32_t buffer, uint32_t last_x_address, uint32_t &last_value, uint32_t &kept_value, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 7u);
	layer_a_scroll_accum = value;
	cycles(24);
	rows_slope_back(row, value, slope, 0xFu);
	layer_b_scroll_accum = value;
	cycles(24);
	rows_slope_back(row, value, slope, 0xFu);
	kept_value = value;
	cycles(12);
	slope_skip(value, slope, 0x1Fu);
	cycles(12);
	rows_fill_back(row, row_value(value), 0x7Fu);
	value = kept_value;
	cycles(16);
	rows_slope_back(row, value, 0u - slope, 0x3Fu);
	cycles(16);
	last_value = value;
	set_low_word(p_count, 0xFFFFu);
}

/* Sagat's stage (0x0CE192): layer B's value 0x18 rows on, layer A's 0x18 rows back. Returns the last row scroll
   value (the original's D1). 'start_row' the stage's first row in its low word (the original's D3). */
uint32_t row_scroll_sagat(uint32_t buffer, uint32_t last_x_address, uint32_t &start_row, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	layer_b_scroll_accum = value;
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(48);
	rows_slope_back(row, value, slope, 0x17u);
	layer_a_scroll_accum = value;
	cycles(28);
	rows_fill_back(row, row_value(value), 0xCFu);
	cycles(20);
	set_low_word(p_count, 0xFFFFu);
	set_low_word(start_row, first_row);
	return value;
}

/* Balrog's stage (0x0CE1F0): 0xD rows back, a flat run, layer B's value 0x16 rows past them, a flat run 0x16 rows
   past that and layer A's value 0x24 rows further (left in 'far_value'). 'last_value' the last row scroll value (the
   original's D1). 'far_value' the far layer's scroll value (the original's D3). */
void row_scroll_boxer(uint32_t buffer, uint32_t last_x_address, uint32_t &last_value, uint32_t &far_value, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 0xCu);
	cycles(12);
	rows_fill_back(row, row_value(value), 0xAu);
	cycles(12);
	slope_skip(value, slope, 0x15u);
	layer_b_scroll_accum = value;
	cycles(24);
	slope_skip(value, slope, 0x15u);
	uint32_t far = value;
	cycles(12);
	slope_skip(far, slope, 0x23u);
	layer_a_scroll_accum = far;
	cycles(28);
	rows_fill_back(row, row_value(value), 0xBFu);
	cycles(20);
	last_value = value;
	set_low_word(p_count, 0xFFFFu);
	far_value = far;
}

/* Vega's stage (0x0CE27C): layer A's value 4 rows back, 0xC rows more and a flat run, layer B's 0x10 rows past,
   then a flat run at 0x10 rows past that. Returns the last row scroll value (the original's D1). 'start_row'
   the stage's first row in its low word (the original's D3). */
uint32_t row_scroll_claw(uint32_t buffer, uint32_t last_x_address, uint32_t &start_row, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 3u);
	layer_a_scroll_accum = value;
	cycles(24);
	rows_slope_back(row, value, slope, 0xBu);
	cycles(12);
	rows_fill_back(row, row_value(value), 0x3Au);
	cycles(12);
	slope_skip(value, slope, 0xFu);
	layer_b_scroll_accum = value;
	cycles(24);
	slope_skip(value, slope, 0xFu);
	cycles(12);
	rows_fill_back(row, row_value(value), 0x94u);
	cycles(20);
	set_low_word(p_count, 0xFFFFu);
	set_low_word(start_row, first_row);
	return value;
}

/* Cammy's stage (0x0CE30C), filled every frame: 9 rows on and a flat run, 9 rows back and a flat run 0x6F rows
   plus the screen's y deep, layer A's value 0x1C rows on and layer B's 0x20 past it, and 0x61 rows of the wave
   (0x0E06E6 on, by row_scroll_fill_phase, which moves on a step); returns the last row scroll value (the
   original's D1). 'wave_word' the wave's last word in its low word (the
   original's D3). */
uint32_t row_scroll_cammy(uint32_t buffer, uint32_t last_x_address, uint32_t &wave_word, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 8u);
	cycles(12);
	rows_fill_on(row, row_value(value), 0xFu, 18u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(36);
	rows_slope_back(row, value, slope, 8u);
	const uint16_t flat_rows = (uint16_t)(0x6Eu + screen_y);
	cycles(24);
	rows_fill_back(row, row_value(value), flat_rows);
	cycles(12);
	slope_skip(value, slope, 0x1Bu);
	layer_a_scroll_accum = value;
	cycles(24);
	slope_skip(value, slope, 0x1Fu);
	layer_b_scroll_accum = value;
	uint32_t wave = row_scroll_fill_h_data_ADDRESS + (int16_t)row_scroll_fill_h_data[row_scroll_fill_phase & 0x3Fu];
	uint16_t count = 0x60u;
	uint16_t word = 0;
	cycles(86);
	do
	{
		word = DATA16(wave);
		row -= 2u;
		mem_write16(row, word);
		wave += 2u;
		cycles((count != 0u) ? 26 : 30);
	} while (count-- != 0u);
	row_scroll_fill_phase++;
	cycles(36);
	set_low_word(p_count, 0xFFFFu);
	set_low_word(wave_word, word);
	return value;
}

/* T. Hawk's stage (0x0CE3BA): 0x14 rows back and a flat run; layer B's value 0x10 rows past them and layer A's 0x17
   past it (left in 'far_value'). 'last_value' the last row scroll value (the original's D1). 'far_value' the far
   layer's scroll value (the original's D3). */
void row_scroll_hawk(uint32_t buffer, uint32_t last_x_address, uint32_t &last_value, uint32_t &far_value, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 0x13u);
	uint32_t far = value;
	cycles(12);
	slope_skip(far, slope, 0xFu);
	layer_b_scroll_accum = far;
	cycles(24);
	slope_skip(far, slope, 0x16u);
	layer_a_scroll_accum = far;
	cycles(28);
	rows_fill_back(row, row_value(value), 0xD3u);
	cycles(20);
	last_value = value;
	set_low_word(p_count, 0xFFFFu);
	far_value = far;
}

/* Fei Long's stage (0x0CE42E): 0x14 rows back and a flat run; layer A's value 0x31 rows past them and layer B's 0x34
   (left in 'far_value'). 'last_value' the last row scroll value (the original's D1). 'far_value' the far layer's
   scroll value (the original's D3). */
void row_scroll_fei(uint32_t buffer, uint32_t last_x_address, uint32_t &last_value, uint32_t &far_value, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 0x13u);
	uint32_t far = value;
	cycles(12);
	slope_skip(far, slope, 0x30u);
	layer_a_scroll_accum = far;
	far = value;
	cycles(28);
	slope_skip(far, slope, 0x33u);
	layer_b_scroll_accum = far;
	cycles(28);
	rows_fill_back(row, row_value(value), 0xD3u);
	cycles(20);
	last_value = value;
	set_low_word(p_count, 0xFFFFu);
	far_value = far;
}

/* Dee Jay's stage (0x0CE4A4): 0x18 rows back (their last value is scroll 2's shift), a flat run, then layer B's
   value 0x21 rows further. Returns the last row scroll value (the original's D1). 'start_row' the stage's first
   row in its low word (the original's D3). */
uint32_t row_scroll_deejay(uint32_t buffer, uint32_t last_x_address, uint32_t &start_row, uint32_t &p_count)
{
	const uint32_t slope = row_scroll_slope_now(last_x_address);
	const uint16_t first_row = row_scroll_first_row;
	uint32_t row = buffer + (int16_t)first_row;
	uint32_t value = 0xC00000u;
	cycles(118);
	rows_slope_on(row, value, slope, 0x17u);
	row = buffer + (int16_t)first_row;
	value = 0xC00000u;
	cycles(32);
	rows_slope_back(row, value, slope, 0x17u);
	scroll2_shift = row_value(value);
	cycles(32);
	rows_fill_back(row, row_value(value), 0xCFu);
	cycles(12);
	slope_skip(value, slope, 0x20u);
	layer_b_scroll_accum = value;
	cycles(32);
	set_low_word(p_count, 0xFFFFu);
	set_low_word(start_row, first_row);
	return value;
}
