// =============================================================================
// ReplayManager.cpp — Clean C++20 implementation of ReplayManager
// (36 unique VAs / 38 symbols)
// =============================================================================


#include "hcr2/ReplaysAndGhosts.h"

#include <base/CCConsole.h>
#include <base/CCData.h>
#include <platform/CCFileUtils.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <utility>

namespace hcr2 {

namespace {

std::string getReplayBaseDir() {
    const std::string& storage = PlayerInfo::getInstance().getStorageDirectory();
    if (!storage.empty()) {
        return storage;
    }
    return cocos2d::FileUtils::getInstance()->getWritablePath();
}

std::string buildReplayPath(const char* dirSubpath, const ::Replay& replay) {
    return getReplayBaseDir() + dirSubpath + replay.levelid() + "_" + replay.vehicle() + ".dat";
}

bool isReplayBetter(const std::shared_ptr<::Replay>& candidate,
                    const std::shared_ptr<::Replay>& existing) {
    if (!candidate) {
        return false;
    }
    LevelDefinition* level = LevelManager::getInstance().getLevelDefinitionById(candidate->levelid().c_str());
    const bool isDist = (level != nullptr)
        ? (level->type == LevelType::Distance)
        : (candidate->leveltype() == static_cast<int32_t>(LevelType::Distance));

    if (isDist) {
        if (!existing) {
            return candidate->distance() > 0.0f;
        }
        return candidate->distance() > existing->distance();
    }
    if (candidate->finishingstatus() != 0) {
        return false;
    }
    if (!existing || existing->finishingstatus() != 0) {
        return true;
    }
    return candidate->time() < existing->time();
}

} // namespace

// -----------------------------------------------------------------------------
// 1. ReplayManager::getInstance()
// -----------------------------------------------------------------------------
ReplayManager& ReplayManager::getInstance() {
    static ReplayManager instance;
    return instance;
}

// -----------------------------------------------------------------------------
// 2. ReplayManager::clearReplay(Replay*)
// -----------------------------------------------------------------------------
void ReplayManager::clearReplay(::Replay* replay) {
    delete replay;
}

// -----------------------------------------------------------------------------
// 3. ReplayManager::step(shared_ptr<Replay>, PlayerCar*, float)
// -----------------------------------------------------------------------------
void ReplayManager::step(std::shared_ptr<::Replay> replay, PlayerCar* playerCar, float time) {
    if (!replay || playerCar == nullptr) {
        return;
    }
    if ((time - m_lastRecordTime) < m_recordInterval) {
        return;
    }

    ::FrameData* rdata = replay->mutable_framedata();
    ::ReplayFrame* frame = rdata->add_frames();
    frame->set_timestamp(time);
    playerCar->getCarTransform(*frame->mutable_transform());
    m_lastRecordTime = time;
}

// -----------------------------------------------------------------------------
// 4. ReplayManager::isCacheHit(string, string, float)
// -----------------------------------------------------------------------------
bool ReplayManager::isCacheHit(std::string /*levelId*/, std::string /*vehicleId*/, float /*difficulty*/) {
    return false;
}

// -----------------------------------------------------------------------------
// 5. ReplayManager::foreachAsset(const string&, function<void(const string&)>)
//
// -----------------------------------------------------------------------------
void ReplayManager::foreachAsset(const std::string& path, std::function<void(const std::string&)> cb) {
    std::error_code ec;
    std::filesystem::path dirPath(path);
    if (!std::filesystem::exists(dirPath, ec)) {
        const std::string resolved = cocos2d::FileUtils::getInstance()->fullPathForFilename(path);
        if (!resolved.empty()) {
            dirPath = resolved;
        }
    }
    if (!std::filesystem::is_directory(dirPath, ec)) {
        return;
    }
    for (const auto& entry : std::filesystem::directory_iterator(dirPath, ec)) {
        if (entry.is_regular_file(ec)) {
            if (!cb) {
                throw std::bad_function_call();
            }
            cb(entry.path().generic_string());
        }
    }
}

// -----------------------------------------------------------------------------
// 6. ReplayManager::storeOnlineRecording(shared_ptr<Replay>, LevelType)
// -----------------------------------------------------------------------------
void ReplayManager::storeOnlineRecording(std::shared_ptr<::Replay> replay, LevelType levelType) {
    if (!replay) {
        return;
    }
    cocos2d::log("storeOnlineRecording: %s", replay->levelid().c_str());
    const bool isAdventure = (levelType == LevelType::Distance);
    detail::gameServerStoreReplay(std::move(replay), isAdventure, StoreReplayCallback{}, 2);
}

// -----------------------------------------------------------------------------
// 7. ReplayManager::getRaceReplays(string, string, callback)
// -----------------------------------------------------------------------------
int32_t ReplayManager::getRaceReplays(std::string levelId, std::string vehicleId, ReplaysCallback cb) {
    return detail::gameServerGetRaceReplays(levelId, vehicleId, std::move(cb));
}

// -----------------------------------------------------------------------------
// 8. ReplayManager::getWcCups(string, string, float, callback)
// -----------------------------------------------------------------------------
int32_t ReplayManager::getWcCups(std::string levelId, std::string vehicleId,
                                 float difficulty, WcCupsCallback cb) {
    return detail::gameServerGetWcCups(levelId, vehicleId, difficulty, std::move(cb));
}

// -----------------------------------------------------------------------------
// 9. ReplayManager::~ReplayManager()
// -----------------------------------------------------------------------------
ReplayManager::~ReplayManager() = default;

// -----------------------------------------------------------------------------
// 10. ReplayManager::moveFromInbox(string)
// -----------------------------------------------------------------------------
void ReplayManager::moveFromInbox(std::string name) {
    cocos2d::log("moveFromInbox: %s", name.c_str());

    cocos2d::FileUtils* fu = cocos2d::FileUtils::getInstance();
    const std::string wp = fu->getWritablePath();

    const std::string replaysDir = wp + "/replays/";
    if (!fu->isDirectoryExist(replaysDir)) {
        fu->createDirectory(replaysDir);
    }

    const std::string srcFull = wp + "/outbox/" + name + ".dat";
    if (fu->isFileExist(srcFull)) {
        fu->renameFile(wp, "/outbox/" + name + ".dat", "/replays/" + name + ".dat");
    }
}

// -----------------------------------------------------------------------------
// 11. ReplayManager::loadReplay(const string&)
// -----------------------------------------------------------------------------
std::shared_ptr<::Replay> ReplayManager::loadReplay(const std::string& filename) {
    cocos2d::FileUtils* fu = cocos2d::FileUtils::getInstance();
    std::string fullPath = fu->fullPathForFilename(filename);
    if (fullPath.empty()) {
        std::error_code ec;
        if (std::filesystem::exists(filename, ec) && std::filesystem::is_regular_file(filename, ec)) {
            fullPath = filename;
        } else {
            cocos2d::log("Replay file not found: %s", filename.c_str());
            return nullptr;
        }
    }

    cocos2d::Data data = fu->getDataFromFile(fullPath);
    if (data.isNull()) {
        cocos2d::log("Couldn't read file %s from path %s", filename.c_str(), fullPath.c_str());
        return nullptr;
    }

    auto sp = std::make_shared<::Replay>();
    if (!sp->ParseFromArray(data.getBytes(), static_cast<int>(data.getSize()))) {
        cocos2d::log("Failed to parse replay file: %s", fullPath.c_str());
        return nullptr;
    }
    return sp;
}

// -----------------------------------------------------------------------------
// 12. ReplayManager::getStarRaceReplays(string, callback)
// -----------------------------------------------------------------------------
int32_t ReplayManager::getStarRaceReplays(std::string levelId, ReplaysCallback cb) {
    LevelDefinition* level = LevelManager::getInstance().getLevelDefinitionById(levelId.c_str());
    if (level != nullptr) {
        if (level->type == LevelType::FixedShort) {
            return detail::gameServerGetStarReplaysFixed(levelId, level->starCriteria, std::move(cb));
        }
        return detail::gameServerGetStarReplaysDistance(levelId, level->starCriteria, std::move(cb));
    }

    auto empty = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();
    if (cb) {
        cb(empty, -1, 2);
    }
    return -1;
}

// -----------------------------------------------------------------------------
// 13. ReplayManager::getDivisionRaceReplays(string, vector<float>&, vector<string>&, cb)
//
// -----------------------------------------------------------------------------
int32_t ReplayManager::getDivisionRaceReplays(std::string levelId,
                                              std::vector<float>& targets,
                                              std::vector<std::string>& vehicles,
                                              ReplaysCallback cb) {
    LevelDefinition* level = LevelManager::getInstance().getLevelDefinitionById(levelId.c_str());
    if (level != nullptr) {
        const int32_t mode = (level->type == LevelType::FixedShort) ? 0x10 : 0x11;
        return detail::gameServerGetDivisionReplays(levelId, targets, vehicles, mode, std::move(cb));
    }

    auto empty = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();
    if (cb) {
        cb(empty, -1, 2);
    }
    return -1;
}

// -----------------------------------------------------------------------------
// 14. ReplayManager::loadReferences()
// -----------------------------------------------------------------------------
void ReplayManager::loadReferences() {
    std::string basePath = cocos2d::FileUtils::getInstance()->fullPathForFilename("ghosts/dummy.txt");
    if (basePath.size() >= 9u) {
        basePath.resize(basePath.size() - 9u);
    }
    const std::string refPath = basePath + "references/";
    foreachAsset(refPath, [this](const std::string& file) {
        auto replay = loadReplay(file);
        if (replay != nullptr) {
            m_references[replay->levelid()].push_back(std::move(replay));
        }
    });
}

// -----------------------------------------------------------------------------
// 15. ReplayManager::getTutorialRaceReplays(string, vector<float>&, callback)
//
// -----------------------------------------------------------------------------
int32_t ReplayManager::getTutorialRaceReplays(std::string /*levelId*/,
                                              std::vector<float>& /*targets*/,
                                              ReplaysCallback cb) {
    auto spVec = std::make_shared<std::vector<std::shared_ptr<::Replay>>>();
    static constexpr const char* kTutFiles[3] = {
        "ghosts/tutorial1.dat",
        "ghosts/tutorial2.dat",
        "ghosts/tutorial3.dat",
    };
    for (const char* path : kTutFiles) {
        spVec->push_back(loadReplay(path));
    }

    if (cb) {
        cb(spVec, -1, 1);
    }
    return -1;
}

// -----------------------------------------------------------------------------
// 16. ReplayManager::cacheUpdated(shared_ptr<WCRace>, int, RequestStatus)
// -----------------------------------------------------------------------------
void ReplayManager::cacheUpdated(std::shared_ptr<::WCRace> wcRace, int32_t reqId, int32_t status) {
    for (auto& kv : m_wcCache) {
        if (kv.second.requestId == reqId) {
            kv.second.status = status;
            kv.second.wcRace = wcRace;
            if (wcRace != nullptr) {
                for (int i = 0; i < wcRace->racefinishwcranks_size(); ++i) {
                    cocos2d::log("Cached finish rank %f",
                                 static_cast<double>(wcRace->racefinishwcranks(i)));
                }
            }
        }
    }
}

// -----------------------------------------------------------------------------
// 17. ReplayManager::initRecording(const string&, const string&, float)
// -----------------------------------------------------------------------------
std::shared_ptr<::Replay> ReplayManager::initRecording(const std::string& vehicleId,
                                                       const std::string& levelId,
                                                       float interval) {
    auto sp = std::make_shared<::Replay>();
    PlayerInfo& pi = PlayerInfo::getInstance();

    sp->set_playerid(pi.getPlayerId());
    sp->set_playername(pi.getPlayerName());
    sp->set_flag(pi.getPlayerFlag());
    sp->set_vehicle(vehicleId);
    sp->set_levelid(levelId);
    sp->set_available(true);

    for (const auto& kv : pi.getCarCustomization()) {
        ::VehicleCustomization* entry = sp->add_customizations();
        entry->set_id(kv.first);
        entry->set_value(kv.second);
    }

    if (::DriverCustomization* drv = pi.getDriverCustomization()) {
        *sp->mutable_driver() = *drv;
    }

    m_recordInterval = interval;
    m_lastRecordTime = -interval;
    return sp;
}

// -----------------------------------------------------------------------------
// 18. ReplayManager::handleInbox()
// -----------------------------------------------------------------------------
void ReplayManager::handleInbox() {
    if (!detail::gameServerIsOnline()) {
        return;
    }

    cocos2d::FileUtils* fu = cocos2d::FileUtils::getInstance();
    const std::string outboxDir = fu->getWritablePath() + "/outbox/";
    if (!fu->isDirectoryExist(outboxDir)) {
        fu->createDirectory(outboxDir);
    }

    std::error_code ec;
    if (!std::filesystem::is_directory(outboxDir, ec)) {
        return;
    }

    for (const auto& entry : std::filesystem::directory_iterator(outboxDir, ec)) {
        const std::string fname = entry.path().filename().string();
        if (std::strcmp(fname.c_str(), ".dat") <= 0) {
            continue;
        }

        const std::string fullFile = outboxDir + fname;
        auto replay = loadReplay(fullFile);
        if (replay == nullptr) {
            continue;
        }

        cocos2d::log("handleInbox: %s", replay->levelid().c_str());

        LevelDefinition* level = LevelManager::getInstance().getLevelDefinitionById(replay->levelid().c_str());
        if (level != nullptr) {
            const bool isAdv = (level->type == LevelType::Distance);
            const int32_t reqId = detail::gameServerStoreReplay(
                replay, isAdv,
                [this](std::string id, int32_t rId, int32_t st) { replayStored(std::move(id), rId, st); },
                2);
            m_pendingInbox[reqId] = replay->levelid() + "_" + replay->vehicle();
        } else {
            cocos2d::log("Uh oh... level missing. Removing from outbox.");
            fu->removeFile(fullFile);
        }
    }
}

// -----------------------------------------------------------------------------
// 19. ReplayManager::playerProfileChanged()
// -----------------------------------------------------------------------------
void ReplayManager::playerProfileChanged() {
    PlayerInfo& pi = PlayerInfo::getInstance();
    for (auto& outer : m_vehicleBests) {
        for (auto& inner : outer.second) {
            if (inner.second != nullptr) {
                inner.second->set_playername(pi.getPlayerName());
                inner.second->set_flag(pi.getPlayerFlag());
            }
        }
    }
    handleInbox();
}

// -----------------------------------------------------------------------------
// 20. ReplayManager::getReferencesForLevel(string)
// -----------------------------------------------------------------------------
std::vector<std::shared_ptr<::Replay>> ReplayManager::getReferencesForLevel(std::string levelId) {
    return m_references[levelId];
}

// -----------------------------------------------------------------------------
// 21. ReplayManager::isAllTimeBest(shared_ptr<Replay>)
// -----------------------------------------------------------------------------
bool ReplayManager::isAllTimeBest(std::shared_ptr<::Replay> replay) {
    if (!replay) {
        return false;
    }

    auto it = m_alltimeBests.find(replay->levelid());
    if (it == m_alltimeBests.end()) {
        return isReplayBetter(replay, nullptr);
    }
    return isReplayBetter(replay, it->second);
}

// -----------------------------------------------------------------------------
// 22. ReplayManager::loadFromDir(string)
// -----------------------------------------------------------------------------
void ReplayManager::loadFromDir(std::string dir) {
    cocos2d::FileUtils* fu = cocos2d::FileUtils::getInstance();
    if (!fu->isDirectoryExist(dir)) {
        fu->createDirectory(dir);
    }

    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) {
        return;
    }

    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file(ec) || entry.path().extension() != ".dat") {
            continue;
        }

        auto replay = loadReplay(entry.path().generic_string());
        if (replay != nullptr) {
            auto& slot = m_vehicleBests[replay->vehicle()][replay->levelid()];
            if (!slot || isReplayBetter(replay, slot)) {
                slot = replay;
            }
            if (isAllTimeBest(replay)) {
                m_alltimeBests[replay->levelid()] = replay;
            }
        }
    }
}

