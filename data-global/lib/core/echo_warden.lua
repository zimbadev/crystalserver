-- ============================================================================
-- Echo Raids / Echo Wardens - shared library (pure Lua)
-- IMPORTANT: lives in data/libs/functions/ (NOT data/global/lib/, which does
-- not exist in this fork). Registered from data/libs/functions/load.lua so it
-- loads before every revscriptsys data/scripts file at boot.
--
-- Verified APIs only:
--   Monster:setForgeStack/getForgeStack (C++; applyStacks buffs HP, icon "forge")
--   Creature:setMaxHealth/setHealth/getMaxHealth/setIcon (C++)
--   Monster:setStorageValue/getStorageValue (Lua fallback in monster.lua;
--       getStorageValue returns -1 when unset, so compare with == 1)
--   MonsterType:BestiaryStars/raceId/name/isRewardBoss/bossRace
--   Player:addLeaderMonsterKill (C++: first-kill check + charm points + banner + badge)
--   Game.createMonster(name,pos,extended,force,master,spawnEffect) (returns nil on fail)
--   Game.getSpectators(pos, multifloor, onlyPlayer, minX,maxX,minY,maxY)
--   addEvent, Tile:hasFlag/getGround, Position:sendMagicEffect
-- ============================================================================

EchoWarden = EchoWarden or {}

-- ----------------------------- TUNABLES -------------------------------------
-- Config-backed tunables live in config.lua (ConfigManager / configKeys.ECHO_WARDEN_*).
-- Helpers below read live values so `/reload config` takes effect immediately, while
-- falling back to defaults if a key is unavailable.
local function getConfigBool(key, defaultValue)
	if key and configManager and configManager.getBoolean then
		return configManager.getBoolean(key)
	end
	return defaultValue
end

local function getConfigNumber(key, defaultValue)
	if key and configManager and configManager.getNumber then
		return configManager.getNumber(key)
	end
	return defaultValue
end

local function getConfigFloat(key, defaultValue)
	if key and configManager and configManager.getFloat then
		return configManager.getFloat(key)
	end
	return defaultValue
end

function EchoWarden.allowAllBestiary()
	return getConfigBool(configKeys and configKeys.ECHO_WARDEN_ALLOW_ALL_BESTIARY, false)
end

function EchoWarden.getPortalTtlMs()
	return getConfigNumber(configKeys and configKeys.ECHO_WARDEN_PORTAL_TTL_MS, 30 * 60 * 1000)
end

function EchoWarden.getPortalDelayMs()
	return math.max(0, getConfigNumber(configKeys and configKeys.ECHO_WARDEN_PORTAL_DELAY_MS, 30000))
end

function EchoWarden.getSpawnChance()
	local num = getConfigNumber(configKeys and configKeys.ECHO_WARDEN_SPAWN_CHANCE_NUM, 100)
	local den = getConfigNumber(configKeys and configKeys.ECHO_WARDEN_SPAWN_CHANCE_DEN, 200000)
	return num, den
end

function EchoWarden.getWardenHpMult()
	return math.max(0.1, getConfigFloat(configKeys and configKeys.ECHO_WARDEN_HP_MULT, 4.0))
end

function EchoWarden.getWardenAtkMult()
	return math.max(0.1, getConfigFloat(configKeys and configKeys.ECHO_WARDEN_ATK_MULT, 1.5))
end

function EchoWarden.useCppAtk()
	return getConfigBool(configKeys and configKeys.ECHO_WARDEN_USE_CPP_ATK, true)
end

function EchoWarden.getAuraRange()
	return math.max(0, getConfigNumber(configKeys and configKeys.ECHO_WARDEN_AURA_RANGE, 5))
end

function EchoWarden.getAuraMs()
	return math.max(100, getConfigNumber(configKeys and configKeys.ECHO_WARDEN_AURA_MS, 2000))
end

function EchoWarden.getScatterRadius()
	return math.max(0, getConfigNumber(configKeys and configKeys.ECHO_WARDEN_SCATTER_RADIUS, 3))
end

function EchoWarden.getSpawnStepMs()
	return math.max(50, getConfigNumber(configKeys and configKeys.ECHO_WARDEN_SPAWN_STEP_MS, 400))
end

