
#include "hcr2/PlayerInfo.h"

#include "hcr2/DataManager.h"
#include "hcr2/Economy.h"
#include "hcr2/GameData.h"
#include "hcr2/Managers.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace hcr2 {

namespace {

int32_t currentUnixTimestamp() noexcept {
    return static_cast<int32_t>(std::time(nullptr));
}

int32_t truncF32ToI32(float v) noexcept {
    return static_cast<int32_t>(std::trunc(v));
}

std::string generateUuidV4() {
    static std::mt19937_64 rng(std::random_device{}());
    uint8_t b[16];
    for (int i = 0; i < 16; i += 8) {
        uint64_t r = rng();
        for (int j = 0; j < 8; ++j) {
            b[i + j] = static_cast<uint8_t>((r >> (j * 8)) & 0xFFu);
        }
    }
    b[6] = static_cast<uint8_t>((b[6] & 0x0Fu) | 0x40u);
    b[8] = static_cast<uint8_t>((b[8] & 0x3Fu) | 0x80u);
    char buf[37];
    std::snprintf(buf, sizeof(buf),
                  "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
                  b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
                  b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
    return std::string(buf);
}

bool readEncryptedGameStatus(const std::string& path, std::shared_ptr<::GameStatus>& outStatus) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        return false;
    }
    const std::streamsize sz = ifs.tellg();
    if (sz <= 0) {
        return false;
    }
    std::string buf(static_cast<size_t>(sz), '\0');
    ifs.seekg(0, std::ios::beg);
    if (!ifs.read(buf.data(), sz)) {
        return false;
    }
    DataManager::xorBuffer(buf.data(), buf.size());
    auto gs = std::make_shared<::GameStatus>();
    if (!gs->ParseFromArray(buf.data(), static_cast<int>(buf.size()))) {
        return false;
    }
    outStatus = std::move(gs);
    return true;
}

bool writeEncryptedGameStatusAtomic(const std::string& path, const ::GameStatus& gs) {
    std::string serialized;
    if (!gs.SerializeToString(&serialized)) {
        return false;
    }
    DataManager::xorBuffer(serialized.data(), serialized.size());

    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path target(path);
    if (target.has_parent_path()) {
        fs::create_directories(target.parent_path(), ec);
    }
    const fs::path tmpPath = target.string() + ".tmp";
    {
        std::ofstream ofs(tmpPath, std::ios::binary | std::ios::trunc);
        if (!ofs.is_open()) {
            return false;
        }
        ofs.write(serialized.data(), static_cast<std::streamsize>(serialized.size()));
        ofs.flush();
        if (!ofs.good()) {
            return false;
        }
    }
    fs::rename(tmpPath, target, ec);
    if (ec) {
        // Fallback for filesystems where rename does not overwrite existing target
        std::error_code rmEc;
        fs::remove(target, rmEc);
        ec.clear();
        fs::rename(tmpPath, target, ec);
        if (ec) {
            return false;
        }
    }
    return true;
}

const std::string kEmptyString;

} // namespace

// ============================================================================
// Cross-class hooks declared extern in VehicleManager.cpp & WorldManager.cpp
// ============================================================================
namespace detail {

bool playerInfoAllVehiclesUnlocked() {
    return PlayerInfo::getInstance().allVehiclesUnlocked();
}

void playerInfoVehicleUnlocked(const std::string& vehicleId) {
    PlayerInfo::getInstance().vehicleUnlocked(vehicleId);
}

int32_t playerInfoGetStarsForLevel(const std::string& levelId) {
    return PlayerInfo::getInstance().getStarsForLevel(levelId);
}

} // namespace detail

// ============================================================================
// SECTION 1: Singleton, Constructor, Destructor, changed
// ============================================================================

PlayerInfo& PlayerInfo::getInstance() {
    static PlayerInfo instance;
    return instance;
}

PlayerInfo::PlayerInfo()
    : selectedCar(0),
      selectedGameMode(1),
      startupCount(0),
      flag14(false),
      adFree(false),
      facebookLikeRewarded(false),
      facebookLoginRewarded(false),
      videoAdsEnabled(1),
      everyplayEnabled(1),
      autoSignInGameServices(false),
      flag21(true),
      flag22(true),
      debugModeEnabled(false),
      flag24(false),
      flag25(false),
      previousNumberOfFriends(0),
      lastSyncTimestamp(0),
      language(0) {}

PlayerInfo::~PlayerInfo() {
    if (!m_readOnly && m_gameStatus) {
        save();
    }
}

void PlayerInfo::setStorageDirectory(const std::string& dir) {
    m_storageDir = dir;
    m_readOnly = false;
}

void PlayerInfo::changed() {
    if (onChanged.empty()) {
        return;
    }
    auto handlers = onChanged;
    for (const auto& fn : handlers) {
        if (fn) {
            fn(this);
        }
    }
}

// ============================================================================
// SECTION 2: Simple Protobuf Getters, Setters & Currency/XP
// ============================================================================

bool PlayerInfo::isWorldEnabled() const noexcept {
    return true;
}

const std::string& PlayerInfo::getPlayerName() const {
    return m_gameStatus ? m_gameStatus->playername() : kEmptyString;
}

void PlayerInfo::setPlayerName(const std::string& name) {
    if (!m_gameStatus) return;
    m_gameStatus->set_playername(name);
    changed();
}

const std::string& PlayerInfo::getPlayerId() const {
    return m_gameStatus ? m_gameStatus->playerid() : kEmptyString;
}

void PlayerInfo::setPlayerId(const std::string& id) {
    if (!m_gameStatus) return;
    m_gameStatus->set_playerid(id);
    changed();
}

const std::string& PlayerInfo::getPlayerFlag() const {
    return m_gameStatus ? m_gameStatus->flag() : kEmptyString;
}

void PlayerInfo::setPlayerFlag(const std::string& flag) {
    if (!m_gameStatus) return;
    m_gameStatus->set_flag(flag);
    changed();
}

float PlayerInfo::getLastRaceTimestamp() const {
    return m_gameStatus ? m_gameStatus->lastracetimestamp() : 0.0f;
}

void PlayerInfo::setLastRaceTimestamp(float ts) {
    if (!m_gameStatus) return;
    m_gameStatus->set_lastracetimestamp(ts);
    changed();
}

float PlayerInfo::getWcRank() const {
    return m_gameStatus ? m_gameStatus->wcrank() : 0.0f;
}

