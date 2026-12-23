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

#include "game/scheduling/events_scheduler.hpp"

#include "config/configmanager.hpp"
#include "kv/kv.hpp"
#include "lua/scripts/scripts.hpp"

#include <fstream>
#include <map>
#include <nlohmann/json.hpp>

namespace {
	std::string scheduleLowerCase(std::string text) {
		std::ranges::transform(text, text.begin(), [](unsigned char c) {
			return static_cast<char>(std::tolower(c));
		});
		return text;
	}

	int scheduleServerSaveSecond() {
		const auto parsed = event_rules::parseHour(g_configManager().getString(GLOBAL_SERVER_SAVE_TIME));
		return parsed.value_or(0);
	}

	EventWindow scheduleWindowOf(const event_rules::Window &window, int rewardDays) {
		if (!window.valid()) {
			return {};
		}
		return EventWindow { window.start, window.end, event_rules::addDays(window.end, rewardDays) };
	}

	std::string scheduleDateText(std::time_t at) {
		const auto local = event_rules::toLocal(at);
		return fmt::format("{:02}/{:02}/{:04}", local.tm_mon + 1, local.tm_mday, local.tm_year + 1900);
	}

	std::string scheduleHourText(std::time_t at) {
		const auto local = event_rules::toLocal(at);
		return fmt::format("{:02}:{:02}:{:02}", local.tm_hour, local.tm_min, local.tm_sec);
	}

	// events.json fields may be written as numbers, booleans or strings
	std::string scheduleJsonText(const nlohmann::json &object, const char* key) {
		if (!object.contains(key) || object[key].is_null()) {
			return {};
		}
		const auto &value = object[key];
		if (value.is_string()) {
			return value.get<std::string>();
		}
		if (value.is_boolean()) {
			return value.get<bool>() ? "1" : "0";
		}
		if (value.is_number()) {
			return std::to_string(value.get<int64_t>());
		}
		return {};
	}

	bool scheduleTextIsTrue(const std::string &text, bool fallback) {
		if (text.empty()) {
			return fallback;
		}
		const auto lower = scheduleLowerCase(text);
		return lower == "1" || lower == "true" || lower == "yes";
	}
}

void EventsScheduler::reset() {
	expSchedule = 100;
	lootSchedule = 100;
	bossLootSchedule = 100;
	skillSchedule = 100;
	spawnMonsterSchedule = 100;
	fiendishSchedule = 100;
	influencedSchedule = 100;
	events.clear();

	g_kv().scoped("eventscheduler")->remove("forge-chance");
	g_kv().scoped("eventscheduler")->remove("double-bestiary");
	g_kv().scoped("eventscheduler")->remove("double-bosstiary");
	g_kv().scoped("eventscheduler")->remove("fast-exercise");
	g_kv().scoped("eventscheduler")->remove("boss-cooldown");
}

std::vector<const ScheduledEvent*> EventsScheduler::entriesOf(const std::string &idOrName) const {
	std::vector<const ScheduledEvent*> found;
	const auto key = scheduleLowerCase(idOrName);
	for (const auto &event : events) {
		if (scheduleLowerCase(event.id) == key) {
			found.push_back(&event);
		}
	}
	if (found.empty()) {
		for (const auto &event : events) {
			if (scheduleLowerCase(event.name) == key) {
				// every entry of that event, by its id
				return entriesOf(event.id);
			}
		}
	}
	return found;
}

EventStatus EventsScheduler::resolve(const std::vector<const ScheduledEvent*> &entries, std::time_t at, bool withOverrides) const {
	EventStatus status;
	if (entries.empty()) {
		return status;
	}
	const auto &first = *entries.front();
	status.id = first.id;
	status.name = first.name;
	status.hidden = first.hidden;
	status.enabled = std::ranges::all_of(entries, [](const ScheduledEvent* entry) {
		return entry->enabled;
	});

	for (const auto* entry : entries) {
		const auto resolved = event_rules::resolve(entry->rule, at);
		if (resolved.current.valid() && (!status.current.valid() || resolved.current.start > status.current.start)) {
			status.current = scheduleWindowOf(resolved.current, entry->rewardDays);
		}
		if (resolved.last.valid() && (!status.last.valid() || resolved.last.end > status.last.end)) {
			status.last = scheduleWindowOf(resolved.last, entry->rewardDays);
		}
		if (resolved.next.valid() && (!status.next.valid() || resolved.next.start < status.next.start)) {
			status.next = scheduleWindowOf(resolved.next, entry->rewardDays);
		}
	}

	if (!status.enabled) {
		return status;
	}
	status.active = status.current.valid();

	if (withOverrides) {
		if (const auto it = overrides.find(status.id); it != overrides.end()) {
			const auto &gmOverride = it->second;
			if (gmOverride.stop) {
				if (at <= gmOverride.end) {
					status.stopped = true;
					status.active = false;
					if (status.current.valid()) {
						// a stopped window has no reward period
						status.last = EventWindow { status.current.start, gmOverride.start, gmOverride.start };
						status.current = {};
					}
				}
			} else {
				const EventWindow forced { gmOverride.start, gmOverride.end, event_rules::addDays(gmOverride.end, first.rewardDays) };
				if (at >= forced.start && at <= forced.end) {
					status.forced = true;
					status.active = true;
					status.current = forced;
				} else if (at > forced.end && (!status.last.valid() || forced.end > status.last.end)) {
					status.last = forced;
				}
			}
		}
	}

	if (status.active) {
		status.window = status.current;
	} else if (status.last.valid() && at <= status.last.rewardUntil) {
		status.window = status.last;
	} else {
		status.window = status.next;
	}
	return status;
}

