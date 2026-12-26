local mType = Game.createMonsterType("Omega Cinderflayer")
local monster = {}

monster.description = "an omega cinderflayer"
monster.experience = 45500
monster.outfit = {
	lookType = 1989,
}

monster.raceId = 2887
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

monster.health = 31400
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 6005
monster.speed = 178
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

-- Blood Cinders are granted to the hunter by RedGulletCinders.
monster.loot = {}

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -1550 },
	{ name = "combat", interval = 2000, chance = 26, type = COMBAT_FIREDAMAGE, minDamage = -620, maxDamage = -1300, range = 7, radius = 3, shootEffect = CONST_ANI_FIRE, effect = CONST_ME_FIREAREA, target = true },
	{ name = "combat", interval = 2000, chance = 17, type = COMBAT_FIREDAMAGE, minDamage = -740, maxDamage = -1420, length = 7, spread = 2, effect = CONST_ME_FIREAREA, target = false },
	{ name = "combat", interval = 2000, chance = 22, type = COMBAT_ENERGYDAMAGE, minDamage = -420, maxDamage = -880, range = 7, shootEffect = CONST_ANI_ENERGY, effect = CONST_ME_ENERGYAREA, target = true },
}

monster.defenses = {
	defense = 115,
	armor = 115,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = 6 },
	{ type = COMBAT_EARTHDAMAGE, percent = 4 },
	{ type = COMBAT_FIREDAMAGE, percent = 8 },
	{ type = COMBAT_DEATHDAMAGE, percent = -10 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -9 },
	{ type = COMBAT_HOLYDAMAGE, percent = -8 },
	{ type = COMBAT_ICEDAMAGE, percent = -5 },
}

mType:register(monster)
