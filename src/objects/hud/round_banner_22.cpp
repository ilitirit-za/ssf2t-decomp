/**
 *    Name:        objects/hud/round_banner_22.cpp
 *    Description: the object of type 0x22 (class 0x08): the round's opening banner: "round N" faded in with
 *                 its calls, then "fight"; and the banner's other sequence
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Moves on to FREE and clears the banner's sprites. */
void round_banner_22::clear(void)
{
	object->state += 2u;
	cycles(16);
	sprites_clear();
}

/* Unless the network link is active, clears the banner's sprites in both object RAM copies (0x7091B0,
   0x910200) and posts the copy. */
void round_banner_22::sprites_clear(void)
{
	const uint8_t link = net_link_active;
	cycles((link != 0u) ? 22 : 20);
	if (link != 0u)
	{
		cycles(16);
		return;
	}
	cycles(30);
	objram_block_clear_16(0x7091B0u);
	cycles(30);
	objram_block_clear_16(0x910200u);
	cycles(10);
	objram_copy_req_post();
}

/* Frees its slot; without a spawn parameter, unfreezes the players first. */
void round_banner_22::free(void)
{
	cycles((object->spawn_param != 0u) ? 22 : 20);
	if (object->spawn_param == 0u)
	{
		players_frozen = 0u;
		cycles(16);
	}
	cycles(10);
	obj8_free(address_of(object));
}

/* The state handler (0x0468D6), entered from obj8_type_table's entry 0x22: init, run, clear and its end. 'loop_word'
   the object loop's word, unused (the original's D0). 'kept_id' the state's jump table word, then the sound id kept
   around the calls (the original's D1). 'kept_third' the sound third word kept around the calls (the original's D3).
   'kept_pointer' pointer kept around the sound requests (the original's A4). */
void round_banner_22::handler(uint32_t loop_word, uint32_t &kept_id, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(kept_id, round_banner_22_handler_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case CLEAR:
		clear();
		return;
	case FREE:
		free();
		return;
	case INIT:
		handler_init(kept_id, sound_pan, kept_third);
		return;
	case RUN:
		run(kept_id, sound_pan, kept_third, kept_pointer);
		return;
	default:
		invalid_jump(round_banner_22_handler_table_ADDRESS + (int16_t)kept_id);
	}
}

/* Moves on to RUN at (0xC0, 0x90), its palette override on; unless the banner is off or the network link
   is active, writes the round's number (the rounds played and one, at most 99) in sprites at 0x7091E0. 'round_bcd'
   the round's number in BCD handed to the draw (the original's D1). 'started' the draw's started flag (1) (the
   original's D2). 'digit_attr' the digits' attribute (0xD) (the original's D3). */
void round_banner_22::handler_init(uint32_t &round_bcd, uint32_t &started, uint32_t &digit_attr)
{
	object->state += 2u;
	object->list_index = 2u;
	object->plane_sel = 0xFFu;
	object->pos_x = 0xC0;
	object->pos_y = 0x90;
	object->palette_override = 0xFFu;
	object->palette = 0u;
	object->step_index = 0u;
	const uint8_t off = round_banner_off;
	cycles((off != 0u) ? 150 : 148);
	if (off == 0u)
	{
		const uint8_t link = net_link_active;
		cycles((link != 0u) ? 22 : 20);
		if (link == 0u)
		{
			cycles(26);
			text_sprites_put_reset(0x1Eu);
			uint16_t round = rounds_played;
			cycles((round < 0x63u) ? 30 : 28);
			if (round >= 0x63u)
			{
				round = 0x62u;
				cycles(8);
			}
			round++;
			cycles(30);
			round_bcd = binary_to_bcd(round);
			digit_attr = 0xDu;
			started = 1u;
			const uint8_t digits = (uint8_t)(uint16_t)bcd_digits;
			cycles(58);
			draw_byte_8000(digits, (uint16_t)digit_attr, 0xD8u, 0x78u, 0x7091E0u, round_bcd, started);
			return;
		}
	}
	cycles(16);
}

/* Runs its substate; draws unless players are joining. 'kept_id' the state's jump table word, then the sound id kept
   around the calls (the original's D1). 'kept_third' the sound third word kept around the calls (the original's D3).
   'kept_pointer' pointer kept around the sound requests (the original's A4). */
void round_banner_22::run(uint32_t &kept_id, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	cycles(18);
	substep_step(kept_id, sound_pan, kept_third, kept_pointer);
	const uint8_t joining = players_joining;
	cycles((joining != 0u) ? 22 : 20);
	if (joining != 0u)
	{
		cycles(16);
		return;
	}
	cycles(10);
	kept_id = obj_class_dispatch(kept_id);
}

/* Its substate: the round's sequence (the table at 0x046984): the round's animation, its fade in and call,
   the number's call, a hold, the fight's animation, its fade in and call, a hold; or, while round_banner_off
   (0xFF8C64) is set, the other sequence (the table at 0x04699E). 'kept_id' the state's jump table word, then the
   sound id kept around the calls (the original's D1). 'kept_third' the sound third word kept around the calls (the
   original's D3). 'kept_pointer' pointer kept around the sound requests (the original's A4). */
