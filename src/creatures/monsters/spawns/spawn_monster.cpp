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

#include "creatures/monsters/spawns/spawn_monster.hpp"

#include "config/configmanager.hpp"
#include "creatures/monsters/monster.hpp"
#include "creatures/monsters/monsters.hpp"
#include "creatures/players/player.hpp"
#include "game/game.hpp"
#include "game/movement/position.hpp"
#include "game/scheduling/dispatcher.hpp"
#include "game/scheduling/events_scheduler.hpp"
#include "game/zones/zone.hpp"
#include "lua/callbacks/event_callback.hpp"
#include "lua/callbacks/events_callbacks.hpp"
#include "lua/creature/events.hpp"
#include "map/spectators.hpp"
#include "utils/pugicast.hpp"

static constexpr int32_t MONSTER_MINSPAWN_INTERVAL = 1000; // 1 second
static constexpr int32_t MONSTER_MAXSPAWN_INTERVAL = 86400000; // 1 day

namespace {
	// TEMP DEBUG (Mount Sternum cyclops timing) - remove after the respawn test
	bool respawnDbgBox(const Position &pos) {
		return pos.x >= 32500 && pos.x <= 32560 && pos.y >= 32040 && pos.y <= 32090;
	}
}

bool SpawnsMonster::loadFromXML(const std::string &filemonstername) {
	if (isLoaded()) {
		return true;
	}

	pugi::xml_document doc;
	const pugi::xml_parse_result result = doc.load_file(filemonstername.c_str());
	if (!result) {
		printXMLError(__FUNCTION__, filemonstername, result);
		return false;
	}

	this->filemonstername = filemonstername;
	loaded = true;

	std::string boostedNameGet = g_game().getBoostedMonsterName();

	spawnMonsterList.reserve(100000);
	for (const auto &spawnMonsterNode : doc.child("monsters").children()) {
		Position centerPos(
			pugi::cast<uint16_t>(spawnMonsterNode.attribute("centerx").value()),
			pugi::cast<uint16_t>(spawnMonsterNode.attribute("centery").value()),
			pugi::cast<uint16_t>(spawnMonsterNode.attribute("centerz").value())
		);

		int32_t radius;
		pugi::xml_attribute radiusAttribute = spawnMonsterNode.attribute("radius");
		if (radiusAttribute) {
			radius = pugi::cast<int32_t>(radiusAttribute.value());
		} else {
			radius = -1;
		}

		if (!spawnMonsterNode.first_child()) {
			g_logger().warn("[SpawnsMonster::loadFromXml] - Empty spawn at position: {} with radius: {}", centerPos.toString(), radius);
			continue;
		}

		const auto &spawnMonster = spawnMonsterList.emplace_back(std::make_shared<SpawnMonster>(centerPos, radius));
		for (const auto &childMonsterNode : spawnMonsterNode.children()) {
			if (strcasecmp(childMonsterNode.name(), "monster") == 0) {
				pugi::xml_attribute nameAttribute = childMonsterNode.attribute("name");
				if (!nameAttribute) {
					continue;
				}

				Direction dir;

				pugi::xml_attribute directionAttribute = childMonsterNode.attribute("direction");
				if (directionAttribute) {
					dir = static_cast<Direction>(pugi::cast<uint16_t>(directionAttribute.value()));
				} else {
					dir = DIRECTION_NORTH;
				}

				const auto xOffset = pugi::cast<int16_t>(childMonsterNode.attribute("x").value());
				const auto yOffset = pugi::cast<int16_t>(childMonsterNode.attribute("y").value());
				Position pos(
					static_cast<uint16_t>(centerPos.x + xOffset),
					static_cast<uint16_t>(centerPos.y + yOffset),
					centerPos.z
				);

				pugi::xml_attribute weightAttribute = childMonsterNode.attribute("weight");
				uint32_t weight = 1;
				if (weightAttribute) {
					weight = pugi::cast<uint32_t>(weightAttribute.value());
				}

				uint32_t scheduleInterval = g_configManager().getNumber(DEFAULT_RESPAWN_TIME);

				pugi::xml_attribute spawnTimeAttr = childMonsterNode.attribute("spawntime");
				if (spawnTimeAttr) {
					const auto xmlSpawnTime = pugi::cast<uint32_t>(spawnTimeAttr.value());
					if (xmlSpawnTime > 0) {
						scheduleInterval = xmlSpawnTime;
					} else {
						g_logger().warn("Invalid spawntime value '{}' for monster '{}'. Setting to default respawn time: {}", spawnTimeAttr.value(), nameAttribute.value(), scheduleInterval);
					}
				} else {
					g_logger().warn("Missing spawntime attribute for monster '{}'. Setting to default respawn time: {}", nameAttribute.value(), scheduleInterval);
				}

				spawnMonster->addMonster(nameAttribute.as_string(), pos, dir, scheduleInterval * 1000, weight);
			}
		}
	}

	// Clears unused memory that has been reserved
	spawnMonsterList.shrink_to_fit();
	return true;
}

