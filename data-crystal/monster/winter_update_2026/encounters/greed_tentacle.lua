local mType = Game.createMonsterType("Greed Tentacle")
local monster = {}

monster.description = "a greed tentacle"
monster.experience = 0
monster.outfit = {
	lookType = 293,
}

monster.health = 5000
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
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -420 },
	{ name = "combat", interval = 2000, chance = 21, type = COMBAT_LIFEDRAIN, minDamage = -120, maxDamage = -275, range = 5, shootEffect = CONST_ANI_DEATH, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 40,
	armor = 40,
}

mType:register(monster)
