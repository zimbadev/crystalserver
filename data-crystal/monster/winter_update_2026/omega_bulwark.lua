local mType = Game.createMonsterType("Omega Bulwark")
local monster = {}

monster.description = "an omega bulwark"
monster.experience = 8600
monster.outfit = {
	lookType = 1988,
}

monster.raceId = 2883
monster.Bestiary = {
	class = "Construct",
	race = BESTY_RACE_CONSTRUCT,
	toKill = 2500,
	FirstUnlock = 100,
	SecondUnlock = 1000,
	CharmsPoints = 50,
	Stars = 4,
	Occurrence = 0,
	Locations = "Onyx Massif",
}

monster.health = 11400
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 6005
monster.speed = 170
monster.manaCost = 0

monster.changeTarget = { interval = 4000, chance = 12 }
monster.strategiesTarget = { nearest = 80, damage = 20 }

monster.flags = {
	summonable = false,
	attackable = true,
	hostile = true,
	convinceable = false,
	pushable = false,
	rewardBoss = false,
	isPreyable = true,
	illusionable = false,
	canPushItems = true,
	canPushCreatures = true,
	canWalk = true,
	staticAttackChance = 90,
	targetDistance = 1,
	runHealth = 0,
}

monster.loot = {
	{ id = 3035, chance = 100000, maxCount = 17 }, -- Platinum Coin
	{ id = 3030, chance = 13000, maxCount = 3 }, -- Small Ruby
	{ id = 16130, chance = 13000 }, -- Magma Clump
	{ id = 16126, chance = 10000 }, -- Red Crystal Fragment
	{ id = 16131, chance = 5000 }, -- Blazing Bone
	{ id = 8896, chance = 3000 }, -- Slightly Rusted Armor
	{ id = 3280, chance = 3000 }, -- Fire Sword
	{ id = 3320, chance = 2000 }, -- Fire Axe
	{ id = 3429, chance = 1000 }, -- Black Shield
	{ id = 12600, chance = 1000 }, -- Coal
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "piece of red gullet metal", chance = 7000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -790 },
	{ name = "combat", interval = 2000, chance = 21, type = COMBAT_ENERGYDAMAGE, minDamage = -310, maxDamage = -635, radius = 3, effect = CONST_ME_ENERGYAREA, target = false },
	{ name = "combat", interval = 2000, chance = 19, type = COMBAT_FIREDAMAGE, minDamage = -260, maxDamage = -575, length = 5, spread = 2, effect = CONST_ME_FIREAREA, target = false },
	{ name = "combat", interval = 2000, chance = 13, type = COMBAT_PHYSICALDAMAGE, minDamage = -215, maxDamage = -430, range = 6, shootEffect = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, target = true },
}

monster.defenses = {
	defense = 108,
	armor = 108,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = 5 },
	{ type = COMBAT_EARTHDAMAGE, percent = 4 },
	{ type = COMBAT_FIREDAMAGE, percent = 8 },
	{ type = COMBAT_DEATHDAMAGE, percent = -12 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -4 },
	{ type = COMBAT_HOLYDAMAGE, percent = -6 },
	{ type = COMBAT_ICEDAMAGE, percent = -6 },
}

mType:register(monster)
