#pragma once

#include <string>
#include <vector>

struct sqlite3;

namespace skyline {

struct MissionDefinition {
    std::string missionId;
    std::string nextMissionId;
    int season = 0;
    int level = 0;
};

struct PlayerProgressState {
    int levelCompleted[3][10] = {};
    int taskCompleted[3][10] = {};
    int missionRewardsPaid[3][10] = {};
    int inProgress[3][10] = {};
    int tokens = 0;
    int upgrades[2][4] = {};
    int glowUpgrades[2] = {};
};

// -1 preserves the character's authored default; 0..5 selects a saved palette color.
struct PlayerAppearanceState {
    int nayaHairColor = -1;
    int nayaOutfitColor = -1;
    int solHairColor = -1;
    int solOutfitColor = -1;
};

struct PlayerProfileSummary {
    std::string gameId;
    std::string playerName;
    std::string createdAt;
    std::string lastPlayedAt;
    int age = 0;
};

struct PlayerAchievementRecord {
    std::string achievementId;
    std::string missionId;
    std::string achievementValue;
    std::string earnedAt;
};

struct MissionRecordSummary {
    bool found = false;
    int completionCount = 0;
    double bestDistance = 0.0;
    int bestStars = 0;
    double bestCompletionTime = 0.0;
    int bestCollectibles = 0;
    int bestScore = 0;
};

struct MissionRunRecord {
    bool found = false;
    double distance = 0.0;
    int stars = 0;
    double completionTime = 0.0;
    int collectibles = 0;
    int score = 0;
    bool assistanceUsed = false;
    std::string completedAt;
    MissionRecordSummary personalBest;
};

class PlayerDatabase {
public:
    PlayerDatabase();
    ~PlayerDatabase();

    PlayerDatabase(const PlayerDatabase&) = delete;
    PlayerDatabase& operator=(const PlayerDatabase&) = delete;

    static bool DefaultLocalAppDataPath(std::wstring& path, std::string& error);
    static bool NormalizeAndValidateName(const std::string& input,
                                         std::string& normalized,
                                         std::string& error);
    static bool ValidateAge(int age, std::string& error);

    bool OpenLocalAppData(std::string& error);
    bool Open(const std::wstring& path, std::string& error);
    bool IsOpen() const;
    void Close();

    const std::wstring& DatabasePath() const;
    const std::wstring& LastBackupPath() const;
    int DetectedSchemaVersion() const;
    int SchemaVersion() const;
    int LastSqliteErrorCode() const;
    const std::string& InitializationStage() const;
    const std::string& CompatibilityDecision() const;
    const std::string& BackupResult() const;
    bool RecoveryAttempted() const;
    bool MutationCommitted() const;

    bool FindProfiles(const std::string& normalizedName,
                      std::vector<PlayerProfileSummary>& profiles,
                      std::string& error);
    bool CreateProfile(const std::string& normalizedName, int age,
                       const std::vector<MissionDefinition>& missions,
                       const PlayerProgressState& legacyProgress,
                       PlayerProfileSummary& profile,
                       PlayerProgressState& initialProgress,
                       bool& importedLegacyProgress,
                       std::string& error);
    bool ResumeProfile(const std::string& gameId, int enteredAge,
                       const std::vector<MissionDefinition>& missions,
                       PlayerProfileSummary& profile,
                       PlayerProgressState& progress,
                       std::vector<PlayerAchievementRecord>& achievements,
                       std::string& error);
    bool ListAchievements(const std::string& gameId,
                          std::vector<PlayerAchievementRecord>& achievements,
                          std::string& error);
    bool SaveProgression(const std::string& gameId,
                         const std::vector<MissionDefinition>& missions,
                         const PlayerProgressState& progress,
                         std::string& error);
    bool LoadAppearance(const std::string& gameId,
                        PlayerAppearanceState& appearance,
                        std::string& error);
    bool SaveAppearance(const std::string& gameId,
                        const PlayerAppearanceState& appearance,
                        std::string& error);
    bool BeginMission(const std::string& gameId, const std::string& missionId,
                      const std::string& runId,
                      const std::vector<MissionDefinition>& missions,
                      PlayerProgressState& progress,
                      std::string& error);
    bool RecordMissionCheckpoint(const std::string& gameId, const std::string& missionId,
                                 std::string& error);
    bool RecordMissionFailure(const std::string& gameId, const std::string& missionId,
                              std::string& error);
    bool CreateRunId(std::string& runId, std::string& error);
    bool CompleteMission(const std::string& gameId, const std::string& runId,
                         const std::string& missionId, const std::string& nextMissionId,
                         double bestDistance, int bestStars, bool bonusEarned,
                         double completionTime, int collectibles, int score,
                         bool difficultyAssistanceUsed,
                         const std::vector<MissionDefinition>& missions,
                         const PlayerProgressState& resultingProgress,
                         std::string& error);
    bool ReadMissionRecord(const std::string& gameId, const std::string& missionId,
                           MissionRecordSummary& record, std::string& error);
    bool ReadMissionRun(const std::string& gameId, const std::string& runId,
                        const std::string& missionId, MissionRunRecord& record,
                        std::string& error);

private:
    sqlite3* db_;
    std::wstring databasePath_;
    std::wstring lastBackupPath_;
    int detectedSchemaVersion_;
    int schemaVersion_;
    int lastSqliteErrorCode_;
    std::string initializationStage_;
    std::string compatibilityDecision_;
    std::string backupResult_;
    bool recoveryAttempted_;
    bool mutationCommitted_;

    bool Execute(const char* sql, std::string& error);
    bool ReadProgress(const std::string& gameId,
                      const std::vector<MissionDefinition>& missions,
                      PlayerProgressState& progress,
                      std::string& error);
    bool ReadProfile(const std::string& gameId, PlayerProfileSummary& profile,
                     std::string& error);
    bool ReadAchievements(const std::string& gameId,
                          std::vector<PlayerAchievementRecord>& achievements,
                          std::string& error);
    bool WriteProfileState(const std::string& gameId,
                           const std::vector<MissionDefinition>& missions,
                           const PlayerProgressState& progress,
                           bool initializeMissionHistory,
                           std::string& error);
    bool InsertAchievement(const std::string& gameId,
                           const std::string& achievementId,
                           const std::string& missionId,
                           const std::string& value,
                           std::string& error);
};

} // namespace skyline
