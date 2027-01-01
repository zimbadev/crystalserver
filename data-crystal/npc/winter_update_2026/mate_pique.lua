-- Mate Pique (Winter Update 2026, 15.40).
-- The Onyx Massif NPC provides the return passage to Bounac. Angler handles the
-- outbound route from Bounac, so players can always leave the massif again.
local internalNpcName = "Mate Pique"
local npcType = Game.createNpcType(internalNpcName)
local npcConfig = {}

npcConfig.name = internalNpcName
npcConfig.description = internalNpcName
npcConfig.health = 100
npcConfig.maxHealth = npcConfig.health
npcConfig.walkInterval = 0
npcConfig.walkRadius = 0

npcConfig.outfit = {
	lookType = 129,
	lookHead = 1,
	lookBody = 1,
	lookLegs = 83,
	lookFeet = 115,
}

npcConfig.flags = {
	floorchange = false,
}

-- Safe landing point on the Bounac boat, beside (not on top of) its NPC spawn.
local BOUNAC = Position(32342, 32458, 6)

local keywordHandler = KeywordHandler:new()
local npcHandler = NpcHandler:new(keywordHandler)

npcType.onThink = function(npc, interval)
	npcHandler:onThink(npc, interval)
end

npcType.onAppear = function(npc, creature)
	npcHandler:onAppear(npc, creature)
end

npcType.onDisappear = function(npc, creature)
	npcHandler:onDisappear(npc, creature)
end

npcType.onMove = function(npc, creature, fromPosition, toPosition)
	npcHandler:onMove(npc, creature, fromPosition, toPosition)
end

npcType.onSay = function(npc, creature, type, message)
	npcHandler:onSay(npc, creature, type, message)
end

npcType.onCloseChannel = function(npc, creature)
	npcHandler:onCloseChannel(npc, creature)
end

local function isAtOnyxMassif(npc)
	return npc:getPosition().x > 34000
end

local function creatureSayCallback(npc, creature, type, message)
	local player = Player(creature)
	if not player or not npcHandler:checkInteraction(npc, creature) then
		return false
	end

	local playerId = player:getId()
	if MsgContains(message, "passage") then
		if not isAtOnyxMassif(npc) then
			npcHandler:say("Ask Angler, he is the captain of this boat.", npc, creature)
			npcHandler:setTopic(playerId, 0)
			return true
		end

		npcHandler:say("Do you want to sail back to Bounac?", npc, creature)
		npcHandler:setTopic(playerId, 1)
		return true
	end

	if npcHandler:getTopic(playerId) == 1 then
		npcHandler:setTopic(playerId, 0)
		if MsgContains(message, "yes") then
			if player:isPzLocked() then
				npcHandler:say("First get rid of those blood stains! You are not going to ruin my vehicle!", npc, creature)
				return true
			end

			local fromPosition = player:getPosition()
			if player:teleportTo(BOUNAC) then
				fromPosition:sendMagicEffect(CONST_ME_TELEPORT)
				BOUNAC:sendMagicEffect(CONST_ME_TELEPORT)
				npcHandler:say("Set the sails!", npc, creature)
				npcHandler:removeInteraction(npc, creature)
			else
				npcHandler:say("I cannot take you aboard right now. Please try again.", npc, creature)
			end
		else
			npcHandler:say("Then stay here.", npc, creature)
		end
		return true
	end

	return false
end

npcHandler:setMessage(MESSAGE_GREET, "Ahoy, |PLAYERNAME|. Need a {passage}?")
npcHandler:setMessage(MESSAGE_FAREWELL, "Fair winds, |PLAYERNAME|.")
npcHandler:setMessage(MESSAGE_WALKAWAY, "Fair winds.")
npcHandler:setCallback(CALLBACK_MESSAGE_DEFAULT, creatureSayCallback)
npcHandler:addModule(FocusModule:new(), internalNpcName, true, true, false)
npcType:addDialogOptions("passage", "bye")
npcType:register(npcConfig)
