local mType = Game.createMonsterType("Ratasha")
local monster = {}

monster.description = "Ratasha"
monster.experience = 17500
monster.outfit = {
	lookType = 1997,
}

monster.bosstiary = {
	bossRaceId = 2868,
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
	maxSummons = 4,
	summons = {
		{ name = "Ratinue Guard", interval = 8000, chance = 45, count = 1 },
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
	{ name = "ratasha's bag", chance = 100000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -770 },
	{ name = "combat", interval = 2000, chance = 23, type = COMBAT_EARTHDAMAGE, minDamage = -270, maxDamage = -565, range = 7, shootEffect = CONST_ANI_POISON, effect = CONST_ME_POISONAREA, target = true },
	{ name = "combat", interval = 2000, chance = 17, type = COMBAT_PHYSICALDAMAGE, minDamage = -185, maxDamage = -400, radius = 2, effect = CONST_ME_HITAREA, target = false },
}

monster.defenses = {
	defense = 95,
	armor = 95,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = -15 },
	{ type = COMBAT_EARTHDAMAGE, percent = -15 },
	{ type = COMBAT_FIREDAMAGE, percent = 0 },
	{ type = COMBAT_DEATHDAMAGE, percent = -15 },
	{ type = COMBAT_ENERGYDAMAGE, percent = 0 },
	{ type = COMBAT_HOLYDAMAGE, percent = 0 },
	{ type = COMBAT_ICEDAMAGE, percent = 15 },
}

mType:register(monster)
