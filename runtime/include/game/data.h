/**
 *    Name:        data.h
 *    Description: the ROM set's regions as the board has them, for the tools that run the original code
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    These regions are filled from the player's ROM set (game_rom_set_load) or from the assets extracted from it
 *    (game/assets.h). They are laid out as MAME's ROM_START( ssf2t ),
 *    init_cps2 and init_cps2_video leave them (src/mame/capcom/cps2.cpp, BSD-3-Clause): the program in the
 *    68000's byte order, and beside it the words the CPU fetches as instructions, deciphered with the set's
 *    key (cps2/crypt.h); the graphics ROMs four words a row and unshuffled by banks of 2 MB; the Z80's program
 *    and its banks; the QSound samples in the 68000's byte order.
 */
#ifndef GAME_DATA_H
#define GAME_DATA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GAME_PROGRAM_SIZE   0x400000     /* the 68000's address space for ROM, big endian (MAME's CODE_SIZE) */
#define GAME_PROGRAM_FILLED 0x380000     /* what the set's files fill of it: the rest reads 0 */
#define GAME_SOUND_SIZE     0x50000      /* the Z80's program and its banks (MAME's QSOUND_SIZE) */
#define GAME_GRAPHICS_SIZE  0x1000000    /* the tiles and the objects, 64-bit rows */
#define GAME_SAMPLES_SIZE   0x400000     /* the QSound chip's */
#define GAME_KEY_SIZE       0x14         /* the board's cipher key */
#define GAME_QSOUND_DSP_SIZE 0x2000      /* the QSound chip's own ROM (dl-1425.bin): its first 4K words */

/* The program as data: what the 68000 reads with its data and its program function codes alike, but for
   the instructions (game_opcodes) */
extern uint8_t game_program[GAME_PROGRAM_SIZE];
/* The program as the 68000 fetches it with the program function codes: its instructions and their
   operands, the reset vectors and every PC-relative read, deciphered where the key's range says
   (cps2/crypt.h) and the program's own bytes elsewhere */
extern uint8_t game_opcodes[GAME_PROGRAM_SIZE];
extern uint8_t game_sound[GAME_SOUND_SIZE];
extern uint8_t game_graphics[GAME_GRAPHICS_SIZE];
extern uint8_t game_samples[GAME_SAMPLES_SIZE];
extern uint8_t game_key[GAME_KEY_SIZE];
/* The QSound chip's ROM as MAME's qsound_hle has it: 16-bit words, little endian (its tables) */
extern uint8_t game_qsound_dsp[GAME_QSOUND_DSP_SIZE];

/* The ROM set at 'source' (a .zip, or a folder of the set's files or holding ssf2t.zip) into the regions
   above, laid out as the board has them, the program deciphered: NULL, or what is wrong with it. The QSound
   chip's ROM is a device's, which MAME keeps in qsound.zip (or qsound_hle.zip): it is looked for in the
   folder, in those .zip files in it, and in the folder that holds the set's .zip */
const char *game_rom_set_load(const char *source);

#ifdef __cplusplus
}
#endif

#endif
