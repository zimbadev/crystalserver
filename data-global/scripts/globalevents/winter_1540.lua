-- Winter terrain and spawn groups are part of the main Crystal world and its XML files.
if configManager.getString(configKeys.MAP_NAME) ~= "world" then
	return
end

local gullet = Zone("red-gullet")
gullet:addArea({ x = 34015, y = 32751, z = 7 }, { x = 34128, y = 32831, z = 7 })
gullet:addArea({ x = 34029, y = 32755, z = 8 }, { x = 34101, y = 32825, z = 8 })
gullet:addArea({ x = 34030, y = 32760, z = 9 }, { x = 34087, y = 32831, z = 9 })
gullet:addArea({ x = 34040, y = 32778, z = 10 }, { x = 34088, y = 32832, z = 10 })

-- XML handles level checks, equip transformations and wear time. Only the
-- active ring IDs grant a condition, and only while inside the Red Gullet.
local bonuses = {
	[55237] = { [CONDITION_PARAM_SKILL_LIFE_LEECH_AMOUNT] = 1000 },
	[55243] = { [CONDITION_PARAM_SKILL_MANA_LEECH_AMOUNT] = 500 },
	[55245] = {
		[CONDITION_PARAM_SKILL_CRITICAL_HIT_CHANCE] = 200,
		[CONDITION_PARAM_SKILL_CRITICAL_HIT_DAMAGE] = 2000,
	},
	[55556] = {
		[CONDITION_PARAM_ABSORB_PHYSICALPERCENT] = 5,
		[CONDITION_PARAM_ABSORB_FIREPERCENT] = 5,
		[CONDITION_PARAM_ABSORB_EARTHPERCENT] = 5,
		[CONDITION_PARAM_ABSORB_ENERGYPERCENT] = 5,
		[CONDITION_PARAM_ABSORB_ICEPERCENT] = 5,
		[CONDITION_PARAM_ABSORB_HOLYPERCENT] = 5,
		[CONDITION_PARAM_ABSORB_DEATHPERCENT] = 5,
	},
}

local function clearRing(player)
	for id in pairs(bonuses) do
		player:removeCondition(CONDITION_ATTRIBUTES, CONDITIONID_RING, id)
	end
end

local function refreshRing(playerId)
	local player = Player(playerId)
	if not player then
		return
	end
	clearRing(player)
	local ring = player:getSlotItem(CONST_SLOT_RING)
	local id = ring and ring:getId()
	if not bonuses[id] or player:getLevel() < 300 then
		return
	end
	for _, zone in ipairs(player:getZones() or {}) do
		if zone:getName() == "red-gullet" then
			local condition = Condition(CONDITION_ATTRIBUTES, CONDITIONID_RING, id)
			condition:setParameter(CONDITION_PARAM_TICKS, -1)
			for key, amount in pairs(bonuses[id]) do
				condition:setParameter(key, amount)
			end
			player:addCondition(condition)
			return
		end
	end
end

local inventory = EventCallback("WinterGulletRing")
function inventory.playerOnInventoryUpdate(player, item, slot, equip)
	if slot ~= CONST_SLOT_RING or not (bonuses[item:getId()] or bonuses[item:getId() + 1]) then
		return
	end
	if equip then
		-- The callback also runs before the engine validates an equip attempt.
		addEvent(refreshRing, 100, player:getId())
	else
		clearRing(player)
	end
end
inventory:register()

local boundary = ZoneEvent(gullet)
function boundary.afterEnter(_, creature)
	if creature:isPlayer() then
		addEvent(refreshRing, 100, creature:getId())
	end
end
function boundary.afterLeave(_, creature)
	if creature:isPlayer() then
		clearRing(creature)
	end
end
boundary:register()

local login = CreatureEvent("WinterGulletRingLogin")
function login.onLogin(player)
	if player:getSlotItem(CONST_SLOT_RING) then
		addEvent(refreshRing, 100, player:getId())
	end
	return true
end
login:register()
