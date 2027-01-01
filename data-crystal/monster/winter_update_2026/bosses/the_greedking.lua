local mType = Game.createMonsterType("The Greedking")
local monster = {}

monster.description = "The Greedking"
monster.experience = 100000
monster.outfit = {
	lookType = 2001,
}

monster.bosstiary = {
	bossRaceId = 2871,
	bossRace = RARITY_ARCHFOE,
}

monster.health = 75000
monster.maxHealth = monster.health
monster.race = "blood"
monster.corpse = 8136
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
		{ name = "Greed Tentacle", interval = 10000, chance = 35, count = 1 },
	},
}

monster.loot = {
	{ id = 55626, chance = 1000 }, -- Cheesy Luxury Ratmobile Key
	{ id = 55627, chance = 1000 }, -- Cheesy Prestigious Ratmobile Key
	{ id = 55628, chance = 1000 }, -- Cheesy Stylish Ratmobile Key
	{ id = 3043, chance = 100000, minCount = 4, maxCount = 12 }, -- Crystal Coin
	{ id = 9058, chance = 40000, maxCount = 3 }, -- Gold Ingot
	{ id = 3028, chance = 75000, minCount = 3, maxCount = 8 }, -- Small Diamond
	{ id = 3037, chance = 50000, maxCount = 2 }, -- Yellow Gem
	{ id = 239, chance = 50000, minCount = 10, maxCount = 22 }, -- Great Health Potion
	{ id = 238, chance = 60000, minCount = 8, maxCount = 24 }, -- Great Mana Potion
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "brown rat bag", chance = 20000 },
	{ name = "rat dusk bag", chance = 10000 },
	{ name = "rat pearl bag", chance = 5000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -1100 },
	{ name = "combat", interval = 2000, chance = 24, type = COMBAT_HOLYDAMAGE, minDamage = -415, maxDamage = -810, length = 6, spread = 2, effect = CONST_ME_HOLYDAMAGE, target = false },
	{ name = "combat", interval = 2000, chance = 21, type = COMBAT_EARTHDAMAGE, minDamage = -380, maxDamage = -730, range = 7, radius = 3, shootEffect = CONST_ANI_POISON, effect = CONST_ME_POISONAREA, target = true },
	{ name = "combat", interval = 2000, chance = 17, type = COMBAT_LIFEDRAIN, minDamage = -220, maxDamage = -480, range = 7, shootEffect = CONST_ANI_DEATH, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 95,
	armor = 95,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = -12 },
	{ type = COMBAT_EARTHDAMAGE, percent = 15 },
	{ type = COMBAT_FIREDAMAGE, percent = 15 },
	{ type = COMBAT_DEATHDAMAGE, percent = -18 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -18 },
	{ type = COMBAT_HOLYDAMAGE, percent = 0 },
	{ type = COMBAT_ICEDAMAGE, percent = -18 },
}

mType:register(monster)
