-- Area / city music, the official 13.00+ behaviour, server-driven.
--
-- Official (Tibia 13.00, "Background music for all 20 Areas"): each track is 2-3 min long, starts
-- a few seconds after you arrive in the area it was composed for, does not loop, and on average
-- 10-20 min pass before you hear a specific track again; a battle sign influences it. A few places
-- share a track.
--
-- Server side here: the area is the Cyclopedia area of the Discovery System geometry
-- (WorldAreas.musicAt, data/scripts/lib/world_areas.lua); the client plays the music id it is
-- sent (0x85 type 1, player:sendMusicSoundEffect).
--
-- Rules, per player:
--   arrive    a new area with a track: play after 2-5 s (immediate tracks: at once)
--   cooldown  the area's track played less than 10-20 min ago: nothing now; it plays when the
--             cooldown ends if the player is still in the area ("repeat")
--   battle    battle sign / PZ lock when the track is due: wait, retry every 5 s while in the area
--             (immediate tracks - throne rooms, boss lairs - ignore the battle gate)
-- Telemetry: [AREA_MUSIC] player= area= track= reason=arrive|repeat|cooldown|battle.

local TICK_MS = 1000
local DELAY_MIN_MS, DELAY_MAX_MS = 2000, 5000
local BATTLE_RETRY_MS = 5000

AreaMusic = AreaMusic or {}
AreaMusic.state = AreaMusic.state or {} -- guid -> { key, track, label, dueAt, battleLogged, cooldown = { [track] = untilMs } }
AreaMusic.stats = AreaMusic.stats or { arrive = 0, ["repeat"] = 0, cooldown = 0, battle = 0 }

local function nowMs()
	return systemTime()
end

local function enabled()
	return configKeys.AREA_MUSIC_ENABLE == nil or configManager.getBoolean(configKeys.AREA_MUSIC_ENABLE)
end

-- Read at use time, so `/reload config` (needs allowReload = true) changes the cooldown of
-- every track played after it; a cooldown already running keeps its end. A change is logged once.
function AreaMusic.cooldownRange()
	local lo = configKeys.AREA_MUSIC_COOLDOWN_MIN_SEC and configManager.getNumber(configKeys.AREA_MUSIC_COOLDOWN_MIN_SEC) or 600
	local hi = configKeys.AREA_MUSIC_COOLDOWN_MAX_SEC and configManager.getNumber(configKeys.AREA_MUSIC_COOLDOWN_MAX_SEC) or 1200
	if hi < lo then
		hi = lo
	end
	return lo, hi
end

local function cooldownMs()
	local lo, hi = AreaMusic.cooldownRange()
	local seen = AreaMusic.cooldownSeen
	if seen and (seen[1] ~= lo or seen[2] ~= hi) then
		logger.info("[AREA_MUSIC] cooldown config changed {}..{}s -> {}..{}s (applies to tracks played from now on)", seen[1], seen[2], lo, hi)
	end
	AreaMusic.cooldownSeen = { lo, hi }
	return math.random(lo, hi) * 1000
end

local function inFight(player)
	return player:isPzLocked() or player:getCondition(CONDITION_INFIGHT, CONDITIONID_DEFAULT) ~= nil
end

local function log(player, st, track, reason, extra)
	AreaMusic.stats[reason] = (AreaMusic.stats[reason] or 0) + 1
	logger.info("[AREA_MUSIC] player={} area={} track={} reason={}{}", player:getName(), st.key or "-", track or 0, reason, extra or "")
end

local function play(player, st, track, reason, now)
	player:sendMusicSoundEffect(track)
	st.cooldown[track] = now + cooldownMs()
	st.dueAt = st.cooldown[track] -- still here when it ends: the track comes back
	st.battleLogged = false
	st.lastTrack, st.lastPlayAt = track, now
	log(player, st, track, reason, string.format(" name=%q after_ms=%d next_in=%ds", st.label or "", now - (st.enteredAt or now), math.floor((st.dueAt - now) / 1000)))
end

function AreaMusic.update(player, now)
	local guid = player:getGuid()
	local st = AreaMusic.state[guid]
	if not st then
		st = { cooldown = {} }
		AreaMusic.state[guid] = st
	end
	local track, key, label = WorldAreas.musicAt(player:getPosition())
	if key ~= st.key then
		st.key, st.track, st.label = key, track, label
		st.enteredAt = now
		st.battleLogged = false
		st.dueAt = nil
		st.arrival = true
		if track then
			if WorldAreas.IMMEDIATE[track] then
				st.dueAt = now
			else
				st.dueAt = now + math.random(DELAY_MIN_MS, DELAY_MAX_MS)
			end
		end
	end
	if not st.track or not st.dueAt or now < st.dueAt then
		return
	end
	local t = st.track
	local cd = st.cooldown[t]
	if cd and now < cd then
		if st.arrival then
			log(player, st, t, "cooldown", string.format(" left=%ds", math.floor((cd - now) / 1000)))
		end
		st.arrival = false
		st.dueAt = cd
		return
	end
	if not WorldAreas.IMMEDIATE[t] and inFight(player) then
		if not st.battleLogged then
			log(player, st, t, "battle")
			st.battleLogged = true
		end
		st.dueAt = now + BATTLE_RETRY_MS
		return
	end
	play(player, st, t, st.arrival and "arrive" or "repeat", now)
	st.arrival = false
end

local areaMusicTick = GlobalEvent("AreaMusicTick")

function areaMusicTick.onThink(interval)
	if not WorldAreas.ready or not enabled() then
		return true
	end
	local now = nowMs()
	local seen = {}
	for _, player in ipairs(Game.getPlayers()) do
		seen[player:getGuid()] = true
		AreaMusic.update(player, now)
	end
	-- forget players who logged out
	for guid in pairs(AreaMusic.state) do
		if not seen[guid] then
			AreaMusic.state[guid] = nil
		end
	end
	return true
end

areaMusicTick:interval(TICK_MS)
areaMusicTick:register()

local areaMusicStartup = GlobalEvent("AreaMusicStartup")

function areaMusicStartup.onStartup()
	if WorldAreas.ready then
		WorldAreas.checkCoverage()
	end
	local lo, hi = AreaMusic.cooldownRange()
	AreaMusic.cooldownSeen = { lo, hi }
	logger.info("[AREA_MUSIC] enabled={} cooldown={}..{}s", tostring(enabled()), lo, hi)
	return true
end

areaMusicStartup:register()
