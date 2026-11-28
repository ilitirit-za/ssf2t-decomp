/**
 *    Name:        objects/hud/hud_meters.cpp
 *    Description: the life and super bars: their sprites, their followers of the live values, and the super
 *                 bar's "SUPER" text and gauge when full
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"
#include "game/life_bar.h"

/* How a bar looks: its sprites but one, its full value, the step of its header (its x) from sprite to
   sprite, the attributes of its empty, full and partial sprites, how far back its sprites' address goes
   after the partial sprite (the original's, for player 1's bars), and the time of the test after it */
namespace {
struct bar_look
{
	uint16_t tiles;
	uint16_t full;
	uint32_t step;
	uint16_t empty_attributes, full_attributes, partial_attributes;
	uint32_t partial_back;
	uint32_t partial_done_wait, partial_more_wait;
};
}

static constexpr bar_look life_bar_p1 = { 8u, 0x90u, 0xFFF00000u, 0x2Cu, 0xCu, 0x2Cu, 0x8000u, 200u, 202u };
static constexpr bar_look life_bar_p2 = { 8u, 0x90u, 0x100000u, 0xCu, 0xCu, 0xCu, 0u, 184u, 186u };
static constexpr bar_look super_bar_p1 = { 2u, 0x30u, 0x100000u, 0x19u, 0x19u, 0x19u, 0x8000u, 204u, 206u };
static constexpr bar_look super_bar_p2 = { 2u, 0x30u, 0xFFF00000u, 0x39u, 0x19u, 0x39u, 0u, 188u, 190u };

/* Draws a bar's sprites at 'slot' from 'header' on: unless 'empty', a full sprite (0xC7A4) for each 0x10 of
   the value (at most the bar's full) and the partial sprite 'partial_tile' after them, then empty sprites
   (0xC7C4) to its end. Hands back D1 as the original leaves it (the value when empty, 0xFFFF after the
   full sprites, else the partial tile); p_left the sprites' count left (0xFFFF). The original has this four
   times, one for each bar. 'slot' the bar's first sprite in the object RAM (the original's A0). */
static uint16_t bar_draw(const bar_look &look, bool empty, uint16_t value, uint16_t partial_tile, uint32_t slot, uint32_t header, uint16_t &p_left)
{
	uint32_t dest_cursor = 0;
	dest_cursor = slot;
	uint16_t work = value;
	uint16_t left = look.tiles;

	if (!empty)
	{
		cycles((work < look.full) ? 18 : 16);
		if (work >= look.full)
		{
			work = look.full;
			cycles(8);
		}
		work = (uint16_t)(((work & ~0xFu) >> 4) - 1u);
		cycles((int16_t)work < 0 ? 36 : 38);
		bool partial = (int16_t)work < 0;
		if (!partial)
		{
			do
			{
				hud_sprites::pair_put(dest_cursor, header, 0xC7A4u, look.full_attributes);
				header += look.step;
				left--;
				work--;
				dest_cursor += 8u;
				cycles((work != 0xFFFFu) ? 146 : 150);
			} while (work != 0xFFFFu);
			cycles((int16_t)left < 0 ? 14 : 16);
			partial = (int16_t)left >= 0;
		}
		if (partial)
		{
			work = partial_tile;
			hud_sprites::pair_put(dest_cursor, header, work, look.partial_attributes);
			header += look.step;
			left--;
			dest_cursor = dest_cursor + 8u - look.partial_back;
			cycles((int16_t)left < 0 ? look.partial_done_wait : look.partial_more_wait);
			empty = (int16_t)left >= 0;
		}
	}
	if (empty)
	{
		do
		{
			hud_sprites::pair_put(dest_cursor, header, 0xC7C4u, look.empty_attributes);
			header += look.step;
			left--;
			dest_cursor += 8u;
			cycles((left != 0xFFFFu) ? 142 : 146);
		} while (left != 0xFFFFu);
	}
	p_left = left;
	return work;
}

/* Steps the player's life shown (life_hud) one down toward its life (once the clock ran out, its life
   then). */
