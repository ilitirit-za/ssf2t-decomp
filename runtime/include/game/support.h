/**
 *    Name:        support.h
 *    Description: what the decompiled 68000 program (src/) uses besides its own C: the work RAM, the program's data
 *                 from the ROM set, the board's devices on the bus, the frame and the interrupts, and the 68000's
 *                 arithmetic where the IR does not spell it out
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    For the CPS2 board, with what its kernel's tasks need.
 *
 *    The work RAM is the board's (cps2/machine.h), which keeps it the other way round (the byte at the RAM's last
 *    address first), so that a value of the big-endian 68000 at any address is a plain lvalue of the host's,
 *    which is little endian: RAM16(address) is the 16-bit variable there, and ram.h names
 *    them. An array of the work RAM runs the other way in the host's memory: ram.h writes its elements as
 *    NAME(index), a macro of each element's place. A part of a variable is the host's part of it (AS8, AT8: the
 *    place from the host's end of the variable, cprint.part in the decompiler). The build turns strict aliasing
 *    off for this code.
 *
 *    The program's data is the ROM set's (game/data.h): DATA16(address) reads it as the program has it, big
 *    endian, as the 68000 reads it as data; PROGRAM16(address) as it reads it with its program function codes (a
 *    PC-relative operand), which the board deciphers. Only data is read there: the code is all this C.
 */
#ifndef GAME_SUPPORT_H
#define GAME_SUPPORT_H

#include "game/data.h"
#include "m68000/ops.h"
#include "cps2/machine.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* (C11's _Static_assert, which src/ram.h's checks of the structures' sizes use, is static_assert in C++) */
#if defined(__cplusplus) && !defined(_Static_assert)
#define _Static_assert static_assert
#endif

/* Functions that stop the game: the C compiler knows they do not come back */
#if defined(_MSC_VER)
#define GAME_NORETURN __declspec(noreturn)
#elif defined(__cplusplus)
#define GAME_NORETURN __attribute__((noreturn))    /* (anywhere among the specifiers, as _Noreturn may be) */
#else
#define GAME_NORETURN _Noreturn
#endif

/* A game function the board puts its own in place of: its
   definition as BOARD_ORIGINAL(name), which keeps the original as original_name */
#define BOARD_ORIGINAL(name) original_##name

/* A game function a port's console build (console/, SSF2T_CONSOLE) puts its own in place of (console/replaced.txt):
   its definition is written as CONSOLE_ORIGINAL(name), which is original_name there, for the
   console's to call, and the game's own name in every other build */
#ifdef SSF2T_CONSOLE
#define CONSOLE_ORIGINAL(name) original_##name
#else
#define CONSOLE_ORIGINAL(name) name
#endif

/* ---- the work RAM ---- */

#define WORK_RAM 0xFF0000u

#define RAM8(address)   (*(uint8_t *)cps2_work_ram_at((address), 1u))
#define RAM16(address)  (*(uint16_t *)cps2_work_ram_at((address), 2u))
#define RAM32(address)  (*(uint32_t *)cps2_work_ram_at((address), 4u))
#define RAM8S(address)  (*(int8_t *)cps2_work_ram_at((address), 1u))
#define RAM16S(address) (*(int16_t *)cps2_work_ram_at((address), 2u))
#define RAM32S(address) (*(int32_t *)cps2_work_ram_at((address), 4u))

/* A part of a variable, or a variable read with another width: 'offset' bytes from the host's start of it */
#define AS8(variable)  (*(uint8_t *)&(variable))
#define AS16(variable) (*(uint16_t *)&(variable))
#define AS32(variable) (*(uint32_t *)&(variable))
#define AT8(variable, offset)  (*(uint8_t *)((uint8_t *)&(variable) + (offset)))
#define AT16(variable, offset) (*(uint16_t *)((uint8_t *)&(variable) + (offset)))
#define AT32(variable, offset) (*(uint32_t *)((uint8_t *)&(variable) + (offset)))

/* A structure of the game's in work RAM at 'address', 'size' bytes (ram.h: OBJECT(address)): the host's place
   of it, where it runs the other way round, so that ram.h declares its fields from its end */
#define ram(address, size) cps2_work_ram_at((address), (size))

/* ---- the program's data ---- */

/* The data at an address the program holds: the ROM set's program as data, or the work RAM (a pointer the
   program set there). Elsewhere the program stops */
const uint8_t *data_at(uint32_t address);

static inline uint32_t data8(uint32_t address)
{
	return *data_at(address);
}

