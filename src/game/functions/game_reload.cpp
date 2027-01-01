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

#include "game/functions/game_reload.hpp"

#include "config/configmanager.hpp"
#include "creatures/appearance/mounts/mounts.hpp"
#include "creatures/interactions/chat.hpp"
#include "creatures/monsters/monsters.hpp"
#include "creatures/monsters/spawns/spawn_monster.hpp"
#include "creatures/npcs/npcs.hpp"
#include "creatures/players/imbuements/imbuements.hpp"
#include "creatures/players/player.hpp"
#include "game/game.hpp"
#include "io/io_wheel.hpp"
#include "lib/di/container.hpp"
#include "lua/creature/events.hpp"
#include "lua/modules/modules.hpp"
#include "lua/scripts/lua_environment.hpp"
#include "lua/scripts/scripts.hpp"
#include "creatures/players/vocations/vocation.hpp"

#ifdef FEATURE_EXTENSIONS
	#include "extensions/extensions.hpp"
#endif

GameReload::GameReload() = default;
GameReload::~GameReload() = default;

GameReload &GameReload::getInstance() {
	return inject<GameReload>();
}

bool GameReload::init(Reload_t reloadTypes) {
	switch (reloadTypes) {
		case Reload_t::RELOAD_TYPE_ALL:
			return reloadAll();
		case Reload_t::RELOAD_TYPE_CHAT:
			return reloadChat();
		case Reload_t::RELOAD_TYPE_CONFIG:
			return reloadConfig();
		case Reload_t::RELOAD_TYPE_EVENTS:
			return reloadEvents();
		case Reload_t::RELOAD_TYPE_MODULES:
			return reloadModules();
		case Reload_t::RELOAD_TYPE_OUTFITS:
			return reloadOutfits();
		case Reload_t::RELOAD_TYPE_MOUNTS:
			return reloadMounts();
		case Reload_t::RELOAD_TYPE_FAMILIARS:
			return reloadFamiliars();
		case Reload_t::RELOAD_TYPE_IMBUEMENTS:
			return reloadImbuements();
		case Reload_t::RELOAD_TYPE_VOCATIONS:
			return reloadVocations();
		case Reload_t::RELOAD_TYPE_CORE:
			return reloadCore();
		case Reload_t::RELOAD_TYPE_GROUPS:
			return reloadGroups();
		case Reload_t::RELOAD_TYPE_SCRIPTS:
			return reloadScripts();
		case Reload_t::RELOAD_TYPE_ITEMS:
			return reloadItems();
		case Reload_t::RELOAD_TYPE_MONSTERS:
			return reloadMonsters();
		case Reload_t::RELOAD_TYPE_NPCS:
			return reloadNpcs();
		case Reload_t::RELOAD_TYPE_RAIDS:
			return reloadRaids();
		default:
			return false;
	}
}

uint8_t GameReload::getReloadNumber(Reload_t reloadTypes) {
	return magic_enum::enum_integer(reloadTypes);
}

// Helper function for logging reload status
void logReloadStatus(const std::string &name, bool result) {
	if (result) {
		g_logger().info("Reloaded: {}", name);
	} else {
		g_logger().error("Failed to reload: {}", name);
	}
}

namespace {
	// Every revscript folder, in the order CrystalServer::loadModules() loads them at boot: core libs,
	// core scripts, datapack libs, datapack scripts. The order is behaviour, not style: every registry
	// keeps the FIRST registration of a name or id (CreatureEvents, TalkActions, GlobalEvents, Actions,
	// MoveEvents), and datapack scripts read globals from both lib folders while they load. The old
	// reload loaded data-global/scripts BEFORE data/scripts, which flipped which copy of any duplicated
	// name ended up live, and never re-ran data-global/scripts/lib at all, so edits there were ignored.
	bool loadScriptFolders() {
		const auto &coreFolder = g_configManager().getString(CORE_DIRECTORY);
		const auto &datapackFolder = g_configManager().getString(DATA_DIRECTORY);

		bool result = g_scripts().loadScripts(coreFolder + "/scripts/lib", true, true);
		result = g_scripts().loadScripts(coreFolder + "/scripts", false, true) && result;
		result = g_scripts().loadScripts(datapackFolder + "/scripts/lib", true, true) && result;
		result = g_scripts().loadScripts(datapackFolder + "/scripts", false, true) && result;
		return result;
	}

