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

#include "map/house/house.hpp"

#include "config/configmanager.hpp"
#include "game/game.hpp"
#include "game/scheduling/save_manager.hpp"
#include "io/ioguild.hpp"
#include "io/iologindata.hpp"
#include "items/bed.hpp"
#include "items/containers/inbox/inbox.hpp"
#include "lib/metrics/metrics.hpp"
#include "utils/pugicast.hpp"
#include "utils/tools.hpp"
#include "creatures/players/player.hpp"

namespace {
	bool playerExistsInDatabase(uint32_t guid) {
		return Database::getInstance().storeQuery(fmt::format("SELECT `id` FROM `players` WHERE `id` = {}", guid)) != nullptr;
	}
}

House::House(uint32_t houseId) :
	id(houseId) { }

void House::addTile(const std::shared_ptr<HouseTile> &tile) {
	tile->setFlag(TILESTATE_PROTECTIONZONE);
	houseTiles.push_back(tile);
	updateDoorDescription();
}

void House::setNewOwnerGuid(int32_t newOwnerGuid, bool serverStartup) {
	auto isTransferOnRestart = g_configManager().getBoolean(TOGGLE_HOUSE_TRANSFER_ON_SERVER_RESTART);
	if (!isTransferOnRestart) {
		setOwner(newOwnerGuid, true);
		return;
	}

	std::ostringstream query;
	query << "UPDATE `houses` SET `new_owner` = " << newOwnerGuid << " WHERE `id` = " << id;

	Database &db = Database::getInstance();
	db.executeQuery(query.str());
	if (!serverStartup) {
		setNewOwnership();
	}
}

void House::clearHouseInfo(bool preventOwnerDeletion) {
	// Remove players from beds
	for (const auto &bed : bedsList) {
		if (bed->getSleeper() != 0) {
			bed->wakeUp(nullptr);
		}
	}

	// Clean access lists
	if (!preventOwnerDeletion) {
		owner = 0;
		ownerAccountId = 0;
	}
	// Clean access lists
	setAccessList(SUBOWNER_LIST, "");
	setAccessList(GUEST_LIST, "");

	for (const auto &door : doorList) {
		door->setAccessList("");
	}
}

bool House::tryTransferOwnership(const std::shared_ptr<Player> &player, bool serverStartup) {
	bool transferSuccess = false;
	if (player) {
		transferSuccess = transferToDepot(player);
	} else {
		transferSuccess = transferToDepot();
	}
	if (!transferSuccess) {
		g_logger().warn("[{}] failed to transfer items from house {} to depot", __FUNCTION__, id);
		return false;
	}

	for (const auto &tile : houseTiles) {
		if (const CreatureVector* creatures = tile->getCreatures()) {
			for (int32_t i = creatures->size(); --i >= 0;) {
				const auto &creature = (*creatures)[i];
				kickPlayer(nullptr, creature->getPlayer());
			}
		}
	}

	clearHouseInfo(serverStartup);

	return transferSuccess;
}

bool House::setOwner(uint32_t guid, bool updateDatabase /* = true*/, const std::shared_ptr<Player> &player /* = nullptr*/) {
	if (isLoaded && owner == guid) {
		return true;
	}

	Database &db = Database::getInstance();
	std::string newOwnerName;
	uint32_t newOwnerAccountId = 0;
	if (guid != 0) {
		const std::string query = fmt::format("SELECT `name`, `account_id` FROM `players` WHERE `id` = {}", guid);
		DBResult_ptr result = db.storeQuery(query);
		if (!result) {
			g_logger().warn("[{}] cannot assign house {} to missing player {}", __FUNCTION__, id, guid);
			return false;
		}

		newOwnerName = result->getString("name");
		if (newOwnerName.empty()) {
			g_logger().warn("[{}] cannot assign house {} to player {} with an empty name", __FUNCTION__, id, guid);
			return false;
		}
		newOwnerAccountId = result->getNumber<uint32_t>("account_id");
	}

	const uint32_t previousOwner = owner;
	if (previousOwner != 0 && !tryTransferOwnership(player, false)) {
		return false;
	}

	if (updateDatabase && previousOwner != guid) {
		std::ostringstream query;
		query << "UPDATE `houses` SET `owner` = " << guid << ", `new_owner` = -1, `paid` = 0, `bidder` = 0, `bidder_name` = '', `highest_bid` = 0, `internal_bid` = 0, `bid_end_date` = 0, `state` = " << (guid > 0 ? 2 : 0) << " WHERE `id` = " << id;
		db.executeQuery(query.str());
	}

	isLoaded = true;

	if (guid != 0) {
		std::string strRentPeriod = asLowerCaseString(g_configManager().getString(HOUSE_RENT_PERIOD));
		time_t currentTime = time(nullptr);
		if (strRentPeriod == "yearly") {
			currentTime += 24 * 60 * 60 * 365;
		} else if (strRentPeriod == "monthly") {
			currentTime += 24 * 60 * 60 * 30;
		} else if (strRentPeriod == "weekly") {
			currentTime += 24 * 60 * 60 * 7;
		} else if (strRentPeriod == "daily") {
			currentTime += 24 * 60 * 60;
		} else {
			currentTime = 0;
		}

		paidUntil = currentTime;
	} else {
		paidUntil = 0;
	}

	rentWarnings = 0;

	if (guid != 0) {
		owner = guid;
		ownerName = std::move(newOwnerName);
		ownerAccountId = newOwnerAccountId;
		m_state = CyclopediaHouseState::Rented;
	} else {
		owner = 0;
		ownerName.clear();
		ownerAccountId = 0;
	}

	updateDoorDescription();
	return true;
}

