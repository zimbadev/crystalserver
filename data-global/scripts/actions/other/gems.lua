local lionsRockSanctuaryPos = Position(33073, 32300, 9)
local lionsRockSanctuaryRockId = 1852
local lionsRockSanctuaryFountainId = 6389

-- How long (ms) the puzzle stays lit before an unfinished attempt is cleared.
-- Tune to taste. 5 minutes is plenty to walk the 4 sockets; the old 60s was the
-- main reason players "placed all gems but the fountain never appeared".
local LIONS_ROCK_RESET_DELAY = 5 * 60 * 1000

local shrine = {
	-- ice shrine
	[3029] = {
		targetAction = 15001,
		-- shrinePosition = {x = 32194, y = 31418, z = 2}, -- read-only
		destination = { x = 33430, y = 32278, z = 7 },
		effect = CONST_ME_ICEATTACK,
	},
	-- fire shrine
	[3030] = {
		targetAction = 15002,
		-- shrinePosition = {x = 32910, y = 32338, z = 15}, -- read-only
		destination = { x = 33586, y = 32263, z = 7 },
		effect = CONST_ME_MAGIC_RED,
	},
	-- earth shrine
	[3032] = {
		targetAction = 15003,
		-- shrinePosition = {x = 32973, y = 32225, z = 7}, -- read-only
		destination = { x = 33539, y = 32209, z = 7 },
		effect = CONST_ME_SMALLPLANTS,
	},
	[3033] = {
		targetAction = 15004,
		-- shrinePosition = {x = 33060, y = 32713, z = 5}, -- read-only
		destination = { x = 33527, y = 32301, z = 4 },
		effect = CONST_ME_ENERGYHIT,
	},
}

-- The four gem sockets. `fireId` is the flame item created on `firePos`.
-- Placement is gated on the gem matching the socket and the socket not being lit
-- yet — NOT on an exact Questline value, so order no longer matters.
local lionsRockSockets = {
	[25006] = { gem = 3030, firePos = Position(33069, 32298, 9), fireId = 21462, effect = CONST_ME_MAGIC_RED, message = "You place the ruby on the small socket. A red flame begins to burn." },
	[25007] = { gem = 3029, firePos = Position(33069, 32302, 9), fireId = 21463, effect = CONST_ME_MAGIC_BLUE, message = "You place the sapphire on the small socket. A blue flame begins to burn." },
	[25008] = { gem = 3033, firePos = Position(33077, 32302, 9), fireId = 21464, effect = CONST_ME_PURPLESMOKE, message = "You place the amethyst on the small socket. A violet flame begins to burn." },
	[25009] = { gem = 9057, firePos = Position(33077, 32298, 9), fireId = 21465, effect = CONST_ME_BLOCKHIT, message = "You place the topaz on the small socket. A yellow flame begins to burn." },
}

-- Count the fires currently lit, reading straight from the map.
local function lionsRockLitCount()
	local count = 0
	for _, socket in pairs(lionsRockSockets) do
		if Tile(socket.firePos):getItemById(socket.fireId) then
			count = count + 1
		end
	end
	return count
end

-- Remove every lit fire from the sockets.
local function lionsRockClearFires()
	for _, socket in pairs(lionsRockSockets) do
		local fire = Tile(socket.firePos):getItemById(socket.fireId)
		if fire then
			fire:remove()
		end
	end
end

-- True while the central rock is still a rock (i.e. no active fountain).
local function lionsRockRockIsPresent()
	return Tile(lionsRockSanctuaryPos):getItemById(lionsRockSanctuaryRockId) ~= nil
end

-- Group reset for abandoned attempts. Guarded so timers never stack.
local lionsRockResetScheduled = false
local function lionsRockScheduleReset()
	if lionsRockResetScheduled then
		return
	end
	lionsRockResetScheduled = true
	addEvent(function()
		lionsRockResetScheduled = false
		local lit = lionsRockLitCount()
		-- Only wipe an unfinished attempt; never touch a solved/consumed puzzle.
		if lit > 0 and lit < 4 and lionsRockRockIsPresent() then
			lionsRockClearFires()
		end
	end, LIONS_ROCK_RESET_DELAY)
end

local gems = Action()