void round_banner_22::substep_step(uint32_t &kept_id, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint8_t off = round_banner_off;
	const uint16_t substate = object->substate;

	cycles((off != 0u) ? 22 : 24);
	if (off != 0u)
	{
		set_low_word(kept_id, round_banner_22_substep_step_substate_table[substate / 2u]);
		cycles(40);
		switch (substate)
		{
		case ALT_START:
			alt_start();
			return;
		case ALT_HOLD:
			alt_hold();
			return;
		case ALT_SECOND_SHOW:
			alt_second_show();
			return;
		case ALT_FADE_END:
			alt_fade_end();
			return;
		default:
			invalid_jump(round_banner_22_substep_step_substate_table_ADDRESS + (int16_t)kept_id);
		}
	}
	else
	{
		set_low_word(kept_id, round_banner_22_substep_step_table[substate / 2u]);
		cycles(40);
		switch (substate)
		{
		case ROUND_START:
			round_start();
			return;
		case ROUND_FADE_IN:
			round_fade_in_voice(kept_id, sound_pan, kept_third, kept_pointer);
			return;
		case ROUND_NUMBER:
			round_number_voice(kept_id, sound_pan, kept_third, kept_pointer);
			return;
		case ROUND_HOLD:
			round_hold();
			return;
		case FIGHT_SHOW:
			fight_show();
			return;
		case FIGHT_VOICE:
			fight_voice(kept_id, sound_pan, kept_third, kept_pointer);
			return;
		case FIGHT_HOLD:
			fight_hold_end();
			return;
		default:
			invalid_jump(round_banner_22_substep_step_table_ADDRESS + (int16_t)kept_id);
		}
	}
}

/* Moves on to ROUND_FADE_IN, the palette dark (0xFFF0), and installs the round's animation (the match's
   round; over the network link the slot's, its round 2 as 3). */
void round_banner_22::round_start(void)
{
	object->substate += 2u;
	object->palette = 0xFFF0u;
	uint32_t round = match_round;
	const uint8_t link = net_link_active;
	cycles((link == 0u) ? 66 : 64);
	if (link != 0u)
	{
		round = slot_round_8;
		cycles((round != 2u) ? 34 : 32);
		if (round == 2u)
		{
			round = 3u;
			cycles(4);
		}
	}
	cycles(18);
	anim::install(round, rom_pointer(round_banner_22_round_start_anim_table_ADDRESS), object);
}

/* Requests the call 'sound_id' (pan 0x71020, third word 'third') after the time 'wait', and puts back the registers
   (sound_req_save keeps them) 'restore_wait' later. 'kept_id' the state's jump table word, then the sound id kept
   around the calls (the original's D1). 'kept_third' the sound third word kept around the calls (the original's D3).
   'kept_pointer' pointer kept around the sound requests (the original's A4). */
void round_banner_22::call_post(uint32_t sound_id, uint32_t third, uint32_t wait, uint32_t restore_wait, uint32_t &kept_id, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(wait);
	sound_req_post(sound_id, 0x71020u, third, kept_pointer);
	cycles(restore_wait);
	sound_request_restore(kept_id, sound_pan, kept_third, ignored, kept_pointer);
}

/* Fades the round's banner in (the palette stepped by 2 to 0), then moves on to ROUND_NUMBER (its timer
   0x28) with the "round" call (sound 0xAB); in the final round (either byte of match_round 3; over the
   network link also the slot's round 2) the "final round" call (0xAD). 'kept_id' the state's jump table word, then
   the sound id kept around the calls (the original's D1). 'kept_third' the sound third word kept around the calls
   (the original's D3). 'kept_pointer' pointer kept around the sound requests (the original's A4). */
void round_banner_22::round_fade_in_voice(uint32_t &kept_id, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	cycles((object->palette == 0u) ? 22 : 20);
	if (object->palette != 0u)
	{
		object->palette += 2u;
		cycles(32);
		return;
	}
	object->substate += 2u;

	const auto not_final = [&]() -> bool {
		const uint8_t round_high = (uint8_t)(match_round >> 8u);
		cycles((round_high == 3u) ? 26 : 24);
		if (round_high == 3u)
			return false;
		const uint16_t round = match_round;
		cycles((round == 3u) ? 26 : 24);
		return round != 3u;
	};
	bool calls_round = false;
	const uint8_t link = net_link_active;
	cycles((link == 0u) ? 38 : 36);
	if (link == 0u)
		calls_round = not_final();
	else
	{
		const uint8_t slot_round = slot_round_8;
		cycles((slot_round == 2u) ? 26 : 24);
		calls_round = slot_round != 2u && not_final();
	}

	uint32_t round_third = kept_third;
	set_low_word(round_third, 0xC10u);
	object->timer = 0x28u;
	cycles(34);
	sound_req_save(kept_id, sound_pan, kept_third, 0u, kept_pointer);
	if (calls_round)
		call_post(0xABu, round_third, 50, 10, kept_id, sound_pan, kept_third, kept_pointer);
	else
		call_post(0xADu, 0xC10u, 54, 10, kept_id, sound_pan, kept_third, kept_pointer);
}

