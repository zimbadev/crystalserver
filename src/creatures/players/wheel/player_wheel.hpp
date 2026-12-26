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

#include "creatures/creatures_definitions.hpp"
#include "creatures/players/wheel/wheel_definitions.hpp"

class Creature;
class IOWheel;
class KV;
class NetworkMessage;
class Player;
class Spell;
class WheelModifierContext;
class ValueWrapper;

struct CombatDamage;

enum class WheelFragmentType_t : uint8_t;
enum class WheelGemAffinity_t : uint8_t;
enum class WheelGemBasicModifier_t : uint8_t;
enum class WheelGemQuality_t : uint8_t;
enum class WheelGemSupremeModifier_t : uint8_t;
enum CombatType_t : uint8_t;
enum skills_t : int8_t;
enum Vocation_t : uint16_t;

struct PlayerWheelGem {
	std::string uuid = {};
	bool locked = false;
	WheelGemAffinity_t affinity = {};
	WheelGemQuality_t quality = {};
	WheelGemBasicModifier_t basicModifier1 = {};
	WheelGemBasicModifier_t basicModifier2 = {};
	WheelGemSupremeModifier_t supremeModifier = {};

	std::string toString() const;

	explicit operator bool() const {
		return !uuid.empty();
	}

	void save(const std::shared_ptr<KV> &kv) const;

	void remove(const std::shared_ptr<KV> &kv) const;

	static PlayerWheelGem load(const std::shared_ptr<KV> &kv, const std::string &uuid);

private:
	ValueWrapper serialize() const;

	static PlayerWheelGem deserialize(const std::string &uuid, const ValueWrapper &val);
};

struct PromotionScroll {
	uint16_t itemId;
	std::string name;
	uint8_t extraPoints;
};

class PlayerWheel {
public:
	explicit PlayerWheel(Player &initPlayer);

	void loadActiveGems();
	void saveActiveGems() const;
	void loadRevealedGems();
	void saveRevealedGems() const;

	bool scrollAcquired(const std::string &scrollName);
	bool unlockScroll(const std::string &scrollName);
	void loadKVScrolls();
	void saveKVScrolls() const;
	void loadKVHuntingTaskShopExtraPoints();
	void saveKVHuntingTaskShopExtraPoints() const;
	// Winter Update 2026: promotion points bought with Elite Bounty Points (own pool of up to 50)
	void loadKVEliteBountyShopExtraPoints();
	void saveKVEliteBountyShopExtraPoints() const;
	uint16_t getEliteBountyShopExtraPoints() const;
	void addEliteBountyShopExtraPoints(uint16_t amount);

	uint16_t getExtraPointsFromHuntingTaskShop() const;
	void addExtraPointsFromHuntingTaskShop(uint16_t amount);

	void loadKVModGrades();
	void saveKVModGrades() const;

	/*
	 * Functions for load and save player database informations
	 */
	void loadDBPlayerSlotPointsOnLogin();
	bool saveDBPlayerSlotPointsOnLogout() const;
	bool isDataLoaded() const {
		return m_wheelDataLoaded;
	}

	/*
	 * Functions for manipulate the client bytes
	 */
	bool checkSavePointsBySlotType(WheelSlots_t slotType, uint16_t points);

	/**
	 * @brief Handles retry errors for saving slot points.
	 *
	 * @details This function iterates over the retry table and attempts to save slot points for each entry.
	 * @details If the points are successfully saved, the error counter is decremented. If the points cannot be saved,
	 * @details the entry is added to a temporary table for further retry.
	 *
	 * @param retryTable The vector containing the slot information to be retried.
	 * @param errors The error counter that keeps track of the number of errors encountered.
	 */
	void saveSlotPointsHandleRetryErrors(std::vector<SlotInfo> &retryTable, int &errors);

	/**
	 * @brief Saves the slot points when the save (ok) button is pressed.
	 * @param msg Network message containing slot data.
	 * @details If maximum number of points allowed for the slot, an error message is sent to the player and the function returns.
	 */
	void saveSlotPointsOnPressSaveButton(NetworkMessage &msg);
	void addPromotionScrolls(NetworkMessage &msg) const;
	void addGems(NetworkMessage &msg) const;
	void addGradeModifiers(NetworkMessage &msg) const;
	void improveGemGrade(WheelFragmentType_t fragmentType, uint8_t pos);
	void sendOpenWheelWindow(NetworkMessage &msg, uint32_t ownerId);
	void sendGiftOfLifeCooldown() const;

