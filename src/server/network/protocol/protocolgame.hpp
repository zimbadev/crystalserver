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

#include <unordered_map>

#include "core.hpp"
#include "server/network/protocol/protocol.hpp"
#include "creatures/creatures_definitions.hpp"
#include "enums/disconnect_client.hpp"
#include "game/movement/position.hpp"
#include "utils/utils_definitions.hpp"

enum class PlayerIcon : uint8_t;
enum class IconBakragore : uint8_t;
enum class ForgeAction_t : uint8_t;
enum MessageClasses : uint8_t;
enum ReturnValue : uint16_t;
enum TextColor_t : uint8_t;
enum OperatingSystem_t : uint8_t;
enum ChannelEvent_t : uint8_t;
enum CyclopediaCharacterInfoType_t : uint8_t;
enum Resource_t : uint8_t;
enum class VipStatus_t : uint8_t;
enum SpellGroup_t : uint8_t;
enum Slots_t : uint8_t;
enum skills_t : int8_t;
enum CombatType_t : uint8_t;
enum SoundEffect_t : uint16_t;
enum class HouseAuctionType : uint8_t;

class NetworkMessage;
class Player;
class VIPGroup;
class Game;
class House;
class Container;
class Tile;
class Connection;
class ProtocolGame;
class PreySlot;
class TaskHuntingSlot;
class TaskHuntingOption;
class BountyTaskData;
class WeeklyTaskData;
class Item;
class Party;
class Creature;
class MonsterType;
class Npc;

struct ModalWindow;
struct Position;
struct Outfit_t;
struct RecentDeathEntry;
struct RecentPvPKillEntry;
struct Achievement;
struct MarketOffer;
struct ShopBlock;
struct MarketOfferEx;
struct HistoryMarketOffer;
struct LightInfo;
struct NpcDialogOptions;

using ProtocolGame_ptr = std::shared_ptr<ProtocolGame>;
using ItemVector = std::vector<std::shared_ptr<Item>>;
using InvitedMap = std::map<uint32_t, std::shared_ptr<Player>>;
using UsersMap = std::map<uint32_t, std::shared_ptr<Player>>;
using MarketOfferList = std::list<MarketOffer>;
using HistoryMarketOfferList = std::list<HistoryMarketOffer>;
using ItemsTierCountList = std::map<uint16_t, std::map<uint8_t, uint32_t>>;
using StashItemList = std::unordered_map<uint16_t, uint32_t>;
using HouseMap = std::map<uint32_t, std::shared_ptr<House>>;

struct TextMessage {
	TextMessage() = default;
	TextMessage(MessageClasses initType, std::string initText) :
		type(initType), text(std::move(initText)) { }

	MessageClasses type = MESSAGE_STATUS;
	std::string text;
	Position position;
	uint16_t channelId {};
	struct
	{
		int32_t value {};
		TextColor_t color = TEXTCOLOR_NONE;
	} primary, secondary;
};

static constexpr size_t MAX_KNOWN_CREATURES = 1300;

class ProtocolGame final : public Protocol {
public:
	// Static protocol information.
	enum { SERVER_SENDS_FIRST = true };
	// Not required as we send first.
	enum { PROTOCOL_IDENTIFIER = 0 };
	enum { USE_CHECKSUM = true };

	static const char* protocol_name() {
		return "gameworld protocol";
	}

	explicit ProtocolGame(const Connection_ptr &initConnection);

	void login(const std::string &name, uint32_t accnumber, OperatingSystem_t operatingSystem);
	void logout(bool displayEffect, bool forced);

	void AddItem(NetworkMessage &msg, const std::shared_ptr<Item> &item);
	void AddItem(NetworkMessage &msg, uint16_t id, uint8_t count, uint8_t tier) const;

	uint16_t getVersion() const {
		return version;
	}

	int32_t getClientVersion() const {
		return clientVersion;
	}

	// True for Winter Update 2026 clients (15.33 test build, 15.40 live).
	// Use it for every message whose layout differs from 15.30.
	bool isWinter2026() const {
		return !oldProtocol && clientVersion >= CLIENT_VERSION_WINTER;
	}

private:
	ProtocolGame_ptr getThis() {
		return std::static_pointer_cast<ProtocolGame>(shared_from_this());
	}
	void connect(const std::string &playerName, OperatingSystem_t operatingSystem);
	void disconnectClient(const std::string &message, DisconnectClient_t reason = DisconnectClient_t::Default) const;
	void writeToOutputBuffer(NetworkMessage &msg);

	void release() override;

	void checkCreatureAsKnown(uint32_t id, bool &known, uint32_t &removedKnown);
	void removeCreature(uint32_t id);