// -----------------------------------------------------------------------------
// 23. ReplayManager::loadLocalReplays()
// -----------------------------------------------------------------------------
void ReplayManager::loadLocalReplays() {
    const std::string storage = getReplayBaseDir();
    loadFromDir(storage + "/replays/");
    loadFromDir(storage + "/outbox/");

    const std::string wp = cocos2d::FileUtils::getInstance()->getWritablePath();
    if (!wp.empty() && wp != storage) {
        loadFromDir(wp + "/replays/");
        loadFromDir(wp + "/outbox/");
    }
    loadReferences();
}

// -----------------------------------------------------------------------------
// 24. ReplayManager::ReplayManager()
// -----------------------------------------------------------------------------
ReplayManager::ReplayManager()
    : m_recordInterval(1.0f),
      m_lastRecordTime(-1.0f),
      m_pad08(0u) {
    loadLocalReplays();
    detail::gameServerAddOnConnectListener([this]() { handleInbox(); });
    handleInbox();
}

// -----------------------------------------------------------------------------
// 25. ReplayManager::getPersonalBest(string)
// -----------------------------------------------------------------------------
std::shared_ptr<::Replay> ReplayManager::getPersonalBest(std::string levelId) {
    auto it = m_alltimeBests.find(levelId);
    if (it == m_alltimeBests.end()) {
        return nullptr;
    }
    return it->second;
}