	/*
	 * Functions for load relevant wheel data
	 */
	void initializePlayerData();

	/*
	 * Wheel Spells Methods
	 */
	int getSpellAdditionalTarget(const std::string &spellName) const;
	int getSpellChainRange(const std::string &spellName) const;
	int getSpellAdditionalDuration(const std::string &spellName) const;
	bool getSpellAdditionalArea(const std::string &spellName) const;

	bool handleTwinBurstsCooldown(const std::shared_ptr<Player> &player, const std::string &spellName, int spellCooldown, int rateCooldown) const;
	bool handleBeamMasteryCooldown(const std::shared_ptr<Player> &player, const std::string &spellName, int spellCooldown, int rateCooldown) const;

	/*
	 * Functions for manage slots
	 */
	bool canSelectSlotFullOrPartial(WheelSlots_t slot) const;
	bool canPlayerSelectPointOnSlot(WheelSlots_t slot, bool recursive) const;

	/*
	 * Functions for manage points
	 */
	/**
	 * @brief Returns the total wheel points for the player.
	 *
	 * This function calculates the wheel points for the player based on their level.
	 * Extra points can either be included or not in the calculation depending on the value of the includeExtraPoints parameter.
	 *
	 * @note In the sendOpenWheelWindow function, extra points are not included (false is passed) because they are already sent separately in a different byte.
	 *
	 * @param includeExtraPoints If true, extra points are included in the total returned. If false, only the base points are returned. Default is true.
	 * @return The total wheel points for the player. Includes extra points if includeExtraPoints is true.
	 */
	uint16_t getWheelPoints(bool includeExtraPoints = true) const;
	uint16_t getExtraPoints() const;

	uint8_t getMaxPointsPerSlot(WheelSlots_t slot) const;
	uint16_t getUnusedPoints() const;

	void reclaimExcessPoints();

	void setPlayerCombatStats(CombatType_t type, int32_t leechAmount);

	void reloadPlayerData() const;

	void registerPlayerBonusData();

	void loadPlayerBonusData();

	void loadDedicationAndConvictionPerks();

	/**
	 * @brief Adds a spell to the spells vector.
	 * @details This function adds a spell to the player's spells vector, only if the spell doesn't already exist in the vector.
	 * @param spellName The name of the spell to be added.
	 */
	void addSpellToVector(const std::string &spellName);
	void loadRevelationPerks();

	WheelStageEnum_t getPlayerSliceStage(const std::string &color) const;

	std::tuple<int, int> getLesserGradeCost(uint8_t grade) const;
	std::tuple<int, int> getGreaterGradeCost(uint8_t grade) const;

	void printPlayerWheelMethodsBonusData(const PlayerWheelMethodsBonusData &bonusData) const;

private:
	void addInitialGems();
	/*
	 * Open wheel functions helpers
	 */
	bool canOpenWheel() const;

	/**
	 * @brief Get the options available to the player for changing points.

	 * @param ownerId The ID of the owner to check for.
	 * @return uint8_t The option code representing what the player can do:
	 * @return 0 for "Cannot change points",
	 * @return  1 for "Can increase and decrease points",
	 * @return 2 for "Can increase points but cannot decrease id".

	 * @details
	 * The function starts by checking if the player ID matches the provided owner ID.
	 * If they do not match, the function returns 0, indicating that the player cannot change points.

	 * If the player ID does match the owner ID, the function checks if the player is within the temple range,
	 * assumed to be within 10 square meters. If the player is within the temple range,
	 * the function returns 1, indicating that the player can increase and decrease points.

	 * If the player is not within the temple range, the function returns 2,
	 * indicating that the player can increase points but cannot decrease the ID.
	 */
	uint8_t getOptions(uint32_t ownerId) const;

	std::shared_ptr<KV> gemsKV() const;
	std::shared_ptr<KV> gemsGradeKV(WheelFragmentType_t quality, uint8_t pos) const;
	uint8_t getGemGrade(WheelFragmentType_t quality, uint8_t pos) const;

