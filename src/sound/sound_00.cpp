/**
 *    Name:        sound_00.cpp
 *    Description: the sound program's functions, part 00 (in the order of their Z80 addresses)
 *    Version:     0.1.0
 *    Created:     09-11-2026
 *    Modified:    14-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the Z80 sound program, decompiled into C++.
 */
#include "sound.h"

void sound_reset(void)
{
	uint8_t b = 0;
	uint16_t hl = 0;

	z80_block(52, 7);
	interrupts_off();
	sound_handshake = 0x77u;
	z80_block(41, 5);
	ticks_run = 0u;
	ticks = 0u;
	interrupts_on();
	b = 4u;
	for (;;)
	{
		z80_block(57, 6);
		z80_write8(SOUND_BANK_SELECT, 0x80u);
		hl = ticks_run_ADDRESS;
		if (ticks == ticks_run)
		{
			z80_cycles(5);
			continue;
		}
		z80_block(19, 2);
		ticks_run++;
		b--;
		if (b == 0u)
			break;
		z80_cycles(5);
	}
	z80_block(7, 1);
	b = 4u;
	for (;;)
	{
		z80_block(57, 6);
		z80_write8(SOUND_BANK_SELECT, 0u);
		hl = ticks_run_ADDRESS;
		if (ticks == ticks_run)
		{
			z80_cycles(5);
			continue;
		}
		z80_block(19, 2);
		ticks_run++;
		b--;
		if (b == 0u)
			break;
		z80_cycles(5);
	}
	z80_block(97, 10);
	z80_write8(SOUND_BANK_SELECT, 0x80u);
	interrupts_off();
	multiplicand_low = 0u;
	move_block(multiplicand_low_ADDRESS, multiplicand_high_ADDRESS, 0xFFFu, 1u);
	qsound_init();
	z80_block(192, 22);
	hl = z80_read8(SOUND_SCALE_SETTING) * 2u + 0x25C3u;
	volume_scale = SOUND_ROM16(hl);
	hl = z80_read8(SOUND_VOLUME_SETTING) * 2u + 0x25C3u;
	base_volume = SOUND_ROM16(hl);
	do
	{
		z80_block(30, 3);
	} while (sound_handshake != 0xFFu);
	z80_block(4, 1);
	interrupts_on_after_block();
}

void sound_interrupt(void)
{
	uint8_t a = 0;

	z80_block(63, 8);
	interrupts_off();
	ticks++;
	if (game_ready != 0x88u)
	{
		z80_block(22, 4);
		interrupts_on();
		return;
	}
	z80_block(27, 3);
	if ((uint8_t)(command_waiting + 1u) != 0u)
	{
		z80_block(125, 14);
		a = command_head;
		command_head = a + 0x10u;
		move_block(0xC000u, (uint16_t)(a - 0xF00u), 0x10u, 1u);
		command_waiting = 0xFFu;
	}
	z80_block(26, 2);
	stereo = stereo_setting;
	z80_block(22, 4);
	interrupts_on();
}

void sound_main_loop(void)
{
	uint16_t hl = 0;

	do
	{
		z80_block(40, 4);
		hl = ticks_run_ADDRESS;
	} while (ticks == ticks_run);
	sound_tick(hl);
}

void sound_tick(uint16_t hl)
{
	uint32_t carry = 0;
	uint8_t a = 0, active = 0, b = 0, delay = 0, pan = 0;
	uint16_t de = 0, hl_2 = 0, track = 0;
	uint8_t saved_b = 0;
	uint8_t delay_2 = 0;

	z80_block(28, 2);
	ticks_run++;
	run_command();
	z80_block(30, 3);
	if ((ticks_run & 3u) != 0u)
		return;
	z80_block(21, 3);
	track = TRACK_ADDRESS(0);
	b = 0x10u;
	for (;;)
	{
		z80_block(123, 15);
		saved_b = b;
		a = 0x10u - b;
		voice = a;
		a = ((uint32_t)a << 1) | (a >> 7);
		a = ((uint32_t)a << 1) | (a >> 7);
		voice_registers = ((uint32_t)a << 1) | (a >> 7);
		running_music = 0u;
		voice_taken = 0u;
		if (TRACK(track)->active != 0u)
		{
			z80_block(30, 4);
			delay = TRACK(track)->delay;
			if (delay == 0u)
			{
				z80_cycles(5);
				z80_block(71, 6);
				tempo = TRACK(track)->track_tempo;
				run_track(track);
				z80_block(20, 2);
				voice_taken = 0xFFu;
			}
			else
			{
				z80_block(33, 3);
				delay_2 = TRACK(track)->delay;
				TRACK(track)->delay = delay_2 - 1u;
				if (delay_2 == 1u)
				{
					z80_block(17, 1);
					silence_voice(delay);
					z80_block(36, 3);
					pan = TRACK(track)->pan;
					set_pan_reported(pan);
					z80_block(10, 1);
					z80_block(20, 2);
					voice_taken = 0xFFu;
				}
			}
		}
		z80_block(58, 7);
		track += 0x400u;
		active = TRACK(track)->active;
		if (active != 0u)
		{
			z80_block(93, 7);
			running_music = active;
			tempo = music_tempo + music_tempo_shift;
			run_track(track);
		}
		z80_block(43, 5);
		track -= 0x3C0u;
		b = saved_b - 1u;
		if (b == 0u)
			break;
		z80_cycles(5);
	}
	z80_block(17, 1);
	run_adpcm_voices();
	z80_block(27, 3);
	a = fade;
	if (a != 0u)
	{
		z80_block(86, 10);
		b = a;
		carry = a >> 7;
		a = 0xFFu + carry;
		hl_2 = fade_level;
		de = fade_step;
		carry = (uint16_t)(hl_2 + de) < hl_2;
		hl_2 += de;
		if ((uint8_t)(a + carry) == 0u)
		{
			z80_block(34, 4);
			fade = b & ~1u;
			hl_2 = 0u;
		}
		z80_block(16, 1);
		fade_level = hl_2;
	}
	z80_block(27, 3);
	a = music_fade;
	if (a == 0u)
		return;
	z80_block(86, 10);
	b = a;
	carry = a >> 7;
	a = 0xFFu + carry;
	hl_2 = music_fade_level;
	de = music_fade_step;
	carry = (uint16_t)(hl_2 + de) < hl_2;
	hl_2 += de;
	if ((uint8_t)(a + carry) == 0u)
	{
		z80_block(34, 4);
		music_fade = b & ~1u;
		hl_2 = 0u;
	}
	z80_block(26, 2);
	music_fade_level = hl_2;
}

