local WAVE_SIZE = 25

local santaCities = {
	{ santa = Position(32656, 31660, 8), messenger = Position(32656, 31661, 8) }, -- Ab'Dendriel
	{ santa = Position(33069, 32881, 6), messenger = Position(33069, 32882, 6) }, -- Ankrahmun
	{ santa = Position(32314, 31839, 8), messenger = Position(32313, 31839, 8) }, -- Carlin
	{ santa = Position(33235, 32480, 7), messenger = Position(33232, 32480, 7) }, -- Darashia
	{ santa = Position(33192, 31813, 7), messenger = Position(33193, 31813, 7) }, -- Edron
	{ santa = Position(32999, 31538, 10), messenger = Position(32998, 31538, 10) }, -- Farmine
	{ santa = Position(33448, 31314, 8), messenger = Position(33449, 31314, 8) }, -- Gray Beach
	{ santa = Position(32637, 31883, 9), messenger = Position(32636, 31883, 9) }, -- Kazordoon
	{ santa = Position(32318, 32839, 7), messenger = Position(32319, 32839, 7) }, -- Liberty Bay
	{ santa = Position(32622, 32755, 7), messenger = Position(32623, 32755, 7) }, -- Port Hope
	{ santa = Position(33612, 31897, 6), messenger = Position(33613, 31897, 6) }, -- Rathleton
	{ santa = Position(32246, 31142, 7), messenger = Position(32245, 31142, 7) }, -- Svargrond
	{ santa = Position(32364, 32206, 7), messenger = Position(32363, 32206, 7) }, -- Thais
	{ santa = Position(32914, 32077, 9), messenger = Position(32915, 32077, 9) }, -- Venore
	{ santa = Position(32809, 31248, 7), messenger = Position(32808, 31248, 7) }, -- Yalahar
}

local raidCities = {
	{ name = "Thais", fromPos = Position(32283, 32144, 7), toPos = Position(32457, 32297, 9) },
	{ name = "Carlin", fromPos = Position(32273, 31745, 7), toPos = Position(32434, 31862, 8) },
	{ name = "Ab'Dendriel", fromPos = Position(32571, 31574, 7), toPos = Position(32748, 31714, 10) },
	{ name = "Venore", fromPos = Position(32863, 32009, 7), toPos = Position(33027, 32160, 11) },
	{ name = "Kazordoon", fromPos = Position(32539, 31876, 7), toPos = Position(32682, 31996, 12) },
	{ name = "Darashia", fromPos = Position(33192, 32381, 7), toPos = Position(33307, 32491, 8) },
	{ name = "Ankrahmun", fromPos = Position(33058, 32762, 7), toPos = Position(33253, 32898, 8) },
	{ name = "Port Hope", fromPos = Position(32515, 32724, 7), toPos = Position(32708, 32810, 7) },
	{ name = "Edron", fromPos = Position(33145, 31748, 7), toPos = Position(33361, 31931, 10) },
	{ name = "Liberty Bay", fromPos = Position(32249, 32757, 7), toPos = Position(32371, 32908, 8) },
	{ name = "Svargrond", fromPos = Position(32150, 31040, 7), toPos = Position(32369, 31246, 7) },
	{ name = "Yalahar", fromPos = Position(32727, 31145, 7), toPos = Position(32880, 31284, 7) },
	{ name = "Rathleton", fromPos = Position(33576, 31875, 7), toPos = Position(33697, 31946, 6) },
}

local raidWaves = {
	{ delay = 0, text = "Goblins of the infamous Grynch Clan are invading %s to steal all presents, beware!" },
	{ delay = 2 * 60 * 1000, text = "The Goblins sometimes have stolen presents with them! Confiscate them!" },
	{ delay = 3 * 60 * 1000, text = "Return the stolen presents to Ruprecht on Vega at Santa's home for a reward." },
}

-- The dates are in data/XML/events.xml: "christmas" (Santa) and the hidden "christmas_raids" (the
-- Grynch Clan raids).
local function santaActive()
	return EventsScheduler.isActive("christmas")
end

local function raidActive()
	return EventsScheduler.isActive("christmas_raids")
end

local function logInfo(text)
	local d = os.date("*t")
	print(string.format("[%04d-%02d-%02d %02d:%02d:%02d.000] [info] [World Change] %s", d.year, d.month, d.day, d.hour, d.min, d.sec, text))
end

local santaNpcs = {}

local function placeSantas()
	if #santaNpcs > 0 then
		return
	end
	for _, city in ipairs(santaCities) do
		local santa = Game.createNpc("Santa Claus", city.santa, false, true)
		local messenger = Game.createNpc("Messenger of Santa", city.messenger, false, true)
		santaNpcs[#santaNpcs + 1] = santa and santa:getId()
		santaNpcs[#santaNpcs + 1] = messenger and messenger:getId()
	end
end

local function removeSantas()
	for _, id in ipairs(santaNpcs) do
		local npc = Npc(id)
		if npc then
			npc:remove()
		end
	end
	santaNpcs = {}
end

-- /event start|stop christmas places or removes Santa Claus and his messengers at once.
EventCommands["christmas"] = { start = placeSantas, stop = removeSantas }
-- The raids check the schedule every hour.
EventCommands["christmas_raids"] = { live = true }

local santaStartup = GlobalEvent("SantaNpcsStartup")
function santaStartup.onStartup()
	if santaActive() then
		placeSantas()
		logInfo("Christmas event is active.")
	end

	if raidActive() then
		logInfo("Christmas raids event are active.")
	end
	return true
end
santaStartup:register()

local function spawnWave(city)
	local zMin = math.min(city.fromPos.z, city.toPos.z)
	local zMax = math.max(city.fromPos.z, city.toPos.z)
	for _ = 1, WAVE_SIZE do
		local pos = Position(math.random(city.fromPos.x, city.toPos.x), math.random(city.fromPos.y, city.toPos.y), math.random(zMin, zMax))
		Game.createMonster("Grynch Clan Goblin", pos, false, false)
	end
end

local goblinRaid = GlobalEvent("GrynchGoblinRaid")
function goblinRaid.onThink(interval)
	if not raidActive() then
		return true
	end

	local city = raidCities[math.random(#raidCities)]
	for _, wave in ipairs(raidWaves) do
		addEvent(function()
			Game.broadcastMessage(string.format(wave.text, city.name), MESSAGE_EVENT_ADVANCE)
			spawnWave(city)
		end, wave.delay)
	end
	return true
end
goblinRaid:interval(60 * 60 * 1000)
goblinRaid:register()
