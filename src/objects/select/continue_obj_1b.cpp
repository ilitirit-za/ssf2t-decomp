/**
 *    Name:        objects/select/continue_obj_1b.cpp
 *    Description: the continue screen's object of type 0x1B (class 0x08): the count down's number at
 *                 (0x110, 0x90), for the player on the screen's side; each new number calls its sound and
 *                 flashes in (its palette and step index run down, then back up)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02F874, by 0x02F880's table), called by the class-0x08 object loop through obj8's
   type table: init, run, free. 'loop_word' the object loop's cleared word, unused (the original's D0). 'result_word'
   the word whose low half its state leaves (the original's D1). 'pan_byte' its variant byte or the sound's pan, as
   the watch leaves it (the original's D2). 'third' the sound request's third word (the original's D3). */
void continue_obj_1b::dispatch(uint32_t loop_word, uint32_t &result_word, uint32_t &pan_byte, uint32_t &third, uint32_t &player_addr)
{
	const uint16_t state = object->state;
	uint32_t dispatch_word = result_word;
	set_low_word(dispatch_word, continue_obj_1b_dispatch_table[state / 2u]);

	cycles(40);
	switch (state)
	{
	case INIT:
		player_addr = init(dispatch_word);
		break;
	case RUN:
		run(dispatch_word, pan_byte, third, player_addr);
		break;
	case FREE:
	case FREE_2:
		free();
		break;
	default:
		invalid_jump(continue_obj_1b_dispatch_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(result_word, dispatch_word);
}

/* State INIT: placed at (0x110, 0x90) in its own palette (0) for the player on the screen's side (variant 0 player 1,
   1 player 2), showing the number 0xA, and animated. Hands back the player record watched (the original's A4).
   'frame_word' low word: the frame word the animation left (the original's D1). */
uint32_t continue_obj_1b::init(uint32_t &frame_word)
{
	object->state += 2u;
	object->pos_x = 0x110;
	object->pos_y = 0x90;
	object->timer = 0x7Fu;
	object->palette_override = 0xFFu;
	object->palette = 0u;
	object->step_index = 0u;
	/* (player 1's and player 2's records, as the original's sign-extended words have them) */
	uint32_t player = 0xFFFF844Eu;
	object->variant = 0u;
	cycles((stage_screen_side == 0u) ? 158 : 156);
	if (stage_screen_side != 0u)
	{
		player = 0xFFFF884Eu;
		object->variant = 1u;
		cycles(24);
	}
	object->owner = player;
	object->timer = 0xAu;
	cycles(66);
	anim::install(object->timer, rom_pointer(continue_obj_1b_anim_table_ADDRESS), object);
	uint32_t ignored = 0;
	cycles(10);
	anim::advance(object, frame_word, ignored);
	return player;
}

/* State RUN, by its substate: waits for a new number, flashes it in, then back. 'result_word' the word whose low half
   its substate leaves (the original's D1). 'pan_byte' its variant byte or the sound's pan, as the watch leaves it
   (the original's D2). 'third' the sound request's third word (the original's D3). 'player_addr' its player record's
   address, handed back (the original's A4). */
void continue_obj_1b::run(uint32_t &result_word, uint32_t &pan_byte, uint32_t &third, uint32_t &player_addr)
{
	const uint16_t substate = object->substate;
	uint32_t dispatch_word = result_word;
	set_low_word(dispatch_word, continue_obj_1b_state_2_table[substate / 2u]);

	cycles(40);
	switch (substate)
	{
	case WATCH:
		watch(dispatch_word, pan_byte, third, player_addr);
		break;
	case FLASH_DOWN:
		dispatch_word = flash_down(player_addr);
		break;
	case FLASH_UP:
		dispatch_word = flash_up(player_addr);
		break;
	default:
		invalid_jump(continue_obj_1b_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(result_word, dispatch_word);
}

/* Substate WATCH: while its player's continue is pending (continue_pending's bit by its variant) and its count
   changes, shows the new number: calls its sound and flashes it in (FLASH_DOWN); otherwise animates and is drawn.
   'result_word' the word whose low half the watch leaves (the original's D1). 'pan_byte' its variant byte, then the
   sound's pan (the original's D2). 'third' the sound request's third word (the original's D3). */
void continue_obj_1b::watch(uint32_t &result_word, uint32_t &pan_byte, uint32_t &third, ram_ref<struct player> p_player)
{
	const uint32_t saved_word = result_word;
	uint32_t third_copy = third;

	/* (drawn with a frame word of 0: the original's D1 here is another register's) */
	const auto animate_only = [&] {
		set_low_word(result_word, animate_and_draw(0u));
		set_low_word(third, third_copy);
	};

	p_player = pointer_to((int16_t)object->owner);
	set_low_byte(pan_byte, object->variant);
	const uint8_t player_bit = shl32(1u, (int)(pan_byte & 7u));
	cycles((continue_pending & player_bit) == 0u ? 46 : 44);
	if ((continue_pending & player_bit) == 0u)
	{
		animate_only();
		return;
	}
	const uint16_t count = p_player->continue_counter;
	cycles((uint8_t)count == object->timer ? 34 : 32);
	if ((uint8_t)count == object->timer)
	{
		animate_only();
		return;
	}
	object->timer = (uint8_t)count;
	cycles(30);
	sound_post(count, saved_word, p_player, pan_byte, third_copy);
	object->substate += 2u;
	cycles(26);
	const uint32_t flash_word = flash_down(p_player);
	set_low_word(result_word, flash_word);
	set_low_word(third, third_copy);
}

/* Substate FLASH_DOWN: if the count changed again, shows the new number at once (number_restart); otherwise
   turns its step index back by 2 and its palette down by 2: past -0x10, flashes back up from 0xFFF0 with its
   number again and the step index 0x10 (FLASH_UP). Animates and is drawn. Hands back its player. 'scratch' a word as
   the animation and draw queue leave it (the original's D1). */
uint32_t continue_obj_1b::flash_down(ram_ref<struct player> p_player)
{
	uint32_t scratch = 0;

	p_player = pointer_to((int16_t)object->owner);
	const uint8_t count = (uint8_t)p_player->continue_counter;
	cycles(count != object->timer ? 46 : 44);
	if (count != object->timer)
		scratch = number_restart(count, scratch);
	else
	{
		object->step_index -= 2u;
		object->step_index &= 0x1Fu;
		object->palette -= 2u;
		cycles((int16_t)object->palette > -0x10 ? 78 : 76);
		if ((int16_t)object->palette <= -0x10)
		{
			object->substate += 2u;
			cycles(54);
			anim::install(object->timer, rom_pointer(continue_obj_1b_anim_table_ADDRESS), object);
			object->palette_override = 0xFFu;
			object->palette = 0xFFF0u;
			object->step_index = 0x10u;
			cycles(48);
		}
		scratch = animate_and_draw(scratch);
	}
	return scratch;
}

/* Shows the number count from its start, in its own palette and the step index 0, watching again; animates
   and is drawn. */
uint32_t continue_obj_1b::number_restart(uint32_t count, uint32_t frame_slot)
{
	object->palette = 0u;
	object->step_index = 0u;
	object->substate = 0u;
	object->timer = count;
	cycles(86);
	anim::install(count, rom_pointer(continue_obj_1b_anim_table_ADDRESS), object);
	return animate_and_draw(frame_slot);
}

/* Substate FLASH_UP: if the count changed again, shows the new number at once (number_restart); otherwise
   turns its step index back by 2 and its palette up by 2: at 0, watches again with the step index 0. Animates
   and is drawn. Hands back its player. 'scratch' a word as the animation and draw queue leave it (the original's
   D1). */
uint32_t continue_obj_1b::flash_up(ram_ref<struct player> p_player)
{
	uint32_t scratch = 0;

	p_player = pointer_to((int16_t)object->owner);
	const uint8_t count = (uint8_t)p_player->continue_counter;
	cycles(count != object->timer ? 46 : 44);
	if (count != object->timer)
		scratch = number_restart(count, scratch);
	else
	{
		object->step_index -= 2u;
		object->step_index &= 0x1Fu;
		const uint16_t palette = object->palette + 2u;
		object->palette = palette;
		cycles((int16_t)palette < 0 ? 62 : 60);
		if ((int16_t)palette >= 0)
		{
			object->palette = 0u;
			object->substate = 0u;
			object->step_index = 0u;
			cycles(48);
		}
		scratch = animate_and_draw(scratch);
	}
	return scratch;
}

/* Calls the sound of the number count (its table), with the pan 0x71010. (It saves the registers for the request, as
   the others do, but does not restore them.) 'pan' saved for the request, then its pan (the original's D2).
   'sound_third' the request's third word (0xA0 in its low word) (the original's D3). 'saved_word' the word saved with
   the request's registers (the original's D1). */
void continue_obj_1b::sound_post(uint16_t count, uint32_t saved_word, ram_ptr<struct player> player, uint32_t &pan, uint32_t &sound_third)
{
	cycles(18);
	sound_req_save(saved_word, pan, sound_third, 0u, address_of(player));
	const uint16_t sound_id = continue_obj_1b_sound_post_sound_id[(int16_t)(count * 2u) / 2];
	const uint32_t sound_pan = 0x71010u;
	set_low_word(sound_third, 0xA0u);
	cycles(48);
	sound_req_post(sound_id, sound_pan, sound_third, address_of(player));
	pan = sound_pan;
}

/* Animates and is drawn. */
uint32_t continue_obj_1b::animate_and_draw(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* State FREE: frees its slot. */
void continue_obj_1b::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
