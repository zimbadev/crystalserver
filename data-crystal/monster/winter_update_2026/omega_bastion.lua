local mType = Game.createMonsterType("Omega Bastion")
local monster = {}

monster.description = "an omega bastion"
monster.experience = 8400
monster.outfit = {
	lookType = 1989,
}

monster.raceId = 2884
monster.Bestiary = {
	class = "Construct",
	race = BESTY_RACE_CONSTRUCT,
	toKill = 2500,
	FirstUnlock = 100,
	SecondUnlock = 1000,
	CharmsPoints = 50,
	Stars = 4,
	Occurrence = 0,
	Locations = "Onyx Massif",
}

monster.health = 10600
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 6005
monster.speed = 170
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
	targetDistance = 3,
	runHealth = 0,
}

monster.loot = {
	{ id = 3035, chance = 64000, maxCount = 28 }, -- Platinum Coin
	{ id = 3030, chance = 16000, maxCount = 3 }, -- Small Ruby
	{ id = 16126, chance = 10000 }, -- Red Crystal Fragment
	{ id = 16130, chance = 10000 }, -- Magma Clump
	{ id = 16131, chance = 7000 }, -- Blazing Bone
	{ id = 3039, chance = 5000 }, -- Red Gem
	{ id = 763, chance = 2000, maxCount = 5 }, -- Flaming Arrow
	{ id = 3450, chance = 1000, maxCount = 5 }, -- Power Bolt
	{ id = 12600, chance = 1000 }, -- Coal
	{ id = 7365, chance = 1000, maxCount = 5 }, -- Onyx Arrow
	{ id = 817, chance = 1000 }, -- Magma Amulet
	{ id = 826, chance = 1000 }, -- Magma Coat
	{ id = 821, chance = 500 }, -- Magma Legs
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "broken gullet lenses", chance = 4000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -710 },
	{ name = "combat", interval = 2000, chance = 28, type = COMBAT_FIREDAMAGE, minDamage = -290, maxDamage = -620, range = 7, shootEffect = CONST_ANI_FIRE, effect = CONST_ME_FIREAREA, target = true },
	{ name = "combat", interval = 2000, chance = 19, type = COMBAT_ENERGYDAMAGE, minDamage = -235, maxDamage = -490, length = 6, spread = 2, effect = CONST_ME_ENERGYAREA, target = false },
	{ name = "combat", interval = 2000, chance = 16, type = COMBAT_PHYSICALDAMAGE, minDamage = -190, maxDamage = -415, radius = 2, effect = CONST_ME_HITAREA, target = false },
}

monster.defenses = {
	defense = 106,
	armor = 106,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = 5 },
	{ type = COMBAT_EARTHDAMAGE, percent = 4 },
	{ type = COMBAT_FIREDAMAGE, percent = 8 },
	{ type = COMBAT_DEATHDAMAGE, percent = -10 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -9 },
	{ type = COMBAT_HOLYDAMAGE, percent = -8 },
	{ type = COMBAT_ICEDAMAGE, percent = -5 },
}

mType:register(monster)