// -----------------------------------------------------------------------------
// 26. ReplayManager::getPersonalBestWithVehicle(string, string)
// -----------------------------------------------------------------------------
std::shared_ptr<::Replay> ReplayManager::getPersonalBestWithVehicle(std::string levelId,
                                                                    std::string vehicleId) {
    auto outerIt = m_vehicleBests.find(vehicleId);
    if (outerIt != m_vehicleBests.end()) {
        auto innerIt = outerIt->second.find(levelId);
        if (innerIt != outerIt->second.end()) {
            return innerIt->second;
        }
    }
    return nullptr;
}

// -----------------------------------------------------------------------------
// 27. ReplayManager::cancelStoreReplay(int)
// -----------------------------------------------------------------------------
void ReplayManager::cancelStoreReplay(int32_t reqId) {
    m_storeCallbacks.erase(reqId);
}

// -----------------------------------------------------------------------------
// 28. ReplayManager::replayStored(string, int, RequestStatus)
// -----------------------------------------------------------------------------
void ReplayManager::replayStored(std::string id, int32_t reqId, int32_t status) {
    cocos2d::log("replayStored: %d", reqId);

    auto cbIt = m_storeCallbacks.find(reqId);
    if (cbIt != m_storeCallbacks.end()) {
        auto cb = cbIt->second;
        if (!cb) {
            throw std::bad_function_call();
        }
        cb(id, reqId, status);
        m_storeCallbacks.erase(reqId);
    }

    if (status == 1) {
        cocos2d::log("OK");
        auto inboxIt = m_pendingInbox.find(reqId);
        if (inboxIt != m_pendingInbox.end()) {
            moveFromInbox(inboxIt->second);
            m_pendingInbox.erase(inboxIt);
        }
    } else {
        cocos2d::log("STORE REPLAY FAILED");
    }
}

