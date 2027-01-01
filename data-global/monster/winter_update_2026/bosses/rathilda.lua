local mType = Game.createMonsterType("Rathilda")
local monster = {}

monster.description = "Rathilda"
monster.experience = 17500
monster.outfit = {
	lookType = 1997,
}

monster.bosstiary = {
	bossRaceId = 2867,
	bossRace = RARITY_BANE,
}

monster.health = 50000
monster.maxHealth = monster.health
monster.race = "blood"
monster.corpse = 5964
monster.speed = 190
monster.manaCost = 0

monster.changeTarget = { interval = 4000, chance = 20 }
monster.strategiesTarget = { nearest = 80, damage = 20 }

monster.flags = {
	summonable = false,
	attackable = true,
	hostile = true,
	convinceable = false,
	pushable = false,
	rewardBoss = true,
	isPreyable = false,
	illusionable = false,
	canPushItems = true,
	canPushCreatures = true,
	canWalk = true,
	staticAttackChance = 90,
	targetDistance = 1,
	runHealth = 0,
}

monster.summon = {
	maxSummons = 1,
	summons = {
		{ name = "Filthy The Pet Slime", interval = 10000, chance = 35, count = 1 },
	},
}

monster.loot = {
	{ id = 3035, chance = 100000, minCount = 50, maxCount = 50 }, -- Platinum Coin
	{ id = 237, chance = 100000, minCount = 10, maxCount = 10 }, -- Strong Mana Potion
	{ id = 236, chance = 100000, minCount = 20, maxCount = 20 }, -- Strong Health Potion
	{ id = 3037, chance = 100000 }, -- Yellow Gem
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "rathilda's bag", chance = 100000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -820 },
	{ name = "combat", interval = 2000, chance = 22, type = COMBAT_EARTHDAMAGE, minDamage = -280, maxDamage = -610, radius = 3, effect = CONST_ME_POISONAREA, target = false },
	{ name = "combat", interval = 2000, chance = 19, type = COMBAT_LIFEDRAIN, minDamage = -160, maxDamage = -345, range = 6, shootEffect = CONST_ANI_DEATH, effect = CONST_ME_MAGIC_RED, target = true },
	{ name = "speed", interval = 2000, chance = 11, speedChange = -320, range = 4, duration = 4000, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 95,
	armor = 95,
}

mType:register(monster)
