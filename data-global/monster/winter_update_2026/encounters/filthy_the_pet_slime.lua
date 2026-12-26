local mType = Game.createMonsterType("Filthy The Pet Slime")
local monster = {}

monster.description = "a filthy the pet slime"
monster.experience = 0
monster.outfit = {
	lookType = 19,
}

monster.health = 20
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
	{ name = "speed", interval = 2000, chance = 65, speedChange = -750, range = 5, duration = 3000, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 0,
	armor = 0,
}

mType:register(monster)
