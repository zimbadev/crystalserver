local mType = Game.createMonsterType("Hoarder Rat")
local monster = {}

monster.description = "a hoarder rat"
monster.experience = 4400
monster.outfit = {
	lookType = 1995,
}

monster.raceId = 2898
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

monster.health = 4000
monster.maxHealth = monster.health
monster.race = "blood"
monster.corpse = 5964
monster.speed = 115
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
	{ id = 53778, chance = 4000 }, -- Catnip
	{ id = 3035, chance = 100000, minCount = 5, maxCount = 9 }, -- Platinum Coin
	{ id = 6299, chance = 2000 }, -- Death Ring
	{ id = 3049, chance = 2000 }, -- Stealth Ring
	{ id = 3050, chance = 1000 }, -- Power Ring
	{ id = 16096, chance = 1000 }, -- Wand of Defiance
	{ id = 8073, chance = 500 }, -- Spellbook of Warding
	{ id = 3053, chance = 500 }, -- Time Ring
	{ id = 23529, chance = 500 }, -- Ring of Blue Plasma
	{ id = 23531, chance = 500 }, -- Ring of Green Plasma
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "rat teeth", chance = 6000 },
	{ name = "rat ears", chance = 5000 },
	{ name = "hoarder claw", chance = 2000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -430 },
	{ name = "combat", interval = 2000, chance = 22, type = COMBAT_PHYSICALDAMAGE, minDamage = -165, maxDamage = -340, length = 4, spread = 2, effect = CONST_ME_HITAREA, target = false },
	{ name = "combat", interval = 2000, chance = 14, type = COMBAT_EARTHDAMAGE, minDamage = -110, maxDamage = -270, radius = 2, effect = CONST_ME_POISONAREA, target = false },
}

monster.defenses = {
	defense = 35,
	armor = 35,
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