// -----------------------------------------------------------------------------
// 29. ReplayManager::fetchWcRaceReplaysToCache(string, string, float, vector<string>&)
//
// -----------------------------------------------------------------------------
void ReplayManager::fetchWcRaceReplaysToCache(std::string levelId, std::string vehicleId,
                                              float difficulty, std::vector<std::string>& exclude) {
    LevelDefinition* level = LevelManager::getInstance().getLevelDefinitionById(levelId.c_str());
    if (level == nullptr) {
        return;
    }

    ReplayCacheItem item;
    item.levelId    = levelId;
    item.vehicleId  = vehicleId;
    item.difficulty = difficulty;
    item.rank       = PlayerInfo::getInstance().getWcRank();
    item.status     = 0;

    cocos2d::log("Refresh cache for level %s, vehicle %s at rank %f",
                 levelId.c_str(), vehicleId.c_str(), static_cast<double>(item.rank));

    m_wcCache[levelId] = item;

    auto cb = [this](std::shared_ptr<::WCRace> wc, int32_t rId, int32_t st) {
        cacheUpdated(std::move(wc), rId, st);
    };

    int32_t reqId = -1;
    if (!exclude.empty()) {
        reqId = detail::gameServerGetWcRaceReplays(levelId, vehicleId, difficulty, exclude, level->type, cb);
    } else {
        std::vector<std::string> emptyVec;
        reqId = detail::gameServerGetWcRaceReplays(levelId, vehicleId, difficulty, emptyVec, level->type, cb);
    }

    if (reqId == -1) {
        m_wcCache.erase(levelId);
    } else {
        m_wcCache[levelId].requestId = reqId;
    }
}

