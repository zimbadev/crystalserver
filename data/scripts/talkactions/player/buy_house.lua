local buyHouse = TalkAction("!buyhouse")

function buyHouse.onSay(player, words, param)
    if configManager.getBoolean(configKeys.CYCLOPEDIA_HOUSE_AUCTION) then
        player:sendTextMessage(MESSAGE_FAILURE,
                               "This command is disabled. Use the Cyclopedia House Auction to bid on available houses.")
        player:getPosition():sendMagicEffect(CONST_ME_POFF)
        return true
    end

    local housePrice = configManager.getNumber(configKeys.HOUSE_PRICE_PER_SQM)
    if housePrice == -1 then return true end

    if not player:isPremium() then
        player:sendCancelMessage("You need a premium account.")
        player:getPosition():sendMagicEffect(CONST_ME_POFF)
        return true
    end

    local houseBuyLevel = configManager.getNumber(configKeys.HOUSE_BUY_LEVEL)
    if player:getLevel() < houseBuyLevel then
        player:sendCancelMessage("You need to be level " .. houseBuyLevel ..
                                     " to buy a house.")
        player:getPosition():sendMagicEffect(CONST_ME_POFF)
        return true
    end

    local position = player:getPosition()
    position:getNextPosition(player:getDirection())

    local tile = Tile(position)
    local house = tile and tile:getHouse()
    local playerPos = player:getPosition()
    local houseEntry = house and house:getExitPosition()

    if not house or playerPos ~= houseEntry then
        player:sendCancelMessage(
            "You have to be looking at the door of the house you would like to buy.")
        player:getPosition():sendMagicEffect(CONST_ME_POFF)
        return true
    end

    if house:getOwnerGuid() > 0 then
        player:sendCancelMessage("This house already has an owner.")
        player:getPosition():sendMagicEffect(CONST_ME_POFF)
        return true
    end

    local toggleGuildhall = configManager.getBoolean(
                                configKeys.TOGGLE_GUILDHALL_NEED_GUILD)
    if toggleGuildhall then
        if house:isGuildhall() then
            if player:getGuildLevel() ~= GUILDLEVEL_LEADER then
                player:sendCancelMessage(
                    "Only the leader of a guild can buy a guild hall.")
                player:getPosition():sendMagicEffect(CONST_ME_POFF)
                return true
            end
        end
    end

    local maxHousesLimit = configManager.getNumber(configKeys.MAX_HOUSES_LIMIT)
    local playerHouses = Game:getHouseCountByAccount(player:getAccountId())
    if playerHouses >= maxHousesLimit then
        player:sendCancelMessage(
            "You cannot buy more houses. The maximum number of houses you can own is " ..
                maxHousesLimit .. ".")
        player:getPosition():sendMagicEffect(CONST_ME_POFF)
        return true
    end

    if house:hasItemOnTile() then
        player:sendTextMessage(MESSAGE_EVENT_ADVANCE,
                               "You cannot buy this house, as there are items inside it. Please, contact an administrator.")
        return true
    end

    local price = house:getPrice()
    if not player:removeMoneyBank(price) then
        player:sendCancelMessage("You do not have enough money.")
        player:getPosition():sendMagicEffect(CONST_ME_POFF)
        return true
    end
    if not house:setHouseOwner(player:getGuid()) then
        player:setBankBalance(player:getBankBalance() + price)
        player:sendCancelMessage(
            "The house purchase could not be completed. Your money has been refunded.")
        return true
    end

    metrics.addCounter("balance_decrease", price,
                       {player = player:getName(), context = "house_purchase"})

    player:sendTextMessage(MESSAGE_EVENT_ADVANCE,
                           "You have successfully bought this house, be sure to have the money for the rent in the bank.")
    local houseSpells = {
        "House Door List", "House Guest List", "House Kick",
        "House Subowner List"
    }
    local learnedSpells = {}

    for i = 1, #houseSpells do
        local spellName = houseSpells[i]
        if not player:hasLearnedSpell(spellName) then
            player:learnSpell(spellName)
            table.insert(learnedSpells, spellName)
        end
    end

    return true
end

buyHouse:separator(" ")
buyHouse:groupType("normal")
buyHouse:register()