void House::updateDoorDescription() const {
	std::ostringstream ss;
	if (owner != 0) {
		if (isGuildhall()) {
			ss << "It belongs to guildhall '" << houseName << "'. " << ownerName << " owns this guildhall.";
		} else {
			ss << "It belongs to house '" << houseName << "'. " << ownerName << " owns this house.";
		}
	} else {
		if (isGuildhall()) {
			ss << "It belongs to guildhall '" << houseName << "'. Nobody owns this guildhall.";
		} else {
			ss << "It belongs to house '" << houseName << "'. Nobody owns this house.";
		}
	}

	if (!g_configManager().getBoolean(CYCLOPEDIA_HOUSE_AUCTION)) {
		ss << " It is " << getSize() << " square meters.";
		const int32_t housePrice = getPrice();
		if (housePrice != -1) {
			if (g_configManager().getBoolean(HOUSE_PURSHASED_SHOW_PRICE) || owner == 0) {
				ss << " It costs " << formatNumber(getPrice()) << " gold coins.";
			}
			std::string strRentPeriod = asLowerCaseString(g_configManager().getString(HOUSE_RENT_PERIOD));
			if (strRentPeriod != "never") {
				ss << " The rent cost is " << formatNumber(getRent()) << " gold coins and it is billed " << strRentPeriod << ".";
			}
		}
	}

	for (const auto &it : doorList) {
		it->setAttribute(ItemAttribute_t::DESCRIPTION, ss.str());
	}
}

AccessHouseLevel_t House::getHouseAccessLevel(const std::shared_ptr<Player> &player) const {
	if (!player) {
		return HOUSE_OWNER;
	}

	if (g_configManager().getBoolean(HOUSE_OWNED_BY_ACCOUNT)) {
		if (ownerAccountId == player->getAccountId()) {
			return HOUSE_OWNER;
		}
	}

	if (player->hasFlag(PlayerFlags_t::CanEditHouses)) {
		return HOUSE_OWNER;
	}

	if (player->getGUID() == owner) {
		return HOUSE_OWNER;
	}

	if (subOwnerList.isInList(player)) {
		return HOUSE_SUBOWNER;
	}

	if (guestList.isInList(player)) {
		return HOUSE_GUEST;
	}

	return HOUSE_NOT_INVITED;
}

bool House::kickPlayer(const std::shared_ptr<Player> &player, const std::shared_ptr<Player> &target) {
	if (!target) {
		return false;
	}

	const auto &houseTile = std::dynamic_pointer_cast<HouseTile>(target->getTile());
	if (!houseTile || houseTile->getHouse() != static_self_cast<House>()) {
		return false;
	}

	if (getHouseAccessLevel(player) < getHouseAccessLevel(target) || target->hasFlag(PlayerFlags_t::CanEditHouses)) {
		return false;
	}

	const Position oldPosition = target->getPosition();
	if (g_game().internalTeleport(target, getEntryPosition()) == RETURNVALUE_NOERROR) {
		g_game().addMagicEffect(oldPosition, CONST_ME_POFF);
		g_game().addMagicEffect(getEntryPosition(), CONST_ME_TELEPORT);
	}
	return true;
}

void House::setAccessList(uint32_t listId, const std::string &textlist) {
	if (listId == GUEST_LIST) {
		guestList.parseList(textlist);
	} else if (listId == SUBOWNER_LIST) {
		subOwnerList.parseList(textlist);
	} else {
		const auto &door = getDoorByNumber(listId);
		if (door) {
			door->setAccessList(textlist);
		} else {
			// The door list is only loaded after the house items are loaded, so we need to save it here for later use
			m_doorListId[listId] = textlist;
		}

		// We dont have kick anyone
		return;
	}

	// kick uninvited players
	for (const std::shared_ptr<HouseTile> &tile : houseTiles) {
		if (const CreatureVector* creatures = tile->getCreatures()) {
			for (int32_t i = creatures->size(); --i >= 0;) {
				const auto &player = (*creatures)[i]->getPlayer();
				if (player && !isInvited(player)) {
					kickPlayer(nullptr, player);
				}
			}
		}
	}
}