/* After its timer, moves on to ROUND_HOLD (its timer 0x1E) with the round's number called (sound 0x1C7
   and the match's round; over the network link the slot's, when below 2); in the final round (match_round
   3, or over the link the slot's from 2) the call 0xAB. 'kept_id' the state's jump table word, then the sound id
   kept around the calls (the original's D1). 'kept_third' the sound third word kept around the calls (the original's
   D3). 'kept_pointer' pointer kept around the sound requests (the original's A4). */
void round_banner_22::round_number_voice(uint32_t &kept_id, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;

	bool calls_number = false;
	const uint8_t link = net_link_active;
	cycles((link == 0u) ? 38 : 36);
	if (link == 0u)
	{
		const uint16_t round = match_round;
		cycles((round == 3u) ? 26 : 24);
		calls_number = round != 3u;
	}
	else
	{
		const uint8_t slot_round = slot_round_8;
		cycles((int8_t)slot_round >= 2 ? 26 : 24);
		calls_number = (int8_t)slot_round < 2;
		if (calls_number)
			cycles(10);
	}

	object->timer = 0x1Eu;
	cycles(34);
	sound_req_save(kept_id, sound_pan, kept_third, 0u, kept_pointer);
	if (calls_number)
	{
		uint16_t sound_id = match_round;
		const uint8_t link_now = net_link_active;
		cycles((link_now == 0u) ? 34 : 32);
		if (link_now != 0u)
		{
			sound_id = slot_round_8;
			cycles(16);
		}
		sound_id += 0x1C7u;
		call_post(sound_id, 0xC10u, 50, 10, kept_id, sound_pan, kept_third, kept_pointer);
	}
	else
		call_post(0xABu, 0xC10u, 54, 10, kept_id, sound_pan, kept_third, kept_pointer);
}

/* After its timer, moves on to FIGHT_SHOW. */
void round_banner_22::round_hold(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Fades the round's banner out (to 0xFFF0), then moves on to FIGHT_VOICE, ends round_opening and installs
   the fight's animation. */
void round_banner_22::fight_show(void)
{
	object->palette--;
	cycles((object->palette != 0xFFF0u) ? 42 : 40);
	if (object->palette != 0xFFF0u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	round_opening = 0u;
	cycles(50);
	anim::install_resolved(rom_pointer(round_banner_22_fight_show_anim_record_ADDRESS), object);
}

/* Fades the fight's banner in, then moves on to FIGHT_HOLD (its timer 0x32) with the "fight" call (sound
   0xAC) and holds. 'kept_id' the state's jump table word, then the sound id kept around the calls (the original's
   D1). 'kept_third' the sound third word kept around the calls (the original's D3). 'kept_pointer' pointer kept
   around the sound requests (the original's A4). */
void round_banner_22::fight_voice(uint32_t &kept_id, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	cycles((object->palette == 0u) ? 22 : 20);
	if (object->palette != 0u)
	{
		object->palette += 2u;
		cycles(32);
		return;
	}
	object->substate += 2u;
	object->timer = 0x32u;
	cycles(50);
	sound_req_save(kept_id, sound_pan, kept_third, 0u, kept_pointer);
	call_post(0xACu, 0xC10u, 54, 18, kept_id, sound_pan, kept_third, kept_pointer);
	fight_hold_end();
}

/* After its timer, moves on to CLEAR. */
void round_banner_22::fight_hold_end(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->substate = 0u;
	object->state += 2u;
	cycles(48);
}

/* The other sequence (while round_banner_off, 0xFF8C64, is set; nothing in the C writes it): moves on to
   ALT_HOLD, its palette 0x40 and timer 0x78, and installs its first animation. */
void round_banner_22::alt_start(void)
{
	object->substate += 2u;
	object->palette = 0x40u;
	object->timer = 0x78u;
	cycles(66);
	anim::install_resolved(rom_pointer(round_banner_22_alt_start_anim_record_ADDRESS), object);
}

/* Fades in (the palette down to 0); after its timer, moves on to ALT_SECOND_SHOW. */
void round_banner_22::alt_hold(void)
{
	cycles((object->palette == 0u) ? 22 : 20);
	if (object->palette != 0u)
	{
		object->palette--;
		cycles(16);
	}
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Fades out (the palette down to 0xFFF0), then moves on to ALT_FADE_END, its timer 0x6E, and installs its
   second animation. */
void round_banner_22::alt_second_show(void)
{
	object->palette--;
	cycles((object->palette > 0xFFF0u) ? 42 : 40);
	if (object->palette > 0xFFF0u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	object->timer = 0x6Eu;
	cycles(50);
	anim::install_resolved(rom_pointer(round_banner_22_alt_second_show_anim_record_ADDRESS), object);
}

/* Fades in (the palette up to 0); after its timer, moves on to CLEAR. */
void round_banner_22::alt_fade_end(void)
{
	cycles((object->palette == 0u) ? 22 : 20);
	if (object->palette != 0u)
	{
		object->palette++;
		cycles(16);
	}
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	cycles(16);
}
