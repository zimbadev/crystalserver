local mType = Game.createMonsterType("Weapon Rack")
local monster = {}

monster.description = "a weapon rack"
monster.experience = 0
monster.outfit = {
	lookType = 67,
}

monster.health = 30000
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
	hostile = false,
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

monster.attacks = {}

monster.defenses = {
	defense = 0,
	armor = 0,
}

mType:register(monster)