void SpawnsMonster::startup() {
	if (!isLoaded()) {
		return;
	}

	if (isStarted()) {
		for (const auto &spawnMonster : spawnMonsterList) {
			spawnMonster->stopEvent();
			spawnMonster->removeMonsters();
		}
		started = false;
	}

	for (const auto &spawnMonster : spawnMonsterList) {
		spawnMonster->startup();
	}

	started = true;
}

void SpawnsMonster::clear() {
	for (const auto &spawnMonster : spawnMonsterList) {
		spawnMonster->stopEvent();
		spawnMonster->removeMonsters();
	}
	spawnMonsterList.clear();

	loaded = false;
	started = false;
	filemonstername.clear();
}

void SpawnsMonster::refreshMonsterTypes() {
	for (const auto &spawnMonster : spawnMonsterList) {
		if (spawnMonster) {
			spawnMonster->refreshMonsterTypes();
		}
	}
}

bool SpawnsMonster::isStarted() const {
	return started;
}

bool SpawnsMonster::isLoaded() const {
	return loaded;
}

std::vector<std::shared_ptr<SpawnMonster>> &SpawnsMonster::getspawnMonsterList() {
	return spawnMonsterList;
}

bool SpawnsMonster::isInZone(const Position &centerPos, int32_t radius, const Position &pos) {
	if (radius == -1) {
		return true;
	}

	return ((pos.getX() >= centerPos.getX() - radius) && (pos.getX() <= centerPos.getX() + radius) && (pos.getY() >= centerPos.getY() - radius) && (pos.getY() <= centerPos.getY() + radius));
}

uint32_t SpawnMonster::getNextCheckDelay() const {
	// Aim the timer at the earliest pending respawn instead of a fixed cadence, so the
	// improved-respawn (donation) halving lands exactly and is never quantized up.
	const int64_t now = OTSYS_TIME();
	int64_t best = interval;
	bool any = false;
	for (const auto &[id, sb] : spawnMonsterMap) {
		if (spawnedMonsterMap.contains(id)) {
			continue;
		}
		uint64_t effectiveInterval = sb.interval;
		if (g_game().isImprovedRespawnPosition(sb.pos)) {
			effectiveInterval /= 2;
		}
		const int64_t remaining = sb.lastSpawn + static_cast<int64_t>(effectiveInterval) - now;
		if (!any || remaining < best) {
			best = remaining;
			any = true;
		}
	}
	if (!any) {
		return interval;
	}

	return static_cast<uint32_t>(std::max<int64_t>(best, 1000));
}

void SpawnMonster::startSpawnMonsterCheck() {
	// called right when a spawned monster dies/despawns; the corpse is still inside
	// spawnedMonsterMap at this point, so run cleanup() NOW - it stamps lastSpawn at the
	// true death moment (not at the next timer tick) and frees the block
	cleanup();
	// re-aim a pending timer: another block may have scheduled a much later check
	if (checkSpawnMonsterEvent != 0) {
		g_dispatcher().stopEvent(checkSpawnMonsterEvent);
		checkSpawnMonsterEvent = 0;
	}
	const std::weak_ptr<SpawnMonster> weakSelf = static_self_cast<SpawnMonster>();
	checkSpawnMonsterEvent = g_dispatcher().scheduleEvent(
		getNextCheckDelay(),
		[weakSelf] {
			if (const auto self = weakSelf.lock()) {
				self->checkSpawnMonster();
			}
		},
		"SpawnMonster::checkSpawnMonster"
	);
}