void PlayerInfo::setWcRank(float rank) {
    if (!m_gameStatus) return;
    if (rank < 0.0f) rank = 0.0f;
    m_gameStatus->set_wcrank(rank);
    if (rank > m_gameStatus->maxwcrank()) {
        m_gameStatus->set_maxwcrank(rank);
    }
    changed();
}

int32_t PlayerInfo::getDiamonds() const {
    if (!m_gameStatus) return 0;
    const int32_t raw = m_gameStatus->diamonds();
    return (raw > 0) ? (raw - 1) : 0;
}

bool PlayerInfo::useDiamonds(int32_t amount) {
    if (!m_gameStatus) return false;
    const int32_t raw = m_gameStatus->diamonds();
    if (raw <= amount) {
        return false;
    }
    const int32_t cur = getDiamonds();
    m_gameStatus->set_diamonds(cur + amount + 1);
    changed();
    return true;
}

void PlayerInfo::addDiamonds(int32_t amount, bool animate, cocos2d::Vec2 pos) {
    if (!onDiamondsAdded.empty()) {
        auto handlers = onDiamondsAdded;
        for (const auto& fn : handlers) {
            if (fn) fn(this, amount, animate, pos);
        }
    }
    if (!m_gameStatus) return;
    const int32_t cur = getDiamonds();
    m_gameStatus->set_diamonds(cur + amount + 1);
    changed();
    m_gameStatus->set_totalgemsearned(m_gameStatus->totalgemsearned() + amount);
}

int32_t PlayerInfo::getCoins() const {
    if (!m_gameStatus) return 0;
    const int32_t raw = m_gameStatus->coins();
    return (raw > 0) ? (raw - 1) : 0;
}

bool PlayerInfo::useCoins(int32_t amount) {
    if (!m_gameStatus) return false;
    const int32_t raw = m_gameStatus->coins();
    if (raw <= amount) {
        return false;
    }
    m_gameStatus->set_coins(raw + amount);
    changed();
    return true;
}

void PlayerInfo::addCoins(int32_t amount, bool animate, cocos2d::Vec2 pos) {
    if (!onCoinsAdded.empty()) {
        auto handlers = onCoinsAdded;
        for (const auto& fn : handlers) {
            if (fn) fn(this, amount, animate, pos);
        }
    }
    if (!m_gameStatus) return;
    const int32_t cur = m_gameStatus->coins();
    m_gameStatus->set_coins(cur + amount);
    m_gameStatus->set_totalcoinsearned(m_gameStatus->totalcoinsearned() + amount);
    changed();
}

int32_t PlayerInfo::getLadderPoints() const {
    return m_gameStatus ? m_gameStatus->ladderpoints() : 0;
}

void PlayerInfo::setLadderPoints(int32_t points) {
    if (!m_gameStatus) return;
    m_gameStatus->set_ladderpoints(points);
    changed();
}

int32_t PlayerInfo::getDailyMissionsFilledTimeStamp() const {
    return m_gameStatus ? m_gameStatus->dailymissionsfilledtimestamp() : 0;
}

void PlayerInfo::setDailyMissionsFilledTimeStamp(int32_t ts) {
    if (!m_gameStatus) return;
    m_gameStatus->set_dailymissionsfilledtimestamp(ts);
}

int32_t PlayerInfo::getDailyMissionChangesFilledTimeStamp() const {
    return m_gameStatus ? m_gameStatus->dailymissionchangesfilledtimestamp() : 0;
}

void PlayerInfo::setDailyMissionChangesFilledTimeStamp(int32_t ts) {
    if (!m_gameStatus) return;
    m_gameStatus->set_dailymissionchangesfilledtimestamp(ts);
}

int32_t PlayerInfo::getAvailableDailyMissionChanges() const {
    return m_gameStatus ? m_gameStatus->availabledailymissionchanges() : 0;
}

void PlayerInfo::setAvailableDailyMissionChanges(int32_t count) {
    if (!m_gameStatus) return;
    m_gameStatus->set_availabledailymissionchanges(count);
}

int32_t PlayerInfo::getCloudSaveVersion() const {
    return m_gameStatus ? m_gameStatus->cloudsaveversion() : 0;
}

void PlayerInfo::setCloudSaveVersion(int32_t version) {
    if (!m_gameStatus) return;
    m_gameStatus->set_cloudsaveversion(version);
}

int32_t PlayerInfo::getPlayerXp() const {
    return m_gameStatus ? m_gameStatus->playerxp() : 0;
}

void PlayerInfo::addPlayerXp(int32_t delta) {
    if (!m_gameStatus) return;
    m_gameStatus->set_playerxp(getPlayerXp() + delta);
    changed();
}

int32_t PlayerInfo::getPlayerLevel() const {
    const float lv = Economy::getInstance().getPlayerLevel(getPlayerXp());
    return truncF32ToI32(std::floor(lv));
}

int32_t PlayerInfo::getPlayerLevelWithXp(int32_t xp) const {
    const float lv = Economy::getInstance().getPlayerLevel(xp);
    return truncF32ToI32(std::floor(lv));
}

float PlayerInfo::getPlayerLevelProgress() const {
    const float lv = Economy::getInstance().getPlayerLevel(getPlayerXp());
    return lv - std::floor(lv);
}

float PlayerInfo::getPlayerLevelProgressWithXp(int32_t xp) const {
    const float lv = Economy::getInstance().getPlayerLevel(xp);
    return lv - std::floor(lv);
}

int32_t PlayerInfo::getUnlockedCupCount() const {
    return m_gameStatus ? m_gameStatus->unlockedraces_size() : 0;
}

int32_t PlayerInfo::getOwnedWorldCount() const {
    return m_gameStatus ? m_gameStatus->ownedworlds_size() : 0;
}

int32_t PlayerInfo::getAllowedLevelTier() const {
    return m_gameStatus ? m_gameStatus->allowedleveltier() : 0;
}

void PlayerInfo::setAllowedLevelTier(int32_t tier) {
    if (!m_gameStatus) return;
    if (getAllowedLevelTier() < tier) {
        m_gameStatus->set_allowedleveltier(tier);
    }
}

int32_t PlayerInfo::getChips() const {
    return m_gameStatus ? m_gameStatus->chips() : 0;
}

void PlayerInfo::setChips(int32_t chips) {
    if (!m_gameStatus) return;
    m_gameStatus->set_chips(chips);
    changed();
}

bool PlayerInfo::isFreeUpgradeAvailable() const {
    if (!m_gameStatus) return false;
    if (videoAdsEnabled == 0) return false;
    return currentUnixTimestamp() >= m_gameStatus->nextfreeupgradetimestamp();
}

