-- Heart of Destruction: only one of the three Otherworld entrance vortexes (Darama desert north
-- of Ankrahmun, Svargrond, Zao steppe) is open at a time. The open one is drawn at random every
-- 2 hours, counted from server save; the draw may repeat the current location (TibiaWiki,
-- Otherworld / Heart of Destruction Quest). An open entrance has a mud stain (1066) on the surface
-- that opens into a hole when someone falls in and turns back into the stain after 60 seconds, and
-- the vortex in its cave. A closed entrance has neither: plain ground, no vortex. The Spying Eye
-- (23512) tells where a vortex is open.
--
-- The weaker Otherworlds of Edron and Dwarf Bridge are separate dungeons (TibiaWiki: Otherworld
-- (Edron), Otherworld (Dwarf Bridge)), not part of the rotation. Each opens on its own, for at most
-- an hour, and comes back later ("Some times it disappears, but it comes back after some
-- minutes/hours"); whoever is inside when it closes is put back in its cave. Here: one window of 30
-- to 60 minutes at a random time in every 2-hour period. Their surface works like the main ones.

HeartOfDestructionVortex = HeartOfDestructionVortex or {}
local M = HeartOfDestructionVortex

M.periodSeconds = 2 * 60 * 60
M.kv = kv:scoped("heart-of-destruction")

-- Glowing Vortex: 3x3 sprites, the center (23154) carries the teleport action id.
local vortexParts = {
	{ -1, -1, 23158 },
	{ 0, -1, 23156 },
	{ 1, -1, 23157 },
	{ -1, 0, 23162 },
	{ 0, 0, 23154 },
	{ 1, 0, 23155 },
	{ -1, 1, 23161 },
	{ 0, 1, 23159 },
	{ 1, 1, 23160 },
}

-- Each entrance: the vortex in the cave, and on the surface the stain down to that cave with the
-- energy marks around it ("You will know it is open if there is a hole there as well as the
-- ground having textures appearing to be energy", TibiaQA 4203). Ankrahmun and Zao: the stain
-- opens into a pitfall (1067, decays back to 1066 after 60 s, items.xml) with the rift jags
-- (23178) around it; the map's always-open pitfall (1080) is replaced. Svargrond: the stain opens
-- into an icy hole (610) in the ice (6686), with cracks around it.
M.entrances = {
	ankrahmun = {
		center = Position(33158, 32634, 8),
		actionId = 48065,
		message = "A void vortex has opened somewhere in the Darama desert.",
		hole = Position(33168, 32638, 7),
	},
	svargrond = {
		center = Position(32153, 31286, 7),
		actionId = 48067,
		message = "A void vortex has opened on Svargrond.",
		iceHole = Position(32164, 31293, 6),
		cracks = {
			{ Position(32164, 31292, 6), 6291 },
			{ Position(32163, 31292, 6), 6284 },
			{ Position(32162, 31292, 6), 6295 },
			{ Position(32162, 31293, 6), 6298 },
			{ Position(32166, 31293, 6), 6290 },
			{ Position(32166, 31293, 6), 6293 },
			{ Position(32167, 31293, 6), 6294 },
			{ Position(32164, 31294, 6), 6296 },
			{ Position(32164, 31295, 6), 6285 },
			{ Position(32164, 31296, 6), 6297 },
			{ Position(32163, 31295, 6), 6293 },
			{ Position(32163, 31294, 6), 6291 },
			{ Position(32162, 31296, 6), 6293 },
			{ Position(32162, 31296, 6), 6296 },
			{ Position(32162, 31297, 6), 6297 },
			{ Position(32161, 31294, 6), 6297 },
			{ Position(32161, 31293, 6), 6296 },
		},
	},
	zao = {
		center = Position(33026, 31365, 8),
		actionId = 48069,
		message = "A void vortex has opened somewhere in the Zao steppe.",
		hole = Position(33034, 31370, 7),
	},
}
local mapPitfallId = 1080
local stainId = 1066
local pitfallId = 1067
local holeOpenSeconds = 60
local riftJagId = 23178
local riftJagRadius = 7 -- Edron's marks reach 7 tiles out; the others 4
local iceHoleId = 610
local iceGroundId = 6686
M.order = { "ankrahmun", "svargrond", "zao" }

M.weaker = {
	edron = {
		center = Position(33183, 31641, 8),
		actionId = 48060,
		message = "A void vortex has opened on Edron.",
		hole = Position(33192, 31641, 7),
		-- The dungeon (its spawns and walkable area), and where its own exit vortex puts you.
		inside = { from = Position(31955, 31305, 11), to = Position(32068, 31400, 11) },
		exit = Position(33183, 31643, 8),
	},
	kazordoon = {
		center = Position(32520, 32020, 8),
		actionId = 48063,
		message = "A void vortex has opened near Kazordoon.",
		hole = Position(32541, 32021, 7),
		inside = { from = Position(32410, 32360, 10), to = Position(32500, 32445, 10) },
		exit = Position(32522, 32020, 8),
	},
}
M.weakerOrder = { "edron", "kazordoon" }
M.weakerMinSeconds = 30 * 60
M.weakerMaxSeconds = 60 * 60

local function entranceByName(name)
	return M.entrances[name] or M.weaker[name]
end

local function partPosition(center, part)
	return Position(center.x + part[1], center.y + part[2], center.z)
end

local function hasVortex(center)
	local tile = Tile(center)
	return tile and tile:getItemById(23154) ~= nil
end

local function openVortex(entrance)
	for _, part in ipairs(vortexParts) do
		local position = partPosition(entrance.center, part)
		local tile = Tile(position)
		if tile and not tile:getItemById(part[3]) then
			local item = Game.createItem(part[3], 1, position)
			if item and part[3] == 23154 then
				item:setActionId(entrance.actionId)
			end
		end
	end
end

local function closeVortex(entrance)
	for _, part in ipairs(vortexParts) do
		local tile = Tile(partPosition(entrance.center, part))
		local item = tile and tile:getItemById(part[3])
		if item then
			item:remove()
		end
	end
end

local function placeItem(position, itemId, present)
	local tile = Tile(position)
	if not tile then
		return
	end
	local item = tile:getItemById(itemId)
	if present and not item then
		Game.createItem(itemId, 1, position)
	elseif not present and item then
		item:remove()
	end
end

-- The rift jags around a surface hole, as the map places them (read once at startup, before
-- the first close removes them).
local function readRiftJags(entrance)
	entrance.riftJags = {}
	local hole = entrance.hole
	for x = hole.x - riftJagRadius, hole.x + riftJagRadius do
		for y = hole.y - riftJagRadius, hole.y + riftJagRadius do
			local position = Position(x, y, hole.z)
			local tile = Tile(position)
			if tile and tile:getItemById(riftJagId) then
				entrance.riftJags[#entrance.riftJags + 1] = position
			end
		end
	end
end

local function setSurface(entrance, open)
	local position = entrance.hole or entrance.iceHole
	local tile = Tile(position)
	if not tile then
		return
	end
	-- The map's always-open pitfall is never used.
	local mapPitfall = tile:getItemById(mapPitfallId)
	if mapPitfall then
		mapPitfall:remove()
	end
	if entrance.hole then
		local pitfall = tile:getItemById(pitfallId)
		if not open and pitfall then
			pitfall:remove()
		end
		-- An open pitfall decays back to the stain by itself.
		placeItem(position, stainId, open and not tile:getItemById(pitfallId))
		for _, jag in ipairs(entrance.riftJags or {}) do
			placeItem(jag, riftJagId, open)
		end
	else
		local ground = tile:getGround()
		local iceOpen = ground and ground:getId() == iceHoleId
		if ground and not open and iceOpen then
			ground:transform(iceGroundId)
			iceOpen = false
		end
		placeItem(position, stainId, open and not iceOpen)
		for _, crack in ipairs(entrance.cracks) do
			placeItem(crack[1], crack[2], open)
		end
	end
end

local function isOpen(entrance)
	return hasVortex(entrance.center)
end

local function closeIceHole(name)
	local entrance = entranceByName(name)
	local tile = Tile(entrance.iceHole)
	local ground = tile and tile:getGround()
	if not ground or ground:getId() ~= iceHoleId then
		return
	end
	ground:transform(iceGroundId)
	if isOpen(entrance) then
		placeItem(entrance.iceHole, stainId, true)
	end
end

-- Someone fell through the stain: it opens into the hole for a while.
local function openHole(name)
	local entrance = entranceByName(name)
	local tile = Tile(entrance.hole or entrance.iceHole)
	local stain = tile and tile:getItemById(stainId)
	if not stain then
		return
	end
	if entrance.hole then
		stain:transform(pitfallId)
		stain:decay()
	else
		local ground = tile:getGround()
		if not ground then
			return
		end
		stain:remove()
		ground:transform(iceHoleId)
		addEvent(closeIceHole, holeOpenSeconds * 1000, name)
	end
end

-- Start of the current 2-hour period: server save, then every 2 hours.
function M.periodStart(now)
	now = now or os.time()
	local h, m, s = configManager.getString(configKeys.GLOBAL_SERVER_SAVE_TIME):match("(%d+):(%d+):?(%d*)")
	local date = os.date("*t", now)
	local save = os.time({ year = date.year, month = date.month, day = date.day, hour = tonumber(h) or 6, min = tonumber(m) or 0, sec = tonumber(s) or 0 })
	if save > now then
		save = save - 24 * 60 * 60
	end
	return save + math.floor((now - save) / M.periodSeconds) * M.periodSeconds
end

function M.current()
	return M.kv:get("vortex-open"), M.kv:get("vortex-period") or 0
end

function M.apply(open)
	for name, entrance in pairs(M.entrances) do
		if name == open then
			openVortex(entrance)
		else
			closeVortex(entrance)
		end
		setSurface(entrance, name == open)
	end
end

-- A weaker Otherworld's window in the given period: drawn once per period, kept over a restart.
function M.weakerWindow(name, period)
	if M.kv:get(name .. "-period") ~= period then
		local length = math.random(M.weakerMinSeconds, M.weakerMaxSeconds)
		local openAt = period + math.random(0, M.periodSeconds - length)
		M.setWeakerWindow(name, period, openAt, openAt + length)
	end
	return M.kv:get(name .. "-open-at") or 0, M.kv:get(name .. "-close-at") or 0
end

function M.setWeakerWindow(name, period, openAt, closeAt)
	M.kv:set(name .. "-period", period)
	M.kv:set(name .. "-open-at", openAt)
	M.kv:set(name .. "-close-at", closeAt)
	logger.info("[HeartOfDestruction] {} vortex open {} - {}", name, os.date("%Y-%m-%d %H:%M", openAt), os.date("%H:%M", closeAt))
end

-- Everyone inside a weaker Otherworld goes back to its cave.
local function evacuate(entrance)
	local from, to = entrance.inside.from, entrance.inside.to
	for _, player in ipairs(Game.getPlayers()) do
		local position = player:getPosition()
		if position.z >= from.z and position.z <= to.z and position.x >= from.x and position.x <= to.x and position.y >= from.y and position.y <= to.y then
			player:teleportTo(entrance.exit)
			entrance.exit:sendMagicEffect(CONST_ME_TELEPORT)
		end
	end
end

-- Opens or closes the weaker Otherworlds whose state differs from their window (all of them when
-- force is set, which also sets their surface at startup).
function M.updateWeaker(force)
	local now = os.time()
	local period = M.periodStart(now)
	for _, name in ipairs(M.weakerOrder) do
		local entrance = M.weaker[name]
		local openAt, closeAt = M.weakerWindow(name, period)
		local open = now >= openAt and now < closeAt
		if force or open ~= hasVortex(entrance.center) then
			if open then
				openVortex(entrance)
			else
				local wasOpen = hasVortex(entrance.center)
				closeVortex(entrance)
				if wasOpen then
					evacuate(entrance)
				end
			end
			setSurface(entrance, open)
			if not force then
				logger.info("[HeartOfDestruction] {} vortex {}", name, open and "opened" or "closed")
			end
		end
	end
end

-- Draws a new entrance when a new period has started (a restart inside the same period keeps it).
function M.update(force)
	local period = M.periodStart()
	local open, storedPeriod = M.current()
	if force or not M.entrances[open] or storedPeriod ~= period then
		open = force or M.order[math.random(#M.order)]
		M.kv:set("vortex-open", open)
		M.kv:set("vortex-period", period)
		logger.info("[HeartOfDestruction] vortex open at {} (period {})", open, os.date("%Y-%m-%d %H:%M", period))
	end
	M.apply(open)
	return open
end

local holeStep = MoveEvent()

local function stepHole(entrances, position)
	for name, entrance in pairs(entrances) do
		local hole = entrance.hole or entrance.iceHole
		if hole.x == position.x and hole.y == position.y and hole.z == position.z and isOpen(entrance) then
			openHole(name)
		end
	end
end

function holeStep.onStepIn(creature, item, position, fromPosition)
	stepHole(M.entrances, position)
	stepHole(M.weaker, position)
	return true
end

holeStep:type("stepin")
for _, entrance in pairs(M.entrances) do
	holeStep:position(entrance.hole or entrance.iceHole)
end
for _, entrance in pairs(M.weaker) do
	holeStep:position(entrance.hole)
end
holeStep:register()

local vortexStartup = GlobalEvent("HeartOfDestructionVortexStartup")

function vortexStartup.onStartup()
	for _, entrance in pairs(M.entrances) do
		if entrance.hole then
			readRiftJags(entrance)
		end
	end
	for _, entrance in pairs(M.weaker) do
		readRiftJags(entrance)
	end
	-- After the map attribute loader has given the vortexes their action ids.
	addEvent(function()
		M.update()
		M.updateWeaker(true)
	end, 1000)
	return true
end

vortexStartup:register()

local vortexRotation = GlobalEvent("HeartOfDestructionVortexRotation")

function vortexRotation.onThink(interval)
	local _, storedPeriod = M.current()
	if storedPeriod ~= M.periodStart() then
		M.update()
	end
	M.updateWeaker()
	return true
end

vortexRotation:interval(60 * 1000)
vortexRotation:register()

local spyingEye = Action()

function spyingEye.onUse(player, item, fromPosition, target, toPosition, isHotkey)
	local found = false
	for _, name in ipairs(M.order) do
		local entrance = M.entrances[name]
		if hasVortex(entrance.center) then
			player:sendTextMessage(MESSAGE_EVENT_ADVANCE, entrance.message)
			found = true
		end
	end
	for _, name in ipairs(M.weakerOrder) do
		local entrance = M.weaker[name]
		if hasVortex(entrance.center) then
			player:sendTextMessage(MESSAGE_EVENT_ADVANCE, entrance.message)
			found = true
		end
	end
	if not found then
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, "The eye shows you nothing.")
	end
	return true
end

spyingEye:id(23512)
spyingEye:register()

local vortexCommand = TalkAction("/hodvortex")

function vortexCommand.onSay(player, words, param)
	logCommand(player, words, param)
	param = param:lower():gsub("^%s+", ""):gsub("%s+$", "")
	local name, action, minutes = param:match("^(%a+)%s*(%a*)%s*(%d*)$")
	if M.entrances[param] then
		M.update(param)
	elseif param == "roll" then
		M.kv:set("vortex-period", 0)
		M.update()
	elseif name and M.weaker[name] and (action == "open" or action == "close") then
		-- Test hook: open now for N minutes (default 60), or close now; the next period draws again.
		local now = os.time()
		local closeAt = action == "open" and now + (tonumber(minutes) or 60) * 60 or now
		M.setWeakerWindow(name, M.periodStart(now), action == "open" and now or now - 1, closeAt)
		M.updateWeaker()
	elseif param ~= "" then
		player:sendCancelMessage("Usage: /hodvortex [ankrahmun|svargrond|zao|roll|edron open [min]|edron close|kazordoon open [min]|kazordoon close]")
		return true
	end
	local open, period = M.current()
	player:sendTextMessage(MESSAGE_EVENT_ADVANCE, string.format("Heart of Destruction vortex: %s (since %s, next draw %s).", tostring(open), os.date("%H:%M", period), os.date("%H:%M", period + M.periodSeconds)))
	for _, weakerName in ipairs(M.weakerOrder) do
		local openAt, closeAt = M.weakerWindow(weakerName, M.periodStart())
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, string.format("%s vortex: %s (window %s - %s).", weakerName, hasVortex(M.weaker[weakerName].center) and "open" or "closed", os.date("%H:%M", openAt), os.date("%H:%M", closeAt)))
	end
	return true
end

vortexCommand:separator(" ")
vortexCommand:groupType("god")
vortexCommand:register()
