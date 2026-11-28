/**
 *    Name:        spectator_session.cpp
 *    Description: the spectator's engine (netplay/spectator.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/spectator.h"

namespace netplay
{

spectator_session::spectator_session(const settings &setup, game &played, spectator_config config)
	: setup(setup), played(played), config(config), frame_bytes(size_t(setup.players * setup.input_size))
{
}

bool spectator_session::feed(frame first, const uint8_t *inputs, size_t count)
{
	if (first > fed_up_to + 1)
		return false;
	for (size_t index = 0; index < count; index++)
	{
		const frame at = first + frame(index);
		if (at <= fed_up_to)
			continue;
		waiting[at].assign(inputs + index * frame_bytes, inputs + (index + 1) * frame_bytes);
		fed_up_to = at;
	}
	return true;
}

void spectator_session::feed_checksum(frame at, uint64_t value)
{
	theirs[at] = value;
	const auto own = mine.find(at);
	if (own == mine.end())
		return;
	if (own->second != value && !desync)
	{
		desync = true;
		events.push_back({ event_kind::desynchronized, at, 0, "the spectator's game differs from the players'" });
	}
	mine.erase(own);
	theirs.erase(at);
}

void spectator_session::finish(frame last)
{
	final_frame = last;
}

void spectator_session::run_one()
{
	const auto inputs = waiting.find(current);
	played.advance(inputs->second.data(), false);
	waiting.erase(inputs);
	if (setup.checksum_interval > 0 && current % setup.checksum_interval == 0)
	{
		const uint64_t value = played.checksum();
		const auto other = theirs.find(current);
		if (other == theirs.end())
			mine[current] = value;
		else
		{
			if (other->second != value && !desync)
			{
				desync = true;
				events.push_back({ event_kind::desynchronized, current, 0,
					"the spectator's game differs from the players'" });
			}
			theirs.erase(other);
		}
	}
	current++;
}

advance_result spectator_session::advance(const uint8_t *)
{
	if (gone || finished())
		return advance_result::stalled;
	const frame buffered = fed_up_to - current + 1;
	// (the start waits for the buffer; afterwards, frames run while there are any, two at a time when far behind;
	// near the end, with no more to come, what is left plays out)
	const bool ending = final_frame != no_frame && fed_up_to >= final_frame;
	if (!started)
	{
		if (buffered < config.buffer && !ending)
		{
			counters.stalls++;
			return advance_result::stalled;
		}
		started = true;
		events.push_back({ event_kind::connected, current, 0, "spectating" });
	}
	if (buffered <= 0 || (final_frame != no_frame && current > final_frame))
	{
		counters.stalls++;
		return advance_result::stalled;
	}
	run_one();
	if (buffered > 2 * config.buffer && fed_up_to >= current && (final_frame == no_frame || current <= final_frame))
		run_one();
	return advance_result::ran;
}

std::vector<event> spectator_session::take_events()
{
	std::vector<event> taken;
	taken.swap(events);
	return taken;
}

statistics spectator_session::stats() const
{
	statistics now = counters;
	now.current = current;
	now.confirmed = fed_up_to;
	return now;
}

} // namespace netplay
