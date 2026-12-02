local mType = Game.createMonsterType("Undead Jester")
local monster = {}

monster.description = "an undead jester"
monster.experience = 5
monster.outfit = {
	lookType = 273,
	lookHead = 0,
	lookBody = 0,
	lookLegs = 114,
	lookFeet = 0,
	lookAddons = 3,
	lookMount = 0,
}

monster.raceId = 388
monster.Bestiary = {
	class = "Undead",
	race = BESTY_RACE_UNDEAD,
	toKill = 5,
	FirstUnlock = 2,
	SecondUnlock = 3,
	CharmsPoints = 50,
	Stars = 1,
	Occurrence = 3,
	Locations = "Ab'Dendriel, Ankrahmun, Carlin, Darashia, Edron, Kazordoon, Liberty Bay, \z
		Port Hope, Svargrond, Thais and Yalahar.",
}

monster.health = 355
monster.maxHealth = 355
monster.race = "blood"
monster.corpse = 18241
monster.speed = 210
monster.manaCost = 0

monster.changeTarget = {
	interval = 2000,
	chance = 7,
}

monster.strategiesTarget = {
	nearest = 100,
}

monster.flags = {
	summonable = false,
	attackable = true,
	hostile = true,
	convinceable = false,
	pushable = false,
	rewardBoss = false,
	illusionable = false,
	canPushItems = true,
	canPushCreatures = true,
	staticAttackChance = 90,
	targetDistance = 4,
	runHealth = 135,
	healthHidden = false,
	isBlockable = false,
	canWalkOnEnergy = false,
	canWalkOnFire = false,
	canWalkOnPoison = false,
}

monster.light = {
	level = 0,
	color = 0,
}

monster.summon = {
	maxSummons = 4,
	summons = {
		{ name = "Cave Rat", chance = 18, interval = 1000, count = 4, effect = CONST_ME_SOUND_RED },
	},
}

monster.voices = {
	interval = 2000,
	chance = 5,
	{ text = "Who's bad?", yell = false },
	{ text = "I have a cunning plan!", yell = false },
	{ text = "Resistance is futile! You will be amused!", yell = false },
	{ text = "Pull my finger!", yell = false },
	{ text = "Why did the chicken cross the road? TO KILL YOU!!!", yell = false },
	{ text = "I will teach you all to mock me!", yell = false },
	{ text = "He who laughs last, Laughs best!", yell = false },
	{ text = "Th-Th-Th-That's all, folks!", yell = false },
	{ text = "A zathroth priest, a druid and a paladin walk into a bar ...", yell = false },
	{ text = "Ha Ha!", yell = false },
	{ text = "Doh!", yell = false },
	{ text = "Zathroth made me do it!", yell = false },
	{ text = "And now for something completely different!", yell = false },
	{ text = "You think this is funny now?", yell = false },
	{ text = "Are we having fun yet?", yell = false },
	{ text = "Did I do that?", yell = false },
}

monster.loot = {
	{ id = 3578, chance = 56000 }, -- fish
	{ id = 8853, chance = 39000 }, -- suspicious surprise bag
	{ name = "stone skin amulet", chance = 4700 },
	{ name = "yellow piece of cloth", chance = 2100 },
	{ name = "blue piece of cloth", chance = 1800 },
	{ name = "green perch", chance = 1800 },
	{ name = "white piece of cloth", chance = 1200 },
	{ name = "rainbow trout", chance = 590 },
	{ name = "green piece of cloth", chance = 300 },
	{ name = "brown piece of cloth", chance = 300 },
	{ name = "marlin", chance = 300 },
	{ name = "red piece of cloth", chance = 460 },
	{ name = "head of a jester doll", chance = 300 },
	{ name = "torso of a jester doll", chance = 590 },
	{ id = 8781, chance = 3600 }, -- part of a jester doll
	{ id = 8782, chance = 3600 }, -- part of a jester doll
	{ id = 8783, chance = 3600 }, -- part of a jester doll
	{ id = 8784, chance = 3600 }, -- part of a jester doll
}

monster.attacks = {
	{ name = "melee", type = COMBAT_PHYSICALDAMAGE, interval = 2000, minDamage = 0, maxDamage = -3 },
	{ name = "drunk", interval = 2000, chance = 14, range = 7, shootEffect = CONST_ANI_CAKE, effect = CONST_ME_CAKE, target = true, duration = 20000 },
	{ name = "speed", interval = 2000, chance = 15, speedChange = -800, length = 4, spread = 3, effect = CONST_ME_GIFT_WRAPS, target = false, duration = 30000 },
}

monster.defenses = {
	defense = 11,
	armor = 7,
	{ name = "combat", type = COMBAT_HEALING, chance = 16, interval = 2000, minDamage = 5, maxDamage = 25, effect = CONST_ME_GIFT_WRAPS, target = false },
	{ name = "invisible", interval = 2000, chance = 12, effect = CONST_ME_MORTAREA },
}

monster.elements = {
	{ type = COMBAT_PHYSICALDAMAGE, percent = 0 },
	{ type = COMBAT_ENERGYDAMAGE, percent = 10 },
	{ type = COMBAT_EARTHDAMAGE, percent = 100 },
	{ type = COMBAT_FIREDAMAGE, percent = 20 },
	{ type = COMBAT_LIFEDRAINDAMAGE, percent = 100 },
	{ type = COMBAT_MANADRAIN, percent = 0 },
	{ type = COMBAT_DROWNDAMAGE, percent = 0 },
	{ type = COMBAT_ICEDAMAGE, percent = 30 },
	{ type = COMBAT_HOLYDAMAGE, percent = -20 },
	{ type = COMBAT_DEATHDAMAGE, percent = 100 },
}

monster.immunities = {
	{ type = "paralyze", condition = true },
	{ type = "invisible", condition = true },
}

mType:register(monster)
