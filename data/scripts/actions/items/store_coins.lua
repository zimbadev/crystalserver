local storeCoin = Action()

function storeCoin.onUse(player, item, fromPosition, target, toPosition, isHotkey)
	local count = item:getCount()
	player:addTransferableCoins(count)
	GameStore.insertHistory(player:getAccountId(), GameStore.HistoryTypes.HISTORY_TYPE_NONE, "Tibia Coin item used", count, GameStore.CoinType.Transferable)
	sendUpdatedStoreBalances(player:getId())
	player:sendTextMessage(MESSAGE_EVENT_ADVANCE, "You have added " .. count .. " Tibia Coins to your balance. Your total is now " .. player:getTransferableCoins() .. ".")
	player:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
	item:remove()

	logger.warn("[StoreCoinScript - ITEM_STORE_COIN] The player {} used the item to store Tibia Coins.", player:getName())
	return true
end

storeCoin:id(ITEM_STORE_COIN)
storeCoin:register()
