/**
 *    Name:        board_io.h
 *    Description: what the window's modes read and write of the board between frames: the work RAM's values by
 *                 their 68000 addresses, and each player's controls as one word
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    The addresses are the decompiled program's names for them (src/ram.h); the window
 *    writes them only between frames, as the controls are, so the program sees each as if the board had it.
 */
#ifndef SSF2T_SDL2_BOARD_IO_H
#define SSF2T_SDL2_BOARD_IO_H
#include "cps2/machine.h"

#include <stdint.h>
#include <string.h>

/* the work RAM's globals the modes use */
#define RAM_SCENE                0xFF8000u    /* u16: the play scene's step (2 the play scene) */
#define RAM_SCENE_SUBSTEP        0xFF8004u    /* u16: 0 the choice, 4 the match */
#define RAM_CURR_GAMESTATE       0xFF8008u    /* u16: 0x0A while a round is fought */
#define RAM_SCENE_WORD_C         0xFF800Cu    /* u16 */
#define RAM_COINAGE_1            0xFF82AEu    /* u16 */
#define RAM_COINAGE_2            0xFF82B6u    /* u16 */
#define RAM_DIFFICULTY_SETTING   0xFF82D2u    /* u16: its low byte the setting, 0-7 */
#define RAM_DEMO_SOUND           0xFF82DDu    /* u8: cfg_demo_sound, the service menu's Demo Sound (1 on) */
#define RAM_FREE_PLAY            0xFF82DFu    /* u8 */
#define RAM_START_COST_LESS_1    0xFF82E0u    /* u8 */
#define RAM_DEMO_INPUT_MODE      0xFF82E6u    /* u8: the attract's demo fight */
#define RAM_PLAYERS_IN_PLAY      0xFF82F0u    /* u8: bit 0 player 1, bit 1 player 2 */
#define RAM_REGION8_OPTION       0xFF8342u    /* u8: the coinage setting (0x12 free play) */
#define RAM_SERVICE_MODE_ENABLE  0xFF8345u    /* u8: the service menu is up */
#define RAM_BOOT_PENDING         0xFF83B1u    /* u8: the boot's screens are not done */
#define RAM_TURBO                0xFF83A9u    /* u8: the speed setting (turbo_word's low byte), 0-4 */
#define RAM_STAGE_NUMBER         0xFF8C4Eu    /* u16: the stage the next match is fought on */
#define RAM_LADDER_INDEX         0xFF8C50u    /* u16 */
#define RAM_ROUND_TIMER_DIV      0xFF8DCFu    /* u8: frames to the clock's next second */
#define RAM_SCREEN_X             0xFF8ED4u    /* s16: the camera's left edge in the stage */
#define RAM_SCREEN_Y             0xFF8ED8u    /* s16: the camera's top edge */
#define RAM_LADDER               0xFFE18Au    /* u16 each: the ladder's stages (background) */
#define RAM_SELECT_STATE         0xFFE1CEu    /* u8: the select's step (linked_select_state): 2 choosing, 4 after */
#define RAM_SELECT_POST_STEP     0xFFE1CFu    /* u8: the step after the choice (2: the ladder walked) */
#define ROM_COINAGE_TABLE        0x008536u    /* u16 each: the coinage words, by the setting */
#define COINAGE_FREE_PLAY        0x12u

