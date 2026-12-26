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

#include "creatures/players/wheel/player_wheel.hpp"

#include "map/spectators.hpp"
#include "creatures/monsters/monster.hpp"
#include "config/configmanager.hpp"
#include "creatures/combat/condition.hpp"
#include "creatures/combat/spells.hpp"
#include "creatures/players/player.hpp"
#include "creatures/players/vocations/vocation.hpp"
#include "creatures/players/wheel/wheel_gems.hpp"
#include "enums/player_wheel.hpp"
#include "game/game.hpp"
#include "io/io_wheel.hpp"
#include "kv/kv.hpp"
#include "kv/kv_definitions.hpp"
#include "server/network/message/networkmessage.hpp"
#include "server/network/protocol/protocolgame.hpp"
#include "utils/tools.hpp"

#include <cmath>

static PlayerWheelGem emptyGem = {};

const std::array<int32_t, COMBAT_COUNT> m_resistance = { 0 };

const static std::vector<WheelGemBasicModifier_t> wheelGemBasicSlot1Allowed = {
	WheelGemBasicModifier_t::General_FireResistance,
	WheelGemBasicModifier_t::General_IceResistance,
	WheelGemBasicModifier_t::General_EnergyResistance,
	WheelGemBasicModifier_t::General_EarthResistance,
	WheelGemBasicModifier_t::General_MitigationMultiplier,
	WheelGemBasicModifier_t::Vocation_Health,
	WheelGemBasicModifier_t::Vocation_Mana,
	WheelGemBasicModifier_t::Vocation_Capacity,
	WheelGemBasicModifier_t::Vocation_Health_FireResistance,
	WheelGemBasicModifier_t::Vocation_Health_IceResistance,
	WheelGemBasicModifier_t::Vocation_Health_EnergyResistance,
	WheelGemBasicModifier_t::Vocation_Health_EarthResistance,
	WheelGemBasicModifier_t::Vocation_Mana_FireResistance,
	WheelGemBasicModifier_t::Vocation_Mana_EnergyResistance,
	WheelGemBasicModifier_t::Vocation_Mana_Earth_Resistance,
	WheelGemBasicModifier_t::Vocation_Mana_Ice_Resistance,
	WheelGemBasicModifier_t::Vocation_Capacity_FireResistance,
	WheelGemBasicModifier_t::Vocation_Capacity_EnergyResistance,
	WheelGemBasicModifier_t::Vocation_Capacity_EarthResistance,
	WheelGemBasicModifier_t::Vocation_Capacity_IceResistance,
};

const static std::vector<WheelGemBasicModifier_t> wheelGemBasicSlot2Allowed = {
	WheelGemBasicModifier_t::General_FireResistance,
	WheelGemBasicModifier_t::General_IceResistance,
	WheelGemBasicModifier_t::General_EnergyResistance,
	WheelGemBasicModifier_t::General_EarthResistance,
	WheelGemBasicModifier_t::General_PhysicalResistance,
	WheelGemBasicModifier_t::General_HolyResistance,
	WheelGemBasicModifier_t::General_HolyResistance_DeathWeakness,
	WheelGemBasicModifier_t::General_DeathResistance_HolyWeakness,
	WheelGemBasicModifier_t::General_FireResistance_EarthResistance,
	WheelGemBasicModifier_t::General_FireResistance_IceResistance,
	WheelGemBasicModifier_t::General_FireResistance_EnergyResistance,
	WheelGemBasicModifier_t::General_EarthResistance_IceResistance,
	WheelGemBasicModifier_t::General_EarthResistance_EnergyResistance,
	WheelGemBasicModifier_t::General_IceResistance_EnergyResistance,
	WheelGemBasicModifier_t::General_FireResistance_EarthWeakness,
	WheelGemBasicModifier_t::General_FireResistance_IceWeakness,
	WheelGemBasicModifier_t::General_FireResistance_EnergyWeakness,
	WheelGemBasicModifier_t::General_EarthResistance_FireWeakness,
	WheelGemBasicModifier_t::General_EarthResistance_IceWeakness,
	WheelGemBasicModifier_t::General_EarthResistance_EnergyWeakness,
	WheelGemBasicModifier_t::General_IceResistance_EarthWeakness,
	WheelGemBasicModifier_t::General_IceResistance_FireWeakness,
	WheelGemBasicModifier_t::General_IceResistance_EnergyWeakness,
	WheelGemBasicModifier_t::General_EnergyResistance_EarthWeakness,
	WheelGemBasicModifier_t::General_EnergyResistance_IceWeakness,
	WheelGemBasicModifier_t::General_EnergyResistance_FireWeakness,
	WheelGemBasicModifier_t::General_ManaDrainResistance,
	WheelGemBasicModifier_t::General_LifeDrainResistance,
	WheelGemBasicModifier_t::General_ManaDrainResistance_LifeDrainResistance,
	WheelGemBasicModifier_t::General_MitigationMultiplier,
};

const static std::vector<WheelGemBasicModifier_t> modsBasicPosition = {
	WheelGemBasicModifier_t::General_PhysicalResistance,
	WheelGemBasicModifier_t::General_HolyResistance,
	WheelGemBasicModifier_t::General_DeathResistance,
	WheelGemBasicModifier_t::General_FireResistance,
	WheelGemBasicModifier_t::General_EarthResistance,
	WheelGemBasicModifier_t::General_IceResistance,
	WheelGemBasicModifier_t::General_EnergyResistance,

	WheelGemBasicModifier_t::General_HolyResistance_DeathWeakness,
	WheelGemBasicModifier_t::General_DeathResistance_HolyWeakness,
	WheelGemBasicModifier_t::General_FireResistance_EarthResistance,
	WheelGemBasicModifier_t::General_FireResistance_IceResistance,
	WheelGemBasicModifier_t::General_FireResistance_EnergyResistance,
	WheelGemBasicModifier_t::General_EarthResistance_IceResistance,
	WheelGemBasicModifier_t::General_EarthResistance_EnergyResistance,
	WheelGemBasicModifier_t::General_IceResistance_EnergyResistance,

	WheelGemBasicModifier_t::General_FireResistance_EarthWeakness,
	WheelGemBasicModifier_t::General_FireResistance_IceWeakness,
	WheelGemBasicModifier_t::General_FireResistance_EnergyWeakness,
	WheelGemBasicModifier_t::General_EarthResistance_FireWeakness,
	WheelGemBasicModifier_t::General_EarthResistance_IceWeakness,
	WheelGemBasicModifier_t::General_EarthResistance_EnergyWeakness,
	WheelGemBasicModifier_t::General_IceResistance_EarthWeakness,
	WheelGemBasicModifier_t::General_IceResistance_FireWeakness,
	WheelGemBasicModifier_t::General_IceResistance_EnergyWeakness,
	WheelGemBasicModifier_t::General_EnergyResistance_EarthWeakness,
	WheelGemBasicModifier_t::General_EnergyResistance_IceWeakness,
	WheelGemBasicModifier_t::General_EnergyResistance_FireWeakness,
	WheelGemBasicModifier_t::General_ManaDrainResistance,
	WheelGemBasicModifier_t::General_LifeDrainResistance,
	WheelGemBasicModifier_t::General_ManaDrainResistance_LifeDrainResistance,
	WheelGemBasicModifier_t::General_MitigationMultiplier,

	WheelGemBasicModifier_t::Vocation_Health,
	WheelGemBasicModifier_t::Vocation_Mana_FireResistance,
	WheelGemBasicModifier_t::Vocation_Mana_EnergyResistance,
	WheelGemBasicModifier_t::Vocation_Mana_Earth_Resistance,
	WheelGemBasicModifier_t::Vocation_Mana_Ice_Resistance,
	WheelGemBasicModifier_t::Vocation_Mana,
	WheelGemBasicModifier_t::Vocation_Health_FireResistance,
	WheelGemBasicModifier_t::Vocation_Health_EnergyResistance,
	WheelGemBasicModifier_t::Vocation_Health_EarthResistance,
	WheelGemBasicModifier_t::Vocation_Health_IceResistance,

	WheelGemBasicModifier_t::Vocation_Capacity_FireResistance,
	WheelGemBasicModifier_t::Vocation_Capacity_EnergyResistance,
	WheelGemBasicModifier_t::Vocation_Capacity_EarthResistance,
	WheelGemBasicModifier_t::Vocation_Capacity_IceResistance,
	WheelGemBasicModifier_t::Vocation_Capacity,
};

const static std::vector<WheelGemSupremeModifier_t> modsSupremeKnightPosition = {
	WheelGemSupremeModifier_t::General_Dodge,
	WheelGemSupremeModifier_t::General_CriticalDamage,
	WheelGemSupremeModifier_t::General_LifeLeech,
	WheelGemSupremeModifier_t::General_ManaLeech,
	WheelGemSupremeModifier_t::General_RevelationMastery_GiftOfLife,

	WheelGemSupremeModifier_t::Knight_AvatarOfSteel_Cooldown,
	WheelGemSupremeModifier_t::Knight_ExecutionersThrow_Cooldown,
	WheelGemSupremeModifier_t::Knight_ExecutionersThrow_DamageIncrease,
	WheelGemSupremeModifier_t::Knight_ExecutionersThrow_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Knight_Fierce_Berserk_DamageIncrease,
	WheelGemSupremeModifier_t::Knight_Fierce_Berserk_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Knight_Berserk_DamageIncrease,
	WheelGemSupremeModifier_t::Knight_Berserk_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Knight_Front_Sweep_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Knight_Front_Sweep_DamageIncrease,
	WheelGemSupremeModifier_t::Knight_Groundshaker_DamageIncrease,
	WheelGemSupremeModifier_t::Knight_Groundshaker_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Knight_Annihilation_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Knight_Annihilation_DamageIncrease,
	WheelGemSupremeModifier_t::Knight_FairWoundCleansing_HealingIncrease,
	WheelGemSupremeModifier_t::Knight_RevelationMastery_AvatarOfSteel,
	WheelGemSupremeModifier_t::Knight_RevelationMastery_ExecutionersThrow,
	WheelGemSupremeModifier_t::Knight_RevelationMastery_CombatMastery,
	WheelGemSupremeModifier_t::Knight_ShieldSlam_DamageIncrease,
	WheelGemSupremeModifier_t::Knight_ShieldSlam_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Knight_IntenseWoundCleansing_HealingIncrease,
	WheelGemSupremeModifier_t::Knight_ChivalrousChallenge_Chain,
};

const static std::vector<WheelGemSupremeModifier_t> modsSupremePaladinPosition = {
	WheelGemSupremeModifier_t::General_Dodge,
	WheelGemSupremeModifier_t::General_CriticalDamage,
	WheelGemSupremeModifier_t::General_LifeLeech,
	WheelGemSupremeModifier_t::General_ManaLeech,
	WheelGemSupremeModifier_t::General_RevelationMastery_GiftOfLife,

	WheelGemSupremeModifier_t::Paladin_AvatarOfLight_Cooldown,
	WheelGemSupremeModifier_t::Paladin_DivineDazzle_Chain,
	WheelGemSupremeModifier_t::Paladin_DivineGrenade_DamageIncrease,
	WheelGemSupremeModifier_t::Paladin_DivineGrenade_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Paladin_DivineCaldera_DamageIncrease,
	WheelGemSupremeModifier_t::Paladin_DivineCaldera_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Paladin_DivineMissile_DamageIncrease,
	WheelGemSupremeModifier_t::Paladin_DivineMissile_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Paladin_EtherealSpear_DamageIncrease,
	WheelGemSupremeModifier_t::Paladin_EtherealSpear_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Paladin_StrongEtherealSpear_DamageIncrease,
	WheelGemSupremeModifier_t::Paladin_StrongEtherealSpear_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Paladin_DivineEmpowerment_Cooldown,
	WheelGemSupremeModifier_t::Paladin_DivineGrenade_Cooldown,
	WheelGemSupremeModifier_t::Paladin_Salvation_HealingIncrease,
	WheelGemSupremeModifier_t::Paladin_RevelationMastery_AvatarOfLight,
	WheelGemSupremeModifier_t::Paladin_RevelationMastery_DivineGrenade,
	WheelGemSupremeModifier_t::Paladin_RevelationMastery_DivineEmpowerment,
	WheelGemSupremeModifier_t::Paladin_DivineBarrage_DamageIncrease,
	WheelGemSupremeModifier_t::Paladin_DivineBarrage_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Paladin_EtherealBarrage_DamageIncrease,
	WheelGemSupremeModifier_t::Paladin_EtherealBarrage_CriticalExtraDamage,
};

const static std::vector<WheelGemSupremeModifier_t> modsSupremeSorcererPosition = {
	WheelGemSupremeModifier_t::General_Dodge,
	WheelGemSupremeModifier_t::General_CriticalDamage,
	WheelGemSupremeModifier_t::General_LifeLeech,
	WheelGemSupremeModifier_t::General_ManaLeech,
	WheelGemSupremeModifier_t::SorcererDruid_UltimateHealing,
	WheelGemSupremeModifier_t::General_RevelationMastery_GiftOfLife,

	WheelGemSupremeModifier_t::Sorcerer_AvatarOfStorm_Cooldown,
	WheelGemSupremeModifier_t::Sorcerer_EnergyWave_Cooldown,
	WheelGemSupremeModifier_t::Sorcerer_GreatDeathBeam_DamageIncrease,
	WheelGemSupremeModifier_t::Sorcerer_GreatDeathBeam_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Sorcerer_HellsCore_DamageIncrease,
	WheelGemSupremeModifier_t::Sorcerer_HellsCore_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Sorcerer_EnergyWave_DamageIncrease,
	WheelGemSupremeModifier_t::Sorcerer_EnergyWave_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Sorcerer_GreatFireWave_DamageIncrease,
	WheelGemSupremeModifier_t::Sorcerer_GreatFireWave_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Sorcerer_RageOfTheSkies_DamageIncrease,
	WheelGemSupremeModifier_t::Sorcerer_RageOfTheSkies_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Sorcerer_GreatEnergyBeam_DamageIncrease,
	WheelGemSupremeModifier_t::Sorcerer_GreatEnergyBeam_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Sorcerer_RevelationMastery_AvatarOfStorm,
	WheelGemSupremeModifier_t::Sorcerer_RevelationMastery_BeamMastery,
	WheelGemSupremeModifier_t::Sorcerer_RevelationMastery_DrainBody,
	WheelGemSupremeModifier_t::Sorcerer_DeathEcho_DamageIncrease,
	WheelGemSupremeModifier_t::Sorcerer_DeathEcho_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Sorcerer_Lightning_DamageIncrease,
	WheelGemSupremeModifier_t::Sorcerer_Lightning_Chain,
};

const static std::vector<WheelGemSupremeModifier_t> modsSupremeDruidPosition = {
	WheelGemSupremeModifier_t::General_Dodge,
	WheelGemSupremeModifier_t::General_CriticalDamage,
	WheelGemSupremeModifier_t::General_LifeLeech,
	WheelGemSupremeModifier_t::General_ManaLeech,
	WheelGemSupremeModifier_t::SorcererDruid_UltimateHealing,
	WheelGemSupremeModifier_t::General_RevelationMastery_GiftOfLife,

	WheelGemSupremeModifier_t::Druid_AvatarOfNature_Cooldown,
	WheelGemSupremeModifier_t::Druid_NaturesEmbrace_Cooldown,
	WheelGemSupremeModifier_t::Druid_TerraBurst_DamageIncrease,
	WheelGemSupremeModifier_t::Druid_TerraBurst_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Druid_IceBurst_DamageIncrease,
	WheelGemSupremeModifier_t::Druid_IceBurst_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Druid_EternalWinter_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Druid_EternalWinter_DamageIncrease,
	WheelGemSupremeModifier_t::Druid_TerraWave_DamageIncrease,
	WheelGemSupremeModifier_t::Druid_TerraWave_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Druid_StrongIceWave_DamageIncrease,
	WheelGemSupremeModifier_t::Druid_StrongIceWave_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Druid_HealFriend_HealingIncrease,
	WheelGemSupremeModifier_t::Druid_MassHealing_HealingIncrease,
	WheelGemSupremeModifier_t::Druid_RevelationMastery_AvatarOfNature,
	WheelGemSupremeModifier_t::Druid_RevelationMastery_BlessingOfTheGrove,
	WheelGemSupremeModifier_t::Druid_RevelationMastery_TwinBursts,
	WheelGemSupremeModifier_t::Druid_ForkedGlacier_DamageIncrease,
	WheelGemSupremeModifier_t::Druid_ForkedGlacier_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Druid_ForkedThorns_DamageIncrease,
	WheelGemSupremeModifier_t::Druid_ForkedThorns_CriticalExtraDamage,
};

const static std::vector<WheelGemSupremeModifier_t> modsSupremeMonkPosition = {
	WheelGemSupremeModifier_t::General_Dodge,
	WheelGemSupremeModifier_t::General_CriticalDamage,
	WheelGemSupremeModifier_t::General_LifeLeech,
	WheelGemSupremeModifier_t::General_ManaLeech,
	WheelGemSupremeModifier_t::General_RevelationMastery_GiftOfLife,

	WheelGemSupremeModifier_t::Monk_AvatarOfBalance_Cooldown,
	WheelGemSupremeModifier_t::Monk_SpiritMend_HealingIncrease,
	WheelGemSupremeModifier_t::Monk_SpiritualOutburst_DamageIncrease,
	WheelGemSupremeModifier_t::Monk_SpiritualOutburst_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Monk_ForcefulUppercut_DamageIncrease,
	WheelGemSupremeModifier_t::Monk_ForcefulUppercut_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Monk_FurryofBlows_DamageIncrease,
	WheelGemSupremeModifier_t::Monk_FurryofBlows_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Monk_GreaterFurryofBlows_DamageIncrease,
	WheelGemSupremeModifier_t::Monk_GreaterFurryofBlows_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Monk_SweepingTakedown_DamageIncrease,
	WheelGemSupremeModifier_t::Monk_SweepingTakedown_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Monk_FocusSerenety,
	WheelGemSupremeModifier_t::Monk_FocusHarmony,
	WheelGemSupremeModifier_t::Monk_MassSpiritMand_HealingIncrease,
	WheelGemSupremeModifier_t::Monk_RevelationMastery_AvatarOfBalance,
	WheelGemSupremeModifier_t::Monk_RevelationMastery_SpiritualOutburst,
	WheelGemSupremeModifier_t::Monk_RevelationMastery_Ascetic,
	WheelGemSupremeModifier_t::Monk_ChainedPenance_DamageIncrease,
	WheelGemSupremeModifier_t::Monk_ChainedPenance_CriticalExtraDamage,
	WheelGemSupremeModifier_t::Monk_ThousandFistBlows_DamageIncrease,
	WheelGemSupremeModifier_t::Monk_ThousandFistBlows_CriticalExtraDamage,
};

// Winter Update 2026: gem quality each vessel accepts. Vessels unlock in this order.
const static std::array<WheelGemQuality_t, WHEEL_GEM_VESSEL_COUNT> wheelVesselQuality = {
	WheelGemQuality_t::Lesser,
	WheelGemQuality_t::Regular,
	WheelGemQuality_t::Greater,
	WheelGemQuality_t::Lesser,
	WheelGemQuality_t::Greater,
	WheelGemQuality_t::Regular,
	WheelGemQuality_t::Greater,
	WheelGemQuality_t::Greater,
};

// Winter Update 2026: slices with the Gem Vessel perk (see IOWheel::addGemVessel). Every full one unlocks a vessel.
const static std::array<WheelSlots_t, WHEEL_GEM_VESSEL_COUNT> wheelGemVesselSlots = {
	WheelSlots_t::SLOT_RED_TOP_150,
	WheelSlots_t::SLOT_GREEN_BOTTOM_150,
	WheelSlots_t::SLOT_RED_TOP_75,
	WheelSlots_t::SLOT_GREEN_50,
	WheelSlots_t::SLOT_PURPLE_50,
	WheelSlots_t::SLOT_BLUE_BOTTOM_75,
	WheelSlots_t::SLOT_PURPLE_TOP_150,
	WheelSlots_t::SLOT_BLUE_BOTTOM_150,
};

// Using reference wrapper to avoid copying the vector to the map
const static std::unordered_map<uint8_t, std::reference_wrapper<const std::vector<WheelGemSupremeModifier_t>>> modsSupremePositionByVocation = {
	{ 1, std::cref(modsSupremeSorcererPosition) },
	{ 2, std::cref(modsSupremeDruidPosition) },
	{ 3, std::cref(modsSupremePaladinPosition) },
	{ 4, std::cref(modsSupremeKnightPosition) },
	{ 5, std::cref(modsSupremeMonkPosition) },
};

// To avoid conflict in other files that might use a function with the same name
// Here are built-in helper functions
namespace {
	template <typename SpellType>
	bool checkSpellArea(const std::array<SpellType, 5> &spellsTable, const std::string &spellName, uint8_t stage) {
		for (const auto &spellTable : spellsTable) {
			auto size = std::ssize(spellTable.grade);
			g_logger().debug("spell area stage {}, grade {}", stage, size);
			if (spellTable.name == spellName && stage < static_cast<uint8_t>(size)) {
				// Area bonuses accumulate: higher stages keep the area from lower stages.
				for (uint8_t grade = 1; grade <= stage; ++grade) {
					if (spellTable.grade[grade].increase.area) {
						g_logger().debug("[{}] spell with name {}, and stage {} has increase area", __FUNCTION__, spellName, stage);

						return true;
					}
				}
			}
		}

		return false;
	}

	template <typename SpellType>
	int checkSpellAdditionalTarget(const std::array<SpellType, 5> &spellsTable, std::string_view spellName, uint8_t stage) {
		for (const auto &spellTable : spellsTable) {
			auto size = std::ssize(spellTable.grade);
			g_logger().debug("spell target stage {}, grade {}", stage, size);
			if (spellTable.name == spellName && stage < static_cast<uint8_t>(size)) {
				const auto &spellData = spellTable.grade[stage];
				if (spellData.increase.aditionalTarget) {
					return spellData.increase.aditionalTarget;
				}
			}
		}

		return 0;
	}

	template <typename SpellType>
	int checkSpellAdditionalDuration(const std::array<SpellType, 5> &spellsTable, std::string_view spellName, uint8_t stage) {
		for (const auto &spellTable : spellsTable) {
			auto size = std::ssize(spellTable.grade);
			g_logger().debug("spell duration stage {}, grade {}", stage, size);
			if (spellTable.name == spellName && stage < static_cast<uint8_t>(size)) {
				const auto &spellData = spellTable.grade[stage];
				if (spellData.increase.duration > 0) {
					return spellData.increase.duration;
				}
			}
		}

		return 0;
	}

	const static std::vector<PromotionScroll> WheelOfDestinyPromotionScrolls = {
		{ 43946, "abridged", 3 },
		{ 43947, "basic", 5 },
		{ 43948, "revised", 9 },
		{ 43949, "extended", 13 },
		{ 43950, "advanced", 20 },
	};
} // namespace

PlayerWheel::PlayerWheel(Player &initPlayer) :
	m_pointsPerLevel(g_configManager().getNumber(WHEEL_POINTS_PER_LEVEL)), m_player(initPlayer) {
}

