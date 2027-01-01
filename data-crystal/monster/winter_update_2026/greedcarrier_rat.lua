local mType = Game.createMonsterType("Greedcarrier Rat")
local monster = {}

monster.description = "a greedcarrier rat"
monster.experience = 3300
monster.outfit = {
	lookType = 1994,
}

monster.raceId = 2897
monster.Bestiary = {
	class = "Mammal",
	race = BESTY_RACE_MAMMAL,
	toKill = 2500,
	FirstUnlock = 100,
	SecondUnlock = 1000,
	CharmsPoints = 50,
	Stars = 4,
	Occurrence = 0,
	Locations = "Rattica",
}

monster.health = 3300
monster.maxHealth = monster.health
monster.race = "blood"
monster.corpse = 5964
monster.speed = 130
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
	targetDistance = 3,
	runHealth = 0,
}

monster.loot = {
	{ id = 3035, chance = 100000, minCount = 4, maxCount = 7 }, -- Platinum Coin
	{ id = 3033, chance = 2000, minCount = 2, maxCount = 4 }, -- Small Amethyst
	{ id = 3369, chance = 500 }, -- Warrior Helmet
	{ id = 9058, chance = 1000 }, -- Gold Ingot
	{ id = 14042, chance = 500 }, -- Warrior's Shield
	{ id = 14040, chance = 100 }, -- Warrior's Axe
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "rat teeth", chance = 6000 },
	{ name = "rat ears", chance = 4000 },
	{ name = "rat tail", chance = 1000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -350 },
	{ name = "combat", interval = 2000, chance = 24, type = COMBAT_EARTHDAMAGE, minDamage = -135, maxDamage = -285, range = 6, shootEffect = CONST_ANI_POISON, effect = CONST_ME_POISONAREA, target = true },
	{ name = "combat", interval = 2000, chance = 14, type = COMBAT_DEATHDAMAGE, minDamage = -95, maxDamage = -230, radius = 2, effect = CONST_ME_MORTAREA, target = false },
}

monster.defenses = {
	defense = 35,
	armor = 35,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = -10 },
	{ type = COMBAT_EARTHDAMAGE, percent = -10 },
	{ type = COMBAT_FIREDAMAGE, percent = 0 },
	{ type = COMBAT_DEATHDAMAGE, percent = 25 },
	{ type = COMBAT_ENERGYDAMAGE, percent = 0 },
	{ type = COMBAT_HOLYDAMAGE, percent = 25 },
	{ type = COMBAT_ICEDAMAGE, percent = 25 },
}

mType:register(monster)