	bool canSee(int32_t x, int32_t y, int32_t z) const;
	bool canSee(const std::shared_ptr<Creature> &) const;
	bool canSee(const Position &pos) const;

	// we have all the parse methods
	void parsePacket(NetworkMessage &msg) override;
	void parsePacketFromDispatcher(NetworkMessage &msg, uint8_t recvbyte);
	void onRecvFirstMessage(NetworkMessage &msg) override;
	void sendLoginChallenge() override;

	// Parse methods
	void parseAutoWalk(NetworkMessage &msg);
	void parseSetOutfit(NetworkMessage &msg);
	void parseSay(NetworkMessage &msg);
	void parseLookAt(NetworkMessage &msg);
	void parseLookInBattleList(NetworkMessage &msg);

	void parseQuickLoot(NetworkMessage &msg);
	void parseLootContainer(NetworkMessage &msg);
	void parseQuickLootBlackWhitelist(NetworkMessage &msg);

	void sendCreatureHelpers(uint32_t creatureId, uint16_t helpers);

	// Depot search
	void sendDepotItems(const ItemsTierCountList &itemMap, uint16_t count);
	void sendCloseDepotSearch();
	void sendDepotSearchResultDetail(uint16_t itemId, uint8_t tier, uint32_t depotCount, const ItemVector &depotItems, uint32_t inboxCount, const ItemVector &inboxItems, uint32_t stashCount);
	void parseOpenDepotSearch();
	void parseCloseDepotSearch();
	void parseDepotSearchItemRequest(NetworkMessage &msg);
	void parseOpenParentContainer(NetworkMessage &msg);
	void parseRetrieveDepotSearch(NetworkMessage &msg);

	void parseFightModes(NetworkMessage &msg);
	void parseAttack(NetworkMessage &msg);
	void parseFollow(NetworkMessage &msg);

	void sendSessionEndInformation(SessionEndInformations information);

	void sendItemInspection(uint16_t itemId, uint8_t itemCount, const std::shared_ptr<Item> &item, uint8_t inspectionType);
	void parseInspectionObject(NetworkMessage &msg);

	void parseFriendSystemAction(NetworkMessage &msg);
	void sendSocialList(uint8_t type);
	void sendSocialSettings();
	void sendSocialProfile(uint32_t account, const std::string &name);
	void inspectSocialCharacter(uint32_t characterId);
	void sendSocialBadges();

	void parseCyclopediaCharacterInfo(NetworkMessage &msg);

	void parseHighscores(NetworkMessage &msg);
	void parseSoulSeals(NetworkMessage &msg);
	void sendHighscoresNoData();
	void sendHighscores(const std::string &selectedWorld, const std::vector<HighscoreCharacter> &characters, uint8_t categoryId, uint32_t vocationBaseId, uint16_t page, uint16_t pages, uint32_t updateTimer);

	void parseGreet(NetworkMessage &msg);
	void parseBugReport(NetworkMessage &msg);
	void parseOfferDescription(NetworkMessage &msg);
	void parsePreyAction(NetworkMessage &msg);

	void parseBountyTaskAction(NetworkMessage &msg);
	// Daily Reward (moved out of the Lua module into the source with the Winter Update 2026 port)
	void parseOpenDailyReward(NetworkMessage &msg);
	void parseOpenDailyRewardHistory(NetworkMessage &msg);
	void parseSelectDailyReward(NetworkMessage &msg);
	void parseSendResourceBalance();
	void parseSendResourceBalance(NetworkMessage &msg);
	void parseRuleViolationReport(NetworkMessage &msg);

	void parseBestiarySendRaces();
	void parseBestiarySendCreatures(NetworkMessage &msg);
	void sendBestiaryCharms();
	void sendBestiaryEntryChanged(uint16_t raceid);
	void refreshCyclopediaMonsterTracker(const std::unordered_set<std::shared_ptr<MonsterType>> &trackerSet, bool isBoss);
	void sendTeamFinderList();
	void sendLeaderTeamFinder(bool reset);
	void createLeaderTeamFinder(NetworkMessage &msg);
	void parsePartyAnalyzerAction(NetworkMessage &msg) const;
	void parseLeaderFinderWindow(NetworkMessage &msg);
	void parseMemberFinderWindow(NetworkMessage &msg);
	void parseSetClientOptions(NetworkMessage &msg);
	void parseGetGuildMessage();
	void parseEditGuildMessage(NetworkMessage &msg);
	void parseGetTextForReport(NetworkMessage &msg);
	void parseSendBuyCharmRune(NetworkMessage &msg);
	void parseBestiarysendMonsterData(NetworkMessage &msg);
	void parseCyclopediaMonsterTracker(NetworkMessage &msg);