SpawnMonster::~SpawnMonster() {
	stopEvent();
	removeMonsters();
}

bool SpawnMonster::findPlayer(const Position &pos) {
	auto spectators = Spectators().find<Player>(pos);
	return std::ranges::any_of(spectators, [](const auto &spectator) {
		return !spectator->getPlayer()->hasFlag(PlayerFlags_t::IgnoredByMonsters);
	});
}

bool SpawnMonster::isInSpawnMonsterZone(const Position &pos) const {
	return SpawnsMonster::isInZone(centerPos, radius, pos);
}

bool SpawnMonster::spawnMonster(uint32_t spawnMonsterId, spawnBlock_t &sb, const std::shared_ptr<MonsterType> &monsterType, bool startup /*= false*/) {
	if (spawnedMonsterMap.contains(spawnMonsterId)) {
		return false;
	}
	auto monster = std::make_shared<Monster>(monsterType);
	if (startup) {
		// No need to send out events to the surrounding since there is no one out there to listen!
		if (!g_game().internalPlaceCreature(monster, sb.pos, true)) {
			return false;
		}
	} else {
		g_logger().trace("[SpawnMonster] Spawning {} at {}", monsterType->name, sb.pos.toString());
		if (!g_game().placeCreature(monster, sb.pos, false, true)) {
			return false;
		}
	}

	monster->setDirection(sb.direction);
	monster->setSpawnMonster(static_self_cast<SpawnMonster>());
	monster->setMasterPos(sb.pos);

	if (respawnDbgBox(sb.pos)) {
		g_logger().debug("[RespawnDBG] SPAWNED block {} {} at {} ({} ms after death-stamp)", spawnMonsterId, monsterType->name, sb.pos.toString(), OTSYS_TIME() - sb.lastSpawn);
	}
	spawnedMonsterMap[spawnMonsterId] = monster;
	sb.lastSpawn = OTSYS_TIME();
	monster->onSpawn(sb.pos);
	return true;
}

void SpawnMonster::startup(bool delayed) {
	if (g_configManager().getBoolean(RANDOM_MONSTER_SPAWN)) {
		for (auto it = spawnMonsterMap.begin(); it != spawnMonsterMap.end(); ++it) {
			auto &[spawnMonsterId, sb] = *it;
			for (auto &[monsterType, weight] : sb.monsterTypes) {
				if (monsterType->isBoss()) {
					continue;
				}
				for (auto otherIt = std::next(it); otherIt != spawnMonsterMap.end(); ++otherIt) {
					auto &[id, otherSb] = *otherIt;
					if (id == spawnMonsterId) {
						continue;
					}
					if (otherSb.hasBoss()) {
						continue;
					}
					if (otherSb.monsterTypes.contains(monsterType)) {
						weight += otherSb.monsterTypes[monsterType];
					}
					otherSb.monsterTypes.emplace(monsterType, weight);
					sb.monsterTypes.emplace(monsterType, weight);
				}
			}
		}
	}
	const std::weak_ptr<SpawnMonster> weakSelf = static_self_cast<SpawnMonster>();
	const auto generation = spawnGeneration;
	for (auto &[spawnMonsterId, sb] : spawnMonsterMap) {
		const auto &mType = sb.getMonsterType();
		if (!mType) {
			continue;
		}
		if (delayed) {
			g_dispatcher().addEvent(
				[weakSelf, spawnMonsterId, mType, generation] {
					if (const auto self = weakSelf.lock()) {
						self->scheduleSpawn(spawnMonsterId, mType, 0, true, generation);
					}
				},
				__FUNCTION__
			);
		} else {
			scheduleSpawn(spawnMonsterId, mType, 0, true, generation);
		}
	}
}