// -----------------------------------------------------------------------------
// 30. ReplayManager::popFromCache(string, string, float)
// -----------------------------------------------------------------------------
std::shared_ptr<::WCRace> ReplayManager::popFromCache(std::string levelId,
                                                      std::string vehicleId,
                                                      float /*difficulty*/) {
    ReplayCacheItem& item = m_wcCache[levelId];
    if (item.status == 0 || item.rank < 0.0f || item.vehicleId != vehicleId) {
        return nullptr;
    }

    cocos2d::log("Popping level %s, vehicle %s", item.levelId.c_str(), item.vehicleId.c_str());

    std::shared_ptr<::WCRace> res = item.wcRace;
    if (res != nullptr) {
        const float curRank   = PlayerInfo::getInstance().getWcRank();
        const float deltaRank = curRank - item.rank;
        for (int i = 0; i < res->racefinishwcranks_size(); ++i) {
            const float tweaked = res->racefinishwcranks(i) + deltaRank;
            cocos2d::log("Cached finish rank with tweak %f", static_cast<double>(tweaked));
            res->set_racefinishwcranks(i, tweaked);
        }
    }

    m_wcCache.erase(levelId);
    return res;
}

// -----------------------------------------------------------------------------
// 31. ReplayManager::getWcRaceReplays(string, string, float, vector<string>&, cb)
//
// -----------------------------------------------------------------------------
int32_t ReplayManager::getWcRaceReplays(std::string levelId, std::string vehicleId,
                                        float difficulty, std::vector<std::string>& exclude,
                                        WcRaceCallback cb) {
    LevelDefinition* level = LevelManager::getInstance().getLevelDefinitionById(levelId.c_str());
    if (level == nullptr) {
        auto empty = std::make_shared<::WCRace>();
        if (!cb) {
            throw std::bad_function_call();
        }
        cb(empty, -1, 2);
        return -1;
    }

    auto cached = popFromCache(levelId, vehicleId, difficulty);
    if (cached != nullptr) {
        cocos2d::log("Using cached replays");
        if (!cb) {
            throw std::bad_function_call();
        }
        cb(cached, 0, 1);
        return -1;
    }

    if (!exclude.empty()) {
        return detail::gameServerGetWcRaceReplays(levelId, vehicleId, difficulty, exclude, level->type, std::move(cb));
    }
    std::vector<std::string> emptyVec;
    return detail::gameServerGetWcRaceReplays(levelId, vehicleId, difficulty, emptyVec, level->type, std::move(cb));
}

