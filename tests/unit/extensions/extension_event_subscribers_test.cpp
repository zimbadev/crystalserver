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

#include "lua/callbacks/events_callbacks.hpp"
#include "extensions/extensions.hpp"
#include "injection_fixture.hpp"

#include <stdexcept>

using namespace boost::ut;

// The Lua side of the typed dispatch is the existing template, unchanged; these tests register no Lua callback and
// cover the C++ subscribers.
namespace extensions_subscribers_test {
	std::vector<std::string> trace;
	Extensions* activeExtensions = nullptr;
	using Trace = std::vector<std::string>;

	const std::shared_ptr<Player> player;
	const std::shared_ptr<Player> partner;
	const std::shared_ptr<Item> item;
	const std::shared_ptr<Creature> target;

	// Runs one test body with a fresh registry, and releases the subscribers afterwards.
	template <typename Body>
	void withExtensions(Body body) {
		trace.clear();
		g_callbacks().clear();
		Extensions extensions;
		activeExtensions = &extensions;
		body(extensions);
		activeExtensions = nullptr;
		extensions.runShutdown();
		g_callbacks().clear();
	}

	bool trade() {
		return g_callbacks().checkCallback<EventCallback_t::playerOnTradeRequest>(player, partner, item);
	}
}

suite<"extensions"> extensionsSubscribersTest = [] {
	// Installs the test container (in-memory logger), which the registry logs through.
	InjectionFixture injectionFixture {};

	using namespace extensions_subscribers_test;
	using enum EventCallback_t;

	test("a subscriber is called and released at shutdown") = [] {
		withExtensions([](Extensions &extensions) {
			extensions.add("test", [](ExtensionContext &context) {
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("cpp");
					return true;
				});
			});

			g_callbacks().executeCallback<playerOnTradeRequest>(player, partner, item);
			expect(trace == Trace { "cpp" });

			extensions.runShutdown();
			expect(NativeSubscribers<playerOnTradeRequest>::list.empty());

			g_callbacks().executeCallback<playerOnTradeRequest>(player, partner, item);
			expect(eq(trace.size(), std::size_t { 1 }));
		});
	};

	test("no subscriber, no call") = [] {
		withExtensions([](Extensions &extensions) {
			extensions.add("test", [](ExtensionContext &context) {
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("trade");
					return true;
				});
			});

			uint64_t exp = 100;
			uint64_t rawExp = 100;
			g_callbacks().executeCallback<playerOnGainExperience>(player, target, std::ref(exp), std::ref(rawExp));

			expect(trace.empty());
			expect(eq(exp, uint64_t { 100 }));
		});
	};

	test("a reference argument is modified") = [] {
		withExtensions([](Extensions &extensions) {
			extensions.add("test", [](ExtensionContext &context) {
				context.subscribe<playerOnGainExperience>([](const std::shared_ptr<Player> &, const std::shared_ptr<Creature> &, uint64_t &exp, uint64_t &) {
					exp *= 2;
					return true;
				});
			});

			uint64_t exp = 100;
			uint64_t rawExp = 100;
			g_callbacks().executeCallback<playerOnGainExperience>(player, target, std::ref(exp), std::ref(rawExp));

			expect(eq(exp, uint64_t { 200 }));
			expect(eq(rawExp, uint64_t { 100 }));
		});
	};

	test("a refusal stops the check") = [] {
		withExtensions([](Extensions &extensions) {
			extensions.add("test", [](ExtensionContext &context) {
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("first");
					return false;
				});
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("second");
					return true;
				});
			});

			expect(!trade());
			expect(trace == Trace { "first" });

			trace.clear();
			g_callbacks().executeCallback<playerOnTradeRequest>(player, partner, item);
			expect(trace == Trace { "first", "second" });
		});
	};

	test("an old-style call site does not reach the subscribers") = [] {
		withExtensions([](Extensions &extensions) {
			extensions.add("test", [](ExtensionContext &context) {
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("cpp");
					return true;
				});
			});

			expect(g_callbacks().checkCallback(playerOnTradeRequest, &EventCallback::playerOnTradeRequest, player, partner, item));
			expect(trace.empty());
		});
	};

	test("a throwing subscriber is caught and refuses checks") = [] {
		withExtensions([](Extensions &extensions) {
			extensions.add("test", [](ExtensionContext &context) {
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) -> bool {
					trace.emplace_back("throw");
					throw std::runtime_error("subscriber failure");
				});
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) -> bool {
					trace.emplace_back("throw-int");
					throw 7;
				});
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("next");
					return true;
				});
			});

			expect(nothrow([] { g_callbacks().executeCallback<playerOnTradeRequest>(player, partner, item); }));
			// executeCallback ignores results, so every subscriber runs; a check stops at the first (throwing) refusal.
			expect(!trade());
			expect(trace == Trace { "throw", "throw-int", "next", "throw" });
		});
	};

	test("a shutdown during a check stops it and releases afterwards") = [] {
		withExtensions([](Extensions &extensions) {
			extensions.add("test", [](ExtensionContext &context) {
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("first");
					activeExtensions->runShutdown();
					// The running subscriber is still alive while it returns.
					trace.emplace_back(NativeSubscribers<playerOnTradeRequest>::list.empty() ? "released" : "kept");
					return true;
				});
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("second");
					return true;
				});
			});
			extensions.runStartup();

			expect(trade());
			expect(trace == Trace { "first", "kept" });
			expect(NativeSubscribers<playerOnTradeRequest>::list.empty());

			g_callbacks().executeCallback<playerOnTradeRequest>(player, partner, item);
			expect(eq(trace.size(), std::size_t { 2 }));
		});
	};

	test("a shutdown during a notify stops it and releases afterwards") = [] {
		withExtensions([](Extensions &extensions) {
			extensions.add("test", [](ExtensionContext &context) {
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("first");
					activeExtensions->runShutdown();
					return false;
				});
				context.subscribe<playerOnTradeRequest>([](const std::shared_ptr<Player> &, const std::shared_ptr<Player> &, const std::shared_ptr<Item> &) {
					trace.emplace_back("second");
					return true;
				});
			});

			g_callbacks().executeCallback<playerOnTradeRequest>(player, partner, item);
			expect(trace == Trace { "first" });
			expect(NativeSubscribers<playerOnTradeRequest>::list.empty());
		});
	};
};
