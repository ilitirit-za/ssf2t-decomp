/**
 *    Name:        scenes/stage_scenery.cpp
 *    Description: the stages' scenery at the game's end (the object of type 0x1D, by its piece): each stage's
 *                 step, which starts the scenery, shows the winner's quotes and frames until the player record
 *                 it watches gives its cue, waits for the scene's cue, then draws its exit and frees itself
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{

/* A stage's show step (substate SHOW): the code differs by stage. */
using show_step = void (*)(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object);

/* What a stage's scenery step differs by: its two jump tables, its start (in stage_scenery_1d) and its show
   step. The rest is the same code at every stage's place in the original. */
struct stage_code
{
	const uint16_t *states;               /* the step's table, by the object state */
	uint32_t states_address;
	void (stage_scenery_1d::*init)(uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &winner_addr);
	const uint16_t *substates;            /* RUN's table, by the substate */
	uint32_t substates_address;
	show_step show;
};

/* The cue of the player record the object watches (its obj_work_88): the byte at +0x3A5. 'watched_record' the watched
   player record's address (the original's A4). */
uint8_t watched_cue(ram_ptr<struct object> object, uint32_t &watched_record)
{
	watched_record = (int16_t)object->obj_work_88;
	return mem_read8(watched_record + 0x3A5u);
}

/* The exit's first step (entry 0x0 of stage_scenery_ryu_state_2_sub_4's table at 0x0BE2FE, shared by every
   stage): moves on with the timers at 8 and 2, draws the sprites (stage_scenery_sprites_put), and below bank
   0xA the piece's exit frame (stage_scenery_ryu_state_2_sub_4_04_0_data), unless it is negative. 'last_attr' the
   sprites' attribute word, left as the frame put leaves it (the original's D1). 'frame_x' handed through to the
   frame put (the original's D2). 'frame_y' handed through to the frame put (the original's D3). 'last_part_x' handed
   through to the frame put (the original's D4). */
void exit_sprites(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x)
{
	object->step += 2u;
	object->timer = 8u;
	object->timer_b = 2u;
	cycles(66);
	last_attr = stage_scenery_1d(object).stage_scenery_sprites_put(last_attr);
	cycles((object->stage_scenery_1d.bank_byte >= 0xAu) ? 30 : 28);
	if (object->stage_scenery_1d.bank_byte < 0xAu)
	{
		const uint8_t frame = stage_scenery_ryu_state_2_sub_4_04_0_data[object->stage_scenery_1d.piece];
		cycles((int8_t)frame < 0 ? 36 : 34);
		if ((int8_t)frame >= 0)
		{
			cycles(10);
			frame_x = sprite::frame_put(frame, last_attr, frame_y, last_part_x);
			return;
		}
	}
	cycles(16);
}

/* The exit's second step (entry 0x2 of the same table): every 8 frames counts timer_b down, and moves the
   object on to its end (state FREE) when it goes negative; else draws the sprites again. 'last_attr' the sprites'
   attribute word, handed back as the sprite put leaves it (the original's D1). */
uint32_t exit_sprites_redraw(uint32_t last_attr, ram_ptr<struct object> object)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->timer = 8u;
		const uint8_t count = object->timer_b - 1u;
		object->timer_b = count;
		cycles((int8_t)count < 0 ? 42 : 40);
		if ((int8_t)count < 0)
		{
			object->state += 2u;
			cycles(32);
			return last_attr;
		}
	}
	cycles(10);
	return stage_scenery_1d(object).stage_scenery_sprites_put(last_attr);
}

/* The exit (substate EXIT, entry 0x4 of each stage's RUN table, one code in the original), by object->step.
   substate's high byte joins the index, as in the original (it is zero). 'last_attr' the last sprite part attributes
   the drawing leaves (the original's D1). 'frame_x' the sprite frame's x the drawing leaves (the original's D2).
   'frame_y' the sprite frame's y the drawing leaves, in its low word (the original's D3). 'last_part_x' the last
   sprite part's x the drawing leaves, in its low word (the original's D4). */