bool PlayerWheel::canPlayerSelectPointOnSlot(WheelSlots_t slot, bool recursive) const {
	const auto playerPoints = getWheelPoints();
	// Green quadrant
	if (slot == WheelSlots_t::SLOT_GREEN_200) {
		if (playerPoints < 375u) {
			g_logger().debug("Player {} trying to manipulate byte on green slot 200 {}", m_player.getName(), fmt::underlying(slot));
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_150)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_GREEN_TOP_150) {
		if (playerPoints < 225u) {
			g_logger().debug("Player {} trying to manipulate byte to SLOT_GREEN_TOP_150: {}", m_player.getName(), fmt::underlying(slot));
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_GREEN_BOTTOM_150) {
		if (playerPoints < 225u) {
			g_logger().debug("Player {} trying to manipulate byte to SLOT_GREEN_BOTTOM_150: {}", m_player.getName(), fmt::underlying(slot));
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_GREEN_TOP_100) {
		if (playerPoints < 125u) {
			g_logger().debug("Player {} trying to manipulate byte to SLOT_GREEN_TOP_100: {}", m_player.getName(), fmt::underlying(slot));
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_MIDDLE_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_GREEN_MIDDLE_100) {
		if (playerPoints < 125u) {
			g_logger().debug("Player {} trying to manipulate byte to SLOT_GREEN_MIDDLE_100: {}", m_player.getName(), fmt::underlying(slot));
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_GREEN_BOTTOM_100) {
		if (playerPoints < 125u) {
			g_logger().debug("Player {} trying to manipulate byte to SLOT_GREEN_BOTTOM_100: {}", m_player.getName(), fmt::underlying(slot));
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_GREEN_TOP_75) {
		if (playerPoints < 50u) {
			g_logger().debug("Player {} trying to manipulate byte to SLOT_GREEN_TOP_75: {}", m_player.getName(), fmt::underlying(slot));
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_50)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_GREEN_BOTTOM_75) {
		if (playerPoints < 50u) {
			g_logger().debug("Player {} trying to manipulate byte to SLOT_GREEN_BOTTOM_75: {}", m_player.getName(), fmt::underlying(slot));
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_50)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_75)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_GREEN_50) {
		return (recursive && (getPointsBySlotType(slot) == getMaxPointsPerSlot(slot))) || true;
	}

	// Red quadrant
	if (slot == WheelSlots_t::SLOT_RED_200) {
		if (playerPoints < 375u) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_150)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_RED_TOP_150) {
		if (playerPoints < 225) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_RED_BOTTOM_150) {
		if (playerPoints < 225) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_RED_TOP_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_RED_MIDDLE_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_RED_BOTTOM_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_RED_TOP_75) {
		if (playerPoints < 50) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_50)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_75)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_RED_BOTTOM_75) {
		if (playerPoints < 50) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_50)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_TOP_75)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_RED_50) {
		return (recursive && (getPointsBySlotType(slot) == getMaxPointsPerSlot(slot))) || true;
	}

	// Purple quadrant
	if (slot == WheelSlots_t::SLOT_PURPLE_200) {
		if (playerPoints < 375) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_150)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_PURPLE_TOP_150) {
		if (playerPoints < 225) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_PURPLE_BOTTOM_150) {
		if (playerPoints < 225) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_PURPLE_TOP_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_PURPLE_MIDDLE_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_PURPLE_BOTTOM_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_PURPLE_TOP_75) {
		if (playerPoints < 50) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_50)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_RED_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_PURPLE_BOTTOM_75) {
		if (playerPoints < 50) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_50)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_PURPLE_50) {
		return (recursive && (getPointsBySlotType(slot) == getMaxPointsPerSlot(slot))) || true;
	}

	// Blue quadrant
	if (slot == WheelSlots_t::SLOT_BLUE_200) {
		if (playerPoints < 375) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_150)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_BLUE_TOP_150) {
		if (playerPoints < 225) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_BLUE_BOTTOM_150) {
		if (playerPoints < 225) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_BLUE_TOP_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_BLUE_MIDDLE_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_BLUE_BOTTOM_100) {
		if (playerPoints < 125) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_150)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_BLUE_TOP_75) {
		if (playerPoints < 50) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_50)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_GREEN_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_BLUE_BOTTOM_75) {
		if (playerPoints < 50) {
			return false;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_50)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_PURPLE_BOTTOM_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_TOP_75)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_MIDDLE_100)) {
			return true;
		}
		if (canSelectSlotFullOrPartial(WheelSlots_t::SLOT_BLUE_BOTTOM_100)) {
			return true;
		}
	} else if (slot == WheelSlots_t::SLOT_BLUE_50) {
		return (recursive && (getPointsBySlotType(slot) == getMaxPointsPerSlot(slot))) || true;
	}

	return false;
}

uint16_t PlayerWheel::getUnusedPoints() const {
	auto totalPoints = getWheelPoints();

	if (totalPoints == 0) {
		return 0;
	}

	totalPoints += m_modsMaxGrade;

	for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
		totalPoints -= getPointsBySlotType(slot);
	}

	return totalPoints;
}

void PlayerWheel::reclaimExcessPoints() {
	if (!canOpenWheel()) {
		bool changed = false;
		for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
			if (getPointsBySlotType(slot) > 0) {
				setPointsBySlotType(static_cast<uint8_t>(slot), 0);
				changed = true;
			}
		}
		if (changed) {
			loadPlayerBonusData();
			saveDBPlayerSlotPointsOnLogout();
		}
		return;
	}

	auto getTotalUsedPoints = [this]() -> uint16_t {
		uint16_t used = 0;
		for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
			used += getPointsBySlotType(slot);
		}
		return used;
	};

	const auto getTotalAvailablePoints = [this]() -> uint16_t {
		return static_cast<uint16_t>(getWheelPoints() + m_modsMaxGrade);
	};

	bool changed = false;

	for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
		const auto points = getPointsBySlotType(slot);
		if (points > 0 && !canPlayerSelectPointOnSlot(slot, false)) {
			setPointsBySlotType(static_cast<uint8_t>(slot), 0);
			changed = true;
		}
	}

	uint16_t excess = 0;
	const uint16_t totalUsed = getTotalUsedPoints();
	const uint16_t totalAvailable = getTotalAvailablePoints();
	if (totalUsed > totalAvailable) {
		excess = totalUsed - totalAvailable;
	}

	if (excess == 0 && !changed) {
		return;
	}

	if (excess > 0) {
		while (excess > 0) {
			WheelSlots_t targetSlot {};
			int8_t bestOrder = -1;
			bool bestIsPartial = false;
			uint16_t bestPoints = 0;
			bool found = false;

			for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
				const auto points = getPointsBySlotType(slot);
				if (points == 0) {
					continue;
				}

				const auto order = g_game().getIOWheel()->getSlotPrioritaryOrder(slot);
				if (order < 0) {
					continue;
				}

				const bool isPartial = points < getMaxPointsPerSlot(slot);

				auto isBetter = !found;
				if (!isBetter && order != bestOrder) {
					isBetter = order > bestOrder;
				} else if (!isBetter && order == bestOrder) {
					if (isPartial != bestIsPartial) {
						isBetter = isPartial > bestIsPartial;
					} else if (points != bestPoints) {
						isBetter = points > bestPoints;
					}
				}

				if (isBetter) {
					found = true;
					targetSlot = slot;
					bestOrder = order;
					bestIsPartial = isPartial;
					bestPoints = points;
				}
			}

			if (!found) {
				break;
			}

			const auto points = getPointsBySlotType(targetSlot);
			const auto toRemove = std::min<uint16_t>(excess, points);
			setPointsBySlotType(static_cast<uint8_t>(targetSlot), points - toRemove);
			excess -= toRemove;
			changed = true;
		}
	}

	for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
		const auto points = getPointsBySlotType(slot);
		if (points > 0 && !canPlayerSelectPointOnSlot(slot, false)) {
			setPointsBySlotType(static_cast<uint8_t>(slot), 0);
			changed = true;
		}
	}

	if (!changed) {
		return;
	}

	loadPlayerBonusData();
	saveDBPlayerSlotPointsOnLogout();
}

