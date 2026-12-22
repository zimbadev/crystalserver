-- City ambience (0x85 type 0): day/night ambience while inside a city, silence when leaving,
-- refreshed on period change.
--
-- The previous version keyed this on Lua zones named "venore-city", "thais-city", ... that no
-- file defines, and on SOUND_EFFECT_TYPE_AMBIENT_* globals that are not registered in Lua (nil),
-- so it never fired. Now the city is the Cyclopedia subarea from the shared area index
-- (WorldAreas, data/scripts/lib/world_areas.lua: the Discovery System's client masks) and the ids
-- are the numeric AmbienceStream ids (SoundAmbientEffect_t, creatures_definitions.hpp).

local AMBIENT_SILENCE = 0
local AMBIENT_INSECTS_CREATURES = 3
local AMBIENT_NATURE_NIGHT = 8
local AMBIENT_CITY_NATURE_HUMANS = 11
local AMBIENT_CAVE_WIND_NOISES = 15
local AMBIENT_SWAMP_INSECTS_BIRDS_NOISES = 23
local AMBIENT_SWAMP_INSECTS_BIRDS_NOISES_CITY = 25
local AMBIENT_WIND_NOISES_CREATURES_INSECTS_NIGHT = 28
local AMBIENT_INSECTS_CREATURES_NIGHT = 36
local AMBIENT_CAVE_HAMMERING_NOISES_HAMMERING = 41

-- subarea id -> ambience (the six cities of the original script)
local ambientCities = {
	[276] = { name = "venore-city", day = AMBIENT_SWAMP_INSECTS_BIRDS_NOISES, night = AMBIENT_WIND_NOISES_CREATURES_INSECTS_NIGHT },
	[28] = { name = "thais-city", day = AMBIENT_SWAMP_INSECTS_BIRDS_NOISES_CITY, night = AMBIENT_WIND_NOISES_CREATURES_INSECTS_NIGHT },
	[271] = { name = "carlin-city", day = AMBIENT_SWAMP_INSECTS_BIRDS_NOISES_CITY, night = AMBIENT_WIND_NOISES_CREATURES_INSECTS_NIGHT },
	[275] = { name = "edron-city", day = AMBIENT_INSECTS_CREATURES, night = AMBIENT_INSECTS_CREATURES_NIGHT },
	[272] = { name = "kazordoon-city", day = AMBIENT_CAVE_WIND_NOISES, night = AMBIENT_CAVE_HAMMERING_NOISES_HAMMERING },
	[309] = { name = "port-hope-city", day = AMBIENT_CITY_NATURE_HUMANS, night = AMBIENT_NATURE_NIGHT },
}

local current = {} -- guid -> { sub, sound }

local function enabled()
	return configKeys.AREA_AMBIENCE_ENABLE == nil or configManager.getBoolean(configKeys.AREA_AMBIENCE_ENABLE)
end

local function isNight()
	if forcePeriod then
		return forcePeriod == "night"
	end
	return getTibiaTimerDayOrNight() == "night"
end

local function cityAt(pos)
	local a = Game.getWorldArea(pos)
	if a and ambientCities[a.subId] then
		return a.subId, ambientCities[a.subId]
	end
	return nil, nil
end

local function update(player, force)
	local guid = player:getGuid()
	local cur = current[guid]
	local sub, city = cityAt(player:getPosition())
	if sub then
		local sound = isNight() and city.night or city.day
		if force or not cur or cur.sub ~= sub or cur.sound ~= sound then
			player:sendAmbientSoundEffect(sound)
			current[guid] = { sub = sub, sound = sound }
			logger.info("[AMBIENCE] player={} city={} sound={}", player:getName(), city.name, sound)
		end
	elseif cur then
		player:sendAmbientSoundEffect(AMBIENT_SILENCE)
		current[guid] = nil
		logger.info("[AMBIENCE] player={} left city sound=0", player:getName())
	end
end

local ambientSoundTick = GlobalEvent("AmbientSoundTick")

function ambientSoundTick.onThink(interval)
	if not (WorldAreas and WorldAreas.ready) or not enabled() then
		return true
	end
	local seen = {}
	for _, player in ipairs(Game.getPlayers()) do
		seen[player:getGuid()] = true
		update(player, false)
	end
	for guid in pairs(current) do
		if not seen[guid] then
			current[guid] = nil
		end
	end
	return true
end

ambientSoundTick:interval(1000)
ambientSoundTick:register()

-- Period change: re-send the day/night ambience to everyone inside a city.
local ambientSoundPeriodChange = GlobalEvent("AmbientSoundPeriodChange")

function ambientSoundPeriodChange.onPeriodChange(period)
	if not (WorldAreas and WorldAreas.ready) or not enabled() then
		return true
	end
	for _, player in ipairs(Game.getPlayers()) do
		if current[player:getGuid()] then
			update(player, true)
		end
	end
	return true
end

ambientSoundPeriodChange:register()