bool House::transferToDepot() const {
	if (townId == 0) {
		return false;
	}

	const auto &player = g_game().getPlayerByGUID(owner);
	if (player) {
		return transferToDepot(player);
	}

	if (!playerExistsInDatabase(owner)) {
		g_logger().warn("[{}] owner {} of house {} no longer exists, deleting house items", __FUNCTION__, owner, id);
		removeAllItems();
		return true;
	}

	const auto tmpPlayer = std::make_shared<Player>(nullptr);
	if (!IOLoginData::loadPlayerById(tmpPlayer, owner)) {
		return false;
	}

	return transferToDepot(tmpPlayer);
}

void House::removeAllItems() const {
	for (const auto &tile : houseTiles) {
		const TileItemVector* items = tile->getItemList();
		if (!items) {
			continue;
		}

		ItemList toRemove;
		for (const auto &item : *items) {
			if (item->isWrapable() || item->isPickupable()) {
				toRemove.push_back(item);
			} else {
				handleContainer(toRemove, item);
			}
		}

		for (const auto &item : toRemove) {
			const ReturnValue ret = g_game().internalRemoveItem(item);
			if (ret != RETURNVALUE_NOERROR) {
				g_logger().warn("[{}] failed to remove item '{}' from house {}: {}", __FUNCTION__, item->getName(), id, getReturnMessage(ret));
			}
		}
	}
}

bool House::transferToDepot(const std::shared_ptr<Player> &player) const {
	if (townId == 0 || !player) {
		return false;
	}
	for (const auto &tile : houseTiles) {
		if (!transferToDepot(player, tile)) {
			return false;
		}
	}
	return true;
}

bool House::transferToDepot(const std::shared_ptr<Player> &player, const std::shared_ptr<HouseTile> &tile) const {
	if (townId == 0 || !player) {
		return false;
	}
	if (tile->getHouse().get() != this) {
		g_logger().debug("[{}] tile house is not this house", __FUNCTION__);
		return false;
	}

	ItemList moveItemList;
	std::unordered_map<std::shared_ptr<Item>, std::shared_ptr<Cylinder>> originOf;
	std::vector<std::shared_ptr<Container>> keepAlive;
	std::unordered_set<std::shared_ptr<Item>> detached;

	if (const TileItemVector* items = tile->getItemList()) {
		for (const auto &item : *items) {
			if (item->isWrapable()) {
				if (item->isWrapContainer()) {
					if (const auto &wrapContainer = item->getContainer()) {
						keepAlive.push_back(wrapContainer);
						for (const auto &containerItem : wrapContainer->getItemList()) {
							originOf[containerItem] = wrapContainer;
							detached.insert(containerItem);
						}
					}
				}
				handleWrapableItem(moveItemList, item, player, tile);
			} else if (item->isPickupable()) {
				moveItemList.push_back(item);
				originOf[item] = tile;
			} else {
				handleContainer(moveItemList, item);
				if (const auto &container = item->getContainer()) {
					for (const auto &containerItem : container->getItemList()) {
						originOf[containerItem] = container;
					}
				}
			}
		}
	}

	std::unordered_set<std::shared_ptr<Player>> playersToSave = { player };
	bool transferSuccess = true;

	for (const auto &item : moveItemList) {
		std::shared_ptr<Player> targetPlayer = player;

		if (item->hasOwner() && !item->isOwner(targetPlayer)) {
			const auto &itemOwner = g_game().getPlayerByGUID(item->getOwnerId(), true);
			if (itemOwner) {
				targetPlayer = itemOwner;
				playersToSave.insert(targetPlayer);
			} else {
				g_logger().warn("[{}] owner of item '{}' (GUID: {}) not found, skipping transfer", __FUNCTION__, item->getName(), item->getOwnerId());
				transferSuccess = false;
				continue;
			}
		}

		if (!item->getParent() || detached.contains(item)) {
			std::shared_ptr<Cylinder> from;
			if (const auto it = originOf.find(item); it != originOf.end()) {
				from = it->second;
			} else if (tile->getThingIndex(item) != -1) {
				from = tile;
			}

			if (!from || from->getThingIndex(item) == -1) {
				g_logger().warn("[{}] house {} item '{}' (id {}) without parent and unknown origin", __FUNCTION__, id, item->getName(), item->getID());
				transferSuccess = false;
				continue;
			}

			from->removeThing(item, item->getItemCount());
			const ReturnValue add = g_game().internalAddItem(targetPlayer->getInbox(), item, INDEX_WHEREEVER, FLAG_NOLIMIT);
			if (add != RETURNVALUE_NOERROR) {
				g_logger().warn("[{}] failed to add item '{}' to inbox of '{}': {}", __FUNCTION__, item->getName(), targetPlayer->getName(), getReturnMessage(add));
				transferSuccess = false;
			}
			continue;
		}

		const ReturnValue result = g_game().internalMoveItem(item->getParent(), targetPlayer->getInbox(), INDEX_WHEREEVER, item, item->getItemCount(), nullptr, FLAG_NOLIMIT);
		if (result != RETURNVALUE_NOERROR) {
			g_logger().warn("[{}] failed to transfer item '{}' from house {} to player '{}' inbox: {}", __FUNCTION__, item->getName(), id, targetPlayer->getName(), getReturnMessage(result));
			transferSuccess = false;
		}
	}
	for (const auto &playerToSave : playersToSave) {
		g_saveManager().savePlayer(playerToSave);
	}

	return transferSuccess;
}

