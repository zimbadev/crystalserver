local EVENT_FROM, EVENT_TO = { month = 4, day = 1 }, { month = 4, day = 15 }

local WAVE_SIZE = 50
local CHANCE = 2

local cities = {
	{ name = "Svargrond", fromPos = Position(32150, 31040, 7), toPos = Position(32369, 31246, 7) },
	{ name = "Yalahar", fromPos = Position(32727, 31145, 7), toPos = Position(32880, 31284, 7) },
	{ name = "Carlin", fromPos = Position(32273, 31745, 7), toPos = Position(32434, 31862, 8) },
	{ name = "Thais", fromPos = Position(32283, 32144, 7), toPos = Position(32457, 32297, 9) },
	{ name = "Ab'Dendriel", fromPos = Position(32571, 31574, 7), toPos = Position(32748, 31714, 10) },
	{ name = "Kazordoon", fromPos = Position(32539, 31876, 7), toPos = Position(32682, 31996, 12) },
	{ name = "Edron", fromPos = Position(33145, 31748, 7), toPos = Position(33361, 31931, 10) },
	{ name = "Darashia", fromPos = Position(33192, 32381, 7), toPos = Position(33307, 32491, 8) },
	{ name = "Ankrahmun", fromPos = Position(33058, 32762, 7), toPos = Position(33253, 32898, 8) },
	{ name = "Liberty Bay", fromPos = Position(32249, 32757, 7), toPos = Position(32371, 32908, 8) },
	{ name = "Port Hope", fromPos = Position(32515, 32724, 7), toPos = Position(32708, 32810, 7) },
}

local function inRange(from, to)
	local d = os.date("*t")
	local value = d.month * 100 + d.day
	return value >= from.month * 100 + from.day and value <= to.month * 100 + to.day
end

local jesterStartup = GlobalEvent("UndeadJesterStartup")
function jesterStartup.onStartup()
	if inRange(EVENT_FROM, EVENT_TO) then
		local d = os.date("*t")
		print(string.format("[%04d-%02d-%02d %02d:%02d:%02d.000] [info] [World Change] April Month of Pranks is active.", d.year, d.month, d.day, d.hour, d.min, d.sec))
	end
	return true
end
jesterStartup:register()

local function spawnWave(city)
	local zMin = math.min(city.fromPos.z, city.toPos.z)
	local zMax = math.max(city.fromPos.z, city.toPos.z)
	for _ = 1, WAVE_SIZE do
		local pos = Position(math.random(city.fromPos.x, city.toPos.x), math.random(city.fromPos.y, city.toPos.y), math.random(zMin, zMax))
		Game.createMonster("Undead Jester", pos, false, false)
	end
end

local jesterRaid = GlobalEvent("UndeadJesterRaid")
function jesterRaid.onThink(interval)
	if not inRange(EVENT_FROM, EVENT_TO) then
		return true
	end

	if math.random(CHANCE) ~= 1 then
		return true
	end

	local city = cities[math.random(#cities)]
	Game.broadcastMessage(string.format("Oh no! %s beware! All bad entertainers are returning from their graves to haunt their audience once again!", city.name), MESSAGE_EVENT_ADVANCE)
	spawnWave(city)
	return true
end
jesterRaid:interval(60 * 60 * 1000)
jesterRaid:register()