	// Loads the monster files into the (already cleared) monster registry and re-points every map spawn
	// at the new types. Spawn blocks hold the shared_ptr<MonsterType> captured when the map loaded, so
	// without the refresh every respawn kept the boot-time type and a monster reload only affected
	// creatures created by name from Lua. Creatures already alive keep their type until they die.
	//
	// restoreScriptEvents() re-attaches the creature events that scripts put on monster types from
	// outside the monster files (onStartup MonsterType:registerEvent, e.g. the custom task system's
	// "TaskCreature" kill counter). Those startup events never run again on a reload, so without it every
	// monster spawned after /reload scripts or /reload monsters came without them.
	bool loadMonsterFolder() {
		const auto &datapackFolder = g_configManager().getString(DATA_DIRECTORY);
		g_monsters().setLoadingMonsterFiles(true);
		const bool result = g_scripts().loadScripts(datapackFolder + "/monster", false, true);
		g_monsters().setLoadingMonsterFiles(false);
		g_monsters().restoreScriptEvents();

		g_game().map.spawnsMonster.refreshMonsterTypes();
		for (auto &customSpawns : g_game().map.spawnsMonsterCustomMaps) {
			customSpawns.refreshMonsterTypes();
		}
		return result;
	}

	// vocations.xml only. Player::vocation is a shared_ptr into the map Vocations::reload() empties, so
	// every online player kept the OLD Vocation object (regeneration, speeds, gains, damage multipliers)
	// until relog. Re-pointing them applies the reloaded file at once.
	bool reloadVocationList() {
		const bool result = g_vocations().reload();
		if (result) {
			for ([[maybe_unused]] const auto &[playerId, player] : g_game().getPlayers()) {
				if (player) {
					player->setVocation(player->getVocationId());
				}
			}
		}
		logReloadStatus("Vocations", result);
		return result;
	}

	// The whole script layer, rebuilt in boot order.
	//
	// withItems first re-parses appearances + items.xml. It has to come BEFORE the scripts: Lua weapon,
	// rune, move event and NPC shop registration all write into ItemType (wield info, wand element,
	// rune level/magic level/charges, equip requirements, buy/sell prices), and at boot items.xml is
	// loaded before any of them. The old reloadScripts() reloaded items LAST: Items::clear() then
	// dropped every movement script that had just registered, the XML weapons overwrote the Lua ones,
	// and every ItemType field written by Lua was reset.
	//
	// Zones are deliberately NOT cleared (the old reload called Zone::clearZones()). Zone(name) hands
	// an existing zone back and addArea() is idempotent, so a script that re-creates its zone gets the
	// same object, creature caches intact - a boss room keeps knowing who is inside. clearZones() cut
	// every Lua zone out of the name registry, including zones made by libs that a scripts reload never
	// re-runs (data-global/lib/others/soulpit.lua's "soulpit"). Trade-off: an area REMOVED from a zone
	// in an edited script stays part of it until the next restart.
	bool reloadScriptLayer(bool withItems) {
		// Drops every Lua registration and the monster types. Weapons and move events created from
		// items.xml (script="weapon" / script="moveevent") survive: no script recreates them.
		g_scripts().clearAllScripts();

		bool result = true;
		if (withItems) {
			// Items::reload() drops the XML weapons and every move event and the re-parse registers the
			// XML ones again, so nothing is lost before the scripts below add theirs on top.
			result = Item::items.reload();
			logReloadStatus("Items", result);
		}

		result = loadScriptFolders() && result;

		// Scripts::clearAllScripts() -> g_spells().clear() threw away every Spell object, and all Wheel of
		// Destiny spell augments live ON those objects: IOWheel::initializeGlobalData() is the only code
		// that sets them and otherwise runs once, at GAME_STATE_INIT. Safe to repeat:
		// setWheelOfDestinyBoost() assigns rather than accumulates.
		g_game().getIOWheel()->initializeGlobalData(true);

		const bool monstersLoaded = loadMonsterFolder();
		logReloadStatus("Monsters", monstersLoaded);

		const bool npcsLoaded = g_npcs().reload();
		logReloadStatus("NPCs", npcsLoaded);

		return result && monstersLoaded && npcsLoaded;
	}
}

/*
 * From here down have the private members functions
 * These should only be used within the class itself
 * If it is necessary to call elsewhere, seriously think about creating a function that calls this
 * Changing this to public may cause some unexpected behavior or bug
 */