void life_hud_drain(ram_ptr<struct player> player)
{
	const uint16_t shown = player->life_hud;
	uint16_t life = player->life;
	const uint8_t expired = round_timer_expired;

	cycles((expired == 0u) ? 46 : 44);
	if (expired != 0u)
	{
		life = player->life_snapshot;
		cycles(12);
	}
	cycles((shown == life) ? 14 : 12);
	if (shown != life)
	{
		/* (a port's hold, game/life_bar.h: NULL but in Training Mode's infinite health) */
		if (!game_life_bar_hook || !game_life_bar_hook((player.address & 0xFFFFFFu) == 0xFF844Eu ? 0 : 1))
			player->life_hud--;
		cycles(16);
	}
	cycles(16);
}

/* Unless the clock is stopped: draws the high score's row and both players' life bars (each life shown
   stepped first), the first from x 0xE0A0 leftwards, the second from 0xE0D0 rightwards; then posts the
   object RAM's copy. p_count D1 as the original leaves it, p_count_2 the second bar's sprites left. */
void life_bars_gate(uint32_t &p_count, uint32_t &p_count_2)
{
	const uint8_t stopped = round_timer_stopped;
	cycles((stopped != 0u) ? 22 : 24);
	if (stopped != 0u)
	{
		cycles(10);
		objram_copy_req_post();
		return;
	}
	cycles(18);
	high_score_row();

	uint16_t left = 0;
	ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);    /* (player 1) */
	cycles(26);
	life_hud_drain(player);
	uint16_t value = players[0]->life_hud;
	cycles(66);
	uint32_t header = sprite::header_e040(0xE0A0u, 0xDCu) | 0x2000u;
	cycles((int16_t)value < 0 ? 26 : 28);
	bar_draw(life_bar_p1, (int16_t)value < 0, value, life_bars_gate_data[player->life_hud & 0xFu], 0x709118u, header, left);

	player = pointer_to(0xFFFF884Eu);    /* (player 2) */
	cycles(26);
	life_hud_drain(player);
	value = players[1]->life_hud;
	cycles(66);
	header = sprite::header_e040(0xE0D0u, 0xDCu) | 0x2000u;
	cycles((int16_t)value < 0 ? 26 : 28);
	const uint16_t bar_result = bar_draw(life_bar_p2, (int16_t)value < 0, value, life_bars_gate_data[player->life_hud & 0xFu], 0x709168u, header, left);
	cycles(10);
	objram_copy_req_post();
	set_low_word(p_count, bar_result);
	p_count_2 = left;
}

/* Draws the super bars of the players with super moves (neither an old character nor Akuma), each meter
   shown stepped first (player 1's from x 0xE010 rightwards, player 2's from 0xE160 leftwards), and their
   "SUPER" text and gauge (super_meter_state_dispatch; reset unless the meter is full, 0x30); then posts the
   object RAM's copy. 'jump_word' the state dispatch's jump table word (the original's D1). 'text_row' the text's
   offset table row handed to the flash (the original's D2). 'gauge_index' the gauge's last sprite index (6) as the
   gauge leaves it (the original's D3). 'gauge_tile' the gauge's last sprite tile as the gauge leaves it (the
   original's D4). */
