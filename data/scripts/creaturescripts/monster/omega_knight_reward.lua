local reward = CreatureEvent("OmegaKnightReward")

-- Crystal uses participation in the Nemesis kill until the escort encounter is implemented.
function reward.onDeath(creature)
	if creature:getMaster() then
		return true
	end

	local credited = {}
	for id in pairs(creature:getDamageMap()) do
		local attacker = Creature(id)
		local player = attacker and (attacker:isPlayer() and attacker or attacker:getMaster())
		if player and player:isPlayer() and not credited[player:getId()] then
			credited[player:getId()] = true
			player:addOutfit(2026)
			player:addOutfit(2027)
		end
	end
	return true
end

reward:register()
