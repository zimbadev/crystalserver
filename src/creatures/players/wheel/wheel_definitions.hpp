////////////////////////////////////////////////////////////////////////
// Crystal Server - an opensource roleplaying game
////////////////////////////////////////////////////////////////////////
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
////////////////////////////////////////////////////////////////////////

#pragma once

enum class WheelSlots_t : uint8_t {
	SLOT_GREEN_200 = 1,
	SLOT_GREEN_TOP_150 = 2,
	SLOT_GREEN_TOP_100 = 3,

	SLOT_RED_TOP_100 = 4,
	SLOT_RED_TOP_150 = 5,
	SLOT_RED_200 = 6,

	SLOT_GREEN_BOTTOM_150 = 7,
	SLOT_GREEN_MIDDLE_100 = 8,
	SLOT_GREEN_TOP_75 = 9,

	SLOT_RED_TOP_75 = 10,
	SLOT_RED_MIDDLE_100 = 11,
	SLOT_RED_BOTTOM_150 = 12,

	SLOT_GREEN_BOTTOM_100 = 13,
	SLOT_GREEN_BOTTOM_75 = 14,
	SLOT_GREEN_50 = 15,

	SLOT_RED_50 = 16,
	SLOT_RED_BOTTOM_75 = 17,
	SLOT_RED_BOTTOM_100 = 18,

	SLOT_BLUE_TOP_100 = 19,
	SLOT_BLUE_TOP_75 = 20,
	SLOT_BLUE_50 = 21,

	SLOT_PURPLE_50 = 22,
	SLOT_PURPLE_TOP_75 = 23,
	SLOT_PURPLE_TOP_100 = 24,

	SLOT_BLUE_TOP_150 = 25,
	SLOT_BLUE_MIDDLE_100 = 26,
	SLOT_BLUE_BOTTOM_75 = 27,

	SLOT_PURPLE_BOTTOM_75 = 28,
	SLOT_PURPLE_MIDDLE_100 = 29,
	SLOT_PURPLE_TOP_150 = 30,

	SLOT_BLUE_200 = 31,
	SLOT_BLUE_BOTTOM_150 = 32,
	SLOT_BLUE_BOTTOM_100 = 33,

	SLOT_PURPLE_BOTTOM_100 = 34,
	SLOT_PURPLE_BOTTOM_150 = 35,
	SLOT_PURPLE_200 = 36,
};

// Winter Update 2026: gems are socketed in 8 vessels instead of one per domain
inline constexpr uint8_t WHEEL_GEM_VESSEL_COUNT = 8;
// Supreme gem mods (WheelGemSupremeModifier_t): 114 since the Winter Update 2026, 15.30 clients know the first 94
// (their client rejects a higher id with "Invalid SupremeMod value").
inline constexpr uint8_t WHEEL_GEM_SUPREME_MODIFIER_COUNT = 114;
inline constexpr uint8_t WHEEL_GEM_SUPREME_MODIFIER_COUNT_15_30 = 94;

enum class WheelStageEnum_t {
	NONE = 0,
	ONE = 1,
	TWO = 2,
	THREE = 3,
};

enum class WheelStagePointsEnum_t {
	ONE = 250,
	TWO = 500,
	THREE = 1000
};

enum class WheelStage_t : uint8_t {
	GIFT_OF_LIFE = 0,
	COMBAT_MASTERY = 1,
	BLESSING_OF_THE_GROVE = 2,
	DRAIN_BODY = 3,
	BEAM_MASTERY = 4,
	DIVINE_EMPOWERMENT = 5,
	TWIN_BURST = 6,
	EXECUTIONERS_THROW = 7,
	AVATAR_OF_LIGHT = 8,
	AVATAR_OF_NATURE = 9,
	AVATAR_OF_STEEL = 10,
	AVATAR_OF_STORM = 11,
	DIVINE_GRENADE = 12,
	AVATAR_OF_BALANCE = 13,
	SPIRITUAL_OUTBURST = 14,
	ASCETIC = 15,

	STAGE_COUNT = 16
};

enum class WheelOnThink_t : uint8_t {
	BATTLE_INSTINCT = 0,
	POSITIONAL_TACTICS = 1,
	BALLISTIC_MASTERY = 2,
	COMBAT_MASTERY = 3,
	FOCUS_MASTERY = 4,
	GIFT_OF_LIFE = 5,
	DIVINE_EMPOWERMENT = 6,
	AVATAR_SPELL = 7,
	AVATAR_FORGE = 8,
	SANCTUARY = 9,
	ASCETIC = 10,
	SPIRITUAL_OUTBURST = 11,

	TOTAL_COUNT = 12
};

enum class WheelStat_t : uint8_t {
	HEALTH = 0,
	MANA = 1,
	CAPACITY = 2,
	MITIGATION = 3,
	MELEE = 4,
	DISTANCE = 5,
	MAGIC = 6,
	LIFE_LEECH = 7,
	MANA_LEECH = 8,
	HEALING = 9,
	DAMAGE = 10,
	LIFE_LEECH_CHANCE = 11,
	MANA_LEECH_CHANCE = 12,
	DODGE = 13,
	CRITICAL_DAMAGE = 14,
	FIST = 15,

	TOTAL_COUNT = 16
};

