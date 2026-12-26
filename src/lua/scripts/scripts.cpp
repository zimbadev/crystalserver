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

#include "lua/scripts/scripts.hpp"

#include "lib/di/container.hpp"
#include "config/configmanager.hpp"
#include "creatures/combat/spells.hpp"
#include "creatures/monsters/monsters.hpp"
#include "items/weapons/weapons.hpp"
#include "lua/callbacks/events_callbacks.hpp"
#include "lua/creature/creatureevent.hpp"
#include "lua/creature/movement.hpp"
#include "lua/creature/talkaction.hpp"
#include "lua/global/globalevent.hpp"

Scripts::Scripts() :
	scriptInterface("Scripts Interface") {
	scriptInterface.initState();
}

Scripts &Scripts::getInstance() {
	static Scripts instance;
	return instance;
}

void Scripts::clearAllScripts() const {
	g_actions().clear();
	g_creatureEvents().clear();
	g_talkActions().clear();
	g_globalEvents().clear();
	g_spells().clear();
	// Only what Lua registered. Weapons and move events built from items.xml (script="weapon" /
	// script="moveevent" - the plain melee and distance weapons, and the equip/deequip events that
	// apply item abilities) are not scripts: only Items::reload() recreates them, and a scripts
	// reload does not re-parse items.xml. Clearing them here would leave those weapons dead and
	// those items without their stats until restart.
	g_moveEvents().clear(true);
	g_weapons().clearScripted();
	g_callbacks().clear();
	g_monsters().clear();
}

bool Scripts::loadEventSchedulerScripts(const std::filesystem::path &filePath) {
	if (!std::filesystem::exists(filePath) || !std::filesystem::is_regular_file(filePath)) {
		g_logger().warn("{} - Cannot load file '{}'", __FUNCTION__, filePath.string());
		return false;
	}

	if (filePath.extension() == ".lua") {
		if (scriptInterface.loadFile(filePath.string(), filePath.filename().string()) == -1) {
			g_logger().error(filePath.string());
			g_logger().error(scriptInterface.getLastLuaError());
			return false;
		}
		return true;
	}

	return false;
}

bool Scripts::loadEventSchedulerScripts(const std::string &fileName) {
	auto coreFolder = g_configManager().getString(CORE_DIRECTORY);
	const auto dir = std::filesystem::current_path() / coreFolder / "events" / "scripts" / "scheduler";
	if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir)) {
		g_logger().warn("{} - Can not load folder 'scheduler' on {}/events/scripts'", __FUNCTION__, coreFolder);
		return false;
	}

	const std::filesystem::recursive_directory_iterator endit;
	for (std::filesystem::recursive_directory_iterator it(dir); it != endit; ++it) {
		if (std::filesystem::is_regular_file(*it) && it->path().extension() == ".lua") {
			if (it->path().filename().string() == fileName) {
				if (scriptInterface.loadFile(it->path().string(), it->path().filename().string()) == -1) {
					g_logger().error(it->path().string());
					g_logger().error(scriptInterface.getLastLuaError());
					continue;
				}
				return true;
			}
		}
	}

	return false;
}

bool Scripts::loadScripts(std::string_view folderName, bool isLib, bool reload) {
	const auto dir = std::filesystem::current_path() / folderName;

	// Checks if the folder exists and is really a folder
	if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir)) {
		g_logger().error("Can not load folder {}", folderName);
		return false;
	}

	// Declare a string variable to store the last directory
	std::string lastDirectory;

	// Recursive iterate through all entries in the directory
	for (const auto &entry : std::filesystem::recursive_directory_iterator(dir)) {
		// Get the filename of the entry as a string
		const auto &realPath = entry.path();
		std::string fileFolder = realPath.parent_path().filename().string();
		// Script folder, example: "actions"
		std::string scriptFolder = realPath.parent_path().string();

		// Create a string_view for the fileFolder and scriptFolder strings
		const std::string_view fileFolderView(fileFolder);
		const std::string_view scriptFolderView(scriptFolder);

		// Filename, example: "demon.lua"
		std::string file(realPath.filename().string());

		if (!std::filesystem::is_regular_file(entry) || realPath.extension() != ".lua") {
			// Skip this entry if it is not a regular file or does not have a .lua extension
			continue;
		}

		// Check if file start with "#"
		if (std::string disable("#");
		    file.front() == disable.front()) {
			// Send log of disabled script
			if (g_configManager().getBoolean(SCRIPTS_CONSOLE_LOGS)) {
				g_logger().info("[script]: {} [disabled]", realPath.filename().string());
			}
			// Skip for next loop and ignore disabled file
			continue;
		}

		// If the file is a library file or if the file's parent directory is not "lib" or "events"
		if (isLib || (fileFolderView != "lib" && fileFolderView != "events")) {
			// If console logs are enabled and the file is not a library file
			if (g_configManager().getBoolean(SCRIPTS_CONSOLE_LOGS)) {
				// If the current directory is different from the last directory that was logged
				if (lastDirectory.empty() || lastDirectory != scriptFolderView) {
					// Update the last directory variable and log the directory name
					g_logger().info("Loading folder: [{}]", realPath.parent_path().filename().string());
				}
				lastDirectory = realPath.parent_path().string();
			}

			// If the function 'loadFile' returns -1, then there was an error loading the file
			if (scriptInterface.loadFile(realPath.string(), realPath.filename().string()) == -1) {
				// Log the error and the file path, and skip to the next iteration of the loop.
				g_logger().error(realPath.string());
				g_logger().error(scriptInterface.getLastLuaError());
				continue;
			}
		}

		if (g_configManager().getBoolean(SCRIPTS_CONSOLE_LOGS)) {
			if (!reload) {
				g_logger().info("[script loaded]: {}", realPath.filename().string());
			} else {
				g_logger().info("[script reloaded]: {}", realPath.filename().string());
			}
		}
	}

	return true;
}
