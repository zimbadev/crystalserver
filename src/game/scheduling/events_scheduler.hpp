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

#pragma once

#include "game/scheduling/event_rules.hpp"
#include "lib/di/container.hpp"
#include "utils/tools.hpp"

#ifndef USE_PRECOMPILED_HEADERS
	#include <ctime>
	#include <map>
	#include <optional>
	#include <string>
	#include <vector>
#endif

struct EventRates {
	uint16_t exprate = 100;
	uint32_t lootrate = 100;
	uint32_t bosslootrate = 100;
	uint32_t spawnrate = 100;
	uint16_t skillrate = 100;
	uint16_t fiendishrate = 100;
	uint16_t influencedrate = 100;
	uint8_t forgeChance = 100;
	uint8_t bosscooldown = 100;
	bool doubleBestiary {};
	bool doubleBossTiary {};
	bool fastExercise {};
};

// One <event> of events.xml or one entry of events.json. Entries sharing an id are one event
// with several windows.
struct ScheduledEvent {
	std::string id;
	std::string name;
	std::string script;
	bool fromJson = false;
	event_rules::Rule rule;
	EventRates rates;
	int rewardDays = 0;
	bool hidden = false;
	bool enabled = true;
	// client calendar
	std::string description;
	std::string colorDark;
	std::string colorLight;
	int displayPriority = 0;
	bool isSeasonal = false;
	bool specialEvent = false;
};

struct EventWindow {
	std::time_t start = 0;
	std::time_t end = 0;
	// end of the reward period (= end when the event has none)
	std::time_t rewardUntil = 0;

	[[nodiscard]] bool valid() const {
		return end > 0;
	}
};

struct EventStatus {
	std::string id;
	std::string name;
	bool enabled = true;
	bool hidden = false;
	bool active = false;
	bool forced = false; // started by a GM override
	bool stopped = false; // stopped by a GM override
	// The event's window: the current one, else the last one while its reward period runs,
	// else the next one.
	EventWindow window;
	EventWindow last;
	EventWindow current;
	EventWindow next;
};

struct EventOverride {
	std::time_t start = 0;
	std::time_t end = 0;
	bool stop = false;
};

enum class EventOverrideResult : uint8_t {
	Ok,
	Unknown,
	Disabled,
};

class EventsScheduler {
public:
	EventsScheduler() = default;

	// Singleton - ensures we don't accidentally copy it.
	EventsScheduler(const EventsScheduler &) = delete;
	EventsScheduler &operator=(const EventsScheduler &) = delete;

	static EventsScheduler &getInstance() {
		return inject<EventsScheduler>();
	}

	bool loadScheduleEventFromJson();
	bool loadScheduleEventFromXml();

	// Event schedule
	uint16_t getExpSchedule() const {
		return expSchedule;
	}
	void setExpSchedule(uint16_t exprate) {
		expSchedule = (expSchedule * exprate) / 100;
	}

	uint32_t getLootSchedule() const {
		return lootSchedule;
	}
	void setLootSchedule(uint32_t lootrate) {
		lootSchedule = (lootSchedule * lootrate) / 100;
	}

	uint32_t getBossLootSchedule() const {
		return bossLootSchedule;
	}
	void setBossLootSchedule(uint32_t bosslootrate) {
		bossLootSchedule = (bossLootSchedule * bosslootrate) / 100;
	}

	uint32_t getSpawnMonsterSchedule() const {
		return spawnMonsterSchedule;
	}
	void setSpawnMonsterSchedule(uint32_t spawnrate) {
		spawnMonsterSchedule = (spawnMonsterSchedule * spawnrate) / 100;
	}

	uint16_t getFiendishSchedule() const {
		return fiendishSchedule;
	}
	void setFiendishSchedule(uint16_t fiendishrate) {
		fiendishSchedule = (fiendishSchedule * fiendishrate) / 100;
	}

	uint16_t getInfluencedSchedule() const {
		return influencedSchedule;
	}
	void setInfluencedSchedule(uint16_t influencedrate) {
		influencedSchedule = (influencedSchedule * influencedrate) / 100;
	}

	uint16_t getSkillSchedule() const {
		return skillSchedule;
	}
	void setSkillSchedule(uint16_t skillrate) {
		skillSchedule = (skillSchedule * skillrate) / 100;
	}

	void reset();

	[[nodiscard]] std::vector<std::string> getActiveEvents() const;

	// Every event (by id), at `at` (0 = now). Overrides count only for `at` = now.
	[[nodiscard]] std::vector<std::string> getEventIds() const;
	[[nodiscard]] std::optional<EventStatus> getEvent(const std::string &idOrName, std::time_t at = 0) const;
	[[nodiscard]] bool isActive(const std::string &idOrName, std::time_t at = 0) const;

	// GM overrides, kept in KV until they expire. Rates follow at once (recomputeRates).
	EventOverrideResult forceStart(const std::string &idOrName, std::time_t seconds);
	EventOverrideResult forceStop(const std::string &idOrName);
	EventOverrideResult clearOverride(const std::string &idOrName);

	// Resets and re-applies the rates of every active event. The spawn rate is left as it is:
	// spawns read it when they load, so a change applies at the next restart.
	void recomputeRates();

	// data/XML/events_calendar.xml: events.xml's format with each window resolved to dates, read
	// by the website for the client's Event Schedule.
	bool writeCalendar() const;

private:
	// Event schedule
	uint16_t expSchedule = 100;
	uint32_t lootSchedule = 100;
	uint32_t bossLootSchedule = 100;
	uint16_t skillSchedule = 100;
	uint32_t spawnMonsterSchedule = 100;
	uint16_t fiendishSchedule = 100;
	uint16_t influencedSchedule = 100;

	std::vector<ScheduledEvent> events;
	std::map<std::string, EventOverride, std::less<>> overrides;
	bool overridesLoaded = false;

	[[nodiscard]] std::vector<const ScheduledEvent*> entriesOf(const std::string &idOrName) const;
	[[nodiscard]] EventStatus resolve(const std::vector<const ScheduledEvent*> &entries, std::time_t at, bool withOverrides) const;
	[[nodiscard]] bool isEntryActive(const ScheduledEvent &entry, std::time_t now) const;
	bool parseRule(ScheduledEvent &event, const std::string &startDate, const std::string &endDate, const std::string &day, const std::string &weekday, const std::string &week, const std::string &days, const std::string &months, const std::string &startHour, const std::string &endHour, const std::string &hour) const;
	void applyRates(bool fromJson, std::time_t now, bool includeSpawn);
	void loadOverrides();
	void saveOverride(const std::string &id) const;

	static std::string join(const std::vector<std::string> &vec, const std::string &delim);
};

constexpr auto g_eventsScheduler = EventsScheduler::getInstance;