void super_bars_p1_gate(uint32_t &jump_word, uint32_t &text_row, uint32_t &gauge_index, uint32_t &gauge_tile)
{
	uint16_t left = 0;

	cycles((players[0]->char_old != 0u) ? 34 : 36);
	if (players[0]->char_old == 0u)
	{
		cycles((players[0]->char_akuma != 0u) ? 22 : 24);
		if (players[0]->char_akuma == 0u)
		{
			const ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);    /* (player 1) */
			cycles(26);
			super_meter_shown_step(player);
			const uint16_t value = players[0]->special_meter_shown;
			cycles(50);
			const uint32_t header = sprite::header_e000(0xE010u, 0x24u) | 0x2000u;
			cycles((value == 0u) ? 34 : 36);
			bar_draw(super_bar_p1, value == 0u, value, super_bars_p1_gate_data[player->special_meter_shown & 0xFu], 0x708FB0u + 0x2D0u, header, left);

			uint16_t text_y = 0u;
			cycles((players[0]->special_meter == 0x30u) ? 46 : 44);
			if (players[0]->special_meter == 0x30u)
			{
				text_y = 0x23u;
				cycles(16);
			}
			else
			{
				players[0]->super_meter_state = 0u;
				players[0]->super_hud_step = 0u;
				cycles(58);
			}
			cycles(18);
			const uint32_t text_header = sprite::header_e000(0xE022u, text_y);
			cycles(42);
			const uint32_t colour = frame_phase_lookup();
			cycles(18);
			jump_word = super_meter_state_dispatch((uint16_t)colour, text_header, 0x708FB0u + 0x328u, 0x708FB0u + 0x207378u, player, text_row, gauge_index, gauge_tile);
		}
	}
	cycles((players[1]->char_old != 0u) ? 22 : 24);
	if (players[1]->char_old == 0u)
	{
		cycles((players[1]->char_akuma != 0u) ? 22 : 24);
		if (players[1]->char_akuma == 0u)
		{
			const ram_ptr<struct player> player = pointer_to(0xFFFF884Eu);    /* (player 2) */
			cycles(26);
			super_meter_shown_step(player);
			const uint16_t value = players[1]->special_meter_shown;
			cycles(70);
			const uint32_t header = sprite::header_e000(0xE160u, 0x24u) | 0x2000u;
			cycles((value == 0u) ? 26 : 28);
			bar_draw(super_bar_p2, value == 0u, value, super_bars_p1_gate_data[player->special_meter_shown & 0xFu], 0x7092A8u, header, left);

			uint16_t text_y = 0u;
			cycles((players[1]->special_meter == 0x30u) ? 46 : 44);
			if (players[1]->special_meter == 0x30u)
			{
				text_y = 0x23u;
				cycles(8);
			}
			else
			{
				players[1]->super_meter_state = 0u;
				players[1]->super_hud_step = 0u;
				cycles(50);
			}
			cycles(26);
			const uint32_t text_header = sprite::header_e000(0xE152u, text_y);
			cycles(42);
			const uint32_t colour = frame_phase_lookup();
			cycles(18);
			jump_word = super_meter_state_dispatch((uint16_t)colour, text_header, 0x708FB0u + 0x370u, 0x708FB0u + 0x2073C0u, player, text_row, gauge_index, gauge_tile);
		}
	}
	cycles(10);
	objram_copy_req_post();
}

/* The full super bar's display by the player's super_meter_state (the table at 0x010926): the "SUPER"
   text growing in, holding, then flashing with the gauge. 'attributes' the text's attributes, 'text_header' its header, 'slot' and
   'copy_slot' its sprites in both object RAM copies. 'attributes' the text's attributes (the original's D0). 'text_header'
   the text's header (the original's D5). 'slot' the text's sprites in the object RAM (the original's A0).
   'copy_slot' the same in its copy (the original's A1). 'jump_word' the state dispatch's jump table word (the
   original's D1). 'text_row' the text's offset table row handed to the flash (the original's D2). 'gauge_index' the
   gauge's last sprite index (6) as the gauge leaves it (the original's D3). 'gauge_tile' the gauge's last sprite
   tile as the gauge leaves it (the original's D4). */
uint32_t super_meter_state_dispatch(uint16_t attributes, uint32_t text_header, uint32_t slot, uint32_t copy_slot, ram_ptr<struct player> player, uint32_t &text_row, uint32_t &gauge_index, uint32_t &gauge_tile)
{
	uint32_t jump_word = 0;
	const uint32_t state = player->super_meter_state;

	jump_word = super_meter_state_dispatch_table[state / 2u];
	cycles(44);
	switch (state)
	{
	case 0:
		super_hud_phase_grow(attributes, text_header, slot, copy_slot, player, text_row, gauge_index, gauge_tile);
		return jump_word;
	case 2:
		super_hud_phase_hold(attributes, text_header, slot, copy_slot, player, text_row, gauge_index, gauge_tile);
		return jump_word;
	case 4:
		super_hud_phase_cycle(attributes, text_header, slot, copy_slot, player, text_row, gauge_index, gauge_tile);
		return jump_word;
	default:
		invalid_jump(super_meter_state_dispatch_table_ADDRESS + (int16_t)jump_word);
	}
	return jump_word;
}

/* The text growing in: its step (super_hud_step's high byte) up; from 0xF on, moves on to the hold (its
   count 0x10) and holds; else draws the text by its step and the gauge. 'attributes' the text's attributes (the
   original's D0). 'text_header' the text's header (the original's D5). 'slot' the text's sprites in the object RAM
   (the original's A0). 'copy_slot' the same in its copy (the original's A1). 'text_row' the text's offset table row
   handed to the flash (the original's D2). 'gauge_index' the gauge's last sprite index (6) as the gauge leaves it
   (the original's D3). 'gauge_tile' the gauge's last sprite tile as the gauge leaves it (the original's D4). */