EchoWarden.PORTAL_ITEM_ID = 54133
EchoWarden.PORTAL_ATTR_KIND = "echoKind" -- item:setCustomAttribute key
EchoWarden.PORTAL_ATTR_TOKEN = "echoToken" -- unique token so stale timers never remove a newer portal
EchoWarden.ALLOW_ALL_BESTIARY = EchoWarden.allowAllBestiary()
EchoWarden.PORTAL_TTL_MS = EchoWarden.getPortalTtlMs()
EchoWarden.PORTAL_DELAY_MS = EchoWarden.getPortalDelayMs()
EchoWarden.SPAWN_CHANCE_NUM, EchoWarden.SPAWN_CHANCE_DEN = EchoWarden.getSpawnChance()

EchoWarden.WARDEN_ADDS_MIN, EchoWarden.WARDEN_ADDS_MAX = 7, 12 -- cantidad de minions por raid

EchoWarden.WARDEN_HP_MULT = EchoWarden.getWardenHpMult()
EchoWarden.WARDEN_ATK_MULT = EchoWarden.getWardenAtkMult()
EchoWarden.USE_CPP_ATK = EchoWarden.useCppAtk()

EchoWarden.AURA_RANGE = EchoWarden.getAuraRange()
EchoWarden.AURA_MS = EchoWarden.getAuraMs()

EchoWarden.SCATTER_RADIUS = EchoWarden.getScatterRadius()
EchoWarden.SPAWN_EFFECT = CONST_ME_NONE -- monsters are born silently (no teleport flash)
EchoWarden.SPAWN_STEP_MS = EchoWarden.getSpawnStepMs()

EchoWarden.STORAGE_IS_WARDEN = 54133 -- 1 = this monster is THE echo warden
EchoWarden.STORAGE_IS_SPAWNED = 54134 -- 1 = spawned by an echo raid (never re-triggers)
EchoWarden.KV_SCOPE = "echo_warden" -- player:kv():scoped(...) for first-kill
EchoWarden.KV_STATS_SCOPE = "echo_raid_stats" -- player:kv():scoped(...) for achievement counters

-- First-kill reward is CHARM POINTS (not Minor Charm Echoes) and is now owned by C++:
-- IOBestiary::getLeaderMonsterCharmPoints, using the retail values by bestiary difficulty --
-- Harmless 1, Trivial 2, Easy 5, Medium 10, Hard 15, Challenging 30 (bestiaryStars 0-5).
-- Kept only so older references to this table do not read nil.
EchoWarden.CHARM_POINTS_BY_STARS = { [0] = 1, [1] = 2, [2] = 5, [3] = 10, [4] = 15, [5] = 30 }

-- runtime map: wardenCreatureId -> baseKindName (aura loop + reward lookup)
EchoWarden.activeWardens = EchoWarden.activeWardens or {}
EchoWarden.activeMinions = EchoWarden.activeMinions or {}
EchoWarden.GLOW_REFRESH_MS = 400
EchoWarden._glowLoop = false

function EchoWarden.pickTile(center, radius)
	radius = radius or EchoWarden.getScatterRadius()
	for _ = 1, 12 do
		local dx = math.random(-radius, radius)
		local dy = math.random(-radius, radius)
		local p = Position(center.x + dx, center.y + dy, center.z)
		local tile = Tile(p)
		if tile and tile:getGround() and not tile:hasFlag(TILESTATE_BLOCKSOLID) and not tile:hasFlag(TILESTATE_PROTECTIONZONE) and not tile:hasFlag(TILESTATE_FLOORCHANGE) and not tile:hasFlag(TILESTATE_TELEPORT) then
			return p
		end
	end
	return center
end

function EchoWarden.markSpawned(m)
	if m and m.setStorageValue then
		m:setStorageValue(EchoWarden.STORAGE_IS_SPAWNED, 1)
	end
end

EchoWarden.STORAGE_IS_MINION = 54135
EchoWarden.MINION_HP_MULT = 1.5
function EchoWarden.makeMinion(m)
	if not m then
		return
	end
	if m:getStorageValue(EchoWarden.STORAGE_IS_MINION) ~= 1 then
		m:setStorageValue(EchoWarden.STORAGE_IS_MINION, 1)
		m:setMaxHealth(math.floor(m:getMaxHealth() * EchoWarden.MINION_HP_MULT))
		m:setHealth(m:getMaxHealth())
		EchoWarden.markSpawned(m) -- nunca re-dispara un portal
	end
	EchoWarden.activeMinions[m:getId()] = true
	EchoWarden.sendCreatureGlow(m, EchoWarden.STATE_MINION) -- glow nativo de MINION (state 1)
	EchoWarden.ensureGlowLoop() -- re-envío continuo (persiste al moverse)
