function onUpdateDatabase()
	logger.info("Updating database to version 70 (remove Putrefactory cooldowns written into Targuna storages)")

	-- Targuna only stores small values in 48057 - 48062; timestamps there came from the Putrefactory reservoirs.
	db.query("DELETE FROM `player_storage` WHERE `key` BETWEEN 48057 AND 48062 AND `value` >= 1000000000")
end