bool EventsScheduler::isEntryActive(const ScheduledEvent &entry, std::time_t now) const {
	const auto entries = entriesOf(entry.id);
	const auto status = resolve(entries, now, true);
	if (!status.active) {
		return false;
	}
	if (status.forced) {
		// a forced event applies the rates of its first entry
		return &entry == entries.front();
	}
	return event_rules::resolve(entry.rule, now).current.valid();
}

std::vector<std::string> EventsScheduler::getActiveEvents() const {
	std::vector<std::string> activeEvents;
	const auto now = getTimeNow();
	for (const auto &id : getEventIds()) {
		const auto status = resolve(entriesOf(id), now, true);
		if (status.active) {
			activeEvents.emplace_back(status.name);
		}
	}
	return activeEvents;
}

std::vector<std::string> EventsScheduler::getEventIds() const {
	std::vector<std::string> ids;
	for (const auto &event : events) {
		if (std::ranges::find(ids, event.id) == ids.end()) {
			ids.emplace_back(event.id);
		}
	}
	return ids;
}

std::optional<EventStatus> EventsScheduler::getEvent(const std::string &idOrName, std::time_t at /* = 0*/) const {
	const auto entries = entriesOf(idOrName);
	if (entries.empty()) {
		return std::nullopt;
	}
	return resolve(entries, at == 0 ? getTimeNow() : at, at == 0);
}

bool EventsScheduler::isActive(const std::string &idOrName, std::time_t at /* = 0*/) const {
	const auto status = getEvent(idOrName, at);
	return status && status->active;
}

void EventsScheduler::loadOverrides() {
	if (overridesLoaded) {
		return;
	}
	overridesLoaded = true;
	const auto scope = g_kv().scoped("eventscheduler")->scoped("override");
	const auto now = getTimeNow();
	for (const auto &id : scope->keys()) {
		const auto value = scope->get(id);
		if (!value) {
			continue;
		}
		const auto number = [&value](const std::string &key) {
			const auto field = value->get(key);
			return field ? static_cast<std::time_t>(field->getNumber()) : std::time_t {};
		};
		EventOverride gmOverride;
		gmOverride.start = number("start");
		gmOverride.end = number("end");
		const auto stopField = value->get("stop");
		gmOverride.stop = stopField && stopField->get<BooleanType>();
		// a forced start lasts through its reward period (rewarddays of an events.xml entry; a
		// leftover reward period of an events.json entry ends with its window)
		const auto entries = entriesOf(id);
		const auto expires = gmOverride.stop || entries.empty() ? gmOverride.end : event_rules::addDays(gmOverride.end, entries.front()->rewardDays);
		if (expires < now) {
			scope->remove(id);
			continue;
		}
		overrides[id] = gmOverride;
		g_logger().info("EventScheduler: GM override for '{}': {} until {} {}", id, gmOverride.stop ? "stopped" : "started", scheduleDateText(gmOverride.end), scheduleHourText(gmOverride.end));
	}
}

void EventsScheduler::saveOverride(const std::string &id) const {
	const auto scope = g_kv().scoped("eventscheduler")->scoped("override");
	const auto it = overrides.find(id);
	if (it == overrides.end()) {
		scope->remove(id);
		return;
	}
	phmap::flat_hash_map<std::string, ValueWrapper> fields;
	fields.emplace("start", ValueWrapper(static_cast<double>(it->second.start)));
	fields.emplace("end", ValueWrapper(static_cast<double>(it->second.end)));
	fields.emplace("stop", ValueWrapper(it->second.stop));
	scope->set(id, ValueWrapper(fields));
}

EventOverrideResult EventsScheduler::forceStart(const std::string &idOrName, std::time_t seconds) {
	const auto entries = entriesOf(idOrName);
	if (entries.empty()) {
		return EventOverrideResult::Unknown;
	}
	const auto now = getTimeNow();
	const auto natural = resolve(entries, now, false);
	if (!natural.enabled) {
		return EventOverrideResult::Disabled;
	}
	overrides[natural.id] = EventOverride { now, now + std::max<std::time_t>(seconds, 60), false };
	saveOverride(natural.id);
	recomputeRates();
	return EventOverrideResult::Ok;
}

