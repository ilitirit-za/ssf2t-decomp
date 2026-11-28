/**
 *    Name:        crypt.h
 *    Description: the CPS2 board's cipher of the 68000's instructions
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    After MAME's src/mame/capcom/cps2crypt.cpp (Paul Leaman, Andreas Naive, Nicola Salmoria, Charles
 *    MacDonald; BSD-3-Clause) and cps2_state::init_cps2crypt. Andreas Naive broke the cipher.
 *
 *    The board deciphers what the 68000 fetches with the program function codes (its instructions and their
 *    extension words, the reset vectors, the PC-relative operands): each 16-bit word by two 4-round Feistel
 *    networks, the first over the word's address (its low 16 bits as a word number), whose result keys the
 *    second over the word. What it reads as data is the ROM as it is.
 */
#ifndef CPS2_CRYPT_H
#define CPS2_CRYPT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* What the board's key (20 bytes, the set's .key file) holds: the 64-bit master key and the range of the
   program the cipher covers, in bytes [lower, upper) */
typedef struct
{
	uint32_t master[2];
	uint32_t lower, upper;
} cps2_key;

void cps2_key_decode(const uint8_t key[20], cps2_key *decoded);

/* 'words' big-endian 16-bit words of 'program' into 'opcodes' as the 68000 fetches them: deciphered from
   the key's lower limit to its upper one (the word there too, as MAME has it), copied elsewhere */
void cps2_decrypt(const uint8_t *program, uint8_t *opcodes, uint32_t words, const cps2_key *key);

#ifdef __cplusplus
}
#endif

#endif
