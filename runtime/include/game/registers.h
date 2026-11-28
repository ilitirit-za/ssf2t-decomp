/**
 *    Name:        registers.h
 *    Description: the 68000's registers as one context, for the functions of src/ that take them so
 *                 and the calls that bind some of them to other variables
 *    Version:     0.1.0
 *    Created:     20-11-2026
 *    Modified:    20-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef GAME_REGISTERS_H
#define GAME_REGISTERS_H

#include <stdint.h>

#include <initializer_list>
#include <type_traits>

/* The 68000's registers: what the original leaves in a register for the code it calls, and what that code leaves
   in it */
struct registers
{
	uint32_t d0, d1, d2, d3, d4, d5, d6, d7;
	uint32_t a0, a1, a2, a3, a4, a5, a6;
};

/* One of a call's registers bound to another of the caller's variables than its own register (binding) */
struct register_binding
{
	uint32_t registers::*field;
	uint32_t &value;
};

/* A call that hands its callee the caller's registers but for some, bound to other variables of the caller's (as the
   original's caller had other values in those registers there): the callee gets those variables' values in those
   registers, and what it leaves there goes back to them; the caller's own keep theirs. The rest of what the callee
   leaves comes back into the caller's registers, as with a call handed them all */
template <typename Call>
static inline auto binding(registers &regs, std::initializer_list<register_binding> bound, Call call)
{
	registers context = regs;
	for (const register_binding &b : bound)
		context.*b.field = b.value;
	const auto back = [&]() {
		/* (the caller's own registers that were bound kept first, then what the callee left handed out: a variable
		   bound may be another of the caller's registers) */
		const registers kept = regs;
		regs = context;
		for (const register_binding &b : bound)
			regs.*b.field = kept.*b.field;
		for (const register_binding &b : bound)
			b.value = context.*b.field;
	};
	if constexpr (std::is_void_v<decltype(call(context))>)
	{
		call(context);
		back();
	}
	else
	{
		auto result = call(context);
		back();
		return result;
	}
}

/* A call from a caller that holds no context: the callee gets a context of its own with the registers it takes bound
   to the caller's variables, copied in before the call and back after, in that order */
template <typename Call>
static inline auto with_registers(std::initializer_list<register_binding> bound, Call call)
{
	registers context{};
	for (const register_binding &b : bound)
		context.*b.field = b.value;
	if constexpr (std::is_void_v<decltype(call(context))>)
	{
		call(context);
		for (const register_binding &b : bound)
			b.value = context.*b.field;
	}
	else
	{
		auto result = call(context);
		for (const register_binding &b : bound)
			b.value = context.*b.field;
		return result;
	}
}

#endif
