local internalNpcName = "Ash Sentry"
local npcType = Game.createNpcType(internalNpcName)
local npcConfig = {}

npcConfig.name = internalNpcName
npcConfig.description = internalNpcName
npcConfig.health = 100
npcConfig.maxHealth = npcConfig.health
npcConfig.walkInterval = 2000
npcConfig.walkRadius = 1

npcConfig.outfit = {
	lookType = 131,
	lookHead = 64,
	lookBody = 84,
	lookLegs = 106,
	lookFeet = 115,
}

npcConfig.flags = {
	floorchange = false,
}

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

local function creatureSayCallback(npc, creature, type, message)
	local player = Player(creature)
	if not player or not npcHandler:checkInteraction(npc, creature) then
		return false
	end

	local reply
	if MsgContains(message, "job") or MsgContains(message, "mission") then
		reply = "I watch the gorge. Watch for the Omega Battlers before you move past the sentries."
	elseif MsgContains(message, "seal") then
		npcHandler:setTopic(player:getId(), 1)
		reply = "Buy an Omega Knight Arms Seal for 120000 Blood Cinders? Say {yes} to confirm or {no} to cancel."
	elseif MsgContains(message, "yes") and npcHandler:getTopic(player:getId()) == 1 then
		npcHandler:setTopic(player:getId(), 0)
		local kv = player:kv()
		local balance = kv:get("blood-cinders") or 0
		if balance < 120000 then
			reply = "You need 120000 Blood Cinders."
		elseif player:addItem(55775, 1, false) then
			kv:set("blood-cinders", balance - 120000)
			reply = "Here is your seal. Use it after unlocking the Omega Knight outfit."
		else
			reply = "Make room in your backpack and check your capacity."
		end
	elseif MsgContains(message, "no") and npcHandler:getTopic(player:getId()) == 1 then
		npcHandler:setTopic(player:getId(), 0)
		reply = "Very well."
	elseif MsgContains(message, "cinders") then
		reply = string.format("You have %d Blood Cinders and %d charges. Hunt Omega Ramparts, Moonbreakers and Cinderflayers in the Red Gullet with more than 14 hours of stamina.", player:kv():get("blood-cinders") or 0, player:kv():get("red-gullet-charges") or 0)
	elseif MsgContains(message, "tasks") then
		reply = string.format("You have %d bounty points and %d reroll tokens. Choose Elite before rolling for a tougher hunt.", player:getBountyPoints(), player:getRerollTasks())
	elseif MsgContains(message, "rewards") then
		reply = string.format("You have %d Cosmetic Tokens. Visit a reward shrine to claim today's reward for free.", player:kv():get("cosmetic-tokens") or 0)
	else
		return false
	end
	npcHandler:say(reply, npc, creature)
	return true
end

npcHandler:setMessage(MESSAGE_GREET, "Hello, |PLAYERNAME|. Ask me about the {seal}, {cinders}, my {job}, your {tasks} or {rewards}.")
npcHandler:setCallback(CALLBACK_MESSAGE_DEFAULT, creatureSayCallback)
npcHandler:addModule(FocusModule:new(), internalNpcName, true, true, false)
npcType:addDialogOptions("job", "cinders", "tasks", "rewards", "seal", "bye")
npcType:register(npcConfig)
