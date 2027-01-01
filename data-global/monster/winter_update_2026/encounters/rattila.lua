local mType = Game.createMonsterType("Rattila")
local monster = {}

monster.description = "a rattila"
monster.experience = 0
monster.outfit = {
	lookType = 305,
}

monster.health = 50000
monster.maxHealth = monster.health
monster.race = "blood"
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
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -880 },
	{ name = "combat", interval = 2000, chance = 22, type = COMBAT_EARTHDAMAGE, minDamage = -265, maxDamage = -580, length = 5, spread = 2, effect = CONST_ME_POISONAREA, target = false },
	{ name = "combat", interval = 2000, chance = 18, type = COMBAT_PHYSICALDAMAGE, minDamage = -245, maxDamage = -505, range = 6, shootEffect = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, target = true },
}

monster.defenses = {
	defense = 40,
	armor = 40,
}

mType:register(monster)