	void parseTutorialChangeVocation(NetworkMessage &msg);
	void parseTeleport(NetworkMessage &msg);
	void parseStartOfflineTraining(NetworkMessage &msg);
	void parseThrow(NetworkMessage &msg);
	void parseUseItemEx(NetworkMessage &msg);
	void parseUseWithCreature(NetworkMessage &msg);
	void parseUseItem(NetworkMessage &msg);
	void parseCloseContainer(NetworkMessage &msg);
	void parseUpArrowContainer(NetworkMessage &msg);
	void parseUpdateContainer(NetworkMessage &msg);
	void parseTextWindow(NetworkMessage &msg);
	void parseHouseWindow(NetworkMessage &msg);

	void parseLookInShop(NetworkMessage &msg);
	void parsePlayerBuyOnShop(NetworkMessage &msg);
	void parsePlayerSellOnShop(NetworkMessage &msg);

	void parseQuestLine(NetworkMessage &msg);

	void parseInviteToParty(NetworkMessage &msg);
	void parseJoinParty(NetworkMessage &msg);
	void parseRevokePartyInvite(NetworkMessage &msg);
	void parsePassPartyLeadership(NetworkMessage &msg);
	void parseEnableSharedPartyExperience(NetworkMessage &msg);

	void parseToggleMount(NetworkMessage &msg);

	// Imbuements
	void parseApplyImbuement(NetworkMessage &msg);
	void parseClearImbuement(NetworkMessage &msg);
	void parseCloseImbuementWindow(NetworkMessage &msg);

	void parseModalWindowAnswer(NetworkMessage &msg);
	void parseRewardChestCollect(NetworkMessage &msg);

	void parseBrowseField(NetworkMessage &msg);
	void parseSeekInContainer(NetworkMessage &msg);

	// trade methods
	void parseRequestTrade(NetworkMessage &msg);
	void parseLookInTrade(NetworkMessage &msg);

	// market methods
	void parseMarketLeave();
	void parseMarketBrowse(NetworkMessage &msg);
	void parseMarketCreateOffer(NetworkMessage &msg);
	void parseMarketCancelOffer(NetworkMessage &msg);
	void parseMarketAcceptOffer(NetworkMessage &msg);

	// VIP methods
	void parseAddVip(NetworkMessage &msg);
	void parseRemoveVip(NetworkMessage &msg);
	void parseEditVip(NetworkMessage &msg);
	void parseVipGroupActions(NetworkMessage &msg);

	void parseRotateItem(NetworkMessage &msg);
	void parseConfigureShowOffSocket(NetworkMessage &msg);
	void parseWrapableItem(NetworkMessage &msg);

	// Channel tabs
	void parseChannelInvite(NetworkMessage &msg);
	void parseChannelExclude(NetworkMessage &msg);
	void parseOpenChannel(NetworkMessage &msg);
	void parseOpenPrivateChannel(NetworkMessage &msg);
	void parseCloseChannel(NetworkMessage &msg);

	// Imbuement info
	void addImbuementInfo(NetworkMessage &msg, uint16_t imbuementId, bool isScroll) const;

	// Send functions
	void sendChannelMessage(const std::string &author, const std::string &text, SpeakClasses type, uint16_t channel);
	void sendChannelEvent(uint16_t channelId, const std::string &playerName, ChannelEvent_t channelEvent);
	void sendClosePrivate(uint16_t channelId);
	void sendCreatePrivateChannel(uint16_t channelId, const std::string &channelName);
	void sendChannelsDialog();
	void sendChannel(uint16_t channelId, const std::string &channelName, const UsersMap* channelUsers, const InvitedMap* invitedUsers);
	void sendOpenPrivateChannel(const std::string &receiver);
	void sendExperienceTracker(int64_t rawExp, int64_t finalExp);
	void sendToChannel(const std::shared_ptr<Creature> &creature, SpeakClasses type, const std::string &text, uint16_t channelId);
	void sendPrivateMessage(const std::shared_ptr<Player> &speaker, SpeakClasses type, const std::string &text);
	void sendIcons(const std::unordered_set<PlayerIcon> &iconSet, const IconBakragore iconBakragore);
	void sendFYIBox(const std::string &message);

	void openImbuementWindow(const Imbuement_Window_t type, const std::shared_ptr<Item> &item = nullptr);
	void sendImbuementResult(const std::string &message);
	void closeImbuementWindow();

	void sendItemsPrice();

	// Forge System
	void sendForgingData();
	void sendOpenForge();
	void sendForgeError(ReturnValue returnValue);
	void closeForgeWindow();
	void parseForgeEnter(NetworkMessage &msg);
	void parseForgeBrowseHistory(NetworkMessage &msg);