bool GameReload::reloadAll() {
	// One pass, in dependency order. The old loop called init() for every enum value, so the script
	// layer was rebuilt three times (VOCATIONS, SCRIPTS and ITEMS each started one), monsters and NPCs
	// three times each, and it reported success if any single step worked.
	bool result = reloadConfig();
	result = reloadCore() && result;
	result = reloadChat() && result;
	result = reloadEvents() && result;
	result = reloadModules() && result;
	result = reloadOutfits() && result;
	result = reloadMounts() && result;
	result = reloadFamiliars() && result;
	result = reloadImbuements() && result;
	result = reloadGroups() && result;
	result = reloadVocationList() && result;
	result = reloadItems() && result; // items + every script + monsters + NPCs
	result = reloadRaids() && result;
	return result;
}

bool GameReload::reloadChat() {
	const bool result = g_chat().load();
	logReloadStatus("Chat", result);
	return result;
}

bool GameReload::reloadConfig() {
	const bool result = g_configManager().reload();
	logReloadStatus("Config", result);
	return result;
}

bool GameReload::reloadEvents() {
	const bool result = g_events().loadFromXml();
	logReloadStatus("Events", result);
	return result;
}

bool GameReload::reloadModules() {
	const bool result = g_modules().reload();
	logReloadStatus("Modules", result);
	return result;
}

bool GameReload::reloadOutfits() {
	const bool result = g_game().outfits.reload();
	logReloadStatus("Outfits", result);
	return result;
}

bool GameReload::reloadMounts() {
	const bool result = g_game().mounts->reload();
	logReloadStatus("Mounts", result);
	return result;
}

bool GameReload::reloadFamiliars() {
	const bool result = g_game().familiars.reload();
	logReloadStatus("Familiars", result);
	return result;
}

bool GameReload::reloadImbuements() {
	const bool result = g_imbuements().reload();
	logReloadStatus("Imbuements", result);
	return result;
}

bool GameReload::reloadVocations() {
	const bool result = reloadVocationList();
	// Spells, weapons and move events resolve vocation NAMES to ids when they register, so a renamed
	// or renumbered vocation only takes effect once the scripts have registered again.
	reloadScripts();
	return result;
}

bool GameReload::reloadCore() {
	const auto &coreFolder = g_configManager().getString(CORE_DIRECTORY);
	const auto &datapackFolder = g_configManager().getString(DATA_DIRECTORY);

	// core.lua re-runs data/libs and <datapack>/lib (data/global.lua dofiles it). The two scripts/lib
	// folders hold the rest of the shared Lua; the datapack one was never re-run before.
	bool result = g_luaEnvironment().loadFile(coreFolder + "/core.lua", "core.lua") == 0;
	result = result && g_scripts().loadScripts(coreFolder + "/scripts/lib", true, true);
	result = result && g_scripts().loadScripts(datapackFolder + "/scripts/lib", true, true);

	logReloadStatus("Core", result);
	return result;
}

bool GameReload::reloadGroups() {
	const bool result = g_game().groups.reload();
	logReloadStatus("Groups", result);
	return result;
}

bool GameReload::reloadScripts() {
	const bool result = reloadScriptLayer(false);
	logReloadStatus("Scripts", result);
	return result;
}

bool GameReload::reloadItems() {
	// items.xml cannot be reloaded on its own: Items::clear() drops every move event and the XML weapons,
	// and the re-parse resets every ItemType field Lua writes when it registers. Rebuilding the script
	// layer on top restores all of it in boot order.
	const bool result = reloadScriptLayer(true);
	logReloadStatus("Scripts", result);
	return result;
}

bool GameReload::reloadMonsters() {
	// Monster files only. The old version also re-ran data/scripts/lib, which needs no reload for
	// monsters (MonsterType.register is defined there once) and registered a duplicate
	// "GameMigrations" globalevent every time.
	g_monsters().clear();
	const bool result = loadMonsterFolder();
	logReloadStatus("Monsters", result);
	return result;
}

bool GameReload::reloadNpcs() {
	const bool result = g_npcs().reload();
	logReloadStatus("NPCs", result);
	return result;
}

bool GameReload::reloadRaids() {
	if (g_configManager().getBoolean(DISABLE_LEGACY_RAIDS)) {
		// Nothing to reload here: the XML raid system is switched off (disableLegacyRaids) and
		// Raids::startup() refuses to start it, so this reported a failure every time. The live raids
		// are Lua (raids_schedule.lua) and come back with the scripts.
		g_logger().info("Reload raids: legacy XML raids are disabled, the Lua raids reload with scripts");
		return true;
	}

	const bool result = g_game().raids.reload() && g_game().raids.startup();
	logReloadStatus("Raids", result);
	return result;
}