void exit_step(uint16_t substate, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x)
{
	using namespace stage_scenery;
	uint32_t attr_word = last_attr;
	uint32_t frame_row = frame_y;
	uint32_t part_x = last_part_x;

	const uint16_t step = (uint16_t)((substate & ~0xFFu) | object->step);
	set_low_word(attr_word, stage_scenery_ryu_state_2_sub_4_table[step / 2u]);
	cycles(40);
	switch (step)
	{
	case EXIT_SPRITES:
		exit_sprites(object, attr_word, frame_x, frame_row, part_x);
		break;
	case EXIT_REDRAW:
		attr_word = exit_sprites_redraw(attr_word, object);
		break;
	default:
		invalid_jump(stage_scenery_ryu_state_2_sub_4_table_ADDRESS + (int16_t)attr_word);
	}
	last_attr = attr_word;
	set_low_word(frame_y, frame_row);
	set_low_word(last_part_x, part_x);
}

/* Waits for the scene's cue (substate WAIT_CUE, one code at every stage's place in the original), then moves
   on to the exit. */
void wait_cue(ram_ptr<struct object> object)
{
	const uint8_t cue = scene_cue;
	cycles((cue == 0u) ? 22 : 20);
	if (cue != 0u)
	{
		object->substate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* State RUN (entry 0x2 of each stage's table, one code in the original but for its table and show step), by
   the substate: show, wait for the scene's cue, exit. 'last_attr' the last sprite part attributes the drawing leaves
   (the original's D1). 'frame_x' the sprite frame's x the drawing leaves (the original's D2). 'frame_y' the sprite
   frame's y the drawing leaves, in its low word (the original's D3). 'last_part_x' the last sprite part's x the
   drawing leaves, in its low word (the original's D4). 'left_object' the watched player record, left as the spawned
   flash or the picked quote (the original's A4). */
void run(uint16_t state, ram_ptr<struct object> object, const stage_code &stage, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	using namespace stage_scenery;
	uint32_t attr_word = last_attr;
	uint32_t frame_row = frame_y;
	uint32_t part_x = last_part_x;

	const uint16_t substate = (uint16_t)((state & ~0xFFu) | object->substate);
	set_low_word(attr_word, stage.substates[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SHOW:
		stage.show(object, attr_word, frame_x, frame_row, part_x, left_object);
		break;
	case WAIT_CUE:
		wait_cue(object);
		break;
	case EXIT:
		exit_step(substate, object, attr_word, frame_x, frame_row, part_x);
		break;
	default:
		invalid_jump(stage.substates_address + (int16_t)attr_word);
	}
	last_attr = attr_word;
	set_low_word(frame_y, frame_row);
	set_low_word(last_part_x, part_x);
}

/* A stage's scenery step (one code at every stage's place in the original but for its tables, start and
   show step), by the object state: start, run, and the end, which frees the object's slot (entry 0x4 of
   every stage's table, also at 0x6). piece_x4's high byte joins the index, as in the original (it is zero: the
   piece times 4). 'last_attr' left holding the step's jump offset as the state handlers leave it (the original's
   D1). 'frame_x' handed through to the state handlers (the original's D2). 'frame_y' word whose low half receives
   the handlers' frame y (the original's D3). 'last_part_x' word whose low half receives the handlers' last part x
   (the original's D4). 'left_object' handed through to the state handlers (the original's A4). */
void scenery_step(uint16_t piece_x4, ram_ptr<struct object> object, const stage_code &stage, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	using namespace stage_scenery;
	uint32_t attr_word = last_attr;
	uint32_t frame_row = frame_y;
	uint32_t part_x = last_part_x;

	const uint16_t state = (uint16_t)((piece_x4 & ~0xFFu) | object->state);
	set_low_word(attr_word, stage.states[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		(stage_scenery_1d(object).*stage.init)(attr_word, frame_x, frame_row, part_x, left_object);
		break;
	case RUN:
		run(state, object, stage, attr_word, frame_x, frame_row, part_x, left_object);
		break;
	case FREE:
	case FREE_2:
		cycles(10);
		obj8_free(address_of(object));
		break;
	default:
		invalid_jump(stage.states_address + (int16_t)attr_word);
	}
	last_attr = attr_word;
	set_low_word(frame_y, frame_row);
	set_low_word(last_part_x, part_x);
}

/* The show of the stages with a quote frame table (Guile's, Ken's, Zangief's, Dhalsim's, Sagat's, Balrog's,
   Cammy's, Fei Long's; Ryu's after its own test): until the quote's timer runs out, waits for the watched
   record's cue, then moves on, spawns the flash (spawn_scenery_flash) and draws the object's frame and the
   sprite frame cue_frame; when the timer runs out, picks the next quote and draws the next frame with its
   palette and its sprite frame from quote_frames (by the frame index). 'last_attr' the last sprite part attributes
   the drawing leaves (the original's D1). 'frame_x' the sprite frame's x the drawing leaves (the original's D2).
   'frame_y' the sprite frame's y the drawing leaves, in its low word (the original's D3). 'last_part_x' the last
   sprite part's x the drawing leaves, in its low word (the original's D4). 'left_object' the watched player record,
   left as the spawned flash or the picked quote (the original's A4). */
void show_framed(ram_ptr<struct object> object, uint16_t cue_frame, const uint16_t *quote_frames, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	uint32_t frame_row = 0, part_x = 0, ignored = 0;

	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		const uint8_t cue = watched_cue(object, left_object);
		cycles((cue == 0u) ? 34 : 32);
		if (cue == 0u)
		{
			cycles(16);
			return;
		}
		object->substate += 2u;
		cycles(34);
		left_object = address_of(spawn_scenery_flash(pointer_to(left_object)));
		cycles(18);
		last_attr = stage_scenery_1d(object).char_frame_put(ignored, frame_row, part_x);
		cycles(18);
		frame_x = sprite::frame_put(cue_frame, last_attr, frame_row, part_x);
		set_low_word(frame_y, frame_row);
		set_low_word(last_part_x, part_x);
		return;
	}
	cycles(18);
	left_object = address_of(winner_quote_pick(object));
	cycles(18);
	stage_scenery_1d(object).char_frame_put_palette(ignored, frame_x, frame_row, part_x);
	last_attr = (uint16_t)(object->stage_scenery_1d.frame_index * 2u);
	const uint16_t frame = quote_frames[(int16_t)last_attr / 2];
	cycles(40);
	frame_x = sprite::frame_put(frame, last_attr, frame_row, part_x);
	set_low_word(frame_y, frame_row);
	set_low_word(last_part_x, part_x);
}

/* The show of the stages without sprite frames (E. Honda's, Blanka's, M. Bison's, Vega's, T. Hawk's): as
   show_framed, but the cue draws only the object's frame, and the quote's end only the next frame with its
   palette. 'last_attr' the last sprite part attributes the drawing leaves (the original's D1). 'frame_x' the sprite
   frame's x the drawing leaves (the original's D2). 'frame_y' the sprite frame's y the drawing leaves, in its low
   word (the original's D3). 'last_part_x' the last sprite part's x the drawing leaves, in its low word (the
   original's D4). 'left_object' the watched player record, left as the spawned flash or the picked quote (the
   original's A4). */
void show_plain(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	uint32_t frame_row = 0, part_x = 0;

	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		cycles(18);
		left_object = address_of(winner_quote_pick(object));
		cycles(10);
		stage_scenery_1d(object).char_frame_put_palette(last_attr, frame_x, frame_row, part_x);
		set_low_word(frame_y, frame_row);
		set_low_word(last_part_x, part_x);
		return;
	}
	const uint8_t cue = watched_cue(object, left_object);
	cycles((cue == 0u) ? 34 : 32);
	if (cue == 0u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	cycles(34);
	left_object = address_of(spawn_scenery_flash(pointer_to(left_object)));
	cycles(10);
	last_attr = stage_scenery_1d(object).char_frame_put(frame_x, frame_row, part_x);
	set_low_word(frame_y, frame_row);
	set_low_word(last_part_x, part_x);
}

/* Ryu's stage's show (entry 0x0 of stage_scenery_ryu_state_2's table at 0x0BDA7C): from bank 0xA on, only
   waits for the watched record's cue, then moves on and spawns the flash; below it, show_framed with sprite
   frame 0x1A. 'last_attr' the last sprite part attributes the drawing leaves (the original's D1). 'frame_x' the
   sprite frame's x the drawing leaves (the original's D2). 'frame_y' the sprite frame's y the drawing leaves, in its
   low word (the original's D3). 'last_part_x' the last sprite part's x the drawing leaves, in its low word (the
   original's D4). 'left_object' the watched player record, left as the spawned flash or the picked quote (the
   original's A4). */
void ryu_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	cycles((object->stage_scenery_1d.bank_byte < 0xAu) ? 26 : 24);
	if (object->stage_scenery_1d.bank_byte >= 0xAu)
	{
		const uint8_t cue = watched_cue(object, left_object);
		cycles((cue == 0u) ? 34 : 32);
		if (cue == 0u)
		{
			cycles(16);
			return;
		}
		object->substate += 2u;
		cycles(26);
		left_object = address_of(spawn_scenery_flash(pointer_to(left_object)));
		return;
	}
	show_framed(object, 0x1Au, stage_scenery_ryu_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

/* Chun-Li's stage's show (entry 0x0 of stage_scenery_chun_state_2's table at 0x0BDD28): when the quote's
   timer runs out, picks the next quote and draws the next frame with its palette, and then (every frame)
   waits for the watched record's cue as show_plain does. 'last_attr' the last sprite part attributes the drawing
   leaves (the original's D1). 'frame_x' the sprite frame's x the drawing leaves (the original's D2). 'frame_y' the
   sprite frame's y the drawing leaves, in its low word (the original's D3). 'last_part_x' the last sprite part's x
   the drawing leaves, in its low word (the original's D4). 'left_object' the watched player record, left as the
   spawned flash or the picked quote (the original's A4). */
void chun_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	uint32_t frame_row = frame_y;
	uint32_t part_x = last_part_x;

	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		cycles(18);
		winner_quote_pick(object);
		cycles(18);
		stage_scenery_1d(object).char_frame_put_palette(last_attr, frame_x, frame_row, part_x);
	}
	uint32_t record = 0;
	const uint8_t cue = watched_cue(object, record);
	cycles((cue == 0u) ? 54 : 52);
	if (cue == 0u)
		cycles(16);
	else
	{
		object->substate += 2u;
		cycles(34);
		record = address_of(spawn_scenery_flash(pointer_to(record)));
		cycles(10);
		last_attr = stage_scenery_1d(object).char_frame_put(frame_x, frame_row, part_x);
	}
	set_low_word(frame_y, frame_row);
	set_low_word(last_part_x, part_x);
	left_object = record;
}

/* Dee Jay's stage's show (entry 0x0 of stage_scenery_deejay_state_2's table at 0x0BE278): as show_framed,
   but the cue draws sprite frames 0x2A and 0x2D, and the quote's end two sprite frames: the frame index's in
   deejay_show_data (0x2A for a zero) and in stage_scenery_deejay_show_sprite_frame. 'last_attr' the
   last sprite part attributes the drawing leaves (the original's D1). 'frame_x' the sprite frame's x the drawing
   leaves (the original's D2). 'frame_y' the sprite frame's y the drawing leaves, in its low word (the original's
   D3). 'last_part_x' the last sprite part's x the drawing leaves, in its low word (the original's D4). 'left_object'
   the watched player record, left as the spawned flash or the picked quote (the original's A4). */
void deejay_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	uint32_t attr_word = 0, frame_row = 0, part_x = 0, ignored = 0, put_x = 0;

	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		const uint8_t cue = watched_cue(object, left_object);
		cycles((cue == 0u) ? 34 : 32);
		if (cue == 0u)
		{
			cycles(16);
			return;
		}
		object->substate += 2u;
		cycles(34);
		left_object = address_of(spawn_scenery_flash(pointer_to(left_object)));
		cycles(18);
		attr_word = stage_scenery_1d(object).char_frame_put(put_x, frame_row, part_x);
		cycles(26);
		put_x = sprite::frame_put(0x2Au, attr_word, frame_row, part_x);
		cycles(18);
		frame_x = sprite::frame_put(0x2Du, attr_word, frame_row, part_x);
		last_attr = attr_word;
		set_low_word(frame_y, frame_row);
		set_low_word(last_part_x, part_x);
		return;
	}
	cycles(18);
	left_object = address_of(winner_quote_pick(object));
	cycles(18);
	stage_scenery_1d(object).char_frame_put_palette(ignored, frame_x, frame_row, part_x);
	attr_word = (uint16_t)(object->stage_scenery_1d.frame_index * 2u);
	const uint16_t first = deejay_show_data[(int16_t)attr_word / 2];
	uint16_t frame = first;
	cycles((first != 0u) ? 40 : 38);
	if (first == 0u)
	{
		frame = 0x2Au;
		cycles(8);
	}
	cycles(18);
	put_x = sprite::frame_put(frame, attr_word, frame_row, part_x);
	set_low_word(attr_word, object->stage_scenery_1d.frame_index);
	set_low_word(attr_word, attr_word * 2u);
	frame = stage_scenery_deejay_show_sprite_frame[(int16_t)attr_word / 2];
	cycles(40);
	frame_x = sprite::frame_put(frame, attr_word, frame_row, part_x);
	last_attr = attr_word;
	set_low_word(frame_y, frame_row);
	set_low_word(last_part_x, part_x);
}

/* The stages with a quote frame table: show_framed with their cue's sprite frame and table. 'last_attr' the last
   sprite part attributes the drawing leaves (the original's D1). 'frame_x' the sprite frame's x the drawing leaves
   (the original's D2). 'frame_y' the sprite frame's y the drawing leaves, in its low word (the original's D3).
   'last_part_x' the last sprite part's x the drawing leaves, in its low word (the original's D4). 'left_object' the
   watched player record, left as the spawned flash or the picked quote (the original's A4). */
void guile_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	show_framed(object, 0x1Eu, stage_scenery_guile_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void ken_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	show_framed(object, 0x3Au, stage_scenery_ken_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void zangief_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	show_framed(object, 0x3Fu, stage_scenery_zangief_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void dhalsim_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	show_framed(object, 0x24u, stage_scenery_dhalsim_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void sagat_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	show_framed(object, 0x26u, stage_scenery_sagat_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void boxer_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	show_framed(object, 0x33u, stage_scenery_boxer_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void cammy_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	show_framed(object, 0x11u, stage_scenery_cammy_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void fei_show(ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	show_framed(object, 0x37u, stage_scenery_fei_show_sprite_frame, last_attr, frame_x, frame_y, last_part_x, left_object);
}

} // namespace

/* Each stage's scenery step (called by stage_scenery_1d::c86_route by the object's piece): scenery_step with
   the stage's tables, start and show. 'last_attr' the last sprite part attributes the drawing leaves (the original's
   D1). 'frame_x' the sprite frame's x the drawing leaves (the original's D2). 'frame_y' the sprite frame's y the
   drawing leaves, in its low word (the original's D3). 'last_part_x' the last sprite part's x the drawing leaves, in
   its low word (the original's D4). 'left_object' the watched player record, left as the spawned flash or the picked
   quote (the original's A4). */
void stage_scenery::ryu(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_ryu_table, stage_scenery_ryu_table_ADDRESS, &stage_scenery_1d::stage_scenery_ryu_init,
		stage_scenery_ryu_state_2_table, stage_scenery_ryu_state_2_table_ADDRESS, ryu_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::honda(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_honda_table, stage_scenery_honda_table_ADDRESS, &stage_scenery_1d::stage_scenery_honda_init,
		stage_scenery_honda_state_2_table, stage_scenery_honda_state_2_table_ADDRESS, show_plain };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::blanka(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_blanka_table, stage_scenery_blanka_table_ADDRESS, &stage_scenery_1d::stage_scenery_blanka_init,
		stage_scenery_blanka_state_2_table, stage_scenery_blanka_state_2_table_ADDRESS, show_plain };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::guile(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_guile_table, stage_scenery_guile_table_ADDRESS, &stage_scenery_1d::stage_scenery_guile_init,
		stage_scenery_guile_state_2_table, stage_scenery_guile_state_2_table_ADDRESS, guile_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::ken(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_ken_table, stage_scenery_ken_table_ADDRESS, &stage_scenery_1d::stage_scenery_ken_init,
		stage_scenery_ken_state_2_table, stage_scenery_ken_state_2_table_ADDRESS, ken_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::chun(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_chun_table, stage_scenery_chun_table_ADDRESS, &stage_scenery_1d::stage_scenery_chun_init,
		stage_scenery_chun_state_2_table, stage_scenery_chun_state_2_table_ADDRESS, chun_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::zangief(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_zangief_table, stage_scenery_zangief_table_ADDRESS, &stage_scenery_1d::stage_scenery_zangief_init,
		stage_scenery_zangief_state_2_table, stage_scenery_zangief_state_2_table_ADDRESS, zangief_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::dhalsim(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_dhalsim_table, stage_scenery_dhalsim_table_ADDRESS, &stage_scenery_1d::stage_scenery_dhalsim_init,
		stage_scenery_dhalsim_state_2_table, stage_scenery_dhalsim_state_2_table_ADDRESS, dhalsim_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::dictator(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_dictator_table, stage_scenery_dictator_table_ADDRESS, &stage_scenery_1d::stage_scenery_dictator_init,
		stage_scenery_dictator_state_2_table, stage_scenery_dictator_state_2_table_ADDRESS, show_plain };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::sagat(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_sagat_table, stage_scenery_sagat_table_ADDRESS, &stage_scenery_1d::stage_scenery_sagat_init,
		stage_scenery_sagat_state_2_table, stage_scenery_sagat_state_2_table_ADDRESS, sagat_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::boxer(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_boxer_table, stage_scenery_boxer_table_ADDRESS, &stage_scenery_1d::stage_scenery_boxer_init,
		stage_scenery_boxer_state_2_table, stage_scenery_boxer_state_2_table_ADDRESS, boxer_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::claw(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_claw_table, stage_scenery_claw_table_ADDRESS, &stage_scenery_1d::stage_scenery_claw_init,
		stage_scenery_claw_state_2_table, stage_scenery_claw_state_2_table_ADDRESS, show_plain };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::cammy(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_cammy_table, stage_scenery_cammy_table_ADDRESS, &stage_scenery_1d::stage_scenery_cammy_init,
		stage_scenery_cammy_state_2_table, stage_scenery_cammy_state_2_table_ADDRESS, cammy_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::hawk(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_hawk_table, stage_scenery_hawk_table_ADDRESS, &stage_scenery_1d::stage_scenery_hawk_init,
		stage_scenery_hawk_state_2_table, stage_scenery_hawk_state_2_table_ADDRESS, show_plain };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::fei(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_fei_table, stage_scenery_fei_table_ADDRESS, &stage_scenery_1d::stage_scenery_fei_init,
		stage_scenery_fei_state_2_table, stage_scenery_fei_state_2_table_ADDRESS, fei_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}

void stage_scenery::deejay(uint16_t piece_x4, ram_ptr<struct object> object, uint32_t &last_attr, uint32_t &frame_x, uint32_t &frame_y, uint32_t &last_part_x, uint32_t &left_object)
{
	const stage_code stage = { stage_scenery_deejay_table, stage_scenery_deejay_table_ADDRESS, &stage_scenery_1d::stage_scenery_deejay_init,
		stage_scenery_deejay_state_2_table, stage_scenery_deejay_state_2_table_ADDRESS, deejay_show };
	scenery_step(piece_x4, object, stage, last_attr, frame_x, frame_y, last_part_x, left_object);
}