bool PlayerWheel::getSpellAdditionalArea(const std::string &spellName) const {
	const auto stage = static_cast<uint8_t>(getSpellUpgrade(spellName));
	if (stage == 0) {
		return false;
	}

	const auto vocationEnum = m_player.getPlayerVocationEnum();
	if (vocationEnum == Vocation_t::VOCATION_KNIGHT_CIP) {
		return checkSpellArea(g_game().getIOWheel()->getWheelBonusData().spells.knight, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_PALADIN_CIP) {
		return checkSpellArea(g_game().getIOWheel()->getWheelBonusData().spells.paladin, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_DRUID_CIP) {
		return checkSpellArea(g_game().getIOWheel()->getWheelBonusData().spells.druid, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_SORCERER_CIP) {
		return checkSpellArea(g_game().getIOWheel()->getWheelBonusData().spells.sorcerer, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_MONK_CIP) {
		return checkSpellArea(g_game().getIOWheel()->getWheelBonusData().spells.monk, spellName, stage);
	}

	return false;
}

int PlayerWheel::getSpellAdditionalTarget(const std::string &spellName) const {
	// Chain augment of a socketed gem (Winter Update 2026 supreme mods), on top of the wheel's own augment
	int gemTargets = 0;
	if (const auto it = m_spellsBonuses.find(spellName); it != m_spellsBonuses.end()) {
		gemTargets = it->second.increase.aditionalTarget;
	}

	const auto stage = static_cast<uint8_t>(getSpellUpgrade(spellName));
	if (stage == 0) {
		return gemTargets;
	}

	const auto vocationEnum = m_player.getPlayerVocationEnum();
	if (vocationEnum == Vocation_t::VOCATION_KNIGHT_CIP) {
		return gemTargets + checkSpellAdditionalTarget(g_game().getIOWheel()->getWheelBonusData().spells.knight, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_PALADIN_CIP) {
		return gemTargets + checkSpellAdditionalTarget(g_game().getIOWheel()->getWheelBonusData().spells.paladin, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_DRUID_CIP) {
		return gemTargets + checkSpellAdditionalTarget(g_game().getIOWheel()->getWheelBonusData().spells.druid, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_SORCERER_CIP) {
		return gemTargets + checkSpellAdditionalTarget(g_game().getIOWheel()->getWheelBonusData().spells.sorcerer, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_MONK_CIP) {
		return gemTargets + checkSpellAdditionalTarget(g_game().getIOWheel()->getWheelBonusData().spells.monk, spellName, stage);
	}
	return gemTargets;
}

int PlayerWheel::getSpellChainRange(const std::string &spellName) const {
	// Extra launch and jump range from the chain augment of a socketed gem (Winter Update 2026 supreme mods)
	if (const auto it = m_spellsBonuses.find(spellName); it != m_spellsBonuses.end()) {
		return it->second.increase.chainRange;
	}
	return 0;
}

int PlayerWheel::getSpellAdditionalDuration(const std::string &spellName) const {
	const auto stage = static_cast<uint8_t>(getSpellUpgrade(spellName));
	if (stage == 0) {
		return 0;
	}

	const auto vocationEnum = m_player.getPlayerVocationEnum();
	if (vocationEnum == Vocation_t::VOCATION_KNIGHT_CIP) {
		return checkSpellAdditionalDuration(g_game().getIOWheel()->getWheelBonusData().spells.knight, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_PALADIN_CIP) {
		return checkSpellAdditionalDuration(g_game().getIOWheel()->getWheelBonusData().spells.paladin, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_DRUID_CIP) {
		return checkSpellAdditionalDuration(g_game().getIOWheel()->getWheelBonusData().spells.druid, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_SORCERER_CIP) {
		return checkSpellAdditionalDuration(g_game().getIOWheel()->getWheelBonusData().spells.sorcerer, spellName, stage);
	} else if (vocationEnum == Vocation_t::VOCATION_MONK_CIP) {
		return checkSpellAdditionalDuration(g_game().getIOWheel()->getWheelBonusData().spells.monk, spellName, stage);
	}
	return 0;
}

bool PlayerWheel::handleTwinBurstsCooldown(const std::shared_ptr<Player> &player, const std::string &spellName, int spellCooldown, int rateCooldown) const {
	// Map of spell pairs for Twin Bursts
	static const std::unordered_map<std::string, std::string> spellPairs = {
		{ "Terra Burst", "Ice Burst" },
		{ "Ice Burst", "Terra Burst" }
	};

	auto it = spellPairs.find(spellName);
	if (it != spellPairs.end()) {
		const auto &spell = g_spells().getSpellByName(it->second);
		if (spell) {
			const auto spellId = spell->getSpellId();
			const auto &condition = Condition::createCondition(CONDITIONID_DEFAULT, CONDITION_SPELLCOOLDOWN, spellCooldown / rateCooldown, 0, false, spellId);
			return player->addCondition(condition);
		}
	}

	return false;
}

bool PlayerWheel::handleBeamMasteryCooldown(const std::shared_ptr<Player> &player, const std::string &spellName, int spellCooldown, int rateCooldown) const {
	static const std::unordered_map<std::string, std::string> spellPairs = {
		{ "Great Death Beam", "Great Energy Beam" },
		{ "Great Energy Beam", "Great Death Beam" }
	};

	auto it = spellPairs.find(spellName);
	if (it != spellPairs.end()) {
		const auto &spell = g_spells().getSpellByName(it->second);
		if (spell) {
			const auto spellId = spell->getSpellId();
			const auto &condition = Condition::createCondition(CONDITIONID_DEFAULT, CONDITION_SPELLCOOLDOWN, spellCooldown / rateCooldown, 0, false, spellId);
			return player->addCondition(condition);
		}
	}

	return false;
}

void PlayerWheel::addPromotionScrolls(NetworkMessage &msg) const {
	msg.add<uint16_t>(m_unlockedScrolls.size());
	for (const auto &[itemId, name, extraPoints] : m_unlockedScrolls) {
		msg.add<uint16_t>(itemId);
		msg.addByte(extraPoints);
	}
}

std::shared_ptr<KV> PlayerWheel::gemsKV() const {
	return m_player.kv()->scoped("wheel-of-destiny")->scoped("gems");
}

std::shared_ptr<KV> PlayerWheel::gemsGradeKV(WheelFragmentType_t type, uint8_t pos) const {
	return gemsKV()->scoped(std::string(magic_enum::enum_name(type)))->scoped(std::to_string(pos));
}

uint8_t PlayerWheel::getGemGrade(WheelFragmentType_t type, uint8_t pos) const {
	return type == WheelFragmentType_t::Lesser ? m_basicGrades[pos] : m_supremeGrades[pos];
}

std::vector<PlayerWheelGem> PlayerWheel::getRevealedGems() const {
	std::vector<PlayerWheelGem> unlockedGems;
	const auto unlockedGemUUIDs = gemsKV()->scoped("revealed")->keys();
	if (unlockedGemUUIDs.empty()) {
		return unlockedGems;
	}

	std::vector<std::string> sortedUnlockedGemGUIDs;
	for (const auto &uuid : unlockedGemUUIDs) {
		sortedUnlockedGemGUIDs.emplace_back(uuid);
	}

	std::ranges::sort(sortedUnlockedGemGUIDs, [](const std::string &a, const std::string &b) {
		if (std::ranges::all_of(a, ::isdigit) && std::ranges::all_of(b, ::isdigit)) {
			return std::stoull(a) < std::stoull(b);
		} else {
			return a < b;
		}
	});

	for (const auto &uuid : sortedUnlockedGemGUIDs) {
		auto gem = PlayerWheelGem::load(gemsKV(), uuid);
		if (!gem) {
			continue;
		}
		unlockedGems.emplace_back(gem);
	}
	return unlockedGems;
}

std::vector<PlayerWheelGem> PlayerWheel::getActiveGems() const {
	std::vector<PlayerWheelGem> activeGems;
	const uint8_t unlockedVessels = getUnlockedVesselCount();
	for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT && vessel < unlockedVessels; ++vessel) {
		const int32_t index = findRevealedGemIndex(m_vesselGems[vessel]);
		if (index < 0) {
			continue;
		}

		const auto &gem = m_revealedGems[index];
		if (gem.quality != wheelVesselQuality[vessel]) {
			continue;
		}

		activeGems.emplace_back(gem);
	}
	return activeGems;
}

int32_t PlayerWheel::findRevealedGemIndex(const std::string &uuid) const {
	if (uuid.empty()) {
		return -1;
	}

	for (size_t i = 0; i < m_revealedGems.size(); ++i) {
		if (m_revealedGems[i].uuid == uuid) {
			return static_cast<int32_t>(i);
		}
	}
	return -1;
}

bool PlayerWheel::isGemSocketed(const std::string &uuid) const {
	if (uuid.empty()) {
		return false;
	}

	return std::ranges::find(m_vesselGems, uuid) != m_vesselGems.end();
}

uint8_t PlayerWheel::getUnlockedVesselCount() const {
	uint8_t count = 0;
	for (const auto slot : wheelGemVesselSlots) {
		const uint16_t points = getPointsBySlotType(slot);
		if (points > 0 && points == getMaxPointsPerSlot(slot)) {
			++count;
		}
	}
	return count;
}

bool PlayerWheel::placeGemInFreeVessel(const PlayerWheelGem &gem, std::array<std::string, WHEEL_GEM_VESSEL_COUNT> &vessels) const {
	const uint8_t unlockedVessels = getUnlockedVesselCount();
	for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT && vessel < unlockedVessels; ++vessel) {
		if (vessels[vessel].empty() && wheelVesselQuality[vessel] == gem.quality) {
			vessels[vessel] = gem.uuid;
			return true;
		}
	}
	return false;
}

void PlayerWheel::setVesselGems(const std::array<int32_t, WHEEL_GEM_VESSEL_COUNT> &gemIndexes) {
	const uint8_t unlockedVessels = getUnlockedVesselCount();
	std::array<std::string, WHEEL_GEM_VESSEL_COUNT> vessels;
	for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT; ++vessel) {
		const int32_t index = gemIndexes[vessel];
		if (index < 0) {
			continue;
		}

		// Invalid entries leave the vessel empty, the client gets the result in the next wheel window
		if (vessel >= unlockedVessels) {
			g_logger().debug("[{}] Player {} sent a gem for the locked vessel {}", __FUNCTION__, m_player.getName(), vessel);
			continue;
		}
		if (static_cast<size_t>(index) >= m_revealedGems.size()) {
			g_logger().debug("[{}] Player {} sent the unknown gem {} for vessel {}", __FUNCTION__, m_player.getName(), index, vessel);
			continue;
		}

		const auto &gem = m_revealedGems[index];
		if (gem.quality != wheelVesselQuality[vessel]) {
			g_logger().debug("[{}] Player {} sent gem {} with the wrong quality for vessel {}", __FUNCTION__, m_player.getName(), index, vessel);
			continue;
		}
		if (std::ranges::find(vessels, gem.uuid) != vessels.end()) {
			g_logger().debug("[{}] Player {} sent gem {} for more than one vessel", __FUNCTION__, m_player.getName(), index);
			continue;
		}

		vessels[vessel] = gem.uuid;
	}
	m_vesselGems = vessels;
}

void PlayerWheel::setLegacyActiveGems(const std::vector<uint16_t> &gemIndexes) {
	// Valid gems the client wants active, each one once
	std::vector<std::string> requested;
	for (const uint16_t index : gemIndexes) {
		if (index >= m_revealedGems.size()) {
			continue;
		}

		const auto &uuid = m_revealedGems[index].uuid;
		if (std::ranges::find(requested, uuid) == requested.end()) {
			requested.emplace_back(uuid);
		}
	}

	const uint8_t unlockedVessels = getUnlockedVesselCount();
	std::array<std::string, WHEEL_GEM_VESSEL_COUNT> vessels;
	for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT && vessel < unlockedVessels; ++vessel) {
		const auto &uuid = m_vesselGems[vessel];
		if (!uuid.empty() && std::ranges::find(requested, uuid) != requested.end()) {
			vessels[vessel] = uuid;
		}
	}

	for (const auto &uuid : requested) {
		if (std::ranges::find(vessels, uuid) != vessels.end()) {
			continue;
		}

		const int32_t index = findRevealedGemIndex(uuid);
		if (index < 0) {
			continue;
		}
		if (!placeGemInFreeVessel(m_revealedGems[index], vessels)) {
			g_logger().debug("[{}] Player {} has no free unlocked vessel for gem {}", __FUNCTION__, m_player.getName(), index);
		}
	}
	m_vesselGems = vessels;
}

uint64_t PlayerWheel::getGemRotateCost(WheelGemQuality_t quality) {
	ConfigKey_t key;
	switch (quality) {
		case WheelGemQuality_t::Lesser:
			key = WHEEL_ATELIER_ROTATE_LESSER_COST;
			break;
		case WheelGemQuality_t::Regular:
			key = WHEEL_ATELIER_ROTATE_REGULAR_COST;
			break;
		case WheelGemQuality_t::Greater:
			key = WHEEL_ATELIER_ROTATE_GREATER_COST;
			break;
		default:
			return 0;
	}
	return static_cast<uint64_t>(g_configManager().getNumber(key));
}

uint64_t PlayerWheel::getGemRevealCost(WheelGemQuality_t quality) {
	ConfigKey_t key;
	switch (quality) {
		case WheelGemQuality_t::Lesser:
			key = WHEEL_ATELIER_REVEAL_LESSER_COST;
			break;
		case WheelGemQuality_t::Regular:
			key = WHEEL_ATELIER_REVEAL_REGULAR_COST;
			break;
		case WheelGemQuality_t::Greater:
			key = WHEEL_ATELIER_REVEAL_GREATER_COST;
			break;
		default:
			return 0;
	}
	return static_cast<uint64_t>(g_configManager().getNumber(key));
}

void PlayerWheel::revealGem(WheelGemQuality_t quality) {
	uint16_t gemId = m_player.getVocation()->getWheelGemId(quality);
	if (gemId == 0) {
		g_logger().error("[{}] Failed to get gem id for quality {} and vocation {}", __FUNCTION__, fmt::underlying(quality), m_player.getVocation()->getVocName());
		return;
	}
	if (!m_player.hasItemCountById(gemId, 1, false)) {
		g_logger().error("[{}] Player {} does not have gem with id {}", __FUNCTION__, m_player.getName(), gemId);
		return;
	}
	auto goldCost = getGemRevealCost(quality);
	if (!g_game().removeMoney(m_player.getPlayer(), goldCost, 0, true)) {
		g_logger().error("[{}] Failed to remove {} gold from player with name {}", __FUNCTION__, goldCost, m_player.getName());
		return;
	}
	if (!m_player.removeItemCountById(gemId, 1, false)) {
		g_logger().error("[{}] Failed to remove gem with id {} from player with name {}", __FUNCTION__, gemId, m_player.getName());
		return;
	}
	const auto supremeModifiers = m_player.getVocation()->getSupremeGemModifiers();
	PlayerWheelGem gem;
	gem.uuid = KV::generateUUID();
	gem.locked = false;
	gem.affinity = static_cast<WheelGemAffinity_t>(uniform_random(0, 3));
	gem.quality = quality;
	gem.basicModifier1 = wheelGemBasicSlot1Allowed[uniform_random(0, wheelGemBasicSlot1Allowed.size() - 1)];
	gem.basicModifier2 = {};
	gem.supremeModifier = {};
	if (quality >= WheelGemQuality_t::Regular) {
		gem.basicModifier2 = selectBasicModifier2(gem.basicModifier1);
	}
	if (quality >= WheelGemQuality_t::Greater && !supremeModifiers.empty()) {
		gem.supremeModifier = supremeModifiers[uniform_random(0, supremeModifiers.size() - 1)];
	}
	g_logger().debug("[{}] {}", __FUNCTION__, gem.toString());
	m_revealedGems.emplace_back(gem);

	std::ranges::sort(m_revealedGems, [](const auto &gem1, const auto &gem2) {
		if (std::ranges::all_of(gem1.uuid, ::isdigit) && std::ranges::all_of(gem2.uuid, ::isdigit)) {
			return std::stoull(gem1.uuid) < std::stoull(gem2.uuid);
		} else {
			return gem1.uuid < gem2.uuid;
		}
	});

	// CIP GemAtelierGemRevealed (S 0xC5): GemId = revealed-gem inventory index
	// (TGemAtelierPageController selectGem / GEM_ATELIER_SELECT_GEM), not item type id.
	if (m_player.client && !m_player.client->oldProtocol) {
		const int32_t revealedIndex = findRevealedGemIndex(gem.uuid);
		if (revealedIndex >= 0) {
			m_player.client->sendGemAtelierGemRevealed(static_cast<uint16_t>(revealedIndex));
		}
	}

	sendOpenWheelWindow(m_player.getID());
}

void PlayerWheel::sendSpellDataModifications() const {
	if (!m_player.client || m_player.client->oldProtocol || m_spellsSelected.empty()) {
		return;
	}

	std::vector<std::tuple<uint16_t, uint8_t, uint32_t>> entries;
	entries.reserve(m_spellsSelected.size());
	for (const auto &[spellName, grade] : m_spellsSelected) {
		if (grade == WheelSpellGrade_t::NONE) {
			continue;
		}
		const auto &spell = g_spells().getInstantSpellByName(spellName);
		if (!spell) {
			continue;
		}
		entries.emplace_back(
			spell->getSpellId(),
			static_cast<uint8_t>(SpellDataModificationMod_t::WHEEL_GRADE),
			static_cast<uint32_t>(grade)
		);
	}
	if (!entries.empty()) {
		m_player.client->sendSpellDataModification(entries);
	}
}

PlayerWheelGem &PlayerWheel::getGem(uint16_t index) {
	auto revealedGemsSize = m_revealedGems.size();
	if (revealedGemsSize <= index) {
		g_logger().error("[{}] Player {} trying to get gem with index {} but has only {} gems", __FUNCTION__, m_player.getName(), index, revealedGemsSize);
		return emptyGem;
	}
	return m_revealedGems[index];
}

PlayerWheelGem &PlayerWheel::getGem(const std::string &uuid) {
	auto it = std::ranges::find_if(m_revealedGems, [&uuid](const auto &gem) {
		return gem.uuid == uuid;
	});

	return it != m_revealedGems.end() ? *it : emptyGem;
}

uint16_t PlayerWheel::getGemIndex(const std::string &uuid) const {
	for (size_t i = 0; i < m_revealedGems.size(); ++i) {
		if (m_revealedGems[i].uuid == uuid) {
			return static_cast<uint16_t>(i);
		}
	}
	g_logger().error("[{}] Failed to find gem with uuid {}", __FUNCTION__, uuid);
	return 0xFF;
}

void PlayerWheel::destroyGem(uint16_t index) {
	const auto &gem = getGem(index);
	if (!gem) {
		return;
	}

	if (gem.locked) {
		g_logger().error("[{}] Player {} destroyed locked gem with index {}", std::source_location::current().function_name(), m_player.getName(), index);
		return;
	}

	if (isGemSocketed(gem.uuid)) {
		m_player.sendTextMessage(MESSAGE_FAILURE, "You cannot dismantle a gem that is in a vessel.");
		// Send the wheel again so the client shows the gem it asked to dismantle
		sendOpenWheelWindow(m_player.getID());
		return;
	}

	uint8_t lesserFragments = 0;
	uint8_t greaterFragments = 0;

	switch (gem.quality) {
		case WheelGemQuality_t::Lesser:
			lesserFragments = uniform_random(1, 5);
			break;
		case WheelGemQuality_t::Regular:
			lesserFragments = uniform_random(2, 10);
			break;
		case WheelGemQuality_t::Greater:
			greaterFragments = uniform_random(1, 5);
			break;
	}

	if (lesserFragments > 0) {
		const auto &fragmentsItem = Item::CreateItem(ITEM_LESSER_FRAGMENT, lesserFragments);
		auto returnValue = g_game().internalPlayerAddItem(m_player.getPlayer(), fragmentsItem, false, CONST_SLOT_WHEREEVER);
		if (returnValue != RETURNVALUE_NOERROR) {
			g_logger().error("Failed to add {} lesser fragments to player with name {}", lesserFragments, m_player.getName());
			m_player.sendCancelMessage(getReturnMessage(RETURNVALUE_CONTACTADMINISTRATOR));
			return;
		}
		g_logger().debug("[{}] Player {} destroyed a gem and received {} lesser fragments", std::source_location::current().function_name(), m_player.getName(), lesserFragments);
	}

	if (greaterFragments > 0) {
		const auto &fragmentsItem = Item::CreateItem(ITEM_GREATER_FRAGMENT, greaterFragments);
		auto returnValue = g_game().internalPlayerAddItem(m_player.getPlayer(), fragmentsItem, false, CONST_SLOT_WHEREEVER);
		if (returnValue != RETURNVALUE_NOERROR) {
			g_logger().error("Failed to add {} greater fragments to player with name {}", greaterFragments, m_player.getName());
			m_player.sendCancelMessage(getReturnMessage(RETURNVALUE_CONTACTADMINISTRATOR));
			return;
		}
		g_logger().debug("[{}] Player {} destroyed a gem and received {} greater fragments", std::source_location::current().function_name(), m_player.getName(), greaterFragments);
	}

	m_destroyedGems.emplace_back(gem);
	m_revealedGems.erase(m_revealedGems.begin() + index);

	const auto totalLesserFragment = m_player.getItemTypeCount(ITEM_LESSER_FRAGMENT) + m_player.getStashItemCount(ITEM_LESSER_FRAGMENT);
	const auto totalGreaterFragment = m_player.getItemTypeCount(ITEM_GREATER_FRAGMENT) + m_player.getStashItemCount(ITEM_GREATER_FRAGMENT);

	m_player.client->sendResourceBalance(RESOURCE_LESSER_FRAGMENT, totalLesserFragment);
	m_player.client->sendResourceBalance(RESOURCE_GREATER_FRAGMENT, totalGreaterFragment);

	sendOpenWheelWindow(m_player.getID());
}

void PlayerWheel::switchGemDomain(uint16_t index) {
	auto &gem = getGem(index);
	if (!gem) {
		return;
	}

	if (gem.locked) {
		g_logger().error("[{}] Player {} trying to destroy locked gem with index {}", __FUNCTION__, m_player.getName(), index);
		return;
	}
	auto goldCost = getGemRotateCost(gem.quality);
	if (!g_game().removeMoney(m_player.getPlayer(), goldCost, 0, true)) {
		g_logger().error("[{}] Failed to remove {} gold from player with name {}", __FUNCTION__, goldCost, m_player.getName());
		return;
	}

	auto gemAffinity = convertWheelGemAffinityToDomain(static_cast<uint8_t>(gem.affinity));
	gem.affinity = static_cast<WheelGemAffinity_t>(gemAffinity);
	sendOpenWheelWindow(m_player.getID());
}

void PlayerWheel::toggleGemLock(uint16_t index) {
	auto &gem = getGem(index);
	if (!gem) {
		return;
	}
	gem.locked = !gem.locked;
	sendOpenWheelWindow(m_player.getID());
}

std::optional<uint8_t> PlayerWheel::chargeAndRollReshape(const PlayerWheelGem &gem, uint16_t index, uint8_t modIndex) {
	// Reshape is a premium feature (canOpenWheel) and only works inside a temple, like changing points (option 1)
	if (!canOpenWheel() || !m_player.isPremium() || getOptions(m_player.getID()) != 1) {
		m_player.sendTextMessage(MESSAGE_FAILURE, "You need to be inside a temple to reshape gems.");
		return std::nullopt;
	}

	if (gem.locked) {
		m_player.sendTextMessage(MESSAGE_FAILURE, "Before you can reshape the gem, you must unlock it.");
		return std::nullopt;
	}

	// Price of the Winter Update 2026 per mod position: gold and fragments
	uint64_t goldCost = 0;
	uint16_t fragmentId = 0;
	uint32_t fragmentCount = 0;
	switch (modIndex) {
		case 0:
			goldCost = 125000;
			fragmentId = ITEM_LESSER_FRAGMENT;
			fragmentCount = 1;
			break;
		case 1:
			if (gem.quality < WheelGemQuality_t::Regular) {
				g_logger().error("[{}] Player {} tried to reshape the second basic mod of the lesser gem {}", __FUNCTION__, m_player.getName(), index);
				return std::nullopt;
			}
			goldCost = 1000000;
			fragmentId = ITEM_LESSER_FRAGMENT;
			fragmentCount = 2;
			break;
		case 2:
			if (gem.quality < WheelGemQuality_t::Greater) {
				g_logger().error("[{}] Player {} tried to reshape the supreme mod of gem {}, which has none", __FUNCTION__, m_player.getName(), index);
				return std::nullopt;
			}
			goldCost = 5000000;
			fragmentId = ITEM_GREATER_FRAGMENT;
			fragmentCount = 3;
			break;
		default:
			g_logger().error("[{}] Player {} sent the invalid mod position {} for gem {}", __FUNCTION__, m_player.getName(), modIndex, index);
			return std::nullopt;
	}

	const auto supremeModifiers = m_player.getVocation()->getSupremeGemModifiers();
	if (modIndex == 2 && supremeModifiers.empty()) {
		g_logger().error("[{}] No supreme modifiers for the vocation of player {}", __FUNCTION__, m_player.getName());
		return std::nullopt;
	}

	if (!m_player.hasItemCountById(fragmentId, fragmentCount, true)) {
		m_player.sendTextMessage(MESSAGE_FAILURE, "You do not have enough fragments to reshape this gem.");
		return std::nullopt;
	}

	if (!g_game().removeMoney(m_player.getPlayer(), goldCost, 0, true)) {
		m_player.sendTextMessage(MESSAGE_FAILURE, "You do not have enough gold to reshape this gem.");
		return std::nullopt;
	}

	if (!m_player.removeItemCountById(fragmentId, fragmentCount, true)) {
		g_logger().error("[{}] Failed to remove {} fragments with id {} from player {}", __FUNCTION__, fragmentCount, fragmentId, m_player.getName());
		return std::nullopt;
	}

	// Only the chosen mod is rolled again, the two basic mods of a gem always stay different
	if (modIndex == 0) {
		auto modifier = wheelGemBasicSlot1Allowed[uniform_random(0, wheelGemBasicSlot1Allowed.size() - 1)];
		while (gem.quality >= WheelGemQuality_t::Regular && modifier == gem.basicModifier2) {
			modifier = wheelGemBasicSlot1Allowed[uniform_random(0, wheelGemBasicSlot1Allowed.size() - 1)];
		}
		return static_cast<uint8_t>(modifier);
	}
	if (modIndex == 1) {
		return static_cast<uint8_t>(selectBasicModifier2(gem.basicModifier1));
	}
	return static_cast<uint8_t>(supremeModifiers[uniform_random(0, supremeModifiers.size() - 1)]);
}

void PlayerWheel::applyReshapedMod(PlayerWheelGem &gem, uint8_t modIndex, uint8_t modifier) {
	if (modIndex == 0) {
		gem.basicModifier1 = static_cast<WheelGemBasicModifier_t>(modifier);
	} else if (modIndex == 1) {
		gem.basicModifier2 = static_cast<WheelGemBasicModifier_t>(modifier);
	} else {
		gem.supremeModifier = static_cast<WheelGemSupremeModifier_t>(modifier);
	}
	g_logger().debug("[{}] {}", __FUNCTION__, gem.toString());

	// A socketed gem changes the bonuses of the player
	if (isGemSocketed(gem.uuid)) {
		loadPlayerBonusData();
	}

	sendOpenWheelWindow(m_player.getID());
}

void PlayerWheel::reshapeGem(uint16_t index, uint8_t modIndex) {
	// 15.33 (test server): one step, the rolled mod is taken at once
	auto &gem = getGem(index);
	if (!gem) {
		return;
	}

	const auto modifier = chargeAndRollReshape(gem, index, modIndex);
	if (!modifier) {
		return;
	}
	applyReshapedMod(gem, modIndex, *modifier);
}

void PlayerWheel::attemptReshapeGem(uint16_t index, uint8_t modIndex) {
	const auto &gem = getGem(index);
	if (!gem) {
		return;
	}

	const auto modifier = chargeAndRollReshape(gem, index, modIndex);
	if (!modifier) {
		return;
	}

	// A new attempt replaces an earlier roll that was not taken
	m_pendingReshape = PendingGemReshape { gem.uuid, modIndex, *modifier };

	if (m_player.client && !m_player.client->oldProtocol) {
		// All mods of the gem with the rolled one in place; the client opens the dialog (keep old / take new)
		const uint8_t basic1 = modIndex == 0 ? *modifier : static_cast<uint8_t>(gem.basicModifier1);
		const uint8_t basic2 = modIndex == 1 ? *modifier : static_cast<uint8_t>(gem.basicModifier2);
		const uint8_t supreme = modIndex == 2 ? *modifier : static_cast<uint8_t>(gem.supremeModifier);
		m_player.client->sendGemAtelierGemReshaped(static_cast<uint8_t>(gem.quality), basic1, basic2, supreme);

		// The price was paid: gold and fragments (the same resources the wheel window sends)
		const auto totalLesserFragment = m_player.getItemTypeCount(ITEM_LESSER_FRAGMENT) + m_player.getStashItemCount(ITEM_LESSER_FRAGMENT);
		const auto totalGreaterFragment = m_player.getItemTypeCount(ITEM_GREATER_FRAGMENT) + m_player.getStashItemCount(ITEM_GREATER_FRAGMENT);
		m_player.client->sendResourceBalance(RESOURCE_BANK, m_player.getBankBalance());
		m_player.client->sendResourceBalance(RESOURCE_INVENTORY_MONEY, m_player.getMoney());
		m_player.client->sendResourceBalance(RESOURCE_LESSER_FRAGMENT, totalLesserFragment);
		m_player.client->sendResourceBalance(RESOURCE_GREATER_FRAGMENT, totalGreaterFragment);
	}
}

void PlayerWheel::commitReshapeGem(uint16_t index, uint8_t modIndex) {
	if (!m_pendingReshape) {
		g_logger().warn("[{}] Player {} took a reshaped mod of gem {} without a reshape attempt", __FUNCTION__, m_player.getName(), index);
		return;
	}

	const auto pending = *m_pendingReshape;
	m_pendingReshape.reset();

	// By uuid: the position the client sent is checked as well, but the list can be renumbered in between
	const int32_t gemIndex = findRevealedGemIndex(pending.uuid);
	if (gemIndex < 0 || pending.modIndex != modIndex) {
		g_logger().warn("[{}] Player {} took the reshaped mod {} of gem {}, the attempt was mod {} of another gem or a dismantled one", __FUNCTION__, m_player.getName(), modIndex, index, pending.modIndex);
		return;
	}
	if (static_cast<uint16_t>(gemIndex) != index) {
		g_logger().debug("[{}] Player {}: gem position {} sent, the attempted gem is at {}", __FUNCTION__, m_player.getName(), index, gemIndex);
	}

	auto &gem = m_revealedGems[gemIndex];
	applyReshapedMod(gem, pending.modIndex, pending.modifier);
}

void PlayerWheel::addRevelationBonus(WheelGemAffinity_t affinity, uint16_t points) {
	m_bonusRevelationPoints[static_cast<size_t>(affinity)] += points;
}

void PlayerWheel::resetRevelationBonus() {
	m_bonusRevelationPoints = { 0, 0, 0, 0 };
}

void PlayerWheel::addSpellBonus(const std::string &spellName, const WheelSpells::Bonus &bonus) {
	if (m_spellsBonuses.contains(spellName)) {
		m_spellsBonuses[spellName].decrease.cooldown += bonus.decrease.cooldown;
		m_spellsBonuses[spellName].decrease.manaCost += bonus.decrease.manaCost;
		m_spellsBonuses[spellName].decrease.secondaryGroupCooldown += bonus.decrease.secondaryGroupCooldown;
		m_spellsBonuses[spellName].increase.aditionalTarget += bonus.increase.aditionalTarget;
		m_spellsBonuses[spellName].increase.area = m_spellsBonuses[spellName].increase.area || bonus.increase.area;
		m_spellsBonuses[spellName].increase.criticalChance += bonus.increase.criticalChance;
		m_spellsBonuses[spellName].increase.criticalDamage += bonus.increase.criticalDamage;
		m_spellsBonuses[spellName].increase.chainRange += bonus.increase.chainRange;
		m_spellsBonuses[spellName].increase.damage += bonus.increase.damage;
		m_spellsBonuses[spellName].increase.damageReduction += bonus.increase.damageReduction;
		m_spellsBonuses[spellName].increase.duration += bonus.increase.duration;
		m_spellsBonuses[spellName].increase.heal += bonus.increase.heal;
		m_spellsBonuses[spellName].leech.life += bonus.leech.life;
		m_spellsBonuses[spellName].leech.mana += bonus.leech.mana;
		return;
	}
	m_spellsBonuses[spellName] = bonus;
}

int32_t PlayerWheel::getSpellBonus(const std::string &spellName, WheelSpellBoost_t boost) const {
	using enum WheelSpellBoost_t;

	if (!m_spellsBonuses.contains(spellName)) {
		return 0;
	}
	const auto &[leech, increase, decrease] = m_spellsBonuses.at(spellName);
	switch (boost) {
		case COOLDOWN:
			return decrease.cooldown;
		case MANA:
			return decrease.manaCost;
		case SECONDARY_GROUP_COOLDOWN:
			return decrease.secondaryGroupCooldown;
		case CRITICAL_CHANCE:
			return static_cast<int32_t>(std::lround(increase.criticalChance));
		case CRITICAL_DAMAGE:
			return static_cast<int32_t>(std::lround(increase.criticalDamage));
		case DAMAGE:
			return static_cast<int32_t>(std::lround(increase.damage));
		case DAMAGE_REDUCTION:
			return increase.damageReduction;
		case HEAL:
			return static_cast<int32_t>(std::lround(increase.heal));
		case LIFE_LEECH:
			return leech.life;
		case MANA_LEECH:
			return leech.mana;
		default:
			return 0;
	}
}

void PlayerWheel::addGems(NetworkMessage &msg) const {
	// 15.33 has no gem domain: vessel mask and no affinity byte per gem. 15.30 keeps its layout.
	const bool isWinter = m_player.isWinter2026();

	// Revealed gem index of every vessel, -1 when the vessel is empty
	std::array<int32_t, WHEEL_GEM_VESSEL_COUNT> vesselIndexes;
	vesselIndexes.fill(-1);
	uint8_t socketedCount = 0;
	uint8_t vesselMask = 0;
	for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT; ++vessel) {
		const int32_t gemIndex = findRevealedGemIndex(m_vesselGems[vessel]);
		if (gemIndex < 0) {
			continue;
		}

		vesselIndexes[vessel] = gemIndex;
		vesselMask |= static_cast<uint8_t>(0x80 >> vessel);
		++socketedCount;
	}
	g_logger().debug("[{}] Player {} has {} socketed gems", __FUNCTION__, m_player.getName(), socketedCount);

	if (isWinter) {
		// u8 vessel mask (bit 0x80 >> i = vessel i), then one u16 gem index per set bit in vessel order
		msg.addByte(vesselMask);
	} else {
		// 15.30: the socketed gems are the active gems
		msg.addByte(socketedCount);
	}
	for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT; ++vessel) {
		if (vesselIndexes[vessel] >= 0) {
			msg.add<uint16_t>(static_cast<uint16_t>(vesselIndexes[vessel]));
		}
	}

	msg.add<uint16_t>(m_revealedGems.size());
	uint16_t index = 0;
	for (const auto &gem : m_revealedGems) {
		g_logger().debug("[{}] Adding revealed gem: {}", __FUNCTION__, gem.toString());
		const auto quality = std::min<uint8_t>(static_cast<uint8_t>(gem.quality), static_cast<uint8_t>(WheelGemQuality_t::Greater));
		msg.add<uint16_t>(index++);
		msg.addByte(gem.locked ? 0x01 : 0x00);
		if (!isWinter) {
			msg.addByte(std::min<uint8_t>(static_cast<uint8_t>(gem.affinity), static_cast<uint8_t>(WheelGemAffinity_t::Purple)));
		}
		msg.addByte(quality);
		msg.addByte(static_cast<uint8_t>(gem.basicModifier1));
		if (quality >= static_cast<uint8_t>(WheelGemQuality_t::Regular)) {
			msg.addByte(static_cast<uint8_t>(gem.basicModifier2));
		}
		if (quality >= static_cast<uint8_t>(WheelGemQuality_t::Greater)) {
			auto supremeModifier = static_cast<uint8_t>(gem.supremeModifier);
			if (!isWinter && supremeModifier >= WHEEL_GEM_SUPREME_MODIFIER_COUNT_15_30) {
				// 15.30 clients throw on a supreme mod id they do not know (the Winter Update 2026 ones, 94+),
				// so they are shown as Dodge there. Display only, the gem keeps its real mod.
				supremeModifier = static_cast<uint8_t>(WheelGemSupremeModifier_t::General_Dodge);
			}
			msg.addByte(supremeModifier);
		}
	}
}

void PlayerWheel::addGradeModifiers(NetworkMessage &msg) const {
	msg.addByte(46); // Modifiers for all Vocations

	for (const auto &modPosition : modsBasicPosition) {
		const auto pos = static_cast<uint8_t>(modPosition);
		msg.addByte(pos);
		msg.addByte(m_basicGrades[pos]);
	}

	const auto vocationBaseId = m_player.getVocation()->getBaseId();
	const auto modsSupremeIt = modsSupremePositionByVocation.find(vocationBaseId);

	if (modsSupremeIt != modsSupremePositionByVocation.end()) {
		// Modifiers for specific per Vocations: 27 since the Winter Update 2026, 15.30 clients get their 23
		// (their client rejects the newer mod ids)
		const uint8_t maxModifier = m_player.isWinter2026() ? WHEEL_GEM_SUPREME_MODIFIER_COUNT : WHEEL_GEM_SUPREME_MODIFIER_COUNT_15_30;
		const auto &mods = modsSupremeIt->second.get();
		const auto count = std::ranges::count_if(mods, [maxModifier](const auto &modPosition) {
			return static_cast<uint8_t>(modPosition) < maxModifier;
		});
		msg.addByte(static_cast<uint8_t>(count));
		for (const auto &modPosition : mods) {
			const auto pos = static_cast<uint8_t>(modPosition);
			if (pos >= maxModifier) {
				continue;
			}
			msg.addByte(pos);
			msg.addByte(m_supremeGrades[pos]);
		}
	} else {
		msg.addByte(0);
		g_logger().error("[{}] vocation base id: {}", std::source_location::current().function_name(), m_player.getVocation()->getBaseId());
	}
}

void PlayerWheel::improveGemGrade(WheelFragmentType_t fragmentType, uint8_t pos) {
	uint16_t fragmentId = 0;
	uint32_t value = 0;
	uint8_t quantity = 0;
	uint8_t grade = 0;

	const size_t gradesSize = fragmentType == WheelFragmentType_t::Lesser ? m_basicGrades.size() : m_supremeGrades.size();
	if (pos >= gradesSize) {
		g_logger().warn("[{}] Player {} sent invalid gem modifier position {} (fragment type {})", __FUNCTION__, m_player.getName(), pos, static_cast<uint8_t>(fragmentType));
		return;
	}

	if (fragmentType == WheelFragmentType_t::Lesser) {
		grade = m_basicGrades[pos];
	} else {
		grade = m_supremeGrades[pos];
	}

	++grade;

	switch (fragmentType) {
		case WheelFragmentType_t::Lesser:
			fragmentId = ITEM_LESSER_FRAGMENT;
			std::tie(value, quantity) = getLesserGradeCost(grade);
			break;
		case WheelFragmentType_t::Greater:
			fragmentId = ITEM_GREATER_FRAGMENT;
			std::tie(value, quantity) = getGreaterGradeCost(grade);
			break;
		default:
			g_logger().error("[{}] Invalid Fragment Type: {}", std::source_location::current().function_name(), static_cast<uint8_t>(fragmentType));
			return;
	}

	if (value == 0 && quantity == 0) {
		g_logger().error("[{}] Player {} trying to upgrade gem to grade greater than 3", std::source_location::current().function_name(), m_player.getName());
		return;
	}

	if (!m_player.hasItemCountById(fragmentId, quantity, true)) {
		g_logger().error("[{}] Player {} does not have the required {} fragments with id {}", std::source_location::current().function_name(), m_player.getName(), quantity, fragmentId);
		return;
	}

	if (!g_game().removeMoney(m_player.getPlayer(), value, 0, true)) {
		g_logger().error("[{}] Failed to remove {} gold from player {}", std::source_location::current().function_name(), value, m_player.getName());
		return;
	}

	if (!m_player.removeItemCountById(fragmentId, quantity, true)) {
		g_logger().error("[{}] Failed to remove {} fragments with id {} from player {}", std::source_location::current().function_name(), quantity, fragmentId, m_player.getName());
		return;
	}

	if (fragmentType == WheelFragmentType_t::Lesser) {
		m_basicGrades[pos] = grade;
	} else {
		m_supremeGrades[pos] = grade;
	}

	m_modsMaxGrade += grade == 3 ? 1 : 0;

	loadPlayerBonusData();
	sendOpenWheelWindow(m_player.getID());
}

std::tuple<int, int> PlayerWheel::getLesserGradeCost(uint8_t grade) const {
	switch (grade) {
		case 1:
			return std::make_tuple(2000000, 5);
		case 2:
			return std::make_tuple(5000000, 15);
		case 3:
			return std::make_tuple(30000000, 30);
		default:
			return {};
	}
}

std::tuple<int, int> PlayerWheel::getGreaterGradeCost(uint8_t grade) const {
	switch (grade) {
		case 1:
			return std::make_tuple(5000000, 5);
		case 2:
			return std::make_tuple(12000000, 15);
		case 3:
			return std::make_tuple(75000000, 30);
		default:
			return {};
	}
}

void PlayerWheel::sendOpenWheelWindow(NetworkMessage &msg, uint32_t ownerId) {
	if (m_player.client && m_player.client->oldProtocol) {
		return;
	}

	msg.addByte(0x5F);
	const bool canUse = canOpenWheel();
	msg.add<uint32_t>(ownerId); // Player ID
	msg.addByte(canUse ? 1 : 0); // Can Use
	if (!canUse) {
		return;
	}

	addInitialGems();
	msg.addByte(getOptions(ownerId)); // Options
	msg.addByte(m_player.getPlayerVocationEnum()); // Vocation id

	msg.add<uint16_t>(getWheelPoints(false)); // Points (false param for not send extra points)
	msg.add<uint16_t>(getExtraPoints()); // Extra points
	for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
		msg.add<uint16_t>(getPointsBySlotType(slot));
	}
	addPromotionScrolls(msg);
	// The Way of The Monk Quest. The client reads a flag: 15.33 gets 0/1, 15.30 keeps the value it always got.
	if (m_player.isWinter2026()) {
		msg.addByte(hasMonkQuest() ? 0x01 : 0x00);
	} else {
		msg.addByte(hasMonkQuest() ? 20 : 0); // this fork uses 20, not upstream's 10
	}
	msg.add<uint16_t>(getExtraPointsFromHuntingTaskShop());
	addGems(msg);
	addGradeModifiers(msg);

	const auto &voc = m_player.getVocation();
	if (!voc) {
		g_logger().error("[{}] Failed to get vocation for player {}", __FUNCTION__, m_player.getName());
		return;
	}

	const auto totalLesserFragment = m_player.getItemTypeCount(ITEM_LESSER_FRAGMENT) + m_player.getStashItemCount(ITEM_LESSER_FRAGMENT);
	const auto totalGreaterFragment = m_player.getItemTypeCount(ITEM_GREATER_FRAGMENT) + m_player.getStashItemCount(ITEM_GREATER_FRAGMENT);

	m_player.client->sendResourceBalance(RESOURCE_BANK, m_player.getBankBalance());
	m_player.client->sendResourceBalance(RESOURCE_INVENTORY_MONEY, m_player.getMoney());
	m_player.client->sendResourceBalance(RESOURCE_LESSER_GEMS, m_player.getItemTypeCount(voc->getWheelGemId(WheelGemQuality_t::Lesser)));
	m_player.client->sendResourceBalance(RESOURCE_REGULAR_GEMS, m_player.getItemTypeCount(voc->getWheelGemId(WheelGemQuality_t::Regular)));
	m_player.client->sendResourceBalance(RESOURCE_GREATER_GEMS, m_player.getItemTypeCount(voc->getWheelGemId(WheelGemQuality_t::Greater)));
	m_player.client->sendResourceBalance(RESOURCE_LESSER_FRAGMENT, totalLesserFragment);
	m_player.client->sendResourceBalance(RESOURCE_GREATER_FRAGMENT, totalGreaterFragment);
}

void PlayerWheel::sendGiftOfLifeCooldown() const {
	if (!m_player.client || m_player.client->oldProtocol) {
		return;
	}

	NetworkMessage msg;
	msg.addByte(0x5E);
	msg.addByte(0x01); // Gift of life ID
	msg.addByte(0x00); // Cooldown ENUM
	msg.add<uint32_t>(getGiftOfCooldown());
	msg.add<uint32_t>(getGiftOfLifeTotalCooldown());
	// Checking if the cooldown if decreasing or it's stopped
	if (m_player.getZoneType() != ZONE_PROTECTION && m_player.hasCondition(CONDITION_INFIGHT)) {
		msg.addByte(0x01);
	} else {
		msg.addByte(0x00);
	}

	m_player.client->writeToOutputBuffer(msg);
}

bool PlayerWheel::checkSavePointsBySlotType(WheelSlots_t slotType, uint16_t points) {
	if (points > 0 && !canPlayerSelectPointOnSlot(slotType, false)) {
		g_logger().debug("[{}] Failed to save points: {}, from slot {}", __FUNCTION__, points, fmt::underlying(slotType));
		return false;
	}

	setPointsBySlotType(static_cast<uint8_t>(slotType), 0);

	const auto unusedPoints = getUnusedPoints();
	if (points > unusedPoints) {
		return false;
	}

	setPointsBySlotType(static_cast<uint8_t>(slotType), points);
	return true;
}

void PlayerWheel::saveSlotPointsHandleRetryErrors(std::vector<SlotInfo> &retryTable, int &errors) {
	std::vector<SlotInfo> temporaryTable;
	for (const auto &data : retryTable) {
		const auto saved = checkSavePointsBySlotType(static_cast<WheelSlots_t>(data.slot), data.points);
		if (saved) {
			errors--;
		} else {
			temporaryTable.emplace_back(data);
		}
	}
	retryTable = temporaryTable;
}

void PlayerWheel::saveSlotPointsOnPressSaveButton(NetworkMessage &msg) {
	if (m_player.client && m_player.client->oldProtocol) {
		return;
	}

	Benchmark bm_saveSlot;
	const auto slotSnapshot = m_wheelSlots;

	if (!canOpenWheel()) {
		return;
	}

	// Creates a vector to store slot information in order.
	std::vector<SlotInfo> sortedTable;
	// Iterates over all slots, getting the points for each slot from the message. If the slot points exceed
	for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
		auto slotPoints = msg.get<uint16_t>(); // Points per Slot
		auto maxPointsPerSlot = getMaxPointsPerSlot(static_cast<WheelSlots_t>(slot));
		if (slotPoints > maxPointsPerSlot) {
			m_player.sendTextMessage(MESSAGE_TRADE, "Something went wrong, try relogging and try again or contact and adminstrator");
			g_logger().error("[{}] possible manipulation of client package using unauthorized program", __FUNCTION__);
			g_logger().warn("Player: {}, error on slot: {}, total points: {}, max points: {}", m_player.getName(), slotPoints, slot, maxPointsPerSlot);
			return;
		}

		const auto order = g_game().getIOWheel()->getSlotPrioritaryOrder(static_cast<WheelSlots_t>(slot));
		if (order == -1) {
			continue;
		}

		// The slot information is then added to the vector in order.
		sortedTable.emplace_back(order, enumToValue(slot), slotPoints);
	}

	// After iterating over all slots, the vector is sorted according to the slot order.
	std::ranges::sort(sortedTable, [](const SlotInfo &a, const SlotInfo &b) {
		return a.order < b.order;
	});

	int errors = 0;
	std::vector<SlotInfo> sortedTableRetry;

	// Processes the vector in the correct order. If it is not possible to save points for a slot,
	for (const auto &data : sortedTable) {
		const auto canSave = checkSavePointsBySlotType(static_cast<WheelSlots_t>(data.slot), data.points);
		if (!canSave) {
			sortedTableRetry.emplace_back(data);
			errors++;
		}
	}

	// The slot data is added to a retry vector and the error counter is incremented.
	if (!sortedTableRetry.empty()) {
		int maxLoop = 0;
		// The function then enters an error loop to handle possible errors in the slot tree
		while (maxLoop <= 5) {
			maxLoop++;
			saveSlotPointsHandleRetryErrors(sortedTableRetry, errors);
		}
	}

	// If there is still data in the retry vector after the error loop, an error message is sent to the player.
	const bool slotSaveFailed = !sortedTableRetry.empty();
	if (slotSaveFailed) {
		m_wheelSlots = slotSnapshot;
		m_player.sendTextMessage(MESSAGE_TRADE, "Something went wrong, try relogging and try again");
		g_logger().error("[parseSaveWheel] Player '{}' tried to select a slot without the valid requirements", m_player.getName());
	}

	// Gem Vessels, validated against the points that were just saved
	//
	// KEPT FROM THIS FORK, NOT IN UPSTREAM PR #1103: the gem bytes are read off the packet
	// unconditionally so the stream position stays correct, but the MUTATION is skipped when the
	// slot save FAILED. A failed save (over-budget -- e.g. promotion scrolls/points bought from the
	// weekly store raised the budget at purchase time but a later recompute leaves spent > available)
	// restores the slot snapshot above, and for such a save the client's gem bytes can be
	// inconsistent. Applying them would write a wrong/empty vessel set and PERMANENTLY DELETE the
	// player's gems on the save that follows. Upstream drops this guard -- do not drop it here.
	if (m_player.isWinter2026()) {
		// 15.33: u8 vessel mask (bit 0x80 >> i = vessel i), then one u16 gem index per set bit in vessel order
		std::array<int32_t, WHEEL_GEM_VESSEL_COUNT> gemIndexes;
		gemIndexes.fill(-1);
		const uint8_t vesselMask = msg.getByte();
		for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT; ++vessel) {
			if ((vesselMask & (0x80 >> vessel)) == 0) {
				continue;
			}
			if (!msg.canRead(sizeof(uint16_t))) {
				break;
			}
			gemIndexes[vessel] = msg.get<uint16_t>();
		}
		if (!slotSaveFailed) {
			setVesselGems(gemIndexes);
		}
	} else {
		// 15.30: one optional gem per domain (green, red, blue, purple). Domains are gone, the gems go to vessels.
		std::vector<uint16_t> gemIndexes;
		for (uint8_t domain = 0; domain < 4; ++domain) {
			const bool hasGem = msg.getByte();
			if (!hasGem) {
				continue;
			}
			gemIndexes.emplace_back(msg.get<uint16_t>());
		}
		if (!slotSaveFailed) {
			setLegacyActiveGems(gemIndexes);
		}
	}

	// Player's bonus data is loaded, initialized, registered, and the function logs
	loadPlayerBonusData();

	sendOpenWheelWindow(m_player.getID());

	g_logger().debug("Player: {} is saved the all slots info in: {} milliseconds", m_player.getName(), bm_saveSlot.duration());
}

void PlayerWheel::loadActiveGems() {
	// KV `gems.vessels.<0..7>` holds the uuid of the gem in each vessel
	const auto vesselsKV = gemsKV()->scoped("vessels");
	for (auto &uuid : m_vesselGems) {
		uuid.clear();
	}

	for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT; ++vessel) {
		const auto uuidKV = vesselsKV->get(std::to_string(vessel));
		if (!uuidKV.has_value()) {
			continue;
		}

		const auto uuid = uuidKV->get<StringType>();
		const int32_t index = findRevealedGemIndex(uuid);
		if (index < 0 || m_revealedGems[index].quality != wheelVesselQuality[vessel] || isGemSocketed(uuid)) {
			continue;
		}

		m_vesselGems[vessel] = uuid;
	}

	migrateLegacyActiveGems();
}

void PlayerWheel::migrateLegacyActiveGems() {
	// Before the Winter Update 2026 one gem per domain was active (KV `gems.active.<Domain>`). Each of them
	// goes to the first free unlocked vessel of its quality, a gem that does not fit stays revealed and inactive.
	// The old keys are the migration marker: they are removed here together with the write of the vessel keys,
	// so the KV store saves both or none. After an unclean stop the keys are still there and this runs again,
	// which is safe because a gem that is already socketed is skipped and no vessel is ever cleared.
	const auto activeKV = gemsKV()->scoped("active");
	uint8_t migrated = 0;
	uint8_t unplaced = 0;
	for (const auto &affinity : magic_enum::enum_values<WheelGemAffinity_t>()) {
		const std::string key(magic_enum::enum_name(affinity));
		const auto uuidKV = activeKV->get(key);
		if (!uuidKV.has_value()) {
			continue;
		}

		const auto uuid = uuidKV->get<StringType>();
		activeKV->remove(key);

		const int32_t index = findRevealedGemIndex(uuid);
		if (index < 0) {
			continue;
		}

		++migrated;
		if (isGemSocketed(uuid)) {
			continue;
		}
		if (!placeGemInFreeVessel(m_revealedGems[index], m_vesselGems)) {
			++unplaced;
		}
	}

	if (migrated == 0) {
		return;
	}

	saveActiveGems();
	m_vesselMigrationNotice = true;
	m_vesselMigrationUnplaced = unplaced;
	// `migrated` counts every old active gem, including the ones that did not fit
	g_logger().info("[{}] Player {}: {} old active gems, {} placed in gem vessels, {} did not fit an unlocked vessel (unlocked vessels: {})", __FUNCTION__, m_player.getName(), migrated, migrated - unplaced, unplaced, getUnlockedVesselCount());
}

void PlayerWheel::sendVesselMigrationNotice() {
	m_vesselMigrationNotice = false;

	std::string message = "The Gem Atelier has changed: gems no longer belong to a domain and are placed in gem vessels. Your active gems were moved to your unlocked vessels.";
	if (m_vesselMigrationUnplaced > 0) {
		message += fmt::format(" {} of them did not fit an unlocked vessel of the same quality and {} now inactive. Fill more Gem Vessel slices in the Wheel of Destiny to unlock vessels.", static_cast<uint32_t>(m_vesselMigrationUnplaced), m_vesselMigrationUnplaced == 1 ? "is" : "are");
	}
	m_player.sendTextMessage(MESSAGE_EVENT_ADVANCE, message);
}

void PlayerWheel::saveActiveGems() const {
	if (!m_loadedFromStorage) {
		return;
	}

	const auto vesselsKV = gemsKV()->scoped("vessels");
	for (uint8_t vessel = 0; vessel < WHEEL_GEM_VESSEL_COUNT; ++vessel) {
		const std::string key = std::to_string(vessel);
		const auto &uuid = m_vesselGems[vessel];
		if (!uuid.empty()) {
			vesselsKV->set(key, uuid);
		} else {
			vesselsKV->remove(key);
		}
	}
}

void PlayerWheel::loadRevealedGems() {
	const auto unlockedGemUUIDs = gemsKV()->scoped("revealed")->keys();
	if (unlockedGemUUIDs.empty()) {
		return;
	}

	std::vector<std::string> sortedUnlockedGemGUIDs;
	for (const auto &uuid : unlockedGemUUIDs) {
		sortedUnlockedGemGUIDs.emplace_back(uuid);
	}

	std::ranges::sort(sortedUnlockedGemGUIDs, [](const std::string &a, const std::string &b) {
		if (std::ranges::all_of(a, ::isdigit) && std::ranges::all_of(b, ::isdigit)) {
			return std::stoull(a) < std::stoull(b);
		} else {
			return a < b;
		}
	});

	for (const auto &uuid : sortedUnlockedGemGUIDs) {
		auto gem = PlayerWheelGem::load(gemsKV(), uuid);
		if (!gem) {
			continue;
		}
		m_revealedGems.emplace_back(gem);
	}
}

void PlayerWheel::saveRevealedGems() const {
	if (!m_loadedFromStorage) {
		return;
	}

	for (const auto &gem : m_destroyedGems) {
		gem.remove(gemsKV());
	}

	for (const auto &gem : m_revealedGems) {
		gem.save(gemsKV());
	}
}

bool PlayerWheel::scrollAcquired(const std::string &scrollName) {
	auto it = std::ranges::find_if(m_unlockedScrolls, [&scrollName](const PromotionScroll &promotionScroll) {
		return scrollName == promotionScroll.name;
	});

	return it != m_unlockedScrolls.end();
}

bool PlayerWheel::unlockScroll(const std::string &scrollName) {
	if (scrollAcquired(scrollName)) {
		return false;
	}

	auto it = std::ranges::find_if(WheelOfDestinyPromotionScrolls, [&scrollName](const auto &scroll) {
		return scroll.name == scrollName;
	});

	if (it != WheelOfDestinyPromotionScrolls.end()) {
		m_unlockedScrolls.emplace_back(*it);
		return true;
	}

	return false;
}

void PlayerWheel::loadKVScrolls() {
	const auto &scrollKv = m_player.kv()->scoped("wheel-of-destiny")->scoped("scrolls");
	if (!scrollKv) {
		return;
	}

	for (const auto &[itemId, name, extraPoints] : WheelOfDestinyPromotionScrolls) {
		const auto scrollValue = scrollKv->get(name);
		if (scrollValue && scrollValue->get<bool>()) {
			m_unlockedScrolls.emplace_back(itemId, name, extraPoints);
		}
	}
}

void PlayerWheel::saveKVScrolls() const {
	const auto &scrollKv = m_player.kv()->scoped("wheel-of-destiny")->scoped("scrolls");
	if (!scrollKv) {
		return;
	}

	for (const auto &[itemId, name, extraPoints] : m_unlockedScrolls) {
		scrollKv->set(name, true);
	}
}

void PlayerWheel::loadKVHuntingTaskShopExtraPoints() {
	const auto &pointsKv = m_player.kv()->scoped("wheel-of-destiny");
	if (!pointsKv) {
		return;
	}

	const auto value = pointsKv->get("hunting-task-shop-extra-points");
	if (value && value.has_value()) {
		auto extraPoints = value->getNumber();
		m_extraPointsFromHuntingTaskShop = extraPoints > 0 ? static_cast<uint16_t>(extraPoints) : 0;
	}
}

void PlayerWheel::saveKVHuntingTaskShopExtraPoints() const {
	if (!m_loadedFromStorage) {
		return;
	}

	const auto &pointsKv = m_player.kv()->scoped("wheel-of-destiny");
	if (!pointsKv) {
		return;
	}

	pointsKv->set("hunting-task-shop-extra-points", m_extraPointsFromHuntingTaskShop);
}

void PlayerWheel::loadKVEliteBountyShopExtraPoints() {
	const auto &pointsKv = m_player.kv()->scoped("wheel-of-destiny");
	if (!pointsKv) {
		return;
	}

	const auto value = pointsKv->get("elite-bounty-shop-extra-points");
	if (value && value.has_value()) {
		auto extraPoints = value->getNumber();
		m_extraPointsFromEliteBountyShop = extraPoints > 0 ? static_cast<uint16_t>(extraPoints) : 0;
	}
}

void PlayerWheel::saveKVEliteBountyShopExtraPoints() const {
	if (!m_loadedFromStorage) {
		return;
	}

	const auto &pointsKv = m_player.kv()->scoped("wheel-of-destiny");
	if (!pointsKv) {
		return;
	}

	pointsKv->set("elite-bounty-shop-extra-points", m_extraPointsFromEliteBountyShop);
}

uint16_t PlayerWheel::getEliteBountyShopExtraPoints() const {
	// Not gated on level like getExtraPointsFromHuntingTaskShop: the shop counts what was bought
	return m_extraPointsFromEliteBountyShop;
}

void PlayerWheel::addEliteBountyShopExtraPoints(uint16_t amount) {
	const uint32_t total = static_cast<uint32_t>(m_extraPointsFromEliteBountyShop) + amount;
	m_extraPointsFromEliteBountyShop = static_cast<uint16_t>(std::min<uint32_t>(total, 50));
}

void PlayerWheel::loadKVModGrades() {
	for (const auto &modPosition : modsBasicPosition) {
		const auto pos = static_cast<uint8_t>(modPosition);
		auto gradeKV = gemsGradeKV(WheelFragmentType_t::Lesser, pos)->get("grade");

		if (gradeKV.has_value()) {
			uint8_t grade = gradeKV->get<IntType>();
			m_basicGrades[pos] = grade;
			m_modsMaxGrade += grade == 3 ? 1 : 0;
		}
	}

	const auto vocationBaseId = m_player.getVocation()->getBaseId();
	const auto modsSupremeIt = modsSupremePositionByVocation.find(vocationBaseId);
	if (modsSupremeIt != modsSupremePositionByVocation.end()) {
		for (const auto &modPosition : modsSupremeIt->second.get()) {
			const auto pos = static_cast<uint8_t>(modPosition);
			auto gradeKV = gemsGradeKV(WheelFragmentType_t::Greater, pos)->get("grade");

			if (gradeKV.has_value()) {
				uint8_t grade = gradeKV->get<IntType>();
				m_supremeGrades[pos] = grade;
				m_modsMaxGrade += grade == 3 ? 1 : 0;
			}
		}
	}
}

void PlayerWheel::saveKVModGrades() const {
	for (const auto &modPosition : modsBasicPosition) {
		const auto pos = static_cast<uint8_t>(modPosition);
		uint8_t grade = m_basicGrades[pos];
		if (grade > 0) {
			gemsGradeKV(WheelFragmentType_t::Lesser, pos)->set("grade", grade);
		}
	}

	const auto vocationBaseId = m_player.getVocation()->getBaseId();
	const auto modsSupremeIt = modsSupremePositionByVocation.find(vocationBaseId);
	if (modsSupremeIt != modsSupremePositionByVocation.end()) {
		for (const auto &modPosition : modsSupremeIt->second.get()) {
			const auto pos = static_cast<uint8_t>(modPosition);
			uint8_t grade = m_supremeGrades[pos];
			if (grade > 0) {
				gemsGradeKV(WheelFragmentType_t::Greater, pos)->set("grade", grade);
			}
		}
	}
}

/*
 * Functions for load and save player database informations
 */
void PlayerWheel::loadDBPlayerSlotPointsOnLogin() {
	// First step of the wheel loading (IOLoginDataLoad::loadPlayerInitializeSystem). Players loaded without it
	// (offline preload) hold no wheel data, saving them must not overwrite what is stored.
	m_loadedFromStorage = true;

	auto resultString = fmt::format("SELECT `slot` FROM `player_wheeldata` WHERE `player_id` = {}", m_player.getGUID());
	const DBResult_ptr &result = g_database().storeQuery(resultString);
	// Ignore if player not have nothing inserted in the table
	if (!result) {
		return;
	}

	unsigned long size;
	const auto attribute = result->getStream("slot", size);
	PropStream propStream;
	propStream.init(attribute, size);
	for (size_t i = 0; i < size; i++) {
		uint8_t slot;
		uint16_t points;
		if (propStream.read<uint8_t>(slot) && propStream.read<uint16_t>(points)) {
			setPointsBySlotType(slot, points);
			g_logger().debug("Player: {}, loaded points {} to slot {}", m_player.getName(), points, slot);
		}
	}
}

bool PlayerWheel::saveDBPlayerSlotPointsOnLogout() const {
	if (!m_loadedFromStorage) {
		return true;
	}

	DBInsert insertWheelData("INSERT INTO `player_wheeldata` (`player_id`, `slot`) VALUES ");
	insertWheelData.upsert({ "slot" });
	PropWriteStream stream;
	const auto wheelSlots = getSlots();
	for (uint8_t i = 1; i < wheelSlots.size(); ++i) {
		auto value = wheelSlots[i];

		stream.write<uint8_t>(i);
		stream.write<uint16_t>(value);
		g_logger().debug("Player: {}, saved points {} to slot {}", m_player.getName(), value, i);
	}

	size_t attributesSize;
	const char* attributes = stream.getStream(attributesSize);
	if (attributesSize > 0) {
		const auto query = fmt::format("{}, {}", m_player.getGUID(), g_database().escapeBlob(attributes, static_cast<uint32_t>(attributesSize)));
		if (!insertWheelData.addRow(query)) {
			g_logger().debug("[{}] failed to insert row data", __FUNCTION__);
			return false;
		}
	}

	if (!insertWheelData.execute()) {
		g_logger().debug("[{}] failed to execute database insert", __FUNCTION__);
		return false;
	}

	return true;
}

uint16_t PlayerWheel::getExtraPoints() const {
	if (m_player.getLevel() < 51) {
		return 0;
	}

	uint16_t totalBonus = 0;
	for (const auto &[itemId, name, extraPoints] : m_unlockedScrolls) {
		if (itemId == 0) {
			continue;
		}

		totalBonus += extraPoints;
	}

	// The Way of The Monk Quest
	if (hasMonkQuest()) {
		totalBonus += 10;
	}

	// Hunting Task Shop bonus promotion points
	totalBonus += m_extraPointsFromHuntingTaskShop;
	// Winter Update 2026: the separate pool bought with Elite Bounty Points
	totalBonus += m_extraPointsFromEliteBountyShop;

	return totalBonus;
}

uint16_t PlayerWheel::getExtraPointsFromHuntingTaskShop() const {
	if (m_player.getLevel() < 51) {
		return 0;
	}

	return m_extraPointsFromHuntingTaskShop;
}

void PlayerWheel::addExtraPointsFromHuntingTaskShop(uint16_t amount) {
	if (amount == 0) {
		return;
	}

	const uint32_t total = static_cast<uint32_t>(m_extraPointsFromHuntingTaskShop) + amount;
	m_extraPointsFromHuntingTaskShop = static_cast<uint16_t>(std::min<uint32_t>(total, std::numeric_limits<uint16_t>::max()));
}

uint16_t PlayerWheel::getWheelPoints(bool includeExtraPoints /* = true*/) const {
	const uint32_t level = m_player.getLevel();
	const uint32_t effLevel = level > m_minLevelToStartCountPoints ? level - m_minLevelToStartCountPoints : 0;
	uint32_t totalPoints = effLevel * m_pointsPerLevel;

	if (includeExtraPoints) {
		totalPoints += getExtraPoints();
	}

	return totalPoints;
}

void PlayerWheel::addInitialGems() {
	auto initialsGems = gemsKV()->get("initialGems");

	if (!initialsGems.has_value()) {
		for (auto gemAffinity : magic_enum::enum_values<WheelGemAffinity_t>()) {
			for (auto gemQuality : magic_enum::enum_values<WheelGemQuality_t>()) {
				if (gemQuality == WheelGemQuality_t::Greater) {
					continue;
				}

				PlayerWheelGem gem;
				gem.uuid = KV::generateUUID();
				gem.locked = false;
				gem.affinity = gemAffinity;
				gem.quality = gemQuality;

				gem.basicModifier1 = wheelGemBasicSlot1Allowed[uniform_random(0, wheelGemBasicSlot1Allowed.size() - 1)];
				gem.basicModifier2 = {};
				gem.supremeModifier = {};
				if (gemQuality >= WheelGemQuality_t::Regular) {
					gem.basicModifier2 = selectBasicModifier2(gem.basicModifier1);
				}
				gem.save(gemsKV());
			}
		}
		gemsKV()->set("initialGems", true);
	}
}

bool PlayerWheel::canOpenWheel() const {
	// Vocation check
	if (m_player.getPlayerVocationEnum() == Vocation_t::VOCATION_NONE) {
		return false;
	}

	// Level check, This is hardcoded on the client, cannot be changed
	if (m_player.getLevel() <= 50) {
		return false;
	}

	if (!m_player.isPremium()) {
		return false;
	}

	if (!m_player.isPromoted()) {
		return false;
	}

	return true;
}

uint8_t PlayerWheel::getOptions(uint32_t ownerId) const {
	// 0: Cannot change points.
	// 1: Can increase and decrease points.
	// 2: Can increase points but cannot decrease id.

	// Validate the owner id
	if (m_player.getID() != ownerId) {
		return 0;
	}

	// Check if is in the temple range (we assume the temple is within the range of 10 sqms)
	if (m_player.getZoneType() == ZONE_PROTECTION) {
		for (const auto &[townid, town] : g_game().map.towns.getTowns()) {
			if (Position::areInRange<1, 10>(town->getTemplePosition(), m_player.getPosition())) {
				return 1;
			}
		}
	}

	return 2;
}

bool PlayerWheel::canSelectSlotFullOrPartial(WheelSlots_t slot) const {
	if (getPointsBySlotType(slot) == getMaxPointsPerSlot(slot)) {
		g_logger().debug("[{}] points on slot {}, max points {}", __FUNCTION__, getPointsBySlotType(slot), getMaxPointsPerSlot(slot));
		return true;
	}
	g_logger().debug("[{}] slot {} is not full", __FUNCTION__, fmt::underlying(slot));
	return false;
}

uint8_t PlayerWheel::getMaxPointsPerSlot(WheelSlots_t slot) const {
	if (slot == WheelSlots_t::SLOT_BLUE_50 || slot == WheelSlots_t::SLOT_RED_50 || slot == WheelSlots_t::SLOT_PURPLE_50 || slot == WheelSlots_t::SLOT_GREEN_50) {
		return 50u;
	}

	if (slot == WheelSlots_t::SLOT_GREEN_TOP_75 || slot == WheelSlots_t::SLOT_GREEN_BOTTOM_75 || slot == WheelSlots_t::SLOT_RED_TOP_75 || slot == WheelSlots_t::SLOT_RED_BOTTOM_75 || slot == WheelSlots_t::SLOT_PURPLE_TOP_75 || slot == WheelSlots_t::SLOT_PURPLE_BOTTOM_75 || slot == WheelSlots_t::SLOT_BLUE_TOP_75 || slot == WheelSlots_t::SLOT_BLUE_BOTTOM_75) {
		return 75u;
	}

	if (slot == WheelSlots_t::SLOT_GREEN_BOTTOM_100 || slot == WheelSlots_t::SLOT_GREEN_MIDDLE_100 || slot == WheelSlots_t::SLOT_GREEN_TOP_100 || slot == WheelSlots_t::SLOT_RED_BOTTOM_100 || slot == WheelSlots_t::SLOT_RED_MIDDLE_100 || slot == WheelSlots_t::SLOT_RED_TOP_100 || slot == WheelSlots_t::SLOT_PURPLE_BOTTOM_100 || slot == WheelSlots_t::SLOT_PURPLE_MIDDLE_100 || slot == WheelSlots_t::SLOT_PURPLE_TOP_100 || slot == WheelSlots_t::SLOT_BLUE_BOTTOM_100 || slot == WheelSlots_t::SLOT_BLUE_MIDDLE_100 || slot == WheelSlots_t::SLOT_BLUE_TOP_100) {
		return 100u;
	}

	if (slot == WheelSlots_t::SLOT_GREEN_TOP_150 || slot == WheelSlots_t::SLOT_GREEN_BOTTOM_150 || slot == WheelSlots_t::SLOT_RED_TOP_150 || slot == WheelSlots_t::SLOT_RED_BOTTOM_150 || slot == WheelSlots_t::SLOT_PURPLE_TOP_150 || slot == WheelSlots_t::SLOT_PURPLE_BOTTOM_150 || slot == WheelSlots_t::SLOT_BLUE_TOP_150 || slot == WheelSlots_t::SLOT_BLUE_BOTTOM_150) {
		return 150u;
	}

	if (slot == WheelSlots_t::SLOT_GREEN_200 || slot == WheelSlots_t::SLOT_RED_200 || slot == WheelSlots_t::SLOT_PURPLE_200 || slot == WheelSlots_t::SLOT_BLUE_200) {
		return 200u;
	}

	g_logger().error("[{}] player: {}, is trying to use unknown slot: {}", __FUNCTION__, m_player.getName(), fmt::underlying(slot));
	return 0u;
}

void PlayerWheel::resetPlayerData() {
	m_playerBonusData = PlayerWheelMethodsBonusData();

	resetUpgradedSpells();
	resetResistance();
	resetStats();
	resetRevelationState();
}

void PlayerWheel::initializePlayerData() {
	if (m_player.client && m_player.client->oldProtocol) {
		return;
	}

	loadPlayerBonusData();
}

void PlayerWheel::setPlayerCombatStats(CombatType_t type, int32_t leechAmount) {
	if (type == COMBAT_LIFEDRAIN) {
		if (leechAmount > 0) {
			addStat(WheelStat_t::LIFE_LEECH, leechAmount);
		} else {
			addStat(WheelStat_t::LIFE_LEECH, 0);
		}
	} else if (type == COMBAT_MANADRAIN) {
		if (leechAmount > 0) {
			addStat(WheelStat_t::MANA_LEECH, leechAmount);
		} else {
			addStat(WheelStat_t::MANA_LEECH, 0);
		}
	}
}

void PlayerWheel::reloadPlayerData() const {
	// Maybe it's not really necessary, but it doesn't hurt to validate
	if (!m_player.getTile()) {
		return;
	}

	m_player.sendSkills();
	m_player.sendStats();
	m_player.sendBasicData();
	sendGiftOfLifeCooldown();
	g_game().reloadCreature(m_player.getPlayer());
}

void PlayerWheel::registerPlayerBonusData() {
	addStat(WheelStat_t::HEALTH, m_playerBonusData.stats.health);
	addStat(WheelStat_t::MANA, m_playerBonusData.stats.mana);
	addStat(WheelStat_t::CAPACITY, m_playerBonusData.stats.capacity);
	addStat(WheelStat_t::MITIGATION, m_playerBonusData.mitigation * 100);
	addStat(WheelStat_t::DAMAGE, m_playerBonusData.stats.damage);
	addStat(WheelStat_t::HEALING, m_playerBonusData.stats.healing);

	// Skills
	addStat(WheelStat_t::MELEE, m_playerBonusData.skills.melee);
	addStat(WheelStat_t::DISTANCE, m_playerBonusData.skills.distance);
	addStat(WheelStat_t::MAGIC, m_playerBonusData.skills.magic);
	addStat(WheelStat_t::FIST, m_playerBonusData.skills.fist);

	// Leech
	setPlayerCombatStats(COMBAT_LIFEDRAIN, m_playerBonusData.leech.lifeLeech * 100);
	setPlayerCombatStats(COMBAT_MANADRAIN, m_playerBonusData.leech.manaLeech * 100);

	// Instant
	setSpellInstant("Battle Instinct", m_playerBonusData.instant.battleInstinct);
	setSpellInstant("Battle Healing", m_playerBonusData.instant.battleHealing);
	setSpellInstant("Positional Tactics", m_playerBonusData.instant.positionalTactics);
	setSpellInstant("Ballistic Mastery", m_playerBonusData.instant.ballisticMastery);
	setSpellInstant("Healing Link", m_playerBonusData.instant.healingLink);
	setSpellInstant("Runic Mastery", m_playerBonusData.instant.runicMastery);
	setSpellInstant("Focus Mastery", m_playerBonusData.instant.focusMastery);
	setSpellInstant("Guiding Presence", m_playerBonusData.instant.guidingPresence);
	setSpellInstant("Sanctuary", m_playerBonusData.instant.sanctuary);

	// Stages (Revelation)
	if (m_playerBonusData.stages.combatMastery > 0) {
		for (int i = 0; i < m_playerBonusData.stages.combatMastery; ++i) {
			setSpellInstant("Combat Mastery", true);
		}
	} else {
		setSpellInstant("Combat Mastery", false);
	}

	if (m_playerBonusData.stages.giftOfLife > 0) {
		for (int i = 0; i < m_playerBonusData.stages.giftOfLife; ++i) {
			setSpellInstant("Gift of Life", true);
		}
	} else {
		setSpellInstant("Gift of Life", false);
	}

	if (m_playerBonusData.stages.blessingOfTheGrove > 0) {
		for (int i = 0; i < m_playerBonusData.stages.blessingOfTheGrove; ++i) {
			setSpellInstant("Blessing of the Grove", true);
		}
	} else {
		setSpellInstant("Blessing of the Grove", false);
	}

	if (m_playerBonusData.stages.divineEmpowerment > 0) {
		for (int i = 0; i < m_playerBonusData.stages.divineEmpowerment; ++i) {
			setSpellInstant("Divine Empowerment", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 4 * 1000;

		if (m_playerBonusData.stages.divineEmpowerment >= 2) {
			addSpellBonus("Divine Empowerment", bonus);
		}
		if (m_playerBonusData.stages.divineEmpowerment >= 3) {
			addSpellBonus("Divine Empowerment", bonus);
		}
	} else {
		setSpellInstant("Divine Empowerment", false);
	}

	if (m_playerBonusData.stages.divineGrenade > 0) {
		for (int i = 0; i < m_playerBonusData.stages.divineGrenade; ++i) {
			setSpellInstant("Divine Grenade", true);
		}
		if (m_playerBonusData.stages.divineGrenade >= 2) {
			WheelSpells::Bonus bonus;
			bonus.decrease.cooldown = 6 * 1000;
			addSpellBonus("Divine Grenade", bonus);
		}
		if (m_playerBonusData.stages.divineGrenade >= 3) {
			WheelSpells::Bonus bonus;
			bonus.decrease.cooldown = 4 * 1000;
			addSpellBonus("Divine Grenade", bonus);
		}
	} else {
		setSpellInstant("Divine Grenade", false);
	}

	if (m_playerBonusData.stages.drainBody > 0) {
		for (int i = 0; i < m_playerBonusData.stages.drainBody; ++i) {
			setSpellInstant("Drain Body", true);
		}
	} else {
		setSpellInstant("Drain Body", false);
	}
	if (m_playerBonusData.stages.beamMastery > 0) {
		m_beamMasterySpells.emplace("Energy Beam");
		m_beamMasterySpells.emplace("Great Death Beam");
		m_beamMasterySpells.emplace("Great Energy Beam");
		for (int i = 0; i < m_playerBonusData.stages.beamMastery; ++i) {
			setSpellInstant("Beam Mastery", true);
		}
		WheelSpells::Bonus deathBeamBonus;
		deathBeamBonus.decrease.cooldown = 2 * 1000;
		deathBeamBonus.increase.damage = 6;
		if (m_playerBonusData.stages.beamMastery >= 2) {
			addSpellBonus("Great Death Beam", deathBeamBonus);
		}
		if (m_playerBonusData.stages.beamMastery >= 3) {
			addSpellBonus("Great Death Beam", deathBeamBonus);
		}
	} else {
		setSpellInstant("Beam Mastery", false);
	}

	if (m_playerBonusData.stages.twinBurst > 0) {
		for (int i = 0; i < m_playerBonusData.stages.twinBurst; ++i) {
			setSpellInstant("Twin Burst", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 4 * 1000;
		bonus.decrease.secondaryGroupCooldown = 4 * 1000;
		if (m_playerBonusData.stages.twinBurst >= 2) {
			addSpellBonus("Ice Burst", bonus);
			addSpellBonus("Terra Burst", bonus);
		}
		if (m_playerBonusData.stages.twinBurst >= 3) {
			addSpellBonus("Ice Burst", bonus);
			addSpellBonus("Terra Burst", bonus);
		}
	} else {
		setSpellInstant("Twin Burst", false);
	}

	if (m_playerBonusData.stages.executionersThrow > 0) {
		for (int i = 0; i < m_playerBonusData.stages.executionersThrow; ++i) {
			setSpellInstant("Executioner's Throw", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 4 * 1000;
		if (m_playerBonusData.stages.executionersThrow >= 2) {
			addSpellBonus("Executioner's Throw", bonus);
		}
		if (m_playerBonusData.stages.executionersThrow >= 3) {
			addSpellBonus("Executioner's Throw", bonus);
		}
	} else {
		setSpellInstant("Executioner's Throw", false);
	}

	if (m_playerBonusData.stages.spiritualOutburst > 0) {
		for (int i = 0; i < m_playerBonusData.stages.spiritualOutburst; ++i) {
			setSpellInstant("Spiritual Outburst", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 4 * 1000;
		if (m_playerBonusData.stages.spiritualOutburst >= 2) {
			addSpellBonus("Spiritual Outburst", bonus);
		}
		if (m_playerBonusData.stages.spiritualOutburst >= 3) {
			addSpellBonus("Spiritual Outburst", bonus);
		}
	} else {
		setSpellInstant("Spiritual Outburst", false);
	}

	if (m_playerBonusData.stages.ascetic > 0) {
		for (int i = 0; i < m_playerBonusData.stages.ascetic; ++i) {
			setSpellInstant("Ascetic", true);
		}
	} else {
		setSpellInstant("Ascetic", false);
	}

	// Avatar
	if (m_playerBonusData.avatar.light > 0) {
		for (int i = 0; i < m_playerBonusData.avatar.light; ++i) {
			setSpellInstant("Avatar of Light", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 30 * 60 * 1000; // 30 minutes

		if (m_playerBonusData.avatar.light >= 2) {
			addSpellBonus("Avatar of Light", bonus);
		}
		if (m_playerBonusData.avatar.light >= 3) {
			addSpellBonus("Avatar of Light", bonus);
		}
	} else {
		setSpellInstant("Avatar of Light", false);
	}

	if (m_playerBonusData.avatar.nature > 0) {
		for (int i = 0; i < m_playerBonusData.avatar.nature; ++i) {
			setSpellInstant("Avatar of Nature", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 30 * 60 * 1000; // 30 minutes

		if (m_playerBonusData.avatar.nature >= 2) {
			addSpellBonus("Avatar of Nature", bonus);
		}
		if (m_playerBonusData.avatar.nature >= 3) {
			addSpellBonus("Avatar of Nature", bonus);
		}
	} else {
		setSpellInstant("Avatar of Nature", false);
	}

	if (m_playerBonusData.avatar.steel > 0) {
		for (int i = 0; i < m_playerBonusData.avatar.steel; ++i) {
			setSpellInstant("Avatar of Steel", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 30 * 60 * 1000; // 30 minutes
		if (m_playerBonusData.avatar.steel >= 2) {
			addSpellBonus("Avatar of Steel", bonus);
		}
		if (m_playerBonusData.avatar.steel >= 3) {
			addSpellBonus("Avatar of Steel", bonus);
		}
	} else {
		setSpellInstant("Avatar of Steel", false);
	}

	if (m_playerBonusData.avatar.storm > 0) {
		for (int i = 0; i < m_playerBonusData.avatar.storm; ++i) {
			setSpellInstant("Avatar of Storm", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 30 * 60 * 1000; // 30 minutes
		if (m_playerBonusData.avatar.storm >= 2) {
			addSpellBonus("Avatar of Storm", bonus);
		}
		if (m_playerBonusData.avatar.storm >= 3) {
			addSpellBonus("Avatar of Storm", bonus);
		}
	} else {
		setSpellInstant("Avatar of Storm", false);
	}

	if (m_playerBonusData.avatar.balance > 0) {
		for (int i = 0; i < m_playerBonusData.avatar.balance; ++i) {
			setSpellInstant("Avatar of Balance", true);
		}
		WheelSpells::Bonus bonus;
		bonus.decrease.cooldown = 30 * 60 * 1000; // 30 minutes
		if (m_playerBonusData.avatar.balance >= 2) {
			addSpellBonus("Avatar of Balance", bonus);
		}
		if (m_playerBonusData.avatar.balance >= 3) {
			addSpellBonus("Avatar of Balance", bonus);
		}
	} else {
		setSpellInstant("Avatar of Balance", false);
	}

	for (const auto &spell : m_playerBonusData.spells) {
		upgradeSpell(spell);
	}

	if (m_player.getHealth() > m_player.getMaxHealth()) {
		m_player.health = std::min<int32_t>(m_player.getMaxHealth(), m_player.healthMax);
		g_game().addCreatureHealth(m_player.getPlayer());
	}

	if (m_player.getMana() > m_player.getMaxMana()) {
		int32_t difference = m_player.getMana() - m_player.getMaxMana();
		m_player.changeMana(-difference);
	}

	onThink(false); // Not forcing the reload
	reloadPlayerData();
}

void PlayerWheel::loadPlayerBonusData() {
	// Check if the player can use the wheel, otherwise we dont need to do unnecessary loops and checks
	if (!canOpenWheel()) {
		return;
	}

	// Reset data to prevent stats from accumulating
	resetPlayerData();
	// Initialize the relevant IOWheel data in the PlayerWheel
	loadDedicationAndConvictionPerks();
	applyFragmentWorkshopBonus();
	loadRevelationPerks();

	registerPlayerBonusData();

	printPlayerWheelMethodsBonusData(m_playerBonusData);

	// After wheel bonus reload, refresh CIP spell UI for grades that alter
	// area / targets / duration (S 0x60 SpellDataModification).
	sendSpellDataModifications();
}

void PlayerWheel::applyFragmentWorkshopBonus() {
	// Winter Update 2026: every grade step of a mod (I to IV, stored as 0 to 3) gives +5 health, mana and capacity
	int32_t gradeSteps = 0;
	for (const auto &modPosition : modsBasicPosition) {
		gradeSteps += std::min<uint8_t>(m_basicGrades[static_cast<uint8_t>(modPosition)], 3);
	}

	const auto modsSupremeIt = modsSupremePositionByVocation.find(m_player.getVocation()->getBaseId());
	if (modsSupremeIt != modsSupremePositionByVocation.end()) {
		for (const auto &modPosition : modsSupremeIt->second.get()) {
			gradeSteps += std::min<uint8_t>(m_supremeGrades[static_cast<uint8_t>(modPosition)], 3);
		}
	}

	m_playerBonusData.stats.health += gradeSteps * 5;
	m_playerBonusData.stats.mana += gradeSteps * 5;
	m_playerBonusData.stats.capacity += gradeSteps * 5;
}

void PlayerWheel::printPlayerWheelMethodsBonusData(const PlayerWheelMethodsBonusData &bonusData) const {
	g_logger().debug("Initializing print of WhelPlayerBonusData informations for player {}", m_player.getName());

	g_logger().debug("Stats:");
	if (bonusData.stats.health > 0) {
		g_logger().debug("  health: {}", bonusData.stats.health);
	}
	if (bonusData.stats.mana > 0) {
		g_logger().debug("  mana: {}", bonusData.stats.mana);
	}
	if (bonusData.stats.capacity > 0) {
		g_logger().debug("  capacity: {}", bonusData.stats.capacity);
	}
	if (bonusData.stats.damage > 0) {
		g_logger().debug("  damage: {}", bonusData.stats.damage);
	}
	if (bonusData.stats.healing > 0) {
		g_logger().debug("  healing: {}", bonusData.stats.healing);
	}

	g_logger().debug("Unlocked gem vessels: {}", getUnlockedVesselCount());

	g_logger().debug("Revelation Mastery:");
	for (size_t i = 0; i < bonusData.revelationMasteryPoints.size(); ++i) {
		const auto points = bonusData.revelationMasteryPoints[i];
		if (points == 0) {
			continue;
		}

		const auto affinity = static_cast<WheelGemAffinity_t>(i);
		std::string affinityName(magic_enum::enum_name(affinity));
		g_logger().debug("  Domain: {} points: {}", affinityName, points);
	}

	g_logger().debug("Skills:");
	if (bonusData.skills.melee > 0) {
		g_logger().debug("  melee: {}", bonusData.skills.melee);
	}
	if (bonusData.skills.distance > 0) {
		g_logger().debug("  distance: {}", bonusData.skills.distance);
	}
	if (bonusData.skills.magic > 0) {
		g_logger().debug("  magic: {}", bonusData.skills.magic);
	}
	if (bonusData.skills.fist > 0) {
		g_logger().debug("  fist: {}", bonusData.skills.fist);
	}

	g_logger().debug("Leech:");
	if (bonusData.leech.manaLeech > 0) {
		g_logger().debug("  manaLeech: {}", bonusData.leech.manaLeech);
	}
	if (bonusData.leech.lifeLeech > 0) {
		g_logger().debug("  lifeLeech: {}", bonusData.leech.lifeLeech);
	}

	g_logger().debug("Instant:");
	if (bonusData.instant.battleInstinct) {
		g_logger().debug("  battleInstinct: {}", bonusData.instant.battleInstinct);
	}
	if (bonusData.instant.battleHealing) {
		g_logger().debug("  battleHealing: {}", bonusData.instant.battleHealing);
	}
	if (bonusData.instant.positionalTactics) {
		g_logger().debug("  positionalTactics: {}", bonusData.instant.positionalTactics);
	}
	if (bonusData.instant.ballisticMastery) {
		g_logger().debug("  ballisticMastery: {}", bonusData.instant.ballisticMastery);
	}
	if (bonusData.instant.healingLink) {
		g_logger().debug("  healingLink: {}", bonusData.instant.healingLink);
	}
	if (bonusData.instant.runicMastery) {
		g_logger().debug("  runicMastery: {}", bonusData.instant.runicMastery);
	}
	if (bonusData.instant.focusMastery) {
		g_logger().debug("  focusMastery: {}", bonusData.instant.focusMastery);
	}
	if (bonusData.instant.guidingPresence) {
		g_logger().debug("  guidingPresence: {}", bonusData.instant.guidingPresence);
	}
	if (bonusData.instant.sanctuary) {
		g_logger().debug("  sanctuary: {}", bonusData.instant.sanctuary);
	}

	g_logger().debug("Stages:");
	if (bonusData.stages.combatMastery > 0) {
		g_logger().debug("  combatMastery: {}", bonusData.stages.combatMastery);
	}
	if (bonusData.stages.giftOfLife > 0) {
		g_logger().debug("  giftOfLife: {}", bonusData.stages.giftOfLife);
	}
	if (bonusData.stages.divineEmpowerment > 0) {
		g_logger().debug("  divineEmpowerment: {}", bonusData.stages.divineEmpowerment);
	}
	if (bonusData.stages.divineGrenade > 0) {
		g_logger().debug("  divineGrenade: {}", bonusData.stages.divineGrenade);
	}
	if (bonusData.stages.blessingOfTheGrove > 0) {
		g_logger().debug("  blessingOfTheGrove: {}", bonusData.stages.blessingOfTheGrove);
	}
	if (bonusData.stages.drainBody > 0) {
		g_logger().debug("  drainBody: {}", bonusData.stages.drainBody);
	}
	if (bonusData.stages.beamMastery > 0) {
		g_logger().debug("  beamMastery: {}", bonusData.stages.beamMastery);
	}
	if (bonusData.stages.twinBurst > 0) {
		g_logger().debug("  twinBurst: {}", bonusData.stages.twinBurst);
	}
	if (bonusData.stages.executionersThrow > 0) {
		g_logger().debug("  executionersThrow: {}", bonusData.stages.executionersThrow);
	}
	if (bonusData.stages.spiritualOutburst > 0) {
		g_logger().debug("  spiritualOutburst: {}", bonusData.stages.spiritualOutburst);
	}
	if (bonusData.stages.ascetic > 0) {
		g_logger().debug("  ascetic: {}", bonusData.stages.ascetic);
	}

	g_logger().debug("Avatar:");
	if (bonusData.avatar.light > 0) {
		g_logger().debug("  light: {}", bonusData.avatar.light);
	}
	if (bonusData.avatar.nature > 0) {
		g_logger().debug("  nature: {}", bonusData.avatar.nature);
	}
	if (bonusData.avatar.steel > 0) {
		g_logger().debug("  steel: {}", bonusData.avatar.steel);
	}
	if (bonusData.avatar.storm > 0) {
		g_logger().debug("  storm: {}", bonusData.avatar.storm);
	}

	if (bonusData.momentum > 0) {
		g_logger().debug("bonus: {}", bonusData.momentum);
	}

	if (bonusData.mitigation > 0) {
		g_logger().debug("mitigation: {}", bonusData.mitigation);
	}

	const auto &spellsVector = bonusData.spells;
	if (!spellsVector.empty()) {
		g_logger().debug("Spells:");
		for (const auto &spell : spellsVector) {
			g_logger().debug("  {}", spell);
		}
	}

	g_logger().debug("Print of player data finished!");
}

void PlayerWheel::loadDedicationAndConvictionPerks() {
	using VocationBonusFunction = std::function<void(const std::shared_ptr<Player> &, uint16_t, uint8_t, PlayerWheelMethodsBonusData &)>;
	const auto &wheelFunctions = g_game().getIOWheel()->getWheelMapFunctions();
	const auto vocationCipId = m_player.getPlayerVocationEnum();
	if (vocationCipId < VOCATION_KNIGHT_CIP || vocationCipId > VOCATION_MONK_CIP) {
		return;
	}

	for (auto slot : magic_enum::enum_values<WheelSlots_t>()) {
		const uint16_t points = getPointsBySlotType(slot);
		if (points > 0) {
			VocationBonusFunction internalData = nullptr;
			auto it = wheelFunctions.find(slot);
			if (it != wheelFunctions.end()) {
				internalData = it->second;
			}
			if (internalData) {
				internalData(m_player.getPlayer(), points, vocationCipId, m_playerBonusData);
			}
		}
	}
}

void PlayerWheel::addSpellToVector(const std::string &spellName) {
	m_playerBonusData.spells.emplace_back(spellName);
}

void PlayerWheel::loadRevelationPerks() {
	processActiveGems();
	applyStageBonuses();
}

void PlayerWheel::resetRevelationState() {
	// First we reset the information
	resetRevelationBonus();
	if (!m_modifierContext) {
		m_modifierContext = std::make_unique<WheelModifierContext>(*this, static_cast<Vocation_t>(m_player.getVocation()->getFromVocation()));
	}
	m_modifierContext->resetStrategies();
	m_spellsBonuses.clear();
}

void PlayerWheel::processActiveGems() {
	auto activeGems = getActiveGems();
	std::string playerName = m_player.getName();
	for (const auto &[uuid, locked, affinity, quality, basicModifier1, basicModifier2, supremeModifier] : activeGems) {
		if (uuid.empty()) {
			g_logger().error("[{}] Player {} has an empty gem uuid", __FUNCTION__, playerName);
			continue;
		}

		// Vessel Resonance is gone: a gem in an unlocked vessel (getActiveGems) gives all of its mods
		{
			uint8_t grade = getGemGrade(WheelFragmentType_t::Lesser, static_cast<uint8_t>(basicModifier1));
			std::string modifierName(magic_enum::enum_name(basicModifier1));
			g_logger().debug("[{}] Adding basic modifier 1 {} to player {} from {} gem affinity {}", __FUNCTION__, modifierName, playerName, magic_enum::enum_name(quality), magic_enum::enum_name(affinity));
			m_modifierContext->addStrategies(basicModifier1, grade);
		}
		if (quality >= WheelGemQuality_t::Regular) {
			uint8_t grade = getGemGrade(WheelFragmentType_t::Lesser, static_cast<uint8_t>(basicModifier2));
			std::string modifierName(magic_enum::enum_name(basicModifier2));
			g_logger().debug("[{}] Adding basic modifier 2 {} to player {} from {} gem affinity {}", __FUNCTION__, modifierName, playerName, magic_enum::enum_name(quality), magic_enum::enum_name(affinity));
			m_modifierContext->addStrategies(basicModifier2, grade);
		}
		if (quality >= WheelGemQuality_t::Greater) {
			uint8_t grade = getGemGrade(WheelFragmentType_t::Greater, static_cast<uint8_t>(supremeModifier));
			std::string modifierName(magic_enum::enum_name(supremeModifier));
			g_logger().debug("[{}] Adding supreme modifier {} to player {} from {} gem affinity {}", __FUNCTION__, modifierName, playerName, magic_enum::enum_name(quality), magic_enum::enum_name(affinity));
			m_modifierContext->addStrategies(supremeModifier, grade);
		}
	}

	g_logger().debug("[{}] active gems: {} ", __FUNCTION__, activeGems.size());
	m_modifierContext->executeStrategies();
}

void PlayerWheel::applyStageBonuses() {
	applyStageBonusForColor("green");
	applyStageBonusForColor("red");
	applyStageBonusForColor("purple");
	applyStageBonusForColor("blue");
}

void PlayerWheel::applyStageBonusForColor(const std::string &color) {
	WheelStageEnum_t stageEnum = getPlayerSliceStage(color);
	if (stageEnum == WheelStageEnum_t::NONE) {
		return;
	}

	const auto &[statsDamage, statsHealing] = g_game().getIOWheel()->getRevelationStatByStage(stageEnum);
	m_playerBonusData.stats.damage += statsDamage;
	m_playerBonusData.stats.healing += statsHealing;

	auto stageValue = static_cast<uint8_t>(stageEnum);
	auto vocationEnum = static_cast<Vocation_t>(m_player.getPlayerVocationEnum());
	if (color == "green") {
		m_playerBonusData.stages.giftOfLife = stageValue;
	} else if (color == "red") {
		applyRedStageBonus(stageValue, vocationEnum);
	} else if (color == "purple") {
		applyPurpleStageBonus(stageValue, vocationEnum);
	} else if (color == "blue") {
		applyBlueStageBonus(stageValue, vocationEnum);
	}
}

void PlayerWheel::applyRedStageBonus(uint8_t stageValue, Vocation_t vocationEnum) {
	if (vocationEnum == Vocation_t::VOCATION_DRUID_CIP) {
		m_playerBonusData.stages.blessingOfTheGrove = stageValue;
	} else if (vocationEnum == Vocation_t::VOCATION_KNIGHT_CIP) {
		m_playerBonusData.stages.executionersThrow = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Executioner's Throw");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_SORCERER_CIP) {
		m_playerBonusData.stages.beamMastery = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Great Death Beam");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_PALADIN_CIP) {
		m_playerBonusData.stages.divineGrenade = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Divine Grenade");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_MONK_CIP) {
		m_playerBonusData.stages.spiritualOutburst = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Spiritual Outburst");
		}
	}
}

void PlayerWheel::applyPurpleStageBonus(uint8_t stageValue, Vocation_t vocationEnum) {
	if (vocationEnum == Vocation_t::VOCATION_KNIGHT_CIP) {
		m_playerBonusData.avatar.steel = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Avatar of Steel");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_PALADIN_CIP) {
		m_playerBonusData.avatar.light = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Avatar of Light");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_DRUID_CIP) {
		m_playerBonusData.avatar.nature = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Avatar of Nature");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_SORCERER_CIP) {
		m_playerBonusData.avatar.storm = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Avatar of Storm");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_MONK_CIP) {
		m_playerBonusData.avatar.balance = stageValue;
		for (uint8_t i = 0; i < stageValue; ++i) {
			addSpellToVector("Avatar of Balance");
		}
	}
}

void PlayerWheel::applyBlueStageBonus(uint8_t stageValue, Vocation_t vocationEnum) {
	if (vocationEnum == Vocation_t::VOCATION_KNIGHT_CIP) {
		m_playerBonusData.stages.combatMastery = stageValue;
	} else if (vocationEnum == Vocation_t::VOCATION_SORCERER_CIP) {
		m_playerBonusData.stages.drainBody = stageValue;
		for (uint8_t i = 0; i <= stageValue; ++i) {
			addSpellToVector("Drain_Body_Spells");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_PALADIN_CIP) {
		m_playerBonusData.stages.divineEmpowerment = stageValue;
		for (uint8_t i = 0; i <= stageValue; ++i) {
			addSpellToVector("Divine Empowerment");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_DRUID_CIP) {
		m_playerBonusData.stages.twinBurst = stageValue;
		for (uint8_t i = 1; i <= stageValue; ++i) {
			addSpellToVector("Terra Burst");
			addSpellToVector("Ice Burst");
		}
	} else if (vocationEnum == Vocation_t::VOCATION_MONK_CIP) {
		m_playerBonusData.stages.ascetic = stageValue;
		for (uint8_t i = 0; i <= stageValue; ++i) {
			addSpellToVector("Ascetic");
		}
	}
}

WheelStageEnum_t PlayerWheel::getPlayerSliceStage(const std::string &color) const {
	std::vector<WheelSlots_t> slots;
	auto affinity = WheelGemAffinity_t::Green;
	if (color == "green") {
		affinity = WheelGemAffinity_t::Green;
		slots = {
			WheelSlots_t::SLOT_GREEN_50,
			WheelSlots_t::SLOT_GREEN_TOP_75,
			WheelSlots_t::SLOT_GREEN_BOTTOM_75,
			WheelSlots_t::SLOT_GREEN_TOP_100,
			WheelSlots_t::SLOT_GREEN_MIDDLE_100,
			WheelSlots_t::SLOT_GREEN_BOTTOM_100,
			WheelSlots_t::SLOT_GREEN_TOP_150,
			WheelSlots_t::SLOT_GREEN_BOTTOM_150,
			WheelSlots_t::SLOT_GREEN_200
		};
	} else if (color == "red") {
		affinity = WheelGemAffinity_t::Red;
		slots = {
			WheelSlots_t::SLOT_RED_50,
			WheelSlots_t::SLOT_RED_TOP_75,
			WheelSlots_t::SLOT_RED_BOTTOM_75,
			WheelSlots_t::SLOT_RED_TOP_100,
			WheelSlots_t::SLOT_RED_MIDDLE_100,
			WheelSlots_t::SLOT_RED_BOTTOM_100,
			WheelSlots_t::SLOT_RED_TOP_150,
			WheelSlots_t::SLOT_RED_BOTTOM_150,
			WheelSlots_t::SLOT_RED_200
		};
	} else if (color == "purple") {
		affinity = WheelGemAffinity_t::Purple;
		slots = {
			WheelSlots_t::SLOT_PURPLE_50,
			WheelSlots_t::SLOT_PURPLE_TOP_75,
			WheelSlots_t::SLOT_PURPLE_BOTTOM_75,
			WheelSlots_t::SLOT_PURPLE_TOP_100,
			WheelSlots_t::SLOT_PURPLE_MIDDLE_100,
			WheelSlots_t::SLOT_PURPLE_BOTTOM_100,
			WheelSlots_t::SLOT_PURPLE_TOP_150,
			WheelSlots_t::SLOT_PURPLE_BOTTOM_150,
			WheelSlots_t::SLOT_PURPLE_200
		};
	} else if (color == "blue") {
		affinity = WheelGemAffinity_t::Blue;
		slots = {
			WheelSlots_t::SLOT_BLUE_50,
			WheelSlots_t::SLOT_BLUE_TOP_75,
			WheelSlots_t::SLOT_BLUE_BOTTOM_75,
			WheelSlots_t::SLOT_BLUE_TOP_100,
			WheelSlots_t::SLOT_BLUE_MIDDLE_100,
			WheelSlots_t::SLOT_BLUE_BOTTOM_100,
			WheelSlots_t::SLOT_BLUE_TOP_150,
			WheelSlots_t::SLOT_BLUE_BOTTOM_150,
			WheelSlots_t::SLOT_BLUE_200
		};
	} else {
		g_logger().error("[{}] error to wheel player {} color: {}, does not match any check and was ignored", __FUNCTION__, color, m_player.getName());
	}

	int totalPoints = 0;
	for (const auto &slot : slots) {
		totalPoints += getPointsBySlotType(slot);
	}

	auto affinityNumber = static_cast<uint8_t>(affinity);
	if (affinityNumber < m_bonusRevelationPoints.size()) {
		auto bonusRevelationPoints = m_bonusRevelationPoints[affinityNumber];
		if (bonusRevelationPoints > 0) {
			totalPoints += bonusRevelationPoints;
			g_logger().debug("[{}] Player: {}, has affinity: {}, revelation points: {} total points: {}, relations: {}", __FUNCTION__, m_player.getName(), magic_enum::enum_name(affinity), bonusRevelationPoints, totalPoints, m_bonusRevelationPoints.size());
		}
	}

	// Revelation Mastery: the full middle slice of the domain counts as extra promotion points
	if (affinityNumber < m_playerBonusData.revelationMasteryPoints.size()) {
		totalPoints += m_playerBonusData.revelationMasteryPoints[affinityNumber];
	}

	totalPoints += m_modsMaxGrade;

	if (totalPoints >= static_cast<int>(WheelStagePointsEnum_t::THREE)) {
		return WheelStageEnum_t::THREE;
	}
	if (totalPoints >= static_cast<int>(WheelStagePointsEnum_t::TWO)) {
		return WheelStageEnum_t::TWO;
	}
	if (totalPoints >= static_cast<uint8_t>(WheelStagePointsEnum_t::ONE)) {
		return WheelStageEnum_t::ONE;
	}

	return WheelStageEnum_t::NONE;
}

// Real player methods

void PlayerWheel::checkAbilities() {
	// Wheel of destiny
	bool reloadClient = false;
	if (getInstant("Battle Instinct") && getOnThinkTimer(WheelOnThink_t::BATTLE_INSTINCT) < OTSYS_TIME() && checkBattleInstinct()) {
		reloadClient = true;
	}
	if (getInstant("Positional Tactics") && getOnThinkTimer(WheelOnThink_t::POSITIONAL_TACTICS) < OTSYS_TIME() && checkPositionalTactics()) {
		reloadClient = true;
	}
	if (getInstant("Ballistic Mastery") && getOnThinkTimer(WheelOnThink_t::BALLISTIC_MASTERY) < OTSYS_TIME() && checkBallisticMastery()) {
		reloadClient = true;
	}

	if (reloadClient) {
		m_player.sendSkills();
		m_player.sendStats();
	}
}

bool PlayerWheel::checkBattleInstinct() {
	setOnThinkTimer(WheelOnThink_t::BATTLE_INSTINCT, OTSYS_TIME() + 2000);
	bool updateClient = false;
	m_creaturesNearby = 0;
	uint16_t creaturesNearby = Spectators().find<Monster>(m_player.getPosition(), false, 1, 1, 1, 1, false).excludePlayerMaster().size();
	if (creaturesNearby >= 5) {
		m_creaturesNearby = creaturesNearby;
		creaturesNearby -= 4;
		const uint16_t meleeSkill = 1 * creaturesNearby;
		const uint16_t shieldSkill = 6 * creaturesNearby;
		if (getMajorStat(WheelMajor_t::MELEE) != meleeSkill || getMajorStat(WheelMajor_t::SHIELD) != shieldSkill) {
			setMajorStat(WheelMajor_t::MELEE, meleeSkill);
			setMajorStat(WheelMajor_t::SHIELD, shieldSkill);
			updateClient = true;
		}
	} else if (getMajorStat(WheelMajor_t::MELEE) != 0 || getMajorStat(WheelMajor_t::SHIELD) != 0) {
		setMajorStat(WheelMajor_t::MELEE, 0);
		setMajorStat(WheelMajor_t::SHIELD, 0);
		updateClient = true;
	}

	return updateClient;
}

bool PlayerWheel::checkPositionalTactics() {
	setOnThinkTimer(WheelOnThink_t::POSITIONAL_TACTICS, OTSYS_TIME() + 2000);
	m_creaturesNearby = 0;
	bool updateClient = false;
	uint16_t creaturesNearby = Spectators().find<Monster>(m_player.getPosition(), false, 1, 1, 1, 1, false).excludePlayerMaster().size();
	constexpr uint16_t holyMagicSkill = 3;
	constexpr uint16_t healingMagicSkill = 3;
	constexpr uint16_t distanceSkill = 3;
	if (creaturesNearby == 0) {
		m_creaturesNearby = creaturesNearby;
		if (getMajorStat(WheelMajor_t::DISTANCE) != distanceSkill) {
			setMajorStat(WheelMajor_t::DISTANCE, distanceSkill);
			updateClient = true;
		}
		if (getSpecializedMagic(COMBAT_HOLYDAMAGE) != 0) {
			setSpecializedMagic(COMBAT_HOLYDAMAGE, 0);
			updateClient = true;
		}
		if (getSpecializedMagic(COMBAT_HEALING) != 0) {
			setSpecializedMagic(COMBAT_HEALING, 0);
			updateClient = true;
		}
	} else {
		if (getMajorStat(WheelMajor_t::DISTANCE) != 0) {
			setMajorStat(WheelMajor_t::DISTANCE, 0);
			updateClient = true;
		}
		if (getSpecializedMagic(COMBAT_HOLYDAMAGE) != holyMagicSkill) {
			setSpecializedMagic(COMBAT_HOLYDAMAGE, holyMagicSkill);
			updateClient = true;
		}
		if (getSpecializedMagic(COMBAT_HEALING) != healingMagicSkill) {
			setSpecializedMagic(COMBAT_HEALING, healingMagicSkill);
			updateClient = true;
		}
	}

	return updateClient;
}

bool PlayerWheel::checkBallisticMastery() {
	setOnThinkTimer(WheelOnThink_t::BALLISTIC_MASTERY, OTSYS_TIME() + 2000);
	bool updateClient = false;
	constexpr int32_t newCritical = 1000;
	constexpr uint16_t newHolyBonus = 2; // 2%
	constexpr uint16_t newPhysicalBonus = 2; // 2%

	const auto &item = m_player.getWeapon();
	if (item && item->getAmmoType() == AMMO_BOLT) {
		if (getMajorStat(WheelMajor_t::CRITICAL_DMG) != newCritical) {
			setMajorStat(WheelMajor_t::CRITICAL_DMG, newCritical);
			updateClient = true;
		}
		if (getMajorStat(WheelMajor_t::PHYSICAL_DMG) != 0 || getMajorStat(WheelMajor_t::HOLY_DMG) != 0) {
			setMajorStat(WheelMajor_t::PHYSICAL_DMG, 0);
			setMajorStat(WheelMajor_t::HOLY_DMG, 0);
			updateClient = true;
		}
	} else if (item && item->getAmmoType() == AMMO_ARROW) {
		if (getMajorStat(WheelMajor_t::CRITICAL_DMG) != 0) {
			setMajorStat(WheelMajor_t::CRITICAL_DMG, 0);
			updateClient = true;
		}
		if (getMajorStat(WheelMajor_t::PHYSICAL_DMG) != newPhysicalBonus || getMajorStat(WheelMajor_t::HOLY_DMG) != newHolyBonus) {
			setMajorStat(WheelMajor_t::PHYSICAL_DMG, newPhysicalBonus);
			setMajorStat(WheelMajor_t::HOLY_DMG, newHolyBonus);
			updateClient = true;
		}
	} else {
		if (getMajorStat(WheelMajor_t::CRITICAL_DMG) != 0) {
			setMajorStat(WheelMajor_t::CRITICAL_DMG, 0);
			updateClient = true;
		}
		if (getMajorStat(WheelMajor_t::PHYSICAL_DMG) != 0 || getMajorStat(WheelMajor_t::HOLY_DMG) != 0) {
			setMajorStat(WheelMajor_t::PHYSICAL_DMG, 0);
			setMajorStat(WheelMajor_t::HOLY_DMG, 0);
			updateClient = true;
		}
	}

	return updateClient;
}

bool PlayerWheel::checkCombatMastery() {
	setOnThinkTimer(WheelOnThink_t::COMBAT_MASTERY, OTSYS_TIME() + 2000);
	// Vocation Adjustment: Combat Mastery was reworked into a missing-HP damage/reduction effect
	// applied at hit time in Game::combatChangeHealth. Its old two-handed-crit / shield-defense major
	// stats (exclusive to this perk) are cleared here so the rework does not stack with the old bonus.
	bool updateClient = false;
	if (getMajorStat(WheelMajor_t::CRITICAL_DMG_2) != 0) {
		setMajorStat(WheelMajor_t::CRITICAL_DMG_2, 0);
		updateClient = true;
	}
	if (getMajorStat(WheelMajor_t::DEFENSE) != 0) {
		setMajorStat(WheelMajor_t::DEFENSE, 0);
		updateClient = true;
	}
	return updateClient;
}

bool PlayerWheel::checkDivineEmpowerment() {
	bool updateClient = false;
	setOnThinkTimer(WheelOnThink_t::DIVINE_EMPOWERMENT, OTSYS_TIME() + 1000);

	const auto &tile = m_player.getTile();
	if (!tile) {
		return updateClient;
	}

	const auto &items = tile->getItemList();
	if (!items) {
		return updateClient;
	}

	int32_t damageBonus = 0;
	bool isOwner = false;
	for (const auto &item : *items) {
		if (item->getID() == ITEM_DIVINE_EMPOWERMENT && item->isOwner(m_player.getGUID())) {
			isOwner = true;
			break;
		}
	}

	if (isOwner) {
		const uint8_t stage = getStage(WheelStage_t::DIVINE_EMPOWERMENT);
		if (stage >= 3) {
			damageBonus = 12;
		} else if (stage >= 2) {
			damageBonus = 10;
		} else if (stage >= 1) {
			damageBonus = 8;
		}
	}

	if (damageBonus != getMajorStat(WheelMajor_t::DAMAGE)) {
		setMajorStat(WheelMajor_t::DAMAGE, damageBonus);
		updateClient = true;
	}

	return updateClient;
}

int32_t PlayerWheel::checkDivineGrenade(const std::shared_ptr<Creature> &target) const {
	if (!target || target == m_player.getPlayer()) {
		return 0;
	}

	int32_t damageBonus = 0;
	const uint8_t stage = getStage(WheelStage_t::DIVINE_GRENADE);

	if (stage >= 3) {
		damageBonus = 100;
	} else if (stage >= 2) {
		damageBonus = 60;
	} else if (stage >= 1) {
		damageBonus = 30;
	}

	return damageBonus;
}

void PlayerWheel::checkGiftOfLife() {
	// Healing
	CombatDamage giftDamage;
	giftDamage.primary.value = (m_player.getMaxHealth() * getGiftOfLifeValue()) / 100;
	giftDamage.primary.type = COMBAT_HEALING;
	m_player.sendTextMessage(MESSAGE_EVENT_ADVANCE, "That was close! Fortunately, your were saved by the Gift of Life.");
	g_game().addMagicEffect(m_player.getPosition(), CONST_ME_WATER_DROP);
	g_game().combatChangeHealth(m_player.getPlayer(), m_player.getPlayer(), giftDamage);
	// Vocation Adjustment: also restore 20/25/30% of max mana (same stage scaling as the HP heal).
	if (m_player.getMaxMana() > 0) {
		CombatDamage giftMana;
		giftMana.primary.value = (m_player.getMaxMana() * getGiftOfLifeValue()) / 100;
		giftMana.primary.type = COMBAT_MANADRAIN;
		g_game().combatChangeMana(m_player.getPlayer(), m_player.getPlayer(), giftMana);
	}
	// Condition cooldown reduction
	constexpr uint16_t reductionTimer = 60000;
	reduceAllSpellsCooldownTimer(reductionTimer);

	// Set cooldown
	setGiftOfCooldown(getGiftOfLifeTotalCooldown(), false);
	sendGiftOfLifeCooldown();
}

double PlayerWheel::checkBlessingGroveHealingByTarget(const std::shared_ptr<Creature> &target) const {
	if (!target || target == m_player.getPlayer()) {
		return 0;
	}

	// Vocation Adjustment: extra healing 5/7.5/10% vs targets below 60% HP, DOUBLED to 10/15/20%
	// vs targets below 30% HP (by stage 1/2/3).
	double healingBonus = 0;
	const uint8_t stage = getStage(WheelStage_t::BLESSING_OF_THE_GROVE);
	const int32_t healthPercent = std::round((static_cast<double>(target->getHealth()) * 100) / static_cast<double>(target->getMaxHealth()));
	if (healthPercent <= 30) {
		if (stage >= 3) {
			healingBonus = 20;
		} else if (stage >= 2) {
			healingBonus = 15;
		} else if (stage >= 1) {
			healingBonus = 10;
		}
	} else if (healthPercent <= 60) {
		if (stage >= 3) {
			healingBonus = 10;
		} else if (stage >= 2) {
			healingBonus = 7.5;
		} else if (stage >= 1) {
			healingBonus = 5;
		}
	}

	return healingBonus;
}

int32_t PlayerWheel::checkTwinBurstByTarget(const std::shared_ptr<Creature> &target) const {
	if (!target || target == m_player.getPlayer()) {
		return 0;
	}

	int32_t damageBonus = 0;
	const uint8_t stage = getStage(WheelStage_t::TWIN_BURST);
	const int32_t healthPercent = std::round((static_cast<double>(target->getHealth()) * 100) / static_cast<double>(target->getMaxHealth()));
	if (healthPercent > 60) {
		if (stage >= 3) {
			damageBonus = 60;
		} else if (stage >= 2) {
			damageBonus = 40;
		} else if (stage >= 1) {
			damageBonus = 20;
		}
	}

	return damageBonus;
}

int32_t PlayerWheel::checkExecutionersThrow(const std::shared_ptr<Creature> &target) const {
	if (!target || target == m_player.getPlayer()) {
		return 0;
	}

	int32_t damageBonus = 0;
	const uint8_t stage = getStage(WheelStage_t::EXECUTIONERS_THROW);
	const int32_t healthPercent = std::round((static_cast<double>(target->getHealth()) * 100) / static_cast<double>(target->getMaxHealth()));
	if (healthPercent <= 30) {
		if (stage >= 3) {
			damageBonus = 150;
		} else if (stage >= 2) {
			damageBonus = 125;
		} else if (stage >= 1) {
			damageBonus = 100;
		}
	}

	return damageBonus;
}

int32_t PlayerWheel::checkBeamMasteryDamage() const {
	int32_t damageBoost = 0;
	const uint8_t stage = getStage(WheelStage_t::BEAM_MASTERY);
	if (stage >= 3) {
		damageBoost = 14;
	} else if (stage >= 2) {
		damageBoost = 12;
	} else if (stage >= 1) {
		damageBoost = 10;
	}

	return damageBoost;
}

int32_t PlayerWheel::checkDrainBodyLeech(const std::shared_ptr<Creature> &, skills_t) const {
	// Vocation Adjustment: Lord of Destruction REPLACES Drain Body. The Drain Body stage now only
	// scales the Sorcerer elemental stances (combat.cpp applyElementalStance via getStage(DRAIN_BODY));
	// its old life/mana leech is removed per user decision. (The drainBody debuff condition is now inert.)
	return 0;
}

int32_t PlayerWheel::checkBattleHealingAmount() const {
	double amount = static_cast<double>(m_player.getSkillLevel(SKILL_SHIELD)) * 0.2;
	const uint8_t healthPercent = (m_player.getHealth() * 100) / m_player.getMaxHealth();
	if (healthPercent <= 30) {
		amount *= 3;
	} else if (healthPercent <= 60) {
		amount *= 2;
	}
	return static_cast<int32_t>(amount);
}

int32_t PlayerWheel::checkAvatarSkill(WheelAvatarSkill_t skill) const {
	if (skill == WheelAvatarSkill_t::NONE || (getOnThinkTimer(WheelOnThink_t::AVATAR_SPELL) <= OTSYS_TIME() && getOnThinkTimer(WheelOnThink_t::AVATAR_FORGE) <= OTSYS_TIME())) {
		return 0;
	}

	uint8_t stage = 0;
	if (getOnThinkTimer(WheelOnThink_t::AVATAR_SPELL) > OTSYS_TIME()) {
		if (getInstant("Avatar of Light")) {
			stage = getStage(WheelStage_t::AVATAR_OF_LIGHT);
		} else if (getInstant("Avatar of Steel")) {
			stage = getStage(WheelStage_t::AVATAR_OF_STEEL);
		} else if (getInstant("Avatar of Nature")) {
			stage = getStage(WheelStage_t::AVATAR_OF_NATURE);
		} else if (getInstant("Avatar of Storm")) {
			stage = getStage(WheelStage_t::AVATAR_OF_STORM);
		} else if (getInstant("Avatar of Balance")) {
			stage = getStage(WheelStage_t::AVATAR_OF_BALANCE);
		} else {
			return 0;
		}
	} else {
		stage = 3;
	}

	if (skill == WheelAvatarSkill_t::DAMAGE_REDUCTION) {
		if (stage >= 3) {
			return 15;
		}
		if (stage >= 2) {
			return 10;
		}
		if (stage >= 1) {
			return 5;
		}
	} else if (skill == WheelAvatarSkill_t::CRITICAL_CHANCE) {
		return 10000;
	} else if (skill == WheelAvatarSkill_t::CRITICAL_DAMAGE) {
		if (stage >= 3) {
			return 1500;
		}
		if (stage >= 2) {
			return 1000;
		}
		if (stage >= 1) {
			return 500;
		}
	}

	return 0;
}

int32_t PlayerWheel::checkFocusMasteryDamage() {
	if (getInstant(WheelInstant_t::FOCUS_MASTERY) && getOnThinkTimer(WheelOnThink_t::FOCUS_MASTERY) >= OTSYS_TIME()) {
		setOnThinkTimer(WheelOnThink_t::FOCUS_MASTERY, 0);
		return 35;
	}
	return 0;
}
int32_t PlayerWheel::checkElementSensitiveReduction(CombatType_t type) const {
	int32_t rt = 0;
	if (type == COMBAT_PHYSICALDAMAGE) {
		rt += getMajorStatConditional("Ballistic Mastery", WheelMajor_t::PHYSICAL_DMG);
	} else if (type == COMBAT_HOLYDAMAGE) {
		rt += getMajorStatConditional("Ballistic Mastery", WheelMajor_t::HOLY_DMG);
	}
	return rt;
}

void PlayerWheel::onThink(bool force /* = false*/) {
	// The migration runs while the player is loaded, the message waits until the player is in the game
	if (m_vesselMigrationNotice && !force && m_player.client && m_player.getTile()) {
		sendVesselMigrationNotice();
	}

	bool updateClient = false;
	m_creaturesNearby = 0;
	// Gift of life (Cooldown)
	if (getGiftOfCooldown() > 0 /*getInstant("Gift of Life")*/ && getOnThinkTimer(WheelOnThink_t::GIFT_OF_LIFE) <= OTSYS_TIME()) {
		decreaseGiftOfCooldown(1);
	}

	if (getInstant("Sanctuary") && (getOnThinkTimer(WheelOnThink_t::SANCTUARY) > OTSYS_TIME())) {
		m_player.sendMagicEffect(m_player.getPosition(), 260);
	}

	if (!m_player.hasCondition(CONDITION_INFIGHT) || m_player.getZoneType() == ZONE_PROTECTION || (!getInstant(WheelInstant_t::BATTLE_INSTINCT) && !getInstant(WheelInstant_t::POSITIONAL_TACTICS) && !getInstant(WheelInstant_t::BALLISTIC_MASTERY) && !getInstant("Gift of Life") && !getInstant("Combat Mastery") && !getInstant("Divine Empowerment") && getGiftOfCooldown() == 0 && !getInstant("Ascetic"))) {
		bool mustReset = false;
		for (int i = 0; i < static_cast<int>(WheelMajor_t::TOTAL_COUNT); i++) {
			if (getMajorStat(static_cast<WheelMajor_t>(i)) != 0) {
				mustReset = true;
				break;
			}
		}

		if (mustReset) {
			for (int i = 0; i < static_cast<int>(WheelMajor_t::TOTAL_COUNT); i++) {
				setMajorStat(static_cast<WheelMajor_t>(i), 0);
			}
			m_pendingClientUpdate = true;
		}
		if (!force) {
			if (m_pendingClientUpdate && m_lastClientUpdate + 2000 <= OTSYS_TIME()) {
				m_pendingClientUpdate = false;
				m_lastClientUpdate = OTSYS_TIME();
				m_player.sendSkills();
				m_player.sendStats();
			}
			return;
		}
	}
	// Battle Instinct
	if (getInstant("Battle Instinct") && (force || getOnThinkTimer(WheelOnThink_t::BATTLE_INSTINCT) < OTSYS_TIME()) && checkBattleInstinct()) {
		updateClient = true;
	}
	// Positional Tactics
	if (getInstant("Positional Tactics") && (force || getOnThinkTimer(WheelOnThink_t::POSITIONAL_TACTICS) < OTSYS_TIME()) && checkPositionalTactics()) {
		updateClient = true;
	}
	// Ballistic Mastery
	if (getInstant("Ballistic Mastery") && (force || getOnThinkTimer(WheelOnThink_t::BALLISTIC_MASTERY) < OTSYS_TIME()) && checkBallisticMastery()) {
		updateClient = true;
	}
	// Combat Mastery
	if (getInstant("Combat Mastery") && (force || getOnThinkTimer(WheelOnThink_t::COMBAT_MASTERY) < OTSYS_TIME()) && checkCombatMastery()) {
		updateClient = true;
	}
	// Divine Empowerment
	if (getInstant("Divine Empowerment") && (force || getOnThinkTimer(WheelOnThink_t::DIVINE_EMPOWERMENT) < OTSYS_TIME()) && checkDivineEmpowerment()) {
		updateClient = true;
	}
	if (updateClient) {
		m_pendingClientUpdate = true;
	}

	if (m_pendingClientUpdate && (force || m_lastClientUpdate + 2000 <= OTSYS_TIME())) {
		m_pendingClientUpdate = false;
		m_lastClientUpdate = OTSYS_TIME();
		m_player.sendSkills();
		m_player.sendStats();
	}
}

void PlayerWheel::reduceAllSpellsCooldownTimer(int32_t value) const {
	for (const auto &condition : m_player.getConditionsByType(CONDITION_SPELLCOOLDOWN)) {
		const auto spellId = condition->getSubId();
		const auto &spell = g_spells().getInstantSpellById(spellId);
		if (!spell) {
			continue;
		}

		const auto spellSecondaryGroup = spell->getSecondaryGroup();
		const auto &secondCondition = m_player.getCondition(CONDITION_SPELLGROUPCOOLDOWN, CONDITIONID_DEFAULT, spellSecondaryGroup);

		if (secondCondition) {
			if (secondCondition->getTicks() <= value) {
				m_player.sendSpellGroupCooldown(spellSecondaryGroup, 0);
				secondCondition->endCondition(m_player.getPlayer());
			} else {
				secondCondition->setTicks(secondCondition->getTicks() - value);
				m_player.sendSpellGroupCooldown(spellSecondaryGroup, secondCondition->getTicks());
			}
		}

		if (condition) {
			if (condition->getTicks() <= value) {
				m_player.sendSpellCooldown(spellId, 0);
				condition->endCondition(m_player.getPlayer());
			} else {
				condition->setTicks(condition->getTicks() - value);
				m_player.sendSpellCooldown(spellId, condition->getTicks());
			}
		}
	}
}

void PlayerWheel::resetUpgradedSpells() {
	for (const auto &spell : m_learnedSpellsSelected) {
		if (m_player.hasLearnedInstantSpell(spell)) {
			m_player.forgetInstantSpell(spell);
		}
	}
	m_creaturesNearby = 0;
	m_spellsSelected.clear();
	m_learnedSpellsSelected.clear();
	m_beamMasterySpells.clear();
	for (int i = 0; i < static_cast<int>(WheelMajor_t::TOTAL_COUNT); i++) {
		setMajorStat(static_cast<WheelMajor_t>(i), 0);
	}
	for (int i = 0; i < static_cast<int>(WheelStage_t::STAGE_COUNT); i++) {
		setStage(static_cast<WheelStage_t>(i), 0);
	}
	setOnThinkTimer(WheelOnThink_t::FOCUS_MASTERY, 0);
}

void PlayerWheel::upgradeSpell(const std::string &name) {
	if (!m_player.hasLearnedInstantSpell(name)) {
		m_learnedSpellsSelected.emplace_back(name);
		m_player.learnInstantSpell(name);
	}
	if (m_spellsSelected[name] == WheelSpellGrade_t::NONE) {
		m_spellsSelected[name] = WheelSpellGrade_t::REGULAR;
	} else if (m_spellsSelected[name] == WheelSpellGrade_t::REGULAR) {
		m_spellsSelected[name] = WheelSpellGrade_t::UPGRADED;
	} else if (m_spellsSelected[name] == WheelSpellGrade_t::UPGRADED) {
		m_spellsSelected[name] = WheelSpellGrade_t::MAX;
	}
}

void PlayerWheel::downgradeSpell(const std::string &name) {
	if (m_spellsSelected[name] == WheelSpellGrade_t::NONE || m_spellsSelected[name] == WheelSpellGrade_t::REGULAR) {
		m_spellsSelected.erase(name);
	} else if (m_spellsSelected[name] == WheelSpellGrade_t::UPGRADED) {
		m_spellsSelected[name] = WheelSpellGrade_t::REGULAR;
	} else if (m_spellsSelected[name] == WheelSpellGrade_t::MAX) {
		m_spellsSelected[name] = WheelSpellGrade_t::UPGRADED;
	}
}

std::shared_ptr<Spell> PlayerWheel::getCombatDataSpell(CombatDamage &damage) {
	std::shared_ptr<Spell> spell = nullptr;
	auto spellGrade = WheelSpellGrade_t::NONE;
	if (!(damage.instantSpellName).empty()) {
		spellGrade = getSpellUpgrade(damage.instantSpellName);
		spell = g_spells().getInstantSpellByName(damage.instantSpellName);
	} else if (!(damage.runeSpellName).empty()) {
		spell = g_spells().getRuneSpellByName(damage.runeSpellName);
	}
	if (spell) {
		const auto &spellName = spell->getName();

		damage.damageMultiplier += checkFocusMasteryDamage();
		if (getHealingLinkUpgrade(spellName)) {
			damage.healingLink += 25; // Vocation Adjustment: Healing Link 10% -> 25%
		}

		if (getInstant("Sanctuary")) {
			setSanctuaryTimer(spellName);
		}

		if (spell->getSecondaryGroup() == SPELLGROUP_FOCUS && getInstant("Focus Mastery")) {
			setOnThinkTimer(WheelOnThink_t::FOCUS_MASTERY, (OTSYS_TIME() + 12000));
		}

		if (spell->getWheelOfDestinyUpgraded()) {
			damage.criticalDamage += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::CRITICAL_DAMAGE, spellGrade) * 100;
			damage.criticalChance += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::CRITICAL_CHANCE, spellGrade);
			damage.damageMultiplier += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::DAMAGE, spellGrade);
			damage.damageReductionMultiplier += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::DAMAGE_REDUCTION, spellGrade);
			damage.healingMultiplier += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::HEAL, spellGrade);
			damage.manaLeech += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::MANA_LEECH, spellGrade);
			damage.manaLeechChance += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::MANA_LEECH_CHANCE, spellGrade);
			damage.lifeLeech += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::LIFE_LEECH, spellGrade);
			damage.lifeLeechChance += spell->getWheelOfDestinyBoost(WheelSpellBoost_t::LIFE_LEECH_CHANCE, spellGrade);
		}

		damage.criticalDamage += (getSpellBonus(spellName, WheelSpellBoost_t::CRITICAL_DAMAGE) * 100);
		damage.criticalChance += getSpellBonus(spellName, WheelSpellBoost_t::CRITICAL_CHANCE);
		damage.damageMultiplier += getSpellBonus(spellName, WheelSpellBoost_t::DAMAGE);
		damage.damageReductionMultiplier += getSpellBonus(spellName, WheelSpellBoost_t::DAMAGE_REDUCTION);
		damage.healingMultiplier += getSpellBonus(spellName, WheelSpellBoost_t::HEAL);
		damage.manaLeech += getSpellBonus(spellName, WheelSpellBoost_t::MANA_LEECH);
		damage.manaLeechChance += getSpellBonus(spellName, WheelSpellBoost_t::MANA_LEECH_CHANCE);
		damage.lifeLeech += getSpellBonus(spellName, WheelSpellBoost_t::LIFE_LEECH);
		damage.lifeLeechChance += getSpellBonus(spellName, WheelSpellBoost_t::LIFE_LEECH_CHANCE);
	}

	return spell;
}

// Wheel of destiny - setSpellInstant helpers
void PlayerWheel::setStage(WheelStage_t type, uint8_t value) {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		m_stages.at(enumValue) = value;
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Type {} is out of range. Error message: {}", __FUNCTION__, enumValue, e.what());
	}
}

void PlayerWheel::setOnThinkTimer(WheelOnThink_t type, int64_t time) {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		m_onThink.at(enumValue) = time;
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Type {} is out of range, value {}. Error message: {}", __FUNCTION__, enumValue, time, e.what());
	}
}

void PlayerWheel::setMajorStat(WheelMajor_t type, int32_t value) {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		m_majorStats.at(enumValue) = value;
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Type {} is out of range, value {}. Error message: {}", __FUNCTION__, enumValue, value, e.what());
	}
}

void PlayerWheel::setSpecializedMagic(CombatType_t type, int32_t value) {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		m_specializedMagic.at(enumValue) = value;
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Type {} is out of range, value {}. Error message: {}", __FUNCTION__, enumValue, value, e.what());
	}
}

void PlayerWheel::setInstant(WheelInstant_t type, bool toggle) {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		m_instant.at(enumValue) = toggle;
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Type {} is out of range. Error message: {}", __FUNCTION__, enumValue, e.what());
	}
}

void PlayerWheel::addStat(WheelStat_t type, int32_t value) {
	auto enumValue = static_cast<uint8_t>(type);
	if (enumValue >= static_cast<uint8_t>(WheelStat_t::TOTAL_COUNT)) {
		g_logger().error("[{}]. Type {} is out of range, value {}. Error message: {}", __FUNCTION__, enumValue, value, "Enum value is out of range");
		return;
	}
	m_stats[enumValue] += value;
}

void PlayerWheel::addResistance(CombatType_t type, int32_t value) {
	auto index = combatTypeToIndex(type);
	if (index >= static_cast<uint8_t>(WheelStat_t::TOTAL_COUNT)) {
		g_logger().error("[{}]. Type {} is out of range, value {}. Error message: {}", __FUNCTION__, index, value, "Enum value is out of range");
		return;
	}
	m_resistance[index] += value;
}

void PlayerWheel::setSpellInstant(const std::string &name, bool value) {
	if (name == "Battle Instinct") {
		setInstant(WheelInstant_t::BATTLE_INSTINCT, value);
		if (!getInstant(WheelInstant_t::BATTLE_INSTINCT)) {
			setMajorStat(WheelMajor_t::SHIELD, 0);
			setMajorStat(WheelMajor_t::MELEE, 0);
		}
	} else if (name == "Battle Healing") {
		setInstant(WheelInstant_t::BATTLE_HEALING, value);
	} else if (name == "Positional Tactics") {
		setInstant(WheelInstant_t::POSITIONAL_TACTICS, value);
		if (!getInstant(WheelInstant_t::POSITIONAL_TACTICS)) {
			setMajorStat(WheelMajor_t::MAGIC, 0);
			setMajorStat(WheelMajor_t::HOLY_RESISTANCE, 0);
		}
	} else if (name == "Ballistic Mastery") {
		setInstant(WheelInstant_t::BALLISTIC_MASTERY, value);
		if (!getInstant(WheelInstant_t::BALLISTIC_MASTERY)) {
			setMajorStat(WheelMajor_t::CRITICAL_DMG, 0);
			setMajorStat(WheelMajor_t::PHYSICAL_DMG, 0);
			setMajorStat(WheelMajor_t::HOLY_DMG, 0);
		}
	} else if (name == "Healing Link") {
		setInstant(WheelInstant_t::HEALING_LINK, value);
	} else if (name == "Runic Mastery") {
		setInstant(WheelInstant_t::RUNIC_MASTERY, value);
	} else if (name == "Guiding Presence") {
		setInstant(WheelInstant_t::GUIDING_PRESENCE, value);
	} else if (name == "Sanctuary") {
		setInstant(WheelInstant_t::SANCTUARY, value);
		if (!getInstant(WheelInstant_t::SANCTUARY)) {
			setOnThinkTimer(WheelOnThink_t::SANCTUARY, 0);
		}
	} else if (name == "Focus Mastery") {
		setInstant(WheelInstant_t::FOCUS_MASTERY, value);
		if (!getInstant(WheelInstant_t::FOCUS_MASTERY)) {
			setOnThinkTimer(WheelOnThink_t::FOCUS_MASTERY, 0);
		}
	} else if (name == "Beam Mastery") {
		if (value) {
			setStage(WheelStage_t::BEAM_MASTERY, getStage(WheelStage_t::BEAM_MASTERY) + 1);
		} else {
			setStage(WheelStage_t::BEAM_MASTERY, 0);
		}
	} else if (name == "Combat Mastery") {
		if (value) {
			setStage(WheelStage_t::COMBAT_MASTERY, getStage(WheelStage_t::COMBAT_MASTERY) + 1);
		} else {
			setStage(WheelStage_t::COMBAT_MASTERY, 0);
		}
	} else if (name == "Gift of Life") {
		if (value) {
			setStage(WheelStage_t::GIFT_OF_LIFE, getStage(WheelStage_t::GIFT_OF_LIFE) + 1);
		} else {
			setStage(WheelStage_t::GIFT_OF_LIFE, 0);
		}
	} else if (name == "Blessing of the Grove") {
		if (value) {
			setStage(WheelStage_t::BLESSING_OF_THE_GROVE, getStage(WheelStage_t::BLESSING_OF_THE_GROVE) + 1);
		} else {
			setStage(WheelStage_t::BLESSING_OF_THE_GROVE, 0);
		}
	} else if (name == "Drain Body") {
		if (value) {
			setStage(WheelStage_t::DRAIN_BODY, getStage(WheelStage_t::DRAIN_BODY) + 1);
		} else {
			setStage(WheelStage_t::DRAIN_BODY, 0);
		}
	} else if (name == "Divine Empowerment") {
		if (value) {
			setStage(WheelStage_t::DIVINE_EMPOWERMENT, getStage(WheelStage_t::DIVINE_EMPOWERMENT) + 1);
		} else {
			setStage(WheelStage_t::DIVINE_EMPOWERMENT, 0);
		}
	} else if (name == "Divine Grenade") {
		if (value) {
			setStage(WheelStage_t::DIVINE_GRENADE, getStage(WheelStage_t::DIVINE_GRENADE) + 1);
		} else {
			setStage(WheelStage_t::DIVINE_GRENADE, 0);
		}
	} else if (name == "Twin Burst") {
		if (value) {
			setStage(WheelStage_t::TWIN_BURST, getStage(WheelStage_t::TWIN_BURST) + 1);
		} else {
			setStage(WheelStage_t::TWIN_BURST, 0);
		}
	} else if (name == "Executioner's Throw") {
		if (value) {
			setStage(WheelStage_t::EXECUTIONERS_THROW, getStage(WheelStage_t::EXECUTIONERS_THROW) + 1);
		} else {
			setStage(WheelStage_t::EXECUTIONERS_THROW, 0);
		}
	} else if (name == "Avatar of Light") {
		if (value) {
			setStage(WheelStage_t::AVATAR_OF_LIGHT, getStage(WheelStage_t::AVATAR_OF_LIGHT) + 1);
		} else {
			setStage(WheelStage_t::AVATAR_OF_LIGHT, 0);
		}
	} else if (name == "Avatar of Nature") {
		if (value) {
			setStage(WheelStage_t::AVATAR_OF_NATURE, getStage(WheelStage_t::AVATAR_OF_NATURE) + 1);
		} else {
			setStage(WheelStage_t::AVATAR_OF_NATURE, 0);
		}
	} else if (name == "Avatar of Steel") {
		if (value) {
			setStage(WheelStage_t::AVATAR_OF_STEEL, getStage(WheelStage_t::AVATAR_OF_STEEL) + 1);
		} else {
			setStage(WheelStage_t::AVATAR_OF_STEEL, 0);
		}
	} else if (name == "Avatar of Storm") {
		if (value) {
			setStage(WheelStage_t::AVATAR_OF_STORM, getStage(WheelStage_t::AVATAR_OF_STORM) + 1);
		} else {
			setStage(WheelStage_t::AVATAR_OF_STORM, 0);
		}
	} else if (name == "Avatar of Balance") {
		if (value) {
			setStage(WheelStage_t::AVATAR_OF_BALANCE, getStage(WheelStage_t::AVATAR_OF_BALANCE) + 1);
		} else {
			setStage(WheelStage_t::AVATAR_OF_BALANCE, 0);
		}
	} else if (name == "Ascetic") {
		if (value) {
			setStage(WheelStage_t::ASCETIC, getStage(WheelStage_t::ASCETIC) + 1);
		} else {
			setStage(WheelStage_t::ASCETIC, 0);
		}
	} else if (name == "Spiritual Outburst") {
		if (value) {
			setStage(WheelStage_t::SPIRITUAL_OUTBURST, getStage(WheelStage_t::SPIRITUAL_OUTBURST) + 1);
		} else {
			setStage(WheelStage_t::SPIRITUAL_OUTBURST, 0);
		}
	}
}

void PlayerWheel::resetResistance() {
	for (int32_t i = 0; i < COMBAT_COUNT; i++) {
		m_resistance[i] = 0;
	}
}

void PlayerWheel::resetStats() {
	for (int32_t i = 0; i < static_cast<int>(WheelStat_t::TOTAL_COUNT); i++) {
		m_stats[i] = 0;
	}
}

// Wheel of destiny - Header get:
bool PlayerWheel::getInstant(WheelInstant_t type) const {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		return m_instant.at(enumValue);
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Instant type {}. Error message: {}", __FUNCTION__, enumValue, e.what());
	}
	return false;
}

uint8_t PlayerWheel::getStage(std::string_view name) const {
	using enum WheelInstant_t;
	using enum WheelStage_t;

	static const std::unordered_map<std::string_view, WheelInstant_t> instantMapping = {
		{ "Battle Instinct", BATTLE_INSTINCT },
		{ "Battle Healing", BATTLE_HEALING },
		{ "Positional Tactics", POSITIONAL_TACTICS },
		{ "Ballistic Mastery", BALLISTIC_MASTERY },
		{ "Healing Link", HEALING_LINK },
		{ "Runic Mastery", RUNIC_MASTERY },
		{ "Focus Mastery", FOCUS_MASTERY },
		{ "Guiding Presence", GUIDING_PRESENCE },
		{ "Sanctuary", SANCTUARY }
	};

	static const std::unordered_map<std::string_view, WheelStage_t> stageMapping = {
		{ "Beam Mastery", BEAM_MASTERY },
		{ "Combat Mastery", COMBAT_MASTERY },
		{ "Gift of Life", GIFT_OF_LIFE },
		{ "Blessing of the Grove", BLESSING_OF_THE_GROVE },
		{ "Drain Body", DRAIN_BODY },
		{ "Divine Empowerment", DIVINE_EMPOWERMENT },
		{ "Divine Grenade", DIVINE_GRENADE },
		{ "Twin Burst", TWIN_BURST },
		{ "Executioner's Throw", EXECUTIONERS_THROW },
		{ "Avatar of Light", AVATAR_OF_LIGHT },
		{ "Avatar of Nature", AVATAR_OF_NATURE },
		{ "Avatar of Steel", AVATAR_OF_STEEL },
		{ "Avatar of Storm", AVATAR_OF_STORM },
		{ "Avatar of Balance", AVATAR_OF_BALANCE },
		{ "Ascetic", ASCETIC },
		{ "Spiritual Outburst", SPIRITUAL_OUTBURST }
	};

	if (auto it = instantMapping.find(name); it != instantMapping.end()) {
		return PlayerWheel::getInstant(it->second);
	}
	if (auto it = stageMapping.find(name); it != stageMapping.end()) {
		return PlayerWheel::getStage(it->second);
	}

	return false;
}

uint8_t PlayerWheel::getStage(WheelStage_t type) const {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		return m_stages.at(enumValue);
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Instant type {}. Error message: {}", __FUNCTION__, enumValue, e.what());
	}
	return 0;
}

int32_t PlayerWheel::getMajorStat(WheelMajor_t type) const {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		return m_majorStats.at(enumValue);
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Instant type {}. Error message: {}", __FUNCTION__, enumValue, e.what());
	}
	return 0;
}

int32_t PlayerWheel::getSpecializedMagic(CombatType_t type) const {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		return m_specializedMagic.at(enumValue);
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Instant type {}. Error message: {}", __FUNCTION__, enumValue, e.what());
	}
	return 0;
}

int32_t PlayerWheel::getStat(WheelStat_t type) const {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		return m_stats.at(enumValue);
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Instant type {}. Error message: {}", __FUNCTION__, enumValue, e.what());
	}
	return 0;
}