end

EchoWarden.STATE_LEADER = 0
EchoWarden.STATE_MINION = 1
EchoWarden.GLOW_RANGE = 11 -- tiles a la redonda para mandar el glow a los spectators

---@param creature Creature
---@param state number 0=leader, 1=minion
function EchoWarden.sendCreatureGlow(creature, state)
	if not creature then
		return
	end
	local cid = creature:getId()
	local pos = creature:getPosition()
	if not pos then
		return
	end
	local r = EchoWarden.GLOW_RANGE
	for _, spec in ipairs(Game.getSpectators(pos, false, true, r, r, r, r)) do
		local msg = NetworkMessage()
		msg:addByte(0x8B)
		msg:addU32(cid)
		msg:addByte(0x0f)
		msg:addByte(1)
		msg:addByte(state) -- 0=leader, 1=minion
		msg:sendToPlayer(spec)
	end
end

function EchoWarden.glowRefresh()
	local any = false
	for id in pairs(EchoWarden.activeWardens) do
		local w = Monster(id)
		if w and not w:isRemoved() and w:getHealth() > 0 then
			EchoWarden.sendCreatureGlow(w, EchoWarden.STATE_LEADER)
			any = true
		else
			EchoWarden.activeWardens[id] = nil
		end
	end
	for id in pairs(EchoWarden.activeMinions) do
		local m = Monster(id)
		if m and not m:isRemoved() and m:getHealth() > 0 then
			EchoWarden.sendCreatureGlow(m, EchoWarden.STATE_MINION)
			any = true
		else
			EchoWarden.activeMinions[id] = nil
		end
	end
	if any then
		addEvent(EchoWarden.glowRefresh, EchoWarden.GLOW_REFRESH_MS)
	else
		EchoWarden._glowLoop = false
	end
end

function EchoWarden.ensureGlowLoop()
	if not EchoWarden._glowLoop then
		EchoWarden._glowLoop = true
		EchoWarden.glowRefresh()
	end
end

function EchoWarden.makeWarden(w, kindName)
	if not w then
		return
	end
	local hpMult = EchoWarden.getWardenHpMult()
	local atkMult = EchoWarden.getWardenAtkMult()
	if EchoWarden.useCppAtk() and w.applyEchoWarden then
		w:applyEchoWarden(hpMult, atkMult)
		w:removeIcon("warden")
	else
		w:setMaxHealth(math.floor(w:getMaxHealth() * hpMult))
		w:setHealth(w:getMaxHealth())
	end
	w:setStorageValue(EchoWarden.STORAGE_IS_WARDEN, 1)
	w:setStorageValue(EchoWarden.STORAGE_IS_SPAWNED, 1)
	EchoWarden.activeWardens[w:getId()] = kindName
	EchoWarden.sendCreatureGlow(w, EchoWarden.STATE_LEADER)
	EchoWarden.ensureGlowLoop()
end

function EchoWarden.aura(wardenId, kindName)
	local w = Monster(wardenId)
	if not w or w:isRemoved() or w:getHealth() <= 0 then
		EchoWarden.activeWardens[wardenId] = nil
		return
	end
	local p = w:getPosition()
	local r = EchoWarden.getAuraRange()
	for _, c in ipairs(Game.getSpectators(p, false, false, r, r, r, r)) do
		local m = c:getMonster()
		if m and m:getId() ~= wardenId and m:getName() == kindName and m:getStorageValue(EchoWarden.STORAGE_IS_WARDEN) ~= 1 then
			EchoWarden.makeMinion(m)
		end
	end
	addEvent(EchoWarden.aura, EchoWarden.getAuraMs(), wardenId, kindName)
end

function EchoWarden.trickleSpawn(kindName, cx, cy, cz, remaining, stepMs)
	if remaining <= 0 then
		return
	end
	local m = Game.createMonster(kindName, Position(cx, cy, cz), false, true, nil, EchoWarden.SPAWN_EFFECT)
	if m then
		EchoWarden.makeMinion(m)
	end
	addEvent(EchoWarden.trickleSpawn, stepMs, kindName, cx, cy, cz, remaining - 1, stepMs)
end

