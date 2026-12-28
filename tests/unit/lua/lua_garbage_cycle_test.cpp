#include "pch.hpp"

#include <boost/ut.hpp>

#include "lua/scripts/lua_garbage_cycle.hpp"

using namespace boost::ut;

namespace {
	struct State {
		State() :
			L(luaL_newstate()) {
			luaL_openlibs(L);
		}
		~State() {
			lua_close(L);
		}
		State(const State &) = delete;
		State &operator=(const State &) = delete;

		void run(const char* code) const {
			expect(luaL_dostring(L, code) == 0) << lua_tostring(L, -1);
			lua_settop(L, 0);
		}
		int number(const char* name) const {
			lua_getglobal(L, name);
			const int value = static_cast<int>(lua_tointeger(L, -1));
			lua_pop(L, 1);
			return value;
		}

		lua_State* L;
	};

	// Live tables, garbage tables and 5,000 dropped userdata with a finaliser.
	constexpr const char* FILL = R"(
		finalised = 0
		live = {}
		for i = 1, 60000 do live[i] = { i, tostring(i) } end
		for i = 1, 60000 do local t = { i, {} } end
		for i = 1, 5000 do
			local u = newproxy(true)
			getmetatable(u).__gc = function() finalised = finalised + 1 end
		end
	)";

	uint32_t finish(LuaGarbageCycle &cycle, lua_State* L, std::chrono::microseconds budget) {
		uint32_t slices = 1;
		while (!cycle.runSlice(L, budget) && slices < 1000000) {
			++slices;
		}
		return slices;
	}
}

suite<"lua garbage cycle"> luaGarbageCycleSuite = [] {
	test("frees what a full collection frees, in many slices") = [] {
		State state;
		lua_gc(state.L, LUA_GCSTOP, 0);
		state.run(FILL);

		LuaGarbageCycle cycle;
		expect(!cycle.running());
		cycle.start(state.L);
		expect(cycle.running());
		const auto slices = finish(cycle, state.L, std::chrono::microseconds(200));
		expect(!cycle.running());
		expect(slices > 5_u);
		expect(cycle.report().slices == slices);
		expect(cycle.report().heapAfterKb < cycle.report().heapBeforeKb);
		expect(cycle.report().longestUs <= cycle.report().totalUs);
		expect(state.number("finalised") == 5000_i);

		// Nothing much is left for a full collection.
		lua_gc(state.L, LUA_GCCOLLECT, 0);
		expect(lua_gc(state.L, LUA_GCCOUNT, 0) > cycle.report().heapAfterKb * 8 / 10);
	};

	test("scripts keep running between the slices") = [] {
		State state;
		lua_gc(state.L, LUA_GCSTOP, 0);
		state.run(FILL);

		LuaGarbageCycle cycle;
		cycle.start(state.L);
		int rounds = 0;
		while (!cycle.runSlice(state.L, std::chrono::microseconds(50))) {
			++rounds;
			state.run("for i = 1, 200 do local t = { i }; live[i] = { i, tostring(i) } end live[#live + 1] = { #live + 1, tostring(#live + 1) }");
		}
		expect(rounds > 5_i);
		expect(cycle.report().slices < LuaGarbageCycle::MAX_SLICES);
		expect(state.number("finalised") == 5000_i); // every one, and none twice

		// What the scripts can still reach is untouched, old and new.
		lua_gc(state.L, LUA_GCCOLLECT, 0);
		state.run("good = 0 for i = 1, #live do if live[i][1] == i and live[i][2] == tostring(i) then good = good + 1 end end");
		expect(state.number("good") == 60000 + rounds);
	};

	test("gives up after MAX_SLICES and leaves the collector on") = [] {
		State state;
		lua_gc(state.L, LUA_GCSTOP, 0);
		state.run("live = {} for i = 1, 600000 do live[i] = { i } end");
		LuaGarbageCycle cycle;
		cycle.start(state.L);
		expect(finish(cycle, state.L, std::chrono::microseconds::zero()) <= LuaGarbageCycle::MAX_SLICES);
		expect(!cycle.running());
		const int after = lua_gc(state.L, LUA_GCCOUNT, 0);
		state.run("live = nil for i = 1, 4000000 do local t = { i } end");
		expect(lua_gc(state.L, LUA_GCCOUNT, 0) < after * 3);
	};

	test("the automatic collector works again afterwards") = [] {
		State state;
		state.run(FILL);
		LuaGarbageCycle cycle;
		cycle.start(state.L);
		finish(cycle, state.L, std::chrono::microseconds(200));
		const int after = cycle.report().heapAfterKb;
		state.run("for i = 1, 2000000 do local t = { i } end"); // about 100 MB of garbage
		expect(lua_gc(state.L, LUA_GCCOUNT, 0) < after * 4);
	};

	test("a forgotten slice does not start a cycle") = [] {
		State state;
		LuaGarbageCycle cycle;
		expect(cycle.runSlice(state.L, std::chrono::microseconds(200)));
		cycle.start(state.L);
		cycle.reset();
		expect(!cycle.running());
	};
};
