local PUMPKIN_POSITIONS = {
	Position(33115, 32397, 7),
	Position(33095, 32382, 7),
	Position(33091, 32417, 7),
}

-- The dates are in data/XML/events.xml: "halloween" and the hidden "halloween_hare" (its first day).
local function isHalloween()
	return EventsScheduler.isActive("halloween")
end

local halloweenStartup = GlobalEvent("HalloweenStartup")
function halloweenStartup.onStartup()
	if isHalloween() then
		local d = os.date("*t")
		print(string.format("[%04d-%02d-%02d %02d:%02d:%02d.000] [info] [World Change] Halloween Event Active", d.year, d.month, d.day, d.hour, d.min, d.sec))
		if EventsScheduler.isActive("halloween_hare") then
			Game.startRaid("Halloween Hare")
		end
	end
	return true
end
halloweenStartup:register()

local pumpkinEvent = GlobalEvent("MutatedPumpkinEvent")
function pumpkinEvent.onThink(interval, lastExecution, thinkInterval)
	if not isHalloween() then
		return true
	end

	local pos = PUMPKIN_POSITIONS[math.random(#PUMPKIN_POSITIONS)]
	if Game.createMonster("The Mutated Pumpkin", pos, false, true) then
		Game.broadcastMessage("Oh noes! It's a mutated pumpkin!", MESSAGE_EVENT_ADVANCE)
	end
	return true
end
pumpkinEvent:interval(4 * 60 * 60 * 1000)
pumpkinEvent:register()