int32_t PlayerWheel::getResistance(CombatType_t type) const {
	auto index = combatTypeToIndex(type);
	try {
		return m_resistance.at(index);
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Instant type {}. Error message: {}", __FUNCTION__, index, e.what());
	}
	return 0;
}

WheelSpellGrade_t PlayerWheel::getSpellUpgrade(const std::string &name) const {
	for (const auto &[name_it, grade_it] : m_spellsSelected) {
		if (name_it == name) {
			return grade_it;
		}
	}
	return WheelSpellGrade_t::NONE;
}

double PlayerWheel::getMitigationMultiplier() const {
	return static_cast<double>(getStat(WheelStat_t::MITIGATION)) / 100.;
}

bool PlayerWheel::getHealingLinkUpgrade(const std::string &spell) const {
	if (!getInstant("Healing Link")) {
		return false;
	}
	if (spell == "Nature's Embrace" || spell == "Heal Friend") {
		return true;
	}
	return false;
}

int32_t PlayerWheel::getMajorStatConditional(const std::string &instant, WheelMajor_t major) const {
	return PlayerWheel::getInstant(instant) ? PlayerWheel::getMajorStat(major) : 0;
}

int64_t PlayerWheel::getOnThinkTimer(WheelOnThink_t type) const {
	auto enumValue = static_cast<uint8_t>(type);
	try {
		return m_onThink.at(enumValue);
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Type {} is out of range. Error message: {}", __FUNCTION__, enumValue, e.what());
	}

	return 0;
}

