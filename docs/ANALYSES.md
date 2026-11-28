# Crystal Server — Complete Source Code Analysis

**Repository:** `crystalserver` (commit `7be8658e`)
**Scope:** entire `src/` tree (`~445` `.cpp/.hpp` files) plus the relevant `data/` hooks used to confirm runtime call paths.
**Type of work:** read-only static audit. No source file was modified, no fix was applied, and no Git operation was performed.
**Target problem:** the server handles roughly **200–250 concurrent players**; the goal is to find what limits it and what can realistically raise that number.

> **Evidence policy.** Every finding below cites the exact file and line range and quotes or summarises the real code. Suspicious patterns that could not be proven are listed in §7 (Investigation Required) and are *not* presented as confirmed bugs. In particular, several plausible-looking hypotheses were checked and rejected during the audit — they are recorded in §7.3 so they are not re-investigated blindly. No benchmark numbers are invented; wherever a number would be needed, the document says which measurement must be taken.

---

## 1. Executive Summary

Crystal Server is a mature TFS-derived Tibia server with a large feature surface (Wheel of Destiny, Forge, Bosstiary, Weekly/Bounty tasks, Store Inbox, market, imbuements, party/guild systems). The code is generally well structured and uses modern C++ (shared ownership, `phmap` containers, a task dispatcher, a small thread pool, LuaJIT). However, the runtime is still architecturally a **single-threaded game loop with a small asynchronous fringe**, and the audit found several concrete problems that explain both the capacity ceiling and the instability that appears at higher concurrency:

1. **The network reactor and the game loop are single threads, and both perform expensive work.**
   One ASIO thread performs *all* socket I/O, all inbound XTEA decryption, all outbound zlib compression + XTEA encryption, and — on the game-login first packet — synchronous SQL and Argon2 password verification. One dispatcher thread executes **all** game logic: creature AI, movement, combat, Lua callbacks, pathfinding results, packet serialisation and `OutputMessagePool::sendAll`. Neither thread has a fallback when it stalls.

2. **Every outgoing packet zero-initialises and copies a 65,500-byte buffer several times.**
   `NetworkMessage` embeds `std::array<uint8_t, 65500> buffer = {};` and `protocolgame.cpp` alone has 219 stack instances of it. `writeToOutputBuffer()` additionally copies the whole message into a `std::function` capture, and `OutputMessage` owns another 65.5 KB buffer. A 5-byte packet therefore causes on the order of 200 KB of memory traffic plus allocations. This alone can consume gigabytes per second of memory bandwidth at high packet rates and is one of the most direct scalability limits found.

3. **Several data structures are shared between the dispatcher and worker threads without synchronisation.**
   - `MapSector::creature_list/player_list/monster_list/npc_list` are read by worker-thread target scans while the dispatcher inserts/erases.
   - `Monster::targetList`/`friendList`, `Creature::asyncTasks`, `m_flagAsyncTask`, `listWalkDir`, `isUpdatingPath` and `eventWalk` are mutated from both the dispatcher and `WalkParallel` workers.
   - `Game::mappedPlayerNames` (a non-thread-safe `phmap::flat_hash_map`) and `Game::m_deadPlayers` (`std::unordered_map`) are read on the ASIO thread during `ProtocolGame::onRecvFirstMessage` while the dispatcher adds/removes players.
   - `Player` ↔ `Party` and `Player` ↔ `ProtocolGame` strong-reference cycles exist; the party one can destroy the `Party` object while one of its member functions is still running.
   These are genuine races/use-after-free scenarios, not theoretical style issues, and they become more likely as the number of moving creatures and logging-in players grows.

4. **Synchronous database work is on the hot path.**
   Player login performs 24 `storeQuery` + 1 `executeQuery` calls in the load path alone (plus account queries) and Argon2 on the dispatcher; the game-login first packet performs ban/account checks on the **ASIO** thread; logout/global save performs roughly 22 statements per player (20 `executeQuery` + 2 `storeQuery`); `toggleSaveAsync=false` (the shipped default) makes the hourly save issue thousands of synchronous round trips on the game thread. In addition, `Database::storeQuery()` retries *forever* on recoverable errors while holding a pool connection.

5. **Combat and movement generate far more work than the gameplay requires.**
   A single targeted hit performs about five full spectator searches; an area hit performs one full search per damaged creature and runs the whole area-targeting pass twice. Panic/condition-mutating attacks multiply this. Monsters recompute a full A* path on every step of themselves or their target, and the path search runs up to 512 nodes with an O(n) open-list lookup per neighbour. The intended 100-closed-node safety limit is bypassed for every search that sets `maxSearchDist != 0` (the normal follow/AI case) because of the `while (maxSearchDist != 0 || closedNodes < 100)` condition. On MSVC builds the SIMD fast paths in the A* node table are not compiled at all (`__SSE2__` is not defined by MSVC), so the scalar O(n) branch is used.

6. **Persistence correctness has serious holes.**
   `DBTransaction::executeWithinTransaction()` executes the callback **before** `BEGIN`, so player/house saves are not transactions at all. `DBInsert::execute()` never clears its accumulated rows after an internal flush, so large batches re-insert previously committed rows. Offline players are loaded with `disableIrrelevantInfo=true` and later saved fully by rent/bed/market flows, silently replacing unloaded systems (Forge history, Bosstiary, weekly/bounty tasks, wheel gems) with empty data.

**Bottom line.** The observed ~200–250-player ceiling is consistent with a combination of (a) a single dispatcher thread whose per-creature/per-packet/per-hit cost is high, (b) a single reactor thread doing compression/encryption and blocking SQL/auth, (c) ~64 KB of memory traffic per packet, and (d) unsynchronised cross-thread state that limits safe parallelism. There is no single "magic function" to fix; the largest realistic gains come from fixing the races (stability), eliminating the 64 KB-per-packet pattern, moving persistence and outbound encoding off the critical threads, and reducing per-hit/per-step spectator and pathfinding work. Section 14 proposes an order that starts with low-risk, high-yield items.

---

## 2. Audit Scope

### 2.1 Fully analysed
- `src/server/` — `server.cpp`, `signals.cpp`, `network/connection`, `network/message`, `network/protocol` (game, login, status, socials), `network/webhook`.
- `src/game/scheduling/` — dispatcher, task, save manager, events scheduler.
- `src/lib/thread/`, `src/lib/di/`, `src/lib/logging/`.
- `src/game/game.cpp` (all major/hot-path sections: game loop, creature checks, combat, movement entry points, login/logout, map save; remaining handler bodies sampled), `src/game/movement/`, `src/game/worlds/`, `src/game/zones/`.
- `src/creatures/` — `creature.cpp/.hpp`, `monsters/`, `npcs/`, `players/` (including wheel, party, VIP, daily rewards, achievements, imbuements), `combat/` (combat, conditions, spells), `interactions/chat`.
- `src/map/` — map, map cache, spectators, sectors, A* nodes, houses.
- `src/items/` — item, tile, containers, decay, weapons, attributes.
- `src/database/` — database, transaction, `DBInsert`, `DatabaseTasks`, manager.
- `src/io/` — login data load/save, market, bestiary, prey, wheel, weekly/bounty tasks, map serialisation, guild.
- `src/account/`, `src/security/` (RSA/Argon2 entry points), `src/config/`.
- `src/lua/` — script interface, environment, callbacks/events, movement/actions/talkactions, modules, all binding families used by hot paths.
- `src/kv/` — KV store/LRU/SQL backend.

### 2.2 Partially analysed
- `src/game/bank`, `modal_window`, `functions/game_reload` — inspected at call-graph level only; no hot-path finding.
- `src/lua/functions/**` beyond creature/player/item/map/network/event bindings — sampled for ownership and stack behaviour; not every binding was read line by line.
- `src/protobuf/` generated code — not audited; treated as external.
- `data/`, `data-global/`, `data-crystal/` — only used to confirm which Lua hooks are actually registered (e.g. `events.xml`, `login.lua`, `party_protection.lua`, `modules.xml`). The datapacks themselves are out of scope.

### 2.3 Not analysed
- Third-party libraries (Boost/ASIO, LuaJIT, protobuf, zlib, MariaDB client, `parallel-hashmap`, `BS::thread_pool`).
- Build system internals beyond optimisation flags and the thread-pool sizing.
- Runtime configuration values of the production deployment (pool size, map size, monster population). Conclusions about capacity are therefore structural, not numeric.

### 2.4 Build/runtime facts used by several findings
- The process has **one ASIO thread**: `ServiceManager::run()` calls `io_service.run()` on the main thread (`src/server/server.cpp:37-46`, entered from `src/crystalserver.cpp:159`).
- The dispatcher is **one task inside the same `BS::thread_pool`** (`src/game/scheduling/dispatcher.cpp:30-46`), with `hardware_concurrency()` (minimum 4) total workers (`src/lib/thread/thread_pool.cpp:41-50`); therefore `N−1` workers remain for `WalkParallel`/`GenericParallel`, DB tasks, async saves and webhooks.
- `FEATURE_METRICS` is OFF by default, so the `metrics::method_latency` probes are no-ops in the shipped build.
- The Linux/GCC build forces `-march=x86-64 -mno-avx -mno-sse4` (`CMakeLists.txt:42-45`); MSVC builds receive no equivalent flags and do not define `__SSE2__` for x64.

---

## 3. Critical Findings

### [CRITICAL] C-01 — Remote one-packet server crash: `magic_enum::enum_name(...).data()` can be `nullptr`

- **Category:** Bug / remote denial of service / unsafe string construction
- **File:** `src/game/game.cpp`
- **Function:** `Game::playerSeekInContainer()`
- **Lines:** 5248–5252 (sink), `src/server/network/protocol/protocolgame.cpp:3885-3890` (source)
- **Status:** Confirmed by code path
- **Impact:** Any authenticated player can terminate the whole server with a single Store Inbox pagination packet.
- **Evidence:**

```cpp
// game.cpp:5248
if (container->isStoreInbox()) {
    auto enumName = magic_enum::enum_name(static_cast<ContainerCategory_t>(containerCategory)).data();
    container->setAttribute(ItemAttribute_t::STORE_INBOX_CATEGORY, enumName);
    g_logger().debug("Setting new container with store inbox category name {}", enumName);
}
```

`containerCategory` is the raw client byte (`protocolgame.cpp:3888: auto primaryType = !oldProtocol ? msg.getByte() : 0;`) and is not range-checked before this line. For an unnamed value `magic_enum::enum_name()` returns a default-constructed `std::string_view`, whose `data()` is `nullptr`. `setAttribute(ItemAttribute_t, const std::string&)` then constructs a `std::string` from `nullptr` — undefined behaviour (access violation on MSVC, usually an uncaught `std::logic_error`/terminate on libstdc++). The store-inbox branch runs **before** the `index` validation on line 5254, so `index = 0` is enough.
- **Root Cause:** Treating a `std::string_view::data()` as a NUL-terminated C string without checking that the enum value is named or that the view is non-empty.
- **Recommended Solution:** Use `const auto name = magic_enum::enum_name(...); if (name.empty()) { return; }` and pass `std::string(name)`. Alternatively use `magic_enum::enum_cast<ContainerCategory_t>(value)` and reject `std::nullopt`.
- **Risk:** None; invalid categories should be ignored.
- **Estimated Complexity:** Low.

---

### [CRITICAL] C-02 — Non-thread-safe player maps and `Player::client` are read on the ASIO thread during game login

- **Category:** Concurrency / data race / use-after-free
- **Files:** `src/server/network/protocol/protocolgame.cpp`, `src/game/game.cpp`
- **Functions:** `ProtocolGame::onRecvFirstMessage()`, `Game::getPlayerByName()`, `Game::getDeadPlayer()`, `Game::addPlayer()`, `Game::removePlayer()`
- **Lines:** `protocolgame.cpp:1001-1015` (read), `game.cpp:1190-1213` (map access), `game.cpp:11473-11489` and `11489-11503` (writes), `game.cpp:1134-1140` (dead map)
- **Status:** Confirmed by thread ownership analysis
- **Impact:** Data race on `phmap::flat_hash_map`/`std::unordered_map` during login. A rehash on the dispatcher while the ASIO thread traverses the table can corrupt the table or produce an invalid shared_ptr; reading `foundPlayer->client` (a non-atomic `shared_ptr`) while the dispatcher resets it can cause reference-count corruption/double free. This is a plausible source of rare login-time crashes under concurrency.
- **Evidence:**

```cpp
// game.hpp:916-919
std::unordered_map<std::string, std::weak_ptr<Player>> m_deadPlayers;
phmap::parallel_flat_hash_map<uint32_t, std::shared_ptr<Player>> players;
phmap::parallel_flat_hash_map<uint32_t, std::shared_ptr<Player>> playersByGUID;
phmap::flat_hash_map<std::string, std::weak_ptr<Player>> mappedPlayerNames;
```

Only `players`/`playersByGUID` are the thread-safe “parallel” variants; `mappedPlayerNames` is a plain `flat_hash_map`. `Game::addPlayer`/`removePlayer` write it on the dispatcher (`game.cpp:11489-11503`), and `Game::getPlayerByName` reads it without a lock (`game.cpp:1195`). `ProtocolGame::onRecvFirstMessage` runs directly from `Connection::parsePacket` on the ASIO thread (`connection.cpp:296`) and calls:

```cpp
// protocolgame.cpp:1001
const auto &onlinePlayer = g_game().getPlayerByName(characterName);
const auto &foundPlayer = !onlinePlayer ? g_game().getDeadPlayer(characterName) : onlinePlayer;
if (foundPlayer && foundPlayer->client) { ... foundPlayer->client->disconnectClient(...); }
```

`m_deadPlayers` is a plain `std::unordered_map` (`game.cpp:11473` insert, `11477` erase) and is also read here. The subsequent write to `foundPlayer->client`/`player` objects is likewise not synchronised.
- **Root Cause:** The first game packet is validated on the network thread, but it touches dispatcher-owned state by design. The data structures were not made safe for that access and no hand-off to the dispatcher happens until `login()` is queued (`protocolgame.cpp:1077`).
- **Recommended Solution:** Move the whole name/dead-player/ban check into a dispatcher task, or protect `mappedPlayerNames`/`m_deadPlayers` with a mutex (or switch them to `parallel_flat_hash_map` and hold a shared lock around compound operations). Never read or write `Player::client` from the ASIO thread; queue the “already logged in” kick.
- **Risk:** Medium — login ordering and duplicate-kick semantics must be preserved; the dispatcher queue must not allow two concurrent logins for the same name.
- **Estimated Complexity:** Medium.

---

### [CRITICAL] C-03 — `MapSector` creature lists and `Tile` creature vectors are read by workers while the dispatcher mutates them

- **Category:** Concurrency / iterator invalidation / use-after-free
- **Files:** `src/map/utils/mapsector.cpp/.hpp`, `src/map/spectators.cpp`, `src/creatures/monsters/monster.cpp`, `src/items/tile.cpp`, `src/map/map.cpp`
- **Functions:** `MapSector::addCreature()`, `MapSector::removeCreature()`, `Spectators::getSpectators()`, `Monster::updateTargetList()`, `Map::moveCreature()`
- **Lines:** `mapsector.hpp:101-112`, `mapsector.cpp:24-77`, `spectators.cpp:144-175`, `monster.cpp:652-673` and `2876-2884`, `map.cpp:397-410`, `tile.cpp:1043-1049`/`1259-1268`
- **Status:** Confirmed by call graph + thread assignment
- **Impact:** `std::vector` reallocation while a worker holds iterators → read of moved/freed elements, shared_ptr refcount corruption, crash; or silently missing spectators (monsters forget targets, players miss updates). This is the most likely source of sporadic crashes at higher player/monster counts. A related read race exists on tile contents: pathfinding workers call `Map::canWalkTo()` → `Tile::queryAdd()`, which iterates `Tile::getCreatures()`/`Tile::getItemList()` (`map.cpp:583-592`, `tile.cpp:760-806`), while the dispatcher inserts/erases the same vectors in `Tile::addThing()`/`removeThing()` (`tile.cpp:1034-1079`, `1254-1349`).
- **Evidence:**

```cpp
// mapsector.cpp:24
void MapSector::addCreature(const std::shared_ptr<Creature> &c) {
    creature_list.emplace_back(c);
    if (c->getPlayer()) player_list.emplace_back(c);
    else if (c->getMonster()) monster_list.emplace_back(c);
    ...
}
```

No lock exists on these vectors. The only mutex in `MapSector` is `floors_mutex` for the floor array.

Writers run on the dispatcher: `Map::moveCreature` calls `old_sector->removeCreature()` / `new_sector->addCreature()` (`map.cpp:403-407`) and `Map::placeCreature` calls `getMapSector(...)->addCreature(...)` (`map.cpp:328`). Readers run on pool workers: `Creature::sendAsyncTasks()` schedules a `TaskGroup::WalkParallel` event (`creature.cpp:1922-1940`); `Monster::onExecuteAsyncTasks()` runs from it and calls `updateTargetList()` (`monster.cpp:2876-2884`), which asks for an uncached scan:

```cpp
// monster.cpp:668
for (const auto &spectator : Spectators().find<Creature>(position, true, 0, 0, 0, 0, false)) {
```

`Spectators::getSpectators` then holds range-iterators over `sectorE->player_list/monster_list/creature_list` for the whole scan (`spectators.cpp:149-164`). The dispatcher can reallocate those vectors at any moment.
- **Root Cause:** Worker threads were allowed to scan live sector containers with no ownership protocol.
- **Recommended Solution (preferred):** Move `updateTargetList()` (and any other spectator scan) back to the dispatcher; workers should only perform pure path computation on immutable inputs, or must receive a snapshot. If scans must stay on workers, add a per-sector `std::shared_mutex` and take a shared lock in `getSpectators` / unique lock in `addCreature`/`removeCreature`, or publish immutable `shared_ptr<const vector<...>>` snapshots rebuilt on the dispatcher. The snapshot approach avoids adding a global lock to the hot path.
- **Risk:** High — touches movement, AI and client updates. A TSan build and a debug validator comparing cached and uncached results are required.
- **Estimated Complexity:** High.

---

### [CRITICAL] C-04 — Monster/creature state is mutated from `WalkParallel` workers while the dispatcher reads it

