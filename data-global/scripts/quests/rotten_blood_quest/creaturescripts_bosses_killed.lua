local taintBosses = { "murcion", "chagorz", "ichgahal", "vemiath" }
local maxBossTaints = 4
local bossCooldown = 20 * 60 * 60

local function setPlayerTaintLevel(player, newTaintLevel)
	local kv = player:kv():scoped("rotten-blood-quest")
	kv:set("taints", newTaintLevel)

	for i = 0, 10 do
		player:removeCondition(CONDITION_BAKRAGORE, i)
	end

	if newTaintLevel > 0 then
		local condition = Condition(CONDITION_BAKRAGORE, CONDITIONID_DEFAULT, 0, true)
		condition:setParameter(CONDITION_PARAM_SUBID, newTaintLevel)
		condition:setParameter(CONDITION_PARAM_TICKS, -1)
		player:addCondition(condition)
	else
		player:removeIconBakragore()
	end
end

local bossesRottenBlood = CreatureEvent("RottenBloodBossDeath")

function bossesRottenBlood.onDeath(creature)
	local bossName = creature:getName():lower()

	if bossName == "bakragore" then
		onDeathForDamagingPlayers(creature, function(creature, player)
			local kv = player:kv():scoped("rotten-blood-quest")
			if not kv:get(bossName) then
				kv:set(bossName, true)
				if not player:hasOutfit(1663) or not player:hasOutfit(1662) then
					player:addOutfit(1662)
					player:addOutfit(1663)
					player:sendTextMessage(MESSAGE_EVENT_ADVANCE, "Congratulations! You have won a Decaying Defender Outfit.")
				end
			end
			setPlayerTaintLevel(player, 0)
		end)
		return true
	end

	if not table.contains(taintBosses, bossName) then
		return true
	end

	onDeathForDamagingPlayers(creature, function(creature, player)
		local now = os.time()
		local kv = player:kv():scoped("rotten-blood-quest")
		local cooldown = kv:scoped(bossName):get("cooldown") or 0
		if cooldown <= now then
			kv:scoped(bossName):set("cooldown", now + bossCooldown)
			local taints = kv:get("taints") or 0
			if taints < maxBossTaints then
				setPlayerTaintLevel(player, taints + 1)
			end
		end
	end)

	return true
end

bossesRottenBlood:register()
