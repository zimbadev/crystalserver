-- /event: see and test the event schedule (data/XML/events.xml, data/json/eventscheduler/events.json).
--
--   /event list                  every event: on/off and its window
--   /event info <id>             one event: last, current and next window, reward period, GM override
--   /event start <id> [days]     start it now until a server save (default: as many days as its own window), rates at once
--   /event stop <id>             stop it until its window would have ended
--   /event clear <id>            remove the GM override: back to the schedule
--   /event date <yyyy-mm-dd>     every event as the schedule has it on that day (server save)
--
-- Overrides are kept until they expire, across restarts. An event's content (NPCs, maps, ...)
-- follows at once only if its script registered EventCommands["<id>"].start/stop, or .live for
-- scripts that ask the schedule whenever they run (data/libs/systems/events_scheduler.lua);
-- otherwise it follows at the next restart.

local DAY = 24 * 60 * 60

local function formatTime(timestamp)
	if not timestamp or timestamp <= 0 then
		return "-"
	end
	return os.date("%Y-%m-%d %H:%M", timestamp)
end

local function formatWindow(window)
	if not window or not window.endTime or window.endTime <= 0 then
		return "-"
	end
	local text = formatTime(window.startTime) .. " -> " .. formatTime(window.endTime)
	if window.rewardUntil and window.rewardUntil > window.endTime then
		text = text .. " (rewards until " .. formatTime(window.rewardUntil) .. ")"
	end
	return text
end

local function stateOf(event)
	if not event.enabled then
		return "disabled"
	end
	if event.forced then
		return "ON (GM)"
	end
	if event.stopped then
		return "off (GM)"
	end
	return event.active and "ON" or "off"
end

local function eventLine(event)
	return string.format("%s [%s] %s: %s", event.id, event.name, stateOf(event), formatWindow(event))
end

-- Server save of the given day (yyyy-mm-dd)
local function parseDay(text)
	local year, month, day = tostring(text or ""):match("^(%d%d%d%d)-(%d%d?)-(%d%d?)$")
	if not year then
		return nil
	end
	local hour, minute = configManager.getString(configKeys.GLOBAL_SERVER_SAVE_TIME):match("^(%d+):(%d+)")
	return os.time({ year = tonumber(year), month = tonumber(month), day = tonumber(day), hour = tonumber(hour) or 0, min = tonumber(minute) or 0, sec = 1 })
end

-- A GM start lasts `days` server-save days (default: as many as its own window): it ends at a
-- server save, so the restart there switches it off on time.
local function startSeconds(event, days)
	if not days then
		local window = event.current or event.next or event.last
		days = window and math.max(1, math.ceil((window.endTime - window.startTime) / DAY)) or 1
	end
	local now = os.time()
	local hour, minute = configManager.getString(configKeys.GLOBAL_SERVER_SAVE_TIME):match("^(%d+):(%d+)")
	local date = os.date("*t", now)
	date.hour, date.min, date.sec, date.isdst = tonumber(hour) or 0, tonumber(minute) or 0, 0, nil
	if os.time(date) <= now then
		days = days + 1
	end
	date.day = date.day + days - 1
	return os.time(date) - now
end