- **Category:** Concurrency / data race / use-after-free
- **Files:** `src/creatures/creature.cpp/.hpp`, `src/creatures/monsters/monster.cpp/.hpp`
- **Functions:** `Creature::sendAsyncTasks()`, `Creature::addAsyncTask()`, `Creature::setAsyncTaskFlag()`, `Creature::goToFollowCreature()`, `Creature::startAutoWalk()`, `Monster::onCreatureMove()`, `Monster::onCreatureEnter/Leave()`, `Monster::searchTarget()`
- **Lines:** `creature.hpp:858-874`, `creature.cpp:988-1040`, `1916-1941`, `286-300`, `monster.cpp:345`, `393`, `492-496`, `652-673`, `795`
- **Status:** Confirmed (multiple independent races)
- **Impact:** Vector reallocation during iteration (`asyncTasks`), lost flags, walk-queue corruption, and target-list corruption. Manifests as rare crashes, monsters “forgetting” targets, or movement glitches under load.
- **Evidence:**

```cpp
// creature.hpp:858
void addAsyncTask(std::function<void()> &&fnc) {
    asyncTasks.emplace_back(std::move(fnc));
    sendAsyncTasks();
}
void setAsyncTaskFlag(FlagAsyncClass_t taskFlag, bool v) {
    if (v) { m_flagAsyncTask |= taskFlag; sendAsyncTasks(); }
    else   { m_flagAsyncTask &= ~taskFlag; }
}
```

```cpp
// creature.cpp:1916
void Creature::sendAsyncTasks() {
    if (hasAsyncTaskFlag(AsyncTaskRunning)) return;
    setAsyncTaskFlag(AsyncTaskRunning, true);
    g_dispatcher().asyncEvent([self = std::weak_ptr<Creature>(getCreature())] {
        if (const auto &creature = self.lock()) {
            if (!creature->isRemoved() && creature->isAlive()) {
                for (const auto &task : creature->asyncTasks) task();   // worker iterates
                if (creature->hasAsyncTaskFlag(Pathfinder)) creature->goToFollowCreature();
                creature->onExecuteAsyncTasks();
            }
            creature->asyncTasks.clear();       // worker clears
            creature->m_flagAsyncTask = 0;      // worker writes non-atomic flags
        }
    }, TaskGroup::WalkParallel);
}
```

`m_flagAsyncTask` is a plain bitfield; `asyncTasks` is a plain `std::vector`. `Monster::onCreatureMove` calls `addAsyncTask()` from the dispatcher (`monster.cpp:493`) while the worker may be inside the range-for above; `emplace_back` can reallocate and invalidate the worker's iterators. `goToFollowCreature()` runs on the worker and calls `startAutoWalk()` (`creature.cpp:1035`), which directly rewrites `listWalkDir` and `cancelNextWalk` and reads `eventWalk` (`creature.cpp:286-300`); the dispatcher concurrently reads/`pop_back`s `listWalkDir` in `getNextStep()` (`creature.cpp:275-284`) and in `onCreatureWalk()` (`creature.cpp:174-221`). `isUpdatingPath`, `hasFollowPath`, `forceUpdateFollowPath` and `walkUpdateTicks` are likewise written on one thread and read on the other.

Independently, `Monster::updateTargetList()` runs on the worker (`monster.cpp:652-673`) and calls `std::erase_if(targetList, ...)` and `onCreatureFound()` (which pushes into `targetList`/`friendList`). `Monster::searchTarget()` iterates `targetList` on the dispatcher (`monster.cpp:795`). `targetList` is a `std::deque`; concurrent `erase_if`/`emplace_front`/iteration is undefined.
- **Root Cause:** The async-design intent (“onThink runs asynchronously”) was applied to stateful gameplay objects without a locking/ownership model.
- **Recommended Solution:** Keep all gameplay state mutations on the dispatcher. Workers should return results (e.g. a computed path vector) via `safeCall`; `goToFollowCreature` should assert `!context().isAsync()`. If off-thread target scanning is kept for performance, it must operate on immutable per-creature snapshots and publish results through the dispatcher. At minimum, make `asyncTasks`/flags `std::mutex`-protected and never clear from the worker while producers can append.
- **Risk:** High; performance may temporarily decrease if pathfinding is serialised, so implement after benchmarking (see §13).
- **Estimated Complexity:** High.

---

### [CRITICAL] C-05 — `Player` ↔ `Party` strong cycle can destroy `Party` while its member function is executing

- **Category:** Object lifetime / shared_ptr cycle / use-after-free
- **Files:** `src/creatures/players/player.hpp`, `src/creatures/players/grouping/party.cpp/.hpp`
- **Functions:** `Party::leaveParty()`, `Party::disband()`, `Player::setParty()`
- **Lines:** `player.hpp:1929`, `party.hpp:117-120`, `party.cpp:96-144`, `146-231`, `player.cpp:2305-2306`, `4422-4424`, `11687-11689`
- **Status:** Confirmed by ownership analysis
- **Impact:** Use-after-free of `Party` (and of the vectors/members it owns) on party leave/disband triggered by logout, death or ping timeout. A solo party logging out takes the path that drops the last strong reference inside `leaveParty`, then continues to use `this`.
- **Evidence:**

```cpp
// player.hpp:1929
std::shared_ptr<Party> m_party = nullptr;
// party.hpp:117
std::vector<std::shared_ptr<Player>> memberList;   // strong refs back to players
```

```cpp
// party.cpp:194-223 (leaveParty)
auto it = std::ranges::find(memberList, player);
if (it != memberList.end()) memberList.erase(it);

player->setParty(nullptr);            // may destroy *this (last owner)
player->sendClosePrivate(CHANNEL_PARTY);
...
for (const auto &member : getMembers()) { ... }   // uses this after potential deletion
...
if (missingLeader || empty()) disband();          // uses this after potential deletion
```

`Game::playerLeaveParty` is safe because it keeps a local `std::shared_ptr<Party>` (`game.cpp:9497-9503`). The logout/ping-timeout/death paths do **not**:

```cpp
// player.cpp:11687
if (m_party) { m_party->leaveParty(player, true); }
// player.cpp:4422
if (LEAVE_PARTY_ON_DEATH && m_party) { m_party->leaveParty(...); }
// player.cpp:2305
if (m_party) { m_party->leaveParty(getPlayer(), true); }
```

`disband()` has the same shape: it resets `m_party` on the leader and then on every member; the last reset destroys the object before `memberList.clear()`/`membersData.clear()` and the following loops (`party.cpp:111-143`).
- **Root Cause:** A strong reference cycle used as the ownership model, plus no self-keepalive in mutating methods.
- **Recommended Solution:** Hold `auto self = getParty();` at the top of `leaveParty`/`disband` (immediate, low-risk), and in the medium term make `Party::memberList` hold `std::weak_ptr<Player>` or have players hold a `std::weak_ptr<Party>` with a game-side registry owning the party. Also remove the party from `Chat::partyChannels` on disband (see M-10).
- **Risk:** Medium; party semantics (leader change, invitees, death/logout, chat) need tests.
- **Estimated Complexity:** Medium (self-keepalive), High (ownership redesign).

---

### [CRITICAL] C-06 — `DBTransaction::executeWithinTransaction()` runs the callback *before* `BEGIN`

- **Category:** Database / transaction correctness / data loss
- **File:** `src/database/database.hpp`
- **Function:** `DBTransaction::executeWithinTransaction()`
- **Lines:** 261–278
- **Status:** Confirmed
- **Impact:** Player saves and house/tile saves are advertised as transactional but are not. If any statement fails after a `DELETE`/`INSERT`, the earlier changes remain committed and later ones do not — inventory/depot/inbox/stash/storage/house items can be permanently lost or duplicated. Because the pool uses round-robin, the statements may not even run on the same connection.
- **Evidence:**

```cpp
template <typename Func>
static bool executeWithinTransaction(const Func &toBeExecuted) {
    bool changesExpected = toBeExecuted();   // <-- executes all SQL first
    if (changesExpected) {
        DBTransaction transaction;
        try {
            transaction.begin();             // empty transaction
            transaction.commit();
            return changesExpected;
        } catch (...) { transaction.rollback(); return false; }
    }
    return true;
}
```

It is used by `IOLoginData::savePlayer()` (`iologindata.cpp:205-221`) and `IOMapSerialize::saveHouseItems()` (`iomapserialize.cpp:75-85`). The correct helper `executeWithinTransactionRollbackOnFailure()` exists and starts `BEGIN` first.
- **Root Cause:** Misordered callback invocation; likely a refactor accident.
- **Recommended Solution:** Replace the body with `executeWithinTransactionRollbackOnFailure` semantics: begin → callback → commit / rollback, and pin the connection (`tls_pinnedConnection`) for the whole callback. Note that every query inside the callback must use the pinned connection (the current `getConnection()` already honours TLS pinning).
- **Risk:** Low code risk, high testing importance (simulate a failing statement mid-save).
- **Estimated Complexity:** Low.

---

### [CRITICAL] C-07 — Partially loaded offline players are later saved “fully”, wiping unloaded systems

- **Category:** Database / persistence correctness / data loss
- **Files:** `src/game/game.cpp`, `src/io/iologindata.cpp`, `src/io/functions/iologindata_load_player.cpp`, `src/io/functions/iologindata_save_player.cpp`, `src/map/house/house.cpp`, `src/items/bed.cpp`, `src/io/iomarket.cpp`
- **Functions:** `Game::getPlayerByGUID()`, `IOLoginData::loadPlayerById()`, `IOLoginData::savePlayerGuard()`, `Houses::payHouses()`, `BedItem::wakeUp()`
- **Lines:** `game.cpp:1228-1233`, `iologindata.cpp:89-100` and `179-181`, `iologindata.cpp:223-312`, `house.cpp:946`/`966`/`1039`, `bed.cpp:232-235`, `iomarket.cpp:193`/`238`
- **Status:** Confirmed
- **Impact:** When an offline character is loaded through `getPlayerByGUID(guid, true)` / `loadPlayerById(..., true)`, loading stops at line 179–181: Forge history, Bosstiary, initialisation/update systems and Exiva restrictions are **not** read. If that same object is then passed to `saveManager.savePlayer()`, `savePlayerGuard()` unconditionally deletes and re-inserts every subsystem from empty in-memory data. House rent (`house.cpp:946/1039`), bed wake-up (`bed.cpp:232-235`) and market web orders (`iomarket.cpp:193/238`) do exactly this. Result: silent loss of Forge history, Bosstiary slots/tracker, weekly/bounty task data and wheel slot points/gems.
- **Evidence:**

```cpp
// iologindata.cpp:179
if (disableIrrelevantInfo) {
    return true;        // forge/bosstiary/init not loaded
}
...
// iologindata.cpp:228
if (!IOLoginDataSave::savePlayerFirst(player)) ...
if (!IOLoginDataSave::savePlayerBestiarySystem(player)) ...
if (!IOLoginDataSave::savePlayerForgeHistory(player)) ...
if (!IOLoginDataSave::savePlayerBosstiary(player)) ...
if (!player->wheel()->saveDBPlayerSlotPointsOnLogout()) ...
```

`savePlayerForgeHistory` starts with `DELETE FROM forge_history WHERE player_id = ...` and re-inserts from `player->getForgeHistory()`; `savePlayerBosstiary` does the same for `player_bosstiary`. There is no “loaded flag” guard.
- **Root Cause:** Two different load modes share one save routine, with no invariant tracking which sections are valid.
- **Recommended Solution:** Either (a) always load fully before any save, or (b) add a `loadedSystems` bitmask to `Player`, set it in the load functions, and skip saving sections that were not loaded; or (c) separate “partial” and “full” save entry points. Option (b) is the least invasive and protects future call sites.
- **Risk:** Medium; needs per-system tests (rent an offline house, wake a sleeper, complete a web-market order, then log in and verify Forge/Bosstiary/weekly/wheel data).
- **Estimated Complexity:** Medium.

---

### [CRITICAL] C-08 — `DBInsert::execute()` does not clear its batch, re-inserting already committed rows

- **Category:** Database / data duplication
- **File:** `src/database/database.cpp`
- **Functions:** `DBInsert::addRow()`, `DBInsert::execute()`
- **Lines:** 556–578, 590–637
- **Status:** Confirmed
- **Impact:** When the accumulated batch exceeds `max_allowed_packet`, `addRow()` calls `execute()` to flush. `execute()` commits the rows but leaves `values` and `length` untouched, so the next `addRow()` appends to the already-sent data. Every subsequent flush re-inserts all previously committed rows. For `tile_store` (house items) the table has no primary key, so this duplicates rows (item duplication on load); for other tables it can trigger duplicate-key errors or quadratic memory/time growth.
- **Evidence:**

```cpp
bool DBInsert::addRow(std::string_view row) {
    length += rowLength;
    if (length > max_packet_size && !execute()) return false;
    if (values.empty()) { ... values.append(row); ... }
    else { ... values.append(row); ... }
    return true;
}

bool DBInsert::execute() {
    if (values.empty()) return true;
    std::string currentBatch = values;          // copy
    while (!currentBatch.empty()) { ... executeQuery(query.str()); ... }
    return true;                                // values / length NOT reset
}
```

Note also `length` keeps growing, so after the first overflow every subsequent row triggers another flush.
- **Root Cause:** Missing state reset after a successful flush.
- **Recommended Solution:** After a successful internal flush, clear `values` and reset `length = query.length()`; only then append the new row. Alternatively flush with a local buffer and rebuild. Ensure the caller-visible `execute()` still sends only unflushed rows.
- **Risk:** Low code risk; must verify the `tile_store` upsert path with a batch larger than 1 MB.
- **Estimated Complexity:** Low.

---

### [CRITICAL] C-09 — `Combat::doCombatChain()` delayed lambdas capture a raw `Combat*`

- **Category:** Use-after-free / object lifetime
- **File:** `src/creatures/combat/combat.cpp`
- **Function:** `Combat::doCombatChain()`
- **Lines:** 1439–1493 (capture at 1458, 1472–1488)
- **Status:** Confirmed code path; trigger requires a reload during the chain window
- **Impact:** Chain hits are scheduled with `i * max(50, COMBAT_CHAIN_DELAY)` ms delay. The lambda captures `auto combat = this` and dereferences `combat->params` / `combat->getCombatDamage()` later. `Combat` instances are owned by `Weapon`/`CombatSpell` objects that are destroyed by `GameReload::reloadScripts()` (`g_spells().clear()`, `g_weapons().clear()`). A `/reload scripts` (or any content reload) while a chain is in flight yields a use-after-free.
- **Evidence:**

```cpp
auto combat = this;
...
g_dispatcher().scheduleEvent(delay, [combat, caster, origin = from, nextTarget, affected]() {
    if (combat && caster && nextTarget) {
        if (combat->params.chainEffect != CONST_ME_NONE) ...
        CombatDamage damage = combat->getCombatDamage(caster, nextTarget);
        Combat::CombatHealthFunc(caster, nextTarget, combat->params, &damage);
    }
}, "Combat::doCombatChain");
```

- **Root Cause:** Raw `this` escaped into a delayed task.
- **Recommended Solution:** Make `Combat` owned by `std::shared_ptr` (or have a `shared_from_this`-style handle) and capture a `std::weak_ptr`/`shared_ptr`; or capture an immutable copy of `params` and the damage formula data. Cancelling outstanding tasks on reload is also acceptable.
- **Risk:** Medium plumbing; must not extend `Combat` lifetime indefinitely.
- **Estimated Complexity:** Medium.

---

## 4. High Priority Findings

### [HIGH] H-01 — Every outgoing message zeroes and copies a 65,500-byte buffer multiple times

- **Category:** Performance / memory bandwidth / allocations
- **Files:** `src/server/network/message/networkmessage.hpp`, `networkmessage.cpp`, `outputmessage.cpp/.hpp`, `src/server/network/protocol/protocolgame.cpp`, `protocol.cpp`
- **Functions:** `NetworkMessage` construction, `ProtocolGame::writeToOutputBuffer()`, `OutputMessage::append()`, `OutputMessagePool::getOutputMessage()`
- **Lines:** `networkmessage.hpp:186`, `protocolgame.cpp:1117-1121`, `outputmessage.cpp:69-71`, `outputmessage.hpp:55-79`
- **Status:** Confirmed
- **Impact:** At 10k–25k messages/s (a normal 250-player server), the redundant memory traffic is in the low single-digit GB/s and includes one 64 KiB allocation per emitted packet/chunk, even for a 5-byte ping. This directly competes with game logic for memory bandwidth and cache.
- **Evidence:**

```cpp
// networkmessage.hpp:186
std::array<uint8_t, NETWORKMESSAGE_MAXSIZE> buffer = {};   // 65,500 bytes, zeroed per object

// protocolgame.cpp:1117
void ProtocolGame::writeToOutputBuffer(NetworkMessage &msg) {
    g_dispatcher().safeCall([self = getThis(), msg = std::move(msg)] {   // "move" copies the array
        self->getOutputBuffer(msg.getLength())->append(msg);             // copies payload again
    });
}
```

`NetworkMessage` has no user-defined move constructor; `std::array<uint8_t,65500>` is trivially copyable, so the init-capture copies all 65,500 bytes. The closure is far larger than any small-buffer optimisation limit, so `std::function`/the dispatcher task heap-allocates and may move it again. `getOutputBuffer()` allocates an `OutputMessage` (also 65.5 KB, zeroed) and `append()` copies the payload. `ProtocolGame` itself contains 219 `NetworkMessage msg;` declarations, each zeroing 64 KiB on construction.

`OutputMessagePool::getOutputMessage()` uses `LockfreePoolingAllocator` with a free-list capacity of 2048 (`outputmessage.cpp:25`); freed messages are retained, so a burst can pin ~128 MiB of 65.5 KB objects.
- **Root Cause:** Fixed maximum-size value buffers everywhere, plus value-copying through the dispatcher.
- **Recommended Solution:**
  1. Remove `= {}` from the buffer (and separately fix the read-bounds issue M-14 so stale bytes cannot be read); zero only the header area that is written.
  2. Append directly into `Protocol::outputBuffer` instead of constructing a stack `NetworkMessage` and moving it; add an overload that writes into the existing `OutputMessage`.
  3. Make the dispatcher task take a movable handle (`std::unique_ptr<NetworkMessage>` or a small inline message class) and avoid `std::function` copies.
  4. Size outgoing buffers dynamically or use one reusable per-protocol scratch buffer flushed by `sendAll`.
  Expected effect: removing ~2/3 of per-packet memory traffic and the 64 KiB allocation per packet. Benchmark `messages/s` and CPU before/after.
