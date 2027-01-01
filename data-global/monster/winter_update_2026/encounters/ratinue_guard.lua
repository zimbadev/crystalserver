local mType = Game.createMonsterType("Ratinue Guard")
local monster = {}

monster.description = "a ratinue guard"
monster.experience = 0
monster.outfit = {
	lookType = 305,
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
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -460 },
	{ name = "combat", interval = 2000, chance = 21, type = COMBAT_PHYSICALDAMAGE, minDamage = -125, maxDamage = -280, radius = 1, effect = CONST_ME_HITAREA, target = false },
}

monster.defenses = {
	defense = 40,
	armor = 40,
}

mType:register(monster)