function gems.onUse(player, item, fromPosition, target, toPosition, isHotkey)
	-- Re-run after the 24h cooldown: reset progress and clear any leftover fires.
	if player:getStorageValue(Storage.Quest.U10_70.LionsRock.Questline) >= 11 then
		if player:getStorageValue(Storage.Quest.U10_70.LionsRock.Time) < os.time() then
			player:setStorageValue(Storage.Quest.U10_70.LionsRock.Questline, 6)
			player:setStorageValue(Storage.Quest.U10_70.LionsRock.LionsRockFields, 0)
			lionsRockClearFires()
		else
			return true
		end
	end

	-- Small emerald for Kilmaresh quest
	-- see data\scripts\quests\kilmaresh\1-fafnars-wrath\7-four-masks.lua
	if item.itemid == 3032 and target.uid == 40032 and player:getStorageValue(Storage.Kilmaresh.Sixth.Favor) >= 1 and not testFlag(player:getStorageValue(Storage.Kilmaresh.Sixth.FourMasks), 4) then
		player:addItem(31371, 1) -- Ivory mask
		item:remove(1)
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, "You hear a *click*. You can now lift the floor tile and discover a secret compartment. A mask made of ivory lies in it.")
		player:setStorageValue(Storage.Kilmaresh.Sixth.Favor, player:getStorageValue(Storage.Kilmaresh.Sixth.Favor) + 1)
		player:setStorageValue(Storage.Kilmaresh.Sixth.FourMasks, setFlag(player:getStorageValue(Storage.Kilmaresh.Sixth.FourMasks), 4))
		return true
		-- Enchanted helmet of the ancients
	elseif player:getItemCount(3030) >= 1 and target.itemid == 3229 then
		target:transform(3230)
		target:decay()
		item:remove(1)
		player:getPosition():sendMagicEffect(CONST_ME_MAGIC_RED)
		toPosition:sendMagicEffect(CONST_ME_MAGIC_RED)
		return true
	end

	-- Gems teleport to feyrist
	for index, value in pairs(shrine) do
		if target.actionid == value.targetAction then
			if player:getStorageValue(Storage.Quest.U11_40.ThreatenedDreams.Mission01.TroubledAnimals) == 16 then
				if item.itemid == index then
					player:teleportTo(value.destination)
					player:getPosition():sendMagicEffect(value.effect)
					item:remove(1)
					return true
				else
					player:sendCancelMessage(RETURNVALUE_NOTPOSSIBLE)
					return true
				end
			else
				player:say("When the time comes, '" .. item:getName() .. "' will be accepted at this shrine.")
				return true
			end
		end
	end

	-- Lion's Rock gem sockets
	local socket = lionsRockSockets[target.uid]
	if not socket then
		return false
	end

	-- Fountain already raised: don't accept gems, point the player to the fountain.
	if not lionsRockRockIsPresent() then
		player:sendCancelMessage("The sockets lie dormant. Draw the treasure from the fountain at the center first.")
		return true
	end

	-- Must have reached the gem-placing phase.
	if player:getStorageValue(Storage.Quest.U10_70.LionsRock.Questline) < 6 then
		player:sendCancelMessage("The sockets do not react. You are not yet worthy to light them.")
		return true
	end

	-- Wrong gem for this socket -> tell the player instead of failing silently.
	if item.itemid ~= socket.gem then
		player:sendCancelMessage("This gem does not fit into this socket.")
		return true
	end

	-- Socket already lit -> clear feedback rather than a dead click.
	if Tile(socket.firePos):getItemById(socket.fireId) then
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, "A flame is already burning on this socket.")
		return true
	end

	-- Light the socket.
	Game.createItem(socket.fireId, 1, socket.firePos)
	toPosition:sendMagicEffect(socket.effect)
	player:sendTextMessage(MESSAGE_EVENT_ADVANCE, socket.message)
	item:remove(1)

	-- Keep the questlog marker in sync with the fires actually lit (6..10).
	local lit = lionsRockLitCount()
	player:setStorageValue(Storage.Quest.U10_70.LionsRock.Questline, 6 + lit)
	player:setStorageValue(Storage.Quest.U10_70.LionsRock.LionsRockFields, lit)

	if lit >= 4 then
		-- All four lit: raise the fountain and clear the sockets.
		local stone = Tile(lionsRockSanctuaryPos):getItemById(lionsRockSanctuaryRockId)
		if stone then
			stone:transform(lionsRockSanctuaryFountainId)
			lionsRockSanctuaryPos:sendMagicEffect(CONST_ME_THUNDER)
			player:sendTextMessage(MESSAGE_EVENT_ADVANCE, "Something happens at the center of the room ...")
			player:setStorageValue(Storage.Quest.U10_70.LionsRock.Questline, 10)
		end
		lionsRockClearFires()
	else
		-- Keep / start the abandonment timer.
		lionsRockScheduleReset()
	end

	return true
end

for index, value in pairs(shrine) do
	gems:id(index)
end
gems:id(9057)
gems:register()
