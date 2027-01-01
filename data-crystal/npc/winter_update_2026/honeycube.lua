local internalNpcName = "Honeycube"
local npcType = Game.createNpcType(internalNpcName)
local npcConfig = {}

npcConfig.name = internalNpcName
npcConfig.description = internalNpcName
npcConfig.health = 100
npcConfig.maxHealth = npcConfig.health
npcConfig.walkInterval = 2000
npcConfig.walkRadius = 1

npcConfig.outfit = {
	lookType = 19,
	lookHead = 106,
	lookBody = 114,
	lookLegs = 39,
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
		reply = "I follow the scent of honey. The rats seem to prefer cheese."
	elseif MsgContains(message, "honey") then
		reply = "A drop on the floor tells me which way the ants are marching. They always know where the pantry is."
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

npcHandler:setMessage(MESSAGE_GREET, "Hello, |PLAYERNAME|. Ask me about {honey}, my {job}, your {tasks} or {rewards}.")
npcHandler:setCallback(CALLBACK_MESSAGE_DEFAULT, creatureSayCallback)
npcHandler:addModule(FocusModule:new(), internalNpcName, true, true, false)
npcType:addDialogOptions("job", "honey", "tasks", "rewards", "bye")
npcType:register(npcConfig)
