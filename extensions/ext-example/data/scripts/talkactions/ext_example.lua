-- Loaded from extensions/ext-example/data/scripts after the datapack scripts, and
-- again by /reload scripts. ExtExample is registered from C++ (onLuaInit).
local extExample = TalkAction("!extexample")

function extExample.onSay(player, words, param)
	local stats = ExtExample.getStats()
	player:sendTextMessage(MESSAGE_ATTENTION, ("%s | experience=%d tradeRequests=%d"):format(stats.greeting, stats.experience, stats.tradeRequests))
	return true
end

extExample:groupType("normal")
extExample:register()