bool House::hasItemOnTile() const {
	bool foundItem = false;
	for (const auto &tile : houseTiles) {
		if (const auto &items = tile->getItemList()) {
			for (const auto &item : *items) {
				if (!item) {
					continue;
				}

				if (item->isWrapable()) {
					foundItem = true;
					g_logger().error("It is not possible to purchase a house with wrap item inside: id '{}', name '{}'", item->getID(), item->getName());
					break;
				} else if (item->isPickupable()) {
					foundItem = true;
					g_logger().error("It is not possible to purchase a house with pickupable item inside: id '{}', name '{}'", item->getID(), item->getName());
					break;
				} else {
					if (item->getContainer() && (item->isPickupable() || item->isWrapable())) {
						foundItem = true;
						g_logger().error("It is not possible to purchase a house with container item inside: id '{}', name '{}'", item->getID(), item->getName());
						break;
					}
				}
			}
		}
	}

	return foundItem;
}

bool House::hasNewOwnership() const {
	return hasNewOwnerOnStartup;
}

void House::setNewOwnership() {
	hasNewOwnerOnStartup = true;
}

void House::handleWrapableItem(ItemList &moveItemList, const std::shared_ptr<Item> &item, const std::shared_ptr<Player> &player, const std::shared_ptr<HouseTile> &houseTile) const {
	if (item->isWrapContainer()) {
		g_logger().debug("[{}] found wrapable item '{}'", __FUNCTION__, item->getName());
		handleContainer(moveItemList, item);
	}

	const auto &newItem = g_game().wrapItem(item, houseTile->getHouse());
	if (newItem->isRemoved() && !newItem->getParent()) {
		g_logger().warn("[{}] item removed during wrapping - check ground type - player name: {} item id: {} position: {}", __FUNCTION__, player->getName(), item->getID(), houseTile->getPosition().toString());
		return;
	}

	moveItemList.push_back(newItem);
}

void House::handleContainer(ItemList &moveItemList, const std::shared_ptr<Item> &item) const {
	if (const auto &container = item->getContainer()) {
		for (const auto &containerItem : container->getItemList()) {
			moveItemList.push_back(containerItem);
		}
	}
}

bool House::getAccessList(uint32_t listId, std::string &list) const {
	if (listId == GUEST_LIST) {
		guestList.getList(list);
		return true;
	} else if (listId == SUBOWNER_LIST) {
		subOwnerList.getList(list);
		return true;
	}

	const auto &door = getDoorByNumber(listId);
	if (!door) {
		return false;
	}

	// Check if we have the list cached and set it to the door list
	const auto it = m_doorListId.find(listId);
	if (it != m_doorListId.end()) {
		list = it->second;

		// Set to the door and remove from cache
		door->setAccessList(list);
		m_doorListId.erase(it);
		return true;
	}

	return door->getAccessList(list);
}

bool House::isInAccessList(const std::shared_ptr<Player> &player, uint32_t listId) {
	if (listId == GUEST_LIST) {
		return guestList.isInList(player);
	} else if (listId == SUBOWNER_LIST) {
		return subOwnerList.isInList(player);
	}

	const auto &door = getDoorByNumber(listId);
	if (!door) {
		return false;
	}

	return door->accessList->isInList(player);
}

bool House::isInvited(const std::shared_ptr<Player> &player) const {
	return getHouseAccessLevel(player) != HOUSE_NOT_INVITED;
}

void House::addDoor(const std::shared_ptr<Door> &door) {
	doorList.push_back(door);
	door->setHouse(static_self_cast<House>());
	updateDoorDescription();
}

void House::removeDoor(const std::shared_ptr<Door> &door) {
	auto it = std::ranges::find(doorList, door);
	if (it != doorList.end()) {
		doorList.erase(it);
	}
}

uint32_t House::getBedCount() const {
	uint32_t count = 0;
	for (const auto &bed : bedsList) {
		if (bed->isBedComplete(bed->getNextBedItem())) {
			count++;
		}
	}
	return count / 2;
}