void run_command(void)
{
	uint32_t carry = 0;
	uint8_t a = 0, active = 0, b = 0, c = 0, code_low = 0, pan = 0, start_pan = 0, value = 0, voice_number = 0;
	uint16_t adpcm = 0, adpcm_voice = 0, bc = 0, command = 0, de = 0, effect_track = 0, hl = 0, iy = 0, track = 0, track_2 = 0;
	uint8_t stack = 0, saved_a = 0, saved_b = 0, saved_a_2 = 0, stack_10004 = 0, saved_b_2 = 0;
	uint16_t stack_2 = 0, stack_4 = 0, saved_adpcm = 0, stack_8 = 0, saved_track = 0;
	uint8_t t1 = 0, t2 = 0, t3 = 0, t4 = 0, t6 = 0, t7 = 0, start_pan_swing = 0, t8 = 0, start_pan_swing_2 = 0, t9 = 0, start_pan_swing_3 = 0, t10 = 0, start_pan_swing_4 = 0, t11 = 0;
	uint16_t t5 = 0;
	uint32_t jump_target = 0, jump_target_2 = 0;

	z80_block(35, 4);
	a = command_tail;
	if (a == command_head)
	{
		z80_cycles(6);
		return;
	}
	z80_block(130, 15);
	command_tail = a + 0x10u;
	z80_write8(SOUND_BANK_SELECT, 0x80u);
	stack_2 = a - 0xF00u;
	command = stack_2;
	if ((uint8_t)(COMMAND(command)->code_high + 1u) == 0u)
	{
		z80_block(31, 4);
		code_low = COMMAND(command)->code_low;
		if (code_low >= 0xCu)
		{
			z80_cycles(6);
			return;
		}
		z80_block(68, 11);
		hl = (uint8_t)((uint32_t)code_low << 1) + control_commands_ADDRESS;
		jump_target = SOUND_ROM16(hl);
		switch (jump_target)
		{
		case 0x0007FFu:
			z80_block(83, 9);
			fade = 0u;
			unk_F200 = 0u;
			move_block(TRACK_ADDRESS(0), 0xF201u, 0x85Fu, 1u);
			silence_all();
			return;
		case 0x000813u:
			z80_block(51, 6);
			running_music = 0u;
			voice_taken = 0u;
			track_2 = TRACK_ADDRESS(0);
			a = 0x10u;
			do
			{
				z80_block(97, 13);
				stack = a;
				a = 0x10u - a;
				voice = a;
				a = ((uint32_t)a << 1) | (a >> 7);
				a = ((uint32_t)a << 1) | (a >> 7);
				voice_registers = ((uint32_t)a << 1) | (a >> 7);
				if (TRACK(track_2)->active != 0u)
				{
					z80_cycles(7);
					stop_effect_track(track_2);
				}
				z80_block(49, 6);
				track_2 += 0x40u;
				t1 = stack;
				a = t1 - 1u;
			} while (t1 != 1u);
			z80_block(10, 1);
			return;
		case 0x000840u:
			z80_block(73, 7);
			running_music = 0u;
			voice_taken = 0u;
			bc = 0x4000u | COMMAND(command)->value;
			hl = multiply_bytes(bc);
			z80_block(123, 16);
			effect_track = TRACK_ADDRESS(0) + hl;
			a = COMMAND(command)->value;
			voice = a;
			a = ((uint32_t)a << 1) | (a >> 7);
			a = ((uint32_t)a << 1) | (a >> 7);
			voice_registers = ((uint32_t)a << 1) | (a >> 7);
			if (TRACK(effect_track)->active != 0u)
			{
				stop_effect_track(effect_track);
				return;
			}
			z80_block(10, 1);
			return;
		case 0x00086Au:
			z80_block(66, 7);
			unk_FA00 = 0u;
			move_block(ADPCM_VOICE_ADDRESS(0), 0xFA01u, 0x5Fu, 1u);
			silence_adpcm_voices();
			return;
		case 0x00087Au:
			z80_block(43, 4);
			bc = 0x2000u | COMMAND(command)->value;
			hl = multiply_bytes(bc);
			z80_block(100, 12);
			hl -= 0x600u;
			z80_write8(hl, 0u);
			move_block(hl, (uint16_t)(hl + 1u), 0x1Fu, 1u);
			value = COMMAND(command)->value;
			silence_voice(value);
			return;
		case 0x000896u:
			z80_block(21, 3);
			track_2 = TRACK_ADDRESS(16);
			a = 0x10u;
			do
			{
				z80_block(72, 9);
				stack = a;
				voice = 0x10u - a;
				if (TRACK(track_2)->active != 0u)
				{
					z80_block(92, 11);
					TRACK(track_2)->active = 0u;
					stack_4 = track_2;
					if (z80_read8((uint16_t)(track_2 - 0x3E0u)) == 0u)
					{
						z80_block(30, 2);
						voice_number = voice;
						silence_voice(voice_number);
					}
					z80_block(14, 2);
					track_2 = stack_4;
				}
				z80_block(49, 6);
				track_2 += 0x40u;
				t2 = stack;
				a = t2 - 1u;
			} while (t2 != 1u);
			z80_block(10, 1);
			return;
		case 0x0008D0u:
			z80_block(51, 7);
			de = ((uint32_t)COMMAND(command)->value_high << 8) | COMMAND(command)->value;
			if ((uint8_t)((de >> 8) | de) == 0u)
			{
				z80_cycles(6);
				return;
			}
			z80_block(27, 3);
			a = music_fade;
			if (a == 0u)
			{
				z80_block(26, 2);
				music_fade_level = 0u;
				z80_block(50, 5);
				music_fade = 1u;
				music_fade_step = de;
				return;
			}
			z80_block(12, 2);
			if (a == 1u)
			{
				z80_cycles(6);
				return;
			}
			z80_block(10, 1);
			z80_block(50, 5);
			music_fade = 1u;
			music_fade_step = de;
			return;
		case 0x0008F6u:
			z80_block(51, 7);
			de = ((uint32_t)COMMAND(command)->value_high << 8) | COMMAND(command)->value;
			if ((uint8_t)((de >> 8) | de) == 0u)
			{
				z80_cycles(6);
				return;
			}
			z80_block(27, 3);
			a = music_fade;
			if (a == 0u)
			{
				z80_block(26, 2);
				music_fade_level = 0xFFFFu;
				z80_block(75, 8);
				music_fade = 0xFFu;
				music_fade_step = 0u - de;
				return;
			}
			z80_block(12, 2);
			if (a == 0xFFu)
			{
				z80_cycles(6);
				return;
			}
			z80_block(10, 1);
			z80_block(75, 8);
			music_fade = 0xFFu;
			music_fade_step = 0u - de;
			return;
		case 0x000921u:
			z80_block(53, 5);
			hl = COMMAND(command)->value;
			de = 0x369u;
			multiply_words(&de, &hl);
			z80_block(41, 5);
			hl = ((uint32_t)(uint8_t)hl << 8) | (de >> 8);
			t3 = COMMAND(command)->value_high + 1u;
			COMMAND(command)->value_high = t3;
			if (t3 == 0u)
			{
				z80_block(33, 5);
				hl = 0u - hl;
			}
			z80_block(26, 2);
			music_tempo_shift = hl;
			return;
		case 0x00093Fu:
			z80_block(123, 22);
			hl = (uint32_t)COMMAND(command)->value << 8;
			carry = (hl >> 8) & 1u;
			hl = (uint32_t)((hl >> 8) >> 1) << 8;
			hl |= (uint8_t)(((uint8_t)hl >> 1) | (carry << 7));
			carry = (hl >> 8) & 1u;
			hl = (hl & 0xFFu) | ((uint32_t)((hl >> 8) >> 1) << 8);
			hl = IN_PAGE(hl, (uint8_t)(((uint8_t)hl >> 1) | (carry << 7)));
			carry = (hl >> 8) & 1u;
			hl = (hl & 0xFFu) | ((uint32_t)((hl >> 8) >> 1) << 8);
			hl = IN_PAGE(hl, (uint8_t)(((uint8_t)hl >> 1) | (carry << 7)));
			carry = (hl >> 8) & 1u;
			hl = (hl & 0xFFu) | ((uint32_t)((hl >> 8) >> 1) << 8);
			hl = IN_PAGE(hl, (uint8_t)(((uint8_t)hl >> 1) | (carry << 7)));
			t4 = COMMAND(command)->value_high + 1u;
			COMMAND(command)->value_high = t4;
			if (t4 == 0u)
			{
				z80_block(33, 5);
				hl = 0u - hl;
			}
			z80_block(26, 2);
			music_pitch_shift = hl;
			return;
		case 0x000965u:
			z80_block(30, 3);
			report_pan = 0xFFu;
			return;
		case 0x00096Bu:
			z80_block(27, 3);
			report_pan = 0u;
			return;
		case 0x000970u:
			z80_block(51, 7);
			de = ((uint32_t)COMMAND(command)->value_high << 8) | COMMAND(command)->value;
			if ((uint8_t)((de >> 8) | de) == 0u)
			{
				z80_cycles(6);
				return;
			}
			z80_block(27, 3);
			a = fade;
			if (a == 0u)
			{
				z80_block(26, 2);
				fade_level = 0u;
				z80_block(50, 5);
				fade = 1u;
				fade_step = de;
				return;
			}
			z80_block(12, 2);
			if (a == 1u)
			{
				z80_cycles(6);
				return;
			}
			z80_block(10, 1);
			z80_block(50, 5);
			fade = 1u;
			fade_step = de;
			return;
		case 0x000996u:
			z80_block(51, 7);
			de = ((uint32_t)COMMAND(command)->value_high << 8) | COMMAND(command)->value;
			if ((uint8_t)((de >> 8) | de) == 0u)
			{
				z80_cycles(6);
				return;
			}
			z80_block(27, 3);
			a = fade;
			if (a == 0u)
			{
				z80_block(26, 2);
				fade_level = 0xFFFFu;
				z80_block(75, 8);
				fade = 0xFFu;
				fade_step = 0u - de;
				return;
			}
			z80_block(12, 2);
			if (a == 0xFFu)
			{
				z80_cycles(6);
				return;
			}
			z80_block(10, 1);
			z80_block(75, 8);
			fade = 0xFFu;
			fade_step = 0u - de;
			return;
		}
	}
	else
	{
		z80_block(68, 8);
		de = ((uint32_t)z80_read8(SOUND_COUNT_HIGH) << 8) | z80_read8(SOUND_COUNT_LOW);
		hl = ((uint32_t)COMMAND(command)->code_high << 8) | COMMAND(command)->code_low;
		for (;;)
		{
			z80_block(26, 4);
			t5 = hl;
			hl = t5 - de;
			if (t5 < de)
				break;
			z80_cycles(5);
		}
		z80_block(106, 14);
		hl = (hl + de) * 2u * 2u - 0x6FFAu;
		b = z80_read8(hl);
		hl = ((uint32_t)z80_read8((uint16_t)(hl + 1u)) << 8) | z80_read8((uint16_t)(hl + 2u));
		if (b != 0u)
			z80_cycles(5);
		else
		{
			z80_block(13, 3);
			if ((uint8_t)((hl >> 8) | hl) == 0u)
			{
				z80_cycles(6);
				return;
			}
		}
		z80_block(50, 4);
		sound_bank = b;
		sound_header = hl;
		bc = (uint32_t)b << 8;
		read_sound_byte(&bc, &hl, &a);
		b = (uint8_t)(bc >> 8);
		z80_block(14, 2);
		if (a == 0u)
		{
			z80_block(153, 12);
			saved_b = b;
			stack_4 = hl;
			music_tempo = 0u;
			music_transpose = 0u;
			music_fade = 0u;
			music_tempo_shift = 0u;
			music_pitch_shift = 0u;
			hl = base_volume;
			de = 0xFFFEu;
			multiply_words(&de, &hl);
			z80_block(57, 6);
			music_volume = hl;
			hl = stack_4;
			b = saved_b;
			track_2 = TRACK_ADDRESS(16);
			a = 0x10u;
			do
			{
				z80_block(56, 6);
				stack = a;
				c = a;
				voice = 0x10u - c;
				bc = (uint32_t)b << 8;
				read_sound_byte(&bc, &hl, &a);
				b = (uint8_t)(bc >> 8);
				z80_block(28, 2);
				saved_a = a;
				bc = (uint32_t)b << 8;
				read_sound_byte(&bc, &hl, &a);
				b = (uint8_t)(bc >> 8);
				z80_block(58, 8);
				de = a | ((uint32_t)saved_a << 8);
				stack_4 = hl;
				saved_b_2 = b;
				if ((uint8_t)((de >> 8) | de) != 0u)
				{
					z80_block(295, 32);
					stack_8 = de;
					saved_track = track_2;
					track = saved_track;
					TRACK(track)->position &= 0xFF00u;
					move_block(track, (uint16_t)(track + 1u), 0x3Fu, 1u);
					de = stack_8;
					TRACK(track_2)->active = 0xFFu;
					hl = sound_header;
					carry = (uint16_t)(hl + de) < hl;
					hl += de;
					TRACK(track_2)->position_bank = sound_bank + carry;
					TRACK(track_2)->position = hl;
					TRACK(track_2)->sample = (TRACK(track_2)->sample & 0xFFu) | 0xFF00u;
					TRACK(track_2)->vibrato_flags = 1u;
					TRACK(track_2)->envelope_phase = 5u;
					TRACK(track_2)->pan = 0x10u;
					z80_block(73, 9);
					stack_8 = track_2;
					if (z80_read8((uint16_t)(track_2 - 0x3E0u)) == 0u)
					{
						z80_block(30, 2);
						voice_number = voice;
						silence_voice(voice_number);
						z80_block(24, 2);
						pan = 0x10u;
						set_pan(pan);
					}
					z80_block(14, 2);
					track_2 = stack_8;
				}
				else
				{
					z80_block(52, 6);
					active = TRACK(track_2)->active;
					TRACK(track_2)->active = 0u;
					if (active != 0u)
					{
						z80_block(73, 9);
						stack_8 = track_2;
						if (z80_read8((uint16_t)(track_2 - 0x3E0u)) == 0u)
						{
							z80_block(30, 2);
							voice_number = voice;
							silence_voice(voice_number);
							z80_block(24, 2);
							pan = 0x10u;
							set_pan(pan);
						}
						z80_block(14, 2);
						track_2 = stack_8;
					}
					else
						z80_block(10, 1);
				}
				z80_block(69, 8);
				b = saved_b_2;
				hl = stack_4;
				track_2 += 0x40u;
				t6 = stack;
				a = t6 - 1u;
			} while (t6 != 1u);
			z80_block(10, 1);
			return;
		}
		z80_block(17, 2);
		if (a < 0x80u)
		{
			z80_block(34, 4);
			sound_priority = a;
			track_2 = TRACK_ADDRESS(0);
			a = 0x10u;
			do
			{
				z80_block(56, 6);
				stack = a;
				c = a;
				voice = 0x10u - c;
				bc = (uint32_t)b << 8;
				read_sound_byte(&bc, &hl, &a);
				b = (uint8_t)(bc >> 8);
				z80_block(28, 2);
				saved_a = a;
				bc = (uint32_t)b << 8;
				read_sound_byte(&bc, &hl, &a);
				b = (uint8_t)(bc >> 8);
				z80_block(32, 5);
				de = a;
				a = saved_a;
				de |= (uint32_t)a << 8;
				if ((uint8_t)(a | de) != 0u)
				{
					z80_block(42, 4);
					if (TRACK(track_2)->priority <= sound_priority)
					{
						z80_block(347, 36);
						stack_4 = hl;
						saved_b_2 = b;
						stack_8 = de;
						saved_track = track_2;
						track = saved_track;
						TRACK(track)->position &= 0xFF00u;
						move_block(track, (uint16_t)(track + 1u), 0x3Fu, 1u);
						de = stack_8;
						TRACK(track_2)->active = 0xFFu;
						hl = sound_header;
						carry = (uint16_t)(hl + de) < hl;
						hl += de;
						TRACK(track_2)->position_bank = sound_bank + carry;
						TRACK(track_2)->position = hl;
						TRACK(track_2)->priority = sound_priority;
						TRACK(track_2)->sample = (TRACK(track_2)->sample & 0xFFu) | 0xFF00u;
						TRACK(track_2)->vibrato_flags = 1u;
						TRACK(track_2)->envelope_phase = 5u;
						track_2 = start_track_pan(track_2, command);
						z80_block(30, 2);
						voice_number = voice;
						silence_voice(voice_number);
						z80_block(36, 3);
						pan = TRACK(track_2)->pan;
						set_pan_reported(pan);
						z80_block(20, 2);
						b = saved_b_2;
						hl = stack_4;
					}
				}
				z80_block(49, 6);
				track_2 += 0x40u;
				t7 = stack;
				a = t7 - 1u;
			} while (t7 != 1u);
			z80_block(10, 1);
			return;
		}
		z80_block(37, 3);
		sound_priority = a & 0x7Fu;
		bc = (uint32_t)b << 8;
		read_sound_byte(&bc, &hl, &a);
		b = (uint8_t)(bc >> 8);
		z80_block(124, 18);
		c = a;
		voice = a & 3u;
		a = (c >> 1) | ((uint32_t)c << 7);
		a = (a >> 1) | ((uint32_t)a << 7);
		adpcm = ADPCM_VOICE_ADDRESS(0) + (((a >> 1) | ((uint32_t)a << 7)) & 0x60u);
		if (sound_priority < ADPCM_VOICE(adpcm)->adpcm_priority)
		{
			z80_cycles(6);
			return;
		}
		z80_block(39, 4);
		stack = c & 0x80u;
		bc = (uint32_t)b << 8;
		read_sound_byte(&bc, &hl, &a);
		b = (uint8_t)(bc >> 8);
		z80_block(28, 2);
		saved_a = a;
		bc = (uint32_t)b << 8;
		read_sound_byte(&bc, &hl, &a);
		z80_block(840, 100);
		saved_a_2 = a;
		stack_10004 = saved_a;
		saved_adpcm = adpcm;
		adpcm_voice = saved_adpcm;
		ADPCM_VOICE(adpcm_voice)->starting = 0u;
		move_block(adpcm_voice, (uint16_t)(adpcm_voice + 1u), 0x1Fu, 1u);
		ADPCM_VOICE(adpcm)->starting = 0xFFu;
		ADPCM_VOICE(adpcm)->repeat = stack;
		ADPCM_VOICE(adpcm)->adpcm_priority = sound_priority;
		stack_2 = command;
		stack_4 = saved_a_2 * 2u * 2u * 2u - 0x8000u;
		iy = stack_4;
		z80_write8(SOUND_BANK_SELECT, 0x80u);
		ADPCM_VOICE(adpcm)->bank = z80_read8(iy);
		de = z80_read16((uint16_t)(iy + 2u));
		ADPCM_VOICE(adpcm)->start = de;
		hl = z80_read16((uint16_t)(iy + 4u));
		ADPCM_VOICE(adpcm)->end = hl;
		hl -= de;
		ADPCM_VOICE(adpcm)->length = hl;
		ADPCM_VOICE(adpcm)->remaining = hl;
		command = stack_2;
		hl = stack_10004 * 2u + 0x24C3u;
		ADPCM_VOICE(adpcm)->adpcm_volume = SOUND_ROM16(hl);
		a = (COMMAND(command)->start_pan_move & 7u) + 1u;
		ADPCM_VOICE(adpcm)->adpcm_pan_move = a;
		hl = (uint8_t)((a - 1u) << 1) + adpcm_pan_starts_ADDRESS;
		jump_target_2 = SOUND_ROM16(hl);
		switch (jump_target_2)
		{
		case 0x000605u:
			z80_block(52, 6);
			ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
			a = COMMAND(command)->start_pan;
			if (a < 0x21u)
				z80_cycles(5);
			else
			{
				z80_block(7, 1);
				a = 0x20u;
			}
			z80_block(29, 3);
			ADPCM_VOICE(adpcm)->adpcm_pan = a;
			return;
		case 0x000616u:
			z80_block(74, 8);
			de = ((uint32_t)COMMAND(command)->start_pan_step_high << 8) | COMMAND(command)->start_pan_step_low;
			a = COMMAND(command)->start_pan;
			if (a < 0x11u)
			{
				z80_block(86, 9);
				ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
				ADPCM_VOICE(adpcm)->adpcm_pan = a;
				ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
				return;
			}
			z80_block(17, 2);
			if (a >= 0x21u)
			{
				z80_block(7, 1);
				a = 0x20u;
			}
			z80_block(33, 5);
			de = 0u - de;
			z80_block(86, 9);
			ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
			ADPCM_VOICE(adpcm)->adpcm_pan = a;
			ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
			return;
		case 0x000640u:
			z80_block(78, 9);
			de = ((uint32_t)COMMAND(command)->start_pan_step_high << 8) | COMMAND(command)->start_pan_step_low;
			b = COMMAND(command)->start_pan;
			a = b;
			if (a < 0x11u)
			{
				z80_block(36, 4);
				a += COMMAND(command)->start_pan_swing;
				if (a >= 0x21u)
				{
					z80_block(7, 1);
					a = 0x20u;
				}
				z80_block(143, 15);
				ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
				ADPCM_VOICE(adpcm)->adpcm_pan = b;
				ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
				ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
				ADPCM_VOICE(adpcm)->adpcm_pan_swing = COMMAND(command)->start_pan_swing;
				return;
			}
			z80_block(17, 2);
			if (a >= 0x21u)
			{
				z80_block(11, 2);
				a = 0x20u;
				b = 0x20u;
			}
			z80_block(62, 8);
			de = 0u - de;
			start_pan_swing = COMMAND(command)->start_pan_swing;
			t8 = a;
			a = t8 - start_pan_swing;
			if (start_pan_swing <= t8)
			{
				z80_block(143, 15);
				ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
				ADPCM_VOICE(adpcm)->adpcm_pan = b;
				ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
				ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
				ADPCM_VOICE(adpcm)->adpcm_pan_swing = COMMAND(command)->start_pan_swing;
				return;
			}
			z80_block(14, 2);
			a = 0u;
			z80_block(143, 15);
			ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
			ADPCM_VOICE(adpcm)->adpcm_pan = b;
			ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
			ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
			ADPCM_VOICE(adpcm)->adpcm_pan_swing = COMMAND(command)->start_pan_swing;
			return;
		case 0x000689u:
			z80_block(97, 11);
			de = ((uint32_t)COMMAND(command)->start_pan_step_high << 8) | COMMAND(command)->start_pan_step_low;
			start_pan = COMMAND(command)->start_pan;
			a = start_pan + COMMAND(command)->start_pan_swing;
			if (a >= 0x21u)
			{
				z80_block(7, 1);
				a = 0x20u;
			}
			z80_block(105, 11);
			ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
			ADPCM_VOICE(adpcm)->adpcm_pan = start_pan;
			ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
			ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
			return;
		case 0x0006AEu:
			z80_block(78, 9);
			de = ((uint32_t)COMMAND(command)->start_pan_step_high << 8) | COMMAND(command)->start_pan_step_low;
			b = COMMAND(command)->start_pan;
			a = b;
			if (a >= 0x21u)
			{
				z80_block(11, 2);
				a = 0x20u;
				b = 0x20u;
			}
			z80_block(62, 8);
			de = 0u - de;
			start_pan_swing_2 = COMMAND(command)->start_pan_swing;
			t9 = a;
			a = t9 - start_pan_swing_2;
			if (t9 < start_pan_swing_2)
			{
				z80_block(4, 1);
				a = 0u;
			}
			z80_block(105, 11);
			ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
			ADPCM_VOICE(adpcm)->adpcm_pan = b;
			ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
			ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
			return;
		case 0x0006DFu:
			z80_block(97, 11);
			de = ((uint32_t)COMMAND(command)->start_pan_step_high << 8) | COMMAND(command)->start_pan_step_low;
			start_pan = COMMAND(command)->start_pan;
			a = start_pan + COMMAND(command)->start_pan_swing;
			if (a >= 0x21u)
			{
				z80_block(7, 1);
				a = 0x20u;
			}
			z80_block(181, 19);
			ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
			ADPCM_VOICE(adpcm)->adpcm_pan = start_pan;
			ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
			ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
			hl = ((uint32_t)COMMAND(command)->start_pan_return_high << 8) | COMMAND(command)->start_pan_return_low;
			ADPCM_VOICE(adpcm)->adpcm_pan_return_step = hl;
			return;
		case 0x000710u:
			z80_block(78, 9);
			de = ((uint32_t)COMMAND(command)->start_pan_step_high << 8) | COMMAND(command)->start_pan_step_low;
			b = COMMAND(command)->start_pan;
			a = b;
			if (a >= 0x21u)
			{
				z80_block(11, 2);
				a = 0x20u;
				b = 0x20u;
			}
			z80_block(62, 8);
			de = 0u - de;
			start_pan_swing_3 = COMMAND(command)->start_pan_swing;
			t10 = a;
			a = t10 - start_pan_swing_3;
			if (t10 < start_pan_swing_3)
			{
				z80_block(4, 1);
				a = 0u;
			}
			z80_block(210, 23);
			ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
			ADPCM_VOICE(adpcm)->adpcm_pan = b;
			ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
			ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
			hl = 0u - (((uint32_t)COMMAND(command)->start_pan_return_high << 8) | COMMAND(command)->start_pan_return_low);
			ADPCM_VOICE(adpcm)->adpcm_pan_return_step = hl;
			return;
		case 0x000753u:
			z80_block(97, 11);
			de = ((uint32_t)COMMAND(command)->start_pan_step_high << 8) | COMMAND(command)->start_pan_step_low;
			start_pan = COMMAND(command)->start_pan;
			a = start_pan + COMMAND(command)->start_pan_swing;
			if (a >= 0x21u)
			{
				z80_block(7, 1);
				a = 0x20u;
			}
			z80_block(164, 18);
			ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
			ADPCM_VOICE(adpcm)->adpcm_pan = start_pan;
			ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
			ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
			stack_2 = adpcm;
			hl = stack_2;
			b = 0u;
			c = 0x20u;
			if ((uint8_t)(voice + 1u) == 3u)
			{
				z80_block(10, 1);
				b = 0xFFu;
				c = 0xC0u;
			}
			z80_block(52, 6);
			adpcm += ((uint32_t)b << 8) | c;
			if (sound_priority < ADPCM_VOICE(adpcm)->adpcm_priority)
			{
				z80_cycles(6);
				return;
			}
			z80_block(129, 15);
			stack_2 = adpcm;
			move_block(hl, stack_2, 0x20u, 1u);
			de = ((uint32_t)COMMAND(command)->start_pan_step_high << 8) | COMMAND(command)->start_pan_step_low;
			b = COMMAND(command)->start_pan;
			a = b;
			if (a >= 0x21u)
			{
				z80_block(11, 2);
				a = 0x20u;
				b = 0x20u;
			}
			z80_block(62, 8);
			de = 0u - de;
			start_pan_swing_4 = COMMAND(command)->start_pan_swing;
			t11 = a;
			a = t11 - start_pan_swing_4;
			if (t11 < start_pan_swing_4)
			{
				z80_block(4, 1);
				a = 0u;
			}
			z80_block(124, 13);
			ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
			ADPCM_VOICE(adpcm)->adpcm_pan = b;
			ADPCM_VOICE(adpcm)->adpcm_pan_fraction = 0u;
			ADPCM_VOICE(adpcm)->adpcm_pan_step = de;
			ADPCM_VOICE(adpcm)->adpcm_delay = 4u;
			return;
		}
	}
}