EventOverrideResult EventsScheduler::forceStop(const std::string &idOrName) {
	const auto entries = entriesOf(idOrName);
	if (entries.empty()) {
		return EventOverrideResult::Unknown;
	}
	const auto now = getTimeNow();
	const auto natural = resolve(entries, now, false);
	overrides.erase(natural.id);
	if (natural.current.valid()) {
		// stopped until its own window would have ended
		overrides[natural.id] = EventOverride { now, natural.current.end, true };
	}
	saveOverride(natural.id);
	recomputeRates();
	return EventOverrideResult::Ok;
}

EventOverrideResult EventsScheduler::clearOverride(const std::string &idOrName) {
	const auto entries = entriesOf(idOrName);
	if (entries.empty()) {
		return EventOverrideResult::Unknown;
	}
	const auto id = entries.front()->id;
	overrides.erase(id);
	saveOverride(id);
	recomputeRates();
	return EventOverrideResult::Ok;
}

bool EventsScheduler::parseRule(ScheduledEvent &event, const std::string &startDate, const std::string &endDate, const std::string &day, const std::string &weekday, const std::string &week, const std::string &days, const std::string &months, const std::string &startHour, const std::string &endHour, const std::string &hour) const {
	auto &rule = event.rule;
	bool recurring = true;
	if (!startDate.empty() || !endDate.empty()) {
		const auto start = event_rules::parseDate(startDate);
		const auto end = event_rules::parseDate(endDate);
		if (!start || !end || (start->year == 0) != (end->year == 0)) {
			g_logger().warn("{} - Invalid date or hour format for event '{}'", __FUNCTION__, event.name);
			return false;
		}
		rule.kind = start->year == 0 ? event_rules::Kind::Yearly : event_rules::Kind::Dated;
		rule.startYear = start->year;
		rule.startMonth = start->month;
		rule.startDay = start->day;
		rule.endYear = end->year;
		rule.endMonth = end->month;
		rule.endDay = end->day;
		recurring = rule.kind == event_rules::Kind::Yearly;
	} else if (!day.empty() || !weekday.empty()) {
		const int length = std::atoi(days.c_str());
		if (length < 1) {
			g_logger().warn("{} - Event '{}' needs 'days' (1 or more)", __FUNCTION__, event.name);
			return false;
		}
		rule.days = length;
		if (!day.empty()) {
			rule.kind = event_rules::Kind::Monthly;
			rule.day = std::atoi(day.c_str());
			if (rule.day < 1 || rule.day > 31) {
				g_logger().warn("{} - Event '{}' has an invalid 'day'", __FUNCTION__, event.name);
				return false;
			}
		} else {
			rule.kind = event_rules::Kind::Weekday;
			const auto parsedWeekday = event_rules::parseWeekday(weekday);
			rule.week = std::atoi(week.c_str());
			if (!parsedWeekday || rule.week < 1 || rule.week > 5) {
				g_logger().warn("{} - Event '{}' has an invalid 'weekday' or 'week'", __FUNCTION__, event.name);
				return false;
			}
			rule.weekday = *parsedWeekday;
		}
		const auto parsedMonths = event_rules::parseMonths(months);
		if (!parsedMonths || *parsedMonths == 0) {
			g_logger().warn("{} - Event '{}' has an invalid 'months'", __FUNCTION__, event.name);
			return false;
		}
		rule.months = *parsedMonths;
	} else {
		g_logger().warn("{} - Missing 'startdate' or 'enddate' for event '{}'", __FUNCTION__, event.name);
		return false;
	}

	// Dated entries keep their defaults (00:00 -> 23:59:59). Recurring entries run from server
	// save to server save.
	const int saveSecond = scheduleServerSaveSecond();
	const auto readHour = [&hour](const std::string &own, int fallback) -> std::optional<int> {
		const std::string &text = !own.empty() ? own : hour;
		if (text.empty()) {
			return fallback;
		}
		return event_rules::parseHour(text);
	};
	const auto startSecond = readHour(startHour, recurring ? saveSecond : 0);
	const auto endSecond = readHour(endHour, recurring ? saveSecond : 23 * 3600 + 59 * 60 + 59);
	if (!startSecond || !endSecond) {
		g_logger().warn("{} - Invalid date or hour format for event '{}'", __FUNCTION__, event.name);
		return false;
	}
	rule.startSecond = *startSecond;
	rule.endSecond = *endSecond;

	if (rule.kind == event_rules::Kind::Dated && event_rules::occurrences(rule, 0, 0).empty()) {
		g_logger().warn("{} - Event '{}' end time is before start time", __FUNCTION__, event.name);
		return false;
	}
	return true;
}