void House::addBed(const std::shared_ptr<BedItem> &bed) {
	if (std::ranges::find(bedsList, bed) == bedsList.end()) {
		bedsList.push_back(bed);
		bed->setHouse(static_self_cast<House>());
	}
}

void House::removeBed(const std::shared_ptr<BedItem> &bed) {
	bed->setHouse(nullptr);
	bedsList.remove(bed);
}

std::shared_ptr<Door> House::getDoorByNumber(uint32_t doorId) const {
	for (std::shared_ptr<Door> door : doorList) {
		if (door->getDoorId() == doorId) {
			return door;
		}
	}
	return nullptr;
}

std::shared_ptr<Door> House::getDoorByPosition(const Position &pos) const {
	for (const auto &door : doorList) {
		if (door->getPosition() == pos) {
			return door;
		}
	}
	return nullptr;
}

bool House::canEditAccessList(uint32_t listId, const std::shared_ptr<Player> &player) const {
	switch (getHouseAccessLevel(player)) {
		case HOUSE_OWNER:
			return true;

		case HOUSE_SUBOWNER:
			return listId == GUEST_LIST;

		default:
			return false;
	}
}

std::shared_ptr<HouseTransferItem> House::getTransferItem() {
	if (transferItem != nullptr) {
		return nullptr;
	}

	transfer_container->resetParent();
	transferItem = HouseTransferItem::createHouseTransferItem(static_self_cast<House>());
	transfer_container->addThing(transferItem);
	return transferItem;
}

void House::resetTransferItem() {
	if (transferItem) {
		auto tmpItem = transferItem;
		transferItem = nullptr;
		transfer_container->resetParent();
		transfer_container->removeThing(tmpItem, tmpItem->getItemCount());
	}
}

void House::calculateBidEndDate(uint8_t daysToEnd) {
	auto currentTimeMs = std::chrono::system_clock::now().time_since_epoch();

	auto now = std::chrono::system_clock::time_point(
		std::chrono::duration_cast<std::chrono::milliseconds>(currentTimeMs)
	);

	// Truncate to whole days since epoch
	days daysSinceEpoch = std::chrono::duration_cast<days>(now.time_since_epoch());

	// Get today's date at 00:00:00 UTC
	auto todayMidnight = std::chrono::system_clock::time_point(daysSinceEpoch);

	std::chrono::system_clock::time_point targetDay = todayMidnight + days(daysToEnd);

	const auto serverSaveTime = g_configManager().getString(GLOBAL_SERVER_SAVE_TIME);

	std::vector<int32_t> params = vectorAtoi(explodeString(serverSaveTime, ":"));
	int32_t hour = params.front();
	int32_t min = 0;
	int32_t sec = 0;
	if (params.size() > 1) {
		min = params[1];

		if (params.size() > 2) {
			sec = params[2];
		}
	}
	std::chrono::system_clock::time_point targetTime = targetDay + std::chrono::hours(hour) + std::chrono::minutes(min) + std::chrono::seconds(sec);

	std::time_t resultTime = std::chrono::system_clock::to_time_t(targetTime);
	std::tm* localTime = std::localtime(&resultTime);
	auto bidEndDate = static_cast<uint32_t>(std::mktime(localTime));

	this->m_bidEndDate = bidEndDate;
}

std::shared_ptr<HouseTransferItem> HouseTransferItem::createHouseTransferItem(const std::shared_ptr<House> &house) {
	auto transferItem = std::make_shared<HouseTransferItem>(house);
	transferItem->setID(ITEM_DOCUMENT_RO);
	transferItem->setSubType(1);
	std::ostringstream ss;
	ss << "It is a house transfer document for '" << house->getName() << "'.";
	transferItem->setAttribute(ItemAttribute_t::DESCRIPTION, ss.str());
	return transferItem;
}

void HouseTransferItem::onTradeEvent(TradeEvents_t event, const std::shared_ptr<Player> &owner) {
	if (event == ON_TRADE_TRANSFER) {
		if (house) {
			auto isTransferOnRestart = g_configManager().getBoolean(TOGGLE_HOUSE_TRANSFER_ON_SERVER_RESTART);
			auto ownershipTransferMessage = " The ownership will be transferred upon server restart.";
			const auto boughtMessage = fmt::format("You have successfully bought the house.{}", isTransferOnRestart ? ownershipTransferMessage : "");
			const auto soldMessage = fmt::format("You have successfully sold your house.{}", isTransferOnRestart ? ownershipTransferMessage : "");
			const auto oldOwner = g_game().getPlayerByGUID(house->getOwner());

			if (house->executeTransfer(static_self_cast<HouseTransferItem>(), owner)) {
				owner->sendTextMessage(MESSAGE_EVENT_ADVANCE, boughtMessage);

				if (oldOwner) {
					oldOwner->sendTextMessage(MESSAGE_EVENT_ADVANCE, soldMessage);
				}
			} else {
				owner->sendTextMessage(MESSAGE_EVENT_ADVANCE, "The house transfer failed. Ownership was not changed.");
			}
		}

		g_game().internalRemoveItem(static_self_cast<HouseTransferItem>(), 1);
	} else if (event == ON_TRADE_CANCEL) {
		if (house) {
			house->resetTransferItem();
		}
	}
}

