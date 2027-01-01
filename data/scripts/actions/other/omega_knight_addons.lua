local action = Action()
local addons = { [55776] = 1, [55775] = 2 }

function action.onUse(player, item)
	local addon = addons[item:getId()]
	local look = player:getSex() == PLAYERSEX_MALE and 2026 or 2027
	if not player:isPremium() then
		player:sendCancelMessage("You need a premium account.")
	elseif not player:hasOutfit(look, 0) then
		player:sendCancelMessage("Unlock the Omega Knight outfit first.")
	elseif player:hasOutfit(look, addon) then
		player:sendCancelMessage("You already own this addon.")
	elseif item:remove(1) then
		player:addOutfitAddon(2026, addon)
		player:addOutfitAddon(2027, addon)
		player:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
	end
	return true
end

action:id(55776, 55775)
action:register()