void PlayerInfo::resetFreeUpgrade() {
    if (!m_gameStatus) return;
    const bool alreadySet = m_gameStatus->has_nextfreeupgradetimestamp();
    const auto& econ = Economy::getInstance();
    const int32_t cooldown = alreadySet ? econ.freeUpgradeTime : econ.firstFreeUpgradeTime;
    m_gameStatus->set_nextfreeupgradetimestamp(currentUnixTimestamp() + cooldown);
}

std::string PlayerInfo::getSelectedVehicleId() const {
    auto* vdef = VehicleManager::getInstance().getDefinition(static_cast<unsigned int>(selectedCar));
    return vdef ? vdef->id : std::string();
}

void PlayerInfo::setSelectedVehicleId(const std::string& vehicleId) {
    auto& vm = VehicleManager::getInstance();
    for (size_t i = 0; i < vm.definitionsVec.size(); ++i) {
        if (vm.definitionsVec[i] && vm.definitionsVec[i]->id == vehicleId) {
            selectedCar = static_cast<int32_t>(i);
            changed();
            return;
        }
    }
}

// ============================================================================
// SECTION 3: RepeatedPtrField Lookups & Mutators
// ============================================================================

float PlayerInfo::getQualifyTime(const std::string& levelId) const {
    if (!m_gameStatus) return -1.0f;
    for (const auto& item : m_gameStatus->qualifybests()) {
        if (item.levelid() == levelId) {
            return item.time();
        }
    }
    return -1.0f;
}

void PlayerInfo::setQualifyTime(const std::string& levelId, float time) {
    if (!m_gameStatus) return;
    for (int i = 0; i < m_gameStatus->qualifybests_size(); ++i) {
        auto* item = m_gameStatus->mutable_qualifybests(i);
        if (item->levelid() == levelId) {
            item->set_time(time);
            changed();
            return;
        }
    }
    auto* item = m_gameStatus->add_qualifybests();
    item->set_levelid(levelId);
    item->set_time(time);
    changed();
}

float PlayerInfo::getTournamentRaceTime(const std::string& tournamentId, const std::string& levelId) const {
    if (!m_gameStatus) return -1.0f;
    for (const auto& item : m_gameStatus->tournamentracebests()) {
        if (item.sessionid() == tournamentId && item.levelid() == levelId) {
            return item.time();
        }
    }
    return -1.0f;
}

void PlayerInfo::setTournamentRaceTime(const std::shared_ptr<::Replay>& replay) {
    if (!m_gameStatus || !replay) return;
    const std::string& tid = replay->sessionid();
    const std::string& lid = replay->levelid();
    for (int i = 0; i < m_gameStatus->tournamentracebests_size(); ++i) {
        auto* item = m_gameStatus->mutable_tournamentracebests(i);
        if (item->sessionid() == tid && item->levelid() == lid) {
            item->set_time(replay->time());
            item->set_vehicleid(replay->vehicle());
            changed();
            return;
        }
    }
    auto* item = m_gameStatus->add_tournamentracebests();
    item->set_sessionid(tid);
    item->set_levelid(lid);
    item->set_time(replay->time());
    item->set_vehicleid(replay->vehicle());
    changed();
}

::TournamentPlayerStatus* PlayerInfo::getActiveTournament(const std::string& tournamentId) {
    if (!m_gameStatus) return nullptr;
    for (int i = 0; i < m_gameStatus->activetournaments_size(); ++i) {
        auto* item = m_gameStatus->mutable_activetournaments(i);
        if (item->tournamentid() == tournamentId) {
            return item;
        }
    }
    return nullptr;
}

void PlayerInfo::setActiveTournament(const std::string& tournamentId,
                                     const std::shared_ptr<::TournamentPlayerStatus>& status) {
    if (!m_gameStatus || !status) return;
    for (int i = 0; i < m_gameStatus->activetournaments_size(); ++i) {
        auto* item = m_gameStatus->mutable_activetournaments(i);
        if (item->tournamentid() == tournamentId) {
            item->CopyFrom(*status);
            changed();
            return;
        }
    }
    auto* item = m_gameStatus->add_activetournaments();
    item->CopyFrom(*status);
    changed();
}

void PlayerInfo::removeActiveTournament(const std::string& tournamentId) {
    if (!m_gameStatus) return;
    auto* rpf = m_gameStatus->mutable_activetournaments();
    for (int i = 0; i < rpf->size(); ++i) {
        if (rpf->Get(i).tournamentid() == tournamentId) {
            rpf->SwapElements(i, rpf->size() - 1);
            rpf->RemoveLast();
            changed();
            return;
        }
    }
}

void PlayerInfo::removeAllActiveTournaments() {
    if (!m_gameStatus) return;
    m_gameStatus->clear_activetournaments();
    changed();
}

int32_t PlayerInfo::getDailyPoints(const std::string& levelId) const {
    if (!m_gameStatus) return 0;
    for (const auto& item : m_gameStatus->dailybestpoints()) {
        if (item.levelid() == levelId) {
            return item.points();
        }
    }
    return 0;
}

void PlayerInfo::setDailyPoints(const std::string& levelId, int32_t points) {
    if (!m_gameStatus) return;
    for (int i = 0; i < m_gameStatus->dailybestpoints_size(); ++i) {
        auto* item = m_gameStatus->mutable_dailybestpoints(i);
        if (item->levelid() == levelId) {
            if (points > item->points()) {
                item->set_points(points);
                changed();
            }
            return;
        }
    }
    auto* item = m_gameStatus->add_dailybestpoints();
    item->set_levelid(levelId);
    item->set_points(points);
    changed();
}

::VehicleStatus* PlayerInfo::getVehicleStatus(const std::string& vehicleId) {
    if (!m_gameStatus) return nullptr;
    for (int i = 0; i < m_gameStatus->vehiclestatus_size(); ++i) {
        auto* item = m_gameStatus->mutable_vehiclestatus(i);
        if (item->vehicleid() == vehicleId) {
            return item;
        }
    }
    return nullptr;
}

const ::VehicleStatus* PlayerInfo::getVehicleStatus(const std::string& vehicleId) const {
    if (!m_gameStatus) return nullptr;
    for (const auto& item : m_gameStatus->vehiclestatus()) {
        if (item.vehicleid() == vehicleId) {
            return &item;
        }
    }
    return nullptr;
}

::VehicleStatus* PlayerInfo::getCurrentVehicleStatus() {
    auto* vdef = VehicleManager::getInstance().getDefinition(static_cast<unsigned int>(selectedCar));
    if (!vdef) return nullptr;
    return getVehicleStatus(vdef->id);
}