	void sendForgeResult(ForgeAction_t actionType, uint16_t leftItemId, uint8_t leftTier, uint16_t rightItemId, uint8_t rightTier, bool success, uint8_t bonus, uint8_t coreCount, bool convergence);
	void sendForgeHistory(uint8_t page);
	double getForgeSkillStat(Slots_t slot, bool applyAmplification = true) const;

	void sendBosstiaryData();
	void parseSendBosstiary();
	void parseSendBosstiarySlots();
	void parseBosstiarySlot(NetworkMessage &msg);
	void sendPodiumDetails(NetworkMessage &msg, const std::vector<uint16_t> &toSendMonsters, bool isBoss) const;
	void sendMonsterPodiumWindow(const std::shared_ptr<Item> &podium, const Position &position, uint16_t itemId, uint8_t stackPos);
	void parseSetMonsterPodium(NetworkMessage &msg) const;
	void sendBosstiaryCooldownTimer();

	void sendBosstiaryEntryChanged(uint32_t bossid);

	void sendAllowBugReport();
	void sendDistanceShoot(const Position &from, const Position &to, uint16_t type, SourceEffect_t source = SourceEffect_t::GLOBAL);
	void sendMagicEffect(const Position &pos, uint16_t type, SourceEffect_t source = SourceEffect_t::GLOBAL);
	void removeMagicEffect(const Position &pos, uint16_t type);
	void sendRestingStatus(uint8_t protection);
	void sendOpenRewardWall(uint8_t shrine, uint8_t dayStreak, uint16_t jokerTokens, uint16_t streakLevel, uint32_t nextRewardTime, bool rewardTaken, bool testMode);
	void sendDailyRewardBasic();
	void sendDailyRewardCollectionState(uint8_t state);
	void sendDailyRewardCollectionResource(uint8_t resourceType, uint64_t value);
	void sendDailyRewardHistory(uint32_t playerGuid);
	void sendCreatureHealth(const std::shared_ptr<Creature> &creature);
	void sendPartyCreatureUpdate(const std::shared_ptr<Creature> &target);
	void sendPartyCreatureShield(const std::shared_ptr<Creature> &target);
	void sendPartyCreatureSkull(const std::shared_ptr<Creature> &target);
	void sendPartyCreatureHealth(const std::shared_ptr<Creature> &target, uint8_t healthPercent);
	void sendPartyPlayerMana(const std::shared_ptr<Player> &target, uint8_t manaPercent);
	void sendPartyCreatureShowStatus(const std::shared_ptr<Creature> &target, bool showStatus);
	void sendPartyPlayerVocation(const std::shared_ptr<Player> &target);
	void sendPlayerVocation(const std::shared_ptr<Player> &target);
	void sendSkills();
	void sendPing();
	void sendPingBack();
	void sendCreatureTurn(const std::shared_ptr<Creature> &creature, uint32_t stackpos);
	void sendCreatureSay(const std::shared_ptr<Creature> &creature, SpeakClasses type, const std::string &text, const Position* pos = nullptr);

	// Unjust Panel
	void sendUnjustifiedPoints(const uint8_t &dayProgress, const uint8_t &dayLeft, const uint8_t &weekProgress, const uint8_t &weekLeft, const uint8_t &monthProgress, const uint8_t &monthLeft, const uint8_t &skullDuration);

	void sendCancelWalk();
	void sendChangeSpeed(const std::shared_ptr<Creature> &creature, uint16_t speed);
	void sendCancelTarget();
	void sendCreatureOutfit(const std::shared_ptr<Creature> &creature, const Outfit_t &outfit);
	void sendStats();
	void sendBasicData();
	void sendTextMessage(const TextMessage &message);
	void sendReLoginWindow(uint8_t unfairFightReduction);

	void sendTutorial(uint8_t tutorialId);
	void sendAddMarker(const Position &pos, uint8_t markType, const std::string &desc);

	// Cyclopedia Map "Measuring Tibia" discovery — S2C 0xDD sub-types (RE'd from summer client).
	void sendCyclopediaMapSetCurrentArea(uint16_t areaId);
	void sendCyclopediaMapSetExploringArea(uint16_t subAreaId);
	void sendCyclopediaMapDonations(uint64_t donationGoal, const std::vector<std::tuple<uint16_t, bool, uint64_t>> &areas);
	void sendCyclopediaMapDiscoveryData(const std::vector<std::tuple<uint16_t, uint8_t, uint8_t>> &mainAreas, const std::vector<uint16_t> &discoveredSubAreas, const std::vector<uint16_t> &discoverableSubAreas);
	void sendCyclopediaMapSetDiscoveryArea(uint16_t areaId, bool active, uint8_t poiTarget, const std::vector<std::pair<Position, uint8_t>> &points);
	void parseCyclopediaMapAction(NetworkMessage &msg, uint8_t recvbyte); // C2S 0x92 + 0xDB (Map tab: requests / donations)
	void handleDiscoveryDonation(uint16_t areaId, uint64_t amount);

