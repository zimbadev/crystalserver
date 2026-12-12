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

#include "pch.hpp"

#include <boost/ut.hpp>

#include "extensions/extensions.hpp"
#include "injection_fixture.hpp"
#include "lua/functions/lua_functions_loader.hpp"

#include <stdexcept>

using namespace boost::ut;

namespace extensions_registry_test {
	std::vector<std::string> trace;
	Extensions* registry = nullptr;

	void addExtensionA(ExtensionContext &context) {
		context.onStartup([] { trace.emplace_back("start:a"); });
		context.onShutdown([] { trace.emplace_back("stop:a"); });
	}

	void addExtensionB(ExtensionContext &context) {
		context.onStartup([] { trace.emplace_back("start:b"); });
		context.onShutdown([] { trace.emplace_back("stop:b"); });
	}

	void addExtensionThrowingStartup(ExtensionContext &context) {
		context.onStartup([] {
			trace.emplace_back("start:t");
			throw std::runtime_error("startup failure");
		});
		context.onShutdown([] { trace.emplace_back("stop:t"); });
	}

	void addExtensionWithoutCallbacks(ExtensionContext &) { }

	void addExtensionWithLuaTable(ExtensionContext &context) {
		context.onLuaInit([](lua_State* L) {
			Lua::registerTable(L, "ExtensionTest");
			Lua::registerVariable(L, "ExtensionTest", "answer", 42);
		});
	}

	using Trace = std::vector<std::string>;
}

suite<"extensions"> extensionsRegistryTest = [] {
	// Installs the test container (in-memory logger), which the registry logs through.
	InjectionFixture injectionFixture {};

	using namespace extensions_registry_test;

	test("entry point runs on add and names are kept") = [] {
		trace.clear();
		Extensions extensions;
		extensions.add("ext-a", [](ExtensionContext &context) {
			trace.emplace_back("entry:" + context.name());
		});
		extensions.add("ext-b", &addExtensionWithoutCallbacks);

		expect(eq(extensions.size(), std::size_t { 2 }));
		expect(extensions.names() == Trace { "ext-a", "ext-b" });
		expect(trace == Trace { "entry:ext-a" });
	};

	test("startup in order, shutdown in reverse order") = [] {
		trace.clear();
		Extensions extensions;
		extensions.add("a", &addExtensionA);
		extensions.add("b", &addExtensionB);

		extensions.runStartup();
		extensions.runShutdown();

		expect(trace == Trace { "start:a", "start:b", "stop:b", "stop:a" });
	};

	test("startup and shutdown run once") = [] {
		trace.clear();
		Extensions extensions;
		extensions.add("a", &addExtensionA);

		extensions.runStartup();
		extensions.runStartup();
		extensions.runShutdown();
		extensions.runShutdown();

		expect(trace == Trace { "start:a", "stop:a" });
	};

	test("a throwing startup stops the later extensions and skips their shutdown") = [] {
		trace.clear();
		Extensions extensions;
		extensions.add("a", &addExtensionA);
		extensions.add("t", &addExtensionThrowingStartup);
		extensions.add("b", &addExtensionB);

		expect(throws<std::runtime_error>([&] { extensions.runStartup(); }));
		extensions.runShutdown();

		expect(trace == Trace { "start:a", "start:t", "stop:t", "stop:a" });
	};

	test("a shutdown from inside startup keeps the running callback") = [] {
		trace.clear();
		Extensions extensions;
		registry = &extensions;
		extensions.add("a", &addExtensionA);
		extensions.add("s", [](ExtensionContext &context) {
			// The captured string lives in the std::function: it must still be valid after runShutdown().
			context.onStartup([label = std::string("after:s")] {
				trace.emplace_back("start:s");
				registry->runShutdown();
				trace.emplace_back(label);
			});
			context.onShutdown([] { trace.emplace_back("stop:s"); });
		});
		extensions.add("b", &addExtensionB);

		extensions.runStartup();
		extensions.runShutdown();

		expect(trace == Trace { "start:a", "start:s", "stop:s", "stop:a", "after:s" });
		registry = nullptr;
	};

	test("a shutdown without startup only releases the callbacks") = [] {
		trace.clear();
		Extensions extensions;
		extensions.add("a", &addExtensionA);

		extensions.runShutdown();
		extensions.runStartup();

		expect(trace.empty());
	};

	test("an extension without callbacks") = [] {
		trace.clear();
		Extensions extensions;
		extensions.add("empty", &addExtensionWithoutCallbacks);

		extensions.runStartup();
		extensions.runLuaInit(nullptr);
		extensions.runShutdown();

		expect(eq(extensions.size(), std::size_t { 1 }));
		expect(trace.empty());
	};

	test("onLuaInit registers a table on the given state") = [] {
		Extensions extensions;
		extensions.add("lua", &addExtensionWithLuaTable);

		std::unique_ptr<lua_State, decltype(&lua_close)> state { luaL_newstate(), &lua_close };
		expect((state != nullptr) >> fatal);
		lua_State* L = state.get();

		extensions.runLuaInit(L);

		lua_getglobal(L, "ExtensionTest");
		expect(lua_istable(L, -1) >> fatal);
		lua_getfield(L, -1, "answer");
		expect(eq(lua_tointeger(L, -1), 42));
		lua_pop(L, 2);
	};

	test("a throwing shutdown callback does not stop the others") = [] {
		trace.clear();
		Extensions extensions;
		extensions.add("a", &addExtensionA);
		extensions.add("throws", [](ExtensionContext &context) {
			context.onShutdown([] {
				trace.emplace_back("stop:throws");
				throw std::runtime_error("shutdown failure");
			});
			context.onShutdown([] {
				trace.emplace_back("stop:throws-int");
				throw 7;
			});
			context.subscribe<EventCallback_t::playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
				return true;
			});
		});
		extensions.add("b", &addExtensionB);

		extensions.runStartup();
		expect(nothrow([&] { extensions.runShutdown(); }));

		expect(trace == Trace { "start:a", "start:b", "stop:b", "stop:throws", "stop:throws-int", "stop:a" });
		expect(NativeSubscribers<EventCallback_t::playerOnTradeRequest>::list.empty());
	};
};
