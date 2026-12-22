-- Area music helper (GOD).
--   /areamusic [where [player]] | reset [player] | play <musicId> | stats
local areaMusic = TalkAction("/areamusic")

function areaMusic.onSay(player, words, param)
	logCommand(player, words, param)
	local args = param:split(" ")
	local cmd = (args[1] or "where"):lower()
	local function target(from)
		local name = table.concat(args, " ", from):trim()
		if name == "" then
			return player
		end
		return Player(name)
	end
	if cmd == "" or cmd == "where" then
		local who = target(2)
		if not who then
			player:sendCancelMessage("player not online")
			return true
		end
		local pos = who:getPosition()
		local track, key, label = WorldAreas.musicAt(pos)
		local a = Game.getWorldArea(pos)
		local st = AreaMusic and AreaMusic.state[who:getGuid()]
		local cds = {}
		if st then
			for t, untilMs in pairs(st.cooldown) do
				local left = math.floor((untilMs - systemTime()) / 1000)
				if left > 0 then
					cds[#cds + 1] = string.format("%d:%ds", t, left)
				end
			end
		end
		local msg = string.format("[AREA_MUSIC] where %s (%d,%d,%d) sub=%s main=%s name=%s city=%s | key=%s track=%s (%s) | cooldowns: %s", who:getName(), pos.x, pos.y, pos.z, a and a.subId or "-", a and a.mainId or "-", a and a.name or "-", a and tostring(a.city) or "false", key or "-", track or "-", track and WorldAreas.TRACKS[track] or "-", #cds > 0 and table.concat(cds, " ") or "-")
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, msg)
		logger.info("{}", msg)
	elseif cmd == "reset" then
		local who = target(2)
		if who and AreaMusic then
			AreaMusic.state[who:getGuid()] = nil
			logger.info("[AREA_MUSIC] reset player={}", who:getName())
		end
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, "[AREA_MUSIC] your state and cooldowns are cleared (next tick = arrival)")
	elseif cmd == "play" then
		local id = tonumber(args[2] or "")
		if not id then
			player:sendCancelMessage("usage: /areamusic play <musicId>")
			return true
		end
		player:sendMusicSoundEffect(id)
		logger.info("[AREA_MUSIC] player={} track={} reason=manual", player:getName(), id)
	elseif cmd == "stats" then
		local s = AreaMusic and AreaMusic.stats or {}
		local listeners = 0
		for _ in pairs(AreaMusic and AreaMusic.state or {}) do
			listeners = listeners + 1
		end
		local lo, hi = AreaMusic.cooldownRange()
		local msg = string.format("[AREA_MUSIC] stats arrive=%d repeat=%d cooldown=%d battle=%d listeners=%d cooldown_cfg=%d..%ds", s.arrive or 0, s["repeat"] or 0, s.cooldown or 0, s.battle or 0, listeners, lo, hi)
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, msg)
		logger.info("{}", msg)
	else
		player:sendCancelMessage("usage: /areamusic [where [player] | reset [player] | play <musicId> | stats]")
	end
	return true
end

areaMusic:separator(" ")
areaMusic:groupType("god")
areaMusic:register()