const ::VehicleStatus* PlayerInfo::getCurrentVehicleStatus() const {
    auto* vdef = VehicleManager::getInstance().getDefinition(static_cast<unsigned int>(selectedCar));
    if (!vdef) return nullptr;
    return getVehicleStatus(vdef->id);
}

bool PlayerInfo::isOwnedVehicle(const std::string& vehicleId) const {
    return getVehicleStatus(vehicleId) != nullptr;
}

bool PlayerInfo::isOwnedWorld(const std::string& worldId) const {
    if (!m_gameStatus) return false;
    for (const auto& w : m_gameStatus->ownedworlds()) {
        if (w == worldId) return true;
    }
    return false;
}

void PlayerInfo::addOwnedWorld(const std::string& worldId) {
    if (!m_gameStatus || isOwnedWorld(worldId)) return;
    m_gameStatus->add_ownedworlds(worldId);
    addAchievementSteps(0x27, 1);
}

bool PlayerInfo::isUnlockedVehicle(const std::string& vehicleId) const {
    if (!m_gameStatus) return false;
    for (const auto& v : m_gameStatus->unlockedvehicles()) {
        if (v == vehicleId) return true;
    }
    return false;
}

void PlayerInfo::vehicleUnlocked(const std::string& vehicleId) {
    if (!m_gameStatus || isUnlockedVehicle(vehicleId)) return;
    m_gameStatus->add_unlockedvehicles(vehicleId);
}

int32_t PlayerInfo::getStarsForLevel(const std::string& levelId) const {
    if (!m_gameStatus) return 0;
    for (const auto& item : m_gameStatus->levelstars()) {
        if (item.key() == levelId) {
            return item.value();
        }
    }
    return 0;
}

int32_t PlayerInfo::getAllStars() const {
    if (!m_gameStatus) return 0;
    int32_t sum = 0;
    for (const auto& item : m_gameStatus->levelstars()) {
        sum += item.value();
    }
    return sum;
}

void PlayerInfo::setStars(const std::string& levelId, int32_t stars) {
    if (!m_gameStatus) return;
    for (int i = 0; i < m_gameStatus->levelstars_size(); ++i) {
        auto* item = m_gameStatus->mutable_levelstars(i);
        if (item->key() == levelId) {
            item->set_value(stars);
            return;
        }
    }
    auto* item = m_gameStatus->add_levelstars();
    item->set_key(levelId);
    item->set_value(stars);
}

int32_t PlayerInfo::getDivisionForLevel(const std::string& levelId) const {
    if (!m_gameStatus) return 0;
    for (const auto& item : m_gameStatus->mydivisions()) {
        if (item.key() == levelId) {
            return item.value();
        }
    }
    return 0;
}

void PlayerInfo::setDivision(const std::string& levelId, int32_t division) {
    if (!m_gameStatus) return;
    for (int i = 0; i < m_gameStatus->mydivisions_size(); ++i) {
        auto* item = m_gameStatus->mutable_mydivisions(i);
        if (item->key() == levelId) {
            item->set_value(division);
            return;
        }
    }
    auto* item = m_gameStatus->add_mydivisions();
    item->set_key(levelId);
    item->set_value(division);
}

bool PlayerInfo::isUnlocked(::Unlock::Type type, const std::string& id) const {
    if (!m_gameStatus) return false;
    for (const auto& item : m_gameStatus->unlocks()) {
        if (item.type() == type && item.id() == id) {
            return true;
        }
    }
    return false;
}

int32_t PlayerInfo::getUnlockState(::Unlock::Type type, const std::string& id) const {
    if (!m_gameStatus) return 2;
    for (const auto& item : m_gameStatus->unlocks()) {
        if (item.type() == type && item.id() == id) {
            return item.unlockstate();
        }
    }
    return 2;
}

void PlayerInfo::addUnlock(::Unlock::Type type, const std::string& id) {
    if (!m_gameStatus || isUnlocked(type, id)) return;
    auto* item = m_gameStatus->add_unlocks();
    item->set_id(id);
    item->set_type(type);
    item->set_unlockstate(0);
    changed();
}

void PlayerInfo::newUnlockShown(::Unlock::Type type, const std::string& id) {
    if (!m_gameStatus) return;
    for (int i = 0; i < m_gameStatus->unlocks_size(); ++i) {
        auto* item = m_gameStatus->mutable_unlocks(i);
        if (item->type() == type && item->id() == id) {
            item->set_unlockstate(1);
            changed();
            return;
        }
    }
}

float PlayerInfo::getDistanceHighscore(const std::string& levelId, const std::string& vehicleId) const {
    const ::VehicleStatus* vs = vehicleId.empty() ? getCurrentVehicleStatus() : getVehicleStatus(vehicleId);
    if (!vs) return 0.0f;
    for (const auto& item : vs->distancehighscores()) {
        if (item.levelid() == levelId) {
            return item.distance();
        }
    }
    return 0.0f;
}

void PlayerInfo::setDistanceHighscore(const std::string& levelId, const std::string& vehicleId, float distance) {
    ::VehicleStatus* vs = vehicleId.empty() ? getCurrentVehicleStatus() : getVehicleStatus(vehicleId);
    if (!vs) return;
    for (int i = 0; i < vs->distancehighscores_size(); ++i) {
        auto* item = vs->mutable_distancehighscores(i);
        if (item->levelid() == levelId) {
            item->set_distance(distance);
            changed();
            return;
        }
    }
    auto* item = vs->add_distancehighscores();
    item->set_levelid(levelId);
    item->set_distance(distance);
    changed();
}

void PlayerInfo::addRecentChallenge(const std::string& challengeId) {
    if (!m_gameStatus) return;
    for (const auto& s : m_gameStatus->recentchallenges()) {
        if (s == challengeId) return;
    }
    m_gameStatus->add_recentchallenges(challengeId);
    changed();
}

void PlayerInfo::removeRecentChallenge(const std::string& challengeId) {
    if (!m_gameStatus) return;
    auto* rpf = m_gameStatus->mutable_recentchallenges();
    for (int i = 0; i < rpf->size(); ++i) {
        if (rpf->Get(i) == challengeId) {
            rpf->SwapElements(i, rpf->size() - 1);
            rpf->RemoveLast();
            changed();
            return;
        }
    }
}

