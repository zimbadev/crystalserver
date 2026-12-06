local setTime = TalkAction("/settime")

function setTime.onSay(player, words, param)
	logCommand(player, words, param)

	local hourText, minuteText = param:trimSpace():match("^(%d+):?(%d*)$")
	if not hourText then
		player:sendCancelMessage("Usage: /settime hour[:minute]  (ex: /settime 8:00)")
		return true
	end

	local hour = tonumber(hourText)
	local minute = tonumber(minuteText) or 0
	if hour > 23 or minute > 59 then
		player:sendCancelMessage("Invalid time. Hour 0-23, minute 0-59.")
		return true
	end

	Game.setWorldTime(hour, minute)
	player:sendTextMessage(MESSAGE_ADMINISTRATOR, string.format("World time set to %02d:%02d.", hour, minute))
	return true
end

setTime:separator(" ")
setTime:groupType("god")
setTime:register()
