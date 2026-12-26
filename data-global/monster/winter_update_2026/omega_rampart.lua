local mType = Game.createMonsterType("Omega Rampart")
local monster = {}

monster.description = "an omega rampart"
monster.experience = 50500
monster.outfit = {
	lookType = 1990,
}

monster.raceId = 2888
monster.Bestiary = {
	class = "Construct",
	race = BESTY_RACE_CONSTRUCT,
	toKill = 5000,
	FirstUnlock = 200,
	SecondUnlock = 2000,
	CharmsPoints = 100,
	Stars = 5,
	Occurrence = 0,
	Locations = "Red Gullet",
}

monster.events = { "RedGulletCinders" }

monster.health = 34500
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 6005
monster.speed = 202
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

-- Blood Cinders are granted to the hunter by RedGulletCinders.
monster.loot = {}

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -1850 },
	{ name = "combat", interval = 2000, chance = 22, type = COMBAT_PHYSICALDAMAGE, minDamage = -790, maxDamage = -1580, length = 6, spread = 2, effect = CONST_ME_HITAREA, target = false },
	{ name = "combat", interval = 2000, chance = 20, type = COMBAT_FIREDAMAGE, minDamage = -665, maxDamage = -1350, radius = 4, effect = CONST_ME_FIREAREA, target = false },
	{ name = "speed", interval = 2000, chance = 16, speedChange = -400, range = 5, duration = 6000, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 107,
	armor = 107,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = 6 },
	{ type = COMBAT_EARTHDAMAGE, percent = 8 },
	{ type = COMBAT_FIREDAMAGE, percent = 18 },
	{ type = COMBAT_DEATHDAMAGE, percent = -4 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -8 },
	{ type = COMBAT_HOLYDAMAGE, percent = -14 },
	{ type = COMBAT_ICEDAMAGE, percent = -7 },
}

mType:register(monster)