- **Risk:** Medium — `XTEA_encrypt`, padding and compression assume a contiguous buffer; the read path depends on corrected bounds checks. Do it behind tests + ASan.
- **Estimated Complexity:** Medium (incremental) / High (fully dynamic sizing).

---

### [HIGH] H-02 — One ASIO thread performs all network I/O, inbound decryption, outbound deflate+XTEA (and pre-auth SQL/Argon2)

- **Category:** Performance / scalability / work on the wrong thread
- **Files:** `src/server/server.cpp`, `src/server/network/connection/connection.cpp`, `src/server/network/protocol/protocol.cpp`, `protocolgame.cpp`
- **Functions:** `ServiceManager::run()`, `Connection::parsePacket()`, `Connection::internalWorker()`, `Protocol::onSendMessage()`, `Protocol::compression()`, `ProtocolGame::onRecvFirstMessage()`
- **Lines:** `server.cpp:37-46`, `connection.cpp:249-319` (inbound), `364-379`/`409-431` (outbound), `protocol.cpp:30-53`/`145-219`/`275-314`, `protocolgame.cpp:923-1077`
- **Status:** Confirmed
- **Impact:** A single core services every socket plus compression/encryption. Any large outgoing burst (map description ≈ thousands of tile writes → compressed/encrypted packet) delays reads/writes for every other player. A login attempt performs `IOBan::isIpBanned` + `gameWorldAuthentication` (several SQL round trips and an Argon2 verification) **on this thread before authentication**, so a few dozen concurrent login attempts can stall the whole server (trivial pre-auth DoS). This is a hard ceiling on network throughput and latency stability.
- **Evidence:**

```cpp
// connection.cpp:373
const auto &outputMessage = messageQueue.front();
lock.unlock();
protocol->onSendMessage(outputMessage);   // deflate(level configured) + XTEA, on ASIO thread
lock.lock();
internalSend(outputMessage);
```

```cpp
// protocol.cpp:280
static thread_local auto compress_ptr = std::make_unique<ZStream>();
static const auto &compress = compress_ptr;   // binds to first caller thread's object
...
const int32_t ret = deflate(compress->stream.get(), Z_FINISH);
```

`Protocol::XTEA_transform()` rebuilds the 32-entry control-sum table for every message (`protocol.cpp:150-166`) and then processes 8 bytes at a time with `memcpy`/`copy_n` (`168-205`). Inbound `XTEA_decrypt` is likewise called from `Connection::parsePacket` on the ASIO thread.
- **Root Cause:** Single-reactor design with CPU-heavy, blocking work placed on the reactor.
- **Recommended Solution:**
  - Move game-login authentication (`isIpBanned`, `gameWorldAuthentication`) to the dispatcher/login worker queue and rate-limit per IP before any query; cache ban results.
  - Precompute the XTEA control sums once per key instead of 32 entries per packet, and use a tight 32-bit-word loop.
  - Offload compression+encryption to a writer pool (or at least verify that the compressor is thread-safe then shard by connection), with per-connection ordering preserved.
  - Compress only above a size threshold; consider a lower zlib level if measurements allow.
  Benchmark p99 socket-read latency and CPU utilisation of the reactor thread. Do **not** claim a player-count improvement without measuring.
- **Risk:** High for the writer pool (sequence numbers, per-connection ordering, buffer ownership); low for the login offload and XTEA table precomputation.
- **Estimated Complexity:** Low (login offload, XTEA table), High (writer pool).

---

### [HIGH] H-03 — Blocking database work on both critical threads: login load, logout save, global save

- **Category:** Database / latency / scalability
- **Files:** `src/io/iologindata.cpp`, `src/io/functions/iologindata_load_player.cpp`, `iologindata_save_player.cpp`, `src/game/scheduling/save_manager.cpp`, `src/database/database.cpp`, `src/server/network/protocol/protocolgame.cpp`
- **Functions:** `IOLoginData::loadPlayer()`, `savePlayer()`, `SaveManager::saveAll()`, `Database::storeQuery()`
- **Lines:** `protocolgame.cpp:789` (load), `iologindata.cpp:102-195` (load sequence), `iologindata.cpp:223-312` (save sequence), `save_player.cpp` (23 `executeQuery`/`storeQuery` calls), `save_manager.cpp:36-54`, `database.cpp:337-378`
- **Status:** Confirmed by call counting
- **Impact:** A player login executes 24 `storeQuery` + 1 `executeQuery` calls (plus account queries) synchronously inside `ProtocolGame::login()` on the dispatcher. A logout/global save executes roughly 22 statements per player (20 `executeQuery` + 2 `storeQuery`); `SaveManager::saveAll()` loops all online players on the dispatcher and then saves guilds + the map. At 250 players that is on the order of 5,000–8,000 synchronous round trips in one dispatcher callback (the exact count depends on data size and which subsystems are non-empty). With `toggleSaveAsync=false` (shipped default) this freezes the game loop for the duration; with async on, it races live state (H-12). The DB pool defaults to `MYSQL_POOL_SIZE` (clamped 1–32, commonly 4), which is far below the potential number of concurrent query issuers.
- **Evidence:**

```cpp
// iologindata.cpp:228 (savePlayerGuard) — each of these issues one or more queries
savePlayerFirst / savePlayerStash / savePlayerSpells / savePlayerKills /
savePlayerBestiarySystem / savePlayerItem / savePlayerDepotItems /
saveRewardItems / savePlayerInbox / savePlayerPreyClass /
savePlayerTaskHuntingClass / savePlayerBountyTasks / savePlayerWeeklyTasks /
savePlayerForgeHistory / savePlayerBosstiary / wheel saves / savePlayerStorage
```

```cpp
// save_manager.cpp:41
for (const auto &[_, player] : players) { player->loginPosition = ...; doSavePlayer(player); }
```

`Database::storeQuery` also has an unbounded retry loop on recoverable errors (`database.cpp:352-363`): it sleeps one second while holding a pool connection and retries forever, so a database restart hangs the dispatcher (and any other thread routed to that connection) indefinitely.
- **Root Cause:** Persistence logic is synchronous and runs on the game/network threads; no dedicated DB worker with bounded queues and no batching.
- **Recommended Solution:**
  - Move full player load off the dispatcher: parse the result set on a DB worker, then hand a prepared snapshot to the dispatcher (or load into a temporary object and only publish on the dispatcher). Keep the final attach to the world on the dispatcher.
  - Make logout/global save asynchronous with a durable queue, per-player serialization, and a bounded backlog; use transactions correctly (C-06) and avoid the 23-statement-per-player pattern (e.g. batched `INSERT ... ON DUPLICATE KEY`).
  - Batch all player saves into fewer statements; save only dirty subsystems.
  - Replace the infinite retry with bounded retries + circuit-breaker + failing the operation; never hold a pool connection while sleeping.
  - Size/config the pool to the number of DB worker threads, and replace round-robin blocking acquisition with a real queue/semaphore.
  Benchmark dispatcher tick duration during login storms and server save.
- **Risk:** High for async persistence (ordering/durability), low for batching and retry bounds.
- **Estimated Complexity:** High.

---

### [HIGH] H-04 — Combat performs ~5 full spectator searches per targeted hit; the spectators cache is globally cleared twice per step

