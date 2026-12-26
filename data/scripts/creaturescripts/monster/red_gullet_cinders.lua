local event = CreatureEvent("RedGulletCinders")

local function hunter(creature)
	if not creature then
		return nil
	end
	if not creature:isPlayer() then
		creature = creature:getMaster()
	end
	if creature and creature:isPlayer() then
		return creature
	end
end

function event.onDeath(creature, corpse, killer, mostDamage)
	if creature:getMaster() then
		return true
	end
	local player = hunter(mostDamage) or hunter(killer)
	if not player or player:getStamina() <= 840 then
		return true
	end

	for _, zone in ipairs(creature:getPosition():getZones() or {}) do
		if zone:getName() == "red-gullet" then
			local kv = player:kv()
			local charges = math.min(250, (kv:get("red-gullet-charges") or 0) + 1)
			-- Crystal progression until the core encounter is mapped.
			local amount = 1 + math.floor(charges * 7 / 250)
			kv:set("red-gullet-charges", charges)
			kv:set("blood-cinders", (kv:get("blood-cinders") or 0) + amount)
			player:sendTextMessage(MESSAGE_LOOT, string.format("Blood Cinders gained: %d. Charges: %d/250.", amount, charges))
			break
		end
	end
	return true
end

event:register()