	void sendCyclopediaCharacterNoData(CyclopediaCharacterInfoType_t characterInfoType, uint8_t errorCode);
	void sendCyclopediaCharacterBaseInformation();
	void sendCyclopediaCharacterGeneralStats();
	void sendCyclopediaCharacterRecentDeaths(uint16_t page, uint16_t pages, const std::vector<RecentDeathEntry> &entries);
	void sendCyclopediaCharacterRecentPvPKills(uint16_t page, uint16_t pages, const std::vector<RecentPvPKillEntry> &entries);
	void sendCyclopediaCharacterAchievements(uint16_t secretsUnlocked, const std::vector<std::pair<Achievement, uint32_t>> &achievementsUnlocked);
	void sendCyclopediaCharacterItemSummary(const ItemsTierCountList &inventoryItems, const ItemsTierCountList &storeInboxItems, const StashItemList &stashItems, const ItemsTierCountList &depotBoxItems, const ItemsTierCountList &inboxItems);
	void sendCyclopediaCharacterOutfitsMounts();
	void sendCyclopediaCharacterStoreSummary();
	void sendCyclopediaCharacterInspection(const std::shared_ptr<Player> &target = nullptr);
	void sendCyclopediaCharacterBadges();
	void sendCyclopediaCharacterTitles();
	void sendCyclopediaCharacterOffenceStats();
	void sendCyclopediaCharacterDefenceStats();
	void sendCyclopediaCharacterMiscStats();

	void sendHousesInfo();
	void parseCyclopediaHouseAuction(NetworkMessage &msg);
	void sendCyclopediaHouseList(HouseMap houses);
	void sendHouseAuctionMessage(uint32_t houseId, HouseAuctionType type, uint8_t index, bool bidSuccess);

	void sendCreatureWalkthrough(const std::shared_ptr<Creature> &creature, bool walkthrough);
	void sendCreatureShield(const std::shared_ptr<Creature> &creature);
	void sendCreatureEmblem(const std::shared_ptr<Creature> &creature);
	void sendCreatureSkull(const std::shared_ptr<Creature> &creature);
	void sendCreatureType(const std::shared_ptr<Creature> &creature, uint8_t creatureType);

	void sendShop(const std::shared_ptr<Npc> &npc);
	void sendCloseShop();
	void sendNpcDialogOptions(const NpcDialogOptions &dialogOptions);
	void sendClientCheck();
	void sendGameNews();
	/// CIP HirelingNameChange (S 0xDB). Zeros open a store-style name prompt.
	void sendHirelingNameChange(uint32_t creatureId = 0, uint32_t objectId = 0);
	/// CIP SpellDataModification (S 0x60): u16 count + count×(u16 spellId, u8 mod, u32 value).
	void sendSpellDataModification(const std::vector<std::tuple<uint16_t, uint8_t, uint32_t>> &entries);
	/// CIP GemAtelierGemRevealed (S 0xC5): u32 gem id (atelier inventory index).
	void sendGemAtelierGemRevealed(uint16_t gemIndex);
	void sendEditGuildMessage(const std::string &message);
	void sendTextForReport(uint32_t textId, const std::string &text, const std::string &author);
	// 15.40: Elite Bounty Points balance (S2C 0xEE, resource 0x5A, u32)
	void sendEliteBountyPoints();
	// 15.40: S2C 0xC5 type 1 - the mods of a gem with the rolled one in place (reshape attempt)
	void sendGemAtelierGemReshaped(uint8_t quality, uint8_t basicModifier1, uint8_t basicModifier2, uint8_t supremeModifier);
	void sendResourcesBalance(uint64_t money = 0, uint64_t bank = 0, uint64_t preyCards = 0, uint64_t taskHunting = 0, uint64_t soulsealsPoints = 0, uint64_t forgeDust = 0, uint64_t forgeSliver = 0, uint64_t forgeCores = 0);
	void sendResourceBalance(Resource_t resourceType);
	void sendResourceBalance(Resource_t resourceType, uint64_t value);
	// Width of the value in S2C 0xEE: 4 bytes for these types, 8 bytes for the rest
	bool isResourceBalanceU32(uint8_t resourceType) const;
	uint8_t getDailyRewardStreakLength() const;
	void sendSoulSealsWindow();

	void sendBountyTaskData(const BountyTaskData &bountyData);
	void sendWeeklyTaskData(const WeeklyTaskData &weeklyData);
	void sendHuntingTaskShopData();