uint16_t start_track_pan(uint16_t track, uint16_t command)
{
	uint8_t a = 0, b = 0, bc = 0, d = 0, e = 0, start_pan = 0, start_pan_step_high = 0, start_pan_step_low = 0;
	uint16_t hl = 0;
	uint16_t saved_track = 0, saved_track_2 = 0;
	uint8_t start_pan_swing = 0, t1 = 0, start_pan_swing_2 = 0, t2 = 0, start_pan_swing_3 = 0, t3 = 0, start_pan_swing_4 = 0, t4 = 0;
	uint32_t jump_target = 0;

	z80_block(121, 18);
	a = (COMMAND(command)->start_pan_move & 7u) + 1u;
	TRACK(track)->pan_move = a;
	hl = (uint8_t)((a - 1u) << 1) + track_pan_starts_ADDRESS;
	jump_target = SOUND_ROM16(hl);
	switch (jump_target)
	{
	case 0x0002BDu:
		z80_block(52, 6);
		TRACK(track)->pan_move = 0u;
		a = COMMAND(command)->start_pan;
		if (a < 0x21u)
			z80_cycles(5);
		else
		{
			z80_block(7, 1);
			a = 0x20u;
		}
		z80_block(29, 3);
		TRACK(track)->pan = a;
		return track;
	case 0x0002CEu:
		z80_block(74, 8);
		d = COMMAND(command)->start_pan_step_high;
		e = COMMAND(command)->start_pan_step_low;
		a = COMMAND(command)->start_pan;
		if (a < 0x11u)
		{
			z80_block(86, 9);
			TRACK(track)->pan_step = ((uint32_t)d << 8) | e;
			TRACK(track)->pan = a;
			TRACK(track)->pan_fraction = 0u;
			return track;
		}
		z80_block(17, 2);
		if (a >= 0x21u)
		{
			z80_block(7, 1);
			a = 0x20u;
		}
		z80_block(33, 5);
		hl = 0u - (((uint32_t)d << 8) | e);
		d = (uint8_t)(hl >> 8);
		e = (uint8_t)hl;
		z80_block(86, 9);
		TRACK(track)->pan_step = ((uint32_t)d << 8) | e;
		TRACK(track)->pan = a;
		TRACK(track)->pan_fraction = 0u;
		return track;
	case 0x0002F8u:
		z80_block(78, 9);
		d = COMMAND(command)->start_pan_step_high;
		e = COMMAND(command)->start_pan_step_low;
		b = COMMAND(command)->start_pan;
		a = b;
		if (a < 0x11u)
		{
			z80_block(36, 4);
			a += COMMAND(command)->start_pan_swing;
			if (a >= 0x21u)
			{
				z80_block(7, 1);
				a = 0x20u;
			}
			z80_block(143, 15);
			TRACK(track)->pan_target = a;
			TRACK(track)->pan = b;
			TRACK(track)->pan_fraction = 0u;
			TRACK(track)->pan_step = ((uint32_t)d << 8) | e;
			TRACK(track)->pan_swing = COMMAND(command)->start_pan_swing;
			return track;
		}
		z80_block(17, 2);
		if (a >= 0x21u)
		{
			z80_block(11, 2);
			a = 0x20u;
			b = 0x20u;
		}
		z80_block(62, 8);
		hl = 0u - (((uint32_t)d << 8) | e);
		d = (uint8_t)(hl >> 8);
		e = (uint8_t)hl;
		start_pan_swing = COMMAND(command)->start_pan_swing;
		t1 = a;
		a = t1 - start_pan_swing;
		if (start_pan_swing <= t1)
		{
			z80_block(143, 15);
			TRACK(track)->pan_target = a;
			TRACK(track)->pan = b;
			TRACK(track)->pan_fraction = 0u;
			TRACK(track)->pan_step = ((uint32_t)d << 8) | e;
			TRACK(track)->pan_swing = COMMAND(command)->start_pan_swing;
			return track;
		}
		z80_block(14, 2);
		a = 0u;
		z80_block(143, 15);
		TRACK(track)->pan_target = a;
		TRACK(track)->pan = b;
		TRACK(track)->pan_fraction = 0u;
		TRACK(track)->pan_step = ((uint32_t)d << 8) | e;
		TRACK(track)->pan_swing = COMMAND(command)->start_pan_swing;
		return track;
	case 0x000341u:
		z80_block(97, 11);
		start_pan_step_high = COMMAND(command)->start_pan_step_high;
		start_pan_step_low = COMMAND(command)->start_pan_step_low;
		start_pan = COMMAND(command)->start_pan;
		a = start_pan + COMMAND(command)->start_pan_swing;
		if (a >= 0x21u)
		{
			z80_block(7, 1);
			a = 0x20u;
		}
		z80_block(105, 11);
		TRACK(track)->pan_target = a;
		TRACK(track)->pan = start_pan;
		TRACK(track)->pan_fraction = 0u;
		TRACK(track)->pan_step = ((uint32_t)start_pan_step_high << 8) | start_pan_step_low;
		return track;
	case 0x000366u:
		z80_block(78, 9);
		start_pan_step_high = COMMAND(command)->start_pan_step_high;
		start_pan_step_low = COMMAND(command)->start_pan_step_low;
		b = COMMAND(command)->start_pan;
		a = b;
		if (a >= 0x21u)
		{
			z80_block(11, 2);
			a = 0x20u;
			b = 0x20u;
		}
		z80_block(62, 8);
		hl = 0u - (((uint32_t)start_pan_step_high << 8) | start_pan_step_low);
		d = (uint8_t)(hl >> 8);
		e = (uint8_t)hl;
		start_pan_swing_2 = COMMAND(command)->start_pan_swing;
		t2 = a;
		a = t2 - start_pan_swing_2;
		if (t2 < start_pan_swing_2)
		{
			z80_block(4, 1);
			a = 0u;
		}
		z80_block(105, 11);
		TRACK(track)->pan_target = a;
		TRACK(track)->pan = b;
		TRACK(track)->pan_fraction = 0u;
		TRACK(track)->pan_step = ((uint32_t)d << 8) | e;
		return track;
	case 0x000397u:
		z80_block(97, 11);
		start_pan_step_high = COMMAND(command)->start_pan_step_high;
		start_pan_step_low = COMMAND(command)->start_pan_step_low;
		start_pan = COMMAND(command)->start_pan;
		a = start_pan + COMMAND(command)->start_pan_swing;
		if (a >= 0x21u)
		{
			z80_block(7, 1);
			a = 0x20u;
		}
		z80_block(181, 19);
		TRACK(track)->pan_target = a;
		TRACK(track)->pan = start_pan;
		TRACK(track)->pan_fraction = 0u;
		TRACK(track)->pan_step = ((uint32_t)start_pan_step_high << 8) | start_pan_step_low;
		hl = ((uint32_t)COMMAND(command)->start_pan_return_high << 8) | COMMAND(command)->start_pan_return_low;
		TRACK(track)->pan_return_step = hl;
		return track;
	case 0x0003C8u:
		z80_block(78, 9);
		start_pan_step_high = COMMAND(command)->start_pan_step_high;
		start_pan_step_low = COMMAND(command)->start_pan_step_low;
		b = COMMAND(command)->start_pan;
		a = b;
		if (a >= 0x21u)
		{
			z80_block(11, 2);
			a = 0x20u;
			b = 0x20u;
		}
		z80_block(62, 8);
		hl = 0u - (((uint32_t)start_pan_step_high << 8) | start_pan_step_low);
		d = (uint8_t)(hl >> 8);
		e = (uint8_t)hl;
		start_pan_swing_3 = COMMAND(command)->start_pan_swing;
		t3 = a;
		a = t3 - start_pan_swing_3;
		if (t3 < start_pan_swing_3)
		{
			z80_block(4, 1);
			a = 0u;
		}
		z80_block(210, 23);
		TRACK(track)->pan_target = a;
		TRACK(track)->pan = b;
		TRACK(track)->pan_fraction = 0u;
		TRACK(track)->pan_step = ((uint32_t)d << 8) | e;
		hl = 0u - (((uint32_t)COMMAND(command)->start_pan_return_high << 8) | COMMAND(command)->start_pan_return_low);
		TRACK(track)->pan_return_step = hl;
		return track;
	case 0x00040Bu:
		z80_block(97, 11);
		start_pan_step_high = COMMAND(command)->start_pan_step_high;
		start_pan_step_low = COMMAND(command)->start_pan_step_low;
		start_pan = COMMAND(command)->start_pan;
		a = start_pan + COMMAND(command)->start_pan_swing;
		if (a >= 0x21u)
		{
			z80_block(7, 1);
			a = 0x20u;
		}
		z80_block(179, 20);
		TRACK(track)->pan_target = a;
		TRACK(track)->pan = start_pan;
		TRACK(track)->pan_fraction = 0u;
		TRACK(track)->pan_step = ((uint32_t)start_pan_step_high << 8) | start_pan_step_low;
		saved_track = track;
		saved_track_2 = track;
		hl = saved_track_2;
		bc = 0x40u;
		b = 0u;
		if (((voice + 1u) & 0xFu) == 0u)
		{
			z80_block(10, 1);
			bc = 0x40u;
			b = 0xFCu;
		}
		z80_block(57, 6);
		track += ((uint32_t)b << 8) | (bc & 0xFFu);
		if (sound_priority < z80_read8((uint16_t)(track + 0x34u)))
		{
			z80_block(24, 3);
			track = saved_track;
			return track;
		}
		z80_block(129, 15);
		saved_track_2 = track;
		move_block(hl, saved_track_2, 0x40u, 1u);
		start_pan_step_high = COMMAND(command)->start_pan_step_high;
		start_pan_step_low = COMMAND(command)->start_pan_step_low;
		b = COMMAND(command)->start_pan;
		a = b;
		if (a >= 0x21u)
		{
			z80_block(11, 2);
			a = 0x20u;
			b = 0x20u;
		}
		z80_block(62, 8);
		hl = 0u - (((uint32_t)start_pan_step_high << 8) | start_pan_step_low);
		d = (uint8_t)(hl >> 8);
		e = (uint8_t)hl;
		start_pan_swing_4 = COMMAND(command)->start_pan_swing;
		t4 = a;
		a = t4 - start_pan_swing_4;
		if (t4 < start_pan_swing_4)
		{
			z80_block(4, 1);
			a = 0u;
		}
		z80_block(114, 12);
		z80_write8((uint16_t)(track + 0x3Au), a);
		z80_write8((uint16_t)(track + 0x37u), b);
		z80_write8((uint16_t)(track + 0x38u), 0u);
		z80_write16((uint16_t)(track + 0x3Bu), ((uint32_t)d << 8) | e);
		z80_write8((uint16_t)(track + 0x3Fu), 4u);
		z80_block(24, 3);
		track = saved_track;
		return track;
	}
	unreachable();
}

void qsound_init(void)
{
	uint8_t reg = 0;
	uint16_t value = 0;

	z80_block(34, 3);
	reg = 0xDEu;
	value = 0u;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xDFu;
	value = 0x2Eu;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xE0u;
	value = 0u;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xE1u;
	value = 0x30u;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xE4u;
	value = 0x3FFFu;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xE5u;
	value = 0x3FFFu;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xE6u;
	value = 0x3FFFu;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xE7u;
	value = 0x3FFFu;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xE2u;
	value = 0xFFFFu;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xDAu;
	value = 0xDB2u;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xDCu;
	value = 0xE11u;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xE3u;
	value = 0x39u;
	qsound_write(value, reg);
	silence_all();
}

void silence_all(void)
{
	z80_block(21, 2);
	silence_voices();
	silence_adpcm_voices();
}

void silence_voices(void)
{
	uint8_t b = 0, voice_number = 0;

	z80_block(7, 1);
	b = 0x10u;
	for (;;)
	{
		z80_block(28, 3);
		voice_number = 0x10u - b;
		silence_voice(voice_number);
		z80_block(8, 1);
		b--;
		if (b == 0u)
			break;
		z80_cycles(5);
	}
	z80_block(10, 1);
}

void silence_voice(uint8_t voice_number)
{
	uint8_t c = 0, reg = 0;
	uint16_t value = 0;

	z80_block(42, 5);
	c = voice_number;
	value = 0u;
	reg = c - 0x46u;
	qsound_write(value, reg);
	z80_block(52, 9);
	c = ((uint32_t)c << 1) | (c >> 7);
	c = ((uint32_t)c << 1) | (c >> 7);
	c = ((uint32_t)c << 1) | (c >> 7);
	reg = c + 6u;
	qsound_write(value, reg);
	z80_block(28, 3);
	reg = c + 2u;
	qsound_write(value, reg);
	z80_block(20, 2);
	value = 0x1000u;
	qsound_write(value, reg);
}

void silence_adpcm_voices(void)
{
	uint8_t b = 0, voice_number = 0;

	z80_block(7, 1);
	b = 3u;
	for (;;)
	{
		z80_block(28, 3);
		voice_number = 3u - b;
		silence_adpcm_voice(voice_number);
		z80_block(8, 1);
		b--;
		if (b == 0u)
			break;
		z80_cycles(5);
	}
	z80_block(10, 1);
}

void silence_adpcm_voice(uint8_t voice_number)
{
	uint8_t c = 0, reg = 0;
	uint16_t value = 0;

	z80_block(46, 6);
	c = voice_number;
	voice_number = ((uint32_t)voice_number << 1) | (voice_number >> 7);
	voice_number = (((uint32_t)voice_number << 1) | (voice_number >> 7)) - 0x33u;
	value = 0u;
	qsound_write(value, voice_number);
	z80_block(31, 4);
	reg = c - 0x2Au;
	value = 1u;
	qsound_write(value, reg);
}