std::vector<std::string> PlayerInfo::getRecentChallenges() const {
    std::vector<std::string> out;
    if (!m_gameStatus) return out;
    out.reserve(static_cast<size_t>(m_gameStatus->recentchallenges_size()));
    for (const auto& s : m_gameStatus->recentchallenges()) {
        out.push_back(s);
    }
    return out;
}

// ============================================================================
// SECTION 4: Gameplay Stats & Achievements
// ============================================================================

void PlayerInfo::addAirtime(float dt) {
    ::VehicleStatus* vs = getCurrentVehicleStatus();
    if (!vs || !m_gameStatus) return;
    auto* stats = vs->mutable_vehiclestats();
    stats->set_airtime(stats->airtime() + dt);
    const int32_t curI = m_gameStatus->totalairtime();
    m_gameStatus->set_totalairtime(truncF32ToI32(static_cast<float>(curI) + dt));
    changed();
}

void PlayerInfo::addWheelieTime(float dt) {
    ::VehicleStatus* vs = getCurrentVehicleStatus();
    if (!vs || !m_gameStatus) return;
    auto* stats = vs->mutable_vehiclestats();
    stats->set_wheelietime(stats->wheelietime() + dt);
    const int32_t curI = m_gameStatus->totalwheelietime();
    m_gameStatus->set_totalwheelietime(truncF32ToI32(static_cast<float>(curI) + dt));
    changed();
}

void PlayerInfo::addRaceStart() {
    if (!m_gameStatus) return;
    m_gameStatus->set_totalracestarts(m_gameStatus->totalracestarts() + 1);
    changed();
}

void PlayerInfo::addDistanceStart() {
    if (!m_gameStatus) return;
    m_gameStatus->set_totaldistancestarts(m_gameStatus->totaldistancestarts() + 1);
    changed();
}

void PlayerInfo::addRaceFinished() {
    if (!m_gameStatus) return;
    if (auto* vs = getCurrentVehicleStatus()) {
        auto* stats = vs->mutable_vehiclestats();
        stats->set_racesfinished(stats->racesfinished() + 1);
    }
    m_gameStatus->set_totalracesfinished(m_gameStatus->totalracesfinished() + 1);
    changed();
}

void PlayerInfo::addCoinCollected() {
    if (!m_gameStatus) return;
    m_gameStatus->set_totalcoinscollected(m_gameStatus->totalcoinscollected() + 1);
    changed();
}

void PlayerInfo::addFuelCollected() {
    if (!m_gameStatus) return;
    m_gameStatus->set_totalfuelcanisterscollected(m_gameStatus->totalfuelcanisterscollected() + 1);
    changed();
}

void PlayerInfo::addFlip() {
    if (!m_gameStatus) return;
    if (auto* vs = getCurrentVehicleStatus()) {
        auto* stats = vs->mutable_vehiclestats();
        stats->set_flips(stats->flips() + 1);
    }
    m_gameStatus->set_totalflips(m_gameStatus->totalflips() + 1);
    addAchievementSteps(AchievementType::Flips, 1);
    changed();
}

void PlayerInfo::addBackflip() {
    if (!m_gameStatus) return;
    if (auto* vs = getCurrentVehicleStatus()) {
        auto* stats = vs->mutable_vehiclestats();
        stats->set_backflips(stats->backflips() + 1);
    }
    m_gameStatus->set_totalbackflips(m_gameStatus->totalbackflips() + 1);
    addAchievementSteps(AchievementType::BackFlips, 1);
    changed();
}

void PlayerInfo::addNeckflip() {
    if (!m_gameStatus) return;
    if (auto* vs = getCurrentVehicleStatus()) {
        auto* stats = vs->mutable_vehiclestats();
        stats->set_neckflips(stats->neckflips() + 1);
    }
    m_gameStatus->set_totalneckflips(m_gameStatus->totalneckflips() + 1);
    addAchievementSteps(AchievementType::NeckFlips, 1);
    changed();
}

void PlayerInfo::addTotalDistance(float dist) {
    if (!m_gameStatus) return;
    if (auto* vs = getCurrentVehicleStatus()) {
        auto* stats = vs->mutable_vehiclestats();
        stats->set_totaldistance(truncF32ToI32(static_cast<float>(stats->totaldistance()) + dist));
    }
    m_gameStatus->set_totaldistance(m_gameStatus->totaldistance() + dist);
    addAchievementSteps(AchievementType::TotalDistance, truncF32ToI32(dist));
    changed();
}

void PlayerInfo::addRaceVictory() {
    if (!m_gameStatus) return;
    if (auto* vs = getCurrentVehicleStatus()) {
        auto* stats = vs->mutable_vehiclestats();
        stats->set_raceswon(stats->raceswon() + 1);
    }
    m_gameStatus->set_totalracevictories(m_gameStatus->totalracevictories() + 1);
    addAchievementSteps(AchievementType::WinRaces, 1);
    changed();
}

void PlayerInfo::addCupVictory() {
    if (!m_gameStatus) return;
    m_gameStatus->set_totalcupvictories(m_gameStatus->totalcupvictories() + 1);
    addAchievementSteps(AchievementType::WinCups, 1);
    changed();
}

::Achievement* PlayerInfo::getAchievement(int32_t achievementId) {
    if (!m_gameStatus) return nullptr;
    for (int i = 0; i < m_gameStatus->achievements_size(); ++i) {
        auto* item = m_gameStatus->mutable_achievements(i);
        if (item->id() == achievementId) {
            return item;
        }
    }
    auto* item = m_gameStatus->add_achievements();
    item->set_id(achievementId);
    item->set_unlocked(false);
    return item;
}

void PlayerInfo::unlockAchievement(::Achievement* ach) {
    if (!ach || ach->unlocked()) return;
    ach->set_unlocked(true);
}

void PlayerInfo::unlockAchievement(int32_t achievementId) {
    unlockAchievement(getAchievement(achievementId));
}

void PlayerInfo::addAchievementSteps(int32_t achievementId, int32_t steps) {
    auto* ach = getAchievement(achievementId);
    if (!ach) return;
    ach->set_steps(ach->steps() + steps);
}

void PlayerInfo::addAchievementSteps(AchievementType /*type*/, int32_t /*steps*/) {
    // Dispatched once AchievementManager is ported in a subsequent Ola
}

// ============================================================================
// SECTION 5: Vehicles, Upgrades & Customizations
// ============================================================================