void SpawnMonster::checkSpawnMonster() {
	if (checkSpawnMonsterEvent == 0) {
		return;
	}

	checkSpawnMonsterEvent = 0;
	cleanup();

	for (auto &[spawnMonsterId, sb] : spawnMonsterMap) {
		if (spawnedMonsterMap.contains(spawnMonsterId)) {
			continue;
		}

		const auto &mType = sb.getMonsterType();
		if (!mType) {
			continue;
		}
		bool spawnBlockedByPlayer = false;
		if (g_configManager().getBoolean(BLOCK_RESPAWN)) {
			spawnBlockedByPlayer = findPlayer(sb.pos);
		} else {
			spawnBlockedByPlayer = mType->info.isBlockable && findPlayer(sb.pos);
		}

		if (!mType->canSpawn(sb.pos) || spawnBlockedByPlayer) {
			sb.lastSpawn = OTSYS_TIME();
			continue;
		}
		// Cyclopedia Map area donations: boosted areas respawn twice as fast
		uint64_t effectiveInterval = sb.interval;
		if (g_game().isImprovedRespawnPosition(sb.pos)) {
			effectiveInterval /= 2;
		}
		if (OTSYS_TIME() < sb.lastSpawn + effectiveInterval) {
			continue;
		}

		if (mType->info.isBlockable) {
			spawnMonster(spawnMonsterId, sb, mType);
		} else {
			// stamp now: with the timer aimed at exact due times, re-checks land during the
			// 4.2s staging window and would queue duplicate staged chains (effect spam)
			sb.lastSpawn = OTSYS_TIME();
			scheduleSpawn(spawnMonsterId, mType, 3 * NONBLOCKABLE_SPAWN_MONSTER_INTERVAL, false, spawnGeneration);
		}
	}

	if (spawnedMonsterMap.size() < spawnMonsterMap.size()) {
		const std::weak_ptr<SpawnMonster> weakSelf = static_self_cast<SpawnMonster>();
		checkSpawnMonsterEvent = g_dispatcher().scheduleEvent(
			getNextCheckDelay(),
			[weakSelf] {
				if (const auto self = weakSelf.lock()) {
					self->checkSpawnMonster();
				}
			},
			"SpawnMonster::checkSpawnMonster"
		);
	}
}

void SpawnMonster::scheduleSpawn(uint32_t spawnMonsterId, const std::shared_ptr<MonsterType> &mType, int32_t interval, bool startup, uint64_t generation) {
	if (generation != spawnGeneration) {
		return;
	}

	const auto spawnIt = spawnMonsterMap.find(spawnMonsterId);
	if (spawnIt == spawnMonsterMap.end()) {
		return;
	}
	spawnBlock_t &sb = spawnIt->second;

	if (interval <= 0) {
		spawnMonster(spawnMonsterId, sb, mType, startup);
	} else {
		g_game().addMagicEffect(sb.pos, CONST_ME_TELEPORT);
		const std::weak_ptr<SpawnMonster> weakSelf = static_self_cast<SpawnMonster>();
		g_dispatcher().scheduleEvent(
			NONBLOCKABLE_SPAWN_MONSTER_INTERVAL,
			[weakSelf, spawnMonsterId, mType, interval, startup, generation] {
				if (const auto self = weakSelf.lock()) {
					self->scheduleSpawn(spawnMonsterId, mType, interval - NONBLOCKABLE_SPAWN_MONSTER_INTERVAL, startup, generation);
				}
			},
			"SpawnMonster::scheduleSpawn"
		);
	}
}

void SpawnMonster::cleanup() {
	for (auto it = spawnedMonsterMap.begin(); it != spawnedMonsterMap.end();) {
		const auto &monster = it->second;
		if (!monster || monster->isRemoved()) {
			if (monster) {
				monster->setSpawnMonster(nullptr);
			}
			auto spawnIt = spawnMonsterMap.find(it->first);
			if (spawnIt != spawnMonsterMap.end()) {
				spawnIt->second.lastSpawn = OTSYS_TIME();
				if (respawnDbgBox(spawnIt->second.pos)) {
					g_logger().debug("[RespawnDBG] DEAD block {} at {}", it->first, spawnIt->second.pos.toString());
				}
			}
			it = spawnedMonsterMap.erase(it);
		} else {
			++it;
		}
	}
}

