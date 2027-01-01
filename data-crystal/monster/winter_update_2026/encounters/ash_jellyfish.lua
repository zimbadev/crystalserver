local mType = Game.createMonsterType("Ash Jellyfish")
local monster = {}

monster.description = "an ash jellyfish"
monster.experience = 0
monster.outfit = {
	lookType = 452,
}

monster.health = 5250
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
	{ name = "combat", interval = 2000, chance = 27, type = COMBAT_ENERGYDAMAGE, minDamage = -160, maxDamage = -370, radius = 2, effect = CONST_ME_ENERGYAREA, target = false },
	{ name = "speed", interval = 2000, chance = 18, speedChange = -240, range = 4, duration = 4500, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 40,
	armor = 40,
}

mType:register(monster)
