#include "pch.hpp"

#include <boost/ut.hpp>

#include "creatures/npcs/npc.hpp"
#include "items/items.hpp"

using namespace boost::ut;

namespace {
	// ItemType is non-copyable, so each case builds its own object.
	ItemType makeStackable(uint8_t stackSize) {
		ItemType item;
		item.stackable = true;
		item.stackSize = stackSize;
		return item;
	}

	ItemType makeSingle() {
		ItemType item;
		item.stackable = false;
		return item;
	}

	ItemType makeContainer() {
		ItemType item;
		item.stackable = false;
		item.group = ITEM_GROUP_CONTAINER;
		return item;
	}

	ItemType makeWrappable() {
		ItemType item;
		item.stackable = false;
		item.wrapableTo = 23398; // decoration kit, which is not a container
		return item;
	}
}

suite<"creatures"> npcCalculateBagCostTest = [] {
	// Npc::calculateBagCost is the upper bound luaNpcSellItem checks before creating anything,
	// so it has to cover at least what Game::createItem ends up charging for the containers.
	test("charging one bag per 20 slots when buying in shopping bags") = [] {
		expect(eq<uint64_t>(100, Npc::calculateBagCost(makeSingle(), 100, false, true)));
		// 10000 items of stack size 100 are 100 stacks, 100 stacks fill 5 bags
		expect(eq<uint64_t>(100, Npc::calculateBagCost(makeStackable(100), 10000, false, true)));
		expect(eq<uint64_t>(20, Npc::calculateBagCost(makeStackable(100), 25, false, true)));
		// wrappable items are created one by one, so they fill bags like single items
		expect(eq<uint64_t>(60, Npc::calculateBagCost(makeWrappable(), 50, false, true)));
	};

	test("charging nothing when the items are not bought in shopping bags") = [] {
		expect(eq<uint64_t>(0, Npc::calculateBagCost(makeSingle(), 100, false, false)));
		expect(eq<uint64_t>(0, Npc::calculateBagCost(makeStackable(100), 10000, false, false)));
	};

	test("charging every bought container as one bag when items are dropped with ignore capacity") = [] {
		// With dropOnMap the shopping bag is never created, but each created container is
		// counted by Game::addItemBatch and charged one shopping bag price.
		expect(eq<uint64_t>(1000, Npc::calculateBagCost(makeContainer(), 50, true, false)));
		expect(eq<uint64_t>(0, Npc::calculateBagCost(makeSingle(), 50, true, false)));
		// wrappable items become decoration kits, and that object is not a container
		expect(eq<uint64_t>(0, Npc::calculateBagCost(makeWrappable(), 50, true, false)));
	};

	test("charging the first bag for an empty purchase in shopping bags") = [] {
		// Game::addItemBatch creates the first bag before placing any item
		expect(eq<uint64_t>(20, Npc::calculateBagCost(makeSingle(), 0, false, true)));
	};
};