void EventsScheduler::applyRates(bool fromJson, std::time_t now, bool includeSpawn) {
	std::map<std::string, EventRates> eventsOnSameDay;
	for (const auto &event : events) {
		if (event.fromJson != fromJson || !isEntryActive(event, now)) {
			continue;
		}
		const auto &currentEventRates = event.rates;
		const auto &eventName = event.name;

		if (!fromJson) {
			// events.xml: every rate applies, a repeated one is only reported
			setExpSchedule(currentEventRates.exprate);
			setLootSchedule(currentEventRates.lootrate);
			setBossLootSchedule(currentEventRates.bosslootrate);
			if (includeSpawn) {
				setSpawnMonsterSchedule(currentEventRates.spawnrate);
			}
			setSkillSchedule(currentEventRates.skillrate);
			setFiendishSchedule(currentEventRates.fiendishrate);
			setInfluencedSchedule(currentEventRates.influencedrate);

			for (const auto &[existingName, rates] : eventsOnSameDay) {
				std::vector<std::string> modifiedRates;
				if (rates.exprate != 100 && currentEventRates.exprate != 100 && rates.exprate == currentEventRates.exprate) {
					modifiedRates.emplace_back("exprate");
				}
				if (rates.lootrate != 100 && currentEventRates.lootrate != 100 && rates.lootrate == currentEventRates.lootrate) {
					modifiedRates.emplace_back("lootrate");
				}
				if (rates.bosslootrate != 100 && currentEventRates.bosslootrate != 100 && rates.bosslootrate == currentEventRates.bosslootrate) {
					modifiedRates.emplace_back("bosslootrate");
				}
				if (rates.spawnrate != 100 && currentEventRates.spawnrate != 100 && rates.spawnrate == currentEventRates.spawnrate) {
					modifiedRates.emplace_back("spawnrate");
				}
				if (rates.skillrate != 100 && currentEventRates.skillrate != 100 && rates.skillrate == currentEventRates.skillrate) {
					modifiedRates.emplace_back("skillrate");
				}
				if (rates.fiendishrate != 100 && currentEventRates.fiendishrate != 100 && rates.fiendishrate == currentEventRates.fiendishrate) {
					modifiedRates.emplace_back("fiendishrate");
				}
				if (rates.influencedrate != 100 && currentEventRates.influencedrate != 100 && rates.influencedrate == currentEventRates.influencedrate) {
					modifiedRates.emplace_back("influencedrate");
				}
				if (!modifiedRates.empty()) {
					g_logger().warn("{} - Events '{}' and '{}' have the same rates [{}] on the same day.", __FUNCTION__, eventName, existingName, join(modifiedRates, ", "));
				}
			}
			eventsOnSameDay[eventName] = currentEventRates;
			continue;
		}

		// events.json: a rate another active event already applies is applied once
		bool applyExp = currentEventRates.exprate != 100;
		bool applyLoot = currentEventRates.lootrate != 100;
		bool applyBossLoot = currentEventRates.bosslootrate != 100;
		bool applySpawn = includeSpawn && currentEventRates.spawnrate != 100;
		bool applySkill = currentEventRates.skillrate != 100;
		bool applyFiendish = currentEventRates.fiendishrate != 100;
		bool applyInfluenced = currentEventRates.influencedrate != 100;
		bool applyForge = currentEventRates.forgeChance != 100;
		bool applyDoubleBestiary = currentEventRates.doubleBestiary;
		bool applyDoubleBosstiary = currentEventRates.doubleBossTiary;
		bool applyFastExercise = currentEventRates.fastExercise;
		bool applyBossCooldown = currentEventRates.bosscooldown != 100;
		std::unordered_map<std::string, std::vector<std::string>> duplicatedRates;
		for (const auto &[existingEventName, rates] : eventsOnSameDay) {
			if (applyExp && rates.exprate != 100 && rates.exprate == currentEventRates.exprate) {
				duplicatedRates[existingEventName].emplace_back("exprate");
				applyExp = false;
			}
			if (applyLoot && rates.lootrate != 100 && rates.lootrate == currentEventRates.lootrate) {
				duplicatedRates[existingEventName].emplace_back("lootrate");
				applyLoot = false;
			}
			if (applyBossLoot && rates.bosslootrate != 100 && rates.bosslootrate == currentEventRates.bosslootrate) {
				duplicatedRates[existingEventName].emplace_back("bosslootrate");
				applyBossLoot = false;
			}
			if (applySpawn && rates.spawnrate != 100 && rates.spawnrate == currentEventRates.spawnrate) {
				duplicatedRates[existingEventName].emplace_back("spawnrate");
				applySpawn = false;
			}
			if (applySkill && rates.skillrate != 100 && rates.skillrate == currentEventRates.skillrate) {
				duplicatedRates[existingEventName].emplace_back("skillrate");
				applySkill = false;
			}
			if (applyFiendish && rates.fiendishrate != 100 && rates.fiendishrate == currentEventRates.fiendishrate) {
				duplicatedRates[existingEventName].emplace_back("fiendishrate");
				applyFiendish = false;
			}
			if (applyInfluenced && rates.influencedrate != 100 && rates.influencedrate == currentEventRates.influencedrate) {
				duplicatedRates[existingEventName].emplace_back("influencedrate");
				applyInfluenced = false;
			}
			if (applyForge && rates.forgeChance != 100 && rates.forgeChance == currentEventRates.forgeChance) {
				duplicatedRates[existingEventName].emplace_back("forge-chance");
				applyForge = false;
			}
			if (applyDoubleBestiary && rates.doubleBestiary && rates.doubleBestiary == currentEventRates.doubleBestiary) {
				duplicatedRates[existingEventName].emplace_back("double-bestiary");
				applyDoubleBestiary = false;
			}
			if (applyDoubleBosstiary && rates.doubleBossTiary && rates.doubleBossTiary == currentEventRates.doubleBossTiary) {
				duplicatedRates[existingEventName].emplace_back("double-bosstiary");
				applyDoubleBosstiary = false;
			}
			if (applyFastExercise && rates.fastExercise && rates.fastExercise == currentEventRates.fastExercise) {
				duplicatedRates[existingEventName].emplace_back("fast-exercise");
				applyFastExercise = false;
			}
			if (applyBossCooldown && rates.bosscooldown != 100 && rates.bosscooldown == currentEventRates.bosscooldown) {
				duplicatedRates[existingEventName].emplace_back("bosscooldown");
				applyBossCooldown = false;
			}
		}

		if (applyExp) {
			setExpSchedule(currentEventRates.exprate);
		}
		if (applyLoot) {
			setLootSchedule(currentEventRates.lootrate);
		}
		if (applyBossLoot) {
			setBossLootSchedule(currentEventRates.bosslootrate);
		}
		if (applySpawn) {
			setSpawnMonsterSchedule(currentEventRates.spawnrate);
		}
		if (applySkill) {
			setSkillSchedule(currentEventRates.skillrate);
		}
		if (applyFiendish) {
			setFiendishSchedule(currentEventRates.fiendishrate);
		}
		if (applyInfluenced) {
			setInfluencedSchedule(currentEventRates.influencedrate);
		}
		if (applyForge) {
			g_kv().scoped("eventscheduler")->set("forge-chance", currentEventRates.forgeChance);
		}
		if (applyDoubleBestiary) {
			g_kv().scoped("eventscheduler")->set("double-bestiary", true);
		}
		if (applyDoubleBosstiary) {
			g_kv().scoped("eventscheduler")->set("double-bosstiary", true);
		}
		if (applyFastExercise) {
			g_kv().scoped("eventscheduler")->set("fast-exercise", true);
		}
		if (applyBossCooldown) {
			g_kv().scoped("eventscheduler")->set("boss-cooldown", currentEventRates.bosscooldown);
		}

		for (const auto &[duplicateEventName, rates] : duplicatedRates) {
			if (!rates.empty()) {
				g_logger().warn("{} - Events '{}' and '{}' have the same rates [{}] on the same day.", __FUNCTION__, eventName, duplicateEventName, join(rates, ", "));
			}
		}
		eventsOnSameDay[eventName] = currentEventRates;
	}
}

