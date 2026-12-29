#pragma once
// ============================================================================
// Phase 2 PC Native Header: PlayerInfo
// 1:1 mechanical PC port from src/game/data/player/PlayerInfo.cpp
// ============================================================================

#include "hcr2/Enums.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2_messages.pb.h"

#include <math/Vec2.h>

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hcr2 {

class PlayerInfo {
public:
    static PlayerInfo& getInstance();

    PlayerInfo();
    ~PlayerInfo();

    PlayerInfo(const PlayerInfo&) = delete;
    PlayerInfo& operator=(const PlayerInfo&) = delete;

    // ------------------------------------------------------------------------
    // Lifecycle, Persistence & Storage
    // ------------------------------------------------------------------------
    void init();
    void postInit();
    void loadGameStatus(bool writeBackup = true);
    bool load(const std::string& filePath, bool writeBackup = false);
    void initMaps();
    void saveMaps();
    bool save();
    bool saveToFile(const std::string& filePath);
    void resetProgress();

    void setStorageDirectory(const std::string& dir);
    const std::string& getStorageDirectory() const noexcept { return m_storageDir; }

    std::shared_ptr<::GameStatus> getGameStatus() const { return m_gameStatus; }
    void changed();

    // ------------------------------------------------------------------------
    // Simple Protobuf Getters, Setters & Currency/XP
    // ------------------------------------------------------------------------
    bool               isWorldEnabled() const noexcept;
    const std::string& getPlayerName() const;
    void               setPlayerName(const std::string& name);
    const std::string& getPlayerId() const;
    void               setPlayerId(const std::string& id);
    const std::string& getPlayerFlag() const;
    void               setPlayerFlag(const std::string& flag);

    float   getLastRaceTimestamp() const;
    void    setLastRaceTimestamp(float ts);
    float   getWcRank() const;
    void    setWcRank(float rank);

    int32_t getDiamonds() const;
    int32_t getGems() const { return getDiamonds(); }
    bool    useDiamonds(int32_t amount);
    void    addDiamonds(int32_t amount, bool animate = true, cocos2d::Vec2 pos = cocos2d::Vec2::ZERO);

    int32_t getCoins() const;
    bool    useCoins(int32_t amount);
    void    addCoins(int32_t amount, bool animate = true, cocos2d::Vec2 pos = cocos2d::Vec2::ZERO);

    int32_t getLadderPoints() const;
    void    setLadderPoints(int32_t points);

    int32_t getDailyMissionsFilledTimeStamp() const;
    void    setDailyMissionsFilledTimeStamp(int32_t ts);
    int32_t getDailyMissionChangesFilledTimeStamp() const;
    void    setDailyMissionChangesFilledTimeStamp(int32_t ts);
    int32_t getAvailableDailyMissionChanges() const;
    void    setAvailableDailyMissionChanges(int32_t count);

    int32_t getCloudSaveVersion() const;
    void    setCloudSaveVersion(int32_t version);

    int32_t getPlayerXp() const;
    void    addPlayerXp(int32_t delta);
    int32_t getPlayerLevel() const;
    int32_t getPlayerLevelWithXp(int32_t xp) const;
    float   getPlayerLevelProgress() const;
    float   getPlayerLevelProgressWithXp(int32_t xp) const;

    int32_t getUnlockedCupCount() const;
    int32_t getOwnedWorldCount() const;
    int32_t getAllowedLevelTier() const;
    void    setAllowedLevelTier(int32_t tier);

    int32_t getChips() const;
    void    setChips(int32_t chips);

    bool    isFreeUpgradeAvailable() const;
    void    resetFreeUpgrade();

    // ------------------------------------------------------------------------
    // Persistent Settings & Vehicle Selection Accessors
    // ------------------------------------------------------------------------
    bool        allVehiclesUnlocked() const noexcept { return debugModeEnabled; }
    int32_t     getSelectedVehicleIndex() const noexcept { return selectedCar; }
    void        setSelectedVehicleIndex(int32_t index) noexcept { selectedCar = index; }
    std::string getSelectedVehicleId() const;
    void        setSelectedVehicleId(const std::string& vehicleId);

    Language    getLanguage() const noexcept { return static_cast<Language>(language); }
    void        setLanguage(Language lang) noexcept { language = static_cast<int32_t>(lang); }

    // ------------------------------------------------------------------------
    // RepeatedPtrField Lookups & Mutators
    // ------------------------------------------------------------------------
    float getQualifyTime(const std::string& levelId) const;
    void  setQualifyTime(const std::string& levelId, float time);

    float getTournamentRaceTime(const std::string& tournamentId, const std::string& levelId) const;
    void  setTournamentRaceTime(const std::shared_ptr<::Replay>& replay);

    ::TournamentPlayerStatus* getActiveTournament(const std::string& tournamentId);
    void setActiveTournament(const std::string& tournamentId,
                             const std::shared_ptr<::TournamentPlayerStatus>& status);
    void removeActiveTournament(const std::string& tournamentId);
    void removeAllActiveTournaments();

    int32_t getDailyPoints(const std::string& levelId) const;
    void    setDailyPoints(const std::string& levelId, int32_t points);

    ::VehicleStatus*       getVehicleStatus(const std::string& vehicleId);
    const ::VehicleStatus* getVehicleStatus(const std::string& vehicleId) const;
    ::VehicleStatus*       getCurrentVehicleStatus();
    const ::VehicleStatus* getCurrentVehicleStatus() const;
    bool                   isOwnedVehicle(const std::string& vehicleId) const;

    bool isOwnedWorld(const std::string& worldId) const;
    void addOwnedWorld(const std::string& worldId);

    bool isUnlockedVehicle(const std::string& vehicleId) const;
    void vehicleUnlocked(const std::string& vehicleId);

    int32_t getStarsForLevel(const std::string& levelId) const;
    int32_t getAllStars() const;
    void    setStars(const std::string& levelId, int32_t stars);

    int32_t getDivisionForLevel(const std::string& levelId) const;
    void    setDivision(const std::string& levelId, int32_t division);

    bool    isUnlocked(::Unlock::Type type, const std::string& id) const;
    int32_t getUnlockState(::Unlock::Type type, const std::string& id) const;
    void    addUnlock(::Unlock::Type type, const std::string& id);
    void    newUnlockShown(::Unlock::Type type, const std::string& id);

    float getDistanceHighscore(const std::string& levelId, const std::string& vehicleId = "") const;
    void  setDistanceHighscore(const std::string& levelId, const std::string& vehicleId, float distance);

    void                     addRecentChallenge(const std::string& challengeId);
    void                     removeRecentChallenge(const std::string& challengeId);
    std::vector<std::string> getRecentChallenges() const;

    // ------------------------------------------------------------------------
    // Gameplay Stats & Achievements
    // ------------------------------------------------------------------------
    void addAirtime(float dt);
    void addWheelieTime(float dt);
    void addRaceStart();
    void addDistanceStart();
    void addRaceFinished();
    void addCoinCollected();
    void addFuelCollected();
    void addFlip();
    void addBackflip();
    void addNeckflip();
    void addTotalDistance(float dist);
    void addRaceVictory();
    void addCupVictory();

    ::Achievement* getAchievement(int32_t achievementId);
    void           unlockAchievement(::Achievement* ach);
    void           unlockAchievement(int32_t achievementId);
    void           addAchievementSteps(int32_t achievementId, int32_t steps);
    void           addAchievementSteps(AchievementType type, int32_t steps);

    // ------------------------------------------------------------------------
    // Vehicles, Upgrades & Customizations
    // ------------------------------------------------------------------------
    int32_t          getVehiclePValue(const std::string& vehicleId) const;
    int32_t          getVehicleMaxPValue(const std::string& vehicleId) const;
    ::UpgradeStatus* getUpgradeStatus(const std::string& vehicleId, const std::string& upgradeId);
    bool             isVehicleFullyUpgraded(const std::string& vehicleId);
    int32_t          getUpgradeLevel(const std::string& vehicleId, const std::string& upgradeId);
    void             vehiclePurchased(const std::string& vehicleId);

    ::DriverCustomization*               getDriverCustomization();
    std::map<std::string, std::string>   getDriverSprites();
    void                                 setDefaultDriver();
    std::map<std::string, std::string>&  getCarCustomization();
    std::map<std::string, std::string>&  getCarCustomization(const std::string& vehicleId);
    std::map<std::string, std::string>   getVehicleSprites(const std::string& vehicleId);

    // ------------------------------------------------------------------------
    // Missions
    // ------------------------------------------------------------------------
    std::shared_ptr<::MissionStatus>              getCompletedMission(const std::string& missionId) const;
    void                                          setCompletedMission(const std::shared_ptr<::MissionStatus>& mission);
    std::shared_ptr<::MissionStatus>              getCompletedDailyMission(const std::string& missionId) const;
    void                                          setCompletedDailyMission(const std::shared_ptr<::MissionStatus>& mission);
    std::shared_ptr<::MissionStatus>              getActiveDailyMission(const std::string& missionId) const;
    void                                          setActiveDailyMission(const std::shared_ptr<::MissionStatus>& mission);
    void                                          removeActiveDailyMission(const std::string& missionId);
    std::vector<std::shared_ptr<::MissionStatus>> getActiveDailyMissions() const;
    std::shared_ptr<::MissionStatus>              getActiveMission(const std::string& levelId) const;
    void                                          setActiveMission(const std::string& levelId,
                                                                   const std::shared_ptr<::MissionStatus>& mission);
    void                                          removeActiveMission(const std::string& levelId);
    void                                          missionMapToRepeated();

    // ------------------------------------------------------------------------
    // Mode Locks
    // ------------------------------------------------------------------------
    bool isRaceModeLocked() const;

    // ------------------------------------------------------------------------
    // Public fields mirroring PlayerInfoLayoutExt (0x00..0x8F)
    // ------------------------------------------------------------------------
    int32_t selectedCar             = 0;
    int32_t selectedGameMode        = 1;
    int32_t startupCount            = 0;
    bool    flag14                  = false;
    bool    adFree                  = false;
    bool    facebookLikeRewarded    = false;
    bool    facebookLoginRewarded   = false;
    int32_t videoAdsEnabled         = 1;
    int32_t everyplayEnabled        = 1;
    bool    autoSignInGameServices  = false;
    bool    flag21                  = true;
    bool    flag22                  = true;
    bool    debugModeEnabled        = false;
    bool    flag24                  = false;
    bool    flag25                  = false;
    int32_t previousNumberOfFriends = 0;
    int32_t lastSyncTimestamp       = 0;
    int32_t language                = 0;

    std::vector<std::function<void(PlayerInfo*)>>                                   onChanged;
    std::vector<std::function<void(PlayerInfo*, int32_t, bool, cocos2d::Vec2)>>     onCoinsAdded;
    std::vector<std::function<void(PlayerInfo*, int32_t, bool, cocos2d::Vec2)>>     onDiamondsAdded;

    std::map<std::string, std::shared_ptr<::MissionStatus>>           activeMissions;
    std::map<std::string, std::map<std::string, std::string>>         vehicleCustomizations;

private:
    std::shared_ptr<::MissionStatus> getFromMissionVector(
        const google::protobuf::RepeatedPtrField<::MissionStatus>& rpf,
        const std::string& missionId) const;
    void setToMissionVector(
        google::protobuf::RepeatedPtrField<::MissionStatus>* rpf,
        const std::shared_ptr<::MissionStatus>& src);

    std::shared_ptr<::GameStatus> m_gameStatus;
    std::string                   m_storageDir = "userdata";
    bool                          m_readOnly   = false;
};

} // namespace hcr2
