local mType = Game.createMonsterType("Omega Battler")
local monster = {}

monster.description = "an omega battler"
monster.experience = 9000
monster.outfit = {
	lookType = 1990,
}

monster.raceId = 2885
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

monster.health = 11200
monster.maxHealth = monster.health
monster.race = "energy"
monster.corpse = 6005
monster.speed = 195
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
	{ id = 3035, chance = 81000, maxCount = 27 }, -- Platinum Coin
	{ id = 3030, chance = 14000, maxCount = 3 }, -- Small Ruby
	{ id = 16130, chance = 13000 }, -- Magma Clump
	{ id = 16126, chance = 9000 }, -- Red Crystal Fragment
	{ id = 16131, chance = 5000 }, -- Blazing Bone
	{ id = 3071, chance = 3000 }, -- Wand of Inferno
	{ id = 16115, chance = 2000 }, -- Wand of Everblazing
	{ id = 12600, chance = 1000 }, -- Coal
	{ id = 3124, chance = 1000 }, -- Burnt Scroll
	{ id = 826, chance = 1000 }, -- Magma Coat
}

-- Enable new drops only after the installed item catalog provides their IDs.
for _, drop in ipairs({
	{ name = "gullet moonstone splinter", chance = 4000 },
}) do
	local id = ItemType(drop.name):getId()
	if id > 0 then
		drop.id, drop.name = id, nil
		table.insert(monster.loot, drop)
	end
end

monster.attacks = {
	{ name = "melee", interval = 2000, chance = 100, minDamage = 0, maxDamage = -850 },
	{ name = "combat", interval = 2000, chance = 22, type = COMBAT_PHYSICALDAMAGE, minDamage = -310, maxDamage = -665, length = 5, spread = 2, effect = CONST_ME_HITAREA, target = false },
	{ name = "combat", interval = 2000, chance = 18, type = COMBAT_FIREDAMAGE, minDamage = -275, maxDamage = -550, radius = 3, effect = CONST_ME_FIREAREA, target = false },
	{ name = "speed", interval = 2000, chance = 10, speedChange = -310, range = 4, duration = 4500, effect = CONST_ME_MAGIC_RED, target = true },
}

monster.defenses = {
	defense = 110,
	armor = 110,
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = 3 },
	{ type = COMBAT_EARTHDAMAGE, percent = 10 },
	{ type = COMBAT_FIREDAMAGE, percent = 18 },
	{ type = COMBAT_DEATHDAMAGE, percent = -4 },
	{ type = COMBAT_ENERGYDAMAGE, percent = -8 },
	{ type = COMBAT_HOLYDAMAGE, percent = -14 },
	{ type = COMBAT_ICEDAMAGE, percent = -7 },
}

mType:register(monster)