void EventsScheduler::recomputeRates() {
	expSchedule = 100;
	lootSchedule = 100;
	bossLootSchedule = 100;
	skillSchedule = 100;
	fiendishSchedule = 100;
	influencedSchedule = 100;
	g_kv().scoped("eventscheduler")->remove("forge-chance");
	g_kv().scoped("eventscheduler")->remove("double-bestiary");
	g_kv().scoped("eventscheduler")->remove("double-bosstiary");
	g_kv().scoped("eventscheduler")->remove("fast-exercise");
	g_kv().scoped("eventscheduler")->remove("boss-cooldown");

	const auto now = getTimeNow();
	applyRates(false, now, false);
	applyRates(true, now, false);
}

bool EventsScheduler::loadScheduleEventFromJson() {
	using json = nlohmann::json;
	const auto coreFolder = g_configManager().getString(CORE_DIRECTORY);
	const auto folder = coreFolder + "/json/eventscheduler/events.json";
	std::ifstream file(folder);
	if (!file.is_open()) {
		g_logger().warn("{} - File '{}' not found, skipping JSON event scheduler", __FUNCTION__, folder);
		return true;
	}

	json eventsJson;
	try {
		file >> eventsJson;
	} catch (const json::parse_error &e) {
		g_logger().error("{} - JSON parsing error in file '{}': {}", __FUNCTION__, folder, e.what());
		consoleHandlerExit();
		return false;
	}

	const auto firstNew = events.size();
	for (const auto &event : eventsJson["events"]) {
		ScheduledEvent entry;
		entry.fromJson = true;
		entry.name = event.value("name", "");
		entry.id = scheduleJsonText(event, "id");
		if (entry.id.empty()) {
			entry.id = entry.name;
		}
		entry.script = scheduleJsonText(event, "script");
		if (!parseRule(entry, scheduleJsonText(event, "startdate"), scheduleJsonText(event, "enddate"), scheduleJsonText(event, "day"), scheduleJsonText(event, "weekday"), scheduleJsonText(event, "week"), scheduleJsonText(event, "days"), scheduleJsonText(event, "months"), scheduleJsonText(event, "starthour"), scheduleJsonText(event, "endhour"), scheduleJsonText(event, "hour"))) {
			continue;
		}
		entry.rewardDays = std::max(0, std::atoi(scheduleJsonText(event, "rewarddays").c_str()));
		entry.hidden = scheduleTextIsTrue(scheduleJsonText(event, "hidden"), false);
		entry.enabled = scheduleTextIsTrue(scheduleJsonText(event, "enabled"), true);
		entry.description = scheduleJsonText(event, "description");
		if (event.contains("colors") && event["colors"].is_object()) {
			entry.colorDark = scheduleJsonText(event["colors"], "colordark");
			entry.colorLight = scheduleJsonText(event["colors"], "colorlight");
		}
		if (event.contains("details") && event["details"].is_object()) {
			const auto &details = event["details"];
			entry.displayPriority = std::atoi(scheduleJsonText(details, "displaypriority").c_str());
			entry.isSeasonal = scheduleTextIsTrue(scheduleJsonText(details, "isseasonal"), false);
			entry.specialEvent = scheduleTextIsTrue(scheduleJsonText(details, "specialevent"), false);
		}

		auto &currentEventRates = entry.rates;
		if (event.contains("ingame") && event["ingame"].is_object()) {
			const auto &ingame = event["ingame"];
			currentEventRates.exprate = static_cast<uint16_t>(ingame.value("exprate", 100));
			currentEventRates.lootrate = static_cast<uint32_t>(ingame.value("lootrate", 100));
			currentEventRates.bosslootrate = static_cast<uint32_t>(ingame.value("bosslootrate", 100));
			currentEventRates.spawnrate = static_cast<uint32_t>(ingame.value("spawnrate", 100));
			currentEventRates.skillrate = static_cast<uint16_t>(ingame.value("skillrate", 100));
			currentEventRates.fiendishrate = static_cast<uint16_t>(ingame.value("fiendishrate", 100));
			currentEventRates.influencedrate = static_cast<uint16_t>(ingame.value("influencedrate", 100));
			if (ingame.contains("forgechance")) {
				currentEventRates.forgeChance = static_cast<uint8_t>(ingame.value("forgechance", 100));
			} else if (ingame.contains("forge-chance")) {
				currentEventRates.forgeChance = static_cast<uint8_t>(ingame.value("forge-chance", 100));
			}
			currentEventRates.bosscooldown = static_cast<uint8_t>(ingame.value("bosscooldown", 100));
			currentEventRates.doubleBestiary = ingame.value("doublebestiary", false);
			currentEventRates.doubleBossTiary = ingame.value("doublebosstiary", false);
			if (ingame.contains("fastexercise")) {
				currentEventRates.fastExercise = ingame.value("fastexercise", false);
			} else if (ingame.contains("doubleexercise")) {
				currentEventRates.fastExercise = ingame.value("doubleexercise", false);
			}
		}
		events.emplace_back(std::move(entry));
	}

	loadOverrides();
	const auto now = getTimeNow();
	phmap::flat_hash_set<std::string> loadedScripts;
	for (size_t i = firstNew; i < events.size(); ++i) {
		const auto &event = events[i];
		if (event.script.empty() || !isEntryActive(event, now)) {
			continue;
		}
		if (loadedScripts.contains(event.script)) {
			g_logger().warn("{} - Script declaration '{}' is duplicated in '{}'", __FUNCTION__, event.script, folder);
			continue;
		}
		loadedScripts.insert(event.script);
		const std::filesystem::path filePath = std::filesystem::current_path() / coreFolder / "json" / "eventscheduler" / "scripts" / event.script;
		if (!std::filesystem::exists(filePath) || !std::filesystem::is_regular_file(filePath)) {
			g_logger().warn("{} - Cannot find script file '{}'", __FUNCTION__, filePath.string());
			return false;
		}
		if (!g_scripts().loadEventSchedulerScripts(filePath)) {
			g_logger().warn("{} - Cannot load the file '{}' on '{}/json/eventscheduler/scripts/'", __FUNCTION__, event.script, coreFolder);
			return false;
		}
	}

	applyRates(true, now, true);
	for (size_t i = firstNew; i < events.size(); ++i) {
		if (isEntryActive(events[i], now)) {
			g_logger().info("Active EventScheduler: {}", events[i].name);
		}
	}
	return true;
}