// -----------------------------------------------------------------------------
// 32. ReplayManager::getPersonalBestsForLevel(string)
// -----------------------------------------------------------------------------
std::vector<std::shared_ptr<::Replay>> ReplayManager::getPersonalBestsForLevel(std::string levelId) {
    std::vector<std::shared_ptr<::Replay>> result;
    for (const auto& outer : m_vehicleBests) {
        auto it = outer.second.find(levelId);
        if (it != outer.second.end()) {
            result.push_back(it->second);
        }
    }
    std::sort(result.begin(), result.end(),
              static_cast<bool(*)(const std::shared_ptr<::Replay>&,
                                  const std::shared_ptr<::Replay>&) noexcept>(DistanceSortPredicate));
    return result;
}

// -----------------------------------------------------------------------------
// 33. ReplayManager::dumpToFile(string, shared_ptr<Replay>)
// -----------------------------------------------------------------------------
void ReplayManager::dumpToFile(std::string path, std::shared_ptr<::Replay> replay) {
    if (!replay || !replay->has_framedata() || replay->framedata().frames_size() == 0) {
        return;
    }

    std::error_code ec;
    const std::filesystem::path parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
    }

    std::ofstream ofs(path, std::ios::binary);
    if (!ofs.is_open()) {
        cocos2d::log("dumpToFile: failed to open %s", path.c_str());
        return;
    }

    ::FrameData* rdata = replay->mutable_framedata();
    const int rdataSz = static_cast<int>(rdata->ByteSizeLong());
    std::vector<unsigned char> rawBuf(static_cast<size_t>(rdataSz));
    if (rdataSz > 0) {
        (void)rdata->SerializeToArray(rawBuf.data(), rdataSz);
    }

    unsigned char* compBuf = nullptr;
    unsigned long compLen  = 0;
    Utils::compressData(rawBuf.data(), rdataSz, &compBuf, compLen);

    replay->clear_framedata();
    if (compBuf != nullptr) {
        replay->set_zippedframedata(compBuf, static_cast<size_t>(compLen));
        std::free(compBuf);
    }

    const int fullSz = static_cast<int>(replay->ByteSizeLong());
    std::vector<char> fullBuf(static_cast<size_t>(fullSz));
    if (fullSz > 0) {
        (void)replay->SerializeToArray(fullBuf.data(), fullSz);
        ofs.write(fullBuf.data(), fullSz);
    }
}

