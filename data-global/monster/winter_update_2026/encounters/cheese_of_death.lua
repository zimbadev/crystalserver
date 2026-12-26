local mType = Game.createMonsterType("Cheese of Death")
local monster = {}

monster.description = "a cheese of death"
monster.experience = 0
monster.outfit = {
	lookType = 19,
}

monster.health = 1
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 0
monster.speed = 0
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
	canPushItems = false,
	canPushCreatures = false,
	canWalk = false,
	staticAttackChance = 90,
	targetDistance = 1,
	runHealth = 0,
}

-- Encounter actors do not drop ordinary loot.
monster.loot = {}

monster.attacks = {
	{ name = "combat", interval = 2000, chance = 100, type = COMBAT_EARTHDAMAGE, minDamage = -130, maxDamage = -260, radius = 2, effect = CONST_ME_POISONAREA, target = false },
	{ name = "combat", interval = 2000, chance = 30, type = COMBAT_EARTHDAMAGE, minDamage = -90, maxDamage = -190, range = 6, shootEffect = CONST_ANI_POISON, effect = CONST_ME_POISONAREA, target = true },
}

monster.defenses = {
	defense = 0,
	armor = 0,
}

mType:register(monster)