void super_hud_phase_grow(uint16_t attributes, uint32_t text_header, uint32_t slot, uint32_t copy_slot, ram_ptr<struct player> player, uint32_t &text_row, uint32_t &gauge_index, uint32_t &gauge_tile)
{
	player->super_hud_step = (player->super_hud_step & 0xFFu) | (((uint8_t)(player->super_hud_step >> 8u) + 1u & 0xFFu) << 8u);
	const uint8_t step = (uint8_t)(player->super_hud_step >> 8u);
	cycles((int8_t)step < 0xF ? 42 : 40);
	if ((int8_t)step >= 0xF)
	{
		player->super_meter_state += 2u;
		player->super_hud_step &= 0xFFu;
		player->super_hud_step = (player->super_hud_step & 0xFF00u) | 0x10u;
		cycles(58);
		super_hud_phase_hold(attributes, text_header, slot, copy_slot, player, text_row, gauge_index, gauge_tile);
		return;
	}
	text_row = (uint16_t)((uint8_t)(player->super_hud_step >> 8u) * 2u);
	cycles(38);
	super_text_flash(attributes, (uint16_t)text_row, text_header, slot, copy_slot);
	cycles(14);
	super_gauge_setup(0u, player, gauge_index, gauge_tile);
}

/* Moves the header's x by 'by' (within its nine bits). */
static uint32_t header_x_shifted(uint32_t header, uint16_t by)
{
	const uint32_t x = (uint16_t)((((header << 16) | (header >> 16)) & 0x1FFu) - by) & 0x1FFu;
	return (header & ~0x1FF0000u) | (x << 16) | (x >> 16);
}

/* The text holding: counts its hold (super_hud_step's low byte) down, then moves on to the flashing; draws
   the text shaken by the hold's table and the gauge. 'attributes' the text's attributes (the original's D0).
   'text_header' the text's header (the original's D5). 'slot' the text's sprites in the object RAM (the original's
   A0). 'copy_slot' the same in its copy (the original's A1). 'text_row' the text's offset table row handed to the
   flash (the original's D2). 'gauge_index' the gauge's last sprite index (6) as the gauge leaves it (the original's
   D3). 'gauge_tile' the gauge's last sprite tile as the gauge leaves it (the original's D4). */
void super_hud_phase_hold(uint16_t attributes, uint32_t text_header, uint32_t slot, uint32_t copy_slot, ram_ptr<struct player> player, uint32_t &text_row, uint32_t &gauge_index, uint32_t &gauge_tile)
{
	const uint8_t hold = (uint8_t)player->super_hud_step;
	player->super_hud_step = (player->super_hud_step & 0xFF00u) | (hold - 1u & 0xFFu);
	cycles((hold != 1u) ? 26 : 24);
	if (hold == 1u)
	{
		player->super_meter_state += 2u;
		player->super_hud_step = 0u;
		cycles(32);
	}
	const uint16_t shake = super_hud_phase_hold_data[(uint8_t)player->super_hud_step];
	const uint32_t x = (uint16_t)((((text_header << 16) | (text_header >> 16)) & 0x1FFu) - shake) & 0x1FFu;
	text_header = header_x_shifted(text_header, shake);
	text_row = 0x20u;
	cycles(120);
	super_text_flash(attributes, (uint16_t)text_row, text_header, slot, copy_slot);
	cycles(14);
	gauge_index = x;
	super_gauge_setup(0u, player, gauge_index, gauge_tile);
}

/* The text flashing: its step (super_hud_step) on through 0x80; draws the text and the gauge (its sprite
   0x29 every other frame while the meter is full). 'attributes' the text's attributes (the original's D0).
   'text_header' the text's header (the original's D5). 'slot' the text's sprites in the object RAM (the original's
   A0). 'copy_slot' the same in its copy (the original's A1). 'text_row' the text's offset table row handed to the
   flash (the original's D2). 'gauge_index' the gauge's last sprite index (6) as the gauge leaves it (the original's
   D3). 'gauge_tile' the gauge's last sprite tile as the gauge leaves it (the original's D4). */