function EchoWarden.spawnPortal(px, py, pz, kindName)
	local pos = Position(px, py, pz)
	local tile = Tile(pos)
	if not tile or not tile:getGround() then
		return
	end
	if tile:getItemById(EchoWarden.PORTAL_ITEM_ID) then
		return
	end
	local portal = Game.createItem(EchoWarden.PORTAL_ITEM_ID, 1, pos)
	if not portal then
		return
	end
	local token = tostring(os.time()) .. "_" .. tostring(math.random(1, 1000000))
	portal:setCustomAttribute(EchoWarden.PORTAL_ATTR_KIND, kindName)
	portal:setCustomAttribute(EchoWarden.PORTAL_ATTR_TOKEN, token)
	pos:sendMagicEffect(CONST_ME_TELEPORT)
	-- failsafe cleanup if nobody steps on it
	local portalTtlMs = EchoWarden.getPortalTtlMs()
	if portalTtlMs > 0 then
		addEvent(function(qx, qy, qz, expectedToken)
			local t = Tile(Position(qx, qy, qz))
			if t then
				local it = t:getItemById(EchoWarden.PORTAL_ITEM_ID)
				if it and it:getCustomAttribute(EchoWarden.PORTAL_ATTR_TOKEN) == expectedToken then
					it:remove()
				end
			end
		end, portalTtlMs, px, py, pz, token)
	end
end

function EchoWarden.runRaid(kindName, center)
	if not kindName or kindName == "" then
		return
	end
	local cx, cy, cz = center.x, center.y, center.z
	local step = EchoWarden.getSpawnStepMs()

	local w = Game.createMonster(kindName, Position(cx, cy, cz), false, true, nil, EchoWarden.SPAWN_EFFECT)
	if w then
		EchoWarden.makeWarden(w, kindName)
		addEvent(EchoWarden.aura, EchoWarden.getAuraMs(), w:getId(), kindName)
	end

	local adds = math.random(EchoWarden.WARDEN_ADDS_MIN, EchoWarden.WARDEN_ADDS_MAX)
	EchoWarden.trickleSpawn(kindName, cx, cy, cz, adds, step)
end

-- First Echo Warden of a creature type: the whole payout now lives in C++
-- (IOBestiary::addLeaderMonsterKill), because the cyclopedia badge has to read the same state.
-- Returns false, and does nothing, if this player already killed a warden of this type.
--
-- It does, in one place: the first-kill check against the SAME kv scope/key this file always used
-- ("echo_warden" / monster type name, so existing player progress is preserved), the retail CHARM
-- POINT award (this used to grant Minor Charm Echoes instead, so charm points never moved), the
-- "Echo Warden Killed" banner, the charm balance refresh, and a repush of the creature's
-- cyclopedia entry so the leader-killed badge appears immediately.
local function grantAchievementOnce(player, name)
	if not player:hasAchievement(name) then
		player:addAchievement(name)
	end
end

local function creditRaidTriggered(targetPlayer)
	if not targetPlayer then
		return
	end
	local stats = targetPlayer:kv():scoped(EchoWarden.KV_STATS_SCOPE)
	local raids = (stats:get("raids_triggered") or 0) + 1
	stats:set("raids_triggered", raids)

	if raids >= 1 then
		grantAchievementOnce(targetPlayer, "Echo Initiate")
	end
	if raids >= 50 then
		grantAchievementOnce(targetPlayer, "Echo Hunter")
	end
	if raids >= 500 then
		grantAchievementOnce(targetPlayer, "Echo Walker")
	end
end

function EchoWarden.onRaidTriggered(player)
	if not player then
		return
	end

	local seen = {}
	local function addUnique(p)
		if p and not seen[p:getId()] then
			seen[p:getId()] = true
			creditRaidTriggered(p)
		end
	end

	addUnique(player)

	local party = player:getParty()
	if party then
		addUnique(party:getLeader())
		for _, member in ipairs(party:getMembers()) do
			addUnique(member)
		end
	end
end

function EchoWarden.grantReward(player, baseKind)
	if not player or not baseKind or baseKind == "" then
		return false
	end

	local stats = player:kv():scoped(EchoWarden.KV_STATS_SCOPE)
	local wardens = (stats:get("wardens_killed") or 0) + 1
	stats:set("wardens_killed", wardens)
	if wardens >= 100 then
		grantAchievementOnce(player, "Echo Conqueror")
	end

	return player:addLeaderMonsterKill(baseKind) and true or false
end