bool EventsScheduler::loadScheduleEventFromXml() {
	pugi::xml_document doc;
	const auto folder = g_configManager().getString(CORE_DIRECTORY) + "/XML/events.xml";
	if (!doc.load_file(folder.c_str())) {
		printXMLError(__FUNCTION__, folder, doc.load_file(folder.c_str()));
		consoleHandlerExit();
		return false;
	}

	const auto firstNew = events.size();
	for (const auto &eventNode : doc.child("events").children("event")) {
		ScheduledEvent entry;
		entry.name = eventNode.attribute("name").as_string();
		entry.id = eventNode.attribute("id").as_string();
		if (entry.id.empty()) {
			entry.id = entry.name;
		}
		entry.script = eventNode.attribute("script").as_string();
		const auto text = [&eventNode](const char* name) {
			return std::string(eventNode.attribute(name).as_string());
		};
		if (!parseRule(entry, text("startdate"), text("enddate"), text("day"), text("weekday"), text("week"), text("days"), text("months"), text("starthour"), text("endhour"), text("hour"))) {
			continue;
		}
		entry.rewardDays = std::max(0, eventNode.attribute("rewarddays").as_int(0));
		entry.hidden = eventNode.attribute("hidden").as_bool(false);
		entry.enabled = eventNode.attribute("enabled").as_bool(true);
		entry.description = eventNode.child("description").attribute("description").as_string();
		entry.colorDark = eventNode.child("colors").attribute("colordark").as_string();
		entry.colorLight = eventNode.child("colors").attribute("colorlight").as_string();
		entry.displayPriority = eventNode.child("details").attribute("displaypriority").as_int(0);
		entry.isSeasonal = eventNode.child("details").attribute("isseasonal").as_bool(false);
		entry.specialEvent = eventNode.child("details").attribute("specialevent").as_bool(false);

		auto &currentEventRates = entry.rates;
		for (const auto &ingameNode : eventNode.children()) {
			if (ingameNode.attribute("exprate")) {
				currentEventRates.exprate = static_cast<uint16_t>(ingameNode.attribute("exprate").as_uint());
			}
			if (ingameNode.attribute("lootrate")) {
				currentEventRates.lootrate = static_cast<uint16_t>(ingameNode.attribute("lootrate").as_uint());
			}
			if (ingameNode.attribute("bosslootrate")) {
				currentEventRates.bosslootrate = static_cast<uint16_t>(ingameNode.attribute("bosslootrate").as_uint());
			}
			if (ingameNode.attribute("spawnrate")) {
				currentEventRates.spawnrate = static_cast<uint16_t>(ingameNode.attribute("spawnrate").as_uint());
			}
			if (ingameNode.attribute("skillrate")) {
				currentEventRates.skillrate = static_cast<uint16_t>(ingameNode.attribute("skillrate").as_uint());
			}
			if (ingameNode.attribute("fiendishrate")) {
				currentEventRates.fiendishrate = static_cast<uint16_t>(ingameNode.attribute("fiendishrate").as_uint());
			}
			if (ingameNode.attribute("influencedrate")) {
				currentEventRates.influencedrate = static_cast<uint16_t>(ingameNode.attribute("influencedrate").as_uint());
			}
		}
		events.emplace_back(std::move(entry));
	}

	loadOverrides();
	const auto now = getTimeNow();
	phmap::flat_hash_set<std::string> loadedScripts;
	for (size_t i = firstNew; i < events.size(); ++i) {
		const auto &event = events[i];
		if (event.script.empty() || !isEntryActive(event, now)) {
			continue;
		}
		if (loadedScripts.contains(event.script)) {
			g_logger().warn("{} - Script declaration '{}' in duplicate 'data/XML/events.xml'.", __FUNCTION__, event.script);
			continue;
		}
		loadedScripts.insert(event.script);
		if (!g_scripts().loadEventSchedulerScripts(event.script)) {
			g_logger().warn("{} - Cannot load the file '{}' on '/events/scripts/scheduler/'", __FUNCTION__, event.script);
			return false;
		}
	}

	applyRates(false, now, true);
	for (size_t i = firstNew; i < events.size(); ++i) {
		if (isEntryActive(events[i], now)) {
			g_logger().info("Active EventScheduler: {}", events[i].name);
		}
	}
	return true;
}