void super_hud_phase_cycle(uint16_t attributes, uint32_t text_header, uint32_t slot, uint32_t copy_slot, ram_ptr<struct player> player, uint32_t &text_row, uint32_t &gauge_index, uint32_t &gauge_tile)
{
	player->super_hud_step++;
	player->super_hud_step &= 0x7Fu;
	text_row = 0x20u;
	cycles(58);
	super_text_flash(attributes, (uint16_t)text_row, text_header, slot, copy_slot);
	cycles((player->special_meter != 0x30u) ? 34 : 32);
	if (player->special_meter == 0x30u)
	{
		const uint8_t frame = frame_number;
		cycles((frame & 1u) != 0u ? 26 : 24);
		if ((frame & 1u) == 0u)
		{
			cycles(8);
			super_gauge_setup(0x29u, player, gauge_index, gauge_tile);
			return;
		}
	}
	super_gauge_setup(0u, player, gauge_index, gauge_tile);
}

/* Draws the super gauge's four sprites (super_gauge_tile_record) at its player's place (x 0xE026, 0xE156
   for player 2; one on every other two frames), 0x10 apart from 0x20 back; its header's y 'y'. D3 the
   last's index (6), D4 its tile. 'y' its header's y (the original's D6). 'gauge_index' the gauge's last sprite index
   (6) as the gauge leaves it (the original's D3). 'gauge_tile' the gauge's last sprite tile as the gauge leaves it
   (the original's D4). */
void super_gauge_setup(uint16_t y, ram_ptr<struct player> player, uint32_t &gauge_index, uint32_t &gauge_tile)
{
	uint32_t x = 0xE026u;
	uint32_t slot = 0x709300u;
	uint32_t copy_slot = 0x910350u;

	cycles((0xFFFF844Eu == address_of(player)) ? 68 : 66);
	if (0xFFFF844Eu != address_of(player))    /* (player 2) */
	{
		x = 0xE156u;
		slot = 0x709348u;
		copy_slot = 0x910398u;
		cycles(44);
	}
	const uint8_t phase = (frame_number & 3u) >> 1;
	cycles((phase == 0u) ? 42 : 40);
	if (phase != 0u)
	{
		x = (uint16_t)(x + 1u);
		cycles(4);
	}
	cycles(20);
	const uint32_t header = sprite::header_e000(x, y);

	uint32_t ignored = 0;
	cycles(26);
	uint32_t sprite_header = super_record_shift_x(header, 0x20u);
	cycles(22);
	ignored = super_gauge_tile_record(0u, sprite_header, player, slot, copy_slot);
	cycles(26);
	sprite_header = super_record_shift_x(header, 0x10u);
	cycles(22);
	ignored = super_gauge_tile_record(2u, sprite_header, player, slot, copy_slot);
	cycles(26);
	sprite_header = super_record_shift_x(header, 0u);
	cycles(22);
	ignored = super_gauge_tile_record(4u, sprite_header, player, slot, copy_slot);
	cycles(26);
	sprite_header = super_record_shift_x(header, 0xFFF0u);
	gauge_index = 6u;
	cycles(4);
	gauge_tile = super_gauge_tile_record((uint16_t)gauge_index, sprite_header, player, slot, copy_slot);
}

/* Puts a gauge sprite in both object RAM copies (A0, A1; each steps on 8): the header d6, its tile by
   the player's step (in eights) and d3, attributes 0x15. D4 the tile. 'part' the sprite's offset in its step's tiles
   (0, 2, 4, 6) (the original's D3). 'header' the sprite's header (the original's D6). 'gauge_tile' the tile put (the
   original's D4). 'slot_cursor' the object RAM sprite cursor, stepped on 8 (the original's A0). 'copy_cursor' the
   copy's sprite cursor, stepped on 8 (the original's A1). */
