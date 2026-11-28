/**
 *    Name:        objects/stage/stage_scenery_1d.cpp
 *    Description: the object of type 0x1D: the stage's scenery at the game's end, by its piece (each stage's own
 *                 scenery handler, stage_scenery::ryu and the others, with their starts here), and with a
 *                 variant the backdrop that fades the palettes or calls the flash (scenery_part_31)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The handler (0x030372), called by the stage objects' loop for the object `it`. With a variant, the backdrop: first
   blits its rows (by its piece, the first player's stage and the stage variant); then, on game-over route 2, fades
   the palettes; else after 0x3C frames calls the flash, once. Without one: on route 1 calls the flash, once; on route
   2 fades the palettes; else runs its piece's scenery (char_dispatch_b_script). 'p_object' the object it called (the
   original's A4). 'last_attr' the last attributes the draws and fades leave (the original's D1). 'frame_x' the x the
   draws and fades leave (the original's D2). 'frame_y' the y (or piece) the draws and fades leave (the original's
   D3). */
void stage_scenery_1d::c86_route(ram_ptr<struct object> it, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, ram_ref<struct object> p_object)
{
	/* calls the flash (variant 1 of scenery_part_31) the first time, marking itself drawn (twice in the
	   original) */
	const auto call_flash_once = [&] {
		cycles((it->stage_scenery_1d.drawn == 0u) ? 22 : 20);
		if (it->stage_scenery_1d.drawn == 0u)
		{
			uint32_t ignored = 0;
			bool none_free = false;
			it->stage_scenery_1d.drawn++;
			cycles(34);
			obj8_alloc(ignored, p_object.address, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				p_object->active = 1u;
				p_object->obj_type = OBJ_SCENERY_PART_31;
				p_object->variant = 1u;
				cycles(48);
			}
		}
		cycles(16);
	};

	cycles((it->variant != 0u) ? 22 : 24);
	if (it->variant != 0u)
	{
		cycles((it->state != 0u) ? 22 : 20);
		if (it->state == 0u)
		{
			uint32_t ignored = 0;
			it->state += 2u;
			it->timer = 0x3Cu;
			set_low_word(last_attr, 0xB0u);
			cycles(66);
			const uint32_t rows = tile_slice_main(0xA0u, last_attr, ignored);
			set_low_byte(frame_y, it->stage_scenery_1d.piece);
			frame_x = saved_stage_index_p1;
			set_low_byte(last_attr, stage_variant);
			cycles(52);
			last_part_x = tile_row_blit_bank_pick(rows, last_attr, frame_x, frame_y);
			return;
		}
		cycles((game_over_route == 2u) ? 26 : 28);
		if (game_over_route != 2u)
		{
			const uint8_t timer = it->timer;
			it->timer = timer - 1u;
			cycles((timer == 1u) ? 26 : 28);
			if (timer != 1u)
				cycles(16);
			else
				call_flash_once();
			return;
		}
	}
	else
	{
		cycles((game_over_route == 1u) ? 26 : 28);
		if (game_over_route == 1u)
		{
			call_flash_once();
			return;
		}
		cycles((game_over_route == 2u) ? 26 : 28);
		if (game_over_route != 2u)
		{
			const uint16_t piece_x4 = (uint16_t)((uint32_t)it->stage_scenery_1d.piece << 2);
			const uint32_t scenery = char_dispatch_b_script[piece_x4 / 4u];
			cycles(60);
			switch (scenery)
			{
			case stage_scenery_ryu_ADDRESS:
				stage_scenery::ryu(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_honda_ADDRESS:
				stage_scenery::honda(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_blanka_ADDRESS:
				stage_scenery::blanka(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_guile_ADDRESS:
				stage_scenery::guile(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_ken_ADDRESS:
				stage_scenery::ken(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_chun_ADDRESS:
				stage_scenery::chun(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_zangief_ADDRESS:
				stage_scenery::zangief(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_dhalsim_ADDRESS:
				stage_scenery::dhalsim(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_dictator_ADDRESS:
				stage_scenery::dictator(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_sagat_ADDRESS:
				stage_scenery::sagat(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_boxer_ADDRESS:
				stage_scenery::boxer(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_claw_ADDRESS:
				stage_scenery::claw(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_cammy_ADDRESS:
				stage_scenery::cammy(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_hawk_ADDRESS:
				stage_scenery::hawk(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_fei_ADDRESS:
				stage_scenery::fei(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			case stage_scenery_deejay_ADDRESS:
				stage_scenery::deejay(piece_x4, it, last_attr, frame_x, frame_y, last_part_x, p_object.address);
				break;
			default:
				invalid_jump(scenery);
			}
			return;
		}
	}

	/* game-over route 2: below stage variant 0xA, every eighth frame, a fade pass over the palettes of the
	   stage (0x900020 to 0x900080, 0x9007E0) and four of the characters' (from 0x900A00 with the second
	   player's stage, else from 0x900800) */
	cycles((stage_variant >= 0xAu) ? 26 : 24);
	if (stage_variant >= 0xAu)
	{
		cycles(16);
		return;
	}
	cycles(((frame_number & 7u) != 0u) ? 30 : 32);
	if ((frame_number & 7u) != 0u)
	{
		cycles(16);
		return;
	}
	static const uint32_t stage_palettes[] = { GFX_RAM_900020, 0x900040u, 0x900060u, 0x900080u, 0x9007E0u };
	for (const uint32_t palette : stage_palettes)
	{
		cycles(30);
		pal_pass(palette, last_attr, frame_x, frame_y);
	}
	cycles((saved_stage_index_p2 != 0u) ? 22 : 20);
	const uint32_t characters = (saved_stage_index_p2 != 0u) ? 0x900A00u : 0x900800u;
	for (uint32_t row = 0; row < 4u; row++)
	{
		cycles((row < 3u) ? 30 : 22);
		pal_pass(characters + row * 0x20u, last_attr, frame_x, frame_y);
	}
}

/* The scenery starts' common head: moves on, its frame index before the first, and picks the winner's quote and hands
   back the winning player whose quote is picked (the original's A4). */
uint32_t stage_scenery_1d::quote_start()
{
	object->state += 2u;
	my.frame_index = 0xFFFFu;
	cycles(50);
	return address_of(winner_quote_pick(object));
}

/* The scenery starts' common end (the same code at most of the stages' places, but for the frames): draws the
   object's frame with its palette (char_frame_put_palette), then the fixed sprite frame and the sprite frame
   given (none for 0). 'frame_x' the x the frame draws leave (the original's D2). 'frame_y' low word: the y the frame
   draws leave (the original's D3). 'last_part_x' low word: the last part's x the frame draws leave (the original's
   D4). */
void stage_scenery_1d::frames_put(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint16_t fixed_frame, uint16_t frame)
{
	frame_y = 0; last_part_x = 0;

	cycles((fixed_frame != 0u || frame != 0u) ? 18 : 10);
	char_frame_put_palette(last_attr, frame_x, frame_y, last_part_x);
	if (fixed_frame != 0u)
	{
		cycles(26);
		sprite::frame_put_fixed(fixed_frame, last_attr, frame_y, last_part_x);
	}
	if (frame != 0u)
	{
		cycles(18);
		frame_x = sprite::frame_put(frame, last_attr, frame_y, last_part_x);
	}
}

/* Ryu's stage's scenery start (entry 0 of stage_scenery_ryu's table at 0x0BDA3A): below bank 0xA, the winner's
   quote and sprite frames 0x19 and 0x1A; else only its frame. 'last_attr' the last attributes the frame draws leave
   (the original's D1). 'frame_x' the x the frame draws leave (the original's D2). 'frame_y' the y the frame draws
   leave, in its low word (the original's D3). 'last_part_x' the last part's x the frame draws leave, in its low word
   (the original's D4). 'winner_addr' the winning player whose quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_ryu_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	object->state += 2u;
	my.frame_index = 0xFFFFu;
	cycles((my.bank_byte < 0xAu) ? 58 : 56);
	if (my.bank_byte < 0xAu)
	{
		cycles(18);
		winner_addr = address_of(winner_quote_pick(object));
		frames_put(last_attr, frame_x, frame_y, last_part_x, 0x19u, 0x1Au);
	}
	else
		frames_put(last_attr, frame_x, frame_y, last_part_x, 0u, 0u);
}

/* E. Honda's stage's scenery start (entry 0 of stage_scenery_honda's table at 0x0BDAF8). 'last_attr' the last
   attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave (the original's D2).
   'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the last part's x the
   frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose quote is picked
   (the original's A4). */
void stage_scenery_1d::stage_scenery_honda_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0u, 0u);
}

/* Blanka's stage's scenery start (entry 0 of stage_scenery_blanka's table at 0x0BDB62): sprite frame 0x3D.
   'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave
   (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the
   last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose
   quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_blanka_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0u, 0x3Du);
}

/* Guile's stage's scenery start (entry 0 of stage_scenery_guile's table at 0x0BDBD4): frames 0x1D and 0x1E.
   'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave
   (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the
   last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose
   quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_guile_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0x1Du, 0x1Eu);
}

/* Ken's stage's scenery start (entry 0 of stage_scenery_ken's table at 0x0BDC6C): sprite frame 0x3A. 'last_attr' the
   last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave (the original's
   D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the last part's x
   the frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose quote is picked
   (the original's A4). */
void stage_scenery_1d::stage_scenery_ken_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0u, 0x3Au);
}

/* Chun-Li's stage's scenery start (entry 0 of stage_scenery_chun's table at 0x0BDCFC): sprite frame 0xE first,
   then its frame. 'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the
   frame draws leave (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3).
   'last_part_x' the last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the
   winning player whose quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_chun_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	uint32_t drawn_y = 0, drawn_part_x = 0, ignored = 0, ignored_2 = 0, ignored_3 = 0;

	winner_addr = quote_start();
	cycles(22);
	frame_x = sprite::frame_put(0xEu, ignored, ignored_2, ignored_3);
	cycles(10);
	char_frame_put_palette(last_attr, frame_x, drawn_y, drawn_part_x);
	set_low_word(frame_y, drawn_y);
	set_low_word(last_part_x, drawn_part_x);
}

/* Zangief's stage's scenery start (entry 0 of stage_scenery_zangief's table at 0x0BDD74): frames 0x3E and
   0x3F. 'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws
   leave (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3).
   'last_part_x' the last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the
   winning player whose quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_zangief_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0x3Eu, 0x3Fu);
}

/* Dhalsim's stage's scenery start (entry 0 of stage_scenery_dhalsim's table at 0x0BDE0C): frames 0x21 and
   0x24. 'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws
   leave (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3).
   'last_part_x' the last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the
   winning player whose quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_dhalsim_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0x21u, 0x24u);
}

/* M. Bison's stage's scenery start (entry 0 of stage_scenery_dictator's table at 0x0BDEA4). 'last_attr' the last
   attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave (the original's D2).
   'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the last part's x the
   frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose quote is picked
   (the original's A4). */
void stage_scenery_1d::stage_scenery_dictator_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0u, 0u);
}

/* Sagat's stage's scenery start (entry 0 of stage_scenery_sagat's table at 0x0BDF0E): frames 0x25 and 0x26.
   'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave
   (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the
   last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose
   quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_sagat_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0x25u, 0x26u);
}

/* Balrog's stage's scenery start (entry 0 of stage_scenery_boxer's table at 0x0BDFA6): frames 0x32 and 0x33.
   'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave
   (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the
   last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose
   quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_boxer_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0x32u, 0x33u);
}

/* Vega's stage's scenery start (entry 0 of stage_scenery_claw's table at 0x0BE03E). 'last_attr' the last attributes
   the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave (the original's D2). 'frame_y'
   the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the last part's x the frame draws
   leave, in its low word (the original's D4). 'winner_addr' the winning player whose quote is picked (the original's
   A4). */
void stage_scenery_1d::stage_scenery_claw_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0u, 0u);
}

/* Cammy's stage's scenery start (entry 0 of stage_scenery_cammy's table at 0x0BE0A8): sprite frame 0x11. 'last_attr'
   the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave (the
   original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the last
   part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose quote
   is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_cammy_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0u, 0x11u);
}

/* T. Hawk's stage's scenery start (entry 0 of stage_scenery_hawk's table at 0x0BE138). 'last_attr' the last
   attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave (the original's D2).
   'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the last part's x the
   frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose quote is picked
   (the original's A4). */
void stage_scenery_1d::stage_scenery_hawk_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0u, 0u);
}

/* Fei Long's stage's scenery start (entry 0 of stage_scenery_fei's table at 0x0BE1A2): frames 0x36 and 0x37.
   'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame draws leave
   (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3). 'last_part_x' the
   last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the winning player whose
   quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_fei_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	winner_addr = quote_start();
	frames_put(last_attr, frame_x, frame_y, last_part_x, 0x36u, 0x37u);
}

/* Dee Jay's stage's scenery start (entry 0 of stage_scenery_deejay's table at 0x0BE23A): frames 0x29, 0x2A
   and 0x2D. 'last_attr' the last attributes the frame draws leave (the original's D1). 'frame_x' the x the frame
   draws leave (the original's D2). 'frame_y' the y the frame draws leave, in its low word (the original's D3).
   'last_part_x' the last part's x the frame draws leave, in its low word (the original's D4). 'winner_addr' the
   winning player whose quote is picked (the original's A4). */
void stage_scenery_1d::stage_scenery_deejay_init(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr)
{
	uint32_t drawn_y = 0, drawn_part_x = 0;

	winner_addr = quote_start();
	cycles(18);
	char_frame_put_palette(last_attr, frame_x, drawn_y, drawn_part_x);
	cycles(26);
	sprite::frame_put_fixed(0x29u, last_attr, drawn_y, drawn_part_x);
	cycles(26);
	sprite::frame_put(0x2Au, last_attr, drawn_y, drawn_part_x);
	cycles(18);
	frame_x = sprite::frame_put(0x2Du, last_attr, drawn_y, drawn_part_x);
	set_low_word(frame_y, drawn_y);
	set_low_word(last_part_x, drawn_part_x);
}

/* Puts the scenery's sprite at 0x709270 and its copy at 0x9102C0 (the header by its piece, from
   stage_scenery_1d_stage_scenery_sprites_put_data and _data_2, or 0x59 and 0x7E from bank 0xA on; put_bank in its
   high word; the word of _data_3 by timer_b) and posts the copy. 'sprite_word' the word it hands back, the sprite's
   _data_3 word by timer_b in its low word (the original's D1). */
uint32_t stage_scenery_1d::stage_scenery_sprites_put(uint32_t sprite_word)
{
	const uint16_t piece_x2 = (uint16_t)((int8_t)my.piece * 2u);
	uint32_t header = stage_scenery_1d_stage_scenery_sprites_put_data[(int16_t)piece_x2 / 2];
	uint16_t size = stage_scenery_1d_stage_scenery_sprites_put_data_2[(int16_t)piece_x2 / 2];
	cycles((my.bank_byte < 0xAu) ? 86 : 84);
	if (my.bank_byte >= 0xAu)
	{
		header = 0x59u;
		size = 0x7Eu;
		cycles(16);
	}
	cycles(18);
	header = sprite::header(header, size);
	set_low_byte(sprite_word, object->timer_b);
	set_low_word(sprite_word, (uint16_t)(int8_t)sprite_word);
	set_low_word(sprite_word, sprite_word * 2u);
	set_low_word(sprite_word, stage_scenery_1d_stage_scenery_sprites_put_data_3[(int16_t)sprite_word / 2]);
	header = (header << 16) | (header >> 16);
	header = header | put_bank;
	header = (header << 16) | (header >> 16);

	uint32_t sprite_at = OBJECT_RAM_709270;
	io_write32(sprite_at, header);
	io_write16(sprite_at + 4u, sprite_word);
	io_write16(sprite_at + 6u, 0x1Fu);
	sprite_at += 0x207050u;
	io_write32(sprite_at, header);
	io_write16(sprite_at + 4u, sprite_word);
	io_write16(sprite_at + 6u, 0x1Fu);
	cycles(168);
	objram_copy_req_post();
	return sprite_word;
}

/* Draws the object's frame with the palette bank palette_bank_pick chooses (by the first player's stage, the stage
   variant and the stage's owner). From bank 0xA on, the record at stage_scenery_1d_char_frame_put_palette_ data_2
   (_data_3 for stage 0) by tile_blit_words_offset_mirrored; else the owner's next frame (its frame_index on, back to
   the first at a zero entry) of the frames at credits_obj_97_credits_tiles_blit_data_2 (_data_3 for stage 0) by
   tile_blit_pairs_mirrored. 'last_attr' the y offset for the slice, 0 as the blit leaves it (the original's D1).
   'frame_x' the palette bank, then the word the blit leaves (the original's D2). 'frame_y' low word: the blit's count
   as it leaves it (the original's D3). 'last_part_x' the rows word the blit leaves (the original's D4). */
void stage_scenery_1d::char_frame_put_palette(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x)
{
	uint32_t count = 0;

	const uint8_t stage = saved_stage_index_p1;
	set_low_byte(frame_x, stage_variant);
	uint16_t owner = (uint16_t)(int8_t)stage_owner_char;
	cycles(60);
	frame_x = palette_bank_pick(stage, frame_x, owner);
	cycles((my.bank_byte >= 0xAu) ? 26 : 28);
	if (my.bank_byte >= 0xAu)
	{
		uint32_t record = stage_scenery_1d_char_frame_put_palette_data_2_ADDRESS;
		cycles((stage != 0u) ? 26 : 24);
		if (stage == 0u)
		{
			record = stage_scenery_1d_char_frame_put_palette_data_3_ADDRESS;
			cycles(12);
		}
		last_attr = 0xB0u;
		cycles(34);
		const uint32_t rows = tile_slice_main(0x30u, last_attr, frame_x);
		last_attr = 0u;
		count = DATA16(record);
		record += 2u;
		last_part_x = DATA16(record);
		record += 2u;
		set_low_word(frame_x, DATA16(record));
		record += 2u;
		cycles(38);
		tile_blit_words_offset_mirrored((uint16_t)last_attr, rows, record, last_part_x, frame_x, count);
	}
	else
	{
		owner = (uint16_t)(owner * 2u);
		uint32_t frames = credits_obj_97_credits_tiles_blit_data_2_ADDRESS;
		cycles((stage != 0u) ? 42 : 40);
		if (stage == 0u)
		{
			frames = credits_obj_97_credits_tiles_blit_data_3_ADDRESS;
			cycles(12);
		}
		frames += (int16_t)DATA16(frames + (int16_t)owner);
		my.frame_index++;
		cycles(42);
		for (;;)
		{
			last_attr = DATA32(frames + (int16_t)((uint32_t)my.frame_index << 2));
			cycles((last_attr == 0u) ? 50 : 48);
			if (last_attr != 0u)
				break;
			my.frame_index = 0u;
			cycles(26);
		}
		uint32_t record = last_attr;
		cycles(14);
		last_attr = 0xB0u;
		cycles(34);
		const uint32_t rows = tile_slice_main(0x30u, last_attr, frame_x);
		last_attr = 0u;
		count = mem_read16(record);
		record += 2u;
		last_part_x = mem_read16(record);
		record += 2u;
		set_low_word(frame_x, mem_read16(record));
		record += 2u;
		cycles(38);
		tile_blit_pairs_mirrored((uint16_t)last_attr, rows, record, frame_x, last_part_x, count);
	}
	set_low_word(frame_y, count);
}

/* Draws the object's frame: the record its piece names in the table at credits_obj_97_next_page_or_last_data_2
   (stage_scenery_1d_char_frame_put_data_2 for stage 0), cut by tile_slice_main and drawn by tile_blit_pairs_mirrored.
   Hands back the y offset for the slice, 0 as the blit leaves it (the original's D1). 'frame_x' low word: the
   attribute word the blit leaves (the original's D2). 'frame_y' low word: the blit's count as it leaves it (the
   original's D3). 'last_part_x' low word: the rows word the blit leaves (the original's D4). */
uint32_t stage_scenery_1d::char_frame_put(uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x)
{
	uint32_t ignored = 0;

	const uint16_t piece_x2 = (uint16_t)((int8_t)my.piece * 2u);
	uint32_t record = credits_obj_97_next_page_or_last_data_2_ADDRESS;
	cycles((saved_stage_index_p1 != 0u) ? 54 : 52);
	if (saved_stage_index_p1 == 0u)
	{
		record = stage_scenery_1d_char_frame_put_data_2_ADDRESS;
		cycles(12);
	}
	record += (int16_t)DATA16(record + (int16_t)piece_x2);
	uint32_t last_attr = 0xB0u;
	cycles(60);
	const uint32_t rows = tile_slice_main(0x30u, last_attr, ignored);
	last_attr = 0u;
	uint32_t count = DATA16(record);
	record += 2u;
	uint32_t row_tiles = DATA16(record);
	record += 2u;
	uint32_t blit_attr = DATA16(record);
	record += 2u;
	cycles(38);
	tile_blit_pairs_mirrored((uint16_t)last_attr, rows, record, blit_attr, row_tiles, count);
	set_low_word(frame_x, blit_attr);
	set_low_word(frame_y, count);
	set_low_word(last_part_x, row_tiles);
	return last_attr;
}