	std::vector<PlayerWheelGem> getRevealedGems() const;
	/// Gems that give their mods: socketed in an unlocked vessel of their quality.
	std::vector<PlayerWheelGem> getActiveGems() const;

	/// Index of the gem in the revealed list, -1 when the uuid is empty or unknown.
	int32_t findRevealedGemIndex(const std::string &uuid) const;
	bool isGemSocketed(const std::string &uuid) const;
	/// Puts the gem in the first free unlocked vessel of its quality. Returns false when there is none.
	bool placeGemInFreeVessel(const PlayerWheelGem &gem, std::array<std::string, WHEEL_GEM_VESSEL_COUNT> &vessels) const;
	/// One time move of the gems of the old `gems.active.<Domain>` keys into vessels.
	void migrateLegacyActiveGems();
	void sendVesselMigrationNotice();
	/// Fragment Workshop: health, mana and capacity for every grade step of the mods.
	void applyFragmentWorkshopBonus();

	// Domain switch of the 15.30 Gem Atelier, only reachable with a 15.30 client
	static uint64_t getGemRotateCost(WheelGemQuality_t quality);

	static uint64_t getGemRevealCost(WheelGemQuality_t quality);

	void resetPlayerData();

	// Members variables
	const uint16_t m_minLevelToStartCountPoints = 50;
	uint16_t m_pointsPerLevel = 1;

public:
	// Wheel of destiny
	void onThink(bool force = false);
	void checkAbilities();
	void checkGiftOfLife();
	bool checkBattleInstinct();
	bool checkPositionalTactics();
	bool checkBallisticMastery();
	bool checkCombatMastery();
	bool checkDivineEmpowerment();
	int32_t checkDrainBodyLeech(const std::shared_ptr<Creature> &target, skills_t skill) const;
	int32_t checkBeamMasteryDamage() const;
	int32_t checkBattleHealingAmount() const;
	double checkBlessingGroveHealingByTarget(const std::shared_ptr<Creature> &target) const;
	int32_t checkTwinBurstByTarget(const std::shared_ptr<Creature> &target) const;
	int32_t checkExecutionersThrow(const std::shared_ptr<Creature> &target) const;
	int32_t checkDivineGrenade(const std::shared_ptr<Creature> &target) const;
	int32_t checkAvatarSkill(WheelAvatarSkill_t skill) const;
	int32_t checkFocusMasteryDamage();
	int32_t checkElementSensitiveReduction(CombatType_t type) const;
	// Wheel of destiny - General functions:
	void reduceAllSpellsCooldownTimer(int32_t value) const;
	void resetUpgradedSpells();
	void upgradeSpell(const std::string &name);
	void downgradeSpell(const std::string &name);
	// Wheel of destiny - Header set:
	/**
	 * @brief Sets the value of a specific stage in the Wheel of Destiny.
	 *
	 * This function sets the value of the specified stage in the Wheel of Destiny to the provided value.
	 *
	 * @param type The type of the stage to set.
	 * @param value The value to set for the stage.
	 */
	void setStage(WheelStage_t type, uint8_t value);

	/**
	 * @brief Sets the on-think timer value for a specific on-think type in the Wheel of Destiny.
	 *
	 * This function sets the on-think timer value for the specified on-think type in the Wheel of Destiny
	 * to the provided time value.
	 *
	 * @param type The type of the on-think timer to set.
	 * @param time The time value to set for the on-think timer.
	 */
	void setOnThinkTimer(WheelOnThink_t type, int64_t time);

	/**
	 * @brief Sets the value of a specific major stat in the Wheel of Destiny.
	 *
	 * This function sets the value of the specified major stat in the Wheel of Destiny to the provided value.
	 *
	 * @param type The type of the major stat to set.
	 * @param value The value to set for the major stat.
	 */
	void setMajorStat(WheelMajor_t type, int32_t value);

	/**
	 * @brief Sets the value of a specific specialized magic in the Wheel of Destiny.
	 *
	 * This function sets the value of the specified specialized magic in the Wheel of Destiny to the provided value.
	 *
	 * @param type The type of the combat to set the specialized magic.
	 * @param value The value to set for the specialized magic.
	 */
	void setSpecializedMagic(CombatType_t type, int32_t value);

