-- Event schedule (data/XML/events.xml, data/json/eventscheduler/events.json).
--
-- Scripts ask the scheduler whether their event is on instead of checking dates themselves:
--   EventsScheduler.isActive("christmas")      -- by id (or by name)
--   EventsScheduler.getEvent("christmas")      -- { active, startTime, endTime, rewardUntil, last, current, next, ... }
--
-- Per-event hooks for the /event GM command. An event script may register what /event start and
-- /event stop do at once; without them the change applies at the next restart:
--   EventCommands["<id>"] = { start = function(player) end, stop = function(player) end, info = function() return "text" end }
-- A script that asks the schedule whenever it runs (an NPC's greeting, a teleport) follows at once
-- with no hooks; it says so with:
--   EventCommands["<id>"] = { live = true }
-- An event without an entry in the schedule (a daily Mini World Change) can be started and
-- stopped only through these hooks.
EventCommands = EventCommands or {}

-- Copies the scheduler's rates into the SCHEDULE_* globals. Runs at startup and again after a GM
-- starts or stops an event.
function updateEventRates()
	SCHEDULE_LOOT_RATE = EventsScheduler.getEventSLoot()
	SCHEDULE_BOSS_LOOT_RATE = EventsScheduler.getEventSBossLoot()
	SCHEDULE_EXP_RATE = EventsScheduler.getEventSExp()
	SCHEDULE_SKILL_RATE = EventsScheduler.getEventSSkill()
	SCHEDULE_SPAWN_RATE = EventsScheduler.getSpawnMonsterSchedule()
	SCHEDULE_FIENDISH_RATE = EventsScheduler.getEventSFiendish()
	SCHEDULE_INFLUENCED_RATE = EventsScheduler.getEventSInfluenced()

	local rates = {
		{ name = "Exp", value = SCHEDULE_EXP_RATE },
		{ name = "Loot", value = SCHEDULE_LOOT_RATE },
		{ name = "Spawn", value = SCHEDULE_SPAWN_RATE },
		{ name = "Skill", value = SCHEDULE_SKILL_RATE },
		{ name = "Boss loot", value = SCHEDULE_BOSS_LOOT_RATE },
		{ name = "Fiendish", value = SCHEDULE_FIENDISH_RATE },
		{ name = "Influenced", value = SCHEDULE_INFLUENCED_RATE },
	}

	-- Log information if any of the rates are not 100%
	local boostedEvents = {}
	for _, rate in ipairs(rates) do
		if rate.value ~= 100 then
			table.insert(boostedEvents, string.format("%s: %d%%", rate.name, rate.value))
		end
	end
	if #boostedEvents > 0 then
		logger.info("[Events]: {}.", table.concat(boostedEvents, ", "))
	end
end