bool EventsScheduler::writeCalendar() const {
	const auto now = getTimeNow();
	const int year = event_rules::toLocal(now).tm_year + 1900;
	const auto yearStart = event_rules::makeLocal(year, 1, 1, 0);
	const auto yearEnd = event_rules::makeLocal(year + 1, 1, 1, 0);

	struct Entry {
		const ScheduledEvent* event;
		event_rules::Window window;
	};
	std::vector<Entry> candidates;
	for (const auto &event : events) {
		if (event.hidden || !event.enabled) {
			continue;
		}
		// This year's windows, including one still running from last year. A window that starts
		// next year is left out: the client would draw it on this year's pages.
		for (const auto &window : event_rules::occurrences(event.rule, year - 1, year)) {
			if (window.end >= yearStart && window.start < yearEnd) {
				candidates.push_back(Entry { &event, window });
			}
		}
	}
	std::ranges::stable_sort(candidates, [](const Entry &a, const Entry &b) {
		if (a.event->displayPriority != b.event->displayPriority) {
			return a.event->displayPriority > b.event->displayPriority;
		}
		return a.window.start < b.window.start;
	});

	// The client shows at most 4 events a day: an entry that would be a 5th on any of its days
	// is left out whole, lowest display priority first.
	constexpr int maxPerDay = 4;
	const auto dayKey = [](std::time_t at) {
		const auto local = event_rules::toLocal(at);
		return (local.tm_year + 1900) * 1000 + local.tm_yday;
	};
	const auto daysOf = [&dayKey](const event_rules::Window &window) {
		std::vector<int> keys;
		for (std::time_t day = window.start; dayKey(day) <= dayKey(window.end); day = event_rules::addDays(day, 1)) {
			keys.push_back(dayKey(day));
		}
		return keys;
	};
	std::map<int, int> perDay;
	std::vector<Entry> shown;
	std::vector<std::string> dropped;
	for (const auto &candidate : candidates) {
		const auto keys = daysOf(candidate.window);
		const bool fits = std::ranges::all_of(keys, [&perDay](int key) {
			return perDay[key] < maxPerDay;
		});
		if (!fits) {
			dropped.emplace_back(fmt::format("{} {}", candidate.event->name, scheduleDateText(candidate.window.start)));
			continue;
		}
		for (const int key : keys) {
			++perDay[key];
		}
		shown.push_back(candidate);
	}
	std::ranges::stable_sort(shown, [](const Entry &a, const Entry &b) {
		return a.window.start < b.window.start;
	});

	pugi::xml_document doc;
	auto declaration = doc.append_child(pugi::node_declaration);
	declaration.append_attribute("version") = "1.0";
	declaration.append_attribute("encoding") = "UTF-8";
	doc.append_child(pugi::node_comment).set_value(" Written by the server at startup from events.xml and events.json: this year's windows as dates. Do not edit. ");
	auto root = doc.append_child("events");
	for (const auto &[event, window] : shown) {
		auto node = root.append_child("event");
		node.append_attribute("name") = event->name.c_str();
		node.append_attribute("startdate") = scheduleDateText(window.start).c_str();
		node.append_attribute("enddate") = scheduleDateText(window.end).c_str();
		node.append_attribute("starthour") = scheduleHourText(window.start).c_str();
		node.append_attribute("endhour") = scheduleHourText(window.end).c_str();
		node.append_child("description").append_attribute("description") = event->description.c_str();
		auto colors = node.append_child("colors");
		colors.append_attribute("colordark") = event->colorDark.c_str();
		colors.append_attribute("colorlight") = event->colorLight.c_str();
		auto details = node.append_child("details");
		details.append_attribute("displaypriority") = event->displayPriority;
		details.append_attribute("isseasonal") = event->isSeasonal ? 1 : 0;
		details.append_attribute("specialevent") = event->specialEvent ? 1 : 0;
	}

	// a failed write leaves the old file and is not fatal
	const auto path = g_configManager().getString(CORE_DIRECTORY) + "/XML/events_calendar.xml";
	const auto temporary = path + ".tmp";
	if (!doc.save_file(temporary.c_str(), "\t", pugi::format_default, pugi::encoding_utf8)) {
		g_logger().warn("{} - Cannot write '{}'", __FUNCTION__, temporary);
		return true;
	}
	std::error_code error;
	std::filesystem::rename(temporary, path, error);
	if (error) {
		g_logger().warn("{} - Cannot replace '{}': {}", __FUNCTION__, path, error.message());
		std::filesystem::remove(temporary, error);
		return true;
	}
	g_logger().info("Event calendar: {} windows written to '{}'{}", shown.size(), path, dropped.empty() ? std::string {} : fmt::format(", left out (4 a day): {}", join(dropped, ", ")));

	// Events switch at startup: the next start or end needs a restart (the daily one at server save).
	std::time_t nextChange = 0;
	for (const auto &id : getEventIds()) {
		const auto status = resolve(entriesOf(id), now, true);
		if (!status.enabled) {
			continue;
		}
		const auto change = status.active ? status.current.end : status.next.start;
		if (change > now && (nextChange == 0 || change < nextChange)) {
			nextChange = change;
		}
	}
	if (nextChange != 0) {
		g_logger().info("Event state is fixed until the next restart; next start or end: {} {}", scheduleDateText(nextChange), scheduleHourText(nextChange));
	}
	return true;
}

std::string EventsScheduler::join(const std::vector<std::string> &vec, const std::string &delim) {
	std::stringstream result;
	for (size_t i = 0; i < vec.size(); ++i) {
		result << vec[i];
		if (i != vec.size() - 1) {
			result << delim;
		}
	}
	return result.str();
}