const Position &SpawnMonster::getCenterPos() const {
	return centerPos;
}

bool SpawnMonster::addMonster(const std::string &name, const Position &pos, Direction dir, uint32_t scheduleInterval, uint32_t weight /*= 1*/) {
	std::string variant;
	for (const auto &zone : Zone::getZones(pos)) {
		if (!zone->getMonsterVariant().empty()) {
			variant = zone->getMonsterVariant() + "|";
			break;
		}
	}
	const auto &monsterType = g_monsters().getMonsterType(variant + name);
	if (!monsterType) {
		g_logger().error("Can not find {}", name);
		return false;
	}

	const uint32_t eventschedule = g_eventsScheduler().getSpawnMonsterSchedule();
	const std::string boostedMonster = g_game().getBoostedMonsterName();
	int32_t boostedrate = 1;
	if (name == boostedMonster) {
		boostedrate = 2;
	}
	auto rateSpawn = g_configManager().getNumber(RATE_SPAWN);
	// eventschedule is a whole percentage, so we need to multiply by 100 to match the order of magnitude of the other values
	scheduleInterval = scheduleInterval * 100 / std::max(static_cast<uint32_t>(1), (rateSpawn * boostedrate * eventschedule));
	if (scheduleInterval < MONSTER_MINSPAWN_INTERVAL) {
		g_logger().warn("[SpawnsMonster::addMonster] - {} {} spawntime cannot be less than {} seconds, set to {} by default.", name, pos.toString(), MONSTER_MINSPAWN_INTERVAL / 1000, MONSTER_MINSPAWN_INTERVAL / 1000);
		scheduleInterval = MONSTER_MINSPAWN_INTERVAL;
	} else if (scheduleInterval > MONSTER_MAXSPAWN_INTERVAL) {
		g_logger().warn("[SpawnsMonster::addMonster] - {} {} spawntime can not be more than {} seconds, set to {} by default", name, pos.toString(), MONSTER_MAXSPAWN_INTERVAL / 1000, MONSTER_MAXSPAWN_INTERVAL / 1000);
		scheduleInterval = MONSTER_MAXSPAWN_INTERVAL;
	}
	this->interval = std::gcd(this->interval, scheduleInterval);

	spawnBlock_t* sb = nullptr;
	uint32_t spawnMonsterId = spawnMonsterMap.size() + 1;
	for (auto &[id, maybeSb] : spawnMonsterMap) {
		if (maybeSb.pos == pos) {
			sb = &maybeSb;
			spawnMonsterId = id;
			break;
		}
	}
	if (sb) {
		if (sb->monsterTypes.contains(monsterType)) {
			g_logger().error("[SpawnMonster] Monster {} already exists in spawn block at {}", name, pos.toString());
			return false;
		}
		if (monsterType->isBoss() && !sb->monsterTypes.empty()) {
			g_logger().error("[SpawnMonster] Boss monster {} has been added to spawn block with other monsters. This is not allowed.", name);
			return false;
		}
		if (sb->hasBoss()) {
			g_logger().error("[SpawnMonster] Monster {} has been added to spawn block with a boss. This is not allowed.", name);
			return false;
		}
	}
	if (!sb) {
		sb = &spawnMonsterMap.emplace(spawnMonsterId, spawnBlock_t()).first->second;
	}
	sb->monsterTypes.emplace(monsterType, weight);
	sb->pos = pos;
	sb->direction = dir;
	sb->interval = scheduleInterval;
	sb->lastSpawn = 0;
	return true;
}

void SpawnMonster::removeMonster(const std::shared_ptr<Monster> &monster) {
	uint32_t spawnMonsterId = 0;
	for (const auto &[id, m] : spawnedMonsterMap) {
		if (m == monster) {
			spawnMonsterId = id;
			break;
		}
	}
	if (spawnMonsterId != 0) {
		if (monster) {
			monster->setSpawnMonster(nullptr);
		}
		// stamp the respawn timer at death/removal time; without this the wait was
		// counted from whenever cleanup() first ran, adding up to a full check tick
		auto spawnIt = spawnMonsterMap.find(spawnMonsterId);
		if (spawnIt != spawnMonsterMap.end()) {
			spawnIt->second.lastSpawn = OTSYS_TIME();
			if (respawnDbgBox(spawnIt->second.pos)) {
				g_logger().debug("[RespawnDBG] REMOVED block {} at {}", spawnMonsterId, spawnIt->second.pos.toString());
			}
		}
		spawnedMonsterMap.erase(spawnMonsterId);
	}
}

