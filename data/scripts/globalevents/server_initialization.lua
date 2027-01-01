-- Function to perform database cleanup tasks
local function cleanupDatabase()
	db.query("TRUNCATE TABLE `players_online`")

	local currentTime = os.time()
	-- delete canceled and rejected guilds
	db.asyncQuery("DELETE FROM `guild_wars` WHERE `status` = 2")
	db.asyncQuery("DELETE FROM `guild_wars` WHERE `status` = 3")

	-- Delete guilds that are pending for 3 days
	db.asyncQuery("DELETE FROM `guild_wars` WHERE `status` = 0 AND (`started` + 72 * 60 * 60) <= " .. currentTime)

	db.asyncQuery("DELETE FROM `players` WHERE `deletion` != 0 AND `deletion` < " .. currentTime)
	db.asyncQuery("DELETE FROM `ip_bans` WHERE `expires_at` != 0 AND `expires_at` <= " .. currentTime)
	db.asyncQuery("DELETE FROM `market_history` WHERE `inserted` <= " .. (currentTime - configManager.getNumber(configKeys.MARKET_OFFER_DURATION)))
	db.query("DELETE FROM `player_storage` WHERE `key` IN (" .. Global.Storage.FamiliarSummonEvent10 .. ", " .. Global.Storage.FamiliarSummonEvent60 .. ")")

	db.query("UPDATE `players` SET `isreward` = " .. DAILY_REWARD_NOTCOLLECTED)
	db.query("UPDATE `player_storage` SET `value` = 0 WHERE `player_storage`.`key` = 51052")
end

-- Function to move expired bans to ban history
local function moveExpiredBansToHistory()
	local resultId = db.storeQuery("SELECT * FROM `account_bans` WHERE `expires_at` != 0 AND `expires_at` <= " .. os.time())
	if resultId then
		repeat
			local accountId = Result.getNumber(resultId, "account_id")
			db.asyncQuery("INSERT INTO `account_ban_history` (`account_id`, `reason`, `banned_at`, `expired_at`, `banned_by`) VALUES (" .. accountId .. ", " .. db.escapeString(Result.getString(resultId, "reason")) .. ", " .. Result.getNumber(resultId, "banned_at") .. ", " .. Result.getNumber(resultId, "expires_at") .. ", " .. Result.getNumber(resultId, "banned_by") .. ")")
			db.asyncQuery("DELETE FROM `account_bans` WHERE `account_id` = " .. accountId)
		until not Result.next(resultId)

		Result.free(resultId)
	end
end

-- Function to store towns in the database
local function storeTownsInDatabase()
	db.query("TRUNCATE TABLE `towns`")

	for i, town in ipairs(Game.getTowns()) do
		local position = town:getTemplePosition()
		db.query("INSERT INTO `towns` (`id`, `name`, `posx`, `posy`, `posz`) VALUES (" .. town:getId() .. ", " .. db.escapeString(town:getName()) .. ", " .. position.x .. ", " .. position.y .. ", " .. position.z .. ")")
	end
end

-- Functions to recursively check for duplicate values in a given variable's storage and log the results
local seen, duplicatesValues

local function checkDuplicateStorageValues(varTable)
	for _, value in pairs(varTable) do
		if type(value) == "table" then
			checkDuplicateStorageValues(value)
		elseif seen[value] then
			table.insert(duplicatesValues, value)
		else
			seen[value] = true
		end
	end
	return #duplicatesValues > 0 and duplicatesValues or false
end

local function checkAndLogDuplicateValues(tableNames)
	for _, tableName in ipairs(tableNames) do
		local varTable = _G[tableName]
		if type(varTable) == "table" then
			seen = {}
			duplicatesValues = {}

			local duplicates = checkDuplicateStorageValues(varTable)
			if duplicates then
				logger.warn("Checking {}: Duplicate values found: {}", tableName, table.concat(duplicates, ", "))
			else
				logger.info("Checking {}: No duplicate values found.", tableName)
			end
		else
			logger.warn("{} is not a table. Unable to check for duplicate values.", varTable)
		end

		seen = nil
		duplicatesValues = nil
	end
end

-- Function to reset account sessions based on configuration and authentication type
local function resetAccountSessions()
	if AUTH_TYPE == "session" then
		if configManager.getBoolean(configKeys.RESET_SESSIONS_ON_STARTUP) then
			db.query("TRUNCATE TABLE `account_sessions`")
		else
			db.query("DELETE FROM `account_sessions` WHERE `expires` <= " .. os.time())
		end
	end
end

-- Function to report NPC shop prices that let a player buy an item and sell it back at a profit
local function checkNpcShopPrices()
	for clientId, entry in pairs(NpcPriceChecker or {}) do
		if entry.buy and entry.sell and entry.sell > entry.buy then
			logger.warn("The item {} ({}) can be bought from {} for {} gold and sold to {} for {} gold, letting players profit {} gold per trade.", entry.itemName or "unknown", clientId, entry.buyNpc, entry.buy, entry.sellNpc, entry.sell, entry.sell - entry.buy)
		end
	end
end

local serverInitialization = GlobalEvent("Server Initialization")

function serverInitialization.onStartup()
	logger.debug("Loaded {} npcs and spawned {} monsters", Game.getNpcCount(), Game.getMonsterCount())
	logger.debug("Loaded {} towns with {} houses in total", #Game.getTowns(), #Game.getHouses())

	cleanupDatabase()
	moveExpiredBansToHistory()
	storeTownsInDatabase()
	checkAndLogDuplicateValues({ "Global", "GlobalStorage", "Storage" })
	checkNpcShopPrices()
	updateEventRates()
	HirelingsInit()
	resetAccountSessions()
end

serverInitialization:register()
