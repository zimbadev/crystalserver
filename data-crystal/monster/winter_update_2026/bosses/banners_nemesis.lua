local mType = Game.createMonsterType("Banner's Nemesis")
local monster = {}

monster.description = "Banner's Nemesis"
monster.experience = 100000
monster.outfit = {
	lookType = 1992,
}

monster.bosstiary = {
	bossRaceId = 2902,
	bossRace = RARITY_ARCHFOE,
}

monster.health = 160000
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 6005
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
		{ name = "Omega Shade", interval = 10000, chance = 35, count = 1 },
	},
}

monster.events = { "OmegaKnightReward" }

monster.loot = {
	{ id = 3043, chance = 100000, minCount = 18, maxCount = 26 }, -- Crystal Coin
	{ id = 3035, chance = 100000, minCount = 42, maxCount = 96 }, -- Platinum Coin
	{ id = 23375, chance = 67000, minCount = 4, maxCount = 8 }, -- Supreme Health Potion
	{ id = 32625, chance = 50000 }, -- Amber with a Dragonfly
	{ id = 30059, chance = 50000 }, -- Giant Ruby
	{ id = 3038, chance = 50000 }, -- Green Gem
	{ id = 23373, chance = 50000, minCount = 21, maxCount = 40 }, -- Ultimate Mana Potion
	{ id = 23374, chance = 50000, minCount = 11, maxCount = 17 }, -- Ultimate Spirit Potion
	{ id = 7642, chance = 33000, minCount = 30, maxCount = 30 }, -- Great Spirit Potion
	{ id = 3369, chance = 33000 }, -- Warrior Helmet
	{ id = 14112, chance = 17000, minCount = 9, maxCount = 9 }, -- Bar of Gold
	{ id = 9056, chance = 17000 }, -- Black Skull
	{ id = 3041, chance = 17000 }, -- Blue Gem
	{ id = 3391, chance = 17000 }, -- Crusader Helmet
	{ id = 39040, chance = 17000 }, -- Fiery Tear
	{ id = 238, chance = 17000, minCount = 25, maxCount = 25 }, -- Great Mana Potion
	{ id = 821, chance = 17000 }, -- Magma Legs
	{ id = 5887, chance = 17000 }, -- Piece of Royal Steel
	{ id = 237, chance = 17000, minCount = 18, maxCount = 18 }, -- Strong Mana Potion
	{ id = 7643, chance = 17000, minCount = 16, maxCount = 16 }, -- Ultimate Health Potion
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	-- Crystal has one tier. Use a 1% roll until encounter difficulties are available.
	{ name = "blueprint for an omega knight helmet", chance = 1000 },
	{ name = "piece of corrupted moonstone", chance = 100000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -1650 },
	{ name = "combat", interval = 2000, chance = 24, type = COMBAT_FIREDAMAGE, minDamage = -640, maxDamage = -1320, range = 7, radius = 3, shootEffect = CONST_ANI_FIRE, effect = CONST_ME_FIREAREA, target = true },
	{ name = "combat", interval = 2000, chance = 21, type = COMBAT_PHYSICALDAMAGE, minDamage = -810, maxDamage = -1560, radius = 3, effect = CONST_ME_HITAREA, target = false },
	{ name = "combat", interval = 2000, chance = 16, type = COMBAT_FIREDAMAGE, minDamage = -610, maxDamage = -1280, length = 7, spread = 2, effect = CONST_ME_FIREAREA, target = false },
	{ name = "combat", interval = 2000, chance = 14, type = COMBAT_ENERGYDAMAGE, minDamage = -335, maxDamage = -770, range = 6, shootEffect = CONST_ANI_ENERGY, effect = CONST_ME_ENERGYAREA, target = true },
}

monster.defenses = {
	defense = 95,
	armor = 95,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = 0 },
	{ type = COMBAT_EARTHDAMAGE, percent = 40 },
}

mType:register(monster)