bool PlayerWheel::getInstant(std::string_view name) const {
	using enum WheelInstant_t;
	using enum WheelStage_t;

	static const std::unordered_map<std::string_view, WheelInstant_t> instantMapping = {
		{ "Battle Instinct", BATTLE_INSTINCT },
		{ "Battle Healing", BATTLE_HEALING },
		{ "Positional Tactics", POSITIONAL_TACTICS },
		{ "Ballistic Mastery", BALLISTIC_MASTERY },
		{ "Healing Link", HEALING_LINK },
		{ "Runic Mastery", RUNIC_MASTERY },
		{ "Focus Mastery", FOCUS_MASTERY },
		{ "Guiding Presence", GUIDING_PRESENCE },
		{ "Sanctuary", SANCTUARY }
	};

	static const std::unordered_map<std::string_view, WheelStage_t> stageMapping = {
		{ "Beam Mastery", BEAM_MASTERY },
		{ "Combat Mastery", COMBAT_MASTERY },
		{ "Gift of Life", GIFT_OF_LIFE },
		{ "Blessing of the Grove", BLESSING_OF_THE_GROVE },
		{ "Drain Body", DRAIN_BODY },
		{ "Divine Empowerment", DIVINE_EMPOWERMENT },
		{ "Divine Grenade", DIVINE_GRENADE },
		{ "Twin Burst", TWIN_BURST },
		{ "Executioner's Throw", EXECUTIONERS_THROW },
		{ "Avatar of Light", AVATAR_OF_LIGHT },
		{ "Avatar of Nature", AVATAR_OF_NATURE },
		{ "Avatar of Steel", AVATAR_OF_STEEL },
		{ "Avatar of Storm", AVATAR_OF_STORM },
		{ "Avatar of Balance", AVATAR_OF_BALANCE },
		{ "Ascetic", ASCETIC },
		{ "Spiritual Outburst", SPIRITUAL_OUTBURST }
	};

	if (auto it = instantMapping.find(name); it != instantMapping.end()) {
		return PlayerWheel::getInstant(it->second);
	}
	if (auto it = stageMapping.find(name); it != stageMapping.end()) {
		return PlayerWheel::getStage(it->second);
	}

	return false;
}

