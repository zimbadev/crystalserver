local mType = Game.createMonsterType("Greedweaver")
local monster = {}

monster.description = "a greedweaver"
monster.experience = 4500
monster.outfit = {
	lookType = 1999,
}

monster.raceId = 2900
monster.Bestiary = {
	class = "Elemental",
	race = BESTY_RACE_ELEMENTAL,
	toKill = 2500,
	FirstUnlock = 100,
	SecondUnlock = 1000,
	CharmsPoints = 50,
	Stars = 4,
	Occurrence = 0,
	Locations = "Ratlantis",
}

monster.health = 4500
monster.maxHealth = monster.health
monster.race = "blood"
monster.corpse = 8136
monster.speed = 185
monster.manaCost = 0

monster.changeTarget = { interval = 4000, chance = 12 }
monster.strategiesTarget = { nearest = 60, damage = 40 }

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
	targetDistance = 4,
	runHealth = 0,
}

monster.loot = {
	{ id = 3035, chance = 100000, minCount = 5, maxCount = 10 }, -- Platinum Coin
	{ id = 3032, chance = 14000 }, -- Small Emerald
	{ id = 9057, chance = 8000 }, -- Small Topaz
	{ id = 3041, chance = 1000 }, -- Blue Gem
	{ id = 3052, chance = 1000 }, -- Life Ring
	{ id = 14247, chance = 500 }, -- Ornate Crossbow
	{ id = 9303, chance = 500 }, -- Leviathan's Amulet
	{ id = 5879, chance = 500 }, -- Spider Silk
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "greed gland", chance = 5000 },
	{ name = "almost a treasure", chance = 5000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -400 },
	{ name = "combat", interval = 2000, chance = 22, type = COMBAT_EARTHDAMAGE, minDamage = -175, maxDamage = -350, range = 7, radius = 2, shootEffect = CONST_ANI_POISON, effect = CONST_ME_POISONAREA, target = true },
	{ name = "combat", interval = 2000, chance = 17, type = COMBAT_HOLYDAMAGE, minDamage = -140, maxDamage = -320, length = 5, spread = 2, effect = CONST_ME_HOLYDAMAGE, target = false },
	{ name = "speed", interval = 2000, chance = 13, speedChange = -260, range = 6, duration = 5500, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 50,
	armor = 50,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = -5 },
	{ type = COMBAT_EARTHDAMAGE, percent = 25 },
	{ type = COMBAT_FIREDAMAGE, percent = 25 },
	{ type = COMBAT_DEATHDAMAGE, percent = -10 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -10 },
	{ type = COMBAT_HOLYDAMAGE, percent = 35 },
	{ type = COMBAT_ICEDAMAGE, percent = -15 },
}

mType:register(monster)