/* the players' records and their fields */
#define RAM_PLAYER(n)            (0xFF844Eu + 0x400u * (uint32_t)(n))
#define PLAYER_STATE_PHASE       0x002u       /* u8: 2 while the round is fought */
#define PLAYER_STATE             0x003u       /* u8: 0 standing, 2 crouching, 0x0E hit, 0x14 held */
#define PLAYER_X                 0x006u       /* s16: the position in the stage (the 16.8 longword's whole part) */
#define PLAYER_Y                 0x00Au       /* s16: the height above the floor */
#define PLAYER_FACING            0x012u       /* u8: 0 facing left */
#define PLAYER_ANIM_PTR          0x01Au       /* u32: the animation frame shown (in the program) */
#define PLAYER_HITBOX_PTR        0x034u       /* u32: the character's box lists (in the program) */
#define PLAYER_HITFREEZE         0x047u       /* u8: the hit stop's counter */
#define PLAYER_REACTION          0x055u       /* u8: the live hit reaction (6 or 8: a guarded hit) */
#define PLAYER_THROWABLE_BOX     0x06Cu       /* s16: the throwable box's half width */
#define PLAYER_THROWABLE_Y       0x06Eu       /* s16: its middle's height over the position */
#define PLAYER_LIFE              0x02Au       /* u16 */
#define PLAYER_LIFE_BACKUP       0x02Cu       /* u16 */
#define PLAYER_LIFE_HUD          0x1BCu       /* u16: the bar as drawn */
#define PLAYER_DISPLACED_X_USED  0x2A7u       /* u8: the throwable box's middle is PLAYER_DISPLACED_X away */
#define PLAYER_DISPLACED_X       0x2AAu       /* s16 */
#define PLAYER_SPECIAL_METER     0x2B4u       /* u8: the super meter, full at 0x30 */
#define PLAYER_SELECT_LOCKED     0x38Fu       /* u8: left the choice */
#define PLAYER_SELECT_CHOSEN     0x3B5u       /* u8: the character is chosen */

static inline uint8_t ram8(uint32_t address)
{
	return *cps2_work_ram_byte(address);
}

static inline void set_ram8(uint32_t address, uint8_t value)
{
	*cps2_work_ram_byte(address) = value;
}

static inline uint16_t ram16(uint32_t address)
{
	uint16_t value;

	memcpy(&value, cps2_work_ram_at(address, 2u), 2u);
	return value;
}

static inline void set_ram16(uint32_t address, uint16_t value)
{
	memcpy(cps2_work_ram_at(address, 2u), &value, 2u);
}

static inline void set_ram32(uint32_t address, uint32_t value)
{
	memcpy(cps2_work_ram_at(address, 4u), &value, 4u);
}

static inline uint32_t ram32(uint32_t address)
{
	uint32_t value;

	memcpy(&value, cps2_work_ram_at(address, 4u), 4u);
	return value;
}

/* The screen as the game's own fade out of all the palette pages leaves it (system/worker_palettes.cpp's
   fade_out_all), for a scene entered by the window's own jump rather than the game's way there, the select's
   fade in among them: every colour's brightness 0, every page's rows marked at the end of their fade (four masks
   of 32 rows, two of 8), palette_rows_changed their sum, worker_done set, the layer control's six low bits clear.
   Without it the select entered from a fight fades in from the fight's bright palette and stops dark. */
static inline void screen_faded_out(void)
{
	for (uint32_t at = 0; at < 6u * 0x400u; at += 2u)
		cps2_board.gfx_ram[at] &= 0x0Fu;    /* (palette RAM, 0x900000: big-endian words, brightness the top nibble) */
	for (uint32_t page = 0; page < 6u; page++)
		set_ram32(0xFFE14Eu + 4u * page, page < 4u ? 0xFFFFFFFFu : 0x000000FFu);
	set_ram32(0xFFE14Au, 0x1FAu);    /* palette_rows_changed */
	set_ram16(0xFFE166u, 1u);        /* worker_done */
	set_ram16(0xFF804Eu, (uint16_t)(ram16(0xFF804Eu) & ~0x3Fu));    /* cps_layer_ctrl */
}

/* A player's controls as one word, pressed bits set */
enum
{
	PAD_RIGHT = 0x001, PAD_LEFT = 0x002, PAD_DOWN = 0x004, PAD_UP = 0x008,
	PAD_LP = 0x010, PAD_MP = 0x020, PAD_HP = 0x040, PAD_LK = 0x080, PAD_MK = 0x100, PAD_HK = 0x200,
	PAD_START = 0x400, PAD_COIN = 0x800,
	PAD_STICK = 0x00F, PAD_BUTTONS = 0x3F0
};

/* The player's controls as the board's inputs have them now */
uint16_t pad_read(int player);
/* The player's controls into the board's inputs (the others' kept) */
void pad_write(int player, uint16_t pad);
#endif