// -----------------------------------------------------------------------------
// 34. ReplayManager::storeBest(shared_ptr<Replay>)
// -----------------------------------------------------------------------------
void ReplayManager::storeBest(std::shared_ptr<::Replay> replay) {
    if (!replay) {
        return;
    }

    auto& vehSlot = m_vehicleBests[replay->vehicle()][replay->levelid()];
    if (vehSlot && !isReplayBetter(replay, vehSlot)) {
        cocos2d::log("KEEPING BETTER VEHICLE PB");
        return;
    }

    cocos2d::log("NEW BEST");

    cocos2d::FileUtils* fu = cocos2d::FileUtils::getInstance();
    const std::string replaysPath = buildReplayPath("/replays/", *replay);
    if (fu->isFileExist(replaysPath)) {
        cocos2d::log("REMOVING OLD RECORD");
        fu->removeFile(replaysPath);
    }

    const std::string outboxPath = buildReplayPath("/outbox/", *replay);
    dumpToFile(outboxPath, replay);

    vehSlot = replay;
    if (isAllTimeBest(replay)) {
        cocos2d::log("NEW ALLTIME BEST");
        m_alltimeBests[replay->levelid()] = replay;
    } else {
        cocos2d::log("NEW VEHICLE BEST");
    }
}

// -----------------------------------------------------------------------------
// 35. ReplayManager::storeDivisionRaceReplay(shared_ptr<Replay>, LevelType, cb)
//
// -----------------------------------------------------------------------------
int32_t ReplayManager::storeDivisionRaceReplay(std::shared_ptr<::Replay> replay,
                                               LevelType levelType,
                                               StoreReplayCallback cb) {
    if (!replay) {
        return -1;
    }

    cocos2d::log("storeDivisionRaceReplay: %s", replay->levelid().c_str());

    const bool isAdv = (levelType == LevelType::Distance);
    const int32_t reqId = detail::gameServerStoreReplay(
        replay, isAdv,
        [this](std::string id, int32_t rId, int32_t st) { replayStored(std::move(id), rId, st); },
        2);

    if (cb) {
        if (reqId > 0) {
            m_storeCallbacks[reqId] = std::move(cb);
        } else {
            cb("", -1, 2);
        }
    }

    auto pb = getPersonalBestWithVehicle(replay->levelid(), replay->vehicle());
    bool shouldStore = false;
    if (isAdv) {
        shouldStore = (!pb) || (pb->distance() < replay->distance());
    } else if (replay->finishingstatus() == 0) {
        shouldStore = (!pb) || (pb->time() > replay->time());
    }

    if (shouldStore) {
        storeBest(replay);
        m_pendingInbox[reqId] = replay->levelid() + "_" + replay->vehicle();
    }

    return reqId;
}

// -----------------------------------------------------------------------------
// 36. ReplayManager::storeTimeTrialReplay(shared_ptr<Replay>)
// -----------------------------------------------------------------------------
void ReplayManager::storeTimeTrialReplay(std::shared_ptr<::Replay> replay) {
    if (!replay) {
        return;
    }

    cocos2d::log("storeTimeTrialReplay: %s", replay->levelid().c_str());

    const int32_t reqId = detail::gameServerStoreTimeTrialReplay(
        replay, 0,
        [this](std::string id, int32_t rId, int32_t st) { replayStored(std::move(id), rId, st); });

    auto pb = getPersonalBestWithVehicle(replay->levelid(), replay->vehicle());
    if (replay->finishingstatus() == 0 && (!pb || pb->time() > replay->time())) {
        storeBest(replay);
        m_pendingInbox[reqId] = replay->levelid() + "_" + replay->vehicle();
    }
}

// -----------------------------------------------------------------------------
// Realized detail::* hook declared in CustomizationAndMeta.h
// -----------------------------------------------------------------------------
namespace detail {

std::shared_ptr<::Replay> replayManagerGetPersonalBest(const std::string& levelId) {
    return ReplayManager::getInstance().getPersonalBest(levelId);
}

} // namespace detail

} // namespace hcr2
