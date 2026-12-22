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

#include "lua/functions/events/events_scheduler_functions.hpp"

#include "game/scheduling/events_scheduler.hpp"
#include "lua/functions/lua_functions_loader.hpp"

void EventsSchedulerFunctions::init(lua_State* L) {
	Lua::registerTable(L, "EventsScheduler");

	Lua::registerMethod(L, "EventsScheduler", "getEventSLoot", EventsSchedulerFunctions::luaEventsSchedulergetEventSLoot);
	Lua::registerMethod(L, "EventsScheduler", "getEventSBossLoot", EventsSchedulerFunctions::luaEventsSchedulergetEventSBossLoot);
	Lua::registerMethod(L, "EventsScheduler", "getEventSSkill", EventsSchedulerFunctions::luaEventsSchedulergetEventSSkill);
	Lua::registerMethod(L, "EventsScheduler", "getEventSExp", EventsSchedulerFunctions::luaEventsSchedulergetEventSExp);
	Lua::registerMethod(L, "EventsScheduler", "getSpawnMonsterSchedule", EventsSchedulerFunctions::luaEventsSchedulergetSpawnMonsterSchedule);
	Lua::registerMethod(L, "EventsScheduler", "getEventSFiendish", EventsSchedulerFunctions::luaEventsSchedulergetEventSFiendish);
	Lua::registerMethod(L, "EventsScheduler", "getEventSInfluenced", EventsSchedulerFunctions::luaEventsSchedulergetEventSInfluenced);

	Lua::registerMethod(L, "EventsScheduler", "isActive", EventsSchedulerFunctions::luaEventsSchedulerIsActive);
	Lua::registerMethod(L, "EventsScheduler", "getEvent", EventsSchedulerFunctions::luaEventsSchedulerGetEvent);
	Lua::registerMethod(L, "EventsScheduler", "getEvents", EventsSchedulerFunctions::luaEventsSchedulerGetEvents);
	Lua::registerMethod(L, "EventsScheduler", "getActiveEvents", EventsSchedulerFunctions::luaEventsSchedulerGetActiveEvents);
	Lua::registerMethod(L, "EventsScheduler", "forceStart", EventsSchedulerFunctions::luaEventsSchedulerForceStart);
	Lua::registerMethod(L, "EventsScheduler", "forceStop", EventsSchedulerFunctions::luaEventsSchedulerForceStop);
	Lua::registerMethod(L, "EventsScheduler", "clearOverride", EventsSchedulerFunctions::luaEventsSchedulerClearOverride);
	Lua::registerMethod(L, "EventsScheduler", "recomputeRates", EventsSchedulerFunctions::luaEventsSchedulerRecomputeRates);
}

namespace {
	void pushEventWindow(lua_State* L, const EventWindow &window) {
		lua_createtable(L, 0, 3);
		Lua::setField(L, "startTime", static_cast<lua_Number>(window.start));
		Lua::setField(L, "endTime", static_cast<lua_Number>(window.end));
		Lua::setField(L, "rewardUntil", static_cast<lua_Number>(window.rewardUntil));
	}

	std::time_t eventOptionalTime(lua_State* L, int32_t arg) {
		return Lua::isNumber(L, arg) ? static_cast<std::time_t>(Lua::getNumber<int64_t>(L, arg)) : 0;
	}

	int pushEventOverrideResult(lua_State* L, EventOverrideResult result) {
		switch (result) {
			case EventOverrideResult::Ok:
				Lua::pushBoolean(L, true);
				return 1;
			case EventOverrideResult::Disabled:
				Lua::pushBoolean(L, false);
				Lua::pushString(L, "disabled");
				return 2;
			default:
				Lua::pushBoolean(L, false);
				Lua::pushString(L, "unknown");
				return 2;
		}
	}
}

