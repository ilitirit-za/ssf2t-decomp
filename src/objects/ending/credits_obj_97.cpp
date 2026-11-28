/**
 *    Name:        objects/ending/credits_obj_97.cpp
 *    Description: the object of type 0x97 (class 0x08): the credits. With a variant, a line typed a letter
 *                 every ten frames in sprites; without, the credits' pages of tiles in turn until the credits
 *                 end, the last page and its sprites, and the palettes greyed
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Moves on (state RUN): the line's first sprite place (sprite::header for 0x20, 0x60) in its 32-bit x, its
   text (0x0183C0) in its 32-bit y, its sprites from 0x7092D0 in the sprite RAM; types its first letter. */
void credits_obj_97::init(void)
{
	object->state += 2u;
	cycles(50);
	AT32(object->pos_x, -2) = sprite::header(0x20u, 0x60u);
	AT32(object->pos_y, -2) = credits_obj_97_init_data_2_ADDRESS;
	object->data_ptr = 0x7092D0u;
	object->timer = 0u;
	cycles(84);
	run();
}

/* Every ten frames types the text's next letter: a sprite (tile 0x8080 on from the letter, attributes 0xD)
   in both of the sprite RAM's halves, 0xC to the right of the last; a space only moves on. At the text's
   end, the scene is no longer busy and it frees its slot. */
void credits_obj_97::run(void)
{
	cycles((object->timer == 0u) ? 22 : 20);
	if (object->timer != 0u)
	{
		object->timer--;
		cycles(26);
		cycles(16);
		return;
	}
	object->timer = 9u;

	const uint32_t text = AT32(object->pos_y, -2);
	uint16_t letter = mem_read8(text);
	AT32(object->pos_y, -2) = text + 1u;
	cycles((letter == 0u) ? 74 : 72);
	if (letter == 0u)
	{
		scene_busy = 0u;
		cycles(26);
		obj8_free(address_of(object));
		return;
	}

	uint32_t sprite = object->data_ptr;
	const uint32_t place = AT32(object->pos_x, -2);
	cycles((letter == 0x20u) ? 50 : 48);
	if (letter != 0x20u)
	{
		letter -= 0x7F80u;
		mem_write32(sprite, place);
		mem_write16(sprite + 4u, letter);
		mem_write16(sprite + 6u, 0xDu);
		sprite += 0x207050u;
		mem_write32(sprite, place);
		mem_write16(sprite + 4u, letter);
		mem_write16(sprite + 6u, 0xDu);
		sprite = sprite - 0x207050u + 8u;
		cycles(144);
	}
	object->data_ptr = sprite;
	AT32(object->pos_x, -2) = place + 0xC0000u;
	cycles(58);
	objram_copy_req_post();
}

/* The state handler, called by the class-0x08 object loop. With a variant: the typed line (its table at
   0x01830E). Without: when the credits are freeing (credits_free_step 2), greys the palettes a step seven
   frames of eight; otherwise the pages (its table at 0x0184AC): sets up, shows them, and frees its slot. 'unused' 0
   from the object loop, unused (the original's D0). 'kept_word' the loop's word scratch, given back as the page draw
   leaves it (the original's D1). 'fill_count' the blit's palette bank and tile attribute word (the original's D2).
   'tile_columns' the tile columns count the blit leaves (the original's D3). 'tile_rows' the tile rows the blit
   leaves (the original's D4). */
void credits_obj_97::step(uint32_t unused, uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	uint32_t jump_word = kept_word;

	cycles((object->variant != 0u) ? 22 : 24);
	if (object->variant != 0u)
	{
		const uint16_t state = object->state;

		set_low_word(jump_word, credits_obj_97_step_state_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case INIT:
			init();
			break;
		case RUN:
			run();
			break;
		default:
			invalid_jump(credits_obj_97_step_state_table_ADDRESS + (int16_t)jump_word);
		}
	}
	else
	{
		cycles((credits_free_step == 2u) ? 26 : 28);
		if (credits_free_step == 2u)
		{
			cycles(((frame_number & 7u) != 0u) ? 30 : 32);
			if ((frame_number & 7u) != 0u)
				cycles(16);
			else
			{
				static const uint32_t palettes[] = { GFX_RAM_900020, 0x900040u, 0x900060u, 0x900080u,
					0x9007E0u, 0x900800u, 0x900820u, 0x900840u };
				uint32_t ignored = 0;
				for (const uint32_t palette : palettes)
				{
					cycles(30);
					credits_palette_grey_step(palette, jump_word, fill_count, ignored);
				}
				cycles(22);
				credits_palette_grey_step(0x900860u, jump_word, fill_count, tile_columns);
			}
		}
		else
		{
			const uint16_t state = object->state;

			set_low_word(jump_word, credits_obj_97_step_table[state / 2u]);
			cycles(40);
			switch (state)
			{
			case INIT:
				init_pages(jump_word, fill_count, tile_columns, tile_rows);
				break;
			case RUN:
				pages(jump_word, fill_count, tile_columns, tile_rows);
				break;
			case FREE:
			case FREE_6:
				obj_free();
				break;
			default:
				invalid_jump(credits_obj_97_step_table_ADDRESS + (int16_t)jump_word);
			}
		}
	}
	kept_word = jump_word;
}