int32_t PlayerInfo::getVehiclePValue(const std::string& vehicleId) const {
    const ::VehicleStatus* vs = getVehicleStatus(vehicleId);
    if (!vs) return 0;
    const VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(vehicleId);
    if (!vdef) return 0;
    int32_t total = 0;
    for (const auto& upg : vs->upgrades()) {
        const VehicleUpgradeDefinition* udef = vdef->getUpgradeDefinition(upg.upgradeid());
        if (udef) {
            const int32_t lvl = upg.level();
            const int32_t weight = static_cast<int32_t>(udef->upgradePValues[lvl]);
            total += lvl * weight;
        }
    }
    return total;
}

int32_t PlayerInfo::getVehicleMaxPValue(const std::string& vehicleId) const {
    const ::VehicleStatus* vs = getVehicleStatus(vehicleId);
    if (!vs) return 0;
    const VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(vehicleId);
    if (!vdef) return 0;
    int32_t total = 0;
    for (const auto& upg : vs->upgrades()) {
        const VehicleUpgradeDefinition* udef = vdef->getUpgradeDefinition(upg.upgradeid());
        if (udef) {
            const int32_t maxLvl = upg.maxlevel();
            const int32_t weight = static_cast<int32_t>(udef->upgradePValues[maxLvl]);
            total += maxLvl * weight;
        }
    }
    return total;
}

::UpgradeStatus* PlayerInfo::getUpgradeStatus(const std::string& vehicleId, const std::string& upgradeId) {
    ::VehicleStatus* vs = getVehicleStatus(vehicleId);
    if (!vs) return nullptr;
    for (int i = 0; i < vs->upgrades_size(); ++i) {
        auto* item = vs->mutable_upgrades(i);
        if (item->upgradeid() == upgradeId) {
            return item;
        }
    }
    auto* item = vs->add_upgrades();
    item->set_upgradeid(upgradeId);
    item->set_level(0);
    item->set_maxlevel(0);
    return item;
}

bool PlayerInfo::isVehicleFullyUpgraded(const std::string& vehicleId) {
    const VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(vehicleId);
    if (!vdef) return false;
    for (const auto& udef : vdef->upgrades) {
        const ::UpgradeStatus* st = getUpgradeStatus(vehicleId, udef.id);
        if (!st) return false;
        const int32_t maxIdx = (udef.maxLevels > 0) ? (udef.maxLevels - 1) : 0;
        if (st->maxlevel() < maxIdx) {
            return false;
        }
    }
    return true;
}

int32_t PlayerInfo::getUpgradeLevel(const std::string& vehicleId, const std::string& upgradeId) {
    const ::UpgradeStatus* st = getUpgradeStatus(vehicleId, upgradeId);
    return st ? st->level() : 0;
}

void PlayerInfo::vehiclePurchased(const std::string& vehicleId) {
    const VehicleDefinition* vdef = VehicleManager::getInstance().getDefinition(vehicleId);
    if (!vdef || !m_gameStatus) return;
    if (getVehicleStatus(vehicleId) != nullptr) return;

    auto* vs = m_gameStatus->add_vehiclestatus();
    vs->set_vehicleid(vehicleId);
    vs->mutable_vehiclestats();

    for (const auto& udef : vdef->upgrades) {
        auto* upg = vs->add_upgrades();
        upg->set_upgradeid(udef.id);
        upg->set_level(0);
        upg->set_maxlevel(0);
    }

    addAchievementSteps(0x25, 1);
    changed();
}

::DriverCustomization* PlayerInfo::getDriverCustomization() {
    if (!m_gameStatus) return nullptr;
    auto* dc = m_gameStatus->mutable_driver();
    if (dc->head().empty()) dc->set_head("default");
    if (dc->body().empty()) dc->set_body("default");
    if (dc->legs().empty()) dc->set_legs("default");
    return dc;
}

std::map<std::string, std::string> PlayerInfo::getDriverSprites() {
    // Dispatched once CustomizationManager is ported in a subsequent Ola
    return {};
}

void PlayerInfo::setDefaultDriver() {
    if (!m_gameStatus) return;
    auto* dc = m_gameStatus->mutable_driver();
    if (dc->head().empty()) dc->set_head("default");
    if (dc->body().empty()) dc->set_body("default");
    if (dc->legs().empty()) dc->set_legs("default");
}

void PlayerInfo::postInit() {
    if (m_gameStatus && !m_gameStatus->has_driver()) {
        setDefaultDriver();
    }
}

std::map<std::string, std::string>& PlayerInfo::getCarCustomization() {
    return vehicleCustomizations[getSelectedVehicleId()];
}

std::map<std::string, std::string>& PlayerInfo::getCarCustomization(const std::string& vehicleId) {
    return vehicleCustomizations[vehicleId];
}

std::map<std::string, std::string> PlayerInfo::getVehicleSprites(const std::string& /*vehicleId*/) {
    // Dispatched once CustomizationManager is ported in a subsequent Ola
    return {};
}

// ============================================================================
// SECTION 6: Missions
// ============================================================================

std::shared_ptr<::MissionStatus> PlayerInfo::getFromMissionVector(
    const google::protobuf::RepeatedPtrField<::MissionStatus>& rpf,
    const std::string& missionId) const {
    for (const auto& item : rpf) {
        if (item.missionid() == missionId) {
            auto out = std::make_shared<::MissionStatus>();
            out->CopyFrom(item);
            return out;
        }
    }
    return nullptr;
}

void PlayerInfo::setToMissionVector(
    google::protobuf::RepeatedPtrField<::MissionStatus>* rpf,
    const std::shared_ptr<::MissionStatus>& src) {
    if (!rpf || !src) return;
    const std::string& key = src->missionid();
    for (int i = 0; i < rpf->size(); ++i) {
        auto* item = rpf->Mutable(i);
        if (item->missionid() == key) {
            item->set_achievedlevel(src->achievedlevel());
            item->set_bestvalue(src->bestvalue());
            changed();
            return;
        }
    }
    auto* item = rpf->Add();
    item->CopyFrom(*src);
    changed();
}

std::shared_ptr<::MissionStatus> PlayerInfo::getCompletedMission(const std::string& missionId) const {
    if (!m_gameStatus) return nullptr;
    return getFromMissionVector(m_gameStatus->completedmissions(), missionId);
}

void PlayerInfo::setCompletedMission(const std::shared_ptr<::MissionStatus>& mission) {
    if (!m_gameStatus) return;
    setToMissionVector(m_gameStatus->mutable_completedmissions(), mission);
}

std::shared_ptr<::MissionStatus> PlayerInfo::getCompletedDailyMission(const std::string& missionId) const {
    if (!m_gameStatus) return nullptr;
    return getFromMissionVector(m_gameStatus->completeddailymissions(), missionId);
}

