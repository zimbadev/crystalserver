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

// A minimal extension. It shows each piece once: the entry point, the lifecycle callbacks, a notify event with
// reference arguments, a check event, a Lua binding registered from C++, an extension script (data/scripts) and
// the extension's own config file.

#include "extensions/extensions.hpp"

#include "lua/functions/lua_functions_loader.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <cstdint>
	#include <memory>
	#include <string>
#endif

namespace {
	constexpr auto kDefaultGreeting = "Hello from ext-example";
	constexpr auto kConfigFile = "extensions/ext-example/config.lua";

	// Extension-owned state. Every callback below runs on the dispatcher thread.
	struct Stats {
		uint64_t experience = 0;
		uint64_t tradeRequests = 0;
		std::string greeting = kDefaultGreeting;
	};
	Stats stats;

	// Reads `greeting` from the extension's own config.lua (relative to the server's working directory) in a
	// private Lua state. Without the file the default is kept: the server's config.lua has no ext-example key.
	std::string readGreeting() {
		std::string greeting = kDefaultGreeting;
		lua_State* L = luaL_newstate();
		if (!L) {
			return greeting;
		}
		luaL_openlibs(L);
		if (luaL_dofile(L, kConfigFile) == 0) {
			lua_getglobal(L, "greeting");
			if (lua_type(L, -1) == LUA_TSTRING) {
				greeting = lua_tostring(L, -1);
			}
			lua_pop(L, 1);
		}
		lua_close(L);
		return greeting;
	}

	// ExtExample.getStats() -> { experience = n, tradeRequests = n, greeting = "..." }
	int luaExtExampleGetStats(lua_State* L) {
		lua_createtable(L, 0, 3);
		Lua::setField(L, "experience", static_cast<lua_Number>(stats.experience));
		Lua::setField(L, "tradeRequests", static_cast<lua_Number>(stats.tradeRequests));
		Lua::setField(L, "greeting", stats.greeting);
		return 1;
	}
}

void AddExtension_ext_example(ExtensionContext &context) {
	context.onStartup([] {
		stats.greeting = readGreeting();
		g_logger().info("[ext-example] started, greeting: \"{}\"", stats.greeting);
	});

	context.onLuaInit([](lua_State* L) {
		Lua::registerTable(L, "ExtExample");
		Lua::registerMethod(L, "ExtExample", "getStats", luaExtExampleGetStats);
	});

	// exp is a reference: a subscriber could change it; this one only reads it.
	context.subscribe<EventCallback_t::playerOnGainExperience>([](const std::shared_ptr<Player> &, const std::shared_ptr<Creature> &, uint64_t &exp, uint64_t &) {
		stats.experience += exp;
		return true;
	});

	// A check event: returning false would cancel the trade request. This one only counts.
	context.subscribe<EventCallback_t::playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
		++stats.tradeRequests;
		return true;
	});

	context.onShutdown([] {
		g_logger().info("[ext-example] stopped: experience={}, tradeRequests={}", stats.experience, stats.tradeRequests);
	});
}
