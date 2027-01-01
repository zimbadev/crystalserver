local mType = Game.createMonsterType("Greed Elemental")
local monster = {}

monster.description = "a greed elemental"
monster.experience = 3750
monster.outfit = {
	lookType = 1998,
}

monster.raceId = 2899
monster.Bestiary = {
	class = "Elemental",
	race = BESTY_RACE_ELEMENTAL,
	toKill = 2500,
	FirstUnlock = 100,
	SecondUnlock = 1000,
	CharmsPoints = 50,
	Stars = 4,
	Occurrence = 0,
	Locations = "Ratlantis",
}

monster.health = 4250
monster.maxHealth = monster.health
monster.race = "blood"
monster.corpse = 8136
monster.speed = 155
monster.manaCost = 0

monster.changeTarget = { interval = 4000, chance = 12 }
monster.strategiesTarget = { nearest = 60, damage = 40 }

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
	targetDistance = 4,
	runHealth = 0,
}

monster.loot = {
	{ id = 3035, chance = 100000, minCount = 4, maxCount = 9 }, -- Platinum Coin
	{ id = 3030, chance = 11000 }, -- Small Ruby
	{ id = 3039, chance = 4000 }, -- Red Gem
	{ id = 3306, chance = 3000 }, -- Golden Sickle
	{ id = 3284, chance = 1000 }, -- Ice Rapier
	{ id = 3324, chance = 1000 }, -- Skull Staff
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "miasmic pustule", chance = 9000 },
	{ name = "eye of greed", chance = 6000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -360 },
	{ name = "combat", interval = 2000, chance = 25, type = COMBAT_HOLYDAMAGE, minDamage = -140, maxDamage = -350, range = 7, shootEffect = CONST_ANI_HOLY, effect = CONST_ME_HOLYDAMAGE, target = true },
	{ name = "combat", interval = 2000, chance = 16, type = COMBAT_FIREDAMAGE, minDamage = -110, maxDamage = -280, radius = 2, effect = CONST_ME_FIREAREA, target = false },
	{ name = "combat", interval = 2000, chance = 10, type = COMBAT_LIFEDRAIN, minDamage = -70, maxDamage = -170, range = 5, shootEffect = CONST_ANI_DEATH, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 42,
	armor = 42,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = -5 },
	{ type = COMBAT_EARTHDAMAGE, percent = 25 },
	{ type = COMBAT_FIREDAMAGE, percent = 25 },
	{ type = COMBAT_DEATHDAMAGE, percent = -10 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -15 },
	{ type = COMBAT_HOLYDAMAGE, percent = 35 },
	{ type = COMBAT_ICEDAMAGE, percent = -10 },
}

mType:register(monster)