void read_sound_byte(uint16_t *p_bc, uint16_t *p_hl, uint8_t *p_a)
{
	uint16_t bc = (uint16_t)*p_bc;
	uint16_t hl = (uint16_t)*p_hl;
	uint32_t negative = 0;
	uint8_t a = 0, b = 0, c = 0, d = 0, e = 0, h = 0, l = 0;
	uint16_t bc_2 = 0, hl_2 = 0;
	uint8_t t2 = 0, t3 = 0;
	uint16_t t1 = 0, t4 = 0;

	h = (uint8_t)(hl >> 8);
	b = (uint8_t)(bc >> 8);
	c = (uint8_t)bc;
	z80_block(53, 9);
	d = h;
	e = (uint8_t)hl;
	t1 = (((uint32_t)b << 8) | h) * 2u;
	t2 = ((uint16_t)(t1 * 2u) >> 8) - 1u;
	t3 = t2 - 1u;
	negative = t3 >> 7;
	h = t3;
	if (t2 == 1u)
	{
		z80_cycles(5);
		z80_block(22, 4);
		a = 0u;
		h = d;
		l = e;
	}
	else
	{
		z80_block(10, 1);
		if (negative == 0u)
		{
			z80_block(34, 7);
			c = h;
			h = (d & 0x3Fu) - 0x80u;
			l = e;
			a = c;
		}
		else
		{
			z80_block(22, 4);
			a = 0u;
			h = d;
			l = e;
		}
	}
	z80_block(61, 8);
	z80_write8(SOUND_BANK_SELECT, a | 0x80u);
	a = z80_read8((uint16_t)(((uint32_t)h << 8) | l));
	t4 = 1u + (((uint32_t)d << 8) | e);
	h = (uint8_t)(t4 >> 8);
	l = (uint8_t)t4;
	if (t4 != 0u)
	{
		z80_cycles(6);
		bc_2 = ((uint32_t)b << 8) | c;
		hl_2 = ((uint32_t)h << 8) | l;
	}
	else
	{
		z80_block(14, 2);
		bc_2 = ((uint32_t)(uint8_t)(b + 1u) << 8) | c;
		hl_2 = ((uint32_t)h << 8) | l;
	}
	*p_bc = bc_2;
	*p_hl = hl_2;
	*p_a = a;
}

void set_pan_reported(uint8_t pan)
{
	uint8_t e = 0;

	e = (uint8_t)pan;
	z80_block(27, 3);
	if (stereo == 0u)
	{
		z80_block(7, 1);
		e = 0x10u;
	}
	z80_block(27, 3);
	if (report_pan == 0u)
	{
		pan = e;
		write_pan(pan);
		return;
	}
	z80_block(27, 3);
	reported_pan = e;
	pan = e;
	write_pan(pan);
}

void set_pan(uint8_t pan)
{
	z80_block(27, 3);
	if (stereo != 0u)
	{
		write_pan(pan);
		return;
	}
	z80_block(7, 1);
	pan = 0x10u;
	write_pan(pan);
}

void write_pan(uint16_t pan)
{
	uint8_t reg = 0;

	z80_block(52, 6);
	pan = 0x110u + (pan & 0xFFu);
	reg = voice - 0x80u;
	qsound_write(pan, reg);
}

void qsound_write(uint16_t value, uint8_t reg)
{
	uint8_t saved_reg = 0;

	z80_block(11, 1);
	saved_reg = reg;
	for (;;)
	{
		z80_block(24, 3);
		if (z80_read8(QSOUND_STATUS) >> 7)
			break;
		z80_cycles(5);
	}
	z80_block(67, 7);
	z80_write8(QSOUND_DATA_LOW, (uint8_t)value);
	z80_write8(QSOUND_DATA_HIGH, value >> 8);
	z80_write8(QSOUND_REGISTER, saved_reg);
}

