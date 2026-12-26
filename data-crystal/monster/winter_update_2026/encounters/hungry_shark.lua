local mType = Game.createMonsterType("Hungry Shark")
local monster = {}

monster.description = "a hungry shark"
monster.experience = 0
monster.outfit = {
	lookType = 453,
}

monster.health = 4500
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
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -450 },
	{ name = "combat", interval = 2000, chance = 18, type = COMBAT_PHYSICALDAMAGE, minDamage = -90, maxDamage = -225, length = 3, spread = 2, effect = CONST_ME_HITAREA, target = false },
}

monster.defenses = {
	defense = 40,
	armor = 40,
}

mType:register(monster)