void PlayerInfo::setCompletedDailyMission(const std::shared_ptr<::MissionStatus>& mission) {
    if (!m_gameStatus) return;
    setToMissionVector(m_gameStatus->mutable_completeddailymissions(), mission);
}

std::shared_ptr<::MissionStatus> PlayerInfo::getActiveDailyMission(const std::string& missionId) const {
    if (!m_gameStatus) return nullptr;
    return getFromMissionVector(m_gameStatus->activedailymissions(), missionId);
}

void PlayerInfo::setActiveDailyMission(const std::shared_ptr<::MissionStatus>& mission) {
    if (!m_gameStatus) return;
    setToMissionVector(m_gameStatus->mutable_activedailymissions(), mission);
}

void PlayerInfo::removeActiveDailyMission(const std::string& missionId) {
    if (!m_gameStatus) return;
    auto* rpf = m_gameStatus->mutable_activedailymissions();
    for (int i = 0; i < rpf->size(); ++i) {
        if (rpf->Get(i).missionid() == missionId) {
            rpf->SwapElements(i, rpf->size() - 1);
            rpf->RemoveLast();
            changed();
            return;
        }
    }
}

std::vector<std::shared_ptr<::MissionStatus>> PlayerInfo::getActiveDailyMissions() const {
    std::vector<std::shared_ptr<::MissionStatus>> out;
    if (!m_gameStatus) return out;
    out.reserve(static_cast<size_t>(m_gameStatus->activedailymissions_size()));
    for (const auto& item : m_gameStatus->activedailymissions()) {
        auto copy = std::make_shared<::MissionStatus>();
        copy->CopyFrom(item);
        out.push_back(std::move(copy));
    }
    return out;
}

std::shared_ptr<::MissionStatus> PlayerInfo::getActiveMission(const std::string& levelId) const {
    auto it = activeMissions.find(levelId);
    if (it == activeMissions.end()) return nullptr;
    return it->second;
}

void PlayerInfo::setActiveMission(const std::string& levelId, const std::shared_ptr<::MissionStatus>& mission) {
    activeMissions[levelId] = mission;
    missionMapToRepeated();
    changed();
}

void PlayerInfo::removeActiveMission(const std::string& levelId) {
    auto it = activeMissions.find(levelId);
    if (it == activeMissions.end()) return;
    activeMissions.erase(it);
    missionMapToRepeated();
    changed();
}

void PlayerInfo::missionMapToRepeated() {
    if (!m_gameStatus) return;
    m_gameStatus->clear_activelevelmissions();
    for (const auto& [levelId, ms] : activeMissions) {
        auto* entry = m_gameStatus->add_activelevelmissions();
        entry->set_levelid(levelId);
        if (ms) {
            entry->mutable_missionstatus()->CopyFrom(*ms);
        }
    }
}

// ============================================================================
// SECTION 7: Lifecycle, Persistence & Mode Locks
// ============================================================================

bool PlayerInfo::isRaceModeLocked() const {
    auto& wm = WorldManager::getInstance();
    if (wm.definitions.empty()) {
        return false;
    }
    // Personal best replay check deferred until ReplayManager is ported;
    // falls back to distance highscore >= wcUnlockDistance.
    const WorldDefinition* wdef = wm.definitions.front();
    if (!wdef) return false;
    const LevelDefinition* ldef = wdef->getDistanceLevel();
    if (!ldef) return true;
    const std::string lid = ldef->getId(0, GameMode::Default);
    const float bestDist = getDistanceHighscore(lid);
    return bestDist < static_cast<float>(GameData::getInstance().wcUnlockDistance);
}

bool PlayerInfo::load(const std::string& filePath, bool writeBackup) {
    std::shared_ptr<::GameStatus> loaded;
    if (!readEncryptedGameStatus(filePath, loaded)) {
        return false;
    }
    m_gameStatus = std::move(loaded);
    m_readOnly = !writeBackup;
    activeMissions.clear();
    vehicleCustomizations.clear();
    initMaps();
    if (writeBackup && m_gameStatus) {
        const std::filesystem::path bakPath = std::filesystem::path(filePath).parent_path() / "gamestatus.bak";
        writeEncryptedGameStatusAtomic(bakPath.string(), *m_gameStatus);
    }
    return true;
}

void PlayerInfo::loadGameStatus(bool writeBackup) {
    const std::filesystem::path datPath = std::filesystem::path(m_storageDir) / "gamestatus.dat";
    const std::filesystem::path bakPath = std::filesystem::path(m_storageDir) / "gamestatus.bak";
    std::shared_ptr<::GameStatus> loaded;
    if (readEncryptedGameStatus(datPath.string(), loaded)) {
        m_gameStatus = std::move(loaded);
        if (writeBackup && !m_readOnly) {
            writeEncryptedGameStatusAtomic(bakPath.string(), *m_gameStatus);
        }
    } else if (readEncryptedGameStatus(bakPath.string(), loaded)) {
        m_gameStatus = std::move(loaded);
        if (!m_readOnly) {
            writeEncryptedGameStatusAtomic(datPath.string(), *m_gameStatus);
        }
    } else {
        m_gameStatus.reset();
    }
}

void PlayerInfo::initMaps() {
    if (!m_gameStatus) return;

    for (const auto& entry : m_gameStatus->activelevelmissions()) {
        auto ms = std::make_shared<::MissionStatus>();
        ms->CopyFrom(entry.missionstatus());
        activeMissions[entry.levelid()] = std::move(ms);
    }

    for (const auto& vs : m_gameStatus->vehiclestatus()) {
        auto& inner = vehicleCustomizations[vs.vehicleid()];
        for (const auto& vc : vs.customizations()) {
            inner[vc.id()] = vc.value();
        }
    }
}

void PlayerInfo::saveMaps() {
    if (!m_gameStatus) return;
    for (int i = 0; i < m_gameStatus->vehiclestatus_size(); ++i) {
        auto* vs = m_gameStatus->mutable_vehiclestatus(i);
        const auto& inner = vehicleCustomizations[vs->vehicleid()];
        vs->clear_customizations();
        for (const auto& [slotId, val] : inner) {
            auto* vc = vs->add_customizations();
            vc->set_id(slotId);
            vc->set_value(val);
        }
    }
}

bool PlayerInfo::saveToFile(const std::string& filePath) {
    if (!m_gameStatus) return false;
    saveMaps();
    return writeEncryptedGameStatusAtomic(filePath, *m_gameStatus);
}

