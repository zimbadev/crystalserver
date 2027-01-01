local mType = Game.createMonsterType("Giant Rat")
local monster = {}

monster.description = "a giant rat"
monster.experience = 2700
monster.outfit = {
	lookType = 1993,
}

monster.raceId = 2896
monster.Bestiary = {
	class = "Mammal",
	race = BESTY_RACE_MAMMAL,
	toKill = 2500,
	FirstUnlock = 100,
	SecondUnlock = 1000,
	CharmsPoints = 50,
	Stars = 4,
	Occurrence = 0,
	Locations = "Rattica",
}

monster.health = 3000
monster.maxHealth = monster.health
monster.race = "blood"
monster.corpse = 5964
monster.speed = 125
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
	isPreyable = true,
	illusionable = false,
	canPushItems = true,
	canPushCreatures = true,
	canWalk = true,
	staticAttackChance = 90,
	targetDistance = 1,
	runHealth = 0,
}

monster.loot = {
	{ id = 3035, chance = 100000, minCount = 2, maxCount = 7 }, -- Platinum Coin
	{ id = 3030, chance = 2000, minCount = 2, maxCount = 4 }, -- Small Ruby
	{ id = 3039, chance = 1000 }, -- Red Gem
	{ id = 3318, chance = 1000 }, -- Knight Axe
	{ id = 3370, chance = 1000 }, -- Knight Armor
	{ id = 3598, chance = 100 }, -- Cookie
	{ id = 3607, chance = 1000 }, -- Cheese
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "rat teeth", chance = 2000 },
	{ name = "rat tail", chance = 4000 },
	{ name = "rat family painting", chance = 1000 },
	{ name = "labyrinth voucher", chance = 1000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -320 },
	{ name = "combat", interval = 2000, chance = 18, type = COMBAT_EARTHDAMAGE, minDamage = -70, maxDamage = -170, range = 1, effect = CONST_ME_POISONAREA, target = true },
	{ name = "combat", interval = 2000, chance = 12, type = COMBAT_PHYSICALDAMAGE, minDamage = -80, maxDamage = -160, radius = 1, effect = CONST_ME_HITAREA, target = false },
}

monster.defenses = {
	defense = 30,
	armor = 30,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = -10 },
	{ type = COMBAT_EARTHDAMAGE, percent = -10 },
	{ type = COMBAT_FIREDAMAGE, percent = 0 },
	{ type = COMBAT_DEATHDAMAGE, percent = 25 },
	{ type = COMBAT_ENERGYDAMAGE, percent = 0 },
	{ type = COMBAT_HOLYDAMAGE, percent = 25 },
	{ type = COMBAT_ICEDAMAGE, percent = 25 },
}

mType:register(monster)