	/**
	 * @brief Sets the value of a specific instant in the Wheel of Destiny.
	 *
	 * This function sets the value of the specified instant in the Wheel of Destiny to the provided toggle value.
	 *
	 * @param type The type of the instant to set.
	 * @param toggle The toggle value to set for the instant.
	 */
	void setInstant(WheelInstant_t type, bool toggle);

	/**
	 * @brief Adds the value of a specific stat in the Wheel of Destiny.
	 *
	 * This function sets the value of the specified stat in the Wheel of Destiny to the provided value.
	 *
	 * @param type The type of the stat to set.
	 * @param value The value to set for the stat.
	 */
	void addStat(WheelStat_t type, int32_t value);

	/**
	 * @brief Adds the value of a specific resistance in the Wheel of Destiny.
	 *
	 * This function sets the value of the specified resistance in the Wheel of Destiny to the provided value.
	 *
	 * @param type The type of the resistance to set.
	 * @param value The value to set for the resistance.
	 */
	void addResistance(CombatType_t type, int32_t value);

	/**
	 * @brief Sets the value of a specific instant in the Wheel of Destiny based on its spell name.
	 *
	 * This function sets the value of the specified instant in the Wheel of Destiny based on its name,
	 * toggling it on or off. It also applies additional effects based on the instant name.
	 *
	 * @param name The name of the instant to set.
	 * @param value The toggle value to set for the instant.
	 */
	void setSpellInstant(const std::string &name, bool value);
	void resetResistance();
	void resetStats();

	// Wheel of destiny - Header get:
	bool getInstant(WheelInstant_t type) const;
	bool getHealingLinkUpgrade(const std::string &spell) const;
	uint8_t getStage(std::string_view name) const;
	uint8_t getStage(WheelStage_t type) const;
	WheelSpellGrade_t getSpellUpgrade(const std::string &name) const;
	int32_t getMajorStat(WheelMajor_t type) const;
	int32_t getSpecializedMagic(CombatType_t type) const;
	int32_t getStat(WheelStat_t type) const;
	int32_t getResistance(CombatType_t type) const;
	int32_t getMajorStatConditional(const std::string &instant, WheelMajor_t major) const;
	int64_t getOnThinkTimer(WheelOnThink_t type) const;
	bool getInstant(std::string_view name) const;
	double getMitigationMultiplier() const;

	// Wheel of destiny - Specific functions
	uint32_t getGiftOfLifeTotalCooldown() const;
	uint8_t getGiftOfLifeValue() const;
	int32_t getGiftOfCooldown() const;
	void setGiftOfCooldown(int32_t value, bool isOnThink);
	void decreaseGiftOfCooldown(int32_t value);

	void sendOpenWheelWindow(uint32_t ownerId) const;

	uint16_t getPointsBySlotType(WheelSlots_t slotType) const;

	const std::array<uint16_t, 37> &getSlots() const;

	void setPointsBySlotType(uint8_t slotType, uint16_t points);

	std::shared_ptr<Spell> getCombatDataSpell(CombatDamage &damage);

	const PlayerWheelMethodsBonusData &getBonusData() const;

	PlayerWheelMethodsBonusData &getBonusData();

	void setWheelBonusData(const PlayerWheelMethodsBonusData &newBonusData);

	// Combat functions
	uint8_t getBeamAffectedTotal(const CombatDamage &tmpDamage) const;
	void updateBeamMasteryDamage(CombatDamage &tmpDamage, uint8_t &beamAffectedTotal, uint8_t &beamAffectedCurrent) const;
	/**
	 * @brief Checks if the player has the "Battle Healing" instant active and, if so, heals the player.
	 *
	 * This function checks if a creature is a player and if the player is not removed from the game world.
	 * If the player has the "Battle Healing" instant active, the player is healed by an amount defined by the
	 * checkBattleHealingAmount() function.
	 *
	 * @param creature The creature to check and potentially heal.
	 */
	void healIfBattleHealingActive() const;
	/**
	 * @brief Adjusts the incoming damage based on the player's resistance and avatar skill.
	 *
	 * This function uses the player's Wheel of Destiny to calculate resistance to a specific type of damage.
	 * It then applies this resistance to the incoming damage. Afterwards, it further reduces the damage
	 * based on the player's avatar skill.
	 *
	 * @param damage The incoming damage, which will be adjusted within this function.
	 * @param combatType The type of combat or damage to be resisted.
	 */
	void adjustDamageBasedOnResistanceAndSkill(int32_t &damage, CombatType_t combatType) const;