int EventsSchedulerFunctions::luaEventsSchedulerIsActive(lua_State* L) {
	// EventsScheduler.isActive(idOrName[, at])
	Lua::pushBoolean(L, g_eventsScheduler().isActive(Lua::getString(L, 1), eventOptionalTime(L, 2)));
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulerGetEvent(lua_State* L) {
	// EventsScheduler.getEvent(idOrName[, at])
	// The top-level startTime/endTime/rewardUntil are the event's window: the current one, else
	// the last one while its reward period runs, else the next one. GM overrides count only
	// without `at`.
	const auto status = g_eventsScheduler().getEvent(Lua::getString(L, 1), eventOptionalTime(L, 2));
	if (!status) {
		lua_pushnil(L);
		return 1;
	}
	lua_createtable(L, 0, 14);
	Lua::setField(L, "id", status->id);
	Lua::setField(L, "name", status->name);
	Lua::pushBoolean(L, status->enabled);
	lua_setfield(L, -2, "enabled");
	Lua::pushBoolean(L, status->hidden);
	lua_setfield(L, -2, "hidden");
	Lua::pushBoolean(L, status->active);
	lua_setfield(L, -2, "active");
	Lua::pushBoolean(L, status->forced);
	lua_setfield(L, -2, "forced");
	Lua::pushBoolean(L, status->stopped);
	lua_setfield(L, -2, "stopped");
	Lua::setField(L, "startTime", static_cast<lua_Number>(status->window.start));
	Lua::setField(L, "endTime", static_cast<lua_Number>(status->window.end));
	Lua::setField(L, "rewardUntil", static_cast<lua_Number>(status->window.rewardUntil));
	if (status->last.valid()) {
		pushEventWindow(L, status->last);
		lua_setfield(L, -2, "last");
	}
	if (status->current.valid()) {
		pushEventWindow(L, status->current);
		lua_setfield(L, -2, "current");
	}
	if (status->next.valid()) {
		pushEventWindow(L, status->next);
		lua_setfield(L, -2, "next");
	}
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulerGetEvents(lua_State* L) {
	// EventsScheduler.getEvents() -> { id, ... } (events.xml order, then events.json)
	const auto ids = g_eventsScheduler().getEventIds();
	lua_createtable(L, static_cast<int>(ids.size()), 0);
	int index = 0;
	for (const auto &id : ids) {
		Lua::pushString(L, id);
		lua_rawseti(L, -2, ++index);
	}
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulerGetActiveEvents(lua_State* L) {
	// EventsScheduler.getActiveEvents() -> { name, ... }
	const auto names = g_eventsScheduler().getActiveEvents();
	lua_createtable(L, static_cast<int>(names.size()), 0);
	int index = 0;
	for (const auto &name : names) {
		Lua::pushString(L, name);
		lua_rawseti(L, -2, ++index);
	}
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulerForceStart(lua_State* L) {
	// EventsScheduler.forceStart(idOrName, seconds) -> true | false, "unknown"|"disabled"
	return pushEventOverrideResult(L, g_eventsScheduler().forceStart(Lua::getString(L, 1), static_cast<std::time_t>(Lua::getNumber<int64_t>(L, 2, 86400))));
}

int EventsSchedulerFunctions::luaEventsSchedulerForceStop(lua_State* L) {
	// EventsScheduler.forceStop(idOrName) -> true | false, "unknown"
	return pushEventOverrideResult(L, g_eventsScheduler().forceStop(Lua::getString(L, 1)));
}

int EventsSchedulerFunctions::luaEventsSchedulerClearOverride(lua_State* L) {
	// EventsScheduler.clearOverride(idOrName) -> true | false, "unknown"
	return pushEventOverrideResult(L, g_eventsScheduler().clearOverride(Lua::getString(L, 1)));
}

int EventsSchedulerFunctions::luaEventsSchedulerRecomputeRates(lua_State* L) {
	// EventsScheduler.recomputeRates()
	g_eventsScheduler().recomputeRates();
	Lua::pushBoolean(L, true);
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulergetEventSLoot(lua_State* L) {
	// EventsScheduler.getEventSLoot
	lua_pushnumber(L, g_eventsScheduler().getLootSchedule());
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulergetEventSBossLoot(lua_State* L) {
	// EventsScheduler.getEventSLoot
	lua_pushnumber(L, g_eventsScheduler().getBossLootSchedule());
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulergetEventSSkill(lua_State* L) {
	// EventsScheduler.getEventSSkill
	lua_pushnumber(L, g_eventsScheduler().getSkillSchedule());
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulergetEventSExp(lua_State* L) {
	// EventsScheduler.getEventSExp
	lua_pushnumber(L, g_eventsScheduler().getExpSchedule());
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulergetSpawnMonsterSchedule(lua_State* L) {
	// EventsScheduler.getSpawnMonsterSchedule
	lua_pushnumber(L, g_eventsScheduler().getSpawnMonsterSchedule());
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulergetEventSFiendish(lua_State* L) {
	// EventsScheduler.getEventSFiendish
	lua_pushnumber(L, g_eventsScheduler().getFiendishSchedule());
	return 1;
}

int EventsSchedulerFunctions::luaEventsSchedulergetEventSInfluenced(lua_State* L) {
	// EventsScheduler.getEventSInfluenced
	lua_pushnumber(L, g_eventsScheduler().getInfluencedSchedule());
	return 1;
}