	void sendCharmResourcesBalance(uint32_t charm = 0, uint32_t minorCharm = 0, uint32_t maxCharm = 0, uint32_t maxMinorCharm = 0);
	void sendCharmResourceBalance(CharmResource_t resourceType, uint32_t value);
	void sendSaleItemList(const std::vector<ShopBlock> &shopVector, const std::map<uint16_t, uint16_t> &inventoryMap);
	void sendMarketEnter(uint32_t depotId);
	void updateCoinBalance();
	void sendMarketLeave();
	void sendMarketBrowseItem(uint16_t itemId, const MarketOfferList &buyOffers, const MarketOfferList &sellOffers, uint8_t tier);
	void sendMarketAcceptOffer(const MarketOfferEx &offer);
	void sendMarketBrowseOwnOffers(const MarketOfferList &buyOffers, const MarketOfferList &sellOffers);
	void sendMarketCancelOffer(const MarketOfferEx &offer);
	void sendMarketBrowseOwnHistory(const HistoryMarketOfferList &buyOffers, const HistoryMarketOfferList &sellOffers);
	void sendMarketDetail(uint16_t itemId, uint8_t tier);
	void sendTradeItemRequest(const std::string &traderName, const std::shared_ptr<Item> &item, bool ack);
	void sendCloseTrade();
	void updatePartyTrackerAnalyzer(const std::shared_ptr<Party> &party);

	void sendTextWindow(uint32_t windowTextId, uint32_t itemId, const std::string &text);
	void sendTextWindow(uint32_t windowTextId, const std::shared_ptr<Item> &item, uint16_t maxlen, bool canWrite);
	void sendHouseWindow(uint32_t windowTextId, const std::string &text);
	void sendOutfitWindow();
	void sendPodiumWindow(const std::shared_ptr<Item> &podium, const Position &position, uint16_t itemId, uint8_t stackpos);

	void sendUpdatedVIPStatus(uint32_t guid, VipStatus_t status);
	void sendVIP(uint32_t guid, const std::string &name, const std::string &description, uint32_t icon, bool notify, VipStatus_t status);
	void sendVIPGroups();

	void sendPendingStateEntered();
	void sendEnterWorld();

	void sendFightModes();

	void sendCreatureLight(const std::shared_ptr<Creature> &creature);
	void sendCreatureIcon(const std::shared_ptr<Creature> &creature);
	void sendUpdateCreature(const std::shared_ptr<Creature> &creature);
	void sendWorldLight(const LightInfo &lightInfo);
	void sendTibiaTime(int32_t time);

	void sendCreatureSquare(const std::shared_ptr<Creature> &creature, SquareColor_t markType, SquareColor_t weaponType = SQ_CREATURE_SQUARE_LEGACY);

	void sendSpellCooldown(uint16_t spellId, uint32_t time);
	void sendSpellGroupCooldown(SpellGroup_t groupId, uint32_t time);
	void sendUseItemCooldown(uint32_t time);

	void sendCoinBalance();

	void sendPreyTimeLeft(const std::unique_ptr<PreySlot> &slot);
	void sendPreyData(const std::unique_ptr<PreySlot> &slot);
	void sendPreyPrices();

	// tiles
	void sendMapDescription(const Position &pos);

	void sendAddTileItem(const Position &pos, uint32_t stackpos, const std::shared_ptr<Item> &item);
	void sendUpdateTileItem(const Position &pos, uint32_t stackpos, const std::shared_ptr<Item> &item);
	void sendRemoveTileThing(const Position &pos, uint32_t stackpos);
	void sendUpdateTileCreature(const Position &pos, uint32_t stackpos, const std::shared_ptr<Creature> &creature);
	void sendUpdateTile(const std::shared_ptr<Tile> &tile, const Position &pos);

	void sendAddCreature(const std::shared_ptr<Creature> &creature, const Position &pos, int32_t stackpos, bool isLogin);
	void sendMoveCreature(const std::shared_ptr<Creature> &creature, const Position &newPos, int32_t newStackPos, const Position &oldPos, int32_t oldStackPos, bool teleport);

	// containers
	void sendAddContainerItem(uint8_t cid, uint16_t slot, const std::shared_ptr<Item> &item);
	void sendUpdateContainerItem(uint8_t cid, uint16_t slot, const std::shared_ptr<Item> &item);
	void sendRemoveContainerItem(uint8_t cid, uint16_t slot, const std::shared_ptr<Item> &lastItem);

	void sendContainer(uint8_t cid, const std::shared_ptr<Container> &container, bool hasParent, uint16_t firstIndex);
	void sendEmptyContainer(uint8_t cid);
	void sendCloseContainer(uint8_t cid);

