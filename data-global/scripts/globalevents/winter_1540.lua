-- Winter terrain and spawn groups are part of the main Crystal world and its XML files.
if configManager.getString(configKeys.MAP_NAME) == "world" then
	local gullet = Zone("red-gullet")
	gullet:addArea({ x = 34015, y = 32751, z = 7 }, { x = 34128, y = 32831, z = 7 })
	gullet:addArea({ x = 34029, y = 32755, z = 8 }, { x = 34101, y = 32825, z = 8 })
	gullet:addArea({ x = 34030, y = 32760, z = 9 }, { x = 34087, y = 32831, z = 9 })
	gullet:addArea({ x = 34040, y = 32778, z = 10 }, { x = 34088, y = 32832, z = 10 })
end