bool House::executeTransfer(const std::shared_ptr<HouseTransferItem> &item, const std::shared_ptr<Player> &newOwner) {
	if (transferItem != item) {
		return false;
	}

	auto isTransferOnRestart = g_configManager().getBoolean(TOGGLE_HOUSE_TRANSFER_ON_SERVER_RESTART);
	if (isTransferOnRestart) {
		if (hasNewOwnerOnStartup) {
			transferItem = nullptr;
			return false;
		}

		setNewOwnerGuid(newOwner->getGUID(), false);
	} else if (!setOwner(newOwner->getGUID())) {
		transferItem = nullptr;
		return false;
	}
	transferItem = nullptr;
	return true;
}

void AccessList::parseList(const std::string &list) {
	const std::regex regexValidChars("[^a-zA-Z' \n*!@#]+");
	std::string validList = std::regex_replace(list, regexValidChars, "");

	// Remove empty lines
	std::istringstream iss(validList);
	std::ostringstream oss;
	std::string line;
	while (std::getline(iss, line)) {
		if (!line.empty()) {
			oss << line << '\n';
		}
	}
	validList = oss.str();

	playerList.clear();
	guildRankList.clear();
	allowEveryone = false;
	this->list = validList;
	if (list.empty()) {
		return;
	}

	auto lines = explodeString(validList, "\n", 100);
	for (auto &m_line : lines) {
		trimString(m_line);
		trim_left(m_line, '\t');
		trim_right(m_line, '\t');
		trimString(m_line);

		if (m_line.empty() || m_line.front() == '#' || m_line.length() > 100) {
			continue;
		}

		toLowerCaseString(m_line);

		const std::string::size_type at_pos = m_line.find('@');
		if (at_pos != std::string::npos) {
			if (at_pos == 0) {
				addGuild(m_line.substr(1));
			} else {
				addGuildRank(m_line.substr(0, at_pos - 1), m_line.substr(at_pos + 1));
			}
		} else if (m_line == "*") {
			allowEveryone = true;
		} else if (m_line.find_first_of("!*?") != std::string::npos) {
			// Remove regular expressions since they don't make much sense in houses
			continue;
		} else if (m_line.length() <= NETWORKMESSAGE_PLAYERNAME_MAXLENGTH) {
			addPlayer(m_line);
		}
	}
}

void AccessList::addPlayer(const std::string &name) {
	const auto &player = g_game().getPlayerByName(name);
	if (player) {
		playerList.insert(player->getGUID());
	} else {
		const uint32_t guid = IOLoginData::getGuidByName(name);
		if (guid != 0) {
			playerList.insert(guid);
		}
	}
}

namespace {
	std::shared_ptr<Guild> getGuildByName(const std::string &name) {
		const uint32_t guildId = IOGuild::getGuildIdByName(name);
		if (guildId == 0) {
			return nullptr;
		}

		const auto &guild = g_game().getGuild(guildId);
		if (guild) {
			return guild;
		}

		return IOGuild::loadGuild(guildId);
	}
}

void AccessList::addGuild(const std::string &name) {
	const auto &guild = getGuildByName(name);
	if (guild) {
		for (const auto &rank : guild->getRanks()) {
			guildRankList.insert(rank->id);
		}
	}
}

void AccessList::addGuildRank(const std::string &name, const std::string &guildName) {
	const auto &guild = getGuildByName(guildName);
	if (guild) {
		const GuildRank_ptr &rank = guild->getRankByName(name);
		if (rank) {
			guildRankList.insert(rank->id);
		}
	}
}

bool AccessList::isInList(const std::shared_ptr<Player> &player) const {
	if (allowEveryone) {
		return true;
	}

	auto playerIt = playerList.find(player->getGUID());
	if (playerIt != playerList.end()) {
		return true;
	}

	const auto &rank = player->getGuildRank();
	return rank && guildRankList.contains(rank->id);
}

void AccessList::getList(std::string &retList) const {
	retList = this->list;
}

Door::Door(uint16_t type) :
	Item(type) { }

Attr_ReadValue Door::readAttr(AttrTypes_t attr, PropStream &propStream) {
	if (attr == ATTR_HOUSEDOORID) {
		uint8_t doorId;
		if (!propStream.read<uint8_t>(doorId)) {
			return ATTR_READ_ERROR;
		}

		setDoorId(doorId);
		return ATTR_READ_CONTINUE;
	}
	return Item::readAttr(attr, propStream);
}