void run_track(uint16_t track)
{
	bool L_000B3F = false, L_0011A5 = false, L_00124F = false;
	uint32_t negative = 0, carry = 0;
	uint8_t a = 0, b = 0, c = 0, d = 0, e = 0, envelope_step = 0, glide_step_high = 0, left_caller = 0, pan = 0, pan_move = 0, pan_return_step = 0, pan_step = 0, reg = 0, target_pitch_high = 0, target_pitch_high_2 = 0, target_pitch_low = 0, vibrato_rate = 0;
	uint16_t de = 0, gate = 0, hl = 0, position = 0, sample_start = 0, value = 0;
	uint8_t saved_a = 0;
	uint8_t t1 = 0, t2 = 0, t4 = 0, t5 = 0, t6 = 0, envelope = 0, pan_target = 0, pan_swing = 0, t11 = 0, pan_target_2 = 0, pan_target_3 = 0, pan_target_4 = 0, t15 = 0, envelope_2 = 0;
	uint16_t t3 = 0, t7 = 0, t8 = 0, t9 = 0, wait = 0, t10 = 0, t12 = 0, envelope_level = 0, envelope_step_2 = 0, t13 = 0, t14 = 0, envelope_level_2 = 0, envelope_step_3 = 0, envelope_level_3 = 0, envelope_step_4 = 0;
	uint32_t jump_target = 0, jump_target_2 = 0;

	z80_block(48, 5);
	for (;;)
	{
		do
		{
			do
			{
				if (L_000B3F || L_000B3F || L_000B3F || ((uint8_t)(TRACK(track)->wait >> 8u) | (uint8_t)TRACK(track)->wait) == 0u)
				{
					for (;;)
					{
						z80_block(110, 15);
						b = TRACK(track)->position_bank;
						position = TRACK(track)->position;
						d = (uint8_t)(position >> 8);
						e = (uint8_t)position;
						t1 = (uint16_t)((uint32_t)(uint8_t)(((uint16_t)(((position >> 8) | ((uint32_t)b << 8)) * 2u * 2u) >> 8) - 1u) << 8) >> 8;
						t2 = t1 - 1u;
						negative = t2 >> 7;
						hl = (uint32_t)t2 << 8;
						if (t1 == 1u)
						{
							z80_cycles(5);
							z80_block(22, 4);
							a = 0u;
							hl = ((uint32_t)d << 8) | e;
						}
						else
						{
							z80_block(10, 1);
							if (negative == 0u)
							{
								z80_block(34, 7);
								c = (uint8_t)(hl >> 8);
								hl = ((uint32_t)(uint8_t)((d & 0x3Fu) - 0x80u) << 8) | e;
								a = c;
							}
							else
							{
								z80_block(22, 4);
								a = 0u;
								hl = ((uint32_t)d << 8) | e;
							}
						}
						z80_block(66, 8);
						z80_write8(SOUND_BANK_SELECT, a | 0x80u);
						a = z80_read8(hl);
						t3 = 1u + (((uint32_t)d << 8) | e);
						hl = t3;
						if (t3 == 0u)
						{
							z80_block(4, 1);
							b++;
						}
						z80_block(74, 8);
						TRACK(track)->position_bank = b;
						TRACK(track)->position = hl;
						if (a >= 0x20u)
							break;
						z80_block(17, 1);
						left_caller = 0u;
						left_caller = run_track_event(track, a, left_caller);
						if (left_caller != 0u)
							return;
						z80_block(10, 1);
					}
					z80_block(74, 12);
					b = a;
					a = ((uint32_t)a << 1) | (a >> 7);
					a = ((uint32_t)a << 1) | (a >> 7);
					d = 0u;
					e = ((((uint32_t)a << 1) | (a >> 7)) & 7u) - 1u;
					t4 = TRACK(track)->flags & 0x30u;
					a = t4;
					if (t4 != 0u)
					{
						z80_block(17, 2);
						if ((a & 0x10u) != 0u)
						{
							z80_block(33, 3);
							TRACK(track)->flags &= 0xEFu;
							hl = 0xD12u;
						}
						else
						{
							z80_block(20, 2);
							hl = 0xD04u;
						}
					}
					else
					{
						z80_block(20, 2);
						hl = 0xD0Bu;
					}
					z80_block(128, 15);
					hl = ((uint32_t)SOUND_ROM8(hl + (((uint32_t)d << 8) | e)) << 8) + TRACK(track)->wait;
					TRACK(track)->wait = hl;
					t5 = b & 0x1Fu;
					a = t5;
					if (t5 == 0u)
					{
						z80_cycles(6);
						return;
					}
					z80_block(101, 14);
					b = a + octave_notes[TRACK(track)->flags & 0xFu];
					a = running_music;
					if (a == 0u)
						z80_cycles(5);
					else
					{
						z80_block(17, 2);
						a = music_transpose;
					}
					z80_block(101, 14);
					hl = (uint32_t)(uint8_t)(a + TRACK(track)->transpose + b) << 8;
					d = 0u;
					e = TRACK(track)->detune + TRACK(track)->instrument_key;
					if (e >> 7)
					{
						z80_block(4, 1);
						d--;
					}
					z80_block(32, 4);
					hl += ((uint32_t)d << 8) | e;
					if (hl >> 8 >= 0x62u)
					{
						z80_block(7, 1);
						hl = (hl & 0xFFu) | 0x6100u;
					}
					z80_block(63, 8);
					b = (uint8_t)(hl >> 8);
					c = (uint8_t)hl;
					t6 = TRACK(track)->glide & 0x7Fu;
					a = t6;
					TRACK(track)->glide = a;
					if (t6 != 0u)
					{
						z80_block(49, 8);
						e = (uint32_t)a << 1;
						d = 0u;
						target_pitch_high_2 = TRACK(track)->target_pitch_high;
						if (target_pitch_high_2 == 0u)
							z80_cycles(5);
						else
						{
							z80_block(11, 2);
							if (target_pitch_high_2 == hl >> 8)
								z80_cycles(5);
							else
							{
								z80_block(10, 1);
								if (hl >> 8 <= target_pitch_high_2)
								{
									z80_block(33, 5);
									hl = 0u - (((uint32_t)d << 8) | e);
									d = (uint8_t)(hl >> 8);
									e = (uint8_t)hl;
								}
								z80_block(99, 10);
								TRACK(track)->glide_step_high = d;
								TRACK(track)->glide_step_low = e;
								hl = ((uint32_t)TRACK(track)->target_pitch_high << 8) | TRACK(track)->target_pitch_low;
								TRACK(track)->glide |= 0x80u;
							}
						}
					}
					z80_block(106, 11);
					TRACK(track)->target_pitch_high = b;
					TRACK(track)->target_pitch_low = c;
					TRACK(track)->pitch_high = hl >> 8;
					TRACK(track)->pitch_low = (uint8_t)hl;
					if (TRACK(track)->flags >> 7 != 0u)
					{
						z80_block(36, 3);
						TRACK(track)->silent = 0u;
						update_voice_if_heard(track);
					}
					else
					{
						z80_block(27, 3);
						if ((TRACK(track)->vibrato_flags & 1u) == 0u)
							z80_cycles(5);
						else
						{
							z80_block(83, 9);
							TRACK(track)->vibrato_flags &= 0x3Fu;
							TRACK(track)->vibrato_phase &= 0xFFu;
							TRACK(track)->vibrato_phase &= 0xFF00u;
						}
						z80_block(223, 25);
						TRACK(track)->envelope_phase = 0u;
						hl = z80_read8(TRACK(track)->envelope) * 2u + 0x26C3u;
						a = SOUND_ROM8(hl);
						TRACK(track)->envelope_step = (TRACK(track)->envelope_step & 0xFF00u) | (a & 0xFFu);
						TRACK(track)->envelope_level = (TRACK(track)->envelope_level & 0xFF00u) | (a & 0xFFu);
						a = SOUND_ROM8(hl + 1u);
						TRACK(track)->envelope_step = (TRACK(track)->envelope_step & 0xFFu) | ((a & 0xFFu) << 8u);
						TRACK(track)->envelope_level = (TRACK(track)->envelope_level & 0xFFu) | ((a & 0xFFu) << 8u);
						if (voice_taken != 0u)
							z80_cycles(5);
						else
						{
							z80_block(55, 6);
							b = voice_registers;
							reg = 2u + b;
							value = 0u;
							qsound_write(value, reg);
							z80_block(34, 3);
							reg = 0x93u;
							value = 0x27FFu;
							qsound_write(value, reg);
							z80_block(34, 3);
							reg = 0xD9u;
							value = 0x7FFu;
							qsound_write(value, reg);
							z80_block(145, 16);
							hl = TRACK(track)->echo * 2u + 0x24C3u;
							hl = SOUND_ROM16(hl) * 2u * 2u;
							reg = voice - 0x46u;
							value = hl;
							qsound_write(value, reg);
							z80_block(66, 7);
							reg = 1u + b;
							sample_start = TRACK(track)->sample_start;
							qsound_write(sample_start, reg);
							z80_block(38, 4);
							reg = 3u + b;
							value = 0x8000u;
							qsound_write(value, reg);
							z80_block(36, 3);
							TRACK(track)->silent = 0u;
							update_voice_if_heard(track);
						}
					}
					z80_block(83, 13);
					a = TRACK(track)->flags;
					c = a & 0x7Fu;
					a &= 0x40u;
					a = ((uint32_t)a << 1) | (a >> 7) | c;
					TRACK(track)->flags = a;
					if (a >> 7 == 0u)
					{
						z80_cycles(5);
						z80_block(81, 8);
						hl = TRACK(track)->wait;
						de = (uint32_t)TRACK(track)->gate_ratio << 8;
						multiply_words(&de, &hl);
					}
					else
					{
						z80_block(20, 2);
						hl = 0u;
					}
					z80_block(48, 5);
					TRACK(track)->gate = hl;
					return;
				}
				z80_block(73, 9);
				t7 = tempo;
				d = (uint8_t)(t7 >> 8);
				e = (uint8_t)t7;
				gate = TRACK(track)->gate;
				if ((uint8_t)((gate >> 8) | gate) == 0u)
					z80_cycles(5);
				else
				{
					z80_block(26, 4);
					t8 = gate;
					t9 = ((uint32_t)d << 8) | e;
					carry = t8 < t9;
					hl = t8 - t9;
					if (t8 == t9)
					{
						z80_cycles(5);
						z80_block(193, 23);
						TRACK(track)->envelope_phase = 4u;
						envelope = (uint8_t)TRACK(track)->envelope;
						carry = (uint8_t)(4u + envelope) < 4u;
						hl = z80_read8((uint16_t)((uint8_t)(4u + envelope) | ((uint32_t)(uint8_t)((uint8_t)(TRACK(track)->envelope >> 8u) + carry) << 8))) * 2u + 0x2743u;
						TRACK(track)->envelope_step = SOUND_ROM16(hl);
						hl = 0u;
					}
					else
					{
						z80_block(10, 1);
						if (carry)
						{
							z80_block(193, 23);
							TRACK(track)->envelope_phase = 4u;
							envelope = (uint8_t)TRACK(track)->envelope;
							carry = (uint8_t)(4u + envelope) < 4u;
							hl = z80_read8((uint16_t)((uint8_t)(4u + envelope) | ((uint32_t)(uint8_t)((uint8_t)(TRACK(track)->envelope >> 8u) + carry) << 8))) * 2u + 0x2743u;
							TRACK(track)->envelope_step = SOUND_ROM16(hl);
							hl = 0u;
						}
					}
					z80_block(38, 4);
					TRACK(track)->gate = hl;
				}
				z80_block(105, 12);
				wait = TRACK(track)->wait;
				t10 = ((uint32_t)d << 8) | e;
				carry = wait < t10;
				hl = wait - t10;
				TRACK(track)->wait = hl;
				L_000B3F = wait == t10;
			} while (L_000B3F);
			z80_block(10, 1);
			L_000B3F = carry;
		} while (L_000B3F);
		z80_block(21, 3);
		if (hl >> 8 < 0xC1u)
		{
			z80_block(33, 4);
			pan_move = TRACK(track)->pan_move;
			if (pan_move != 0u)
			{
				z80_block(72, 12);
				hl = (uint8_t)((pan_move - 1u) << 1) + track_pan_moves_ADDRESS;
				jump_target = SOUND_ROM16(hl);
				switch (jump_target)
				{
				case 0x001140u:
					z80_block(10, 1);
					break;
				case 0x001143u:
					z80_block(108, 12);
					b = (uint8_t)(TRACK(track)->pan_step >> 8u);
					pan_step = (uint8_t)TRACK(track)->pan_step;
					hl = (((uint32_t)TRACK(track)->pan << 8) | TRACK(track)->pan_fraction) + (((uint32_t)b << 8) | pan_step);
					if (hl >> 8 >= 0x21u)
					{
						z80_block(19, 4);
						a = 0u;
						if (b >> 7 != 0u)
							z80_cycles(5);
						else
						{
							z80_block(7, 1);
							a = 0x20u;
						}
						z80_block(89, 12);
						e = (uint8_t)hl;
						hl = 0u - (((uint32_t)b << 8) | pan_step);
						TRACK(track)->pan_step = hl;
						hl = e | ((uint32_t)a << 8);
					}
					z80_block(59, 6);
					TRACK(track)->pan = hl >> 8;
					TRACK(track)->pan_fraction = (uint8_t)hl;
					pan = (uint8_t)(hl >> 8);
					set_pan_reported(pan);
					break;
				case 0x00116Fu:
					z80_block(105, 12);
					b = (uint8_t)(TRACK(track)->pan_step >> 8u);
					pan_step = (uint8_t)TRACK(track)->pan_step;
					hl = (((uint32_t)TRACK(track)->pan << 8) | TRACK(track)->pan_fraction) + (((uint32_t)b << 8) | pan_step);
					if (b >> 7 != 0u)
					{
						z80_block(33, 4);
						a = (uint8_t)(hl >> 8);
						pan_target = TRACK(track)->pan_target;
						carry = a < pan_target;
						L_0011A5 = a == pan_target;
						if (!L_0011A5)
						{
							z80_block(10, 1);
							L_0011A5 = carry;
							if (!L_0011A5)
							{
								z80_block(17, 2);
								L_0011A5 = a >= 0x21u;
								if (!L_0011A5)
								{
									z80_block(59, 6);
									TRACK(track)->pan = hl >> 8;
									TRACK(track)->pan_fraction = (uint8_t)hl;
									pan = (uint8_t)(hl >> 8);
									set_pan_reported(pan);
								}
							}
						}
						if (L_0011A5)
						{
							z80_block(59, 7);
							hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
							a = (hl >> 8) + TRACK(track)->pan_swing;
							if (a >= 0x21u)
							{
								z80_block(7, 1);
								a = 0x20u;
							}
							z80_block(104, 13);
							TRACK(track)->pan_target = a;
							d = (uint8_t)(hl >> 8);
							e = (uint8_t)hl;
							hl = 0u - (((uint32_t)b << 8) | pan_step);
							TRACK(track)->pan_step = hl;
							hl = ((uint32_t)d << 8) | e;
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
					}
					else
					{
						z80_block(33, 4);
						if (hl >> 8 < TRACK(track)->pan_target)
						{
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
						else
						{
							z80_block(52, 6);
							hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
							pan_swing = TRACK(track)->pan_swing;
							t11 = hl >> 8;
							a = t11 - pan_swing;
							if (pan_swing <= t11)
							{
								z80_block(104, 13);
								TRACK(track)->pan_target = a;
								d = (uint8_t)(hl >> 8);
								e = (uint8_t)hl;
								hl = 0u - (((uint32_t)b << 8) | pan_step);
								TRACK(track)->pan_step = hl;
								hl = ((uint32_t)d << 8) | e;
								z80_block(59, 6);
								TRACK(track)->pan = hl >> 8;
								TRACK(track)->pan_fraction = (uint8_t)hl;
								pan = (uint8_t)(hl >> 8);
								set_pan_reported(pan);
							}
							else
							{
								z80_block(14, 2);
								a = 0u;
								z80_block(104, 13);
								TRACK(track)->pan_target = a;
								d = (uint8_t)(hl >> 8);
								e = (uint8_t)hl;
								hl = 0u - (((uint32_t)b << 8) | pan_step);
								TRACK(track)->pan_step = hl;
								hl = ((uint32_t)d << 8) | e;
								z80_block(59, 6);
								TRACK(track)->pan = hl >> 8;
								TRACK(track)->pan_fraction = (uint8_t)hl;
								pan = (uint8_t)(hl >> 8);
								set_pan_reported(pan);
							}
						}
					}
					break;
				case 0x0011C7u:
					z80_block(120, 13);
					hl = (((uint32_t)TRACK(track)->pan << 8) | TRACK(track)->pan_fraction) + TRACK(track)->pan_step;
					if (hl >> 8 < TRACK(track)->pan_target)
					{
						z80_block(59, 6);
						TRACK(track)->pan = hl >> 8;
						TRACK(track)->pan_fraction = (uint8_t)hl;
						pan = (uint8_t)(hl >> 8);
						set_pan_reported(pan);
					}
					else
					{
						z80_block(29, 3);
						hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
						z80_block(19, 2);
						TRACK(track)->pan_move = 0u;
						z80_block(59, 6);
						TRACK(track)->pan = hl >> 8;
						TRACK(track)->pan_fraction = (uint8_t)hl;
						pan = (uint8_t)(hl >> 8);
						set_pan_reported(pan);
					}
					break;
				case 0x0011E1u:
					z80_block(120, 13);
					hl = (((uint32_t)TRACK(track)->pan << 8) | TRACK(track)->pan_fraction) + TRACK(track)->pan_step;
					a = (uint8_t)(hl >> 8);
					pan_target_2 = TRACK(track)->pan_target;
					carry = a < pan_target_2;
					if (a == pan_target_2)
					{
						z80_block(29, 3);
						hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
						z80_block(19, 2);
						TRACK(track)->pan_move = 0u;
						z80_block(59, 6);
						TRACK(track)->pan = hl >> 8;
						TRACK(track)->pan_fraction = (uint8_t)hl;
						pan = (uint8_t)(hl >> 8);
						set_pan_reported(pan);
					}
					else
					{
						z80_block(10, 1);
						if (carry)
						{
							z80_block(29, 3);
							hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
							z80_block(19, 2);
							TRACK(track)->pan_move = 0u;
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
						else
						{
							z80_block(17, 2);
							if (a < 0x21u)
							{
								z80_block(59, 6);
								TRACK(track)->pan = hl >> 8;
								TRACK(track)->pan_fraction = (uint8_t)hl;
								pan = (uint8_t)(hl >> 8);
								set_pan_reported(pan);
							}
							else
							{
								z80_block(29, 3);
								hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
								z80_block(19, 2);
								TRACK(track)->pan_move = 0u;
								z80_block(59, 6);
								TRACK(track)->pan = hl >> 8;
								TRACK(track)->pan_fraction = (uint8_t)hl;
								pan = (uint8_t)(hl >> 8);
								set_pan_reported(pan);
							}
						}
					}
					break;
				case 0x001203u:
					z80_block(120, 13);
					hl = (((uint32_t)TRACK(track)->pan << 8) | TRACK(track)->pan_fraction) + TRACK(track)->pan_step;
					if (hl >> 8 < TRACK(track)->pan_target)
					{
						z80_block(59, 6);
						TRACK(track)->pan = hl >> 8;
						TRACK(track)->pan_fraction = (uint8_t)hl;
						pan = (uint8_t)(hl >> 8);
						set_pan_reported(pan);
					}
					else
					{
						z80_block(40, 5);
						hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
						if (hl >> 8 == 0x20u)
						{
							z80_block(19, 2);
							TRACK(track)->pan_move = 0u;
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
						else
						{
							z80_block(105, 11);
							pan_return_step = (uint8_t)TRACK(track)->pan_return_step;
							TRACK(track)->pan_step = (TRACK(track)->pan_step & 0xFFu) | (((uint8_t)(TRACK(track)->pan_return_step >> 8u) & 0xFFu) << 8u);
							TRACK(track)->pan_step = (TRACK(track)->pan_step & 0xFF00u) | (pan_return_step & 0xFFu);
							TRACK(track)->pan_target = 0x20u;
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
					}
					break;
				case 0x001233u:
					z80_block(120, 13);
					hl = (((uint32_t)TRACK(track)->pan << 8) | TRACK(track)->pan_fraction) + TRACK(track)->pan_step;
					a = (uint8_t)(hl >> 8);
					pan_target_3 = TRACK(track)->pan_target;
					carry = a < pan_target_3;
					L_00124F = a == pan_target_3;
					if (!L_00124F)
					{
						z80_block(10, 1);
						L_00124F = carry;
						if (!L_00124F)
						{
							z80_block(17, 2);
							L_00124F = a >= 0x21u;
							if (!L_00124F)
							{
								z80_block(59, 6);
								TRACK(track)->pan = hl >> 8;
								TRACK(track)->pan_fraction = (uint8_t)hl;
								pan = (uint8_t)(hl >> 8);
								set_pan_reported(pan);
							}
						}
					}
					if (L_00124F)
					{
						z80_block(37, 5);
						hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
						if (hl >> 8 == 0u)
						{
							z80_block(19, 2);
							TRACK(track)->pan_move = 0u;
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
						else
						{
							z80_block(105, 11);
							pan_return_step = (uint8_t)TRACK(track)->pan_return_step;
							TRACK(track)->pan_step = (TRACK(track)->pan_step & 0xFFu) | (((uint8_t)(TRACK(track)->pan_return_step >> 8u) & 0xFFu) << 8u);
							TRACK(track)->pan_step = (TRACK(track)->pan_step & 0xFF00u) | (pan_return_step & 0xFFu);
							TRACK(track)->pan_target = 0u;
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
					}
					break;
				case 0x00126Au:
					z80_block(105, 12);
					b = (uint8_t)(TRACK(track)->pan_step >> 8u);
					hl = (((uint32_t)TRACK(track)->pan << 8) | TRACK(track)->pan_fraction) + (((uint32_t)b << 8) | (uint8_t)TRACK(track)->pan_step);
					if (b >> 7 != 0u)
					{
						z80_block(33, 4);
						a = (uint8_t)(hl >> 8);
						pan_target_4 = TRACK(track)->pan_target;
						carry = a < pan_target_4;
						if (a == pan_target_4)
						{
							z80_block(19, 2);
							hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
							z80_block(19, 2);
							TRACK(track)->pan_move = 0u;
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
						else
						{
							z80_block(10, 1);
							if (carry)
							{
								z80_block(19, 2);
								hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
								z80_block(19, 2);
								TRACK(track)->pan_move = 0u;
								z80_block(59, 6);
								TRACK(track)->pan = hl >> 8;
								TRACK(track)->pan_fraction = (uint8_t)hl;
								pan = (uint8_t)(hl >> 8);
								set_pan_reported(pan);
							}
							else
							{
								z80_block(17, 2);
								if (a < 0x21u)
								{
									z80_block(59, 6);
									TRACK(track)->pan = hl >> 8;
									TRACK(track)->pan_fraction = (uint8_t)hl;
									pan = (uint8_t)(hl >> 8);
									set_pan_reported(pan);
								}
								else
								{
									z80_block(19, 2);
									hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
									z80_block(19, 2);
									TRACK(track)->pan_move = 0u;
									z80_block(59, 6);
									TRACK(track)->pan = hl >> 8;
									TRACK(track)->pan_fraction = (uint8_t)hl;
									pan = (uint8_t)(hl >> 8);
									set_pan_reported(pan);
								}
							}
						}
					}
					else
					{
						z80_block(33, 4);
						if (hl >> 8 < TRACK(track)->pan_target)
						{
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
						else
						{
							z80_block(29, 3);
							hl = (hl & 0xFFu) | ((uint32_t)TRACK(track)->pan_target << 8);
							z80_block(19, 2);
							TRACK(track)->pan_move = 0u;
							z80_block(59, 6);
							TRACK(track)->pan = hl >> 8;
							TRACK(track)->pan_fraction = (uint8_t)hl;
							pan = (uint8_t)(hl >> 8);
							set_pan_reported(pan);
						}
					}
					break;
				}
			}
			z80_block(135, 14);
			hl = TRACK(track)->vibrato_phase;
			d = (uint8_t)(TRACK(track)->vibrato_rate >> 8u);
			vibrato_rate = (uint8_t)TRACK(track)->vibrato_rate;
			carry = (uint16_t)(hl + (((uint32_t)d << 8) | vibrato_rate)) < hl;
			hl += ((uint32_t)d << 8) | vibrato_rate;
			TRACK(track)->vibrato_phase = hl;
			if (carry)
			{
				z80_block(45, 5);
				TRACK(track)->vibrato_flags += 0x40u;
			}
			z80_block(30, 3);
			if (TRACK(track)->glide >> 7)
			{
				z80_block(147, 17);
				glide_step_high = TRACK(track)->glide_step_high;
				target_pitch_high = TRACK(track)->target_pitch_high;
				target_pitch_low = TRACK(track)->target_pitch_low;
				hl = (((uint32_t)TRACK(track)->pitch_high << 8) | TRACK(track)->pitch_low) + (((uint32_t)glide_step_high << 8) | TRACK(track)->glide_step_low);
				a = 0u;
				if (glide_step_high >> 7)
				{
					z80_block(4, 1);
					a--;
				}
				z80_block(34, 6);
				b = (uint8_t)(hl >> 8);
				c = (uint8_t)hl;
				t12 = ((uint32_t)target_pitch_high << 8) | target_pitch_low;
				carry = hl < t12;
				if (hl == t12)
				{
					z80_cycles(5);
					z80_block(27, 3);
					hl = ((uint32_t)target_pitch_high << 8) | target_pitch_low;
					TRACK(track)->glide &= 0x7Fu;
				}
				else
				{
					z80_block(25, 4);
					hl = ((uint32_t)b << 8) | c;
					if ((uint8_t)(a + carry) == 0u)
					{
						z80_block(27, 3);
						hl = ((uint32_t)target_pitch_high << 8) | target_pitch_low;
						TRACK(track)->glide &= 0x7Fu;
					}
				}
				z80_block(38, 4);
				TRACK(track)->pitch_high = hl >> 8;
				TRACK(track)->pitch_low = (uint8_t)hl;
			}
			z80_block(87, 13);
			hl = (uint8_t)((uint32_t)TRACK(track)->envelope_phase << 1) + envelope_phases_ADDRESS;
			jump_target_2 = SOUND_ROM16(hl);
			switch (jump_target_2)
			{
			case 0x00131Eu:
				z80_block(10, 1);
				return;
			case 0x00131Fu:
				z80_block(104, 11);
				b = 0xFFu;
				c = 0xFFu;
				hl = TRACK(track)->envelope_level;
				d = (uint8_t)(TRACK(track)->envelope_step >> 8u);
				envelope_step = (uint8_t)TRACK(track)->envelope_step;
				carry = (uint16_t)(hl + (((uint32_t)d << 8) | envelope_step)) < hl;
				hl += ((uint32_t)d << 8) | envelope_step;
				if (carry == 0u)
				{
					z80_block(48, 5);
					TRACK(track)->envelope_level = hl;
					update_voice_if_heard(track);
					return;
				}
				z80_cycles(5);
				break;
			case 0x00133Au:
				z80_block(140, 16);
				b = (uint8_t)(TRACK(track)->sustain >> 8u);
				c = (uint8_t)TRACK(track)->sustain;
				envelope_level = TRACK(track)->envelope_level;
				envelope_step_2 = TRACK(track)->envelope_step;
				hl = envelope_level - envelope_step_2;
				if (envelope_level < envelope_step_2)
					z80_cycles(5);
				else
				{
					z80_block(26, 4);
					t13 = hl;
					t14 = ((uint32_t)b << 8) | c;
					carry = t13 < t14;
					hl = t13 - t14;
					if (t13 == t14)
						z80_cycles(5);
					else
					{
						z80_block(7, 1);
						if (carry == 0u)
						{
							z80_block(59, 6);
							hl += ((uint32_t)b << 8) | c;
							TRACK(track)->envelope_level = hl;
							update_voice_if_heard(track);
							return;
						}
						z80_cycles(5);
					}
				}
				break;
			case 0x001362u:
				z80_block(112, 13);
				b = 0u;
				c = 0u;
				envelope_level_2 = TRACK(track)->envelope_level;
				envelope_step_3 = TRACK(track)->envelope_step;
				carry = envelope_level_2 < envelope_step_3;
				hl = envelope_level_2 - envelope_step_3;
				if (envelope_level_2 == envelope_step_3)
					z80_cycles(5);
				else
				{
					z80_block(7, 1);
					if (carry == 0u)
					{
						z80_block(48, 5);
						TRACK(track)->envelope_level = hl;
						update_voice_if_heard(track);
						return;
					}
					z80_cycles(5);
				}
				break;
			case 0x001381u:
				z80_block(112, 13);
				b = 0u;
				c = 0u;
				envelope_level_3 = TRACK(track)->envelope_level;
				envelope_step_4 = TRACK(track)->envelope_step;
				carry = envelope_level_3 < envelope_step_4;
				hl = envelope_level_3 - envelope_step_4;
				if (envelope_level_3 == envelope_step_4)
					z80_cycles(5);
				else
				{
					z80_block(7, 1);
					if (carry == 0u)
					{
						z80_block(48, 5);
						TRACK(track)->envelope_level = hl;
						update_voice_if_heard(track);
						return;
					}
					z80_cycles(5);
				}
				break;
			}
			z80_block(22, 4);
			t15 = b | c;
			a = 5u;
			if (t15 == 0u)
			{
				z80_cycles(5);
				z80_block(57, 6);
				TRACK(track)->envelope_phase = a;
				TRACK(track)->envelope_level = ((uint32_t)b << 8) | c;
				update_voice_if_heard(track);
				return;
			}
			z80_block(37, 5);
			a = TRACK(track)->envelope_phase + 1u;
			if (a != 2u)
				z80_cycles(5);
			else
			{
				z80_block(4, 1);
				a++;
			}
			z80_block(178, 21);
			saved_a = a;
			envelope_2 = (uint8_t)TRACK(track)->envelope;
			carry = (uint8_t)(a + envelope_2) < a;
			hl = z80_read8((uint16_t)((uint8_t)(a + envelope_2) | ((uint32_t)(uint8_t)((uint8_t)(TRACK(track)->envelope >> 8u) + carry) << 8))) * 2u + 0x2743u;
			TRACK(track)->envelope_step = SOUND_ROM16(hl);
			a = saved_a;
			z80_block(57, 6);
			TRACK(track)->envelope_phase = a;
			TRACK(track)->envelope_level = ((uint32_t)b << 8) | c;
			update_voice_if_heard(track);
			return;
		}
		L_000B3F = true;
	}
}

uint8_t run_track_event(uint16_t track, uint8_t a, uint8_t left_caller)
{
	uint32_t carry = 0;
	uint8_t a_2 = 0, b = 0, left_caller_2 = 0, pan = 0, voice_number = 0;
	uint16_t de = 0, hl = 0, iy = 0;
	uint8_t saved_a = 0;
	uint16_t stack = 0;
	uint8_t t1 = 0, t2 = 0;
	uint32_t jump_target = 0;

	z80_block(68, 11);
	hl = (uint8_t)((uint32_t)a << 1) + track_events_ADDRESS;
	jump_target = SOUND_ROM16(hl);
	switch (jump_target)
	{
	case 0x000D77u:
		z80_block(55, 6);
		TRACK(track)->flags ^= 0x20u;
		return left_caller;
	case 0x000D80u:
		z80_block(55, 6);
		TRACK(track)->flags ^= 0x40u;
		return left_caller;
	case 0x000D89u:
		z80_block(33, 3);
		TRACK(track)->flags |= 0x10u;
		return left_caller;
	case 0x000D8Eu:
		z80_block(55, 6);
		TRACK(track)->flags ^= 8u;
		return left_caller;
	case 0x000D97u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(28, 2);
		saved_a = a_2;
		a_2 = read_track_byte(track);
		z80_block(42, 6);
		hl = a_2 | ((uint32_t)saved_a << 8);
		if (running_music == 0u)
		{
			z80_block(48, 5);
			TRACK(track)->track_tempo = hl;
			return left_caller;
		}
		z80_cycles(5);
		z80_block(26, 2);
		music_tempo = hl;
		return left_caller;
	case 0x000DB2u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(29, 3);
		TRACK(track)->gate_ratio = a_2;
		return left_caller;
	case 0x000DB9u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(111, 13);
		hl = a_2 * 2u + 0x24C3u;
		TRACK(track)->volume = SOUND_ROM16(hl);
		return left_caller;
	case 0x000DCEu:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(403, 45);
		hl = a_2 * 2u * 2u * 2u + 0x7000u;
		stack = hl;
		iy = stack;
		TRACK(track)->instrument_key = SOUND_ROM8(iy + 2u);
		hl += 3u;
		TRACK(track)->envelope = hl;
		hl = SOUND_ROM8(iy + 5u) * 2u + 0x25C3u;
		TRACK(track)->sustain = SOUND_ROM16(hl);
		de = SOUND_ROM16(iy);
		if (TRACK(track)->sample == de)
		{
			z80_cycles(6);
			return left_caller;
		}
		z80_block(60, 7);
		TRACK(track)->sample = de;
		if (voice_taken != 0u)
		{
			z80_cycles(6);
			return left_caller;
		}
		z80_block(10, 1);
		set_voice_sample(de, track);
		return left_caller;
	case 0x000E1Fu:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(63, 8);
		TRACK(track)->flags = (TRACK(track)->flags & ~7u) | a_2;
		return left_caller;
	case 0x000E2Du:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(26, 4);
		b = a_2;
		if (running_music == 0u)
		{
			z80_cycles(6);
			return left_caller;
		}
		z80_block(27, 3);
		music_transpose = b;
		return left_caller;
	case 0x000E3Bu:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(29, 3);
		TRACK(track)->transpose = a_2;
		return left_caller;
	case 0x000E42u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(29, 3);
		TRACK(track)->detune = a_2;
		return left_caller;
	case 0x000E49u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(36, 4);
		TRACK(track)->glide = a_2 & 0x7Fu;
		return left_caller;
	case 0x000E52u:
		z80_block(20, 2);
		de = 0x2Cu;
		break;
	case 0x000E58u:
		z80_block(20, 2);
		de = 0x2Du;
		break;
	case 0x000E5Eu:
		z80_block(20, 2);
		de = 0x2Eu;
		break;
	case 0x000E64u:
		z80_block(10, 1);
		de = 0x2Fu;
		break;
	case 0x000E96u:
		z80_block(20, 2);
		de = 0x2Cu;
		z80_block(54, 7);
		stack = track;
		hl = stack + de;
		t1 = z80_read8(hl);
		a_2 = t1 - 1u;
		if (t1 == 1u)
		{
			z80_cycles(5);
			z80_block(28, 3);
			z80_write8(hl, a_2);
			set_track_loop_flags(track);
			track_jump(track);
			return left_caller;
		}
		z80_block(149, 16);
		hl = TRACK(track)->position;
		carry = (uint16_t)(hl + 3u) < hl;
		hl += 3u;
		TRACK(track)->position_bank += carry;
		TRACK(track)->position = hl;
		return left_caller;
	case 0x000E9Cu:
		z80_block(20, 2);
		de = 0x2Du;
		z80_block(54, 7);
		stack = track;
		hl = stack + de;
		t1 = z80_read8(hl);
		a_2 = t1 - 1u;
		if (t1 == 1u)
		{
			z80_cycles(5);
			z80_block(28, 3);
			z80_write8(hl, a_2);
			set_track_loop_flags(track);
			track_jump(track);
			return left_caller;
		}
		z80_block(149, 16);
		hl = TRACK(track)->position;
		carry = (uint16_t)(hl + 3u) < hl;
		hl += 3u;
		TRACK(track)->position_bank += carry;
		TRACK(track)->position = hl;
		return left_caller;
	case 0x000EA2u:
		z80_block(20, 2);
		de = 0x2Eu;
		z80_block(54, 7);
		stack = track;
		hl = stack + de;
		t1 = z80_read8(hl);
		a_2 = t1 - 1u;
		if (t1 == 1u)
		{
			z80_cycles(5);
			z80_block(28, 3);
			z80_write8(hl, a_2);
			set_track_loop_flags(track);
			track_jump(track);
			return left_caller;
		}
		z80_block(149, 16);
		hl = TRACK(track)->position;
		carry = (uint16_t)(hl + 3u) < hl;
		hl += 3u;
		TRACK(track)->position_bank += carry;
		TRACK(track)->position = hl;
		return left_caller;
	case 0x000EA8u:
		z80_block(10, 1);
		de = 0x2Fu;
		z80_block(54, 7);
		stack = track;
		hl = stack + de;
		t1 = z80_read8(hl);
		a_2 = t1 - 1u;
		if (t1 == 1u)
		{
			z80_cycles(5);
			z80_block(28, 3);
			z80_write8(hl, a_2);
			set_track_loop_flags(track);
			track_jump(track);
			return left_caller;
		}
		z80_block(149, 16);
		hl = TRACK(track)->position;
		carry = (uint16_t)(hl + 3u) < hl;
		hl += 3u;
		TRACK(track)->position_bank += carry;
		TRACK(track)->position = hl;
		return left_caller;
	case 0x000ED0u:
		set_track_loop_flags(track);
		return left_caller;
	case 0x000EDEu:
		track_jump(track);
		return left_caller;
	case 0x000F02u:
		z80_block(37, 4);
		if (running_music == 0u)
		{
			stop_effect_track(track);
			left_caller_2 = 1u;
			return left_caller_2;
		}
		z80_block(41, 5);
		TRACK(track)->active = 0u;
		if (voice_taken != 0u)
		{
			z80_cycles(6);
			left_caller_2 = 1u;
			return left_caller_2;
		}
		z80_block(23, 2);
		voice_number = voice;
		silence_voice(voice_number);
		left_caller_2 = 1u;
		return left_caller_2;
	case 0x000FA3u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(26, 4);
		b = a_2;
		if (running_music == 0u)
		{
			z80_cycles(6);
			return left_caller;
		}
		z80_block(41, 5);
		TRACK(track)->pan = b;
		if (voice_taken != 0u)
		{
			z80_cycles(6);
			return left_caller;
		}
		z80_block(14, 2);
		pan = b;
		set_pan(pan);
		return left_caller;
	case 0x000FB8u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(29, 3);
		TRACK(track)->echo = a_2;
		return left_caller;
	case 0x000FBFu:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(26, 4);
		hl = a_2;
		if (running_music == 0u)
		{
			z80_cycles(6);
			return left_caller;
		}
		z80_block(92, 9);
		hl = hl * 2u + 0x25C3u;
		de = SOUND_ROM16(hl);
		hl = base_volume;
		multiply_words(&de, &hl);
		z80_block(26, 2);
		music_volume = hl;
		return left_caller;
	case 0x000FDCu:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(111, 13);
		hl = a_2 * 2u + 0x28C3u;
		TRACK(track)->vibrato_depth = SOUND_ROM16(hl);
		return left_caller;
	case 0x000FF1u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(111, 13);
		hl = a_2 * 2u + 0x29C3u;
		TRACK(track)->tremolo_depth = SOUND_ROM16(hl);
		return left_caller;
	case 0x001006u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(111, 13);
		hl = a_2 * 2u + 0x27C3u;
		TRACK(track)->vibrato_rate = SOUND_ROM16(hl);
		return left_caller;
	case 0x00101Bu:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(71, 7);
		TRACK(track)->vibrato_flags &= ~1u;
		TRACK(track)->vibrato_flags |= a_2;
		return left_caller;
	case 0x001029u:
		z80_block(17, 1);
		a_2 = read_track_byte(track);
		z80_block(403, 45);
		hl = a_2 * 2u * 2u * 2u + 0x7800u;
		stack = hl;
		iy = stack;
		TRACK(track)->instrument_key = SOUND_ROM8(iy + 2u);
		hl += 3u;
		TRACK(track)->envelope = hl;
		hl = SOUND_ROM8(iy + 5u) * 2u + 0x25C3u;
		TRACK(track)->sustain = SOUND_ROM16(hl);
		de = SOUND_ROM16(iy);
		if (TRACK(track)->sample == de)
		{
			z80_cycles(6);
			return left_caller;
		}
		z80_block(60, 7);
		TRACK(track)->sample = de;
		if (voice_taken != 0u)
		{
			z80_cycles(6);
			return left_caller;
		}
		set_voice_sample(de, track);
		return left_caller;
	}
	z80_block(64, 6);
	stack = track;
	stack = stack + de;
	a_2 = read_track_byte(track);
	z80_block(35, 5);
	b = a_2;
	hl = stack;
	if (z80_read8(hl) == 0u)
	{
		z80_block(17, 2);
		z80_write8(hl, b);
		track_jump(track);
		return left_caller;
	}
	z80_block(21, 2);
	t2 = z80_read8(hl);
	z80_write8(hl, t2 - 1u);
	if (t2 != 1u)
	{
		track_jump(track);
		return left_caller;
	}
	z80_block(149, 16);
	hl = TRACK(track)->position;
	carry = (uint16_t)(hl + 2u) < hl;
	hl += 2u;
	TRACK(track)->position_bank += carry;
	TRACK(track)->position = hl;
	return left_caller;
}

void set_track_loop_flags(uint16_t track)
{
	uint8_t a = 0;

	z80_block(17, 1);
	a = read_track_byte(track);
	z80_block(63, 8);
	TRACK(track)->flags = (TRACK(track)->flags & 0x97u) | a;
}

void track_jump(uint16_t track)
{
	uint32_t carry = 0;
	uint8_t a = 0, h = 0, l = 0;
	uint16_t position = 0;
	uint8_t saved_a = 0;
	uint16_t t1 = 0;

	z80_block(17, 1);
	a = read_track_byte(track);
	z80_block(28, 2);
	saved_a = a;
	a = read_track_byte(track);
	z80_block(37, 7);
	l = a;
	h = saved_a;
	a = 0u;
	if (h >> 7 == 0u)
		z80_cycles(5);
	else
	{
		z80_block(4, 1);
		a--;
	}
	z80_block(135, 14);
	position = TRACK(track)->position;
	t1 = (((uint32_t)h << 8) | l) + position;
	carry = (uint16_t)((((uint32_t)h << 8) | l) + position) < (uint16_t)(((uint32_t)h << 8) | l);
	TRACK(track)->position_bank = a + TRACK(track)->position_bank + carry;
	TRACK(track)->position = t1;
}

void stop_effect_track(uint16_t track)
{
	uint8_t b = 0, pan = 0, reg = 0, voice_number = 0;
	uint16_t hl = 0, sample = 0, sample_start = 0, value = 0;

	z80_block(68, 6);
	TRACK(track)->active = 0u;
	TRACK(track)->priority = 0u;
	voice_number = voice;
	silence_voice(voice_number);
	z80_block(73, 9);
	track += 0x400u;
	if (TRACK(track)->active == 0u)
	{
		z80_block(24, 3);
		return;
	}
	z80_block(55, 5);
	sample = TRACK(track)->sample;
	set_voice_sample(sample, track);
	z80_block(36, 3);
	pan = TRACK(track)->pan;
	set_pan(pan);
	z80_block(30, 3);
	if (TRACK(track)->flags >> 7 == 0u)
	{
		z80_block(29, 3);
		TRACK(track)->silent = 0xFFu;
		z80_block(24, 3);
		return;
	}
	z80_block(34, 3);
	reg = 0x93u;
	value = 0x27FFu;
	qsound_write(value, reg);
	z80_block(34, 3);
	reg = 0xD9u;
	value = 0x7FFu;
	qsound_write(value, reg);
	z80_block(145, 16);
	hl = TRACK(track)->echo * 2u + 0x24C3u;
	hl = SOUND_ROM16(hl) * 2u * 2u;
	reg = voice - 0x46u;
	value = hl;
	qsound_write(value, reg);
	z80_block(83, 9);
	b = voice_registers;
	reg = 1u + b;
	sample_start = TRACK(track)->sample_start;
	qsound_write(sample_start, reg);
	z80_block(38, 4);
	reg = 3u + b;
	value = 0x8000u;
	qsound_write(value, reg);
	z80_block(37, 3);
	running_music = 0xFFu;
	update_voice(track);
	z80_block(17, 2);
	running_music = 0u;
	z80_block(24, 3);
}

void set_voice_sample(uint16_t sample, uint16_t track)
{
	uint8_t a = 0, b = 0, reg = 0;
	uint16_t de = 0, iy = 0, value = 0;

	z80_block(145, 17);
	iy = 0x8000u + sample * 2u * 2u * 2u;
	z80_write8(SOUND_BANK_SELECT, 0x80u);
	b = voice_registers;
	reg = 2u + b;
	value = 0u;
	qsound_write(value, reg);
	z80_block(104, 11);
	reg = 1u + b;
	de = z80_read16((uint16_t)(iy + 1u));
	TRACK(track)->sample_start = de;
	qsound_write(de, reg);
	z80_block(66, 7);
	reg = 5u + b;
	de = z80_read16((uint16_t)(iy + 5u));
	qsound_write(de, reg);
	z80_block(93, 12);
	de -= z80_read16((uint16_t)(iy + 3u));
	reg = 4u + b;
	qsound_write(de, reg);
	z80_block(79, 10);
	a = voice - 1u;
	a = ((uint32_t)a << 1) | (a >> 7);
	a = ((uint32_t)a << 1) | (a >> 7);
	a = (((uint32_t)a << 1) | (a >> 7)) & 0x78u;
	value = 0x8000u | z80_read8(iy);
	qsound_write(value, a);
	z80_block(48, 5);
	TRACK(track)->sample_key = z80_read8((uint16_t)(iy + 7u));
}

uint8_t read_track_byte(uint16_t track)
{
	uint32_t negative = 0;
	uint8_t a = 0, b = 0, c = 0, d = 0, h = 0, l = 0, position = 0;
	uint8_t t2 = 0, t3 = 0;
	uint16_t t1 = 0, t4 = 0;

	z80_block(110, 15);
	b = TRACK(track)->position_bank;
	h = (uint8_t)(TRACK(track)->position >> 8u);
	d = h;
	position = (uint8_t)TRACK(track)->position;
	t1 = (((uint32_t)b << 8) | h) * 2u;
	t2 = ((uint16_t)(t1 * 2u) >> 8) - 1u;
	t3 = t2 - 1u;
	negative = t3 >> 7;
	h = t3;
	if (t2 == 1u)
	{
		z80_cycles(5);
		z80_block(22, 4);
		a = 0u;
		h = d;
		l = position;
	}
	else
	{
		z80_block(10, 1);
		if (negative)
		{
			z80_block(22, 4);
			a = 0u;
			h = d;
			l = position;
			z80_block(66, 8);
			z80_write8(SOUND_BANK_SELECT, a | 0x80u);
			a = z80_read8((uint16_t)(((uint32_t)h << 8) | l));
			t4 = 1u + (((uint32_t)d << 8) | position);
			h = (uint8_t)(t4 >> 8);
			l = (uint8_t)t4;
			if (t4 == 0u)
			{
				z80_block(4, 1);
				b++;
			}
			z80_block(67, 7);
			TRACK(track)->position_bank = b;
			TRACK(track)->position = ((uint32_t)h << 8) | l;
			return a;
		}
		z80_block(34, 7);
		c = h;
		h = (d & 0x3Fu) - 0x80u;
		l = position;
		a = c;
	}
	z80_block(66, 8);
	z80_write8(SOUND_BANK_SELECT, a | 0x80u);
	a = z80_read8((uint16_t)(((uint32_t)h << 8) | l));
	t4 = 1u + (((uint32_t)d << 8) | position);
	h = (uint8_t)(t4 >> 8);
	l = (uint8_t)t4;
	if (t4 == 0u)
	{
		z80_block(4, 1);
		b++;
	}
	z80_block(67, 7);
	TRACK(track)->position_bank = b;
	TRACK(track)->position = ((uint32_t)h << 8) | l;
	return a;
}

void update_voice_if_heard(uint16_t track)
{
	z80_block(28, 4);
	if (TRACK(track)->silent != 0u)
	{
		z80_cycles(6);
		return;
	}
	z80_block(22, 3);
	if (voice_taken != 0u)
	{
		z80_cycles(6);
		return;
	}
	update_voice(track);
}

void update_voice(uint16_t track)
{
	uint32_t negative = 0;
	uint8_t a = 0, reg = 0;
	uint16_t de = 0, hl = 0, value = 0;
	uint8_t saved_a = 0;
	uint8_t t1 = 0;
	uint16_t t2 = 0;

	z80_block(45, 5);
	if (((uint8_t)(TRACK(track)->vibrato_rate >> 8u) | (uint8_t)TRACK(track)->vibrato_rate) != 0u)
	{
		z80_cycles(5);
		z80_block(68, 7);
		hl = TRACK(track)->vibrato_phase;
		if ((TRACK(track)->vibrato_flags >> 6) & 1u)
		{
			z80_block(33, 5);
			hl = 0xFFFFu - hl;
		}
		z80_block(55, 5);
		de = TRACK(track)->tremolo_depth;
		multiply_words(&de, &hl);
		z80_block(33, 5);
		hl = 0xFFFFu - hl;
	}
	else
	{
		z80_block(20, 2);
		hl = 0xFFFFu;
	}
	z80_block(55, 5);
	de = TRACK(track)->envelope_level;
	multiply_words(&de, &hl);
	z80_block(27, 3);
	if (running_music != 0u)
	{
		z80_block(37, 3);
		de = music_volume;
		multiply_words(&de, &hl);
		z80_block(47, 5);
		de = music_fade_level;
		if (music_fade != 0u)
		{
			z80_cycles(7);
			multiply_words(&de, &hl);
		}
	}
	z80_block(47, 5);
	de = fade_level;
	if (fade != 0u)
	{
		z80_cycles(7);
		multiply_words(&de, &hl);
	}
	z80_block(38, 5);
	de = volume_scale;
	if ((uint8_t)((de >> 8) | de) != 0u)
	{
		z80_cycles(7);
		multiply_words(&de, &hl);
	}
	z80_block(55, 5);
	de = TRACK(track)->volume;
	multiply_words(&de, &hl);
	z80_block(41, 4);
	value = hl;
	reg = voice_registers + 6u;
	qsound_write(value, reg);
	z80_block(45, 5);
	if (((uint8_t)(TRACK(track)->vibrato_rate >> 8u) | (uint8_t)TRACK(track)->vibrato_rate) != 0u)
	{
		z80_cycles(5);
		z80_block(68, 7);
		hl = TRACK(track)->vibrato_phase;
		if ((TRACK(track)->vibrato_flags >> 6) & 1u)
		{
			z80_block(33, 5);
			hl = 0xFFFFu - hl;
		}
		z80_block(55, 5);
		de = TRACK(track)->vibrato_depth;
		multiply_words(&de, &hl);
		z80_block(30, 3);
		if (TRACK(track)->vibrato_flags >> 7)
		{
			z80_block(33, 5);
			hl = 0u - hl;
		}
	}
	else
	{
		z80_block(20, 2);
		hl = 0u;
	}
	z80_block(76, 8);
	hl += ((uint32_t)TRACK(track)->pitch_high << 8) | TRACK(track)->pitch_low;
	if (running_music != 0u)
	{
		z80_block(31, 3);
		hl += music_pitch_shift;
	}
	z80_block(51, 7);
	hl = (hl & 0xFFu) | ((uint32_t)(uint8_t)((hl >> 8) - 1u) << 8);
	a = 0x3Cu - TRACK(track)->sample_key + (hl >> 8);
	negative = (uint8_t)(a - 0x6Cu) >> 7;
	if (a >= 0x6Cu)
	{
		z80_block(17, 2);
		a = 0x6Bu;
		if (negative == 0u)
		{
			z80_block(4, 1);
			a = 0u;
		}
	}
	z80_block(154, 21);
	de = (hl & 0xFFu) | ((uint32_t)a << 8);
	a = pitch_octaves[de >> 8];
	saved_a = a;
	hl = SOUND_ROM8((((uint32_t)(uint8_t)((de >> 8) - octave_bases[a]) << 8) | (uint8_t)de) + 0x1641u);
	a = saved_a;
	for (;;)
	{
		z80_block(14, 2);
		t1 = a - 1u;
		a = t1;
		if ((int8_t)t1 < 0)
			break;
		z80_block(21, 2);
		hl = hl * 2u;
	}
	z80_block(116, 15);
	t2 = de;
	de = hl;
	hl = (t2 >> 8) * 2u + 0x1569u;
	de += SOUND_ROM16(hl);
	reg = voice_registers + 2u;
	qsound_write(de, reg);
}

void run_adpcm_voices(void)
{
	uint8_t a = 0, b = 0;
	uint16_t adpcm_voice = 0;
	uint8_t saved_b = 0;

	z80_block(21, 3);
	adpcm_voice = ADPCM_VOICE_ADDRESS(0);
	b = 3u;
	for (;;)
	{
		z80_block(104, 12);
		saved_b = b;
		a = 3u - b;
		voice = a;
		a = ((uint32_t)a << 1) | (a >> 7);
		adpcm_registers = ((uint32_t)a << 1) | (a >> 7);
		if (((uint8_t)(ADPCM_VOICE(adpcm_voice)->remaining >> 8u) | (uint8_t)ADPCM_VOICE(adpcm_voice)->remaining) != 0u)
		{
			z80_cycles(7);
			run_adpcm_voice(adpcm_voice);
		}
		z80_block(43, 5);
		adpcm_voice += 0x20u;
		b = saved_b - 1u;
		if (b == 0u)
			break;
		z80_cycles(5);
	}
	z80_block(10, 1);
}

void run_adpcm_voice(uint16_t adpcm)
{
	bool L_00227B = false, L_0022F0 = false;
	uint32_t carry = 0;
	uint8_t a = 0, adpcm_pan_move = 0, adpcm_pan_return_step = 0, adpcm_pan_step = 0, b = 0, d = 0, e = 0, reg = 0, voice_number = 0;
	uint16_t de = 0, end = 0, hl = 0, length = 0, start = 0, value = 0;
	uint8_t adpcm_pan_target = 0, adpcm_pan_swing = 0, t3 = 0, adpcm_pan_target_2 = 0, adpcm_pan_target_3 = 0, adpcm_pan_target_4 = 0;
	uint16_t remaining = 0, t1 = 0, t2 = 0;
	uint32_t jump_target = 0;

	z80_block(33, 4);
	if (ADPCM_VOICE(adpcm)->adpcm_delay != 0u)
	{
		z80_block(33, 3);
		ADPCM_VOICE(adpcm)->adpcm_delay--;
		return;
	}
	z80_block(33, 4);
	for (;;)
	{
		if (L_00227B || ADPCM_VOICE(adpcm)->starting == 0u)
		{
			if (!L_00227B)
			{
				z80_block(115, 13);
				remaining = ADPCM_VOICE(adpcm)->remaining;
				carry = remaining < 0x40u;
				hl = remaining - 0x40u;
				ADPCM_VOICE(adpcm)->remaining = hl;
			}
			for (;;)
			{
				if (L_0022F0 || L_00227B || remaining == 0x40u)
				{
					if (L_0022F0 || !L_00227B)
					{
						z80_block(33, 4);
						if (ADPCM_VOICE(adpcm)->repeat == 0u)
						{
							z80_block(80, 8);
							ADPCM_VOICE(adpcm)->remaining &= 0xFFu;
							ADPCM_VOICE(adpcm)->remaining &= 0xFF00u;
							ADPCM_VOICE(adpcm)->adpcm_priority = 0u;
							voice_number = voice;
							silence_adpcm_voice(voice_number);
							return;
						}
						z80_block(86, 9);
						length = ADPCM_VOICE(adpcm)->length;
						ADPCM_VOICE(adpcm)->remaining = length;
					}
					z80_block(83, 9);
					b = adpcm_registers;
					reg = 0xCAu + b;
					start = ADPCM_VOICE(adpcm)->start;
					qsound_write(start, reg);
					z80_block(66, 7);
					reg = 0xCBu + b;
					end = ADPCM_VOICE(adpcm)->end;
					qsound_write(end, reg);
					z80_block(54, 6);
					reg = 0xCCu + b;
					value = 0x8000u | ADPCM_VOICE(adpcm)->bank;
					qsound_write(value, reg);
					z80_block(85, 9);
					hl = ADPCM_VOICE(adpcm)->adpcm_volume;
					t1 = fade_level;
					d = (uint8_t)(t1 >> 8);
					e = (uint8_t)t1;
					if (fade != 0u)
					{
						z80_cycles(7);
						de = ((uint32_t)d << 8) | e;
						multiply_words(&de, &hl);
					}
					z80_block(38, 5);
					t2 = volume_scale;
					d = (uint8_t)(t2 >> 8);
					e = (uint8_t)t2;
					if ((d | e) != 0u)
					{
						z80_cycles(7);
						de = ((uint32_t)d << 8) | e;
						multiply_words(&de, &hl);
					}
					z80_block(63, 6);
					reg = adpcm_registers - 0x33u;
					hl = hl * 2u * 2u;
					value = hl;
					qsound_write(value, reg);
					z80_block(47, 4);
					reg = voice - 0x2Au;
					value = 1u;
					qsound_write(value, reg);
					z80_block(29, 3);
					e = ADPCM_VOICE(adpcm)->adpcm_pan;
					z80_block(27, 3);
					if (stereo == 0u)
					{
						z80_block(7, 1);
						e = 0x10u;
					}
					z80_block(27, 3);
					if (report_pan != 0u)
					{
						z80_block(17, 2);
						reported_pan = e;
					}
					z80_block(62, 7);
					hl = 0x110u + e;
					reg = voice - 0x70u;
					value = hl;
					qsound_write(value, reg);
					return;
				}
				z80_block(10, 1);
				if (carry == 0u)
				{
					z80_block(28, 4);
					adpcm_pan_move = ADPCM_VOICE(adpcm)->adpcm_pan_move;
					if (adpcm_pan_move == 0u)
					{
						z80_cycles(6);
						return;
					}
					z80_block(72, 12);
					hl = (uint8_t)((adpcm_pan_move - 1u) << 1) + adpcm_pan_moves_ADDRESS;
					jump_target = SOUND_ROM16(hl);
					switch (jump_target)
					{
					case 0x00233Cu:
						z80_block(10, 1);
						return;
					case 0x00233Du:
						z80_block(108, 12);
						b = (uint8_t)(ADPCM_VOICE(adpcm)->adpcm_pan_step >> 8u);
						adpcm_pan_step = (uint8_t)ADPCM_VOICE(adpcm)->adpcm_pan_step;
						hl = (((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan << 8) | ADPCM_VOICE(adpcm)->adpcm_pan_fraction) + (((uint32_t)b << 8) | adpcm_pan_step);
						if (hl >> 8 >= 0x21u)
						{
							z80_block(19, 4);
							a = 0u;
							if (b >> 7 != 0u)
								z80_cycles(5);
							else
							{
								z80_block(7, 1);
								a = 0x20u;
							}
							z80_block(89, 12);
							e = (uint8_t)hl;
							hl = 0u - (((uint32_t)b << 8) | adpcm_pan_step);
							ADPCM_VOICE(adpcm)->adpcm_pan_step = hl;
							hl = ((uint32_t)d << 8) | e | ((uint32_t)a << 8);
						}
						break;
					case 0x002369u:
						z80_block(105, 12);
						b = (uint8_t)(ADPCM_VOICE(adpcm)->adpcm_pan_step >> 8u);
						adpcm_pan_step = (uint8_t)ADPCM_VOICE(adpcm)->adpcm_pan_step;
						hl = (((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan << 8) | ADPCM_VOICE(adpcm)->adpcm_pan_fraction) + (((uint32_t)b << 8) | adpcm_pan_step);
						if (b >> 7 != 0u)
						{
							z80_block(33, 4);
							a = (uint8_t)(hl >> 8);
							adpcm_pan_target = ADPCM_VOICE(adpcm)->adpcm_pan_target;
							carry = a < adpcm_pan_target;
							if (a == adpcm_pan_target)
							{
								z80_block(59, 7);
								hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
								a = (hl >> 8) + ADPCM_VOICE(adpcm)->adpcm_pan_swing;
								if (a >= 0x21u)
								{
									z80_block(7, 1);
									a = 0x20u;
								}
								z80_block(104, 13);
								ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
								d = (uint8_t)(hl >> 8);
								e = (uint8_t)hl;
								hl = 0u - (((uint32_t)b << 8) | adpcm_pan_step);
								ADPCM_VOICE(adpcm)->adpcm_pan_step = hl;
								hl = ((uint32_t)d << 8) | e;
							}
							else
							{
								z80_block(10, 1);
								if (carry)
								{
									z80_block(59, 7);
									hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
									a = (hl >> 8) + ADPCM_VOICE(adpcm)->adpcm_pan_swing;
									if (a >= 0x21u)
									{
										z80_block(7, 1);
										a = 0x20u;
									}
									z80_block(104, 13);
									ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
									d = (uint8_t)(hl >> 8);
									e = (uint8_t)hl;
									hl = 0u - (((uint32_t)b << 8) | adpcm_pan_step);
									ADPCM_VOICE(adpcm)->adpcm_pan_step = hl;
									hl = ((uint32_t)d << 8) | e;
								}
								else
								{
									z80_block(17, 2);
									if (a >= 0x21u)
									{
										z80_block(59, 7);
										hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
										a = (hl >> 8) + ADPCM_VOICE(adpcm)->adpcm_pan_swing;
										if (a >= 0x21u)
										{
											z80_block(7, 1);
											a = 0x20u;
										}
										z80_block(104, 13);
										ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
										d = (uint8_t)(hl >> 8);
										e = (uint8_t)hl;
										hl = 0u - (((uint32_t)b << 8) | adpcm_pan_step);
										ADPCM_VOICE(adpcm)->adpcm_pan_step = hl;
										hl = ((uint32_t)d << 8) | e;
									}
								}
							}
						}
						else
						{
							z80_block(33, 4);
							if (ADPCM_VOICE(adpcm)->adpcm_pan_target <= hl >> 8)
							{
								z80_block(52, 6);
								hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
								adpcm_pan_swing = ADPCM_VOICE(adpcm)->adpcm_pan_swing;
								t3 = hl >> 8;
								a = t3 - adpcm_pan_swing;
								if (adpcm_pan_swing <= t3)
								{
									z80_block(104, 13);
									ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
									d = (uint8_t)(hl >> 8);
									e = (uint8_t)hl;
									hl = 0u - (((uint32_t)b << 8) | adpcm_pan_step);
									ADPCM_VOICE(adpcm)->adpcm_pan_step = hl;
									hl = ((uint32_t)d << 8) | e;
								}
								else
								{
									z80_block(14, 2);
									a = 0u;
									z80_block(104, 13);
									ADPCM_VOICE(adpcm)->adpcm_pan_target = a;
									d = (uint8_t)(hl >> 8);
									e = (uint8_t)hl;
									hl = 0u - (((uint32_t)b << 8) | adpcm_pan_step);
									ADPCM_VOICE(adpcm)->adpcm_pan_step = hl;
									hl = ((uint32_t)d << 8) | e;
								}
							}
						}
						break;
					case 0x0023C1u:
						z80_block(120, 13);
						hl = (((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan << 8) | ADPCM_VOICE(adpcm)->adpcm_pan_fraction) + ADPCM_VOICE(adpcm)->adpcm_pan_step;
						if (ADPCM_VOICE(adpcm)->adpcm_pan_target <= hl >> 8)
						{
							z80_block(29, 3);
							hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
							z80_block(19, 2);
							ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
						}
						break;
					case 0x0023DBu:
						z80_block(120, 13);
						hl = (((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan << 8) | ADPCM_VOICE(adpcm)->adpcm_pan_fraction) + ADPCM_VOICE(adpcm)->adpcm_pan_step;
						a = (uint8_t)(hl >> 8);
						adpcm_pan_target_2 = ADPCM_VOICE(adpcm)->adpcm_pan_target;
						carry = a < adpcm_pan_target_2;
						if (a == adpcm_pan_target_2)
						{
							z80_block(29, 3);
							hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
							z80_block(19, 2);
							ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
						}
						else
						{
							z80_block(10, 1);
							if (carry)
							{
								z80_block(29, 3);
								hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
								z80_block(19, 2);
								ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
							}
							else
							{
								z80_block(17, 2);
								if (a >= 0x21u)
								{
									z80_block(29, 3);
									hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
									z80_block(19, 2);
									ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
								}
							}
						}
						break;
					case 0x0023FDu:
						z80_block(120, 13);
						hl = (((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan << 8) | ADPCM_VOICE(adpcm)->adpcm_pan_fraction) + ADPCM_VOICE(adpcm)->adpcm_pan_step;
						if (ADPCM_VOICE(adpcm)->adpcm_pan_target <= hl >> 8)
						{
							z80_block(40, 5);
							hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
							if (hl >> 8 == 0x20u)
							{
								z80_block(19, 2);
								ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
							}
							else
							{
								z80_block(105, 11);
								adpcm_pan_return_step = (uint8_t)ADPCM_VOICE(adpcm)->adpcm_pan_return_step;
								ADPCM_VOICE(adpcm)->adpcm_pan_step = (ADPCM_VOICE(adpcm)->adpcm_pan_step & 0xFFu) | (((uint8_t)(ADPCM_VOICE(adpcm)->adpcm_pan_return_step >> 8u) & 0xFFu) << 8u);
								ADPCM_VOICE(adpcm)->adpcm_pan_step = (ADPCM_VOICE(adpcm)->adpcm_pan_step & 0xFF00u) | (adpcm_pan_return_step & 0xFFu);
								ADPCM_VOICE(adpcm)->adpcm_pan_target = 0x20u;
							}
						}
						break;
					case 0x00242Du:
						z80_block(120, 13);
						hl = (((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan << 8) | ADPCM_VOICE(adpcm)->adpcm_pan_fraction) + ADPCM_VOICE(adpcm)->adpcm_pan_step;
						a = (uint8_t)(hl >> 8);
						adpcm_pan_target_3 = ADPCM_VOICE(adpcm)->adpcm_pan_target;
						carry = a < adpcm_pan_target_3;
						if (a == adpcm_pan_target_3)
						{
							z80_block(37, 5);
							hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
							if (hl >> 8 == 0u)
							{
								z80_block(19, 2);
								ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
							}
							else
							{
								z80_block(105, 11);
								adpcm_pan_return_step = (uint8_t)ADPCM_VOICE(adpcm)->adpcm_pan_return_step;
								ADPCM_VOICE(adpcm)->adpcm_pan_step = (ADPCM_VOICE(adpcm)->adpcm_pan_step & 0xFFu) | (((uint8_t)(ADPCM_VOICE(adpcm)->adpcm_pan_return_step >> 8u) & 0xFFu) << 8u);
								ADPCM_VOICE(adpcm)->adpcm_pan_step = (ADPCM_VOICE(adpcm)->adpcm_pan_step & 0xFF00u) | (adpcm_pan_return_step & 0xFFu);
								ADPCM_VOICE(adpcm)->adpcm_pan_target = 0u;
							}
						}
						else
						{
							z80_block(10, 1);
							if (carry)
							{
								z80_block(37, 5);
								hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
								if (hl >> 8 == 0u)
								{
									z80_block(19, 2);
									ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
								}
								else
								{
									z80_block(105, 11);
									adpcm_pan_return_step = (uint8_t)ADPCM_VOICE(adpcm)->adpcm_pan_return_step;
									ADPCM_VOICE(adpcm)->adpcm_pan_step = (ADPCM_VOICE(adpcm)->adpcm_pan_step & 0xFFu) | (((uint8_t)(ADPCM_VOICE(adpcm)->adpcm_pan_return_step >> 8u) & 0xFFu) << 8u);
									ADPCM_VOICE(adpcm)->adpcm_pan_step = (ADPCM_VOICE(adpcm)->adpcm_pan_step & 0xFF00u) | (adpcm_pan_return_step & 0xFFu);
									ADPCM_VOICE(adpcm)->adpcm_pan_target = 0u;
								}
							}
							else
							{
								z80_block(17, 2);
								if (a >= 0x21u)
								{
									z80_block(37, 5);
									hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
									if (hl >> 8 == 0u)
									{
										z80_block(19, 2);
										ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
									}
									else
									{
										z80_block(105, 11);
										adpcm_pan_return_step = (uint8_t)ADPCM_VOICE(adpcm)->adpcm_pan_return_step;
										ADPCM_VOICE(adpcm)->adpcm_pan_step = (ADPCM_VOICE(adpcm)->adpcm_pan_step & 0xFFu) | (((uint8_t)(ADPCM_VOICE(adpcm)->adpcm_pan_return_step >> 8u) & 0xFFu) << 8u);
										ADPCM_VOICE(adpcm)->adpcm_pan_step = (ADPCM_VOICE(adpcm)->adpcm_pan_step & 0xFF00u) | (adpcm_pan_return_step & 0xFFu);
										ADPCM_VOICE(adpcm)->adpcm_pan_target = 0u;
									}
								}
							}
						}
						break;
					case 0x002464u:
						z80_block(105, 12);
						b = (uint8_t)(ADPCM_VOICE(adpcm)->adpcm_pan_step >> 8u);
						hl = (((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan << 8) | ADPCM_VOICE(adpcm)->adpcm_pan_fraction) + (((uint32_t)b << 8) | (uint8_t)ADPCM_VOICE(adpcm)->adpcm_pan_step);
						if (b >> 7 != 0u)
						{
							z80_block(33, 4);
							a = (uint8_t)(hl >> 8);
							adpcm_pan_target_4 = ADPCM_VOICE(adpcm)->adpcm_pan_target;
							carry = a < adpcm_pan_target_4;
							if (a == adpcm_pan_target_4)
							{
								z80_block(19, 2);
								hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
								z80_block(19, 2);
								ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
							}
							else
							{
								z80_block(10, 1);
								if (carry)
								{
									z80_block(19, 2);
									hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
									z80_block(19, 2);
									ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
								}
								else
								{
									z80_block(17, 2);
									if (a >= 0x21u)
									{
										z80_block(19, 2);
										hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
										z80_block(19, 2);
										ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
									}
								}
							}
						}
						else
						{
							z80_block(33, 4);
							if (ADPCM_VOICE(adpcm)->adpcm_pan_target <= hl >> 8)
							{
								z80_block(29, 3);
								hl = (hl & 0xFFu) | ((uint32_t)ADPCM_VOICE(adpcm)->adpcm_pan_target << 8);
								z80_block(19, 2);
								ADPCM_VOICE(adpcm)->adpcm_pan_move = 0u;
							}
						}
						break;
					}
					z80_block(42, 5);
					ADPCM_VOICE(adpcm)->adpcm_pan = hl >> 8;
					ADPCM_VOICE(adpcm)->adpcm_pan_fraction = (uint8_t)hl;
					e = (uint8_t)(hl >> 8);
					z80_block(27, 3);
					if (stereo == 0u)
					{
						z80_block(7, 1);
						e = 0x10u;
					}
					z80_block(27, 3);
					if (report_pan != 0u)
					{
						z80_block(17, 2);
						reported_pan = e;
					}
					z80_block(62, 7);
					hl = 0x110u + e;
					reg = voice - 0x70u;
					value = hl;
					qsound_write(value, reg);
					return;
				}
				L_0022F0 = true;
			}
		}
		z80_block(19, 2);
		ADPCM_VOICE(adpcm)->starting = 0u;
		L_00227B = true;
	}
}

uint16_t multiply_bytes(uint16_t bc)
{
	uint8_t a = 0;
	uint16_t de = 0, hl = 0;

	z80_block(183, 27);
	hl = ((((bc >> 8) & 0xFu) << 8) | (uint8_t)bc) * 2u + 0x2B99u;
	de = SOUND_ROM16(hl);
	a = (uint8_t)(bc >> 8);
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	hl = (((((a >> 1) | ((uint32_t)a << 7)) & 0xFu) << 8) | (uint8_t)bc) * 2u + 0x4B99u;
	hl = SOUND_ROM16(hl) + de;
	return hl;
}

void multiply_words(uint16_t *p_de, uint16_t *p_hl)
{
	uint16_t de = (uint16_t)*p_de;
	uint16_t hl = (uint16_t)*p_hl;
	uint32_t carry = 0;
	uint8_t a = 0, d = 0, e = 0;
	uint16_t bc = 0, de_2 = 0, hl_2 = 0;
	uint16_t stack = 0, stack_4 = 0, stack_6 = 0;
	uint32_t multiplier_low_halfword = 0;

	d = (uint8_t)(de >> 8);
	z80_block(986, 131);
	multiplicand_low = (uint8_t)hl;
	multiplicand_high = (uint8_t)(hl >> 8u);
	multiplier_low_halfword = ((uint32_t)d << 8) | (uint8_t)de;
	multiplier_low = (uint8_t)multiplier_low_halfword;
	multiplier_high = (uint8_t)(multiplier_low_halfword >> 8u);
	hl = ((((hl >> 8) & 0xFu) << 8) | d) * 2u + 0x2B99u;
	bc = SOUND_ROM16(hl);
	a = multiplicand_high;
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	hl_2 = (((((a >> 1) | ((uint32_t)a << 7)) & 0xFu) << 8) | d) * 2u + 0x4B99u;
	stack = SOUND_ROM16(hl_2) + bc;
	d = multiplier_high;
	hl_2 = (((multiplicand_low & 0xFu) << 8) | d) * 2u + 0x2B99u;
	bc = SOUND_ROM16(hl_2);
	a = multiplicand_low;
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	hl_2 = (((((a >> 1) | ((uint32_t)a << 7)) & 0xFu) << 8) | d) * 2u + 0x4B99u;
	stack_4 = SOUND_ROM16(hl_2) + bc;
	e = multiplier_low;
	hl_2 = (((multiplicand_high & 0xFu) << 8) | e) * 2u + 0x2B99u;
	bc = SOUND_ROM16(hl_2);
	a = multiplicand_high;
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	hl_2 = (((((a >> 1) | ((uint32_t)a << 7)) & 0xFu) << 8) | e) * 2u + 0x4B99u;
	stack_6 = SOUND_ROM16(hl_2) + bc;
	e = multiplier_low;
	hl_2 = (((multiplicand_low & 0xFu) << 8) | e) * 2u + 0x2B99u;
	bc = SOUND_ROM16(hl_2);
	a = multiplicand_low;
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	a = (a >> 1) | ((uint32_t)a << 7);
	hl_2 = (((((a >> 1) | ((uint32_t)a << 7)) & 0xFu) << 8) | e) * 2u + 0x4B99u;
	hl_2 = SOUND_ROM16(hl_2) + bc;
	e = (uint8_t)hl_2;
	hl_2 = stack_6 + (hl_2 >> 8);
	bc = stack_4;
	carry = (uint16_t)(hl_2 + bc) < hl_2;
	hl_2 += bc;
	d = (uint8_t)hl_2;
	bc = hl_2 >> 8;
	hl_2 = stack + (bc | ((uint32_t)(uint8_t)(((uint32_t)(bc >> 8) << 1) | carry) << 8));
	de_2 = ((uint32_t)d << 8) | e;
	*p_de = de_2;
	*p_hl = hl_2;
}