	// quickloot
	void sendLootContainers();
	void sendLootStats(const std::shared_ptr<Item> &item, uint8_t count);

	// inventory
	void sendInventoryItem(Slots_t slot, const std::shared_ptr<Item> &item);
	void sendInventoryIds();

	// messages
	void sendModalWindow(const ModalWindow &modalWindow);
	void sendMultiOfflineTrainingDialog();

	// analyzers
	void sendKillTrackerUpdate(const std::shared_ptr<Container> &corpse, const std::string &name, Outfit_t creatureOutfit);
	void sendUpdateSupplyTracker(const std::shared_ptr<Item> &item);
	void sendUpdateImpactTracker(CombatType_t type, int32_t amount);
	void sendUpdateInputAnalyzer(CombatType_t type, int32_t amount, const std::string &target);

	// Hotkey equip/dequip item
	void parseHotkeyEquip(NetworkMessage &msg);

	// Help functions
	// translate a tile to clientreadable format
	void GetTileDescription(const std::shared_ptr<Tile> &tile, NetworkMessage &msg);

	// translate a floor to clientreadable format
	void GetFloorDescription(NetworkMessage &msg, int32_t x, int32_t y, int32_t z, int32_t width, int32_t height, int32_t offset, int32_t &skip);

	// translate a map area to clientreadable format
	void GetMapDescription(int32_t x, int32_t y, int32_t z, int32_t width, int32_t height, NetworkMessage &msg);

	void AddCreature(NetworkMessage &msg, const std::shared_ptr<Creature> &creature, bool known, uint32_t remove);
	void AddPlayerStats(NetworkMessage &msg);
	void AddOutfit(NetworkMessage &msg, const Outfit_t &outfit, bool addMount = true);
	void AddPlayerSkills(NetworkMessage &msg);
	// Blessing
	void sendBlessingWindow();
	void sendBlessStatus();
	// End Blessing
	void sendPremiumTrigger();
	void sendMessageDialog(const std::string &message);
	void AddWorldLight(NetworkMessage &msg, LightInfo lightInfo);
	void AddCreatureLight(NetworkMessage &msg, const std::shared_ptr<Creature> &creature);

	// tiles
	static void RemoveTileThing(NetworkMessage &msg, const Position &pos, uint32_t stackpos);

	void sendTaskHuntingData(const std::unique_ptr<TaskHuntingSlot> &slot);

	void MoveUpCreature(NetworkMessage &msg, const std::shared_ptr<Creature> &creature, const Position &newPos, const Position &oldPos);
	void MoveDownCreature(NetworkMessage &msg, const std::shared_ptr<Creature> &creature, const Position &newPos, const Position &oldPos);

	// shop
	void AddHiddenShopItem(NetworkMessage &msg);
	void AddShopItem(NetworkMessage &msg, const ShopBlock &shopBlock);

	// otclient
	void parseExtendedOpcode(NetworkMessage &msg);

	// OTCv8
	void sendFeatures();
	// OTCR
	void sendOTCRFeatures();
	void sendAttachedEffect(const std::shared_ptr<Creature> &creature, uint16_t effectId);
	void sendDetachEffect(const std::shared_ptr<Creature> &creature, uint16_t effectId);
	void sendShader(const std::shared_ptr<Creature> &creature, const std::string &shaderName);
	void sendMapShader(const std::string &shaderName);
	void sendPlayerTyping(const std::shared_ptr<Creature> &creature, uint8_t typing);
	void parsePlayerTyping(NetworkMessage &msg);
	void AddOutfitCustomOTCR(NetworkMessage &msg, const Outfit_t &outfit);
	void sendOutfitWindowCustomOTCR(NetworkMessage &msg);
	void parseInventoryImbuements(NetworkMessage &msg);
	void sendInventoryImbuements(const std::map<Slots_t, std::shared_ptr<Item>> &items);

	// reloadCreature
	void reloadCreature(const std::shared_ptr<Creature> &creature);

	void getForgeInfoMap(const std::shared_ptr<Item> &item, std::map<uint16_t, std::map<uint8_t, uint16_t>> &itemsMap) const;

	// Wheel
	void parseOpenWheel(NetworkMessage &msg);
	void sendOpenWheelWindow(uint32_t ownerId);
	void parseSaveWheel(NetworkMessage &msg);
	void parseWheelGemAction(NetworkMessage &msg);

	void sendHarmonyProtocol(const uint8_t harmonyValue);
	void sendSereneProtocol(const bool isSerene = true);
	void sendStanceProtocol(const std::vector<uint16_t> &spellIds);
	void parseSelectSpellAimProtocol(NetworkMessage &msg);