void Door::setHouse(std::shared_ptr<House> newHouse) {
	if (this->house != nullptr) {
		return;
	}

	this->house = std::move(newHouse);

	if (!accessList) {
		accessList = std::make_unique<AccessList>();
	}
}

bool Door::canUse(const std::shared_ptr<Player> &player) const {
	if (!house) {
		return true;
	}

	if (house->getHouseAccessLevel(player) >= HOUSE_SUBOWNER) {
		return true;
	}

	return accessList->isInList(player);
}

void Door::setAccessList(const std::string &textlist) {
	if (!accessList) {
		accessList = std::make_unique<AccessList>();
	}

	accessList->parseList(textlist);
}

bool Door::getAccessList(std::string &list) const {
	if (!house) {
		return false;
	}

	accessList->getList(list);
	return true;
}

void Door::onRemoved() {
	Item::onRemoved();

	if (house) {
		house->removeDoor(static_self_cast<Door>());
	}
}

std::shared_ptr<House> Houses::getHouseByPlayerId(uint32_t playerId) const {
	for (const auto &it : houseMap) {
		if (it.second->getOwner() == playerId) {
			return it.second;
		}
	}
	return nullptr;
}

std::vector<std::shared_ptr<House>> Houses::getAllHousesByPlayerId(uint32_t playerId) {
	std::vector<std::shared_ptr<House>> playerHouses;
	for (const auto &[id, house] : houseMap) {
		if (house->getOwner() == playerId) {
			playerHouses.emplace_back(house);
		}
	}
	return playerHouses;
}

std::shared_ptr<House> Houses::getHouseByBidderName(const std::string &bidderName) {
	for (const auto &[id, house] : houseMap) {
		if (house->getBidderName() == bidderName) {
			return house;
		}
	}
	return nullptr;
}

uint16_t Houses::getHouseCountByAccount(uint32_t accountId) {
	uint16_t count = 0;
	for (const auto &[id, house] : houseMap) {
		if (house->getOwnerAccountId() == accountId) {
			++count;
		}
	}
	return count;
}

bool Houses::loadHousesXML(const std::string &filename) {
	pugi::xml_document doc;
	const pugi::xml_parse_result result = doc.load_file(filename.c_str());
	if (!result) {
		printXMLError(__FUNCTION__, filename, result);
		return false;
	}

	for (const auto &houseNode : doc.child("houses").children()) {
		pugi::xml_attribute houseIdAttribute = houseNode.attribute("houseid");
		if (!houseIdAttribute) {
			return false;
		}

		auto houseId = pugi::cast<int32_t>(houseIdAttribute.value());

		const auto &house = getHouse(houseId);
		if (!house) {
			g_logger().error("[Houses::loadHousesXML] - Unknown house, id: {}", houseId);
			return false;
		}

		house->setName(houseNode.attribute("name").as_string());

		const Position entryPos(
			pugi::cast<uint16_t>(houseNode.attribute("entryx").value()),
			pugi::cast<uint16_t>(houseNode.attribute("entryy").value()),
			pugi::cast<uint16_t>(houseNode.attribute("entryz").value())
		);
		if (entryPos.x == 0 && entryPos.y == 0 && entryPos.z == 0) {
			g_logger().warn("[Houses::loadHousesXML] - Entry not set for house "
			                "name: {} with id: {}",
			                house->getName(), houseId);
		}
		house->setEntryPos(entryPos);

		house->setRent(pugi::cast<uint32_t>(houseNode.attribute("rent").value()));
		house->setSize(pugi::cast<uint32_t>(houseNode.attribute("size").value()));
		house->setTownId(pugi::cast<uint32_t>(houseNode.attribute("townid").value()));
		house->setClientId(pugi::cast<uint32_t>(houseNode.attribute("clientid").value()));

		auto guildhallAttr = houseNode.attribute("guildhall");
		if (!guildhallAttr.empty()) {
			house->setGuildhall(static_cast<bool>(guildhallAttr.as_bool()));
		}

		auto maxBedsAttr = houseNode.attribute("beds");
		int32_t maxBeds = -1;
		if (!maxBedsAttr.empty()) {
			maxBeds = pugi::cast<int32_t>(maxBedsAttr.value());
		}
		house->setMaxBeds(maxBeds);

		house->setOwner(0, false);
		addHouseClientId(house->getClientId(), house);
	}
	return true;
}