void SpawnMonster::removeMonsters() {
	++spawnGeneration;
	for (auto &[id, monster] : spawnedMonsterMap) {
		if (monster) {
			monster->setSpawnMonster(nullptr);
		}
	}
	spawnMonsterMap.clear();
	spawnedMonsterMap.clear();
}

void SpawnMonster::setMonsterVariant(const std::string &variant) {
	++spawnGeneration;
	for (auto &[monsterId, monsterInfo] : spawnMonsterMap) {
		if (monsterId == 0) {
			continue;
		}

		std::unordered_map<std::shared_ptr<MonsterType>, uint32_t> monsterTypes;
		for (const auto &[monsterType, weight] : monsterInfo.monsterTypes) {
			if (!monsterType || monsterType->typeName.empty()) {
				continue;
			}
			auto variantName = variant + "|" + monsterType->typeName;
			auto variantType = g_monsters().getMonsterType(variantName, true);
			if (variantType) {
				monsterTypes.emplace(variantType, weight);
			}
		}
		monsterInfo.monsterTypes = monsterTypes;
	}
}

void SpawnMonster::refreshMonsterTypes() {
	for ([[maybe_unused]] auto &[spawnMonsterId, sb] : spawnMonsterMap) {
		std::unordered_map<std::shared_ptr<MonsterType>, uint32_t> refreshedTypes;
		refreshedTypes.reserve(sb.monsterTypes.size());
		for (const auto &[oldType, weight] : sb.monsterTypes) {
			if (!oldType) {
				continue;
			}

			// The key Game.createMonsterType registered the type under (its uniqueName), the same one
			// setMonsterVariant() rebuilds.
			const std::string key = oldType->variantName.empty() ? oldType->typeName : oldType->variantName + "|" + oldType->typeName;
			const auto newType = g_monsters().getMonsterType(key, true);
			// A type whose file failed to load or was removed keeps spawning as it was, instead of
			// leaving the spawn empty until the next restart.
			refreshedTypes.try_emplace(newType ? newType : oldType, weight);
		}
		sb.monsterTypes = std::move(refreshedTypes);
	}
}

void SpawnMonster::stopEvent() {
	++spawnGeneration;
	if (checkSpawnMonsterEvent != 0) {
		g_dispatcher().stopEvent(checkSpawnMonsterEvent);
		checkSpawnMonsterEvent = 0;
	}
}

std::shared_ptr<MonsterType> spawnBlock_t::getMonsterType() const {
	if (monsterTypes.empty()) {
		return nullptr;
	}
	uint32_t totalWeight = 0;
	for (const auto &[mType, weight] : monsterTypes) {
		if (!mType) {
			continue;
		}
		if (mType->isBoss()) {
			if (monsterTypes.size() > 1) {
				g_logger().warn("[SpawnMonster] Boss monster {} has been added to spawn block with other monsters. This is not allowed.", mType->name);
			}
			return mType;
		}
		totalWeight += weight;
	}
	uint32_t randomWeight = uniform_random(0, totalWeight - 1);
	// order monsters by weight DESC
	std::vector<std::pair<std::shared_ptr<MonsterType>, uint32_t>> orderedMonsterTypes(monsterTypes.begin(), monsterTypes.end());
	std::ranges::sort(orderedMonsterTypes, [](const auto &a, const auto &b) {
		return a.second > b.second;
	});
	for (const auto &[mType, weight] : orderedMonsterTypes) {
		if (randomWeight < weight) {
			return mType;
		}
		randomWeight -= weight;
	}
	return nullptr;
}

bool spawnBlock_t::hasBoss() const {
	return std::ranges::any_of(monsterTypes, [](const auto &pair) {
		const auto &[monsterType, weight] = pair;
		return monsterType->isBoss();
	});
}