uint32_t super_gauge_tile_record(uint16_t part, uint32_t header, ram_ptr<struct player> player, uint32_t &slot_cursor, uint32_t &copy_cursor)
{
	uint32_t gauge_tile = 0;
	const uint32_t slot = slot_cursor;
	const uint32_t copy_slot = copy_cursor;
	const uint16_t index = (uint16_t)((uint16_t)((player->super_hud_step >> 3) << 3) + part);
	const uint32_t tile = super_gauge_tile_record_data[(int16_t)index / 2];

	io_write32(slot, header);
	io_write32(copy_slot, header);
	io_write16(slot + 4u, tile);
	io_write16(copy_slot + 4u, tile);
	io_write16(slot + 6u, 0x15u);
	io_write16(copy_slot + 6u, 0x15u);
	cycles(138);
	gauge_tile = tile;
	slot_cursor = slot + 8u;
	copy_cursor = copy_slot + 8u;
	return gauge_tile;
}

/* The header 'base_header' with its x moved back by 'by'. 'base_header' the header shifted (the original's D5). 'by' how far back
   its x moves (the original's D6). */
uint32_t super_record_shift_x(uint32_t base_header, uint16_t by)
{
	uint32_t header_copy = 0;
	header_copy = base_header;
	const uint32_t header = header_x_shifted(header_copy, by);
	cycles(84);
	return header;
}

/* Draws the "SUPER" text's five letters (0x80D3, 0x80D5, 0x80D0, 0x80C5, 0x80D2) in both object RAM copies
   (a0, 'copy_slot'), each placed by super_text_offset (d2 its row, the letters 0x28 apart) from the header d5, its
   attributes 'attributes'. 'attributes' the letters' attributes (the original's D0). 'row' the offset table's row (bytes) (the
   original's D2). 'text_header' the text's header (the original's D5). 'slot' the letters' sprites in the object RAM
   (the original's A0). 'copy_slot' the same in its copy (the original's A1). */
void super_text_flash(uint16_t attributes, uint16_t row, uint32_t text_header, uint32_t slot, uint32_t copy_slot)
{
	uint32_t header_base = 0, letter_cursor = 0, copy_cursor = 0;
	header_base = text_header;
	letter_cursor = slot;
	copy_cursor = copy_slot;
	static const uint16_t letters[5] = { 0x80D3u, 0x80D5u, 0x80D0u, 0x80C5u, 0x80D2u };

	cycles(30);
	for (uint16_t letter = 0; letter < 5u; letter++)
	{
		if (letter != 0u)
			cycles(94);
		const uint32_t header = super_text_offset(row, (uint16_t)(letter * 0x28u), header_base);
		io_write32(letter_cursor, header);
		io_write32(copy_cursor, header);
		io_write16(letter_cursor + 4u, letters[letter]);
		io_write16(copy_cursor + 4u, letters[letter]);
		io_write16(letter_cursor + 6u, attributes);
		io_write16(copy_cursor + 6u, attributes);
		letter_cursor += 8u;
		copy_cursor += 8u;
	}
	cycles(80);
}

/* The text's attributes this frame: from a table of 16 by the frame number's low nibble. */
uint32_t frame_phase_lookup(void)
{
	const uint32_t colour = frame_phase_lookup_data[(uint16_t)((frame_number & 0xFu) * 2u) / 2u];
	cycles(58);
	return colour;
}

/* The header 'text_header' with its x moved back by the text table's word at 'letter_offset' + 'row' (bytes). 'row' the offset table's row
   (bytes) (the original's D2). 'letter_offset' the letter's offset in the row (bytes) (the original's D3).
   'text_header' the text's header (the original's D5). */
uint32_t super_text_offset(uint16_t row, uint16_t letter_offset, uint32_t text_header)
{
	uint32_t header_copy = 0;
	header_copy = text_header;
	const uint16_t by = TABLE16(super_text_offset_data, (uint32_t)letter_offset + row);
	const uint32_t header = header_x_shifted(header_copy, by);
	cycles(110);
	return header;
}

/* Steps the player's meter shown (special_meter_shown) one toward its meter (special_meter), so the bar
   drawn chases the live meter a unit a frame. */
void super_meter_shown_step(ram_ptr<struct player> player)
{
	const uint8_t shown = player->special_meter_shown;
	const uint8_t meter = player->special_meter;
	const bool above = (uint8_t)(shown - meter) >> 7 == 0u;

	cycles((shown == meter) ? 34 : 32);
	if (shown == meter)
	{
		cycles(16);
		return;
	}
	cycles(above ? 10 : 8);
	if (above)
	{
		player->special_meter_shown--;
		cycles(32);
		return;
	}
	player->special_meter_shown++;
	cycles(16);
	cycles(16);
}