bool PlayerInfo::save() {
    if (m_readOnly || !m_gameStatus) return false;
    DataManager::getInstance().flush();
    const std::filesystem::path datPath = std::filesystem::path(m_storageDir) / "gamestatus.dat";
    return saveToFile(datPath.string());
}

void PlayerInfo::init() {
    loadGameStatus(!m_readOnly);

    if (!m_gameStatus) {
        m_gameStatus = std::make_shared<::GameStatus>();
        const std::string gid = generateUuidV4();
        m_gameStatus->set_playerid(gid);
        DataManager::getInstance().set("player-id", gid);
        DataManager::getInstance().flush();

        m_gameStatus->set_playername("");
        m_gameStatus->set_flag("default");
        m_gameStatus->set_playerxp(0);
        m_gameStatus->set_coins(1);
        m_gameStatus->set_diamonds(Economy::getInstance().initialGemAmount + 1);
        setDefaultDriver();
        setWcRank(0.0f);
        resetFreeUpgrade();
        if (!m_readOnly) {
            save();
        }
    } else if (!m_gameStatus->has_driver() ||
               m_gameStatus->driver().head().empty() ||
               m_gameStatus->driver().body().empty() ||
               m_gameStatus->driver().legs().empty()) {
        setDefaultDriver();
    }

    // Ensure starter vehicle (VehicleManager first vehicle) is owned
    if (getVehicleStatus("jeep") == nullptr) {
        auto& vm = VehicleManager::getInstance();
        if (!vm.definitionsVec.empty() && vm.definitionsVec.front()) {
            const std::string& firstId = vm.definitionsVec.front()->id;
            if (getVehicleStatus(firstId) == nullptr) {
                vehiclePurchased(firstId);
            }
        }
    }

    initMaps();

    // Register persistent settings with DataManager singleton
    auto& dm = DataManager::getInstance();
    static bool s_dmVarsRegistered = false;
    if (!s_dmVarsRegistered) {
        s_dmVarsRegistered = true;
        dm.add<int>("selected_car", selectedCar, 0);
        dm.add<int>("language", language, static_cast<int>(LocalizationManager::getDefaultLanguage()));
        dm.add<bool>("debug_mode_enabled", debugModeEnabled, false);
        dm.add<int>("previous_number_of_friends", previousNumberOfFriends, 0);
        dm.add<bool>("adfree", adFree, false);
        dm.add<bool>("facebook_login_rewarded", facebookLoginRewarded, false);
        dm.add<bool>("facebook_like_rewarded", facebookLikeRewarded, false);
        dm.add<int>("video_ads_enabled", videoAdsEnabled, 1);
        dm.add<int>("everyplay_enabled", everyplayEnabled, 1);
        dm.add<int>("startup_count", startupCount, 0);
        dm.add<int>("last_sync_timestamp", lastSyncTimestamp, 0);
        dm.add<bool>("auto_sign_in_game_services", autoSignInGameServices, false);
    } else {
        selectedCar = dm.get("selected_car", 0);
        language = dm.get("language", static_cast<int>(LocalizationManager::getDefaultLanguage()));
        debugModeEnabled = dm.get("debug_mode_enabled", false);
        previousNumberOfFriends = dm.get("previous_number_of_friends", 0);
        adFree = dm.get("adfree", false);
        facebookLoginRewarded = dm.get("facebook_login_rewarded", false);
        facebookLikeRewarded = dm.get("facebook_like_rewarded", false);
        videoAdsEnabled = dm.get("video_ads_enabled", 1);
        everyplayEnabled = dm.get("everyplay_enabled", 1);
        startupCount = dm.get("startup_count", 0);
        lastSyncTimestamp = dm.get("last_sync_timestamp", 0);
        autoSignInGameServices = dm.get("auto_sign_in_game_services", false);
    }

    selectedGameMode = dm.get("selected_game_mode", 1);

    // Wire LocalizationManager language callbacks to PlayerInfo
    LocalizationManager::setPlayerLanguageCallbacks(
        []() -> Language { return PlayerInfo::getInstance().getLanguage(); },
        [](Language lang) { PlayerInfo::getInstance().setLanguage(lang); });
}

void PlayerInfo::resetProgress() {
    std::string savedName;
    std::string savedFlag;
    if (m_gameStatus) {
        savedName = m_gameStatus->playername();
        savedFlag = m_gameStatus->flag();
    }

    m_gameStatus.reset();
    vehicleCustomizations.clear();
    activeMissions.clear();

    init();

    if (m_gameStatus) {
        m_gameStatus->set_playername(savedName);
        m_gameStatus->set_flag(savedFlag);
    }

    resetFreeUpgrade();
    if (!m_readOnly) {
        save();
    }
    changed();
}

namespace detail {

void playerInfoAddCoins(int32_t amount) {
    PlayerInfo::getInstance().addCoins(amount);
}

void playerInfoIncCoinsStat() {
    PlayerInfo::getInstance().addCoinCollected();
}

void playerInfoIncFuelCollected() {
    PlayerInfo::getInstance().addFuelCollected();
}

std::string playerInfoGetFlagPath() {
    return PlayerInfo::getInstance().getPlayerFlag();
}

::UpgradeStatus* playerInfoGetUpgradeStatus(const std::string& vehicleId,
                                            VehicleUpgradeDefinition* def) {
    if (def == nullptr) {
        return nullptr;
    }
    return PlayerInfo::getInstance().getUpgradeStatus(vehicleId, def->id);
}

bool playerInfoHasCustomization(int32_t unlockType, const std::string& custId) {
    return PlayerInfo::getInstance().isUnlocked(static_cast<::Unlock::Type>(unlockType), custId);
}

bool playerInfoIsVehicleMaxed(const std::string& vehicleId) {
    return PlayerInfo::getInstance().isVehicleFullyUpgraded(vehicleId);
}

int32_t playerInfoGetVehiclePower(const std::string& vehicleId) {
    return PlayerInfo::getInstance().getVehicleMaxPValue(vehicleId);
}

void playerInfoUnlockAchievement(int32_t achievementId) {
    PlayerInfo::getInstance().unlockAchievement(achievementId);
}

void playerInfoUseFreeUpgrade() {
    PlayerInfo::getInstance().resetFreeUpgrade();
}

int32_t gameStatusGetWins(const ::GameStatus* status) {
    return (status != nullptr) ? status->totalracevictories() : 0;
}

int32_t gameStatusGetStat3(const ::GameStatus* status) {
    return (status != nullptr) ? status->totalracestarts() : 0;
}

} // namespace detail

} // namespace hcr2