	/**
	 * @brief Calculate and return all values required for the mitigation calculation.
	 * @return The calculated mitigation value.
	 */
	float calculateMitigation() const;
	PlayerWheelGem &getGem(uint16_t index);
	PlayerWheelGem &getGem(const std::string &uuid);
	uint16_t getGemIndex(const std::string &uuid) const;
	void revealGem(WheelGemQuality_t quality);
	/// Emit CIP SpellDataModification (S 0x60) for current wheel spell grades.
	void sendSpellDataModifications() const;
	void destroyGem(uint16_t index);
	/// 15.30 Gem Atelier only: the domain has no effect on the vessels, it is kept for the old client layout.
	void switchGemDomain(uint16_t index);
	/**
	 * @brief Reshape (Winter Update 2026): rerolls one mod of a revealed gem.
	 * @param index Index of the gem in the revealed list.
	 * @param modIndex 0 = first basic mod, 1 = second basic mod, 2 = supreme mod.
	 */
	void reshapeGem(uint16_t index, uint8_t modIndex);

	/**
	 * @brief Reshape on 15.40, step 1 (C2S 0xE7 action 5: u16 gem index, u8 mod position): takes the price,
	 * rolls the mod and answers with the result (S2C 0xC5 type 1). Nothing changes on the gem yet.
	 */
	void attemptReshapeGem(uint16_t index, uint8_t modIndex);

	/**
	 * @brief Reshape on 15.40, step 2 ("take the new mod"): puts the mod rolled by the last attempt on the gem.
	 * Charges nothing; "keep the old mod" sends nothing, so the paid roll is simply dropped.
	 */
	void commitReshapeGem(uint16_t index, uint8_t modIndex);
	void toggleGemLock(uint16_t index);
	/// Number of unlocked gem vessels: one for every full Gem Vessel slice, vessels unlock in order 0..7.
	uint8_t getUnlockedVesselCount() const;
	/**
	 * @brief Replaces the socketed gems (C2S 0x62 of a 15.33 client).
	 * @param gemIndexes Revealed gem index per vessel, -1 for an empty vessel. Entries that are not valid
	 * (unknown gem, wrong quality, gem used twice, locked vessel) leave the vessel empty.
	 */
	void setVesselGems(const std::array<int32_t, WHEEL_GEM_VESSEL_COUNT> &gemIndexes);
	/**
	 * @brief Replaces the socketed gems with the up to four gems a 15.30 client sends per domain.
	 * @details Gems that are already socketed keep their vessel, the others go to the first free unlocked
	 * vessel of their quality.
	 */
	void setLegacyActiveGems(const std::vector<uint16_t> &gemIndexes);
	void addRevelationBonus(WheelGemAffinity_t affinity, uint16_t points);
	void resetRevelationBonus();
	void addSpellBonus(const std::string &spellName, const WheelSpells::Bonus &bonus);

	int32_t getSpellBonus(const std::string &spellName, WheelSpellBoost_t boost) const;

	WheelGemBasicModifier_t selectBasicModifier2(WheelGemBasicModifier_t modifier1) const;

	bool hasMonkQuest() const;
	int32_t checkRevelationPerkAscetic() const;
	float checkRevelationPerkSanctuary() const;
	bool setSanctuaryTimer(const std::string &spell);

private:
	void resetRevelationState();
	void processActiveGems();
	void applyStageBonuses();
	void applyStageBonusForColor(const std::string &color);
	void applyRedStageBonus(uint8_t stageValue, Vocation_t vocationEnum);
	void applyPurpleStageBonus(uint8_t stageValue, Vocation_t vocationEnum);
	void applyBlueStageBonus(uint8_t stageValue, Vocation_t vocationEnum);

	friend class Player;
	// Reference to the player
	Player &m_player;

