local forceLight = TalkAction("/light")

function forceLight.onSay(player, words, param)
	logCommand(player, words, param)
	local p = param:lower():trimSpace()
	if p == "day" then
		Game.forceDay()
	elseif p == "night" then
		Game.forceNight()
	elseif p == "off" then
		Game.releaseForcedLight()
	else
		player:sendCancelMessage("Usage: /light day|night|off")
		return true
	end
	player:sendTextMessage(MESSAGE_ADMINISTRATOR, "World light: " .. p)
	return true
end

forceLight:separator(" ")
forceLight:groupType("god")
forceLight:register()