static inline uint32_t data16(uint32_t address)
{
	return (uint32_t)*data_at(address) << 8 | *data_at(address + 1u);
}

static inline uint32_t data32(uint32_t address)
{
	return data16(address) << 16 | data16(address + 2u);
}

/* A record of the program's data at an address the program holds (ram.h: ANIMATION_FRAME(address)): its 'size'
   bytes the other way round, as the work RAM's structures, so that ram.h declares its fields from its end too.
   From the ROM set's program (or the work RAM, where the program set the pointer there); bytes past
   the pieces (a record the code reads only in part, runtime/src/game_program.cpp) read 0 */
const void *data_record(uint32_t address, uint32_t size);

#define DATA8(address)  data8(address)
#define DATA16(address) data16(address)
#define DATA32(address) data32(address)
#define DATA8S(address)  ((int8_t)data8(address))
#define DATA16S(address) ((int16_t)data16(address))
#define DATA32S(address) ((int32_t)data32(address))

/* A table the C reads by name (the decompiler's registry, src/table.c): its name, its address, the pointer the
   loader sets to its copy, the bytes of its elements, which the copy has in the host's order, and whether the code
   reads it with the program function codes (PC-relative: the copy is of the program the board deciphers, as
   PROGRAM16 reads it) rather than as data */
typedef struct
{
	const char *name;
	uint32_t address;
	const void **data;
	uint32_t element;
	uint32_t program;
} game_table;

extern const game_table game_tables[];
extern const size_t game_table_count;

/* A table read with another width than its elements': 'offset' bytes into it, as the program has it */
#define TABLE8(table, offset)  DATA8(table##_ADDRESS + (offset))
#define TABLE16(table, offset) DATA16(table##_ADDRESS + (offset))
#define TABLE32(table, offset) DATA32(table##_ADDRESS + (offset))

/* A place in the 64 KB page 'base' points into, 'link' bytes from its start; a place in the 256-byte page, 'low'
   bytes from its start (an address register whose low word or byte the code changes on its own) */
#define LINKED(base, link) (((base) & 0xFFFF0000u) | (link))
#define IN_PAGE(base, low) (((base) & ~0xFFu) | (low))

/* ---- the board's devices ---- */

/* A register of a device of the board, by its name: the bus hands it the read or the write */
#define io_read8(address)          mem_read8(address)
#define io_read16(address)         mem_read16(address)
#define io_read32(address)         mem_read32(address)
#define io_write8(address, data)   mem_write8((address), (uint8_t)(data))
#define io_write16(address, data)  mem_write16((address), (uint16_t)(data))
#define io_write32(address, data)  mem_write32((address), (uint32_t)(data))

/* ---- the frame, the status register and the interrupts ---- */

/* The main loop finds nothing to do (the profile's FRAME_WAIT): the board moves on to its next frame (frame
   timing, game/frame.h: instructions take no time); then the program takes the interrupts the board raised */
void frame_wait(void);
void take_interrupts(void);

/* The 68000's time (game/program.h): the cycles of the instructions before it, as MAME's core counts them, and the
   steps of a multiply or a divide by their operands (the 68000's microcode, m68000/timing.py) */
extern uint64_t program_cycles;
/* (fine cycle timing, game/program.h) the clock at which the board's next line is due, and its taking */
extern uint64_t program_due_at;
void program_due(void);

static inline void cycles(uint32_t count)
{
	program_cycles += count;
	if (program_cycles >= program_due_at)
		program_due();
}

static inline uint32_t mulu_cycles(uint32_t source)
{
	uint32_t bits = source & 0xFFFFu, count = 0;

	for (; bits; bits &= bits - 1u)
		count++;
	return 2u * count;
}

static inline uint32_t muls_cycles(uint32_t source)
{
	uint32_t bits = (source & 0xFFFFu) << 1, changes = (bits ^ (bits >> 1)) & 0xFFFFu, count = 0;

	for (; changes; changes &= changes - 1u)
		count++;
	return 2u * count;
}

static inline uint32_t divu_cycles(uint32_t dividend, uint32_t divisor)
{
	uint32_t steps = 38, shifted;

	divisor &= 0xFFFFu;
	if (divisor == 0u)
		return 38u;    /* (the division by zero's check, before its exception) */
	if (dividend >> 16 >= divisor)
		return 10u;
	shifted = divisor << 16;
	for (int step = 0; step < 15; step++)
	{
		const uint32_t before = dividend;

		dividend <<= 1;
		if (before & 0x80000000u)
			dividend -= shifted;
		else
		{
			steps += 2u;
			if (dividend >= shifted)
			{
				dividend -= shifted;
				steps--;
			}
		}
	}
	return steps * 2u;
}

