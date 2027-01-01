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

#include "creatures/npcs/npcs.hpp"

#include "config/configmanager.hpp"
#include "game/game.hpp"
#include "lua/scripts/lua_environment.hpp"
#include "lua/scripts/luascript.hpp"
#include "lua/scripts/scripts.hpp"
#include "lib/di/container.hpp"

bool NpcType::canSpawn(const Position &pos) const {
	bool canSpawn = true;
	const bool isDay = g_game().gameIsDay();

	if ((isDay && info.respawnType.period == RESPAWNPERIOD_NIGHT) || (!isDay && info.respawnType.period == RESPAWNPERIOD_DAY)) {
		// It will ignore day and night if underground
		canSpawn = (pos.z > MAP_INIT_SURFACE_LAYER && info.respawnType.underground);
	}

	return canSpawn;
}

bool NpcType::loadCallback(LuaScriptInterface* scriptInterface) {
	const int32_t id = scriptInterface->getEvent();
	if (id == -1) {
		g_logger().warn("[NpcType::loadCallback] - Event not found");
		return false;
	}

	info.scriptInterface = scriptInterface;
	switch (info.eventType) {
		case NPCS_EVENT_THINK:
			info.thinkEvent = id;
			break;
		case NPCS_EVENT_APPEAR:
			info.creatureAppearEvent = id;
			break;
		case NPCS_EVENT_DISAPPEAR:
			info.creatureDisappearEvent = id;
			break;
		case NPCS_EVENT_MOVE:
			info.creatureMoveEvent = id;
			break;
		case NPCS_EVENT_SAY:
			info.creatureSayEvent = id;
			break;
		case NPCS_EVENT_PLAYER_BUY:
			info.playerBuyEvent = id;
			break;
		case NPCS_EVENT_PLAYER_SELL:
			info.playerSellEvent = id;
			break;
		case NPCS_EVENT_PLAYER_CHECK_ITEM:
			info.playerLookEvent = id;
			break;
		case NPCS_EVENT_PLAYER_CLOSE_CHANNEL:
			info.playerCloseChannel = id;
			break;
		default:
			break;
	}

	return true;
}

void NpcType::loadShop(const std::shared_ptr<NpcType> &npcType, ShopBlock shopBlock) {
	ItemType &iType = Item::items.getItemType(shopBlock.itemId);

	// Registering item prices globaly.
	if (shopBlock.itemSellPrice > iType.sellPrice) {
		iType.sellPrice = shopBlock.itemSellPrice;
	}
	if (shopBlock.itemBuyPrice > iType.buyPrice) {
		iType.buyPrice = shopBlock.itemBuyPrice;
	}

	// Check if the item already exists in the shop vector and ignore it
	if (std::ranges::any_of(npcType->info.shopItemVector, [&shopBlock](const auto &shopIterator) {
			return shopIterator == shopBlock;
		})) {
		return;
	}

	if (shopBlock.childShop.empty()) {
		const bool &isContainer = iType.isContainer();
		if (isContainer) {
			for (const ShopBlock &child : shopBlock.childShop) {
				shopBlock.childShop.push_back(child);
			}
		}
	}
	npcType->info.shopItemVector.emplace_back(shopBlock);

	info.speechBubble = SPEECHBUBBLE_TRADE;
}

bool Npcs::load(bool loadLibs /* = true*/, bool loadNpcs /* = true*/, bool reloading /* = false*/) const {
	if (loadLibs) {
		const auto coreFolder = g_configManager().getString(CORE_DIRECTORY);
		return g_luaEnvironment().loadFile(coreFolder + "/npclib/load.lua", "load.lua") == 0;
	}
	if (loadNpcs) {
		const auto datapackFolder = g_configManager().getString(DATA_DIRECTORY);
		return g_scripts().loadScripts(datapackFolder + "/npc", false, reloading);
	}
	return false;
}

bool Npcs::reload() {
	// Close every shop window and NPC conversation first; the shop lists are rebuilt below.
	g_game().resetNpcs();

	// NpcType(name) hands back the EXISTING type when the name is already registered, so every NPC
	// script below writes into the same object the live Npcs point at, which is what lets them pick up
	// the new script in place. Everything registration APPENDS to is reset first, or each reload would
	// double voices, sounds and dialog options and keep shop rows the script no longer lists.
	for (const auto &[name, npcType] : npcs) {
		if (!npcType) {
			continue;
		}

		auto &info = npcType->info;
		info.voiceVector.clear();
		info.soundVector.clear();
		info.dialogOptions.clear();
		info.shopItemVector.clear();
		info.scripts.clear();
		info.speechBubble = SPEECHBUBBLE_NORMAL;
		info.currencyId = ITEM_GOLD_COIN;
		info.creatureAppearEvent = -1;
		info.creatureDisappearEvent = -1;
		info.creatureMoveEvent = -1;
		info.creatureSayEvent = -1;
		info.thinkEvent = -1;
		info.playerCloseChannel = -1;
		info.playerBuyEvent = -1;
		info.playerSellEvent = -1;
		info.playerLookEvent = -1;
	}

	// The registry is NOT emptied afterwards. The old code loaded the scripts and then cleared it, so
	// after one reload Npc::createNpc() found no type for any name: hirelings, Game.createNpc() and
	// everything else that creates an NPC by name failed until restart, and NpcType(name) built empty
	// types on demand. (Map NPC spawns hold their NpcType directly and were not affected.)
	if (!load(true, false, true)) {
		return false;
	}
	return load(false, true, true);
}

Npcs &Npcs::getInstance() {
	return inject<Npcs>();
}

std::shared_ptr<NpcType> Npcs::getNpcType(const std::string &name, bool create /* = false*/) {
	const std::string key = asLowerCaseString(name);
	auto it = npcs.find(key);

	if (it != npcs.end()) {
		return it->second;
	}

	return create ? npcs[key] = std::make_shared<NpcType>(name) : nullptr;
}