/* Moves on (state RUN) and draws the first page, the next in ten frames. 'y_offset' the page draw's y offset, then 0
   (the original's D1). 'tile_attr' the palette bank and tile attribute word (the original's D2). 'tile_columns' the
   tile columns count the blit leaves (the original's D3). 'tile_rows' the tile rows the blit leaves (the original's
   D4). */
void credits_obj_97::init_pages(uint32_t &y_offset, uint32_t &tile_attr, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->state += 2u;
	my.list_pos = 0xFFFFu;
	object->timer = 0xAu;
	cycles(58);
	credits_tiles_blit(y_offset, tile_attr, tile_columns, tile_rows);
}

/* State RUN of the pages, by its substate (the table at 0x0184D4): the pages, a frame's pause, then the
   last sprites. 'jump_word' the substate jump word, then what the step leaves (the original's D1). 'tile_attr' the
   palette bank and tile attribute word (the original's D2). 'tile_columns' the tile columns count the blit leaves
   (the original's D3). 'tile_rows' the tile rows the blit leaves (the original's D4). */
void credits_obj_97::pages(uint32_t &jump_word, uint32_t &tile_attr, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_word, credits_obj_97_step_state_2_b_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case PAGES:
		next_page_or_last(jump_word, tile_attr, tile_columns, tile_rows);
		break;
	case PAUSE:
		next_substate();
		break;
	case SPRITES:
		sprites(jump_word, tile_attr, tile_columns, tile_rows);
		break;
	default:
		invalid_jump(credits_obj_97_step_state_2_b_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Every ten frames draws the next page; once the credits are freeing (credits_free_step not 0), draws the
   last page (0x04059E's, by 0x0405AE) and moves on (substate PAUSE). 'y_offset' the page draw's y offset, then 0
   (the original's D1). 'tile_attr' the palette bank and tile attribute word (the original's D2). 'tile_columns' low
   word: the last page's tile count (the original's D3). 'tile_rows' low word: the last page's tile rows (the
   original's D4). */
void credits_obj_97::next_page_or_last(uint32_t &y_offset, uint32_t &tile_attr, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint8_t wait = object->timer;
	object->timer = wait - 1u;
	cycles((wait != 1u) ? 26 : 24);
	if (wait == 1u)
	{
		object->timer = 0xAu;
		cycles(26);
		credits_tiles_blit(y_offset, tile_attr, tile_columns, tile_rows);
		return;
	}
	cycles((credits_free_step == 0u) ? 22 : 20);
	if (credits_free_step == 0u)
	{
		cycles(16);
		return;
	}

	object->substate += 2u;
	cycles(26);
	uint32_t page = credits_obj_97_next_page_or_last_data_2_ADDRESS + (int16_t)credits_obj_97_next_page_or_last_data;
	y_offset = 0xD0u;
	cycles(88);
	const uint32_t tiles = tile_slice_main(0x80u, y_offset, tile_attr);
	y_offset = 0u;
	uint32_t count = DATA16(page);
	page += 2u;
	uint32_t rows = DATA16(page);
	page += 2u;
	set_low_word(tile_attr, DATA16(page));
	page += 2u;
	cycles(38);
	tile_blit_pairs_mirrored((uint16_t)y_offset, tiles, page, tile_attr, rows, count);
	set_low_word(tile_columns, count);
	set_low_word(tile_rows, rows);
}

/* Moves on (substate SPRITES). */
void credits_obj_97::next_substate(void)
{
	object->substate += 2u;
	cycles(32);
}

/* Substate SPRITES, by its step (the table at 0x01850C): puts the last sprites, shows them a while, then
   stays. 'jump_word' the step jump word, then what the sprites leave (the original's D1). 'tile_attr' sprite frame
   scratch handed to the frame put (the original's D2). 'tile_columns' sprite frame scratch handed to the frame put
   (the original's D3). 'tile_rows' sprite frame scratch handed to the frame put (the original's D4). */
void credits_obj_97::sprites(uint32_t &jump_word, uint32_t &tile_attr, uint32_t &tile_columns, uint32_t &tile_rows)
{
	set_low_word(jump_word, credits_obj_97_step_state_2_b_sub_4_table[object->step / 2u]);
	cycles(40);
	switch (object->step)
	{
	case PUT_SPRITES:
		tile_attr = put_sprites(jump_word, tile_columns, tile_rows);
		break;
	case SHOW_SPRITES:
		jump_word = show_sprites(jump_word);
		break;
	case DONE:
		idle();
		break;
	default:
		invalid_jump(credits_obj_97_step_state_2_b_sub_4_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Moves on (step SHOW_SPRITES) for three times eight frames; puts the credits' sprites and sprite frame
   0x42. Hands back the frame put's scratch word (the original's D2). 'sprite_word' the word the credits' sprites
   leave, handed to the frame put (the original's D1). 'tile_columns' sprite frame scratch handed to the frame put
   (the original's D3). 'tile_rows' sprite frame scratch handed to the frame put (the original's D4). */
uint32_t credits_obj_97::put_sprites(uint32_t &sprite_word, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->step += 2u;
	object->timer = 8u;
	object->timer_b = 2u;
	cycles(66);
	sprite_word = credits_sprites_put(sprite_word, object);
	cycles(14);
	return sprite::frame_put(0x42u, sprite_word, tile_columns, tile_rows);
}

/* Puts the credits' sprites; after three times eight frames, moves on (step DONE) without them. 'sprite_word' the
   word whose high bytes the sprites' tile word keeps (the original's D1). */
uint32_t credits_obj_97::show_sprites(uint32_t sprite_word)
{
	const uint8_t wait = object->timer;
	object->timer = wait - 1u;
	cycles((wait != 1u) ? 26 : 24);
	if (wait == 1u)
	{
		object->timer = 8u;
		object->timer_b--;
		cycles((int8_t)object->timer_b < 0 ? 42 : 40);
		if ((int8_t)object->timer_b < 0)
		{
			object->step += 2u;
			cycles(16);
			idle();
			return sprite_word;
		}
	}
	cycles(10);
	return credits_sprites_put(sprite_word, object);
}

/* Does nothing. */
void credits_obj_97::idle(void)
{
	cycles(16);
}

/* Draws the next of the credits' pages (the list at 0x0405DE, from its start again after its end) in the
   main tile layer at 0x80, 0xD0, with the palette bank palette_bank_pick gives. 'y_offset' the page draw's y offset,
   then 0 (the original's D1). 'tile_attr' the palette bank, then the page's tile attribute word (the original's D2).
   'tile_columns' low word: the page's tile count (the original's D3). 'tile_rows' the page's tile rows (the
   original's D4). */
void credits_obj_97::credits_tiles_blit(uint32_t &y_offset, uint32_t &tile_attr, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t bank = 8u;
	tile_attr = 0u;
	cycles(44);
	tile_attr = palette_bank_pick(1u, tile_attr, bank);

	/* (the original picks the list at 0x0405FE in its place when its D1 is 0, which it never is here) */
	uint32_t list = credits_obj_97_credits_tiles_blit_data_2_ADDRESS;
	cycles(38);
	list += (int16_t)DATA16(list + (uint16_t)(bank * 2u));
	my.list_pos++;
	cycles(42);
	uint32_t page = 0;
	for (;;)
	{
		page = DATA32(list + (int16_t)((uint32_t)my.list_pos << 2));
		cycles((page == 0u) ? 50 : 48);
		if (page != 0u)
			break;
		my.list_pos = 0u;
		cycles(26);
	}
	cycles(14);

	y_offset = 0xD0u;
	cycles(34);
	const uint32_t tiles = tile_slice_main(0x80u, y_offset, tile_attr);
	y_offset = 0u;
	uint32_t count = mem_read16(page);
	page += 2u;
	tile_rows = mem_read16(page);
	page += 2u;
	set_low_word(tile_attr, mem_read16(page));
	page += 2u;
	cycles(38);
	tile_blit_pairs_mirrored((uint16_t)y_offset, tiles, page, tile_attr, tile_rows, count);
	set_low_word(tile_columns, count);
}