void Houses::payHouses(RentPeriod_t rentPeriod) const {
	if (rentPeriod == RENTPERIOD_NEVER) {
		return;
	}

	const time_t currentTime = time(nullptr);
	for (const auto &it : houseMap) {
		const auto &house = it.second;
		if (house->getOwner() == 0) {
			continue;
		}

		const uint32_t ownerId = house->getOwner();
		const auto &town = g_game().map.towns.getTown(house->getTownId());
		if (!town) {
			continue;
		}

		if (!g_game().getPlayerByGUID(ownerId) && !playerExistsInDatabase(ownerId)) {
			// Player no longer exists, reset house owner
			if (house->setOwner(0, true)) {
				house->setState(CyclopediaHouseState::Available);
			}
			continue;
		}

		g_logger().info("[payHouses] house {} owner {} town {}", house->getId(), ownerId, house->getTownId());

		const auto &player = g_game().getPlayerByGUID(ownerId, true);
		if (!player) {
			// Player doesn't exist, reset house owner
			if (house->setOwner(0, true)) {
				house->setState(CyclopediaHouseState::Available);
			}
			continue;
		}

		// Player hasn't logged in for a while, reset house owner
		auto daysToReset = g_configManager().getNumber(HOUSE_LOSE_AFTER_INACTIVITY);
		if (daysToReset > 0) {
			auto daysSinceLastLogin = (currentTime - player->getLastLoginSaved()) / (60 * 60 * 24);
			bool vipKeep = g_configManager().getBoolean(VIP_KEEP_HOUSE) && player->isVip();
			bool activityKeep = daysSinceLastLogin < daysToReset;
			if (vipKeep && !activityKeep) {
				g_logger().info("Player {} has not logged in for {} days, but is a VIP, so the house will not be reset.", player->getName(), daysToReset);
			} else if (!vipKeep && !activityKeep) {
				g_logger().info("Player {} has not logged in for {} days, so the house will be reset.", player->getName(), daysToReset);
				if (house->setOwner(0, true, player)) {
					house->setState(CyclopediaHouseState::Available);
				}
				g_saveManager().savePlayer(player);
				continue;
			}
		}

		const uint32_t rent = house->getRent();
		if (rent == 0 || house->getPaidUntil() > currentTime) {
			continue;
		}

		if (player->getBankBalance() >= rent && g_game().removeMoney(player, rent, 0, true)) {
			g_metrics().addCounter("balance_decrease", rent, { { "player", player->getName() }, { "context", "house_rent" } });

			time_t paidUntil = currentTime;
			switch (rentPeriod) {
				case RENTPERIOD_DAILY:
					paidUntil += 24 * 60 * 60;
					break;
				case RENTPERIOD_WEEKLY:
					paidUntil += 24 * 60 * 60 * 7;
					break;
				case RENTPERIOD_MONTHLY:
					paidUntil += 24 * 60 * 60 * 30;
					break;
				case RENTPERIOD_YEARLY:
					paidUntil += 24 * 60 * 60 * 365;
					break;
				default:
					break;
			}

			house->setPaidUntil(paidUntil);
		} else {
			if (house->getPayRentWarnings() < 7) {
				const int32_t daysLeft = 7 - house->getPayRentWarnings();

				const std::shared_ptr<Item> &letter = Item::CreateItem(ITEM_LETTER_STAMPED);
				std::string period;

				switch (rentPeriod) {
					case RENTPERIOD_DAILY:
						period = "daily";
						break;

					case RENTPERIOD_WEEKLY:
						period = "weekly";
						break;

					case RENTPERIOD_MONTHLY:
						period = "monthly";
						break;

					case RENTPERIOD_YEARLY:
						period = "annual";
						break;

					default:
						break;
				}

				std::ostringstream ss;
				ss << "Warning! \nThe " << period << " rent of " << house->getRent() << " gold for your house \"" << house->getName() << "\" is payable. Have it within " << daysLeft << " days or you will lose this house.";
				letter->setAttribute(ItemAttribute_t::TEXT, ss.str());
				const auto &playerInbox = player->getInbox();
				g_game().internalAddItem(playerInbox, letter, INDEX_WHEREEVER, FLAG_NOLIMIT);
				house->setPayRentWarnings(house->getPayRentWarnings() + 1);
			} else {
				if (house->setOwner(0, true, player)) {
					house->setState(CyclopediaHouseState::Available);
				}
			}
		}

		g_saveManager().savePlayer(player);
	}
}

uint32_t House::getRent() const {
	return static_cast<uint32_t>(g_configManager().getFloat(HOUSE_RENT_RATE) * static_cast<float>(rent));
}

uint32_t House::getPrice() const {
	auto sqmPrice = static_cast<uint32_t>(g_configManager().getNumber(HOUSE_PRICE_PER_SQM)) * getSize();
	auto rentPrice = static_cast<uint32_t>(static_cast<float>(getRent()) * g_configManager().getFloat(HOUSE_PRICE_RENT_MULTIPLIER));
	return sqmPrice + rentPrice;
}
