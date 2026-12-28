////////////////////////////////////////////////////////////////////////
// Crystal Server - an opensource roleplaying game
////////////////////////////////////////////////////////////////////////
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
////////////////////////////////////////////////////////////////////////
#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>

#if __has_include("luajit/lua.hpp")
	#include <luajit/lua.hpp>
#else
	#include <lua.hpp>
#endif

// One full Lua garbage collection, cut into short slices.
//
// A full collection in one go stops the whole server for as long as it takes. LuaJIT's collector can do the same work
// in small steps, so a cycle runs as many slices of a few milliseconds instead, with the game running in between.
//
// Between the slices the collector is stopped, so scripts don't pay for the cycle; garbage made in those seconds
// waits for the next one. One exception is LuaJIT's own: leaving compiled code while finalisers are due does a small
// step (lj_trace_exit), stopped or not. That is normal and harmless, but it may end the cycle outside a slice. The
// next slice then begins another cycle without noticing, hence MAX_SLICES.
struct LuaGarbageCycle {
	static constexpr uint32_t MAX_SLICES = 10000;

	struct Report {
		uint32_t slices = 0;
		int64_t totalUs = 0;
		int64_t longestUs = 0;
		int64_t longestStepUs = 0; // the longest piece LuaJIT cannot split
		int heapBeforeKb = 0;
		int heapAfterKb = 0;
	};

	bool running() const {
		return m_running;
	}

	const Report &report() const {
		return m_report;
	}

	void start(lua_State* L) {
		m_running = true;
		m_report = {};
		m_report.heapBeforeKb = lua_gc(L, LUA_GCCOUNT, 0);
	}

	// Works for about `budget`, always at least one step. Returns true when the cycle is finished.
	bool runSlice(lua_State* L, std::chrono::microseconds budget) {
		if (!m_running) {
			return true;
		}

		const auto begin = std::chrono::steady_clock::now();
		auto elapsed = std::chrono::microseconds::zero();
		bool finished = false;
		do {
			finished = lua_gc(L, LUA_GCSTEP, 0) == 1;
			const auto before = elapsed;
			elapsed = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - begin);
			m_report.longestStepUs = std::max<int64_t>(m_report.longestStepUs, (elapsed - before).count());
		} while (!finished && elapsed < budget);

		m_report.slices++;
		if (!finished && m_report.slices >= MAX_SLICES) {
			lua_gc(L, LUA_GCRESTART, -1); // leave the rest to the automatic collector, with its normal threshold
			finished = true;
		}
		m_report.totalUs += elapsed.count();
		m_report.longestUs = std::max<int64_t>(m_report.longestUs, elapsed.count());

		if (finished) {
			// The last step has set the normal threshold again.
			m_report.heapAfterKb = lua_gc(L, LUA_GCCOUNT, 0);
			m_running = false;
		} else {
			lua_gc(L, LUA_GCSTOP, 0);
		}
		return finished;
	}

	// The Lua state is gone or was replaced.
	void reset() {
		m_running = false;
		m_report = {};
	}

private:
	bool m_running = false;
	Report m_report;
};