local function listEvents(at)
	local lines = {}
	for _, id in ipairs(EventsScheduler.getEvents()) do
		local event = EventsScheduler.getEvent(id, at)
		if event then
			lines[#lines + 1] = eventLine(event)
		end
	end
	for id, hooks in pairs(EventCommands) do
		if not EventsScheduler.getEvent(id) and hooks.info then
			lines[#lines + 1] = string.format("%s: %s", id, hooks.info())
		end
	end
	if #lines == 0 then
		return "No events in the schedule."
	end
	return table.concat(lines, "\n")
end

local function eventInfo(id)
	local event = EventsScheduler.getEvent(id)
	local hooks = EventCommands[event and event.id or id]
	if not event then
		if hooks and hooks.info then
			return string.format("%s: %s", id, hooks.info())
		end
		return string.format("Unknown event '%s'. See /event list.", id)
	end
	local lines = {
		eventLine(event),
		"last:    " .. formatWindow(event.last),
		"current: " .. formatWindow(event.current),
		"next:    " .. formatWindow(event.next),
	}
	if event.forced or event.stopped then
		lines[#lines + 1] = "A GM override is set: /event clear " .. event.id .. " returns it to the schedule."
	end
	if hooks and hooks.info then
		lines[#lines + 1] = hooks.info()
	end
	return table.concat(lines, "\n")
end

local function currentRates()
	return { SCHEDULE_EXP_RATE, SCHEDULE_LOOT_RATE, SCHEDULE_SKILL_RATE, SCHEDULE_BOSS_LOOT_RATE, SCHEDULE_FIENDISH_RATE, SCHEDULE_INFLUENCED_RATE }
end

local function afterChange(player, id, hookName)
	local ratesBefore = currentRates()
	updateEventRates()
	local ratesChanged = false
	for i, rate in ipairs(currentRates()) do
		ratesChanged = ratesChanged or rate ~= ratesBefore[i]
	end

	local hooks = EventCommands[id]
	if hooks and hooks[hookName] then
		local ok, err = pcall(hooks[hookName], player)
		if not ok then
			logger.error("[EventCommands] {} {}: {}", hookName, id, tostring(err))
			return " Its " .. hookName .. " failed, see the server log."
		end
		return ""
	end
	if hooks and hooks.live then
		return ""
	end
	-- Rates (experience, loot, skill, ...) apply at once; the spawn rate only when the spawns load.
	if ratesChanged then
		return " Its rates apply at once."
	end
	return " Its content follows at the next restart; the spawn rate too."
end

local refusals = {
	unknown = "Unknown event '%s'. See /event list.",
	disabled = "Event '%s' is disabled in the schedule.",
}

local function startEvent(player, id, days)
	local event = EventsScheduler.getEvent(id)
	if not event then
		local hooks = EventCommands[id]
		if hooks and hooks.start then
			hooks.start(player)
			return string.format("%s started.", id)
		end
		return string.format(refusals.unknown, id)
	end
	local seconds = startSeconds(event, days)
	local ok, reason = EventsScheduler.forceStart(event.id, seconds)
	if not ok then
		return string.format(refusals[reason] or refusals.unknown, id)
	end
	return string.format("%s started until %s.", event.name, formatTime(os.time() + seconds)) .. afterChange(player, event.id, "start")
end

local function stopEvent(player, id)
	local event = EventsScheduler.getEvent(id)
	if not event then
		local hooks = EventCommands[id]
		if hooks and hooks.stop then
			hooks.stop(player)
			return string.format("%s stopped.", id)
		end
		return string.format(refusals.unknown, id)
	end
	EventsScheduler.forceStop(event.id)
	return string.format("%s stopped.", event.name) .. afterChange(player, event.id, "stop")
end

local function clearEvent(player, id)
	local event = EventsScheduler.getEvent(id)
	if not event then
		return string.format(refusals.unknown, id)
	end
	EventsScheduler.clearOverride(event.id)
	event = EventsScheduler.getEvent(event.id)
	return string.format("%s follows the schedule again: %s.", event.name, stateOf(event)) .. afterChange(player, event.id, event.active and "start" or "stop")
end

local function runEventCommand(player, param)
	local words = {}
	for word in tostring(param or ""):gmatch("%S+") do
		words[#words + 1] = word
	end
	local command, id = (words[1] or ""):lower(), words[2]

	if command == "list" then
		return listEvents()
	elseif command == "date" then
		local at = parseDay(id)
		if not at then
			return "Usage: /event date <yyyy-mm-dd>"
		end
		return "Schedule on " .. formatTime(at) .. ":\n" .. listEvents(at)
	elseif command == "info" and id then
		return eventInfo(id)
	elseif command == "start" and id then
		return startEvent(player, id, tonumber(words[3]))
	elseif command == "stop" and id then
		return stopEvent(player, id)
	elseif command == "clear" and id then
		return clearEvent(player, id)
	end
	return "Usage: /event list | info <id> | start <id> [days] | stop <id> | clear <id> | date <yyyy-mm-dd>"
end

local function reply(player, text)
	if #text > 240 or text:find("\n") then
		player:showTextDialog(639, text)
	else
		player:sendTextMessage(MESSAGE_ADMINISTRATOR, text)
	end
end

local eventCommand = TalkAction("/event")

function eventCommand.onSay(player, words, param)
	-- create log
	logCommand(player, words, param)

	local text = runEventCommand(player, param)
	logger.info("[Event] {}: /event {} -> {}", player:getName(), param, (text:gsub("\n", " | ")))
	reply(player, text)
	return true
end

eventCommand:separator(" ")
eventCommand:groupType("god")
eventCommand:register()

-- Test hook: EVENT_BOOT_COMMANDS="start christmas 2;stop halloween" runs /event commands at
-- startup, without a game client. start/stop/clear apply as the scripts load (before the map's
-- spawns and before any onStartup), the others once the server has started.
local bootCommands = os.getenv and os.getenv("EVENT_BOOT_COMMANDS")
if bootCommands and bootCommands ~= "" then
	local later = {}
	for command in bootCommands:gmatch("[^;]+") do
		local verb = command:match("^%s*(%S+)")
		if verb == "start" or verb == "stop" or verb == "clear" then
			local id = command:match("^%s*%S+%s+(%S+)")
			local event = id and EventsScheduler.getEvent(id)
			if event then
				if verb == "start" then
					local days = tonumber(command:match("^%s*%S+%s+%S+%s+(%S+)"))
					EventsScheduler.forceStart(event.id, startSeconds(event, days))
				elseif verb == "stop" then
					EventsScheduler.forceStop(event.id)
				else
					EventsScheduler.clearOverride(event.id)
				end
				logger.info("[Event] EVENT_BOOT_COMMANDS: /event {} -> {}", command, stateOf(EventsScheduler.getEvent(event.id)))
			else
				later[#later + 1] = command
			end
		else
			later[#later + 1] = command
		end
	end

	if #later > 0 then
		local bootEvent = GlobalEvent("EventBootCommands")
		function bootEvent.onStartup()
			addEvent(function()
				for _, command in ipairs(later) do
					local text = runEventCommand(nil, command)
					logger.info("[Event] EVENT_BOOT_COMMANDS: /event {} -> {}", command, (text:gsub("\n", " | ")))
				end
			end, 1000)
			return true
		end
		bootEvent:register()
	end
end