	void parseImbuementWindow(NetworkMessage &msg);
	void parseWeaponProficiency(NetworkMessage &msg);
	void sendWeaponProficiencyExperience(const uint16_t itemId, const uint32_t experience);
	void sendWeaponProficiencyInfo(const uint16_t itemId);
	void sendWeaponProficiencyReshapeOffers(const uint16_t itemId);
	void sendBossDifficultySelection(uint8_t selectedDifficulty, const std::vector<uint32_t> &numbers, const std::vector<std::string> &banners, const std::vector<std::string> &redMods, const std::vector<std::string> &greenMods);
	void parseBossDifficultySelection(NetworkMessage &msg);

	void parseOpenDailyReward(NetworkMessage &msg);
	void parseOpenDailyRewardHistory(NetworkMessage &msg);
	void parseSelectDailyReward(NetworkMessage &msg);

	void sendDailyRewardBasic();
	void sendOpenRewardWall(uint8_t shrine, uint8_t dayStreak, uint16_t jokerTokens, uint16_t streakLevel, uint32_t nextRewardTime, bool rewardTaken, bool testMode);
	void sendDailyRewardCollectionState(uint8_t state);
	void sendDailyRewardHistory(uint32_t playerGuid);
	void sendDailyRewardCollectionResource(uint8_t resourceType, uint64_t value);

	friend class Player;
	friend class PlayerWheel;
	friend class PlayerVIP;
	friend class PlayerAttachedEffects;

	std::unordered_set<uint32_t> knownCreatureSet;
	std::shared_ptr<Player> player = nullptr;

	std::list<uint32_t> creatureOrder;

	uint32_t eventConnect = 0;
	uint32_t challengeTimestamp = 0;
	uint16_t version = 0;
	int32_t clientVersion = 0;

	uint8_t challengeRandom = 0;

	bool debugAssertSent = false;
	bool acceptPackets = false;

	bool loggedIn = false;
	bool shouldAddExivaRestrictions = false;

	bool oldProtocol = false;

	uint16_t otclientV8 = 0;
	bool isOTC = false;
	bool isOTCR = false;

	void sendOpenStash();
	void parseStashWithdraw(NetworkMessage &msg);
	void sendSpecialContainersAvailable();
	void addBless();
	void parsePacketDead(uint8_t recvbyte);
	void addCreatureIcon(NetworkMessage &msg, const std::shared_ptr<Creature> &creature);

	void sendSingleSoundEffect(const Position &pos, SoundEffect_t id, SourceEffect_t source);
	void sendDoubleSoundEffect(const Position &pos, SoundEffect_t mainSoundId, SourceEffect_t mainSource, SoundEffect_t secondarySoundId, SourceEffect_t secondarySource);
	void sendAmbientSoundEffect(const SoundAmbientEffect_t id);
	void sendMusicSoundEffect(const SoundMusicEffect_t id);

	void sendBannerType(Banner_t bannerType);
	void sendScreenshotAndBannerUnlockedAchievement(const uint16_t achievementId);
	void sendScreenshotAndBannerUnlockedTitle(const uint8_t titleId);
	void sendScreenshotAndBannerUnlockedCosmetic(const std::string &skinName, uint16_t lookType, uint8_t skinType);
	void sendScreenshotAndBannerUpLevel(const uint16_t levelUp);
	void sendScreenshotAndBannerUpSkill(skills_t skill, const uint16_t skillLevel);
	void sendScreenshotAndBannerProgressRace(uint16_t raceId, uint8_t progressLevel, bool isBoss);
	void sendScreenshotAndBannerProgressQuest(const std::string &questName, bool isCompleted);
	void sendScreenshotAndBannerProficiencyProgress(uint16_t itemId, const std::string &message);
	void sendScreenshotAndBannerUnlockedSpell(uint16_t spellId);
	void sendScreenshotAndBannerBountyTaskFinished(uint16_t raceId);
	void sendScreenshotAndBannerWeeklyTaskSpecificFinished(uint16_t raceId);
	void sendScreenshotAndBannerLeaderMonsterKilled(uint16_t raceId, uint32_t charmPoints);

	void sendDisableLoginMusic();

	uint8_t m_playerDeathTime = 0;
	uint32_t m_lastForgeOpenTime = 0;

	void resetPlayerDeathTime() {
		m_playerDeathTime = 0;
	}

	void parseExivaRestrictions(NetworkMessage &msg);
	void sendExivaRestrictions(
		bool isLogin = false,
		const std::vector<std::string> &addedPlayerNames = {},
		const std::vector<std::string> &removedPlayerNames = {},
		const std::vector<std::string> &addedGuildNames = {},
		const std::vector<std::string> &removedGuildNames = {}
	);
};