	// Starting count in 1 (1-37), slot enums are from 1 to 36, but the index always starts at 0 in c++
	std::array<uint16_t, magic_enum::enum_count<WheelSlots_t>() + 1> m_wheelSlots = {};
	std::array<uint16_t, 4> m_bonusRevelationPoints = { 0, 0, 0, 0 };

	PlayerWheelMethodsBonusData m_playerBonusData;
	std::unique_ptr<WheelModifierContext> m_modifierContext;

	uint8_t m_modsMaxGrade = {};
	std::array<uint8_t, 49> m_basicGrades = { 0 };
	std::array<uint8_t, WHEEL_GEM_SUPREME_MODIFIER_COUNT> m_supremeGrades = { 0 };

	std::array<uint8_t, static_cast<size_t>(WheelStage_t::STAGE_COUNT)> m_stages = { 0 };
	std::array<int64_t, static_cast<size_t>(WheelOnThink_t::TOTAL_COUNT)> m_onThink = { 0 };
	std::array<int32_t, static_cast<size_t>(WheelStat_t::TOTAL_COUNT)> m_stats = { 0 };
	std::array<int32_t, static_cast<size_t>(WheelMajor_t::TOTAL_COUNT)> m_majorStats = { 0 };
	std::array<bool, static_cast<size_t>(WheelInstant_t::INSTANT_COUNT)> m_instant = { false };
	std::array<int32_t, COMBAT_COUNT> m_resistance = { 0 };
	std::array<int32_t, COMBAT_COUNT> m_specializedMagic = { 0 };

	int32_t m_creaturesNearby = 0;
	int64_t m_lastClientUpdate = 0;
	bool m_pendingClientUpdate = false;
	std::map<std::string, WheelSpellGrade_t> m_spellsSelected;
	std::vector<std::string> m_learnedSpellsSelected;
	std::unordered_map<std::string, WheelSpells::Bonus> m_spellsBonuses;
	std::unordered_set<std::string> m_beamMasterySpells;

	std::vector<PromotionScroll> m_unlockedScrolls;
	uint16_t m_extraPointsFromHuntingTaskShop = 0;
	uint16_t m_extraPointsFromEliteBountyShop = 0;

	// True only after the full login load sequence (loadDBPlayerSlotPointsOnLogin +
	// gems + scrolls + hunting points + mod grades) has completed for this Player
	// instance. The unconditional KV/DB saves on savePlayer must NOT run before
	// this is set, otherwise a save firing on a partially-constructed wheel would
	// overwrite good KV data (active gems, promo points, scrolls) with empty/default
	// in-memory values — permanently destroying them.
	bool m_wheelDataLoaded = false;

public:
	bool isWheelDataLoaded() const {
		return m_wheelDataLoaded;
	}
	void setWheelDataLoaded(bool loaded) {
		m_wheelDataLoaded = loaded;
	}

private:
	// uuid of the gem in each vessel, empty string for an empty vessel
	std::array<std::string, WHEEL_GEM_VESSEL_COUNT> m_vesselGems;
	// 15.40 reshape: the mod rolled (and paid for) by the last attempt, until the player takes it or attempts again
	struct PendingGemReshape {
		std::string uuid;
		uint8_t modIndex = 0;
		uint8_t modifier = 0;
	};
	std::optional<PendingGemReshape> m_pendingReshape;
	// Checks and price of a reshape, then the rolled mod value; nothing is changed on the gem
	std::optional<uint8_t> chargeAndRollReshape(const PlayerWheelGem &gem, uint16_t index, uint8_t modIndex);
	// Puts a rolled mod value on the gem and refreshes what depends on it
	void applyReshapedMod(PlayerWheelGem &gem, uint8_t modIndex, uint8_t modifier);
	// Set by the vessel migration, the message is sent on the next think with a client
	bool m_vesselMigrationNotice = false;
	uint8_t m_vesselMigrationUnplaced = 0;
	std::vector<PlayerWheelGem> m_revealedGems;
	std::vector<PlayerWheelGem> m_destroyedGems;

	float m_harmonySanctuary = 1.0f;

	// True once the wheel data of the player was loaded (see loadDBPlayerSlotPointsOnLogin)
	bool m_loadedFromStorage = false;
};