- **Category:** Performance / scalability
- **Files:** `src/creatures/combat/combat.cpp`, `src/game/game.cpp`, `src/map/spectators.cpp`, `src/items/tile.cpp`, `src/map/map.cpp`
- **Functions:** `Combat::doCombatHealth()`, `Combat::CombatFunc()`, `Game::combatChangeHealth()`, `Game::addMagicEffect()`, `Game::addCreatureHealth()`, `Spectators::find()`, `Spectators::clearCache()`
- **Lines:** `combat.cpp:1677-1710`, `1682/1697/1700/1705-1708`, `combat.cpp:1541-1671`, `game.cpp:8149`, `9004-9042`, `9058/9071`, `7236/7257`, `spectators.cpp:23-27`, `tile.cpp:1045/1265/1671`, `map.cpp:397-410`
- **Status:** Confirmed
- **Impact:** For one attack on one target the path executes: impact magic effect (search #1), distance effect (searches #2 and #3 via `find(from).find(to)`), `CombatHealthFunc → combatChangeHealth` (search #4), and sound effect (search #5). Each search can walk map sectors. Area combat does one search per damaged creature and additionally runs the area pass twice (`CombatFunc` pass 1 for extensions, pass 2 for damage), copying the tile creature vector in both passes. The cache that is supposed to absorb this is wiped on **every** creature tile add/remove (`Spectators::clearCache()`), i.e. twice per step, so hit rate collapses exactly when combat/movement is busiest.
- **Evidence:**

```cpp
// combat.cpp:1682
g_game().addMagicEffect(target->getPosition(), params.impactEffect, caster);
// 1697
addDistanceEffect(caster, origin, target->getPosition(), params.distanceEffect);
// 1700
CombatHealthFunc(caster, target, params, &damage);
// 1706
g_game().sendDoubleSoundEffect(target->getPosition(), ...);
```

```cpp
// tile.cpp:1044
if (creature) {
    Spectators::clearCache();
    ...
}
// map.cpp:398-410 — every step removes from the old tile (clear) and adds to the new one (clear)
```

- **Root Cause:** Repeated independent lookups for the same position inside one logical event; a cache invalidated globally rather than per sector/entry.
- **Recommended Solution:**
  1. Compute one spectator snapshot per combat event and plumb it through `doCombatHealth → CombatHealthFunc → combatChangeHealth → sendEffects/addCreatureHealth/...`; add overloads that accept a `CreatureVector`/span.
  2. Use `multifloor=false` where the code immediately filters by z.
  3. Replace global `clearCache()` with per-sector generation counters or entry-level invalidation (only entries whose range contains the changed position).
  4. In `CombatFunc`, build the affected list once and reuse it for extensions and damage.
  This is pure internal refactoring; gameplay output must remain identical. Validate with an event log (effect/health/message counts) before/after.
- **Risk:** Medium — many signatures; preserve ordering and target filtering.
- **Estimated Complexity:** Medium.

---

### [HIGH] H-05 — Full A* path recomputation on every step, with an O(n) open-list and a dead node budget

- **Category:** CPU / scalability
- **Files:** `src/map/map.cpp`, `src/map/utils/astarnodes.cpp/.hpp`, `src/creatures/creature.cpp`
- **Functions:** `Creature::goToFollowCreature()`, `Map::getPathMatchingCond()`, `AStarNodes::getNodeByPosition()`, `AStarNodes::getBestNode()`
- **Lines:** `creature.cpp:475-485` (sets `isUpdatingPath` on every step), `988-1040`, `map.cpp:870-917`, `917` (loop condition), `882` (open-list lookup), `astarnodes.cpp:237-280`
- **Status:** Confirmed
- **Impact:** A chasing monster recomputes a full path on **every step of itself and of its follow target** (not only every 2 s as intended by the `walkUpdateTicks` guard in `onThink`). Each search can expand up to `MAX_NODES = 512`; each neighbour expansion calls `getNodeByPosition()`, which linearly scans the node table (`O(n)`), giving roughly `O(n²)` per search. The `100`-closed-node early exit only applies when `maxSearchDist == 0`; for the normal follow/AI parameters (`Creature::getPathSearchParams` sets `maxSearchDist = 12`, and monster explicit walks pass 25/distance), the condition `maxSearchDist != 0 || closedNodes < 100` is always true, so the search runs to `MAX_NODES` or exhaustion (`creature.cpp:983`, `map.cpp:917`). The unbounded calls (`maxSearchDist = 0`, e.g. loot-reachability checks at `creature.cpp:742`) still stop at 100 closed nodes. On MSVC builds the SIMD fast paths are not compiled (`__SSE2__` is not defined by MSVC), so the scalar branch is used. This is the dominant per-monster CPU cost.
- **Evidence:**

```cpp
// creature.cpp:475
if (followCreature && (creature.get() == this || creature == followCreature)) {
    if (hasFollowPath) {
        isUpdatingPath = true;
        g_game().updateCreatureWalk(getID());   // schedules async pathfind immediately
    }
}
```

```cpp
// map.cpp:917
} while (fpp.maxSearchDist != 0 || nodes.getClosedNodes() < 100);   // always true when maxSearchDist != 0
```

```cpp
// map.cpp:882 — per neighbour
AStarNode* neighborNode = nodes.getNodeByPosition(pos.x, pos.y);
// astarnodes.cpp:266-270 — linear scan
for (; pos < curNode; ++pos) { if (nodesTable[pos] == xy) return &nodes[pos]; }
```

- **Root Cause:** Path invalidation is too aggressive; the search data structure is linear; the intended budget is disabled.
- **Recommended Solution:**
  - Recompute paths only when the target moved more than a small threshold, on a cooldown, or when the current path is blocked — not on every step.
  - Fix the budget (`while (fpp.maxSearchDist == 0 ? closed < 100 : true)`, or an explicit `maxNodes`), and use `maxSearchDist` as a real bound.
  - Replace `getNodeByPosition` with a hash grid or a fixed-size open-addressing table keyed by `(x,y)` (no linear scan), or store a `lastNode` index per tile.
  - Enable/verify SIMD on MSVC (`_M_X64` → SSE2) or add a portable hash grid that is faster than both.
  Measure searches/second, average nodes/search, and dispatcher CPU before/after.
- **Risk:** Medium — path quality/AI behaviour must not regress; budget changes may make far paths fail earlier (acceptable if it matches intended `maxSearchDist`).
- **Estimated Complexity:** Medium.

---

### [HIGH] H-06 — Per-creature/per-step task churn and `getCreatureEvents()` list copies

- **Category:** Performance / allocations
- **Files:** `src/game/game.cpp`, `src/creatures/creature.cpp/.hpp`
- **Functions:** `Game::checkCreatures()`, `Game::addCreatureCheck()`, `Creature::onThink()`, `Creature::addEventWalk()`, `Creature::getCreatureEvents()`
- **Lines:** `game.cpp:7062-7083`, `7092-7142`, `creature.cpp:136-147`, `1644-1658`, `302-329`
- **Status:** Confirmed
- **Impact:** Every monster in the current bucket gets a **new dispatcher `Task`** for `onAttacking`/`executeConditions` on every pass (once per second per monster), plus each walking creature schedules a `shared_ptr<Task>` for the next step. `getCreatureEvents(type)` returns a `std::list` **by value**, so every creature think and every combat-health callback scans the full event list and allocates a list node for each matching event. Players register seven events at login (`login.lua:192-199`), and a health-change callback copies at least one node per call. This is pure allocator/CPU overhead proportional to monsters × ticks and hits × events.
- **Evidence:**

```cpp
// game.cpp:7113
g_dispatcher().addEvent([creature] {
    if (creature->isAlive()) { creature->onAttacking(interval); creature->executeConditions(interval); }
}, __FUNCTION__);
```

```cpp
// creature.cpp:1644
CreatureEventList Creature::getCreatureEvents(CreatureEventType_t type) const {
    CreatureEventList tmpEventList;                 // std::list
    ... emplace_back(creatureEventPtr) ...
    return tmpEventList;                            // copied again into the caller
}
```

- **Root Cause:** Temporary heap objects for work that could be processed in the existing loop, and a value-returning list getter.
- **Recommended Solution:** Process `onAttacking`/conditions inline for monsters as for players (it is already on the dispatcher), or reuse a single task object; return a `const CreatureEventList&` plus a filtered small vector only when necessary; store events in a fixed-size array indexed by type.
- **Risk:** Low; ordering within the tick should remain the same.
- **Estimated Complexity:** Low.

---

### [HIGH] H-07 — Spawn checks scan spectators for every missing block *before* checking whether the respawn is due, and sort per block

- **Category:** Performance / scaling
- **File:** `src/creatures/monsters/spawns/spawn_monster.cpp`
- **Functions:** `SpawnMonster::checkSpawnMonster()`, `spawnBlock_t::getMonsterType()`, `SpawnMonster::findPlayer()`
- **Lines:** 339–391 (check order at 356–374), 563–587 (sort), 260–265 (`findPlayer`)
- **Status:** Confirmed
- **Impact:** `checkSpawnMonster()` iterates **all** spawn blocks, and for every block whose monster is missing it calls `findPlayer(sb.pos)` (a full spectator viewport scan) before testing `OTSYS_TIME() < sb.lastSpawn + interval` (line 372). `getNextCheckDelay()` re-arms the timer for the earliest due respawn (minimum 1 s), so a world with staggered respawns can run this scan every second over thousands of missing blocks. `spawnBlock_t::getMonsterType()` additionally builds and sorts a `std::vector` of the block’s monster types on **every** call (line 577), including from startup.
- **Evidence:**

```cpp
// spawn_monster.cpp:356-374
if (g_configManager().getBoolean(BLOCK_RESPAWN)) {
    spawnBlockedByPlayer = findPlayer(sb.pos);
} else {
    spawnBlockedByPlayer = mType->info.isBlockable && findPlayer(sb.pos);
}
if (!mType->canSpawn(sb.pos) || spawnBlockedByPlayer) { sb.lastSpawn = ...; continue; }
...
if (OTSYS_TIME() < sb.lastSpawn + effectiveInterval) continue;   // due-time check AFTER the scan
```

- **Root Cause:** Wrong evaluation order plus an expensive per-call weighted-selection construction.
- **Recommended Solution:** Check `sb.lastSpawn + interval` first and `continue` if not due; only then run `findPlayer`/`canSpawn`. Cache the selected `MonsterType` per block (or its cumulative weights) at load time instead of sorting per call. Also bound the number of blocks processed per tick.
- **Risk:** Low; must preserve “player on spawn blocks respawn” semantics and staggered respawn timing.
- **Estimated Complexity:** Low.

---

### [HIGH] H-08 — Unbounded per-connection output queue of 64 KiB messages

- **Category:** Memory / backpressure / DoS
- **File:** `src/server/network/connection/connection.cpp/.hpp`
- **Function:** `Connection::send()`
- **Lines:** 340–362, `connection.hpp:104`
- **Status:** Confirmed
- **Impact:** `messageQueue` is a `std::list<OutputMessage_ptr>` with no byte or count cap. Each `OutputMessage` owns 65,500 bytes. A client that stops reading while the server keeps producing messages (movement/combat broadcasts can easily reach ~100 messages/s) accumulates up to the 30 s write timeout — on the order of 200 MB per stalled connection in the worst case. A handful of malicious/stalled clients can exhaust server memory.
- **Evidence:**

```cpp
bool noPendingWrite = messageQueue.empty();
messageQueue.emplace_back(outputMessage);   // no limit
if (noPendingWrite) asio::post(socket.get_executor(), [self]{ self->internalWorker(); });
```

- **Root Cause:** No flow control/backpressure at the message queue.
- **Recommended Solution:** Cap queued bytes/messages per connection; when exceeded, drop low-priority messages or force-close with a clear reason. Make the cap configurable and log it. Combine with smaller/dynamic buffers (H-01).
- **Risk:** Low for the cap; must classify critical vs. cosmetic message classes.
- **Estimated Complexity:** Low.

---

### [HIGH] H-09 — Per-damage Lua callbacks run on the game thread even when the default handlers are no-ops

- **Category:** Performance / Lua hot path
- **Files:** `src/game/game.cpp`, `src/creatures/creature.cpp`, `src/lua/callbacks/event_callback.cpp`, `data/events/events.xml`, `data/events/scripts/creature.lua`, `data/scripts/creaturescripts/player/party_protection.lua`, `data/scripts/creaturescripts/player/login.lua`
- **Functions:** `Game::combatChangeHealth()`, `Creature::getCreatureEvents()`, `Creature:onDrainHealth`, `partyProtection.onHealthChange`
- **Lines:** `game.cpp:8059-8062` (onDrainHealth), `7885-7893`/`7993-8001` (onHealthChange), `creature.cpp:1644-1658`, `data/events/events.xml:11`, `data/scripts/.../login.lua:193`
- **Status:** Confirmed
- **Impact:** Every non-event damage instance invokes the global `Creature:onDrainHealth` Lua callback; the shipped handler is a passthrough. Every player has the `PartyProtection` creature event registered, so every damage/heal on a player also invokes `partyProtection.onHealthChange` after scanning the seven registered events and copying the matching entries into a temporary `std::list`; with the shipped `advancedPartyProtection = false` (`config.lua.dist:306`) the handler still costs a Lua pcall and an early return. Each call involves a Lua pcall, userdata pushes and list allocations. At a few hundred damage instances per second this is a measurable, avoidable share of the dispatcher’s CPU, and it scales with combat intensity (the main workload at high player counts).
- **Evidence:**

```cpp
// game.cpp:8059
if (!isEvent) {
    g_events().eventCreatureOnDrainHealth(target, attacker, ...);
    g_callbacks().executeCallback(EventCallback_t::creatureOnDrainHealth, ...);
}
```

```lua
-- data/events/events.xml:11
<event class="Creature" method="onDrainHealth" enabled="1" />
-- data/events/scripts/creature.lua: just returns its arguments
```

```lua
-- data/scripts/creaturescripts/player/login.lua:192
player:registerEvent("PartyProtection")
```

- **Root Cause:** Unconditional Lua dispatch, no per-event “has active handlers” fast path, and value-returning event lists.
- **Recommended Solution:** Cache a per-event boolean (set at load/reload) so an empty/passthrough handler is skipped; return event lists by const reference; consider implementing party-protection and other always-on mechanics in C++ or only enabling the callback when the relevant config is on. Keep datapack behaviour identical when a handler is actually registered.
- **Risk:** Low if the “no handler” flag is computed correctly; content reload must refresh it.
- **Estimated Complexity:** Low/Medium.

---

### [HIGH] H-10 — `Database::storeQuery()` retries forever on recoverable errors while holding a pool connection

- **Category:** Database / availability
- **File:** `src/database/database.cpp`
- **Function:** `Database::storeQuery()`
- **Lines:** 337–378 (retry at 352–363)
- **Status:** Confirmed
- **Impact:** On a recoverable MySQL error (e.g. server restart/lock timeout), the function logs, sleeps one second and `goto retry` with no counter, while the connection’s mutex remains locked (`getConnection()` locked it at line 338, `putConnection` is only reached after success/terminal failure). All other queries routed to that pool slot block. If the failing query came from the dispatcher, the entire game loop hangs until MySQL recovers; if from login, the ASIO thread hangs. This is a denial-of-service risk from a routine DB restart.
- **Evidence:**

```cpp
retry:
if (mysql_query(conn->handle, query.data()) != 0) {
    ...
    if (!isRecoverableError(mysql_errno(conn->handle))) { putConnection(conn); return nullptr; }
    std::this_thread::sleep_for(std::chrono::seconds(1));
    goto retry;
}
```

- **Root Cause:** Unbounded retry loop introduced separately from the bounded `retryQuery()` used by `executeQuery()`.
- **Recommended Solution:** Reuse `retryQuery()` semantics (bounded attempts, reconnect, backoff without holding the connection), or break the loop after N attempts, release the connection and return an error. Add metrics on retry counts.
- **Risk:** Low; callers already handle a null result.
- **Estimated Complexity:** Low.

---

### [HIGH] H-11 — Store Inbox `sendContainer` declares at most 32 items but serialises all filtered items

- **Category:** Networking / protocol correctness
- **File:** `src/server/network/protocol/protocolgame.cpp`
- **Function:** `ProtocolGame::sendContainer()`
- **Lines:** 5843–5887
- **Status:** Confirmed
- **Impact:** For a filtered Store Inbox, `containerSize` is the full filtered count and `maxItemsToSend` is capped to `capacity()` (32). The packet writes `min(maxItemsToSend, containerSize)` as the item count (≤ 32) but then loops over **all** `itemsStoreInboxToSend` (line 5877), so a >32-item category yields a malformed `0x6E` packet. The client consumes 32 items and interprets the remaining item bytes as the trailing fields, producing a persistent container desync (wrong slots/contents, possibly a client error). It also allocates and sends a needlessly large packet.
- **Evidence:**

```cpp
} else if (container->getID() == ITEM_STORE_INBOX && !itemsStoreInboxToSend.empty()) {
    msg.addByte(std::min<uint32_t>(maxItemsToSend, containerSize));   // declared count
    for (const auto &item : itemsStoreInboxToSend) {                   // sends every item
        AddItem(msg, item);
    }
}
```

The normal branch immediately below correctly limits with `i < maxItemsToSend` (line 5884).
- **Root Cause:** Missing pagination bound in the Store Inbox branch.
- **Recommended Solution:** Iterate at most `min(maxItemsToSend, containerSize - firstIndex)` items (prefer starting at `firstIndex`), or paginate the filtered list.
- **Risk:** Low; verify with >32 items in a category.
- **Estimated Complexity:** Low.

---

### [HIGH] H-12 — `toggleSaveAsync` serialises live `Player`/map state on a worker with no effective synchronisation

- **Category:** Concurrency / persistence
- **File:** `src/game/scheduling/save_manager.cpp`, `src/creatures/players/player.hpp`
- **Function:** `SaveManager::scheduleAll()`, `schedulePlayer()`, `doSavePlayer()`
- **Lines:** `save_manager.cpp:74-142`, `player.hpp:272-287`, `player.cpp:5925`
- **Status:** Confirmed race; feature is disabled by default and documented as experimental (`config.lua.dist:387-391`)
- **Impact:** With async save enabled, `doSavePlayer()` runs on a pool worker while the dispatcher continues to mutate the player, inventory, containers and depot. `Player::PlayerLock` locks `player->mutex`, but the game thread **never takes that mutex** (only two call sites in the entire tree, both on the saving side), so it provides no mutual exclusion. Possible outcomes: inconsistent saves, in-memory containers read while being modified, `shared_ptr`/vector races, and crashes. It is not enabled by default, but it is the intended future path for scaling saves and must be fixed before use.
- **Evidence:**

```cpp
// player.hpp:272
class PlayerLock {
    explicit PlayerLock(const std::shared_ptr<Player> &p) : player(p) { player->mutex.lock(); }
    ...
};
```

```cpp
// save_manager.cpp:126
threadPool.detach_task([this, playerPtr, scheduledAt] {
    auto player = playerPtr.lock();
    ...
    doSavePlayer(player);       // runs concurrently with game logic
});
```

Only `doSavePlayer` (`save_manager.cpp:151`) and `Game::playerQuickLoot` (`game.cpp:5925`) use `PlayerLock`.
- **Root Cause:** Lock exists but is not part of the game-thread’s mutation protocol.
- **Recommended Solution:** Either (a) keep async save disabled until a real snapshot/copy mechanism exists, or (b) take the player lock on the game thread around all mutations (unrealistic), or (c) implement copy-on-save: on the dispatcher, serialize/copy the player’s mutable state into a detached save structure (or a consistent snapshot via the existing `PropWriteStream`), then write that on the worker. Option (c) is the recommended path.
- **Risk:** High; persistence correctness and item duplication/loss tests required.
- **Estimated Complexity:** High.

---

### [HIGH] H-13 — `Monster::doAttacking()` iterates spell vectors by reference across Lua calls that can append to them

- **Category:** Use-after-free / iterator invalidation
- **Files:** `src/creatures/monsters/monster.cpp`, `src/lua/functions/creatures/monster/monster_functions.cpp`
- **Function:** `Monster::doAttacking()`, `Monster::onThinkDefense()`, `MonsterFunctions::luaMonsterAddAttackSpell/AddDefenseSpell`
- **Lines:** `monster.cpp:1201-1234`, `1352-1372`; `monster_functions.cpp:860-902`
- **Status:** Confirmed code path; requires a spell script that adds a spell during cast
- **Impact:** `attackSpells`/`defenseSpells` are `std::vector<spellBlock_t>`. The loops hold a `const spellBlock_t&` (or iterate the vector) across `castSpell()`, which executes arbitrary Lua. Lua can call `monster:addAttackSpell()`/`addDefenseSpell()`, which `push_back`s to the same vector (line 869/891). Reallocation invalidates the reference/iterators used at line 1224 and in the next iteration → heap use-after-free.
- **Evidence:**

```cpp
// monster.cpp:1201
for (const spellBlock_t &spellBlock : attackSpells) {
    ...
    spellBlock.spell->castSpell(getMonster(), attackedCreature);   // Lua can push_back
    if (spellBlock.isMelee) { extraMeleeAttack = false; }          // dangling if reallocated
}
```

```cpp
// monster_functions.cpp:869
monster->attackSpells.push_back(std::move(sb));
```

- **Root Cause:** Mutable container exposed to content scripts while being iterated.
- **Recommended Solution:** Iterate an index/snapshot, or defer spell-list mutations (queue them and apply after the loop), or use a `std::deque` and copy `spellBlock_t` by value before `castSpell`. The copy is cheap relative to a Lua call.
- **Risk:** Low.
- **Estimated Complexity:** Low.

---

### [HIGH] H-14 — Lazy tile materialisation from `WalkParallel` workers can race and create duplicate/phantom tiles

- **Category:** Concurrency / memory corruption
- **Files:** `src/map/mapcache.cpp`, `src/map/map.cpp`, `src/map/utils/mapsector.hpp`
- **Functions:** `MapCache::getOrCreateTileFromCache()`, `Map::getTile()`, `Map::createMapSector()`
- **Lines:** `mapcache.cpp:169-254` (esp. 169–205, 238–251), `map.cpp:185-206`, `mapcache.cpp:274-312`
- **Status:** Confirmed race; trigger = two workers first-touch the same unmaterialised tile
- **Impact:** Two workers can both read a non-null `cachedTile`, both construct a `Tile`/`HouseTile`, both add items, and both `setTile()` (last writer wins) and `setTileCache(nullptr)`. The losing tile can still be registered into a house via the deferred `safeCall` at `mapcache.cpp:195-197`/`238-246`, so the house holds a phantom tile with items that is not in the map; house saving can then duplicate or lose items. `MapCache::createMapSector()`/`getBestMapSector()` also mutate `mapSectors` and the static `MapSector::newSector` flag without synchronisation (`mapcache.cpp:274-312`), and `Floor::getTileCache`/`getTile` only protect the slot, not the construction protocol.
- **Evidence:**

```cpp
// mapcache.cpp:169
std::shared_ptr<Tile> MapCache::getOrCreateTileFromCache(const std::shared_ptr<Floor> &floor, uint16_t x, uint16_t y) {
    const auto &cachedTile = floor->getTileCache(x, y);
    const auto oldTile = floor->getTile(x, y);
    if (!cachedTile) return oldTile;
    ...
    tile = std::make_shared<HouseTile>(pos, house);
    tile->safeCall([tile] { tile->getHouse()->addTile(...); });   // deferred, but tile already built
    ...
    floor->setTile(x, y, tile);          // race: last wins
    floor->setTileCache(x, y, nullptr);
    return tile;
}
```

- **Root Cause:** Lazy creation is not made atomic (no per-tile “creating” state / lock / compare-and-swap publication).
- **Recommended Solution:** Make materialisation idempotent: under a per-floor unique lock, re-check the cache and publish the tile exactly once; or pre-materialise tiles before enabling pathfinding workers; or force all `getTile()` calls that can create a tile back onto the dispatcher and have workers only read already-materialised tiles. Add an assert/debug check that a tile is published once.
- **Risk:** High; touches map loading, house ownership and pathfinding.
- **Estimated Complexity:** High.

---

### [HIGH] H-15 — `Item::items` is rebuilt in place while workers read it

- **Category:** Concurrency / use-after-free
- **Files:** `src/items/items.cpp/.hpp`, `src/game/functions/game_reload.cpp`, `src/server/signals.cpp`
- **Functions:** `Items::reload()`, `GameReload::reloadItems()`, `Item::items[]` readers in pathfinding/combat
- **Lines:** `items.cpp` reload implementation, `game_reload.cpp:189-195`, `signals.cpp:135`, worker reads in `AStarNodes::getTileWalkCost`/`Tile::queryAdd`
- **Status:** Confirmed race; trigger = reload while workers pathfind
- **Impact:** `Items::reload()` clears and rebuilds the global item-type table on the dispatcher. `WalkParallel` workers call `Map::canWalkTo`/`Tile::queryAdd`, which read `Item::items[id]`. A reload during mass pathfinding can read a cleared/moved element or a half-built table → crash or wrong path costs.
- **Evidence:** `Item::items` is a global container accessed via `Item::items[id]` throughout (`item.cpp`, `tile.cpp`, `astarnodes.cpp`); `GameReload::reloadItems()` calls `Item::items.reload()` on the dispatcher (`game_reload.cpp`), and `signals.cpp:135` does the same for SIGHUP.
- **Root Cause:** Reload is not coordinated with worker readers.
- **Recommended Solution:** Pause/join worker game tasks during reload (e.g. a global read-write barrier or a reload flag checked by workers), or build a new table and atomically swap a `shared_ptr<const ItemTable>` that workers hold for the duration of a task. At minimum, defer reload until the walk-parallel queue is drained.
- **Risk:** Medium; reload is rare, so a simple drain/barrier is acceptable.
- **Estimated Complexity:** Medium.

---

### [HIGH] H-16 — `ThreadPool::getThreadId()` has a fetch/load race and the dispatcher indexes `threads[id]` without bounds checking

- **Category:** Concurrency / out-of-bounds
- **Files:** `src/lib/thread/thread_pool.hpp`, `src/game/scheduling/dispatcher.hpp`, `src/server/signals.cpp`
- **Functions:** `ThreadPool::getThreadId()`, `Dispatcher::getThreadTask()`
- **Lines:** `thread_pool.hpp:58-68`, `dispatcher.hpp:88-96` and `158-160`, `signals.cpp:86-97`
- **Status:** Confirmed
- **Impact:** Two threads can receive the same id (the `fetch_add` result is discarded, then `load()` is used), causing them to share one `ThreadTask` (extra contention, broken per-thread semantics). Worse, the Windows `SIGBREAK` handler runs on a **foreign OS thread** (`signal(SIGBREAK, dispatchSignalHandler)` at `signals.cpp:43`) and calls `g_dispatcher().addEvent` (`signals.cpp:87`); that thread is assigned the next id, which can be `thread_count + 1`, while `threads` has exactly `thread_count + 1` elements (indices `0..thread_count` at most, depending on which threads have already claimed ids). `threads[id]` then indexes out of bounds. The same applies to any future external thread that calls `addEvent`.
- **Evidence:**

```cpp
// thread_pool.hpp:58
static int16_t getThreadId() {
    static std::atomic_int16_t lastId = -1;
    thread_local static int16_t id = -1;
    if (id == -1) { lastId.fetch_add(1); id = lastId.load(); }
    return id;
}
// dispatcher.hpp:158
const auto &getThreadTask() const { return threads[ThreadPool::getThreadId()]; }
```

- **Root Cause:** Non-atomic id allocation and an unchecked external-thread path.
- **Recommended Solution:** Use the return value of `fetch_add` (`id = lastId.fetch_add(1)`), size the vector from the actual maximum expected threads, and fall back to a dedicated “external” `ThreadTask` (or enqueue directly into the main task list under its mutex) when `id >= threads.size()`. Alternatively route signals through a `safeCall`/dedicated queue that does not use thread-local storage.
- **Risk:** Low.
- **Estimated Complexity:** Low.

---

## 5. Medium Priority Findings

> Medium findings are listed with the same template but condensed. Their individual impact is smaller than the sections above; several become important only in combination (e.g. at 1,000 players or during reload).

### [MEDIUM] M-01 — Spectator cache range/type desync returns stale lists

- **Category:** Correctness / caching
- **File:** `src/map/spectators.cpp`
- **Function:** `Spectators::find()`
- **Lines:** 191–249 (range widening 195–200, distance check 202, cache fill 231–247)
- **Status:** Confirmed logical bug
- **Impact:** Cache bounds are shared per position, while cached lists are stored per type (`creatures/monsters/npcs/players`) and per floor mode. Two problems follow. (a) When a query widens the bounds, only the requested type is rebuilt; other type lists remain sized for the old, smaller range but are now covered by the wider shared bounds. A later query for such a type whose range equals the new bounds sees `checkDistance == false` and returns the stale, too-small list. A concrete sequence: a container notification first caches `<Player>` at range ±2 with `multifloor=false` (`container.cpp:437/451/465`); a later default `<Creature>` query at the same position with `multifloor=false` (e.g. `game.cpp:4035` or `game.cpp:6957`) widens the shared bounds to ±11 and fills `creatures.floor`; a subsequent default `<Player>` query at the same position (`game.cpp:7151/7160/9265`) then sees equal bounds, uses `players.floor` (still ±2) and misses nearby players until a creature movement clears the cache. (b) When only one axis exceeds the cached bounds, the other axis is replaced by the cached wider value and `getSpectators` returns a superset of the requested window, which is inserted without filtering to the caller’s requested range. Also note `checkCache`'s distance test ignores `offsetZ` while `getSpectators` applies it (`spectators.cpp:69-80` vs `155-162`), which can include/exclude cross-floor edge creatures differently.
- **Evidence:** The widening block (`spectators.cpp:195-200`) mutates `cache.minRangeX/...` and the local request ranges; the fill block (`231-247`) reuses `cache` and replaces only `creatureList` for the requested type; `checkCache` returns unfiltered data when `checkDistance == false` (`202-224`).
- **Root Cause:** One shared range for heterogeneous per-type cache slots, plus a widening path that does not filter the result to the requested window.
- **Recommended Solution:** Store effective ranges per type/floor slot, or on any widening invalidate all slots; always filter fetched lists to the requested window (including `offsetZ`); optionally add a debug validator that compares cache hits to an uncached scan.
- **Risk:** Medium — cache invalidation bugs cause missing client updates; validate with a debug build.
- **Estimated Complexity:** Medium.

### [MEDIUM] M-02 — Damage buffs are applied twice (squared multipliers)

- **Category:** Game logic / correctness
- **File:** `src/game/game.cpp`
- **Functions:** `Game::combatBlockHit()`, `Game::combatChangeHealth()`
- **Lines:** 7338/7340 and 7400/7402 (blockHit), 8063–8070 (changeHealth)
- **Status:** Confirmed
- **Impact:** `BUFF_DAMAGEDEALT` and `BUFF_DAMAGERECEIVED` are multiplied in both functions for the same hit. `CombatHealthFunc` calls `combatBlockHit` and then `combatChangeHealth`; `ConditionDamage::doDamage` does the same. A −10% debuff therefore becomes −19%, and any future buff compounds quadratically. Defaults are 100 so base gameplay is unaffected, but every conditional damage modifier is wrong.
- **Evidence:** `game.cpp:7338/7340` and `7400/7402` multiply the buffs inside `combatBlockHit`; `game.cpp:8063-8070` multiplies the same fields again inside `combatChangeHealth` for the same damage object.
- **Root Cause:** The buff post-processing was added to both stages of the combat pipeline instead of a single stage.
- **Recommended Solution:** Apply the buffs in one place only (preferably the post-mitigation block at 8063–8070), remove the other; verify absorb/deflect ordering.
- **Risk:** Changes damage numbers for buffed/debuffed targets; requires combat tests.
- **Estimated Complexity:** Low.

### [MEDIUM] M-03 — Auto-attack rolls weapon damage twice and discards the first result

- **Category:** Game logic / performance
- **File:** `src/items/weapons/weapons.cpp`
- **Function:** `Weapons::internalUseWeapon()` (auto-attack path)
- **Lines:** 337–358
- **Status:** Confirmed
- **Impact:** `damage.primary.value` is computed at line 338, then `totalDamage` re-rolls `getWeaponDamage()` at line 341 and overwrites the value at 353/356. This doubles the formula cost, consumes an extra RNG draw (perturbing crit/loot/charm rolls), and is almost certainly unintended.
- **Evidence:** `weapons.cpp:338` assigns `damage.primary.value`; `weapons.cpp:341` calls `getWeaponDamage()` again into `totalDamage`; lines 353 or 356 overwrite the first result unconditionally.
- **Root Cause:** A leftover pre-refactor assignment was not removed when the physical/elemental split was introduced.
- **Recommended Solution:** Delete line 338 and keep the single `totalDamage` path (or reuse the value).
- **Risk:** Changes the global RNG sequence; compare damage distributions before/after.
- **Estimated Complexity:** Low.

### [MEDIUM] M-04 — Regeneration condition sends a stats packet every second and reads the global KV under a mutex

- **Category:** Performance / per-player scaling
- **Files:** `src/creatures/combat/condition.cpp`, `src/creatures/players/player.cpp`, `src/kv/kv.cpp`
- **Functions:** `ConditionRegeneration::executeCondition()`, `Player::kv()`
- **Lines:** `condition.cpp:1330-1347`, `player.cpp:1396-1398`, `kv.cpp:67-85`
- **Status:** Confirmed
- **Impact:** Every player with an active regeneration condition (food — the common case for active players — mounts/outfits with regeneration, or recovery spells) ticks it once per second. It unconditionally calls `player->sendStats()` — a full 0x9E packet through the 65 KB buffer pipeline — even when nothing changed. It also constructs two `ScopedKV` objects and two strings via `Player::kv()->scoped("daily-reward")->get("streak")`, taking the global `KVStore` mutex. This is a fixed per-affected-player/second cost that scales linearly with players and is unnecessary when stats are unchanged.
- **Evidence:** `condition.cpp:1334-1336` calls `player->sendStats()` on every execution; `condition.cpp:1341` performs the KV lookup on every execution regardless of whether a heal/mana tick is due.
- **Root Cause:** The condition treats the per-second think as a reason to refresh the client, and uses the uncached generic KV accessor for a hot read.
- **Recommended Solution:** Track dirty stats and send only on actual change (plus an end-of-condition/periodic keepalive); cache the daily-reward streak in the player object; cache a player-scoped KV handle instead of rebuilding it per call.
- **Risk:** Client stat display must still update after regeneration/heal; test with and without food/regeneration.
- **Estimated Complexity:** Low.

### [MEDIUM] M-05 — `Player::kv()` rebuilds scoped KV wrappers and strings on every call (hot loot/regen paths)

- **Category:** Performance / allocations
- **Files:** `src/creatures/players/player.cpp`, `src/kv/kv.cpp`
- **Function:** `Player::kv()`
- **Lines:** `player.cpp:1396-1398`, `kv.cpp:106-108`, call sites `player.cpp:5680/5701/5715` (`checkAutoLoot/...`), `condition.cpp:1341`
- **Status:** Confirmed
- **Impact:** Each call allocates two `ScopedKV` shared objects and two strings (`"player"`, GUID, scope, key). Autoloot/feature checks call it **per looted item**, and regeneration calls it per second per player. The global KV mutex serialises all players’ reads on the dispatcher.
- **Evidence:** `player.cpp:1396-1398` implements `kv()` as `g_kv().scoped("player")->scoped(fmt::format("{}", getGUID()))`; each `scoped()` allocates a `ScopedKV` (`kv.cpp:106-108`) and appends to the prefix string.
- **Root Cause:** The player-scoped KV handle is rebuilt from scratch on every access instead of being stored once per player.
- **Recommended Solution:** Cache a `std::shared_ptr<KV>` per player (created at login) and pass sub-scopes as plain prefixes/views; consider a lock-free read path for immutable cached values; avoid rebuilding the prefix string.
- **Risk:** Low.
- **Estimated Complexity:** Low.

### [MEDIUM] M-06 — Per-monster copies of spell vectors and creature-event lists

- **Category:** Memory / allocation churn
- **Files:** `src/creatures/monsters/monster.cpp/.hpp`, `src/creatures/creature.hpp`
- **Functions:** `Monster::Monster()`, `Creature::registerCreatureEvent()`
- **Lines:** `monster.cpp:46-70` (copies attackSpells/defenseSpells at 59–60), `creature.cpp:1559-1578`
- **Status:** Confirmed
- **Impact:** Every spawned monster copies both spell vectors from its shared `MonsterType` and creates one `std::list` node per creature event. With tens of thousands of monsters and frequent respawns this is constant heap churn and extra memory. The data is immutable after type loading, so the copies are not semantically required (only the mutable per-cast fields differ).
- **Evidence:** `monster.cpp:59-60` copies `mType->info.attackSpells`/`defenseSpells` into per-monster vectors; `monster.cpp:63-68` registers each scripted event, and `creature.cpp:1576` stores it in a per-creature `std::list`.
- **Root Cause:** Immutable type data is duplicated per instance, and the event registry is a node-based list.
- **Recommended Solution:** Store `const std::vector<spellBlock_t>*`/reference to the type’s vectors and keep per-monster mutable state in a small side struct; use a small inline/fixed-capacity event array or a `small_vector`.
- **Risk:** Medium — mutation sites must be identified; benchmark spawn churn.
- **Estimated Complexity:** Medium.

### [MEDIUM] M-07 — Known-creature pruning is O(N) with N up to 1,300 per creature appearance

- **Category:** Network per-player scaling
- **File:** `src/server/network/protocol/protocolgame.cpp`
- **Functions:** `ProtocolGame::checkCreatureAsKnown()`, `ProtocolGame::removeCreature()`
- **Lines:** 1805–1851, header `protocolgame.hpp:105`/`611-614`
- **Status:** Confirmed
- **Impact:** Once a client’s `knownCreatureSet` exceeds `MAX_KNOWN_CREATURES` (1,300), every newly seen creature triggers a loop over `creatureOrder` (a `std::list`) doing a global hash lookup and `canSee` per node; eviction then calls `creatureOrder.remove(id)`, another O(N) scan. In crowded respawn areas this becomes a per-player CPU cost that grows with time spent in the area.
- **Evidence:** `protocolgame.cpp:1815-1837` scans `creatureOrder` from the beginning and calls `g_game().getCreatureByID()`/`canSee()` per entry; `protocolgame.cpp:1848-1851` calls `knownCreatureSet.erase()` plus `creatureOrder.remove(id)`.
- **Root Cause:** A `std::list` is used as a FIFO queue and the eviction path also needs membership checks, so each operation is O(N).
- **Recommended Solution:** Use a ring buffer/`std::deque` with a head index for FIFO eviction (O(1) amortised) and a separate protection rule for party members; keep the set for membership. Preserve the party protection policy.
- **Risk:** Medium — eviction policy affects what clients see; test in crowded areas.
- **Estimated Complexity:** Medium.

### [MEDIUM] M-08 — Movement/step Lua hook lookup copies a `std::list` and scans maps for every item on the tile

- **Category:** Performance / per-step scaling
- **File:** `src/lua/creature/movement.cpp`
- **Functions:** `MoveEvents::getEvent()`, `MoveEvents::onCreatureMove()`, `MoveEvents::onItemMove()`
- **Lines:** 169–229 (copy at 210), 364–407, 429–474
- **Status:** Confirmed
- **Impact:** `getEvent(item, type, slot)` copies the whole `std::list<shared_ptr<MoveEvent>>` for the found item map entry (line 210). `onCreatureMove`/`onItemMove` then iterate every thing on the source/destination tile and perform up to three `std::map` lookups per item (`uniqueIdMap`, `actionIdMap`, `itemIdMap`). Every step of every creature in both tiles pays this, even when only one movement script is registered.
- **Evidence:** `movement.cpp:210` assigns the list by value; `movement.cpp:385-405` and `452-470` iterate every thing on the tile and call `getEvent()` per item, which performs the three map lookups at `219-259`.
- **Root Cause:** The lookup helpers were written for clarity without a hot-path fast path, and one of them copies its result list.
- **Recommended Solution:** Return `const std::list&` (or iterate without copying); fast-path “no movement scripts registered” with a global flag; pre-index event lookups; iterate only items that can have events (skip non-movable/ground) where semantics allow.
- **Risk:** Low/Medium — must preserve event ordering and “stop on 0”.
- **Estimated Complexity:** Low.

### [MEDIUM] M-09 — Lua “weak” userdata still owns a strong `shared_ptr` (leak) and exposes dangerous `delete()`

- **Category:** Memory / lifetime
- **Files:** `src/lua/functions/lua_functions_loader.cpp/.hpp`, `src/lua/functions/creatures/creature_functions.cpp`, `src/lua/modules/modules.cpp`, `src/lua/functions/core/network/network_message_functions.cpp`
- **Functions:** `Lua::setWeakMetatable()`, `Lua::pushUserdata()`, `CreatureFunctions::luaCreatureGetCondition()`, `Module::executeOnRecvbyte()`
- **Lines:** `lua_functions_loader.cpp:290-326`, `lua_functions_loader.hpp:251-257`, `creature_functions.cpp:767-771`, `modules.cpp:184-185`, `network_message_functions.cpp:28`
- **Status:** Confirmed
- **Impact:** `setWeakMetatable` removes `__gc`, but `pushUserdata(shared_ptr<T>)` placement-news a **strong** `shared_ptr` into the userdata. The destructor never runs, so the reference count is never decremented. Every `creature:getCondition()` call (119 uses in the shipped datapacks, including per-monster-think scripts) permanently pins the returned `Condition`. In `executeOnRecvbyte`, the same pattern leaks the `shared_ptr` control block for a **stack/member** `NetworkMessage`; if the module calls `msg:delete()` (registered on line 28), `luaGarbageCollection` calls `reset()` and deletes an object it does not own → heap corruption. The latter requires a module script to call `delete` on the recvbyte message (not done by shipped scripts), so it is latent but severe.
- **Evidence:** `lua_functions_loader.cpp:318-319` removes `__gc` from the weak metatable, while `lua_functions_loader.hpp:252-256` constructs a strong `shared_ptr` in the userdata; `modules.cpp:184` builds `std::shared_ptr<NetworkMessage>(&msg)` for a reference argument.
- **Root Cause:** “Weak” was implemented only as “no destructor”, but the object stored in the userdata is still an owning `shared_ptr`; raw/member objects are wrapped in owning smart pointers.
- **Recommended Solution:** For weak userdata, store a raw pointer or a `std::weak_ptr` (and implement `__gc` correctly if a strong handle is intended); never wrap a stack/member object in an owning `shared_ptr`. For `NetworkMessage` recvbyte, use a non-owning userdata with a no-op deleter and forbid `delete`.
- **Risk:** Low for the fix; medium for validating every binding that relies on lifetime.
- **Estimated Complexity:** Medium.

### [MEDIUM] M-10 — `Chat::partyChannels` keeps every party that opens chat alive forever

- **Category:** Memory leak / lifetime
- **Files:** `src/creatures/interactions/chat.cpp/.hpp`
- **Functions:** `Chat::getChannel()`, `Chat::removeUserFromAllChannels()`
- **Lines:** `chat.cpp:447-456`, `502-511`, `554-565`; `chat.hpp:132`
- **Status:** Confirmed (the map is keyed by strong `shared_ptr<Party>`; the erase path at 505–510 only runs on an explicit channel close, and `ChatChannel::getOwner()` returns 0 so the generic cleanup loop skips it)
- **Impact:** A party that ever opens its party channel is retained (with its `memberList` of strong `shared_ptr<Player>`) for the lifetime of the process, even after disband/logout. This both leaks memory and masks the party lifetime bug (C-05) by keeping the `Party` alive unpredictably.
- **Evidence:** `chat.hpp:132` declares `std::map<std::shared_ptr<Party>, std::shared_ptr<ChatChannel>> partyChannels;`; `chat.cpp:450` inserts with a strong key, and the only erase (`chat.cpp:505-510`) runs when an explicit channel close is handled.
- **Root Cause:** The channel registry uses the party object as an owning key and has no lifecycle hook tied to party disband.
- **Recommended Solution:** Key by a stable party id or `std::weak_ptr<Party>`, and erase the channel on disband/leave-last-member/logout. Audit `getOwner()`/cleanup.
- **Risk:** Low.
- **Estimated Complexity:** Low.

### [MEDIUM] M-11 — Map tile lookups take two to three locks and two `shared_ptr` copies per call

- **Category:** CPU / lock contention
- **Files:** `src/map/map.cpp`, `src/map/utils/mapsector.hpp`
- **Functions:** `Map::getTile()`, `MapSector::getFloor()`, `Floor::getTile()`, `Floor::getTileCache()`
- **Lines:** `mapsector.hpp:30-53`, `76-95`, `map.cpp:185-206`, `mapcache.cpp:169-171`
- **Status:** Confirmed
- **Impact:** Each `getTile()` performs: sector hash lookup, `std::scoped_lock` on `MapSector::floors_mutex`, `std::shared_lock` on `Floor` for the cache slot, another `std::shared_lock` for the real tile, and returns `shared_ptr` copies (atomic refcount operations). Map descriptions (~750 lookups on login, ~40–100 per step), pathfinding and every Lua map access pay this. With pathfinding on multiple worker threads the `shared_mutex`/`mutex` become contention points. The locks are only needed because lazy tile materialisation can write from workers (H-14); with that fixed, read paths could be lock-free until materialised.
- **Evidence:** `mapsector.hpp:30-43` locks the `shared_mutex` in each `getTile`/`getTileCache`; `mapsector.hpp:88-95` takes `floors_mutex` on every `getFloor`; `map.cpp:195-205` calls both for every lookup, and `mapcache.cpp:169-171` performs two more locked reads.
- **Root Cause:** Read paths share the same locks that protect the one-time lazy publication of a tile.
- **Recommended Solution:** Separate immutable/read-only map access from the lazy-creation path; use a per-sector `shared_mutex` only for materialisation; return raw pointers/indices internally and only upgrade to `shared_ptr` at API boundaries; or use `atomic<shared_ptr>`/hazard pointers. Measure `getTile()` cost and lock contention before/after.
- **Risk:** Medium — memory reclamation if raw pointers are used.
- **Estimated Complexity:** Medium.

### [MEDIUM] M-12 — `NetworkMessage::canRead()` over-permits reads for unencrypted inbound messages; `canAdd()` rejects exact-fit writes

- **Category:** Bounds checking / protocol robustness
- **Files:** `src/server/network/message/networkmessage.cpp`, `connection.cpp`
- **Functions:** `NetworkMessage::canRead()`, `NetworkMessage::canAdd()`, `Connection::parseHeader()`
- **Lines:** `networkmessage.cpp:342-355`, `networkmessage.hpp:172-175`, `connection.cpp:225-242`
- **Status:** Confirmed arithmetic inconsistency
- **Impact:** For unencrypted messages (login/status), the body starts at buffer index 2 and `info.length` is set to `body + HEADER_LENGTH` (`connection.cpp:240`), but `canRead()` subtracts `INITIAL_BUFFER_POSITION (7)`, so it allows up to seven bytes beyond the real packet end. Reads return zero/stale bytes instead of failing, which can make truncated packets appear valid. The buffer is fixed at 65,500 bytes, so this is not a memory-safety hole, but it weakens validation and can produce protocol desync. `canAdd()` uses `position < MAX_BODY_LENGTH - size`, rejecting the exact-fit case (off-by-one).
- **Evidence:** `networkmessage.cpp:349-355` computes `remaining = length - (position - INITIAL_BUFFER_POSITION)`; `connection.cpp:240` sets `length` to `size + HEADER_LENGTH` and `getBodyBuffer()` sets `position = HEADER_LENGTH`, so the two bases disagree. `networkmessage.cpp:342-347` uses a strict `<`.
- **Root Cause:** Inbound messages reuse the outbound `position` base of 7 while their body actually starts at index 2 (header-only) and the length includes the header.
- **Recommended Solution:** Normalise `position`/`length` semantics for inbound messages (start at `INITIAL_BUFFER_POSITION` or compute against the actual body start), use `<=` in `canAdd`, and add explicit `canRead(n)` checks before every variable-length field. Add a `overrun` flag (see §7.2).
- **Risk:** Low; will start rejecting packets that currently “work by accident”.
- **Estimated Complexity:** Low.

### [MEDIUM] M-13 — zlib compressor has a thread-bound static reference and can emit an empty “compressed” packet

- **Category:** Networking / latent concurrency / protocol edge case
- **File:** `src/server/network/protocol/protocol.cpp`
- **Function:** `Protocol::compression()`
- **Lines:** 275–314
- **Status:** Confirmed code issues; edge cases require large packets
- **Impact:** `static thread_local auto compress_ptr = ...; static const auto &compress = compress_ptr;` binds a process-wide static reference to the **first** calling thread’s `thread_local` object. Today the function runs only on the ASIO thread, so it is not a live race, but any writer-pool change (recommended in H-02) immediately uses one thread’s zlib state from multiple threads. In addition, `deflate()` returning `Z_OK` when `avail_out` is exhausted is accepted, and the code resets the message before `addBytes`; if the compressed output exceeds `MAX_BODY_LENGTH`, `addBytes` refuses and the packet is sent empty but flagged compressed. A packet nearing 65.5 KB can hit this.
- **Evidence:** `protocol.cpp:280-281` declares the static reference to a `thread_local`; `protocol.cpp:292-304` accepts `Z_OK`, reads `total_out` and resets; `outputmessage`/`networkmessage` reject the copy above `MAX_BODY_LENGTH`.
- **Root Cause:** A `thread_local` was intended but the helper reference made it effectively global, and the deflate success condition does not require `Z_STREAM_END`/free output space.
- **Recommended Solution:** Use `compress_ptr` directly; require `Z_STREAM_END` and sufficient output space (size `avail_out` via `deflateBound`); only `reset()` after successful append; fall back to sending uncompressed when compression does not fit.
- **Risk:** Low.
- **Estimated Complexity:** Low.

### [MEDIUM] M-14 — `NetworkMessage::isOverrun()` is never set

- **Category:** Bug / dead validation
- **Files:** `src/server/network/message/networkmessage.hpp/.cpp`, `protocolgame_socials.cpp`
- **Functions:** `canRead()` failure branches, `isOverrun()`
- **Lines:** `networkmessage.hpp:53-55`, `networkmessage.cpp:63-66`/`107-110`/`323-325`, guards at `protocolgame_socials.cpp:565,573,585,592,599,612,632`
- **Status:** Confirmed
- **Impact:** `NetworkMessageInfo::overrun` is initialised to false and never assigned anywhere in the tree. Reads past the end return `0`/`""` (often logging) but the overrun flag stays false, so callers that check `msg.isOverrun()` to reject truncated packets always continue. A truncated social-system packet can therefore reach DB transactions with zero/default values.
- **Evidence:** `networkmessage.hpp:182` initialises the field; a tree-wide search finds only the getter (`networkmessage.cpp:323-325`) and the guards (`protocolgame_socials.cpp:565,573,585,592,599,612,632`, `protocolgame.cpp:2487`), with no assignment.
- **Root Cause:** The flag was added to the message struct but the read-failure branches were never updated to set it.
- **Recommended Solution:** Set `info.overrun = true` in every `canRead` failure branch **or** replace `isOverrun()` guards with explicit `canRead(n)` checks before each field (preferred). This pairs with M-12.
- **Risk:** Low; may reject previously accepted malformed packets.
- **Estimated Complexity:** Low.

### [MEDIUM] M-15 — Removed creatures still receive `onAttacking`/`executeConditions` in the same tick

- **Category:** Logic / potential unsafe access
- **File:** `src/game/game.cpp`
- **Function:** `Game::checkCreatures()`
- **Lines:** 7106–7133 (monster branch 7109–7121)
- **Status:** Confirmed
- **Impact:** The liveness check occurs before `onThink`. `Monster::onThink` can remove the creature (e.g. outside spawn range, `monster.cpp:1134-1141`). The loop still queues the `onAttacking`/`executeConditions` dispatcher event and keeps the bucket entry for that pass. The queued lambda checks `isAlive()` but not `isRemoved()`; operations on a removed creature can dereference a null tile or stale follow/target pointers. It is a narrow window (next bucket pass) but occurs under normal spawn churn.
- **Evidence:** `game.cpp:7109` tests `isAlive()` before calling `onThink`; `game.cpp:7113-7117` then queues the follow-up task without re-checking, and `game.cpp:7123-7126` keeps the entry.
- **Root Cause:** State is validated once before a virtual call that is allowed to remove the creature; the loop was not written for re-entrant removal.
- **Recommended Solution:** Re-check `isRemoved()`/`isAlive()` after `onThink` before queuing or keeping the entry; the queued lambda should also check `isRemoved()`.
- **Risk:** Low.
- **Estimated Complexity:** Low.

### [MEDIUM] M-16 — Synchronous social-system SQL on the game thread, client-triggerable

- **Category:** Database / performance
- **File:** `src/server/network/protocol/protocolgame_socials.cpp`
- **Functions:** `getSocialEntries()`, `getSocialRelation()`, `saveSocialRelation()`, `hasSocialRoom()`, `refresh`
- **Lines:** 170–174, 179–190, 209–232, 236–241, 252–256, 331–350, 397–425, 646–667
- **Status:** Confirmed
- **Impact:** Each social window/action issues fresh correlated-subquery SELECTs (and writes inside a transaction) on the dispatcher; mutations refresh multiple lists, and the code has per-friend KV reads. A client can repeat these actions at `MAX_PACKETS_PER_SECOND`, injecting heavy SQL into the game loop. At 250 players this is a latency source; at 1,000 it is a DoS lever.
- **Evidence:** `protocolgame_socials.cpp:331-350` builds a correlated subquery per list request; `:397` reads KV per friend; `:646-667` refreshes lists for multiple players after a mutation; all run in the dispatcher packet handler.
- **Root Cause:** The social feature was implemented with direct synchronous SQL inside the protocol handler, without caching or rate limiting.
- **Recommended Solution:** Cache social relations per account in memory with invalidation, use non-correlated queries, batch KV loads, add a per-player cooldown and route writes to the DB worker pool with callbacks. This is a robustness issue even if it is not the primary capacity limit.
- **Risk:** Medium; social UI consistency.
- **Estimated Complexity:** Medium.

### [MEDIUM] M-17 — Config getters perform hash lookups and variant checks in per-packet/per-creature paths

- **Category:** CPU micro-optimisation
- **Files:** `src/config/configmanager.cpp`, call sites in `connection.cpp`, `game.cpp`, `player.cpp`, `protocolgame.cpp`
- **Function:** `ConfigManager::getNumber/getBoolean/getString`
- **Lines:** `configmanager.cpp:540-571`, `connection.cpp:209` (per packet), `game.cpp:9110`/`9168`, `player.cpp:8668-8673`
- **Status:** Confirmed (effect size requires profiling)
- **Impact:** 606 call sites; several are executed per packet (`MAX_PACKETS_PER_SECOND`), per player per second (`VIP_STAY_ONLINE`, `KICK_AFTER_MINUTES`), or per creature (`isImprovedRespawnPosition`, formulas in `Item::getDodgeChance`, etc.). Each call does `contains()` + `at()` (two hash lookups) and `holds_alternative`/`get`. This is cheap in isolation but unnecessary in tight loops.
- **Evidence:** `configmanager.cpp:549-555` performs `contains` then `at` then `holds_alternative` then `get` on the variant map; `connection.cpp:209` calls it once per packet.
- **Root Cause:** Configuration is stored in a general-purpose variant hash map and looked up dynamically even for values that never change at runtime.
- **Recommended Solution:** Load hot values into typed members at config load/reload (or expose `constexpr` indices into a vector); use a plain array indexed by the enum for scalar configs. Keep reload semantics.
- **Risk:** Low; reload must refresh cached values.
- **Estimated Complexity:** Low.

### [MEDIUM] M-18 — Quick-loot black/whitelist accepts an unvalidated count (up to 65,535 entries) and is then linearly scanned per looted item

- **Category:** Networking / input validation / client-controlled CPU
- **Files:** `src/server/network/protocol/protocolgame.cpp`, `src/game/game.cpp`, `src/creatures/players/player.cpp`
- **Functions:** `ProtocolGame::parseQuickLootBlackWhitelist()`, `Game::playerQuickLootBlackWhitelist()`, `Player::isQuickLootListedItem()`
- **Lines:** `protocolgame.cpp:2197-2213`, `game.cpp:6247-6255`, `player.cpp:3406-3413`
- **Status:** Confirmed
- **Impact:** The size is read as a raw `uint16_t` without checking that the packet actually contains that many entries. A tiny packet can declare `0xFFFF` entries; `get<uint16_t>()` then returns 0 for every exhausted read, so the server allocates and stores a 65,535-element vector per player. `isQuickLootListedItem()` then linearly scans this vector for every looted item, making looting arbitrarily expensive for that client and consuming dispatcher CPU. Repeated updates (up to `MAX_PACKETS_PER_SECOND`) churn a 128 KB vector.
- **Evidence:** `auto size = msg.get<uint16_t>(); listedItems.reserve(size); for (int i = 0; i < size; i++) listedItems.push_back(msg.get<uint16_t>());` — no `canRead(size * sizeof(uint16_t))` guard; `player->quickLootListItemIds = itemIds` deep-copies it; `std::ranges::find(quickLootListItemIds, item->getID())` is O(size) per item.
- **Root Cause:** Missing length validation and a linear container for a per-item membership test.
- **Recommended Solution:** Reject the packet unless `msg.canRead(size * sizeof(uint16_t))`; clamp to a sane maximum (e.g. 100); store the IDs in an `unordered_set`/sorted vector for O(1)/O(log n) lookup; enforce a per-player cooldown.
- **Risk:** Low; client list sizes are small.
- **Estimated Complexity:** Low.

---

## 6. Low Priority Findings

### [LOW] L-01 — Status protocol keeps an unbounded per-IP map and builds XML/ostringstream on the dispatcher

- **Category:** Networking / memory / unauthenticated load
- **File:** `src/server/network/protocol/protocolstatus.cpp`
- **Function:** `ProtocolStatus::onRecvFirstMessage()`, `ProtocolStatus::sendStatusString()`
- **Lines:** 27, 30–81, 83–172
- **Status:** Confirmed
- **Impact:** `ipConnectMap[ip] = OTSYS_TIME()` grows forever (one entry per distinct source IP, never pruned). Each unauthenticated status request additionally builds pugixml + an `ostringstream` and iterates all players on the dispatcher. Long-running public servers accumulate memory and allow cheap request amplification.
- **Evidence:** The static `std::map<uint32_t, int64_t> ipConnectMap` (`protocolstatus.cpp:27`) is written at line 30–40 with no erase path; `sendStatusString()` builds the XML/`ostringstream` and iterates `g_game().getPlayers()` inside the dispatcher task.
- **Root Cause:** No eviction/rate limit and no cached status document.
- **Recommended Solution:** Prune the map (LRU/age), cache the XML, rate-limit per IP before dispatch.
- **Risk:** Low.
- **Estimated Complexity:** Low.

### [LOW] L-02 — `Teleport::checkInfinityLoop()` is recursive with no depth bound

- **Category:** Defensive robustness / stack safety
- **File:** `src/game/movement/teleport.cpp`
- **Function:** `Teleport::checkInfinityLoop()`
- **Lines:** 59–72
- **Status:** Investigation; terminates on cycles because the comparison is against the original teleport position, and normal chains are short
- **Impact:** A pathological map with a very long acyclic teleport chain could exhaust the stack. Not observed in shipped content; no crash was reproduced.
- **Evidence:** `checkInfinityLoop(destTile)` recurses into `checkInfinityLoop(g_game().map.getTile(nextDestPos))` (line 69) with no depth counter or visited set.
- **Root Cause:** The loop detector relies on returning to the original position rather than on bounding recursion depth.
- **Recommended Solution:** Convert to an iterative loop with a visited set/limit (e.g. 64).
- **Risk:** Low.
- **Estimated Complexity:** Low.

### Additional minor observations (not individual findings)
These are small improvements with limited practical impact. They are listed for completeness and should not be prioritised over §3–§5.

- `checkCreatureSizes[]` is written but never read (`game.cpp:92`, `7080`, `7140`).
- `OutputMessage` free list (`capacity 2048`) pins up to ~128 MiB after a burst (`outputmessage.cpp:25`); add decay/shrink.
- `NetworkMessage::addString()` copies the whole string even in the ASCII case (`networkmessage.cpp:185-196`); memcpy from `value` directly.
- `LockfreePoolingAllocator` allocates with aligned `new` and releases with unaligned `delete` (`lockfree.hpp:31-39`, `60-75`); currently dormant but incorrect.
- `checkCreatures()` calls `shrink_to_fit()` when the bucket is sparse (`game.cpp:7134-7138`), causing periodic reallocations under heavy spawn churn.
- `OutputMessagePool` autosend adds a fixed 0–10 ms latency to every packet (`outputmessage.cpp:26`); flush latency-critical opcodes immediately.
- Monster `spawnBlock_t::getMonsterType()` sorts a vector on every call (`spawn_monster.cpp:563-587`); cache the selection or cumulative weights.
- `Creature::getStepDuration()` stores into `uint16_t` (`creature.cpp:1499`); extremely slow creatures (very low speed) can wrap the step duration. Use `int32_t` or clamp explicitly.
- Every `NetworkMessage::addByte/add<T>` performs a `try/at()` with source_location logging (`networkmessage.hpp:75-110`, `networkmessage.cpp:252-265`); in release builds the guard can be a plain indexed write after `canAdd`.
- `Items::reload()` rebuilds per-item type data on the dispatcher while Lua/worker threads may hold references; see H-15 for the worker case.
- `Monster::startup()` random-spawn weight spreading is O(blocks²) when `randomMonsterSpawn = true` (`spawn_monster.cpp:301-325`); the shipped config disables it, but the algorithm should be bounded/precomputed if the option is used.

---

## 7. Investigation Required

### 7.1 Confirmed-but-conditional issues needing reproduction
1. **Chain/target spell mutation (H-13).** Confirmed code path, but no shipped script was found that calls `addAttackSpell`/`addDefenseSpell` during `castSpell`. Reproduce with a test monster script; TSan/ASan.
2. **Lazy tile race (H-14).** Confirmed unsynchronised construction; reproduce by spawning many monsters and triggering pathfinding immediately after startup on a map with unmaterialised sectors, with a debug assertion that a tile is published once. Measure how often `cachedTile` is non-null when two workers race.
3. **`toggleSaveAsync` (H-12).** Reproduce with ASan/TSan under loot/movement load while saving every player; verify whether any real save corruption occurs and how severe.
4. **Protocol compression edge case (M-13).** Force a ~65.5 KB single packet (large map description or oversized container payload) and check whether an empty compressed packet is emitted; log `deflate` return and `avail_out`.
5. **ThreadPool id/OOB (H-16).** Send SIGBREAK on Windows (or call `addEvent` from a test external thread) under a debug/instrumented build; log assigned ids and vector size.
6. **`Player` ↔ `ProtocolGame` cycle leak.** If `ProtocolGame::release()` is not executed (dispatcher backlog, expired 30 s task, shutdown), the cycle `Player::client` ↔ `ProtocolGame::player` keeps both objects and their items alive. Verify with a heap profiler after forced disconnects and a deliberately starved dispatcher. If confirmed, move `player` to a `weak_ptr` or make `release()` unconditional on connection destruction.

### 7.2 Dead/incomplete validation paths found during the audit
- `NetworkMessageInfo::overrun` is never set (M-14); all `isOverrun()` guards are inert. Treat truncated-packet handling as unvalidated until fixed.
- `ProtocolStatus`/`ProtocolLogin` are the only protocols that fully defer DB work to the dispatcher; `ProtocolGame` does not (C-02/H-02).
- `Protocol::sendRecvMessageCallback` captures `&msg` (a reference to `Connection::m_msg`) into a dispatcher task (`protocol.cpp:69-79`). Today the reference is safe because the read is not re-armed until `resumeWork()` and the protocol keeps the connection alive, but the lifetime is guaranteed by a different object than the one locked. Mark as a fragility, not a confirmed bug.

### 7.3 Hypotheses checked and **rejected** (do not re-report as bugs)
These were flagged as suspicious during the audit and then disproved by reading the code:

1. **“A* node pool is uninitialised, so `getBestNode()` dereferences garbage.”** False. The `AStarNodes` constructor value-initialises `nodes()`, `nodesTable()`, `calculatedNodes()`, `openNodes()` (`astarnodes.cpp:24-31`); `openNodes[]` is all `false`, `nodes[i].parent` is null, and `getBestNode()` returns `nullptr` when no open node exists. The real A* problems are the disabled budget and the O(n) lookup (H-05), not uninitialised memory.
2. **“`Creature::executeConditions` invalidates `it`/`end` when a DoT removes another condition.”** False. `ConditionList` is `std::list<std::shared_ptr<Condition>>` (`creature.hpp:48`); erasing a different node does not invalidate the current iterator or the end sentinel. The loop is safe for the cited manashield scenario. (The condition list is still worth revisiting for re-entrancy, but there is no confirmed iterator bug.)
3. **“XTEA padding underflow allows reading 65 KiB of stale data.”** False as written. Although `innerLength` underflows for `paddingSize > messageLength`, the subsequent check `innerLength + paddingSize > msgLength` becomes `65536 + messageLength > messageLength`, which is always true, so the function returns `false` before `setLength`. The check is ugly but effective.
4. **“`CombatFunc` mutates the tile creature list while iterating.”** It copies the vector before iterating (`combat.cpp:1584`, `1629`), so Lua mutation during area combat does not invalidate the loop. The problem is the *cost* of the two passes and copies (H-04), not safety.
5. **“`Teleport::checkInfinityLoop` recurses forever on a 2-cycle.”** Any cycle returns to the original teleport position, so the first recursive call detects it. Only pathological long acyclic chains are a concern (L-02).

---

## 8. Performance Optimisation Opportunities

The table below classifies the recommendations by risk and expected area of benefit. “Gameplay unchanged” means the observable game behaviour (damage, movement, visibility, saves) must remain identical unless explicitly stated.

### 8.1 Low-risk optimisations (can be done independently, easiest to validate)

| # | Current implementation | Identified inefficiency | Proposed optimisation | Expected benefit | Risks / notes | Gameplay unchanged? | Benchmark needed? |
|---|---|---|---|---|---|---|---|
| O-1 | `NetworkMessage` zeroes 65.5 KB per object; `writeToOutputBuffer` copies it | Huge memset + copy + 64 KiB heap per packet | Remove `= {}`, append payload directly to `Protocol::outputBuffer`, add a movable/owned message handle. | Removes most per-packet memory traffic; lower CPU and cache pressure. | Medium; depends on M-12/M-14 fixes. | Yes | Yes (packets/s, CPU, memcpy counters) |
| O-2 | `Spectators::find` returns by value and copies `insertAll` results | Vector + shared_ptr copies per hit/effect | Return `Spectators&`/`void` for mutations; add `span` iteration; plumb one snapshot through combat. | Allocator traffic and refcount ops drop sharply. | Low/Medium (80 call sites). | Yes | Yes |
| O-3 | `clearCache()` on every creature tile add/remove | Global cache wipe, no hit rate | Invalidate only entries whose range contains the position; or per-sector generation counters. | Makes the cache useful again; fewer sector scans. | Medium (correctness of stale data). | Yes | Yes |
| O-4 | `getCreatureEvents()` returns `std::list` by value | Heap allocations per think/hit | Return `const&`; filter into a small stack vector only if needed. | Removes 1 allocation per event list copy. | Low. | Yes | No |
| O-5 | `checkCreatures()` schedules per-monster tasks and `shrink_to_fit`s buckets | Task allocation + reallocation churn | Execute monster attack/conditions inline; use a stable bucket capacity/vector swap. | Lower per-tick allocations. | Low (ordering). | Yes | Yes |
| O-6 | `ConditionRegeneration` sends stats every second and rebuilds KV scope | Redundant 0x9E packets, mutex/string churn | Dirty-check stats; cache streak; cache player KV handle. | Less network/memory traffic per player per second. | Low. | Mostly (stats still update on change). | Yes |
| O-7 | `checkCreatureAsKnown` list scan + `std::list::remove` | O(N≤1300) per new creature | Ring buffer/deque + head index with party-aware eviction. | Lower CPU in crowded spawns. | Medium (client visibility). | Yes | Yes |
| O-8 | `spawnBlock_t::getMonsterType()` sorts per call | Vector allocation + sort per spawn check | Prepare cumulative weights at load; pick O(1) (binary search/alias method). | Lower spawn-check CPU. | Low. | Yes | Yes |
| O-9 | `Player::kv()` allocates scopes/strings per call | Allocations + global mutex in autoloot/regen | Cache player-scoped KV; use string_view prefixes. | Lower loot/regen cost. | Low. | Yes | No |
| O-10 | `Database::storeQuery` infinite retry | Hangs critical threads on DB outage | Bounded retry/reconnect without holding the lock. | Availability under DB restarts. | Low. | Yes | No |
| O-11 | `DBInsert::execute` does not reset | Duplicate batches / O(n²) | Reset after flush. | Correctness + memory/time. | Low. | Yes | Yes |
| O-12 | C-06 transaction ordering | Non-atomic saves | Begin → callback → commit/rollback; pin connection. | Data integrity. | Low code, high test. | Yes | No |

### 8.2 Medium-risk optimisations

| # | Current implementation | Identified inefficiency | Proposed optimisation | Expected benefit | Risks / notes | Gameplay unchanged? | Benchmark needed? |
|---|---|---|---|---|---|---|---|
| O-13 | Login/logout save synchronous on dispatcher/ASIO | Hundreds of ms of stalls | DB worker queue + prepared snapshots; batch statements. | Smoother ticks and faster logins. | High (ordering/durability). | Yes | Yes |
| O-14 | 5 spectator searches per hit | Sector scans + vector copies | One snapshot per combat event, passed down the call chain. | Large reduction in combat CPU. | Medium (signature changes, ordering). | Yes | Yes |
| O-15 | `CombatFunc` runs area targeting twice | 2× Lua/`canDoCombat` per cast | Build targets once, apply extensions, then damage. | ~2× area-combat cost reduction. | Medium (extension ordering). | Yes | Yes |
| O-16 | Full A* per step, O(n) open list, dead budget | Monsters burn CPU | Step/cooldown-based invalidation, hash-grid node lookup, real node budget. | Substantial reduction in pathfinding CPU; better multi-core use. | Medium (AI quality). | Slight path differences possible; validate. | Yes |
| O-17 | Tile lookups take 2–3 locks | Contention on worker reads | Lock-free read path once materialised; per-sector lock only for creation. | Lower latency/contention in pathfinding. | Medium (memory reclamation). | Yes | Yes |
| O-18 | Per-monster spell vectors/event lists copied | Memory/allocation churn | Share immutable type data; keep mutable state separate. | Lower memory and spawn cost. | Medium. | Yes | Yes |
| O-19 | `MoveEvents` per-step list copies/map scans | Per-step CPU for every creature | Const refs, global “no scripts” fast path, pre-indexed lookups. | Lower movement cost. | Low/Medium. | Yes | Yes |
| O-20 | Lua per-hit passthroughs | Lua pcall per damage | Per-event “has real handler” flag; move always-on mechanics to C++ where appropriate. | Lower combat CPU. | Low/Medium (must detect handlers correctly). | Yes | Yes |
| O-21 | Social DB queries on dispatcher | Game-loop stalls/DoS | In-memory cache + async writes + cooldown. | Stability under social spam. | Medium. | Yes | Yes |

### 8.3 Architectural optimisations

| # | Proposed change | Justification | Risks |
|---|---|---|---|
| A-1 | **Fix cross-thread ownership before adding parallelism.** Move all authoritative state mutation (and all spectator/target scans) to the dispatcher; workers only compute pure results. | The current races are the primary stability limit; parallelising more state would worsen them. | Medium/high refactor but mostly mechanical; requires TSan and load tests. |
| A-2 | **Dedicated network writer(s) with per-connection ordering**, offloading deflate+XTEA from the reactor. | The reactor is a hard throughput/latency ceiling (H-02). | Must serialise per-connection sequence numbers and message buffers; needs backpressure (H-08). |
| A-3 | **Dedicated database worker pool with bounded queues and batched, transactional persistence.** | Removes DB latency from game ticks and makes save/load scale. | Durability/ordering; snapshot semantics. |
| A-4 | **Per-player outbound buffer sized to the payload/dirty-map deltas** instead of full 65.5 KB messages. | Reduces memory traffic/allocations by design, not by micro-optimisation. | Larger change to the protocol layer; preserve framing/encryption. |
| A-5 | **Snapshot-based spectator queries** (immutable vector or sector-revision validated cache) shared by AI/combat/effects. | Removes repeated scans and the global-cache thrash while staying single-writer. | Memory overhead; must be bounded and invalidated correctly. |
| A-6 | **Move AI target search and follow-path computation to a controlled job system with results applied on the dispatcher.** | Uses cores without touching shared containers. | Requires a clear job/lifetime protocol; avoid job explosion. |

### 8.4 Experimental (benchmark first, do not ship blindly)
- Compression level tuning / threshold-based compression, or hardware-accelerated crypto (AES/AVX) if the client protocol allows.
- Parallel per-player packet encoding with a strict per-connection order (no shared `Protocol` state).
- Spatial index for `knownCreatureSet`/creature IDs per connection.
- Object pools for `Task`, `Condition`, `Monster` and item payloads.
- Reducing `EVENT_CREATURE_THINK_INTERVAL` per monster type (gameplay change; not recommended without data).

---

## 9. Scalability Analysis

### 9.1 What scales with player count (N)

| Subsystem | Cost driver | Why it grows with N | Type |
|---|---|---|---|
| Login | ~25 DB reads (24 `storeQuery` + 1 `executeQuery`) + account queries + Argon2, plus map description and hundreds of packet writes | One blocking login per player; concentrated login storms hit the same two threads | CPU + DB + network latency |
| Logout/global save | ~22 DB statements per player (20 `executeQuery` + 2 `storeQuery`); map/guild saves | Linear in N, synchronous on the dispatcher | DB + CPU |
| `Game::checkImbuementsAndSereneStatus` | All players, per second, inventory scan + KV/imbuement work; monks do 8 tile lookups | O(N) dispatcher work per second | CPU |
| `ConditionRegeneration` | Stats packet + KV per affected player per second | O(players with food/regen conditions) packets + locks | CPU + network |
| `Game::checkLight` | Sends time/world light to all players | O(N) every 10 s (small but fixed) | Network |
| VIP notifications | All online players on login/logout/training | O(N) per event | CPU (small) |
| Client visibility/known creatures | Per-player set/packet fan-out | O(viewers) per event; O(N) in crowded areas | CPU + network |
| Party/guild/social windows | Social SQL + player scans | Client-triggerable, dispatcher-bound | DB + CPU |

### 9.2 What scales with monster/creature count (M)

| Subsystem | Cost driver | Why it grows with M | Type |
|---|---|---|---|
| Creature think loop | Every creature once per second; per-monster dispatcher tasks; Lua onThink for monsters with scripts | O(M) tasks and Lua calls per second | CPU + allocations |
| Pathfinding | Full A* per moving/chasing creature per step | O(active movers × path cost); O(n²) inner loop | CPU (workers) + lock contention |
| Spawn checks | Spectator scan per missing block with a short re-arm | O(missing blocks) per check, potentially every second | CPU |
| Spectator scans | Combat/effects/AI lookups over sector lists | O(events × creatures in viewport); cache invalidated by movement | CPU + allocations |
| Movement broadcasts | `Map::moveCreature` spectators, stack positions, packets | O(viewers × things on tile) | CPU + network |
| `MapSector` lists | Linear insert/find/erase | O(creatures per sector) per move | CPU |

### 9.3 Why 200–250 may be the observed knee (structural reasoning, not a measurement)
- **Single-thread ceilings.** The dispatcher must finish all due work before the next tick. Its per-second workload is roughly `Σ creature thinks + Σ path results + Σ combat/visibility events + Σ packet serialisation`. At 250 players and a normal monster population, the measured (not assumed) dispatcher utilisation is the first thing to check. Once a tick overruns its budget, latency compounds: walk events queue, scheduled events expire (`Task` drops work after `expiresAfterMs`), and client-visible lag appears.
- **Reactor stalls.** Any login (Argon2 + DB) or large compressed packet blocks all sockets on the ASIO thread. At 250 players, a few simultaneous logins/map refreshes can produce visible freezes for everyone; at 1,000 the probability of overlap grows roughly quadratically with login rate.
- **Memory bandwidth.** The 64 KB-per-packet pattern means packet rate (not just payload) drives cost. `sendPing` alone is one message per player per second; add stats (regen), light, movement and combat. The bandwidth term grows linearly with N and can dominate before CPU 100% is reached.
- **Cache/allocator pressure.** Full spectator-cache clears on every step, per-hit vector copies and per-tick task allocations create a high churn rate that gets worse with M and with combat density.
- **DB serialisation.** With a pool of 4 and synchronous calls from two critical threads, a slow query (or the infinite retry) converts a DB hiccup into a game freeze.
- **Races.** As concurrency (moving creatures, logins) increases, the unsynchronised structures are hit more often. This is consistent with “works at 200, unstable/crashes at higher load” reports.

### 9.4 Expected effect at 500/1,000+ (qualitative)
- Fixing the races and the 64 KB packet pattern should improve stability and reduce baseline CPU per player; it does **not** by itself prove a player count.
- Moving persistence off the critical threads removes login/save spikes, which are the most likely cause of intermittent freezes at current populations.
- Reducing per-hit spectator work and per-step pathfinding is necessary to keep the dispatcher from saturating as combat density rises.
- Beyond a few hundred players, a single dispatcher thread will remain the fundamental limit regardless of micro-optimisations. The architectural path to 1,000+ is to shrink dispatcher work (snapshots, batching, fewer per-creature tasks) and, eventually, to introduce safe sharding/parallel game logic. That is a major project and should only be attempted after the correctness/serialisation issues are resolved and profiling shows the dispatcher is the bottleneck.

---

## 10. Multithreading and Scheduler Analysis

### 10.1 Current model
- **ASIO thread (main):** `ServiceManager::run()` → `io_service.run()` (`server.cpp:37-46`). All accepts, reads, writes, timers and signal handling; runs `Connection::parsePacket`/`parseHeader`; performs inbound XTEA; performs outbound deflate+XTEA in `Connection::internalWorker`; runs `ProtocolGame::onRecvFirstMessage` (RSA, DB ban/auth, Argon2).
- **Dispatcher thread:** a permanent `detach_task` on the same `BS::thread_pool` (`dispatcher.cpp:30-46`). Merges per-thread task lists, executes serial/walk/parallel groups and scheduled/cycle tasks.
- **Workers:** `hardware_concurrency()` total (min 4) minus the dispatcher; execute `WalkParallel`/`GenericParallel` batches, A*, `DatabaseTasks`, async save, webhooks.
- **Task groups:** `Walk`, `WalkParallel`, `Serial`, `GenericParallel` (`dispatcher.hpp:27-34`). `executeParallelEvents` uses `asyncWait` and partitions work across the pool (`dispatcher.cpp:68-120`); recursion is prevented by `asyncWaitDisabled` (executes inline on the dispatcher when nested).
- **Scheduled tasks:** a `btree_multiset` ordered by time plus a thread-safe `parallel_flat_hash_map` of ids (`dispatcher.hpp:241-242`). `stopEvent` cancels by id; `Task::execute` skips canceled/expired tasks.

### 10.2 Positive properties
- Task batching/merge reduces per-task mutex traffic; per-thread vectors pre-reserve 2,000 entries.
- `scheduledTasksRef` is a thread-safe map; cycle tasks are re-inserted without reallocating a new `Task` (`dispatcher.cpp:146-148`).
- `DispatcherContext` is `thread_local`, so Lua/creature code can detect async context.
- The reactor uses `weak_ptr` timers and `shared_from_this` guards; connection reads are one-packet-in-flight, which is good backpressure for input.

### 10.3 Problems (cross-reference)
1. **Cross-thread state mutation** (C-03, C-04, H-14, H-15) — the scheduler assumes the dispatcher is the only mutator, but several subsystems violate that.
2. **Lost wake-up / latency in the idle path** (`dispatcher.cpp:34-43`): `hasPendingTasks` is an atomic bool set by `notify()` only if it was false; the main loop checks it *after* executing events and then waits on a condition variable without a predicate. If a producer sets a task and calls `notify_one()` between the `hasPendingTasks` check and `wait_for`, the notification can be lost; the loop then sleeps until `timeUntilNextScheduledTask()` (which can be `milliseconds::max()` if no scheduled task exists). Today the server always has a 100 ms creature-check cycle event, so the practical worst case is ~100 ms of added latency, but it is still a correctness bug and needless jitter. Fix: use a predicate wait (`wait_for(lock, delay, [&]{ return hasPendingTasks.load(); })`) and set `hasPendingTasks` unconditionally before notifying, or have `notify()` lock the same mutex as the waiter.
3. **`ThreadPool::getThreadId()` race/OOB** (H-16).
4. **One dispatcher thread** — by design; the ceiling analysis in §9 applies.
5. **`getThreadTask()` uses thread-local indices into a fixed vector**; any new external thread that calls `addEvent` (signal, webhook, future integrations) must be handled, not indexed.
6. **`stopEvent()`/`Task::cancel()`** writes `func = nullptr` from the calling thread while the dispatcher may be executing/copying the same `std::function`. All observed callers are on the dispatcher or during shutdown, so this is currently ordered by usage, but it is fragile; make cancellation atomic (e.g. `std::atomic<bool>` checked in `execute`) and erase rather than mutate when possible.
7. **Parallel event partitioning** uses `generatePartition` with `threadPool.get_thread_count()` even though the dispatcher occupies one worker; this over-partitions by one and can cause the caller to execute a share inline. Mostly harmless, but it can make `executeParallelEvents` run work on the dispatcher when the pool is saturated.
8. **`asyncWaitDisabled` is a plain bool**, used only on the dispatcher (via `asyncWait` call chain) — verify no worker can call `asyncWait` concurrently; if it can, it is a race.

### 10.4 Recommendations
- Establish and enforce a rule: **only the dispatcher mutates gameplay state**; workers return values. Add debug assertions (`assert(!g_dispatcher().context().isAsync())`) in mutators such as `MapSector::addCreature`, `Player::setParty`, `Creature::startAutoWalk`, `Monster::updateTargetList` (when it mutates).
- Replace thread-local `threads[id]` with a map keyed by `std::thread::id` or ensure the vector is sized and ids are allocated correctly; handle external threads explicitly.
- Fix the condition-variable predicate.
- Add per-group metrics: queue depth, tasks/s, p50/p99 execution time, expired-task count, partition count. This is required to know whether adding worker parallelism helps or just adds contention.
- Do not add threads until the state ownership is fixed and profiling shows a CPU-bound dispatcher with independent work.

---

## 11. Memory Management Analysis

### 11.1 Ownership model
The code uses `std::shared_ptr` pervasively for `Creature`, `Player`, `Item`, `Tile`, `Container`, `Condition`, `Party`, `Guild`, `Protocol` and tasks. Raw pointers appear mostly as non-owning references (`this`, `Combat*` captured into lambdas) and in a few unsafe places (C-09, H-13, M-09). The audit found no `malloc/free` or `new[]/delete[]` mismatches; the only raw `new` in game code is `WaitingList`'s `new WaitListInfo`, immediately owned by a `unique_ptr` (`waitlist.cpp:34-35`). `Thing`/`Cylinder` parent relationships use `weak_ptr`, which is good.

### 11.2 Confirmed leaks / cycles
| Item | Evidence | Impact |
|---|---|---|
| `Player` ↔ `Party` strong cycle | `player.hpp:1929`, `party.hpp:117` | Party kept alive; self-destruction UAF (C-05) |
| `Chat::partyChannels` strong party keys | `chat.hpp:132`, `chat.cpp:447-456` | Every party that opens chat leaks permanently (M-10) |
| Lua weak userdata strong refs | `lua_functions_loader.cpp:290-326`, `251-257` | `Condition`/`NetworkMessage` control blocks/references leak (M-09) |
| `Player::client` ↔ `ProtocolGame::player` cycle | `protocolgame.cpp:662-664`, `873`, `player.hpp` client member | Leak if `release()` event is dropped/expired (§7.1) |
| `ProtocolStatus::ipConnectMap` | `protocolstatus.cpp:27` | Unbounded per-IP growth (L-01) |
| `DBInsert::values` not reset | `database.cpp:590-637` | Unbounded growth + duplicate rows (C-08) |
| Lua `/reload scripts` event table | `luascript.cpp:84-132` | Closures/strings from previous generation leak (reported by the Lua audit) |

### 11.3 Allocation churn / peak memory
- **65.5 KB `NetworkMessage`/`OutputMessage`** — the dominant per-packet allocation (H-01). The free list retains up to 2,048 objects (~128 MiB) after bursts.
- **Per-tick tasks** (`shared_ptr<Task>`, `std::string` context, btree/hash nodes) for creature checks and walk events (H-06).
- **Per-hit vectors** in spectator searches and `CombatFunc` (H-04).
- **Per-monster copies** of spell vectors and per-event list nodes (M-06).
- **KV scopes/strings** per call (M-05).
- **Containers:** `TileItemVector`/`CreatureVector` are `std::vector<shared_ptr<...>>`; `Container` uses a deque; `Player` has many maps/arrays. No obvious pathological container choice in the hottest per-object structures, but a `shared_ptr` per tile/creature/item makes every container copy an atomic refcount storm.
- **Map memory:** lazy `Tile` objects plus per-tile `std::pair<shared_ptr<Tile>, shared_ptr<BasicTile>>` in each `Floor` (`mapsector.hpp:60`), 1,024 pairs per sector per floor (SECTOR_SIZE 32), 16 floors (`MAP_MAX_LAYERS`). The map dominates steady-state RAM; the audit did not measure a specific map’s footprint (see §13) and did not find an unnecessary full-map copy on the hot path. The map save serialises houses and KV, not all tiles, on each global save (`iomapserialize.cpp:75-114`).

### 11.4 Fragmentation and allocator concerns
- The 64 KiB object size defeats small-object caches and causes high fragmentation/peak RSS; using dynamic/pooled payload buffers would materially reduce RSS and fragmentation.
- `LockfreePoolingAllocator` frees with unaligned `operator delete` after aligned allocation; harmless on most platforms but incorrect and a latent ASan issue (see §6, Additional minor observations).
- `checkCreatureLists` uses `weak_ptr` and `shrink_to_fit`; frequent grow/shrink can fragment. Prefer stable capacity or a compacting swap with a reusable spare vector.
- No evidence of a leak in `Item`/`Tile` parent relationships (the audit checked the common cycles); the remaining leak risks are the table above.

---

## 12. Network and Database Analysis

### 12.1 Network path summary
- **Input:** socket read (ASIO) → 2-byte header → body read → `Connection::parsePacket` → (encrypted) `Protocol::onRecvMessage` → XTEA decrypt + checksum → dispatcher task → `ProtocolGame::parsePacket` → game call → response via `writeToOutputBuffer` → per-protocol output buffer → `OutputMessagePool::sendAll` every 10 ms → `Connection::send` → posted `internalWorker` on ASIO → deflate + XTEA + async_write.
- **Backpressure:** one packet in flight per connection (read is not re-armed until the dispatcher calls `resumeWork()`), which protects the game thread from input floods but ties read throughput to dispatcher latency. Outbound has no backpressure (H-08).
- **Encryption/compression:** XTEA with per-message control-sum rebuild; deflate level from `COMPRESSION_LEVEL`, applied only when `checksumMethod == SEQUENCE` (modern clients) and message ≥128 bytes (`protocol.cpp:32`, `275-314`).
- **Serialization:** `NetworkMessage` uses fixed 65.5 KB buffers; strings are converted Latin-1/UTF-8 with a fast ASCII path but an unconditional copy (`networkmessage.cpp:163-232`).
- **Broadcast fan-out:** spectator searches per event (H-04); `sendAll` iterates all buffered protocols each 10 ms (`outputmessage.cpp:38-50`) — cheap in itself, but each protocol may have a full 65 KB buffer allocated.

**Network recommendations:** H-01, H-02, H-04, H-08, M-07, M-12/M-13/M-14, plus consider immediate flush for movement/health packets and a per-connection byte-rate limiter.

### 12.2 Database path summary
- **Pool:** `MYSQL_POOL_SIZE` connections (1–32, default config dependent), each with its own mutex, chosen by atomic round-robin (`database.cpp:201-222`). Blocking acquisition: a thread waits on the selected connection even if another is free. Transactions pin a connection per thread (`thread_local tls_pinnedConnection`).
- **Threads issuing queries:** ASIO (game-login first packet), dispatcher (login load/save, social, houses, market, ban), pool workers (`DatabaseTasks`, async save).
- **Statement style:** string-built SQL everywhere (issue/values escaped via `mysql_real_escape_string`); no prepared statements. The audit did not find an exploitable injection (names/strings are escaped), but prepared statements would reduce parsing/escaping overhead and risk.
- **Transaction correctness:** C-06 and C-08 are the serious issues. The pool round-robin means even a corrected `executeWithinTransaction` must pin its connection for the whole callback.
- **Query patterns:** roughly two dozen loads/saves per player; N+1 patterns in KV (the wheel load loops over `modsBasicPosition`/supreme positions and performs one KV get per entry — dozens of single-row lookups per login when values are not cached; misses are not negatively cached), social lists, and house rent (full load + save per owned house). Some market statistics/count queries should be reviewed for a missing `world_id` filter (flagged by the database deep-dive; verify with `EXPLAIN`).
- **Timeouts/retries:** `storeQuery` retries forever (H-10); `executeQuery` retries 10 times with 1 s sleeps; both can hold a connection during sleep.
- **Save model:** `toggleSaveAsync=false` by default (synchronous global save on the dispatcher); enabling it without fixing H-12 creates races.

**DB recommendations:** C-06/C-07/C-08, H-03/H-10, M-16, plus prepared statements, KV negative caching, and per-world indexes. Benchmark query counts and p99 latency per operation (login, logout, global save, market, social) rather than guessing.

---

## 13. Benchmarking and Testing Plan

### 13.1 Metrics to collect (no values are assumed here)
**Game loop / scheduler**
- Dispatcher tick duration: p50, p95, p99, max; number of overruns per minute.
- Per-task-group queue depth and tasks/second (`Walk`, `WalkParallel`, `Serial`, `GenericParallel`).
- Expired-task count (destructor/execute drops) and scheduled-task count.
- Time spent in Lua vs C++ vs packet serialisation per tick (sampling profiler + scope timers).

**CPU / threads**
- Per-thread CPU utilisation (ASIO, dispatcher, each pool worker), context switches, run-queue length.
- Mutex contention (lock wait time and count) on: `MapSector::floors_mutex`, `Floor::shared_mutex`, `Connection::connectionLock`, `KVStore::mutex`, DB connection mutexes, dispatcher `ThreadTask::mutex`.
- Pathfinding: searches/s, nodes expanded/search, average/max search duration, cache hit rate.

**Memory**
- RSS, committed bytes, allocation rate (bytes/s, allocs/s), peak live `OutputMessage`/`NetworkMessage` count, free-list size, fragmentation (heap profiling).
- Per-player and per-monster average memory; map memory after load.
- Leak growth over 24 h with a login/logout/party/battle cycle.

**Network**
- Packets/s in/out, bytes/s in/out, average/peak packet size, compression ratio, XTEA/deflate time per packet, queue depth per connection, write timeouts, dropped/closed connections.
- Socket read latency p99 (time from readable to handler) and dispatcher hand-off latency.

**Database**
- Queries/s by category, p50/p95/p99 query latency, connection pool wait time, active/blocked connections, retry counts, transaction failures.
- Login/load duration, logout/save duration, global save duration, per-statement count.

**Gameplay load**
- Players online, active monsters, moving monsters, combat events/s, damage instances/s, Lua calls/s, spectator searches/s.

### 13.2 Tools
- **CPU:** Linux `perf`/`hotspot`, `gprof`-style sampling, Visual Studio profiler / Superluminal / VTune on Windows; Tracy or Optick instrumentation for frame/tick timelines.
- **Memory:** ASan/LSan, Valgrind Massif/Heaptrack, Windows Application Verifier/UMDH, `jemalloc`/`mimalloc` stats if adopted.
- **Threads:** TSan (essential before/after race fixes), Helgrind, ETW/WPA on Windows, `perf lock`.
- **DB:** MySQL/MariaDB slow query log, `performance_schema`, proxy logging with timing, `EXPLAIN` for hot queries.
- **Network:** `tcpdump`/Wireshark for packet sizes, `ss`/netstat counters, a synthetic client harness (OTClient headless or a protocol bot) to scale connections and measure latency.
- **Load/stress:** scripted bots for login/logout churn, walking, combat, loot, market/social spam, party/guild operations; ramp to 250/500/1,000 with fixed hardware and map.
- **Soak:** 24–72 h run with periodic saves, reloads, DB restarts, and forced disconnects to catch leaks/races.

### 13.3 Test scenarios (each should be run before and after a fix)
1. **Login storm:** 50–200 simultaneous logins (valid/invalid passwords, banned IPs) while 250 players are online; measure reactor stalls and dispatcher tick.
2. **Global save:** time `saveAll()` at 250/500 players; verify no lost items and measure tick impact.
3. **Combat density:** N players in a crowded respawn with area runes/DoTs; measure searches/s, Lua calls/s, tick p99, CPU by thread.
4. **Monster movement:** large pack chasing moving players; measure A* searches/s, nodes/search, worker CPU, lock contention.
5. **Loot/autoloot:** mass looting with full containers; measure KV/lock/alloc cost.
6. **Party lifecycle:** create/invite/join/leave/disband/logout/death solo and multi-member, with ASan; specifically test C-05.
7. **Reload:** `/reload scripts`, SIGHUP, item reload during combat/pathfinding; ASan/TSan (H-14/H-15/C-09).
8. **DB failure:** stop/restart MySQL during login/save; verify bounded retry and recovery (H-10).
9. **Stalled client:** stop reading on one connection while broadcasting; verify the queue cap and memory (H-08).
10. **Protocol fuzzing:** malformed packets, truncated fields, out-of-range enum values (C-01, M-12/M-14), SIEGE/Store Inbox flows.

### 13.4 Success criteria (qualitative until measured)
- No ASan/TSan reports in the scenarios above.
- Dispatcher p99 tick below the intended budget at target player count, with no expired tasks.
- Stable RSS over 24 h; no unbounded map/queue growth.
- p99 login and save latency bounded and independent of other players.
- Zero item-loss/duplication in save/reload tests.

---

## 14. Implementation Roadmap

The order below prioritises correctness and stability first, then cheap performance wins, then architectural work. Each step should be independently testable and benchmarked.

### Phase 0 — Safety net (days)
1. Add a deterministic load-test harness and enable ASan/TSan builds in CI (or at least on a staging branch).
2. Add scope timers/metrics for dispatcher tick, per-group task time, login, save, pathfinding, spectator search, packet encode/decode, DB queries.
3. Establish a baseline at 250 players (and synthetic 500/1,000) before changing anything.

### Phase 1 — Critical correctness (1–2 weeks)
1. **C-01** Store Inbox crash (one-line validation) — immediate.
2. **C-06/C-08** transaction ordering and `DBInsert` reset — data integrity.
3. **C-07** partial-load/full-save guard — data integrity.
4. **C-02** move login name/ban checks to the dispatcher; stop ASIO access to player maps.
5. **C-05** add party self-keepalive (immediate), then redesign ownership; remove chat map strong refs (M-10).
6. **H-16** thread id bounds/race; fix the scheduler predicate wait.

### Phase 2 — Race elimination (2–6 weeks)
1. **C-03/C-04** move spectator/target scans and async-task state to the dispatcher (or snapshot). This is the largest stability item; do it with TSan.
2. **H-14** atomic lazy tile creation; **H-15** coordinate item reload with workers.
3. **H-12** snapshot-based async save or keep async off.
4. **C-09/H-13** remove raw/dangling captures and container mutation during iteration.
5. Re-run all stress scenarios; require zero TSan findings.

### Phase 3 — High-yield performance (2–4 weeks, can overlap Phase 2 where safe)
1. **H-01** remove 65 KB zero/copies; direct append; smaller/pooled buffers.
2. **H-04** one spectator snapshot per combat event; per-sector invalidation (O-3).
3. **H-05** A*: real budget, cheap node lookup, less frequent invalidation.
4. **H-06/H-07** remove per-creature task churn, fix spawn check order, cache spawn type selection.
5. **M-04/M-05/M-07/M-08/M-17** per-player/per-step micro-cost reductions.
6. Re-benchmark; publish tick/latency/memory deltas.

### Phase 4 — Architectural scaling (weeks–months)
1. **H-02** offload authentication, precompute XTEA tables, then a writer pool with per-connection ordering.
2. **H-03** DB worker pool with bounded queues, batched transactions, prepared statements, login snapshots.
3. **A-4/A-5** payload-sized buffers and snapshot-based spectator service.
4. Only then evaluate sharding/parallel game logic, with hard evidence that the dispatcher is still the bottleneck.

### Phase 5 — Hardening
- Fuzz the protocol, add per-IP rate limits before authentication, cap output queues, add a “maintenance mode” that drains safely.
- Add soak tests/leak checks to CI, and document operational knobs (`MYSQL_POOL_SIZE`, `toggleSaveAsync`, `MAX_PACKETS_PER_SECOND`).

---

## 15. Audit Coverage

| Area | Files | Depth | Notes |
|---|---|---|---|
| Server/network core | `server.cpp`, `connection.cpp/.hpp`, `networkmessage.*`, `outputmessage.*`, `protocol.*`, `protocolgame.*`, `protocollogin.*`, `protocolstatus.*`, `protocolgame_socials.cpp`, `webhook.*` | Full read; call graphs traced | Thread ownership, buffer sizes, auth path, output queue, protocol framing |
| Scheduling | `dispatcher.*`, `task.*`, `save_manager.*`, `thread_pool.*` | Full read | Idle/wakeup, groups, tasks, save paths |
| Game core | `game.cpp` (major/hot-path sections), `game.hpp`, `movement/*`, `worlds/*`, `zones/*` | Hot-path focused; major sections fully read | Creature checks, combat, movement, login/logout, save, map |
| Creatures | `creature.cpp/.hpp`, `monsters/*`, `npcs/*`, `players/*` (incl. wheel, party, vip, daily, achievements, imbuements), `combat/*`, `interactions/chat` | Hot paths fully read; remaining members sampled | Think loop, AI, pathfinding invocation, conditions, combat, Lua dispatch, ownership |
| Map/items | `map/*`, `items/*` | Full for map/spectators/tile/item/container/decay/weapons | Cache, sectors, A*, houses, containers, attributes |
| Database | `database/*`, all `io/*` persistence, `account/*` | Full read of DB core + call counting in IO | Pool, transactions, batching, load/save, KV |
| Lua | `lua/**` | Full for script interface/environment/callbacks/movement/modules/hot bindings; sampled for remaining bindings | Stack/env, weak userdata, per-event overhead, reload |
| KV | `kv/*` | Full | LRU, mutex, SQL fallback, scope allocation |
| Config/security | `config/*`, `security/argon.*`, `rsa.*` | Entry points + getter costs | Config lookup cost, password hashing placement |
| Build | `CMakeLists.txt`, `src/CMakeLists.txt`, `cmake/modules/BaseConfig.cmake` | Read relevant flags | `-mno-avx/-mno-sse4`, LTO, DEBUG_LOG/metrics defaults |
| Datapack hooks | `data/events/events.xml`, `data/scripts/.../login.lua`, `party_protection.lua`, `data/modules/modules.xml`, `data/libs/...` | Targeted | Confirmed which Lua hooks fire per hit/step/module |

**Not covered in depth:** generated protobuf code, third-party libraries, the many Lua binding methods (sampled for stack/ownership patterns rather than read exhaustively), bank/modal-window internals, raid scheduling details, and the full datapack. No source was modified.

**Method:** project-wide grep/navigation, full reads of the files above, call-graph tracing from Lua/datapack hooks into C++, constant/branch verification (e.g. `EVENT_CREATURECOUNT=10`, `EVENT_CREATURE_THINK_INTERVAL=1000`, `MAX_KNOWN_CREATURES=1300`, `NETWORKMESSAGE_MAXSIZE=65500`), and cross-checking every high-priority claim against the exact lines. Suspected issues that did not survive verification were removed and recorded in §7.3.

---

## 16. Final Conclusions

1. **The 200–250-player ceiling is not caused by one bad function.** It is the combined result of a single dispatcher thread with expensive per-creature/per-hit/per-packet work, a single reactor thread that also performs compression/encryption and pre-auth SQL/Argon2, a 65.5 KB-per-message memory pattern, synchronous persistence on both critical threads, and unsynchronised cross-thread state that makes higher concurrency unsafe.

2. **The most urgent work is correctness, not micro-optimisation.** The remote Store Inbox crash, the broken transaction wrapper, the partial-load/full-save data loss, the `DBInsert` duplication, and the party/async/spectator data races can produce crashes or permanent data loss. Fixing them is a prerequisite for any capacity work.

3. **The highest-yield safe performance changes** are:
   - eliminating the 65.5 KB zero/copy per packet (H-01),
   - one spectator snapshot per combat event and non-global cache invalidation (H-04),
   - reducing per-step pathfinding and fixing the A* budget/lookup (H-05),
   - removing per-creature task churn and event-list copies (H-06),
   - moving login/save DB work off the critical threads (H-03),
   - fixing spawn-check ordering and per-block sort (H-07).

4. **Adding threads indiscriminately will not help and may make things worse** until state ownership is fixed. The recommended path is: fix races → reduce per-event work → offload I/O/persistence → snapshot/shard only if profiling proves the dispatcher is still saturated.

5. **No numeric capacity claim can be made from static analysis alone.** The document deliberately avoids “this will support X players.” The next step is to implement Phase 0 (metrics + baseline) and the Phase 1 correctness fixes, then measure dispatcher tick p99, CPU per thread, memory traffic per packet, spectator searches/s and DB latency at 250/500/1,000 players. Those measurements will show which of the identified bottlenecks actually dominates on the target hardware and map.

6. **Accuracy note.** Several initially suspicious items were disproved and are documented in §7.3 (A* node initialisation, condition-list iterator invalidation, XTEA padding underflow, etc.). They are not presented as bugs. This audit should be treated as a prioritised engineering map, with every confirmed finding traceable to the cited lines and every unconfirmed one explicitly marked.

---

*End of document.*
