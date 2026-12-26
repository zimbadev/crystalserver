local mType = Game.createMonsterType("Cinder Leech")
local monster = {}

monster.description = "a cinder leech"
monster.experience = 0
monster.outfit = {
	lookType = 19,
}

monster.health = 7500
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 0
monster.speed = 155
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
	isPreyable = false,
	illusionable = false,
	canPushItems = true,
	canPushCreatures = true,
	canWalk = true,
	staticAttackChance = 90,
	targetDistance = 1,
	runHealth = 0,
}

-- Encounter actors do not drop ordinary loot.
monster.loot = {}

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -540 },
	{ name = "combat", interval = 2000, chance = 28, type = COMBAT_LIFEDRAIN, minDamage = -150, maxDamage = -320, range = 4, shootEffect = CONST_ANI_DEATH, effect = CONST_ME_MAGIC_RED, target = true },
	{ name = "combat", interval = 2000, chance = 16, type = COMBAT_FIREDAMAGE, minDamage = -155, maxDamage = -335, radius = 1, effect = CONST_ME_FIREAREA, target = false },
}

monster.defenses = {
	defense = 40,
	armor = 40,
}

mType:register(monster)
