local mType = Game.createMonsterType("Greater Greed")
local monster = {}

monster.description = "a greater greed"
monster.experience = 6250
monster.outfit = {
	lookType = 2000,
}

monster.raceId = 2901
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

monster.health = 5500
monster.maxHealth = monster.health
monster.race = "blood"
monster.corpse = 8136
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
	{ id = 3035, chance = 100000, minCount = 2, maxCount = 11 }, -- Platinum Coin
	{ id = 3029, chance = 11000 }, -- Small Sapphire
	{ id = 3028, chance = 7000 }, -- Small Diamond
	{ id = 16118, chance = 3000 }, -- Glacial Rod
	{ id = 815, chance = 2000 }, -- Glacier Amulet
	{ id = 32769, chance = 1000 }, -- White Gem
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "virulent pustule", chance = 9000 },
	{ name = "condensed greed", chance = 2000 },
	{ name = "pact of greed", chance = 1000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -530 },
	{ name = "combat", interval = 2000, chance = 21, type = COMBAT_FIREDAMAGE, minDamage = -240, maxDamage = -450, length = 6, spread = 2, effect = CONST_ME_FIREAREA, target = false },
	{ name = "combat", interval = 2000, chance = 17, type = COMBAT_HOLYDAMAGE, minDamage = -190, maxDamage = -390, radius = 3, effect = CONST_ME_HOLYDAMAGE, target = false },
	{ name = "combat", interval = 2000, chance = 14, type = COMBAT_LIFEDRAIN, minDamage = -125, maxDamage = -265, range = 6, shootEffect = CONST_ANI_DEATH, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 60,
	armor = 60,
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
