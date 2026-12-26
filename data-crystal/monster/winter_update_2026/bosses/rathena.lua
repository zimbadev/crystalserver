local mType = Game.createMonsterType("Rathena")
local monster = {}

monster.description = "Rathena"
monster.experience = 17500
monster.outfit = {
	lookType = 1997,
}

monster.bosstiary = {
	bossRaceId = 2869,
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
	maxSummons = 3,
	summons = {
		{ name = "Cheese of Death", interval = 10000, chance = 35, count = 1 },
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
	{ name = "rathena's bag", chance = 100000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -850 },
	{ name = "combat", interval = 2000, chance = 25, type = COMBAT_EARTHDAMAGE, minDamage = -250, maxDamage = -535, range = 7, radius = 2, shootEffect = CONST_ANI_POISON, effect = CONST_ME_POISONAREA, target = true },
	{ name = "combat", interval = 2000, chance = 18, type = COMBAT_PHYSICALDAMAGE, minDamage = -290, maxDamage = -590, length = 5, spread = 2, effect = CONST_ME_HITAREA, target = false },
}

monster.defenses = {
	defense = 95,
	armor = 95,
}

mType:register(monster)