// Wheel of destiny - Specific functions
uint32_t PlayerWheel::getGiftOfLifeTotalCooldown() const {
	if (getStage(WheelStage_t::GIFT_OF_LIFE) == 1) {
		return 1 * 60 * 60 * 30;
	}
	if (getStage(WheelStage_t::GIFT_OF_LIFE) == 2) {
		return 1 * 60 * 60 * 20;
	}
	if (getStage(WheelStage_t::GIFT_OF_LIFE) == 3) {
		return 1 * 60 * 60 * 10;
	}
	return 0;
}

uint8_t PlayerWheel::getGiftOfLifeValue() const {
	if (getStage(WheelStage_t::GIFT_OF_LIFE) == 1) {
		return 20;
	}
	if (getStage(WheelStage_t::GIFT_OF_LIFE) == 2) {
		return 25;
	}
	if (getStage(WheelStage_t::GIFT_OF_LIFE) == 3) {
		return 30;
	}

	return 0;
}

int32_t PlayerWheel::getGiftOfCooldown() const {
	const int32_t value = m_player.getStorageValue(STORAGEVALUE_GIFT_OF_LIFE_COOLDOWN_WOD);
	if (value <= 0) {
		return 0;
	}
	return value;
}

void PlayerWheel::setGiftOfCooldown(int32_t value, bool isOnThink) {
	m_player.addStorageValue(STORAGEVALUE_GIFT_OF_LIFE_COOLDOWN_WOD, value, true);
	if (!isOnThink) {
		setOnThinkTimer(WheelOnThink_t::GIFT_OF_LIFE, OTSYS_TIME() + 1000);
	}
}

