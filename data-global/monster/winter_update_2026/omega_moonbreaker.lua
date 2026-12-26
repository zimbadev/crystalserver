local mType = Game.createMonsterType("Omega Moonbreaker")
local monster = {}

monster.description = "an omega moonbreaker"
monster.experience = 48500
monster.outfit = {
	lookType = 1988,
}

monster.raceId = 2886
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

monster.health = 33800
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 6005
monster.speed = 182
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
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -1700 },
	{ name = "combat", interval = 2000, chance = 25, type = COMBAT_ENERGYDAMAGE, minDamage = -700, maxDamage = -1440, length = 7, spread = 2, effect = CONST_ME_ENERGYAREA, target = false },
	{ name = "combat", interval = 2000, chance = 21, type = COMBAT_PHYSICALDAMAGE, minDamage = -620, maxDamage = -1220, radius = 3, effect = CONST_ME_HITAREA, target = false },
	{ name = "combat", interval = 2000, chance = 15, type = COMBAT_FIREDAMAGE, minDamage = -490, maxDamage = -980, range = 7, radius = 2, shootEffect = CONST_ANI_FIRE, effect = CONST_ME_FIREAREA, target = true },
}

monster.defenses = {
	defense = 120,
	armor = 120,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = 8 },
	{ type = COMBAT_EARTHDAMAGE, percent = 4 },
	{ type = COMBAT_FIREDAMAGE, percent = 8 },
	{ type = COMBAT_DEATHDAMAGE, percent = -12 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -4 },
	{ type = COMBAT_HOLYDAMAGE, percent = -6 },
	{ type = COMBAT_ICEDAMAGE, percent = -6 },
}

mType:register(monster)