static inline uint32_t divs_cycles(uint32_t dividend, uint32_t divisor)
{
	uint32_t steps = 6, magnitude, quotient;
	const uint32_t negative = dividend & 0x80000000u;
	uint32_t divisor_magnitude;

	divisor &= 0xFFFFu;
	if (divisor == 0u)
		return 38u;
	if (negative)
		steps++;
	magnitude = negative ? 0u - dividend : dividend;
	divisor_magnitude = (divisor & 0x8000u) ? (0x10000u - divisor) & 0xFFFFu : divisor;
	if (magnitude >> 16 >= divisor_magnitude)
		return (steps + 2u) * 2u;
	quotient = magnitude / divisor_magnitude;
	steps += 55u;
	if (!(divisor & 0x8000u))
		steps = negative ? steps + 1u : steps - 1u;
	for (int bit = 15; bit > 0; bit--)
		if (!((quotient >> bit) & 1u))
			steps++;
	return steps * 2u;
}

/* MOVE to SR, ANDI and ORI to SR: the status register's mode and interrupt mask (its flags are the C's own);
   RTE puts back the status register the interrupt or exception found; STOP waits for an interrupt; RESET pulses
   the devices' reset line (the board connects none) */
void write_status(uint32_t value);
void return_from_exception(void);
void stop(uint32_t value);
void reset_devices(void);

/* What the 68000 reads with its program function codes (a PC-relative operand): the program as the board
   deciphers it */
static inline uint32_t PROGRAM8(uint32_t address)
{
	return game_opcodes[address & (GAME_PROGRAM_SIZE - 1u)];
}

static inline uint32_t PROGRAM16(uint32_t address)
{
	return PROGRAM8(address) << 8 | PROGRAM8(address + 1u);
}

static inline uint32_t PROGRAM32(uint32_t address)
{
	return PROGRAM16(address) << 16 | PROGRAM16(address + 2u);
}

/* ---- the kernel's tasks (the profile's BOARD_CODE: runtime/src/kernel.cpp) ---- */

/* The scheduler's dispatch of the task whose control block is at 'tcb': it runs until it gives the CPU back */
void kernel_dispatch(uint32_t tcb);
/* A task gives the CPU back (sleep, yield): it goes on when it is dispatched again */
void kernel_leave(void);
/* A task ends (exit, or a restart at a new entry): it never goes on; its next dispatch starts it afresh */
GAME_NORETURN void kernel_end(void);
/* Trap 12: the calling task's interrupt mask, 6 when D0's low byte is not zero, else 0 */
void kernel_set_ipl(uint32_t d0);
/* Trap 14: from the boot's tests to kernel_init, in supervisor mode with the mask at 6 */
void kernel_boot_to_main(void);

/* The code the board runs by address: the handlers of the vectors, the tasks' entries (src/table.c) */
typedef struct
{
	uint32_t address;
	void (*function)(void);
} game_code_entry;

extern const game_code_entry game_code[];      /* sorted by address */
extern const size_t game_code_count;
void game_entry(void);                          /* the code at the reset vector */

/* What the code leaves in its registers for later code to read, global variables of the C (src/game.h): an
   interrupt's handler finds them as the code it interrupts left them, and the runtime puts them back when it
   returns, as the VBLANK handler puts back the registers it saves (src/table.c) */
extern uint32_t *const game_context[];
extern const size_t game_context_count;

/* The default of a switch on a jump's target, with checks on: the original would jump to 'address',
   which no case handles */
GAME_NORETURN void invalid_jump(uint32_t address);

/* Code no path reaches that sets its stack pointer to a value it reads, or keeps a frame of its own: the C,
   which has no stack, cannot go on there */
GAME_NORETURN void lost_stack(uint32_t address);

/* With tracing on, every function calls game_trace when it starts and every block of code
   game_trace_block: the last ones are shown when the program stops */
void game_trace(uint32_t address);
void game_trace_block(uint32_t address);

#ifdef __cplusplus
}

/* A MOVE.W or MOVE.B into a data register: its low word or byte is the value's, the rest is kept (the profile's
   PARTIAL_WRITES) */
template <typename T> static inline void set_low_word(T &reg, uint32_t value)
{
	reg = (reg & 0xFFFF0000u) | (value & 0xFFFFu);
}

template <typename T> static inline void set_low_byte(T &reg, uint32_t value)
{
	reg = (reg & 0xFFFFFF00u) | (value & 0xFFu);
}