void PlayerWheel::decreaseGiftOfCooldown(int32_t value) {
	const int32_t cooldown = getGiftOfCooldown() - value;
	if (cooldown <= 0) {
		setGiftOfCooldown(0, true);
		setOnThinkTimer(WheelOnThink_t::GIFT_OF_LIFE, OTSYS_TIME() + 3600000);
		sendGiftOfLifeCooldown();
		return;
	}
	setOnThinkTimer(WheelOnThink_t::GIFT_OF_LIFE, OTSYS_TIME() + (value * 1000));
	setGiftOfCooldown(cooldown, true);
}

void PlayerWheel::sendOpenWheelWindow(uint32_t ownerId) const {
	if (m_player.client) {
		m_player.client->sendOpenWheelWindow(ownerId);
	}
}

uint16_t PlayerWheel::getPointsBySlotType(WheelSlots_t slotType) const {
	try {
		return m_wheelSlots.at(static_cast<std::size_t>(slotType));
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Index {} is out of range, invalid slot type. Error message: {}", __FUNCTION__, slotType, e.what());
		return 0;
	}
}

const std::array<uint16_t, magic_enum::enum_count<WheelSlots_t>() + 1> &PlayerWheel::getSlots() const {
	return m_wheelSlots;
}

void PlayerWheel::setPointsBySlotType(uint8_t slotType, uint16_t points) {
	try {
		m_wheelSlots.at(slotType) = points;
	} catch (const std::out_of_range &e) {
		g_logger().error("[{}]. Index {} is out of range, invalid slot type. Error message: {}", __FUNCTION__, slotType, e.what());
	}
}