enum class WheelMajor_t : uint8_t {
	MELEE = 0,
	DISTANCE = 1,
	SHIELD = 2,
	MAGIC = 3,
	HOLY_RESISTANCE = 4,
	CRITICAL_DMG = 5,
	PHYSICAL_DMG = 6,
	HOLY_DMG = 7,
	CRITICAL_DMG_2 = 8,
	DEFENSE = 9,
	DAMAGE = 10,

	TOTAL_COUNT = 11
};

enum class WheelInstant_t : uint8_t {
	BATTLE_INSTINCT = 0,
	BATTLE_HEALING = 1,
	POSITIONAL_TACTICS = 2,
	BALLISTIC_MASTERY = 3,
	HEALING_LINK = 4,
	RUNIC_MASTERY = 5,
	FOCUS_MASTERY = 6,
	GUIDING_PRESENCE = 7,
	SANCTUARY = 8,

	INSTANT_COUNT = 9
};

enum class WheelAvatarSkill_t : uint8_t {
	NONE = 0,
	DAMAGE_REDUCTION = 1,
	CRITICAL_CHANCE = 2,
	CRITICAL_DAMAGE = 3,
};

enum class WheelSpellGrade_t : uint8_t {
	NONE = 0,
	REGULAR = 1,
	UPGRADED = 2,
	MAX = 3 // This one is used only on LUA
};

/// CIP SpellDataModification (S 0x60) entry `mod` field.
/// Classic wire is (u16 spellId, u8 mod, u32 value). CIP UI refreshes the spell
/// list on any non-empty packet (`TSpellListDataModel::onSpellDataModificationsApplied`);
/// Crystal emits wheel grades as mod=WHEEL_GRADE with value=WheelSpellGrade_t.
enum class SpellDataModificationMod_t : uint8_t {
	WHEEL_GRADE = 0,
};

enum class WheelSpellBoost_t : uint8_t {
	MANA = 0,
	COOLDOWN = 1,
	GROUP_COOLDOWN = 2,
	SECONDARY_GROUP_COOLDOWN = 3,
	MANA_LEECH = 4,
	MANA_LEECH_CHANCE = 5,
	LIFE_LEECH = 6,
	LIFE_LEECH_CHANCE = 7,
	DAMAGE = 8,
	DAMAGE_REDUCTION = 9,
	HEAL = 10,
	CRITICAL_DAMAGE = 11,
	CRITICAL_CHANCE = 12,
};

struct PlayerWheelMethodsBonusData {
	// Raw value. Example: 1 == 1
	struct Stats {
		int health = 0;
		int mana = 0;
		int capacity = 0;
		int damage = 0;
		int healing = 0;
	};
	// Promotion points from full Revelation Mastery slices, indexed by WheelGemAffinity_t (domain)
	std::array<uint16_t, 4> revelationMasteryPoints = {};

	// Raw value. Example: 1 == 1
	struct Skills {
		int melee = 0;
		int distance = 0;
		int magic = 0;
		int fist = 0;
	};

	// value * 100. Example: 1% == 100
	struct Leech {
		double manaLeech = 0;
		double lifeLeech = 0;
	};

	struct Instant {
		bool battleInstinct = false; // Knight
		bool battleHealing = false; // Knight
		bool positionalTactics = false; // Paladin
		bool ballisticMastery = false; // Paladin
		bool healingLink = false; // Druid
		bool runicMastery = false; // Druid/sorcerer
		bool focusMastery = false; // Sorcerer
		bool guidingPresence = false; // Monk
		bool sanctuary = false; // Monk
	};

	struct Stages {
		int combatMastery = 0; // Knight
		int giftOfLife = 0; // Knight/Paladin/Druid/Sorcerer
		int divineEmpowerment = 0; // Paladin
		int divineGrenade = 0; // Paladin
		int blessingOfTheGrove = 0; // Druid
		int drainBody = 0; // Sorcerer
		int beamMastery = 0; // Sorcerer
		int twinBurst = 0; // Druid
		int executionersThrow = 0; // Knight
		int spiritualOutburst = 0; // Monk
		int ascetic = 0; // Monk
	};

	struct Avatar {
		int light = 0; // Paladin
		int nature = 0; // Druid
		int steel = 0; // Knight
		int storm = 0; // Sorcerer
		int balance = 0; // Monk
	};

	// Initialize structs
	Stats stats;
	Skills skills;
	Leech leech;
	Instant instant;
	Stages stages;
	Avatar avatar;

	float momentum = 0;
	float mitigation = 0;
	std::vector<std::string> spells;
};

/**
 * @brief Slot information struct.
 *
 * This struct stores the order, slot, and points information for a slot.
 */
struct SlotInfo {
	int8_t order; ///< The order of the slot.
	uint8_t slot; ///< The slot index.
	uint16_t points; ///< The points for the slot.
};

namespace WheelSpells {
	struct Increase {
		bool area = false;
		float damage = 0;
		float heal = 0;
		int aditionalTarget = 0;
		int damageReduction = 0;
		int duration = 0;
		float criticalDamage = 0;
		float criticalChance = 0;
		int chainRange = 0; // extra launch and jump range of a chain spell (Winter Update 2026 chain augment)
	};

	struct Decrease {
		int cooldown = 0;
		int manaCost = 0;
		int secondaryGroupCooldown = 0;
	};

	struct Leech {
		int mana = 0;
		int life = 0;
	};

	struct Bonus {
		Leech leech;
		Increase increase;
		Decrease decrease;
	};
}