/* A pointer the C keeps to a structure of the work RAM (the profile's TYPED_POINTERS): ram_ptr<struct player>
   player; player->special_meter. It holds the address the original holds, all 32 bits of it (the program reaches
   the work RAM as 0xFF844E and as 0xFFFF844E: the same RAM, different numbers in its registers and its memory), and
   reaches the structure where the board keeps it (cps2_work_ram_at: the work RAM is the other way round in the
   host's memory). One on, task + 1 or task++, is the next structure at the address sizeof(T) bytes on, as on the
   68000. pointer_to(address) is the pointer for an address the original holds, whatever the structure;
   address_of(pointer) that address again */
#include <type_traits>

/* Whether a U starts with a T, which is a view of its first bytes (the profile's STRUCT_VIEWS: every player and
   object starts with an actor): a ram_ptr<U> is then a ram_ptr<T> without a cast */
template <typename U, typename T> struct ram_view
{
	static constexpr bool value = false;
};

struct actor;
struct player;
struct object;
template <> struct ram_view<struct player, struct actor>
{
	static constexpr bool value = true;
};
template <> struct ram_view<struct object, struct actor>
{
	static constexpr bool value = true;
};

template <typename T> struct ram_ptr
{
	uint32_t address = 0;

	ram_ptr() = default;
	ram_ptr(decltype(nullptr)) {}
	explicit ram_ptr(uint32_t at) : address(at) {}
	template <typename U, typename std::enable_if<!ram_view<U, T>::value, int>::type = 0>
	explicit ram_ptr(const ram_ptr<U> &other) : address(other.address) {}
	template <typename U, typename std::enable_if<ram_view<U, T>::value, int>::type = 0>
	ram_ptr(const ram_ptr<U> &other) : address(other.address) {}
	/* (the address of a place inside a structure the C reaches, &object->owner: its 24 bits, as 0xFF....) */
	template <typename U> explicit ram_ptr(U *place) : address(CPS2_WORK_RAM + (uint32_t)(CPS2_WORK_RAM_SIZE
		- sizeof(U) - (size_t)((const uint8_t *)place - cps2_board.work_ram))) {}

	T *operator->() const { return (T *)cps2_work_ram_at(address, sizeof(T)); }
	T &operator*() const { return *operator->(); }
	ram_ptr operator+(int32_t count) const { return ram_ptr(address + (uint32_t)(count * (int32_t)sizeof(T))); }
	ram_ptr operator-(int32_t count) const { return ram_ptr(address - (uint32_t)(count * (int32_t)sizeof(T))); }
	ram_ptr &operator+=(int32_t count) { address += (uint32_t)(count * (int32_t)sizeof(T)); return *this; }
	ram_ptr &operator-=(int32_t count) { address -= (uint32_t)(count * (int32_t)sizeof(T)); return *this; }
	ram_ptr &operator++() { address += sizeof(T); return *this; }
	ram_ptr &operator--() { address -= sizeof(T); return *this; }
	ram_ptr operator++(int) { ram_ptr was = *this; address += sizeof(T); return was; }
	ram_ptr operator--(int) { ram_ptr was = *this; address -= sizeof(T); return was; }
	bool operator==(const ram_ptr &other) const { return address == other.address; }
	bool operator!=(const ram_ptr &other) const { return address != other.address; }
	explicit operator bool() const { return address != 0; }
};

/* An array of records of the work RAM the C reaches by number (the profile's RECORD_ARRAYS): players[1] is the
   ram_ptr to the record at First + 1 * Stride */
template <typename T, uint32_t First, uint32_t Stride, uint32_t Count> struct ram_array
{
	ram_ptr<T> operator[](uint32_t number) const { return ram_ptr<T>(First + number * Stride); }
	static constexpr uint32_t size() { return Count; }
};

/* A register a function hands back that its code keeps as a pointer (the profile's TYPED_RESULTS): ram_ref<struct
   player> p_player. It is the caller's variable, whatever the caller keeps there: a number (uint32_t), a ram_ptr to
   any structure, another ram_ref; the original's register holds an address either way, and so does each of these.
   p_player->life reaches the structure; p_player = player hands one back */