const PlayerWheelMethodsBonusData &PlayerWheel::getBonusData() const {
	return m_playerBonusData;
}

PlayerWheelMethodsBonusData &PlayerWheel::getBonusData() {
	return m_playerBonusData;
}

void PlayerWheel::setWheelBonusData(const PlayerWheelMethodsBonusData &newBonusData) {
	m_playerBonusData = newBonusData;
}

// Functions used to Manage Combat
uint8_t PlayerWheel::getBeamAffectedTotal(const CombatDamage &tmpDamage) const {
	uint8_t beamAffectedTotal = 0; // Removed const
	if (m_beamMasterySpells.contains(tmpDamage.instantSpellName) && getInstant("Beam Mastery")) {
		beamAffectedTotal = 3;
	}
	return beamAffectedTotal;
}

void PlayerWheel::updateBeamMasteryDamage(CombatDamage &tmpDamage, uint8_t &beamAffectedTotal, uint8_t &beamAffectedCurrent) const {
	if (beamAffectedTotal > 0) {
		tmpDamage.damageMultiplier += checkBeamMasteryDamage();
		reduceAllSpellsCooldownTimer(1000); // Reduces all spell cooldown by 1 second per target hit (max 3 seconds)
		--beamAffectedTotal;
		beamAffectedCurrent++;
	}
}

void PlayerWheel::healIfBattleHealingActive() const {
	if (getInstant("Battle Healing")) {
		CombatDamage damage;
		damage.primary.value = checkBattleHealingAmount();
		damage.primary.type = COMBAT_HEALING;
		g_game().combatChangeHealth(m_player.getPlayer(), m_player.getPlayer(), damage);
	}
}

void PlayerWheel::adjustDamageBasedOnResistanceAndSkill(int32_t &damage, CombatType_t combatType) const {
	const int32_t wheelOfDestinyElementAbsorb = getResistance(combatType);
	if (wheelOfDestinyElementAbsorb > 0) {
		damage -= std::ceil((damage * wheelOfDestinyElementAbsorb) / 10000.);
	}

	damage -= std::ceil((damage * checkAvatarSkill(WheelAvatarSkill_t::DAMAGE_REDUCTION)) / 100.);
}

float PlayerWheel::calculateMitigation() const {
	const int32_t skill = m_player.getSkillLevel(SKILL_SHIELD);
	int32_t defenseValue = 0;
	float fightFactor = 1.0f;
	float shieldFactor = 1.0f;
	float distanceFactor = 1.0f;
	// Vocation Adjustment: combat modes removed. Mitigation no longer depends on the fight
	// mode (was 0.8 attack / 1.0 balanced / 1.2 defense); use a fixed neutral 1.0 so players
	// are no longer permanently locked to the attack-mode mitigation penalty.
	fightFactor = 1.0f;

	const auto &shield = m_player.inventory[CONST_SLOT_RIGHT];
	if (shield) {
		if (shield->isSpellBook() || shield->isQuiver()) {
			distanceFactor = m_player.vocation->mitigationSecondaryShield;
		} else {
			shieldFactor = m_player.vocation->mitigationPrimaryShield;
		}
		defenseValue = shield->getDefense();
		// Wheel of destiny
		if (shield->getDefense() > 0) {
			defenseValue += getMajorStatConditional("Combat Mastery", WheelMajor_t::DEFENSE);
		}
	}

	const auto &weapon = m_player.inventory[CONST_SLOT_LEFT];
	if (weapon) {
		if (weapon->getAmmoType() == AMMO_BOLT || weapon->getAmmoType() == AMMO_ARROW) {
			distanceFactor = m_player.vocation->mitigationSecondaryShield;
		} else if (weapon->getSlotPosition() & SLOTP_TWO_HAND) {
			defenseValue = (weapon->getDefense() + m_player.getEquippedWeaponProficiency().defense) + (weapon->getExtraDefense() + m_player.getEquippedWeaponProficiency().weaponShieldMod);
			shieldFactor = m_player.vocation->mitigationSecondaryShield;
		} else {
			// Vocation Adjustment: weapon type has a much larger impact on mitigation -- a one-handed
			// weapon now contributes its full defense (not just extra defense), like two-handed weapons.
			defenseValue += weapon->getDefense() + weapon->getExtraDefense() + m_player.getEquippedWeaponProficiency().weaponShieldMod;
			shieldFactor = m_player.vocation->mitigationPrimaryShield;
		}
	}

	float mitigation = std::ceil(((((skill * m_player.vocation->mitigationFactor) + (shieldFactor * static_cast<float>(defenseValue))) / 100.0f) * fightFactor * distanceFactor) * 100.0f) / 100.0f;
	mitigation += (mitigation * static_cast<float>(getMitigationMultiplier())) / 100.f;
	return mitigation;
}

WheelGemBasicModifier_t PlayerWheel::selectBasicModifier2(WheelGemBasicModifier_t modifier1) const {
	WheelGemBasicModifier_t modifier = modifier1;
	while (modifier == modifier1) {
		modifier = wheelGemBasicSlot2Allowed[uniform_random(0, wheelGemBasicSlot2Allowed.size() - 1)];
	}
	return modifier;
}

std::string PlayerWheelGem::toString() const {
	return fmt::format("[PlayerWheelGem] uuid: {}, locked: {}, affinity: {}, quality: {}, basicModifier1: {}, basicModifier2: {}, supremeModifier: {}", uuid, locked, static_cast<IntType>(affinity), static_cast<IntType>(quality), static_cast<IntType>(basicModifier1), static_cast<IntType>(basicModifier2), static_cast<IntType>(supremeModifier));
}

void PlayerWheelGem::save(const std::shared_ptr<KV> &kv) const {
	kv->scoped("revealed")->set(uuid, serialize());
}
void PlayerWheelGem::remove(const std::shared_ptr<KV> &kv) const {
	kv->scoped("revealed")->remove(uuid);
}

PlayerWheelGem PlayerWheelGem::load(const std::shared_ptr<KV> &kv, const std::string &uuid) {
	auto val = kv->scoped("revealed")->get(uuid);
	if (!val || !val.has_value()) {
		return {};
	}
	return deserialize(uuid, val.value());
}

ValueWrapper PlayerWheelGem::serialize() const {
	return {
		{ "uuid", uuid },
		{ "locked", locked },
		{ "affinity", static_cast<IntType>(affinity) },
		{ "quality", static_cast<IntType>(quality) },
		{ "basicModifier1", static_cast<IntType>(basicModifier1) },
		{ "basicModifier2", static_cast<IntType>(basicModifier2) },
		{ "supremeModifier", static_cast<IntType>(supremeModifier) }
	};
}

PlayerWheelGem PlayerWheelGem::deserialize(const std::string &uuid, const ValueWrapper &val) {
	auto map = val.get<MapType>();
	if (map.empty()) {
		return {};
	}
	return {
		uuid,
		map["locked"]->get<BooleanType>(),
		static_cast<WheelGemAffinity_t>(map["affinity"]->get<IntType>()),
		static_cast<WheelGemQuality_t>(map["quality"]->get<IntType>()),
		static_cast<WheelGemBasicModifier_t>(map["basicModifier1"]->get<IntType>()),
		static_cast<WheelGemBasicModifier_t>(map["basicModifier2"]->get<IntType>()),
		static_cast<WheelGemSupremeModifier_t>(map["supremeModifier"]->get<IntType>())
	};
}

bool PlayerWheel::hasMonkQuest() const {
	const auto &kvScoped = m_player.kv()->scoped("quests")->scoped("the_way_of_the_monk_quest");
	if (!kvScoped) {
		return false;
	}

	const auto boolPointsWheel = kvScoped->get("boolPointsWheel");
	if (boolPointsWheel && boolPointsWheel->get<bool>()) {
		return true;
	}

	const auto questline = kvScoped->get("questline");
	return questline && questline->getNumber() >= 4;
}

int32_t PlayerWheel::checkRevelationPerkAscetic() const {
	int32_t damageBonus = 0;

	const uint16_t mantraTotal = m_player.getPlayer()->getMantraTotal();
	if (mantraTotal > 0) {
		const uint8_t stage = getStage(WheelStage_t::ASCETIC);
		if (stage >= 3) {
			damageBonus = static_cast<int32_t>(mantraTotal * -3);
		} else if (stage >= 2) {
			damageBonus = static_cast<int32_t>(mantraTotal * -2);
		} else if (stage >= 1) {
			damageBonus = static_cast<int32_t>(mantraTotal * -1);
		}
	}

	return damageBonus;
}

float PlayerWheel::checkRevelationPerkSanctuary() const {
	if (getOnThinkTimer(WheelOnThink_t::SANCTUARY) >= OTSYS_TIME()) {
		return m_harmonySanctuary;
	}
	return 1.0f;
}

bool PlayerWheel::setSanctuaryTimer(const std::string &spell) {
	if (getOnThinkTimer(WheelOnThink_t::SANCTUARY) >= OTSYS_TIME()) {
		return true;
	}

	if (harmonySpells.find(spell) == harmonySpells.end()) {
		return false;
	}

	setOnThinkTimer(WheelOnThink_t::SANCTUARY, OTSYS_TIME() + 5000);
	m_harmonySanctuary = 1.0 + (m_player.getHarmony() * 2) / 100.0; // harmony x 2%
	return true;
}