template <typename T> struct ram_ref
{
	uint32_t &address;

	ram_ref(uint32_t &number) : address(number) {}
	template <typename U> ram_ref(ram_ptr<U> &pointer) : address(pointer.address) {}
	template <typename U> ram_ref(const ram_ref<U> &other) : address(other.address) {}
	ram_ref(const ram_ref &other) : address(other.address) {}

	T *operator->() const { return (T *)cps2_work_ram_at(address, sizeof(T)); }
	T &operator*() const { return *operator->(); }
	operator ram_ptr<T>() const { return ram_ptr<T>(address); }
	/* (to the view a T starts with without a cast, to another structure with one: as ram_ptr converts) */
	template <typename U, typename std::enable_if<ram_view<T, U>::value, int>::type = 0>
	operator ram_ptr<U>() const { return ram_ptr<U>(address); }
	template <typename U, typename std::enable_if<!ram_view<T, U>::value && !std::is_same<T, U>::value, int>::type = 0>
	explicit operator ram_ptr<U>() const { return ram_ptr<U>(address); }
	ram_ref &operator=(const ram_ptr<T> &pointer) { address = pointer.address; return *this; }
	ram_ref &operator=(const ram_ref &other) { address = other.address; return *this; }
	template <typename U> ram_ref &operator=(const ram_ref<U> &other) { address = other.address; return *this; }
	bool operator==(const ram_ptr<T> &other) const { return address == other.address; }
	bool operator!=(const ram_ptr<T> &other) const { return address != other.address; }
};

template <typename T> static inline uint32_t address_of(const ram_ref<T> &reference)
{
	return reference.address;
}

/* A pointer the C keeps to a record of the program's data (the profile's ROM_POINTERS): rom_ptr<struct
   anim_record> anim_record; anim_record->frame. Like ram_ptr it holds the original's address and steps by its
   records; what it reaches is the record as data_record reads it (a short-lived copy with its bytes the other way
   round, or the work RAM where the program set the pointer there), read only */
template <typename T> struct rom_ptr
{
	uint32_t address = 0;

	rom_ptr() = default;
	rom_ptr(decltype(nullptr)) {}
	explicit rom_ptr(uint32_t at) : address(at) {}

	const T *operator->() const { return (const T *)data_record(address, sizeof(T)); }
	const T &operator*() const { return *operator->(); }
	rom_ptr operator+(int32_t count) const { return rom_ptr(address + (uint32_t)(count * (int32_t)sizeof(T))); }
	rom_ptr operator-(int32_t count) const { return rom_ptr(address - (uint32_t)(count * (int32_t)sizeof(T))); }
	rom_ptr &operator+=(int32_t count) { address += (uint32_t)(count * (int32_t)sizeof(T)); return *this; }
	rom_ptr &operator-=(int32_t count) { address -= (uint32_t)(count * (int32_t)sizeof(T)); return *this; }
	rom_ptr &operator++() { address += sizeof(T); return *this; }
	rom_ptr &operator--() { address -= sizeof(T); return *this; }
	rom_ptr operator++(int) { rom_ptr was = *this; address += sizeof(T); return was; }
	rom_ptr operator--(int) { rom_ptr was = *this; address -= sizeof(T); return was; }
	bool operator==(const rom_ptr &other) const { return address == other.address; }
	bool operator!=(const rom_ptr &other) const { return address != other.address; }
	explicit operator bool() const { return address != 0; }
};

/* The pointer for an address of the program's data the original holds: a rom_ptr of any record */
struct data_address
{
	uint32_t address;

	template <typename T> operator rom_ptr<T>() const { return rom_ptr<T>(address); }
};

static inline data_address rom_pointer(uint32_t address)
{
	return data_address{address};
}

template <typename T> static inline uint32_t address_of(const rom_ptr<T> &pointer)
{
	return pointer.address;
}

/* The pointer for an address the original holds: a ram_ptr of any structure */
struct work_ram_address
{
	uint32_t address;

	template <typename T> operator ram_ptr<T>() const { return ram_ptr<T>(address); }
};

static inline work_ram_address pointer_to(uint32_t address)
{
	return work_ram_address{address};
}

template <typename T> static inline uint32_t address_of(const ram_ptr<T> &pointer)
{
	return pointer.address;
}

/* (the address of a place inside a structure, &object->owner: 0xFF.... as the board's 24 bits) */
template <typename T> static inline uint32_t address_of(const T *place)
{
	return CPS2_WORK_RAM + (uint32_t)(CPS2_WORK_RAM_SIZE - sizeof(T) - (size_t)((const uint8_t *)place
		- cps2_board.work_ram));
}
#endif

/* where the C never goes: past a switch whose every case returns (C23's unreachable()) */
#ifndef unreachable
#if defined(_MSC_VER)
#define unreachable() __assume(0)
#else
#define unreachable() __builtin_unreachable()
#endif
#endif

#endif
