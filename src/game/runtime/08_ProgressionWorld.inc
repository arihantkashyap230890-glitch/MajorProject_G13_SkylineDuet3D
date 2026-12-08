// GAME PROGRESSION & CONFIGURATION
// ============================================================================
struct ProgressionFileHeader {
    unsigned int magic;
    unsigned int version;
};

struct SavedAudioSettingsHeader {
    unsigned int magic;
    unsigned int version;
};

struct SavedAudioSettingsV1 {
    unsigned int magic;
    unsigned int version;
    float masterVolume;
    float musicVolume;
    float ambientVolume;
    float sfxVolume;
    float uiVolume;
    unsigned char muted;
};

struct SavedAudioSettingsV2 {
    unsigned int magic;
    unsigned int version;
    float masterVolume;
    float musicVolume;
    float ambientVolume;
    float sfxVolume;
    float uiVolume;
    float voiceVolume;
    unsigned char muted;
};

struct SavedMissionProgressV1 {
    unsigned int magic;
    unsigned int version;
    unsigned char rewardPaid[3][10];
};

static const unsigned int SAVED_AUDIO_SETTINGS_MAGIC = 0x53444153; // "SDAS"
static const unsigned int SAVED_AUDIO_SETTINGS_VERSION = 2;
static const unsigned int PROGRESSION_FILE_MAGIC = 0x47504453; // On-disk bytes: "SDPG"
static const unsigned int PROGRESSION_FILE_VERSION = 1;
static const unsigned int SAVED_MISSION_PROGRESS_MAGIC = 0x4D505344; // "DSPM"
static const unsigned int SAVED_MISSION_PROGRESS_VERSION = 1;

static char* trimConfigText(char* text) {
    while (*text && std::isspace(static_cast<unsigned char>(*text))) ++text;
    char* end = text + strlen(text);
    while (end > text && std::isspace(static_cast<unsigned char>(end[-1]))) --end;
    *end = '\0';
    return text;
}

static bool configTextEqualsIgnoreCase(const char* left, const char* right) {
    if (!left || !right) return false;
    while (*left && *right) {
        if (std::tolower(static_cast<unsigned char>(*left)) != std::tolower(static_cast<unsigned char>(*right))) return false;
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

static bool parseConfigFloat(const char* text, float& value) {
    if (!text) return false;
    char* end = nullptr;
    double parsed = strtod(text, &end);
    if (end == text || !std::isfinite(parsed)) return false;
    while (*end && std::isspace(static_cast<unsigned char>(*end))) ++end;
    if (*end) return false;
    value = clampf(static_cast<float>(parsed), 0.0f, 1.0f);
    return true;
}

static void saveRuntimeConfig() {
    const std::string tempPath = runtimeDataPath("config\\settings.ini.tmp");
    const std::string settingsPath = runtimeDataPath("config\\settings.ini");
    if (tempPath.empty() || settingsPath.empty()) {
        LogError("[Config] Cannot save settings: no writable data directory is available.\n");
        return;
    }

    FILE* f = fopen(tempPath.c_str(), "wb");
    if (!f) {
        LogError("[Config] Cannot create temporary settings file; existing settings were preserved.\n");
        return;
    }
    bool writeOk = fprintf(f,
        "# Skyline Duet 3D settings. Unknown keys are ignored.\n"
        "version=1\n"
        "master_volume=%.3f\n"
        "music_volume=%.3f\n"
        "ambient_volume=%.3f\n"
        "sfx_volume=%.3f\n"
        "ui_volume=%.3f\n"
        "voice_volume=%.3f\n"
        "muted=%d\n",
        gVoice.masterVolume, gVoice.musicVolume, gVoice.ambientVolume,
        gVoice.sfxVolume, gVoice.uiVolume, gVoice.voiceVolume,
        gVoice.audioMuted ? 1 : 0) > 0;
    if (writeOk && fflush(f) != 0) writeOk = false;
    if (fclose(f) != 0) writeOk = false;

    if (!writeOk || !MoveFileExA(tempPath.c_str(), settingsPath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        _unlink(tempPath.c_str());
        LogError("[Config] Settings write or replace failed; existing settings were preserved.\n");
    }
}

static void loadRuntimeConfig() {
    const std::string settingsPath = runtimeDataPath("config\\settings.ini");
    if (settingsPath.empty()) {
        LogStartup("[Config] Settings unavailable: no writable data directory is available.\n");
        return;
    }

    FILE* f = fopen(settingsPath.c_str(), "rb");
    if (!f) {
        saveRuntimeConfig();
        LogStartup("[Config] Settings file missing; generated defaults from current audio settings.\n");
        return;
    }

    float master = gVoice.masterVolume;
    float music = gVoice.musicVolume;
    float ambient = gVoice.ambientVolume;
    float sfx = gVoice.sfxVolume;
    float ui = gVoice.uiVolume;
    float voice = gVoice.voiceVolume;
    bool muted = gVoice.audioMuted;
    bool supportedVersion = true;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        char* entry = trimConfigText(line);
        if (!entry[0] || entry[0] == '#' || entry[0] == ';') continue;
        char* equals = strchr(entry, '=');
        if (!equals) continue;
        *equals = '\0';
        char* key = trimConfigText(entry);
        char* value = trimConfigText(equals + 1);
        if (strcmp(key, "version") == 0) {
            if (strcmp(value, "1") != 0) supportedVersion = false;
            continue;
        }

        float parsed = 0.0f;
        if (strcmp(key, "master_volume") == 0) {
            if (parseConfigFloat(value, parsed)) master = parsed;
            else LogWarning("[Config] Invalid master_volume; using a safe default.\n");
        } else if (strcmp(key, "music_volume") == 0) {
            if (parseConfigFloat(value, parsed)) music = parsed;
            else LogWarning("[Config] Invalid music_volume; using a safe default.\n");
        } else if (strcmp(key, "ambient_volume") == 0) {
            if (parseConfigFloat(value, parsed)) ambient = parsed;
            else LogWarning("[Config] Invalid ambient_volume; using a safe default.\n");
        } else if (strcmp(key, "sfx_volume") == 0) {
            if (parseConfigFloat(value, parsed)) sfx = parsed;
            else LogWarning("[Config] Invalid sfx_volume; using a safe default.\n");
        } else if (strcmp(key, "ui_volume") == 0) {
            if (parseConfigFloat(value, parsed)) ui = parsed;
            else LogWarning("[Config] Invalid ui_volume; using a safe default.\n");
        } else if (strcmp(key, "voice_volume") == 0) {
            if (parseConfigFloat(value, parsed)) voice = parsed;
            else LogWarning("[Config] Invalid voice_volume; using a safe default.\n");
        } else if (strcmp(key, "muted") == 0) {
            if (strcmp(value, "1") == 0 || configTextEqualsIgnoreCase(value, "true")) muted = true;
            else if (strcmp(value, "0") == 0 || configTextEqualsIgnoreCase(value, "false")) muted = false;
            else LogWarning("[Config] Invalid muted value; using a safe default.\n");
        }
    }
    bool readOk = ferror(f) == 0;
    fclose(f);
    if (!readOk) {
        LogError("[Config] Settings read failed; keeping current defaults.\n");
        return;
    }
    if (!supportedVersion) {
        LogWarning("[Config] Unsupported settings version; preserved file and kept current defaults.\n");
        return;
    }

    gVoice.SetMasterAudioVolume(master);
    gVoice.SetMusicCategoryVolume(music);
    gVoice.SetAmbientCategoryVolume(ambient);
    gVoice.SetSFXCategoryVolume(sfx);
    gVoice.SetUICategoryVolume(ui);
    gVoice.SetVoiceCategoryVolume(voice);
    gVoice.SetMute(muted);
    LogStartup("[Config] External audio settings loaded.\n");
}

static void saveProgression() {
    if (gPlayerProfileSelected && !gActiveGameId.empty()) {
        std::string databaseError;
        if (!persistActivePlayerProgress(databaseError)) {
            LogError("[ProfileDB] Could not sync active profile state: %s\n", databaseError.c_str());
        }
    }
    const std::string tempPath = runtimeDataPath("saves\\progression.dat.tmp");
    const std::string savePath = runtimeDataPath("saves\\progression.dat");
    if (tempPath.empty() || savePath.empty()) {
        LogError("[Save] Could not resolve a writable save directory; existing progression was preserved.\n");
        return;
    }
    FILE* f = fopen(tempPath.c_str(), "wb");
    if (!f) {
        LogError("[Save] Could not open temporary progression file; existing save was preserved.\n");
        return;
    }

    bool writeOk = true;
    auto writeBlock = [&](const void* data, size_t elementSize, size_t count) {
        if (writeOk && fwrite(data, elementSize, count, f) != count) writeOk = false;
    };

    ProgressionFileHeader saveHeader = { PROGRESSION_FILE_MAGIC, PROGRESSION_FILE_VERSION };
    writeBlock(&saveHeader, sizeof(saveHeader), 1);
    writeBlock(gGame.levelCompleted, sizeof(gGame.levelCompleted), 1);
    writeBlock(gGame.taskCompleted, sizeof(gGame.taskCompleted), 1);
    writeBlock(&gGame.tokens, sizeof(gGame.tokens), 1);
    writeBlock(gGame.upgrades, sizeof(gGame.upgrades), 1); // Save upgrades

    // Save ghost data
    for (int s = 0; s < 3; ++s) {
        for (int l = 0; l < 10; ++l) {
            writeBlock(&gGhostRuns[s][l].bestTime, sizeof(float), 1);
            size_t frameCount = gGhostRuns[s][l].frames.size();
            writeBlock(&frameCount, sizeof(size_t), 1);
            if (frameCount > 0) {
                writeBlock(gGhostRuns[s][l].frames.data(), sizeof(GhostFrame), frameCount);
            }
        }
    }
    writeBlock(gGame.glowUpgrade, sizeof(gGame.glowUpgrade), 1);

    // Appending a tagged settings block preserves compatibility with saves
    // written before audio controls were exposed in the runtime.
    SavedAudioSettingsV2 audioSettings = {
        SAVED_AUDIO_SETTINGS_MAGIC,
        SAVED_AUDIO_SETTINGS_VERSION,
        gVoice.masterVolume,
        gVoice.musicVolume,
        gVoice.ambientVolume,
        gVoice.sfxVolume,
        gVoice.uiVolume,
        gVoice.voiceVolume,
        static_cast<unsigned char>(gVoice.audioMuted ? 1 : 0)
    };
    writeBlock(&audioSettings, sizeof(audioSettings), 1);

    SavedMissionProgressV1 missionProgress{};
    missionProgress.magic = SAVED_MISSION_PROGRESS_MAGIC;
    missionProgress.version = SAVED_MISSION_PROGRESS_VERSION;
    for (int season = 0; season < 3; ++season) {
        for (int level = 0; level < 10; ++level) {
            missionProgress.rewardPaid[season][level] = gGame.missionRewardsPaid[season][level] ? 1 : 0;
        }
    }
    writeBlock(&missionProgress, sizeof(missionProgress), 1);

    if (writeOk && fflush(f) != 0) writeOk = false;
    if (fclose(f) != 0) writeOk = false;

    if (!writeOk || !MoveFileExA(tempPath.c_str(), savePath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        _unlink(tempPath.c_str());
        LogError("[Save] Progression write or replace failed; existing save was preserved.\n");
    }
}

static void loadProgression() {
    auto resetProgressionDefaults = []() {
        memset(gGame.levelCompleted, 0, sizeof(gGame.levelCompleted));
        memset(gGame.taskCompleted, 0, sizeof(gGame.taskCompleted));
        memset(gGame.missionRewardsPaid, 0, sizeof(gGame.missionRewardsPaid));
        gGame.missionProgress = MissionProgress{};
        gGame.tokens = 0;
        memset(gGame.upgrades, 0, sizeof(gGame.upgrades));
        gGame.glowUpgrade[0] = 0;
        gGame.glowUpgrade[1] = 0;
        for (int s = 0; s < 3; ++s) {
            for (int l = 0; l < 10; ++l) {
                gGhostRuns[s][l].bestTime = 999999.0f;
                gGhostRuns[s][l].frames.clear();
            }
        }
    };

    resetProgressionDefaults();
    const std::string savePath = runtimeDataPath("saves\\progression.dat");
    FILE* f = savePath.empty() ? nullptr : fopen(savePath.c_str(), "rb");
    bool fromLegacyLocation = false;
    if (!f) {
        f = fopen("progression.dat", "rb");
        fromLegacyLocation = f != nullptr;
    }
    if (!f) return;

    ProgressionFileHeader saveHeader = {};
    bool hasVersionHeader = fread(&saveHeader, sizeof(saveHeader), 1, f) == 1 &&
                            saveHeader.magic == PROGRESSION_FILE_MAGIC;
    if (hasVersionHeader && saveHeader.version != PROGRESSION_FILE_VERSION) {
        fclose(f);
        LogWarning("[Save] Unsupported progression version %u; preserved file and using safe defaults.\n", saveHeader.version);
        return;
    }
    if (!hasVersionHeader && fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        LogError("[Save] Could not rewind legacy progression data; using safe defaults.\n");
        return;
    }

    unsigned char levelFlags[3][10] = {};
    unsigned char taskFlags[3][10] = {};
    int savedTokens = 0;
    int savedUpgrades[2][4] = {};
    bool valid = fread(levelFlags, sizeof(levelFlags), 1, f) == 1 &&
                 fread(taskFlags, sizeof(taskFlags), 1, f) == 1 &&
                 fread(&savedTokens, sizeof(savedTokens), 1, f) == 1 &&
                 fread(savedUpgrades, sizeof(savedUpgrades), 1, f) == 1;
    if (valid) {
        valid = savedTokens >= 0 && savedTokens <= 1000000000;
        for (int season = 0; season < 3 && valid; ++season) {
            for (int level = 0; level < 10; ++level) {
                if (levelFlags[season][level] > 1 || taskFlags[season][level] > 1) {
                    valid = false;
                    break;
                }
                gGame.levelCompleted[season][level] = levelFlags[season][level] != 0;
                gGame.taskCompleted[season][level] = taskFlags[season][level] != 0;
            }
        }
        for (int runner = 0; runner < 2 && valid; ++runner) {
            for (int stat = 0; stat < 4; ++stat) {
                if (savedUpgrades[runner][stat] < 0 || savedUpgrades[runner][stat] > 99) {
                    valid = false;
                    break;
                }
                gGame.upgrades[runner][stat] = savedUpgrades[runner][stat];
            }
        }
        gGame.tokens = savedTokens;
    }

    for (int s = 0; s < 3 && valid; ++s) {
        for (int l = 0; l < 10 && valid; ++l) {
            float bestTime = 999999.0f;
            size_t frameCount = 0;
            if (fread(&bestTime, sizeof(bestTime), 1, f) != 1 || !std::isfinite(bestTime) ||
                bestTime < 0.0f || bestTime > 100000000.0f ||
                fread(&frameCount, sizeof(frameCount), 1, f) != 1 ||
                frameCount >= 100000) {
                valid = false;
                break;
            }

            std::vector<GhostFrame> frames;
            if (frameCount > 0) {
                frames.resize(frameCount);
                if (fread(frames.data(), sizeof(GhostFrame), frameCount, f) != frameCount) {
                    valid = false;
                    break;
                }
                for (size_t frameIndex = 0; frameIndex < frames.size(); ++frameIndex) {
                    const GhostFrame& frame = frames[frameIndex];
                    if (!std::isfinite(frame.position.x) || !std::isfinite(frame.position.y) ||
                        !std::isfinite(frame.position.z) || !std::isfinite(frame.facing) ||
                        fabsf(frame.position.x) > 10000000.0f || fabsf(frame.position.y) > 10000000.0f ||
                        fabsf(frame.position.z) > 10000000.0f || fabsf(frame.facing) > 100000.0f) {
                        valid = false;
                        break;
                    }
                }
                if (!valid) break;
            }
            gGhostRuns[s][l].bestTime = bestTime;
            gGhostRuns[s][l].frames.swap(frames);
        }
    }

    if (!valid) {
        resetProgressionDefaults();
        fclose(f);
        LogWarning("[Save] Progression data is incomplete or invalid; using safe defaults.\n");
        return;
    }

    // Glow upgrades and tagged audio settings are optional tails so saves
    // written by earlier runtime versions remain readable.
    int savedGlowUpgrade[2] = {};
    if (fread(savedGlowUpgrade, sizeof(savedGlowUpgrade), 1, f) == 1) {
        if (savedGlowUpgrade[0] >= 0 && savedGlowUpgrade[0] <= 99 &&
            savedGlowUpgrade[1] >= 0 && savedGlowUpgrade[1] <= 99) {
            gGame.glowUpgrade[0] = savedGlowUpgrade[0];
            gGame.glowUpgrade[1] = savedGlowUpgrade[1];
        } else {
            LogStartup("[Save] Invalid optional glow upgrade values; using defaults.\n");
        }
    }
    const long optionalTailPosition = ftell(f);
    SavedAudioSettingsHeader audioHeader{};
    if (fread(&audioHeader, sizeof(audioHeader), 1, f) == 1 &&
        audioHeader.magic == SAVED_AUDIO_SETTINGS_MAGIC) {
        // Version 1 settings are still accepted, with voice using its default.
        // Rewind to the tagged block so each version is read at its own size.
        if (fseek(f, -(long)sizeof(audioHeader), SEEK_CUR) == 0) {
            if (audioHeader.version == 1) {
                SavedAudioSettingsV1 audioSettings{};
                if (fread(&audioSettings, sizeof(audioSettings), 1, f) == 1) {
                    if (std::isfinite(audioSettings.masterVolume) && std::isfinite(audioSettings.musicVolume) &&
                        std::isfinite(audioSettings.ambientVolume) && std::isfinite(audioSettings.sfxVolume) &&
                        std::isfinite(audioSettings.uiVolume) && audioSettings.muted <= 1) {
                        gVoice.SetMasterAudioVolume(audioSettings.masterVolume);
                        gVoice.SetMusicCategoryVolume(audioSettings.musicVolume);
                        gVoice.SetAmbientCategoryVolume(audioSettings.ambientVolume);
                        gVoice.SetSFXCategoryVolume(audioSettings.sfxVolume);
                        gVoice.SetUICategoryVolume(audioSettings.uiVolume);
                        gVoice.SetMute(audioSettings.muted != 0);
                    } else LogStartup("[Save] Invalid optional audio settings; keeping safe defaults.\n");
                }
            } else if (audioHeader.version == SAVED_AUDIO_SETTINGS_VERSION) {
                SavedAudioSettingsV2 audioSettings{};
                if (fread(&audioSettings, sizeof(audioSettings), 1, f) == 1) {
                    if (std::isfinite(audioSettings.masterVolume) && std::isfinite(audioSettings.musicVolume) &&
                        std::isfinite(audioSettings.ambientVolume) && std::isfinite(audioSettings.sfxVolume) &&
                        std::isfinite(audioSettings.uiVolume) && std::isfinite(audioSettings.voiceVolume) &&
                        audioSettings.muted <= 1) {
                        gVoice.SetMasterAudioVolume(audioSettings.masterVolume);
                        gVoice.SetMusicCategoryVolume(audioSettings.musicVolume);
                        gVoice.SetAmbientCategoryVolume(audioSettings.ambientVolume);
                        gVoice.SetSFXCategoryVolume(audioSettings.sfxVolume);
                        gVoice.SetUICategoryVolume(audioSettings.uiVolume);
                        gVoice.SetVoiceCategoryVolume(audioSettings.voiceVolume);
                        gVoice.SetMute(audioSettings.muted != 0);
                    } else LogStartup("[Save] Invalid optional audio settings; keeping safe defaults.\n");
                }
            }
        }
    } else if (optionalTailPosition >= 0) {
        fseek(f, optionalTailPosition, SEEK_SET);
    }

    SavedMissionProgressV1 savedMissionProgress{};
    if (fread(&savedMissionProgress, sizeof(savedMissionProgress), 1, f) == 1 &&
        savedMissionProgress.magic == SAVED_MISSION_PROGRESS_MAGIC &&
        savedMissionProgress.version == SAVED_MISSION_PROGRESS_VERSION) {
        bool rewardsValid = true;
        for (int season = 0; season < 3; ++season) {
            for (int level = 0; level < 10; ++level) {
                if (savedMissionProgress.rewardPaid[season][level] > 1) rewardsValid = false;
            }
        }
        if (rewardsValid) {
            for (int season = 0; season < 3; ++season) {
                for (int level = 0; level < 10; ++level) {
                    gGame.missionRewardsPaid[season][level] = savedMissionProgress.rewardPaid[season][level] != 0;
                }
            }
        } else {
            LogWarning("[Save] Invalid optional mission reward data; keeping safe defaults.\n");
        }
    }
    fclose(f);
    LogStartup("[Save] Loaded progression format=%s tokens=%d.\n",
        hasVersionHeader ? "versioned" : "legacy", gGame.tokens);

    gHasLegacyProgression = false;
    for (int season = 0; season < 3; ++season) {
        for (int level = 0; level < 10; ++level) {
            if (gGame.levelCompleted[season][level] || gGame.taskCompleted[season][level] ||
                gGame.missionRewardsPaid[season][level]) gHasLegacyProgression = true;
        }
    }
    if (gGame.tokens > 0 || gGame.glowUpgrade[0] > 0 || gGame.glowUpgrade[1] > 0) {
        gHasLegacyProgression = true;
    }
    for (int runner = 0; runner < 2; ++runner) {
        for (int stat = 0; stat < 4; ++stat) {
            if (gGame.upgrades[runner][stat] > 0) gHasLegacyProgression = true;
        }
    }

    if (!hasVersionHeader || fromLegacyLocation) {
        bool mayMigrate = true;
        if (!fromLegacyLocation && !savePath.empty()) {
            std::string backupPath = savePath + ".legacy.bak";
            if (GetFileAttributesA(backupPath.c_str()) == INVALID_FILE_ATTRIBUTES &&
                !CopyFileA(savePath.c_str(), backupPath.c_str(), TRUE)) {
                mayMigrate = false;
                LogError("[Save] Could not preserve the pre-migration save; left it unchanged.\n");
            }
        }
        if (mayMigrate) {
            LogStartup("[Save] Migrating legacy progression data to version %u.\n", PROGRESSION_FILE_VERSION);
            saveProgression();
        }
    }
}

static bool isSeasonUnlocked(int season) {
    return season >= 0 && season < 3 && getSeasonLevelCount(season) > 0;
}

static bool evaluateCurrentMissionBonus() {
    const LevelDef& currentDef = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel];
    if (currentDef.targetTokens > 0) {
        return gGame.missionProgress.tokensCollected >= currentDef.targetTokens;
    }
    if (currentDef.timeLimit > 0.0f) return gGame.levelTimer <= currentDef.timeLimit;
    if (currentDef.minSync > 0.0f) {
        float avgSync = gGame.syncValTicks > 0 ? (gGame.sumSyncVal / (float)gGame.syncValTicks) : gGame.sync;
        return avgSync >= currentDef.minSync;
    }
    if (currentDef.minStamina > 0.0f) {
        if (gGame.currentSeason == 0) return gGame.naya.stamina >= currentDef.minStamina;
        return gGame.naya.stamina >= currentDef.minStamina && gGame.sol.stamina >= currentDef.minStamina;
    }
    if (currentDef.noDroneHits) return gGame.laserHits == 0;
    if (currentDef.speedThreshold > 0.0f) {
        float avgSpeed = gGame.xSpeedTicks > 0 ? (gGame.sumXSpeed / (float)gGame.xSpeedTicks) : 0.0f;
        return avgSpeed >= currentDef.speedThreshold;
    }
    if (currentDef.targetSyncLeaps > 0) return gGame.syncLeapCount >= currentDef.targetSyncLeaps;
    if (gGame.currentSeason == 0 && gGame.currentLevel == 2) return gGame.flow >= 1.3f;
    if (gGame.currentSeason == 1 && gGame.currentLevel == 2) return gGame.flow >= 1.5f;
    return true;
}

static bool findNextCampaignMission(int season, int level, int& outSeason, int& outLevel) {
    if (season < 0 || season >= 3 || level < 0 || level >= getSeasonLevelCount(season)) return false;
    const std::string& nextId = LEVEL_DEFS[season][level].nextMissionId;
    if (nextId.empty()) return false;
    for (int candidateSeason = 0; candidateSeason < 3; ++candidateSeason) {
        for (int candidateLevel = 0; candidateLevel < getSeasonLevelCount(candidateSeason); ++candidateLevel) {
            const LevelDef& candidate = LEVEL_DEFS[candidateSeason][candidateLevel];
            if (candidate.missionId != nextId || getMissionDifficulty(candidateSeason, candidateLevel) == MissionDifficulty::Sandbox) continue;
            outSeason = candidateSeason;
            outLevel = candidateLevel;
            return true;
        }
    }
    return false;
}

static std::string nextCampaignMissionUnlockedName(int season, int level) {
    int nextSeason = -1;
    int nextLevel = -1;
    return findNextCampaignMission(season, level, nextSeason, nextLevel)
        ? LEVEL_DEFS[nextSeason][nextLevel].name : "";
}

static bool completePendingCampaignMission() {
    if (!gPendingCampaignCompletion.active) return false;
    PendingCampaignCompletion& pending = gPendingCampaignCompletion;
    std::string databaseError;
    const std::vector<skyline::MissionDefinition> missions = playerMissionCatalog();
    if (!gPlayerDatabase.CompleteMission(
            pending.gameId, pending.runId, pending.missionId, pending.nextMissionId,
            pending.bestDistance, pending.bestStars, pending.bonusEarned,
            pending.completionTime, pending.collectibles, pending.score,
            pending.difficultyAssistanceUsed,
            missions, pending.resultingProgress, databaseError)) {
        gGame.phase = Phase::Won;
        gGame.automaticMissionAdvancePending = false;
        gGame.completionTransitionTimer = 0.0f;
        gGame.message = "SAVE FAILED — press Y to retry. " + databaseError;
        gGame.messageTimer = 60.0f;
        LogError("[ProfileDB] Mission completion remains pending for Game ID %s: %s\n",
                 pending.gameId.c_str(), databaseError.c_str());
        return false;
    }

    skyline::MissionRunRecord savedRun;
    if (!gPlayerDatabase.ReadMissionRun(pending.gameId, pending.runId, pending.missionId,
                                        savedRun, databaseError) || !savedRun.found ||
        savedRun.distance != pending.bestDistance || savedRun.stars != pending.bestStars ||
        savedRun.completionTime != pending.completionTime ||
        savedRun.collectibles != pending.collectibles || savedRun.score != pending.score) {
        if (databaseError.empty()) databaseError = "The completed run could not be read back from the profile database.";
        gGame.phase = Phase::Won;
        gGame.automaticMissionAdvancePending = false;
        gGame.completionTransitionTimer = 0.0f;
        gGame.message = "SAVE VERIFICATION FAILED — press Y to retry. " + databaseError;
        gGame.messageTimer = 60.0f;
        LogError("[ProfileDB] Mission completion is awaiting result verification for Game ID %s: %s\n",
                 pending.gameId.c_str(), databaseError.c_str());
        return false;
    }
    gMissionResult.savedRun = savedRun;
    gMissionResult.persistenceVerified = true;

    applyPlayerProgressState(pending.resultingProgress);
    refreshActiveAchievementCount();
    gGame.missionProgress.rewardGrantedThisRun = pending.rewardGranted;
    gGame.missionProgress.unlockedMissionName.clear();
    if (pending.newlyCompleted && !pending.nextMissionId.empty()) {
        for (const skyline::MissionDefinition& mission : missions) {
            if (mission.missionId == pending.nextMissionId) {
                gGame.missionProgress.unlockedMissionName = LEVEL_DEFS[mission.season][mission.level].name;
                break;
            }
        }
    }

    gPendingCampaignCompletion.active = false;
    gGame.phase = Phase::Won;
    gGame.automaticMissionAdvancePending = false;
    gGame.completionTransitionTimer = 0.0f;
    gVoice.PlayMissionWinStinger();
    gVoice.PlayActionSFX(pending.bonusEarned ? "music_victory.wav" : "music_failure.wav");
    if (pending.rewardGranted) {
        gGame.message = pending.bonusEarned ? "MISSION COMPLETE! +50 TOKENS | BONUS OBJECTIVE CLEAR" : "MISSION COMPLETE! +50 TOKENS";
    } else {
        gGame.message = pending.bonusEarned ? "MISSION COMPLETE! BONUS OBJECTIVE CLEAR" : "MISSION COMPLETE! REPLAY";
    }
    gGame.messageTimer = 5.0f;
    saveProgression();
    gCurrentMissionRunId.clear();
    return true;
}

static int calculateCampaignMissionStars(const LevelDef& mission, bool bonusSucceeded) {
    // The advertised bonus is the existing two-star secondary objective.
    // Three stars require that bonus plus a faster, distance-scaled time target.
    if (!bonusSucceeded) return 1;
    const float distance = std::max(1.0f, mission.finishX);
    float threeStarTime = distance / 18.0f;
    if (mission.timeLimit > 0.0f) {
        threeStarTime = std::min(threeStarTime, mission.timeLimit * 0.75f);
    }
    return gGame.levelTimer <= threeStarTime ? 3 : 2;
}

static void completeCurrentCampaignMission() {
    if (gPendingCampaignCompletion.active) {
        completePendingCampaignMission();
        return;
    }
    if (gGame.currentSeason < 0 || gGame.currentSeason >= 3 ||
        gGame.currentLevel < 0 || gGame.currentLevel >= getSeasonLevelCount(gGame.currentSeason)) return;
    const LevelDef& currentDef = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel];
    if (currentDef.name == "" || getMissionDifficulty(gGame.currentSeason, gGame.currentLevel) == MissionDifficulty::Sandbox) return;
    if (!gPlayerProfileSelected || gActiveGameId.empty() || !gPlayerDatabase.IsOpen()) return;

    const float routePosition = MissionManager::RouteDistance(gGame.naya.position.x, gGame.sol.position.x);
    MissionManager::Update(gGame.missionProgress, routePosition, gGame.levelTimer);
    const float routeDistance = MissionManager::ProgressDistance(gGame.missionProgress);
    const bool bonusSucceeded = evaluateCurrentMissionBonus();
    MissionManager::SetChallengeResult(gGame.missionProgress, bonusSucceeded);
    if (!MissionManager::Complete(gGame.missionProgress)) return;

    const int season = gGame.currentSeason;
    const int level = gGame.currentLevel;
    const bool newlyCompleted = !gGame.levelCompleted[season][level];
    const bool rewardGranted = !gGame.missionRewardsPaid[season][level];

    GhostRun& bestRun = gGhostRuns[season][level];
    if (gGame.levelTimer < bestRun.bestTime) {
        bestRun.bestTime = gGame.levelTimer;
        bestRun.frames = gCurrentRunFrames;
    }

    PendingCampaignCompletion pending;
    pending.active = true;
    pending.newlyCompleted = newlyCompleted;
    pending.bonusEarned = bonusSucceeded;
    pending.rewardGranted = rewardGranted;
    pending.season = season;
    pending.level = level;
    pending.bestStars = calculateCampaignMissionStars(currentDef, bonusSucceeded);
    gGame.completionStars = pending.bestStars;
    pending.bestDistance = std::max(0.0, (double)routeDistance);
    pending.completionTime = std::max(0.0, (double)gGame.levelTimer);
    pending.collectibles = std::max(0, gGame.missionProgress.tokensCollected);
    pending.score = std::max(0, gScore);
    pending.difficultyAssistanceUsed = false;
    pending.gameId = gActiveGameId;
    pending.runId = gCurrentMissionRunId;
    pending.missionId = currentDef.missionId;
    pending.nextMissionId = currentDef.nextMissionId;

    gMissionResult = MissionResultSnapshot{};
    gMissionResult.valid = true;
    gMissionResult.season = season;
    gMissionResult.level = level;
    gMissionResult.missionId = currentDef.missionId;
    gMissionResult.runId = pending.runId;
    gMissionResult.targetDistance = std::isfinite(currentDef.finishX) && currentDef.finishX > 0.0f
        ? currentDef.finishX : 0.0f;
    gMissionResult.distance = pending.bestDistance;
    gMissionResult.completionTime = pending.completionTime;
    gMissionResult.stars = pending.bestStars;
    gMissionResult.tokens = pending.collectibles;
    gMissionResult.checkpoints = std::max(0, gGame.missionProgress.checkpointsReached);
    gMissionResult.checkpointTarget = std::max(0, (int)gCheckpoints.size() - 1);
    gMissionResult.syncLeaps = std::max(0, gGame.syncLeapCount);
    gMissionResult.score = pending.score;

    std::string recordError;
    gMissionResult.previousRecordRead = gPlayerDatabase.ReadMissionRecord(
        pending.gameId, pending.missionId, gMissionResult.previousRecord, recordError);
    if (!gMissionResult.previousRecordRead) {
        LogWarning("[ProfileDB] Could not read the previous personal record for %s: %s\n",
                   pending.missionId.c_str(), recordError.c_str());
    } else {
        const skyline::MissionRecordSummary& previous = gMissionResult.previousRecord;
        const bool hasPreviousResult = previous.completionCount > 0;
        if (!hasPreviousResult ||
            (pending.completionTime > 0.0 &&
             (previous.bestCompletionTime <= 0.0 || pending.completionTime < previous.bestCompletionTime))) {
            gMissionResult.personalBestFields |= 1;
        }
        if (!hasPreviousResult || pending.bestStars > previous.bestStars) gMissionResult.personalBestFields |= 2;
        if (!hasPreviousResult || pending.score > previous.bestScore) gMissionResult.personalBestFields |= 4;
        if (!hasPreviousResult || pending.collectibles > previous.bestCollectibles) gMissionResult.personalBestFields |= 8;
        if (!hasPreviousResult || pending.bestDistance > previous.bestDistance) gMissionResult.personalBestFields |= 16;
        gMissionResult.personalBestImproved = gMissionResult.personalBestFields != 0;
    }

    pending.resultingProgress = capturePlayerProgressState();
    pending.resultingProgress.levelCompleted[season][level] = 1;
    if (bonusSucceeded) pending.resultingProgress.taskCompleted[season][level] = 1;
    pending.resultingProgress.missionRewardsPaid[season][level] = 1;
    pending.resultingProgress.inProgress[season][level] = 0;
    if (rewardGranted) pending.resultingProgress.tokens += 50;
    gPendingCampaignCompletion = pending;
    completePendingCampaignMission();
}

static void resetLevelStats() {
    gGame.levelTimer = 0.0f;
    gGame.completionStars = 0;
    gGame.laserHits = 0;
    gGame.syncLeapCount = 0;
    gGame.sumSyncVal = 0.0f;
    gGame.syncValTicks = 0;
    gGame.sumXSpeed = 0.0f;
    gGame.xSpeedTicks = 0;
}

static void drawStreetVehicle3D(const StreetVehicle& v) {
    Vector3 pos = toRaylib(v.position);
    float beat = getBeatIntensity();
    Color body = GdiToRaylibColor(v.color);
    float len = (v.carType == 1) ? 3.6f : 4.2f;
    float wid = (v.carType == 2) ? 2.2f : 1.8f;
    float ch = cosf(v.heading), sh = sinf(v.heading);
    
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(v.heading * RAD2DEG, 0, 1, 0);
    rlRotatef(v.roll * RAD2DEG, 0, 0, 1);
    rlRotatef(v.pitch * RAD2DEG, 1, 0, 0);
    
    // Body
    DrawCube(Vector3{0, 0, 0}, wid, 1.1f, len, body);
    // Hood
    Vector3 hood = {0, 0.35f, len * 0.35f};
    DrawCube(hood, wid * 0.85f, 0.55f, len * 0.45f, Fade(body, 0.85f));
    // Windows
    DrawCube(Vector3{0, 0.55f, -len * 0.2f}, wid * 0.75f, 0.5f, len * 0.35f, Color{80, 120, 180, 220});
    
    // Wheels
    Color wheelCol = Color{30, 30, 35, 255};
    float wheelR = 0.45f;
    DrawCylinderEx(Vector3{-wid*0.5f, -0.2f, len*0.3f}, Vector3{-wid*0.5f-0.1f, -0.2f, len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{wid*0.5f, -0.2f, len*0.3f}, Vector3{wid*0.5f+0.1f, -0.2f, len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{-wid*0.5f, -0.2f, -len*0.3f}, Vector3{-wid*0.5f-0.1f, -0.2f, -len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{wid*0.5f, -0.2f, -len*0.3f}, Vector3{wid*0.5f+0.1f, -0.2f, -len*0.3f}, wheelR, wheelR, 8, wheelCol);

    // Headlights, Taillights, and Underglow
    if (v.occupied || v.speed > 0.1f) {
        // Glowing headlight spheres
        DrawSphere(Vector3{-wid*0.35f, 0.1f, len*0.5f}, 0.2f, WHITE);
        DrawSphere(Vector3{wid*0.35f, 0.1f, len*0.5f}, 0.2f, WHITE);
        
        // Headlight spotlight beams (Cylinders pointing forward)
        DrawCylinderEx(Vector3{-wid*0.35f, 0.1f, len*0.5f}, Vector3{-wid*0.35f, -0.1f, len*0.5f + 7.0f}, 0.18f, 1.5f, 8, Fade(WHITE, 0.12f));
        DrawCylinderEx(Vector3{wid*0.35f, 0.1f, len*0.5f}, Vector3{wid*0.35f, -0.1f, len*0.5f + 7.0f}, 0.18f, 1.5f, 8, Fade(WHITE, 0.12f));

        // Projected headlight pools on the road at night
        float skyAngle = gGame.time * 0.05f;
        float sunY = std::cos(skyAngle);
        float nightPresence = clampf(1.0f - (sunY + 0.2f), 0.0f, 1.0f);
        if (nightPresence > 0.1f) {
            Color lightPool = Fade(Color{255, 245, 200, 255}, 0.28f * nightPresence);
            float poolStart = len * 0.5f;
            float poolEnd = len * 0.5f + 16.0f;
            float startWidth = wid * 0.8f;
            float endWidth = wid * 3.8f;
            float ry = -0.58f; // Just above road surface in local space
            
            DrawTriangle3D(Vector3{-startWidth*0.5f, ry, poolStart}, Vector3{-endWidth*0.5f, ry, poolEnd}, Vector3{endWidth*0.5f, ry, poolEnd}, lightPool);
            DrawTriangle3D(Vector3{-startWidth*0.5f, ry, poolStart}, Vector3{endWidth*0.5f, ry, poolEnd}, Vector3{startWidth*0.5f, ry, poolStart}, lightPool);
        }

        // Taillights
        DrawSphere(Vector3{-wid*0.35f, 0.1f, -len*0.5f}, 0.18f, RED);
        DrawSphere(Vector3{wid*0.35f, 0.1f, -len*0.5f}, 0.18f, RED);

        // Neon Underglow
        Color neon = GdiToRaylibColor(shade(v.color, 2.0f));
        DrawCircle3D(Vector3{0, -0.5f, 0}, len*0.6f, Vector3{1, 0, 0}, 90.0f, Fade(neon, 0.4f + 0.2f*beat));
    }
    
    rlPopMatrix();
}

static void drawStreet3D(const Vec3& center) {
    if (!gGame.gtaMode) return;
    int grid = 8;
    float step = 45.0f;
    Color asphalt = {32, 35, 40, 255};
    Color lineCol = {210, 200, 70, 200};
    for (int i = -grid; i <= grid; i++) {
        for (int j = -grid; j <= grid; j++) {
            float x = center.x + i * step;
            float z = center.z + j * step;
            DrawCube(Vector3{x, STREET_Y, z}, step * 0.96f, 0.12f, step * 0.96f, asphalt);
            // Glowing grid lines
            if (i == 0) DrawCube(Vector3{x, STREET_Y + 0.07f, z}, step * 0.04f, 0.02f, step, lineCol);
            if (j == 0) DrawCube(Vector3{x, STREET_Y + 0.07f, z}, step, 0.02f, step * 0.04f, lineCol);
            
            // Realistic street lights at intersections
            if (i % 2 == 0 && j % 2 == 0) {
                // Lamppost pole
                DrawCylinderEx(Vector3{x - 4.0f, STREET_Y, z - 4.0f}, Vector3{x - 4.0f, STREET_Y + 6.0f, z - 4.0f}, 0.12f, 0.08f, 8, DARKGRAY);
                // Lamppost arm
                DrawCylinderEx(Vector3{x - 4.0f, STREET_Y + 6.0f, z - 4.0f}, Vector3{x, STREET_Y + 6.0f, z}, 0.08f, 0.05f, 6, DARKGRAY);
                // Glowing light bulb
                float flicker = (sinf(gGame.time * 3.0f + i) * 0.1f + 0.9f);
                Color bulbColor = Color{255, 235, 170, 255};
                DrawSphere(Vector3{x, STREET_Y + 5.9f, z}, 0.35f, bulbColor);
                
                // Spotlight cone to the ground
                DrawCylinderEx(Vector3{x, STREET_Y + 5.8f, z}, Vector3{x, STREET_Y + 0.05f, z}, 0.3f, 4.5f, 8, Fade(bulbColor, 0.12f * flicker));
                
                // Illuminated patch on the asphalt
                DrawCircle3D(Vector3{x, STREET_Y + 0.02f, z}, 5.0f, Vector3{1, 0, 0}, 90.0f, Fade(bulbColor, 0.22f * flicker));

                // NEW: Traffic Light System
                float tx = x + 4.0f, tz = z + 4.0f;
                DrawCylinderEx(Vector3{tx, STREET_Y, tz}, Vector3{tx, STREET_Y + 5.5f, tz}, 0.15f, 0.12f, 8, GRAY);
                DrawCylinderEx(Vector3{tx, STREET_Y + 5.5f, tz}, Vector3{tx - 2.5f, STREET_Y + 5.5f, tz - 2.5f}, 0.08f, 0.06f, 6, GRAY);
                
                Vector3 boxPos = {tx - 2.5f, STREET_Y + 5.0f, tz - 2.5f};
                DrawCube(boxPos, 0.4f, 1.2f, 0.4f, BLACK);
                
                // Cycle states every 6 seconds: 0 = Green (2.5s), 1 = Yellow (1.0s), 2 = Red (2.5s)
                float cycleTime = fmodf(gGame.time + (i * 1.5f) + (j * 0.7f), 6.0f);
                int tlState = 0; // Green
                if (cycleTime >= 2.5f && cycleTime < 3.5f) tlState = 1; // Yellow
                else if (cycleTime >= 3.5f) tlState = 2; // Red
                
                Color redCol = (tlState == 2) ? RED : Color{120, 20, 20, 255};
                Color yellowCol = (tlState == 1) ? YELLOW : Color{120, 120, 20, 255};
                Color greenCol = (tlState == 0) ? LIME : Color{20, 120, 20, 255};
                
                DrawSphere(Vector3{boxPos.x, boxPos.y + 0.35f, boxPos.z + 0.21f}, 0.12f, redCol);
                DrawSphere(Vector3{boxPos.x, boxPos.y, boxPos.z + 0.21f}, 0.12f, yellowCol);
                DrawSphere(Vector3{boxPos.x, boxPos.y - 0.35f, boxPos.z + 0.21f}, 0.12f, greenCol);
                
                if (tlState == 2) DrawSphere(Vector3{boxPos.x, boxPos.y + 0.35f, boxPos.z + 0.21f}, 0.18f, Fade(RED, 0.3f));
                if (tlState == 1) DrawSphere(Vector3{boxPos.x, boxPos.y, boxPos.z + 0.21f}, 0.18f, Fade(YELLOW, 0.3f));
                if (tlState == 0) DrawSphere(Vector3{boxPos.x, boxPos.y - 0.35f, boxPos.z + 0.21f}, 0.18f, Fade(LIME, 0.3f));
            }

            // NEW: Procedural Street Clutter Spawning
            unsigned int h = (unsigned int)(std::sin(x * 12.9898f + z * 78.233f) * 43758.5453f);
            if (h % 9 == 0) { // ~11% chance to spawn clutter on street block sides
                float sideX = x + (h % 3 == 0 ? 16.0f : -16.0f);
                float sideZ = z + (h % 2 == 0 ? 16.0f : -16.0f);
                int clutterType = h % 3; // 0 = trash can, 1 = traffic cone, 2 = barrier
                
                if (clutterType == 0) { // Trash Can
                    DrawCylinderEx(Vector3{sideX, STREET_Y, sideZ}, Vector3{sideX, STREET_Y + 1.2f, sideZ}, 0.35f, 0.35f, 8, DARKGRAY);
                    DrawCylinderEx(Vector3{sideX, STREET_Y + 1.2f, sideZ}, Vector3{sideX, STREET_Y + 1.3f, sideZ}, 0.38f, 0.32f, 8, GRAY);
                } else if (clutterType == 1) { // Traffic Cone
                    DrawCylinderEx(Vector3{sideX, STREET_Y, sideZ}, Vector3{sideX, STREET_Y + 0.8f, sideZ}, 0.25f, 0.02f, 8, ORANGE);
                    DrawCylinderEx(Vector3{sideX, STREET_Y + 0.3f, sideZ}, Vector3{sideX, STREET_Y + 0.5f, sideZ}, 0.16f, 0.10f, 8, WHITE);
                    DrawCube(Vector3{sideX, STREET_Y + 0.02f, sideZ}, 0.6f, 0.04f, 0.6f, Color{30, 30, 30, 255});
                } else { // Concrete Barrier
                    rlPushMatrix();
                    rlTranslatef(sideX, STREET_Y + 0.45f, sideZ);
                    rlRotatef((float)(h % 4) * 45.0f, 0, 1, 0);
                    DrawCube(Vector3{0, 0, 0}, 1.2f, 0.9f, 2.5f, GRAY);
                    DrawCube(Vector3{0, 0.45f, 0}, 0.8f, 0.1f, 2.5f, Color{240, 180, 20, 255});
                    rlPopMatrix();
                }
            }
        }
    }
}

static void setupGTAWorld() {
    gStreetVehicles.clear();
    gTrafficCars.clear();
    gPoliceVehicles.clear();
    gPedestrians.clear();
    COLORREF colors[] = { rgb(255, 50, 50), rgb(50, 100, 255), rgb(255, 220, 50), rgb(50, 255, 100), rgb(200, 50, 255) };
    
    // Parked vehicles
    for (int i = 0; i < 10; i++) {
        StreetVehicle v;
        v.position = Vec3{ (float)(rand() % 400 - 50), STREET_Y + 0.65f, (float)(rand() % 60 - 30) };
        v.heading = (float)(rand() % 628) / 100.0f;
        v.speed = 0.0f; v.speedLevel = 0; v.nitroLevel = 0; v.roll = 0; v.pitch = 0; v.drifting = false;
        v.color = colors[i % 5];
        v.occupied = false;
        v.carType = rand() % 3;
        gStreetVehicles.push_back(v);
    }
    gGame.carShopPos = Vec3{ 60.0f, STREET_Y, 25.0f };
    gGame.weaponShopPos = Vec3{ -40.0f, STREET_Y, -35.0f };
    setupSafeHouses();
    if (gRadioTracks.empty()) {
        gRadioTracks.push_back({"NEON PULSE", "AudioPack/Music/Radio/radio_synth_1.wav"});
        gRadioTracks.push_back({"CYBER DRIVE", "AudioPack/Music/Radio/radio_synth_2.wav"});
        gRadioTracks.push_back({"NIGHTCRAWLER", "AudioPack/Music/Radio/radio_synth_3.wav"});
        gRadioTracks.push_back({"GLITCH CITY", "AudioPack/Music/Radio/radio_synth_4.wav"});
    }
    // Active traffic
    for (int i = 0; i < 25; i++) {
        StreetVehicle t;
        t.position = Vec3{(float)(rand() % 800 - 100), STREET_Y + 0.65f, (float)(rand() % 80 - 40)};
        t.heading = (rand() % 2 == 0) ? 0.0f : PI;
        t.speed = 12.0f + (float)(rand() % 15); t.speedLevel = 0; t.nitroLevel = 0; t.roll = 0; t.pitch = 0; t.drifting = false;
        t.color = colors[rand() % 5];
        t.occupied = true;
        t.carType = rand() % 3;
        gTrafficCars.push_back(t);
    }

    gProps.clear();
    for (int i = 0; i < 40; i++) {
        DestructibleProp p;
        p.position = Vec3{(float)(rand() % 800 - 100), STREET_Y + 0.5f, (float)(rand() % 80 - 40)};
        p.type = (PropType)(rand() % 3);
        p.health = 100.0f;
        p.rotation = (float)(rand() % 628) / 100.0f;
        p.active = true;
        gProps.push_back(p);
    }

    gTurfs.clear();
    for (int i = 0; i < 3; i++) {
        TurfZone t;
        t.position = Vec3{(float)(rand() % 800 - 100), STREET_Y, (float)(rand() % 80 - 40)};
        t.radius = 45.0f;
        t.ownerGangId = i % 2; // 0 = Red, 1 = Purple
        gTurfs.push_back(t);
    }

    gGangs.clear();
    for (const auto& t : gTurfs) {
        for (int i = 0; i < 5; i++) {
            GangMember gm;
            gm.position = Vec3{t.position.x + (float)(rand() % 30 - 15), STREET_Y + 0.9f, t.position.z + (float)(rand() % 30 - 15)};
            gm.health = 100.0f;
            gm.gangId = t.ownerGangId;
            gm.targetAngle = (float)(rand() % 628) / 100.0f;
            gm.active = true;
            gm.fireTimer = 0.0f;
            gm.targetIndex = -1;
            gGangs.push_back(gm);
        }
    }

    gHelicopters.clear();
    for (int i = 0; i < 2; i++) {
        Helicopter h;
        h.position = Vec3{(float)(rand() % 400), 100.0f, (float)(rand() % 400)};
        h.heading = 0.0f;
        h.pitch = 0.0f;
        h.roll = 0.0f;
        h.altitude = 100.0f;
        h.rotorSpeed = 0.0f;
        h.occupied = false;
        h.speed = 0.0f;
        h.verticalSpeed = 0.0f;
        gHelicopters.push_back(h);
    }
}

static void updateTraffic(float dt) {
    if (!gGame.gtaMode) return;
    for (auto& t : gTrafficCars) {
        float ch = cosf(t.heading), sh = sinf(t.heading);
        t.position.x += ch * t.speed * dt;
        t.position.z += sh * t.speed * dt;
        if (t.position.x > 800.0f) t.position.x = -200.0f;
        if (t.position.x < -200.0f) t.position.x = 800.0f;
    }
}

static void spawnPoliceVehicle() {
    if (!gGame.gtaMode || gGame.wantedLevel <= 0) return;
    if ((int)gPoliceVehicles.size() >= (gGame.wantedLevel * 2)) return;
    
    PoliceVehicle pv;
    pv.position = Vec3{(float)(rand() % 600 - 300), STREET_Y + 0.65f, (float)(rand() % 60 - 30)};
    pv.heading = (float)(rand() % 628) / 100.0f;
    pv.speed = 25.0f;
    pv.active = true;
    pv.targetIndex = gGame.lead;
    pv.searchTimer = 0.0f;
    pv.health = 100.0f;
    pv.flashTimer = 0.0f;
    gPoliceVehicles.push_back(pv);
}

static void updatePoliceVehicles(float dt) {
    if (!gGame.gtaMode || gGame.wantedLevel <= 0) return;
    
    static float spawnTimer = 0.0f;
    spawnTimer -= dt;
    if (spawnTimer < 0.0f) {
        spawnPoliceVehicle();
        spawnTimer = 3.0f - (float)gGame.wantedLevel * 0.3f;
    }
    
    Runner& target = gGame.lead == 0 ? gGame.naya : gGame.sol;
    
    // Spatialized Police Siren Loop
    static float sirenTimer = 0.0f;
    sirenTimer -= dt;
    if (sirenTimer <= 0.0f) {
        float closestDist = 999999.0f;
        Vec3 closestPos = {0,0,0};
        for (const auto& p : gPoliceVehicles) {
            if (!p.active) continue;
            float pdx = target.position.x - p.position.x;
            float pdz = target.position.z - p.position.z;
            float pdist = std::sqrt(pdx*pdx + pdz*pdz);
            if (pdist < closestDist) {
                closestDist = pdist;
                closestPos = p.position;
            }
        }
        if (closestDist < 180.0f) {
            float volume = clampf(1.0f - (closestDist / 180.0f), 0.0f, 1.0f);
            gVoice.PlaySpatialSFX("alarm.wav", closestPos, volume * 0.9f, 1.15f);
        }
        sirenTimer = 1.5f; // alarm.wav is ~2s, loop every 1.5s
    }
    
    for (auto it = gPoliceVehicles.begin(); it != gPoliceVehicles.end(); ) {
        PoliceVehicle& pv = *it;
        if (!pv.active) { it = gPoliceVehicles.erase(it); continue; }
        
        float dx = target.position.x - pv.position.x;
        float dz = target.position.z - pv.position.z;
        float dist = std::sqrt(dx * dx + dz * dz);
        
        if (dist < 50.0f) {
            float targetHeading = std::atan2(dz, dx);
            float headingDiff = targetHeading - pv.heading;
            while (headingDiff > PI) headingDiff -= 2 * PI;
            while (headingDiff < -PI) headingDiff += 2 * PI;
            pv.heading += headingDiff * 0.05f;
            pv.speed = 28.0f;
            pv.searchTimer = 2.0f;
        } else {
            pv.searchTimer -= dt;
            if (pv.searchTimer < 0.0f) {
                pv.speed = 10.0f;
                pv.heading += (float)(rand() % 100 - 50) * 0.01f;
            }
        }
        
        pv.flashTimer -= dt;
        float ch = cosf(pv.heading), sh = sinf(pv.heading);
        pv.position.x += ch * pv.speed * dt;
        pv.position.z += sh * pv.speed * dt;
        
        if (pv.position.x > 700.0f) pv.position.x = -300.0f;
        if (pv.position.x < -300.0f) pv.position.x = 700.0f;
        if (dist < 8.0f && pv.speed > 10.0f) {
            gGame.wantedLevel = std::min(5, gGame.wantedLevel + 1);
            gGame.message = "CAUGHT! WANTED LEVEL INCREASED!";
            gGame.messageTimer = 2.0f;
            gVoice.PlayActionSFX("alarm.wav");
            pv.flashTimer = 1.0f;
            
            // Play collision sound scaled by impact force
            float impactForce = pv.speed / 30.0f;
            gVoice.PlaySpatialSFX("car_collision.wav", pv.position, impactForce, 0.8f + (1.0f - impactForce) * 0.3f);
        }
        
        pv.health = std::max(0.0f, pv.health - 1.0f * dt);
        if (pv.health <= 0.0f) {
            pv.active = false;
        }
        ++it;
    }
}

static Vec3 choosePedestrianTarget(const Pedestrian& ped) {
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    float spreadX = (float)(rand() % 200 - 100);
    float spreadZ = (float)(rand() % 120 - 60);
    Vec3 target = { lead.position.x + spreadX, STREET_Y + 1.2f, lead.position.z + spreadZ };
    switch (ped.behaviorState) {
        case BEHAVIOR_FOLLOW:
            target.x = lead.position.x + spreadX * 0.4f;
            target.z = lead.position.z + spreadZ * 0.4f;
            break;
        case BEHAVIOR_EVADE:
            target.x = lead.position.x + spreadX * 1.4f;
            target.z = lead.position.z + spreadZ * 1.2f;
            break;
        case BEHAVIOR_ALERT:
            target.x = lead.position.x + spreadX * 0.9f;
            target.z = lead.position.z + spreadZ * 0.9f;
            break;
        case BEHAVIOR_SOCIAL:
            target.x = lead.position.x + spreadX * 0.6f;
            target.z = lead.position.z + spreadZ * 0.8f;
            break;
        default:
            break;
    }
    target.x = clampf(target.x, -340.0f, 340.0f);
    target.z = clampf(target.z, -68.0f, 68.0f);
    return target;
}

static void assignPedestrianBehavior(Pedestrian& ped) {
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    float distToLead = length(sub(ped.position, lead.position));
    if (distToLead < 18.0f) {
        if (rand() % 4 == 0) {
            ped.behaviorState = BEHAVIOR_ALERT;
        } else {
            ped.behaviorState = BEHAVIOR_EVADE;
        }
    } else if (distToLead < 35.0f) {
        ped.behaviorState = (rand() % 5 == 0) ? BEHAVIOR_FOLLOW : BEHAVIOR_WANDER;
    } else {
        ped.behaviorState = (rand() % 5 == 0) ? BEHAVIOR_SOCIAL : BEHAVIOR_WANDER;
    }
    ped.emotion = (distToLead < 16.0f) ? EMOTION_PANICKED : (ped.behaviorState == BEHAVIOR_FOLLOW ? EMOTION_CURIOUS : (ped.behaviorState == BEHAVIOR_ALERT ? EMOTION_HURRIED : EMOTION_CALM));
    ped.isAlerted = (ped.behaviorState == BEHAVIOR_ALERT || ped.behaviorState == BEHAVIOR_EVADE);
    ped.target = choosePedestrianTarget(ped);
    ped.targetUpdateTimer = 1.8f + (float)(rand() % 200) * 0.01f;
}

static void spawnPedestrians() {
    if (!gGame.openWorldMode || gGame.phase != Phase::Running) return;
    if ((int)gPedestrians.size() >= 32) return;
    
    static float spawnTimer = 0.0f;
    spawnTimer -= gSafeFrameDeltaTime;
    if (spawnTimer < 0.0f) {
        Pedestrian ped;
        ped.position = Vec3{(float)(rand() % 500 - 250), STREET_Y + 1.2f, (float)(rand() % 120 - 60)};
        ped.heading = (float)(rand() % 628) / 100.0f;
        ped.baseSpeed = 2.0f + (float)(rand() % 3);
        ped.speed = ped.baseSpeed;
        ped.bodyType = rand() % 4;
        ped.outfitType = rand() % 4;
        ped.outfitColor = rgb(120 + rand() % 136, 120 + rand() % 136, 120 + rand() % 136);
        ped.hairColor = rgb(rand() % 256, rand() % 256, rand() % 256);
        ped.bob = (float)(rand() % 100);
        ped.movePhase = (float)(rand() % 100) * 0.1f;
        ped.crowdAvoidance = 0.0f;
        ped.parkourCooldown = 0.0f;
        ped.isAlerted = false;
        ped.isJumping = false;
        ped.isClimbing = false;
        ped.isSliding = false;
        assignPedestrianBehavior(ped);
        gPedestrians.push_back(ped);
        spawnTimer = 1.7f + (float)(rand() % 40) * 0.05f;
    }
}

static void updatePedestrians(float dt) {
    if (!gGame.openWorldMode || gGame.phase != Phase::Running) return;
    static int updatePhase = 0;
    updatePhase = (updatePhase + 1) % 3;
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;

    for (int idx = 0; idx < (int)gPedestrians.size(); ++idx) {
        if ((idx + updatePhase) % 3 != 0) continue;
        Pedestrian& ped = gPedestrians[idx];
        Vec3 toTarget = sub(ped.target, ped.position);
        float distToTarget = length(toTarget);
        float distToLead = length(sub(ped.position, lead.position));

        if (ped.targetUpdateTimer <= 0.0f || distToTarget < 4.0f) {
            assignPedestrianBehavior(ped);
        }

        ped.targetUpdateTimer = std::max(0.0f, ped.targetUpdateTimer - dt);
        Vec3 separation = {0.0f, 0.0f, 0.0f};
        for (int otherIdx = 0; otherIdx < (int)gPedestrians.size(); ++otherIdx) {
            if (otherIdx == idx) continue;
            Pedestrian& other = gPedestrians[otherIdx];
            Vec3 diff = sub(ped.position, other.position);
            float d = length(diff);
            if (d > 0.01f && d < 2.2f) {
                separation = add(separation, mul(normalize(diff), (2.2f - d) * 0.4f));
            }
        }
        ped.crowdAvoidance = length(separation);

        Vec3 desiredDir = normalize(toTarget);
        if (length(separation) > 0.001f) {
            desiredDir = normalize(add(desiredDir, mul(separation, 0.6f)));
        }
        if (std::isnan(desiredDir.x) || std::isnan(desiredDir.z)) {
            desiredDir = Vec3{cosf(ped.heading), 0.0f, sinf(ped.heading)};
        }

        float speedModifier = ped.baseSpeed;
        if (ped.behaviorState == BEHAVIOR_EVADE) speedModifier *= 1.25f;
        if (ped.behaviorState == BEHAVIOR_FOLLOW) speedModifier *= 1.05f;
        if (ped.isAlerted) speedModifier *= 1.2f;
        if (distToLead < 10.0f && ped.behaviorState == BEHAVIOR_EVADE) speedModifier *= 1.3f;
        ped.speed = speedModifier;

        Vec3 probe = add(ped.position, mul(desiredDir, 1.6f));
        SurfaceHit aheadHit;
        if (surfaceAt(probe.x, probe.z, aheadHit, 0.45f)) {
            if (aheadHit.climbable && aheadHit.top > ped.position.y + 0.55f && aheadHit.top < ped.position.y + 3.0f && ped.parkourCooldown <= 0.0f) {
                ped.position.y = aheadHit.top + 1.2f;
                ped.isClimbing = true;
                ped.parkourCooldown = 1.3f;
                ped.isJumping = false;
            }
        } else {
            if (!ped.isJumping && ped.parkourCooldown <= 0.0f && distToTarget > 2.0f) {
                ped.isJumping = true;
                ped.parkourCooldown = 1.0f;
            }
        }

        if (ped.isJumping) {
            ped.position.y += 2.0f * dt;
        }
        if (ped.isClimbing) {
            ped.position.y = std::max(ped.position.y, STREET_Y + 1.2f);
        }

        ped.position.x += desiredDir.x * ped.speed * dt;
        ped.position.z += desiredDir.z * ped.speed * dt;
        ped.heading = atan2f(desiredDir.z, desiredDir.x);
        ped.movePhase += dt * (0.8f + ped.speed * 0.14f);
        ped.bob += (1.8f + ped.speed * 0.7f) * dt;

        ped.parkourCooldown = std::max(0.0f, ped.parkourCooldown - dt);
        if (ped.isJumping && ped.parkourCooldown < 0.4f) {
            ped.isJumping = false;
        }
        if (ped.isClimbing && ped.parkourCooldown < 0.3f) {
            ped.isClimbing = false;
        }

        if (distToLead < 18.0f) {
            if (rand() % 120 == 0) ped.emotion = EMOTION_HURRIED;
            if (rand() % 200 == 0) ped.emotion = EMOTION_PANICKED;
        }
        if (rand() % 450 == 0) {
            ped.emotion = (ped.emotion + 1) % EMOTION_COUNT;
        }

        SurfaceHit groundHit;
        if (surfaceAt(ped.position.x, ped.position.z, groundHit, 0.45f)) {
            ped.position.y = groundHit.top + 1.2f;
        }

        if (ped.position.x > 420.0f || ped.position.x < -420.0f || ped.position.z > 70.0f || ped.position.z < -70.0f) {
            gPedestrians.erase(gPedestrians.begin() + idx);
            --idx;
            continue;
        }
    }
}

static void setupSafeHouses() {
    gSafeHouses.clear();
    gSafeHouses.push_back(SafeHouse{Vec3{50.0f, STREET_Y, -40.0f}, "Downtown Safe House", true});
    gSafeHouses.push_back(SafeHouse{Vec3{200.0f, STREET_Y, 35.0f}, "East Side Hideout", true});
    gSafeHouses.push_back(SafeHouse{Vec3{400.0f, STREET_Y, -25.0f}, "North District Base", true});
}

static void updateSafeHouseInteraction() {
    if (!gGame.gtaMode || gGame.wantedLevel <= 0) return;
    
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    for (const auto& sh : gSafeHouses) {
        float dist = length(sub(lead.position, sh.position));
        if (dist < 15.0f) {
            gGame.message = "IN SAFE HOUSE - WANTED LEVEL RESET";
            gGame.messageTimer = 0.1f;
            if (keyDown('E')) {
                gGame.wantedLevel = 0;
                gGame.openWorldTokens = 0;
                gGame.message = "SAFE! WANTED LEVEL CLEARED.";
                gGame.messageTimer = 2.0f;
                gVoice.PlayActionSFX("win.wav");
            }
            return;
        }
    }
}

static const COLORREF SHOP_COLORS[] = {
    RGB(255, 50, 50), RGB(50, 100, 255), RGB(255, 220, 50), 
    RGB(50, 255, 100), RGB(200, 50, 255), RGB(255, 255, 255), RGB(30, 30, 30)
};

static void updateCarShopMenu(float dt) {
    static bool pUp = false, pDown = false, pEnter = false, pEsc = false, pLeft = false, pRight = false;
    bool up = keyDown(VK_UP) || keyDown('W');
    bool down = keyDown(VK_DOWN) || keyDown('S');
    bool left = keyDown(VK_LEFT) || keyDown('A');
    bool right = keyDown(VK_RIGHT) || keyDown('D');
    bool enter = keyDown(VK_RETURN);
    bool esc = keyDown(VK_ESCAPE);

    if (gGame.vehicleIndex < 0) { gGame.phase = Phase::Running; return; }
    StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];

    if (up && !pUp) gGame.menuSelectedShopItem = (gGame.menuSelectedShopItem + 2) % 3;
    if (down && !pDown) gGame.menuSelectedShopItem = (gGame.menuSelectedShopItem + 1) % 3;

    if (gGame.menuSelectedShopItem == 0) {
        static int colorIdx = 0;
        if ((left && !pLeft) || (right && !pRight)) {
            colorIdx = left ? (colorIdx + 6) % 7 : (colorIdx + 1) % 7;
            if (gGame.cash >= 200) {
                v.color = SHOP_COLORS[colorIdx];
                gGame.cash -= 200;
                gVoice.PlayActionSFX("buy.wav");
            }
        }
    }

    if (enter && !pEnter) {
        if (gGame.menuSelectedShopItem == 1 && v.speedLevel < 5) {
            int cost = (v.speedLevel + 1) * 800;
            if (gGame.cash >= cost) {
                gGame.cash -= cost;
                v.speedLevel++;
                gVoice.PlayActionSFX("upgrade.wav");
            }
        } else if (gGame.menuSelectedShopItem == 2 && v.nitroLevel < 5) {
            int cost = (v.nitroLevel + 1) * 600;
            if (gGame.cash >= cost) {
                gGame.cash -= cost;
                v.nitroLevel++;
                gVoice.PlayActionSFX("upgrade.wav");
            }
        }
    }

    if (esc && !pEsc) gGame.phase = Phase::Running;

    pUp = up; pDown = down; pEnter = enter; pEsc = esc; pLeft = left; pRight = right;
}

static void drawCarShop2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 15, 25, 240});
    DrawTextShadowRaylib("CYBER TUNING GARAGE", 50, 40, 36, LIME);
    
    char cashTxt[64];
    sprintf(cashTxt, "CASH: $%d", gGame.cash);
    DrawTextShadowRaylib(cashTxt, 50, 90, 24, GOLD);

    if (gGame.vehicleIndex < 0) return;
    StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];
    const char* options[] = { "EXTERIOR RESPRAY ($200)", "ENGINE PERFORMANCE", "NITRO COMPRESSION" };
    
    for (int i = 0; i < 3; i++) {
        int y = 180 + i * 130;
        bool sel = (gGame.menuSelectedShopItem == i);
        if (sel) {
            DrawRectangle(40, y - 15, 600, 110, Color{40, 60, 40, 200});
            DrawRectangleLines(40, y - 15, 600, 110, LIME);
        }
        DrawText(options[i], 60, y, 22, sel ? WHITE : GRAY);
        
        if (i == 1 || i == 2) {
            int level = (i == 1) ? v.speedLevel : v.nitroLevel;
            for (int j = 0; j < 5; j++) {
                DrawRectangle(60 + j * 45, y + 45, 38, 15, j < level ? LIME : Color{30, 35, 40, 255});
                DrawRectangleLines(60 + j * 45, y + 45, 38, 15, GRAY);
            }
            if (level < 5) {
                char costTxt[32];
                int cost = (level + 1) * (i == 1 ? 800 : 600);
                sprintf(costTxt, "UPGRADE: $%d", cost);
                DrawText(costTxt, 300, y + 45, 18, gGame.cash >= cost ? GOLD : RED);
            } else {
                DrawText("MAX PERFORMANCE REACHED", 300, y + 45, 18, SKYBLUE);
            }
        } else if (i == 0) {
             DrawText("Use A/D or Arrow Keys to cycle colors", 60, y + 45, 16, GRAY);
             DrawRectangle(400, y + 40, 60, 30, GdiToRaylibColor(v.color));
             DrawRectangleLines(400, y + 40, 60, 30, WHITE);
        }
    }
    
    DrawTextShadowRaylib("W/S: Navigate  A/D: Change Color  ENTER: Upgrade  ESC: Leave Garage", 50, gHeight - 60, 20, GRAY);
}

static bool hasValidMissionTarget(const Mission& mission) {
    if (mission.type == MissionType::Delivery) {
        return mission.targetIndex >= 0 && mission.targetIndex < (int)gStreetVehicles.size();
    }
    if (mission.type == MissionType::Hacking) {
        return mission.targetIndex >= 0 && mission.targetIndex < (int)gHackTerminals.size();
    }
    return false;
}

static void updateMissionSystem(float dt) {
    if (!gGame.openWorldMode || gGame.phase != Phase::Running) return;

    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    Vec3 pPos = lead.position;

    if (gGame.mission.active && !hasValidMissionTarget(gGame.mission)) {
        // Dynamic world rebuilds must not leave a contract pointing at an
        // entity that no longer exists. Cancel before any array access.
        gGame.mission = Mission{};
        gGame.message = "CONTRACT CANCELLED: TARGET UNAVAILABLE";
        gGame.messageTimer = 2.5f;
        return;
    }

    // Generator
    if (!gGame.mission.active) {
        static float missionRetryTimer = 5.0f;
        missionRetryTimer -= dt;
        if (missionRetryTimer <= 0.0f) {
            missionRetryTimer = 30.0f + (float)(rand() % 30);
            
            int roll = rand() % 2;
            if (roll == 0 && !gStreetVehicles.empty()) {
                // Car Delivery
                int vIdx = rand() % gStreetVehicles.size();
                if (!gStreetVehicles[vIdx].occupied) {
                    gGame.mission.type = MissionType::Delivery;
                    gGame.mission.active = true;
                    gGame.mission.targetIndex = vIdx;
                    gGame.mission.targetPos = Vec3{ (float)(rand() % 600 - 100), STREET_Y + 0.1f, (float)(rand() % 100 - 50) };
                    gGame.mission.timer = 150.0f;
                    gGame.mission.reward = 2500;
                    gGame.message = "JOB: STEAL THE MARKED CAR AND DELIVER IT";
                    gGame.messageTimer = 4.0f;
                }
            } else if (!gHackTerminals.empty()) {
                // Drone Hacking
                int hIdx = rand() % gHackTerminals.size();
                if (!gHackTerminals[hIdx].used) {
                    gGame.mission.type = MissionType::Hacking;
                    gGame.mission.active = true;
                    gGame.mission.targetIndex = hIdx;
                    gGame.mission.targetPos = gHackTerminals[hIdx].position;
                    gGame.mission.timer = 180.0f;
                    gGame.mission.reward = 3500;
                    gGame.mission.progress = 0.0f;
                    gGame.message = "JOB: INFILTRATE TERMINAL AND OVERRIDE";
                    gGame.messageTimer = 4.0f;
                }
            }
        }
    }

    // Active Logic
    if (gGame.mission.active) {
        gGame.mission.timer -= dt;
        if (gGame.mission.timer <= 0.0f) {
            gGame.mission.active = false;
            gGame.message = "CONTRACT EXPIRED: MISSION FAILED";
            gGame.messageTimer = 2.5f;
            return;
        }

        if (gGame.mission.type == MissionType::Delivery) {
            StreetVehicle& v = gStreetVehicles[gGame.mission.targetIndex];
            float distToGoal = length(sub(v.position, gGame.mission.targetPos));
            if (distToGoal < 15.0f && gGame.inVehicle && gGame.vehicleIndex == gGame.mission.targetIndex) {
                gGame.mission.active = false;
                gGame.cash += gGame.mission.reward;
                gGame.message = "VEHICLE DELIVERED: +$2500";
                gGame.messageTimer = 3.5f;
                gVoice.PlayActionSFX("win.wav");
                gStreetVehicles[gGame.vehicleIndex].occupied = false;
                gGame.inVehicle = false;
                gGame.vehicleIndex = -1;
            }
        } else if (gGame.mission.type == MissionType::Hacking) {
            float distToTerm = length(sub(pPos, gGame.mission.targetPos));
            if (distToTerm < 8.0f) {
                float oldProg = gGame.mission.progress;
                gGame.mission.progress += dt * 12.0f;
                
                // Security Response
                if ((int)oldProg / 25 != (int)gGame.mission.progress / 25) {
                    spawnDrone(pPos.x + 60.0f, pPos.z + (rand() % 30 - 15), 0, 18.0f, true);
                    gGame.wantedLevel = std::min(5, gGame.wantedLevel + 1);
                }

                if (gGame.mission.progress >= 100.0f) {
                    gGame.mission.active = false;
                    gGame.cash += gGame.mission.reward;
                    gGame.message = "SYSTEMS COMPROMISED: +$3500";
                    gGame.messageTimer = 3.5f;
                    gVoice.PlayActionSFX("hack.wav");
                    gHackTerminals[gGame.mission.targetIndex].used = true;
                    gGame.wantedLevel = std::max(0, gGame.wantedLevel - 2);
                }
            }
        }
    }
}

static void drawMissionObjective3D() {
    if (!gGame.mission.active || !hasValidMissionTarget(gGame.mission)) return;
    
    Vector3 pos = toRaylib(gGame.mission.targetPos);
    float beat = getBeatIntensity();
    float pulse = sinf(GetTime() * 6.0f) * 0.5f + 0.5f;
    Color col = (gGame.mission.type == MissionType::Delivery) ? LIME : GOLD;
    
    // Delivery/Goal Pillar
    DrawCylinderEx(Vector3{pos.x, pos.y + 12.0f + pulse, pos.z}, Vector3{pos.x, pos.y + 1.0f, pos.z}, 0.6f, 0.05f, 12, col);
    DrawCircle3D(Vector3{pos.x, pos.y + 0.15f, pos.z}, 6.0f, Vector3{1,0,0}, 90.0f, Fade(col, 0.2f + 0.2f * beat));

    if (gGame.mission.type == MissionType::Delivery) {
        StreetVehicle& targetV = gStreetVehicles[gGame.mission.targetIndex];
        if (!gGame.inVehicle || gGame.vehicleIndex != gGame.mission.targetIndex) {
            Vector3 vPos = toRaylib(targetV.position);
            DrawCylinderEx(Vector3{vPos.x, vPos.y + 6.0f, vPos.z}, Vector3{vPos.x, vPos.y + 1.5f, vPos.z}, 0.2f, 0.4f, 6, GREEN);
            DrawSphere(Vector3{vPos.x, vPos.y + 6.5f + pulse * 0.5f, vPos.z}, 0.5f, GREEN);
        }
    }
}

static void updateVehicleDriving(float dt) {
    if (!gGame.inVehicle || gGame.vehicleIndex < 0 || gGame.vehicleIndex >= (int)gStreetVehicles.size()) return;
    StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];

    // Radio Logic
    static bool prevR = false;
    bool rKey = keyDown('R');
    if (rKey && !prevR) {
        gGame.radioTrackIndex++;
        if (gGame.radioTrackIndex >= (int)gRadioTracks.size()) gGame.radioTrackIndex = -1;

        if (gGame.radioTrackIndex == -1) {
            if (IsMusicReady(gBGM)) StopMusicStream(gBGM);
            gGame.message = "RADIO: OFF";
            gGame.messageTimer = 1.0f;
        } else {
            if (IsMusicReady(gBGM)) {
                StopMusicStream(gBGM);
                UnloadMusicStream(gBGM);
            }
            gBGM = LoadMusicStream(gRadioTracks[gGame.radioTrackIndex].fileName.c_str());
            if (IsMusicReady(gBGM)) {
                gBGM.looping = true;
                PlayMusicStream(gBGM);
                gGame.message = "RADIO: " + gRadioTracks[gGame.radioTrackIndex].name;
                gGame.messageTimer = 2.0f;
            }
        }
    }
    prevR = rKey;

    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;

    // Advanced Input Processing
    float accelIn = (keyDown('W') ? 1.0f : (keyDown('S') ? -0.8f : 0.0f));
    float steerIn = (keyDown('A') ? 1.0f : (keyDown('D') ? -1.0f : 0.0f));
    bool drifting = keyDown(VK_SPACE) && std::fabs(v.speed) > 10.0f;

    // Drifting tire screech sound trigger
    if (drifting) {
        v.drifting = true;
        static float screechTimer = 0.0f;
        screechTimer -= dt;
        if (screechTimer <= 0.0f) {
            gVoice.PlaySpatialSFX("tire_screech.wav", v.position, 0.75f, 1.0f);
            screechTimer = 0.35f;
        }
    } else {
        v.drifting = false;
    }

    // Framework upgrades: Body roll and pitch simulation
    float targetRoll = steerIn * -0.12f * clampf(v.speed / 25.0f, 0.0f, 1.0f);
    float targetPitch = accelIn * 0.06f;
    v.roll = approach(v.roll, targetRoll, dt * 6.0f);
    v.pitch = approach(v.pitch, targetPitch, dt * 6.0f);

    float speedMult = 1.0f + (float)v.speedLevel * 0.20f;
    float nitroMult = 1.0f + (float)v.nitroLevel * 0.35f;

    bool nitro = keyDown(VK_SHIFT) && lead.nitroStamina > 5.0f;
    float power = (nitro ? 70.0f : 38.0f) * speedMult;
    float topSpd = (nitro ? 75.0f : 45.0f) * speedMult;

    static float nitroTrailTimer = 0.0f;
    if (nitro) {
        lead.nitroStamina -= dt * (30.0f / nitroMult);
        nitroTrailTimer = std::max(0.0f, nitroTrailTimer - dt);
        if (nitroTrailTimer <= 0.0f) {
            // Keep the exhaust readable without explosion-scale camera shake or
            // a particle burst whose rate changes with the render frame rate.
            spawnExplosion(add(v.position, Vec3{0, 0, -1.2f}), v.color, 0.0f, 4);
            nitroTrailTimer = 0.12f;
        }
    } else {
        nitroTrailTimer = 0.0f;
        lead.nitroStamina = std::min(100.0f, lead.nitroStamina + dt * 12.0f);
    }

    v.speed += accelIn * power * dt;
    if (std::fabs(accelIn) < 0.1f) v.speed = approach(v.speed, 0.0f, dt * 20.0f);
    v.speed = clampf(v.speed, -15.0f, topSpd);

    // Gear shift sound trigger
    static int lastVehIndex = -1;
    static int lastGear = 1;
    if (gGame.vehicleIndex != lastVehIndex) {
        lastVehIndex = gGame.vehicleIndex;
        lastGear = 1;
    }
    int currentGear = 1;
    if (v.speed > 48.0f) currentGear = 5;
    else if (v.speed > 36.0f) currentGear = 4;
    else if (v.speed > 24.0f) currentGear = 3;
    else if (v.speed > 12.0f) currentGear = 2;
    else currentGear = 1;

    if (currentGear != lastGear) {
        if (currentGear > lastGear && v.speed > 0.0f) {
            gVoice.PlayActionSFX("gear_shift.wav");
        }
        lastGear = currentGear;
    }

    // Advanced Steering: Drift framework
    float turnSpeed = drifting ? 4.2f : (nitro ? 1.4f : 2.6f);
    if (std::fabs(v.speed) > 1.5f) {
        float dir = (v.speed >= 0.0f ? 1.0f : -1.0f);
        v.heading += steerIn * turnSpeed * dt * dir;
    }

    float ch = cosf(v.heading), sh = sinf(v.heading);
    v.position.x += ch * v.speed * dt;
    v.position.z += sh * v.speed * dt;
    v.position.y = STREET_Y + 0.65f;


    // Car Shop Entry Check
    if (length(sub(v.position, gGame.carShopPos)) < 12.0f && std::fabs(v.speed) < 1.0f) {
        gGame.message = "PRESS 'H' TO ENTER TUNING SHOP";
        gGame.messageTimer = 0.1f;
        if (keyDown('H')) {
            gGame.phase = Phase::CarShop;
            gGame.menuSelectedShopItem = 0;
            v.speed = 0.0f;
        }
    }

    Runner& follower = gGame.lead == 0 ? gGame.sol : gGame.naya;
    lead.position = v.position;
    lead.velocity = Vec3{ch * v.speed, 0.0f, sh * v.speed};
    follower.position = add(lead.position, Vec3{0.0f, 0.0f, 2.5f});
    follower.velocity = lead.velocity;

    for (const auto& t : gTrafficCars) {
        float dx = v.position.x - t.position.x, dz = v.position.z - t.position.z;
        if (dx * dx + dz * dz < 10.0f && std::fabs(v.speed) > 6.0f) {
            gGame.openWorldTokens += 2;
            gGame.wantedLevel = std::min(5, gGame.openWorldTokens / 3);
            gGame.cash += 50;
            gGame.message = "HIT AND RUN!";
            gGame.messageTimer = 1.5f;
            gVoice.PlayActionSFX("alarm.wav");
            
            // Play collision sound scaled by impact force
            float impactForce = std::fabs(v.speed) / topSpd;
            gVoice.PlaySpatialSFX("car_collision.wav", v.position, impactForce, 0.85f + (1.0f - impactForce) * 0.3f);
            break;
        }
    }
}

static void tryEnterExitVehicle() {
    static bool prevF = false;
    bool f = keyDown('F');
    if (!f || prevF || gGame.phase != Phase::Running || !gGame.gtaMode) { prevF = f; return; }
    prevF = f;
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    if (gGame.inVehicle || gGame.inHelicopter) {
        if (gGame.inVehicle) {
            // Trigger shutdown sound on exit
            StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];
            if (v.carType == 1) {
                gVoice.PlayActionSFX("engine_sports_shutdown.wav");
            } else if (v.carType == 2) {
                gVoice.PlayActionSFX("engine_truck_shutdown.wav");
            } else {
                gVoice.PlayActionSFX("engine_sedan_shutdown.wav");
            }

            gStreetVehicles[gGame.vehicleIndex].occupied = false;
            gStreetVehicles[gGame.vehicleIndex].speed = 0.0f;
            gGame.inVehicle = false;
            gGame.vehicleIndex = -1;
            lead.position.y = STREET_Y + 1.2f;
        } else if (gGame.inHelicopter) {
            gHelicopters[gGame.helicopterIndex].occupied = false;
            gGame.inHelicopter = false;
            gGame.helicopterIndex = -1;
            lead.position.y = lead.position.y + 1.0f;
        }
        gGame.message = "EXITED VEHICLE";
        gGame.messageTimer = 1.5f;
    } else {
        // Try helicopter first
        for (size_t i = 0; i < gHelicopters.size(); i++) {
            if (gHelicopters[i].occupied) continue;
            float dx = lead.position.x - gHelicopters[i].position.x;
            float dy = lead.position.y - gHelicopters[i].position.y;
            float dz = lead.position.z - gHelicopters[i].position.z;
            if (dx * dx + dy * dy + dz * dz < 40.0f) {
                gGame.inHelicopter = true;
                gGame.helicopterIndex = (int)i;
                gHelicopters[i].occupied = true;
                gGame.message = "WASD/SPACE/CTRL TO FLY | F TO EXIT";
                gGame.messageTimer = 2.5f;
                return;
            }
        }
        
        for (size_t i = 0; i < gStreetVehicles.size(); i++) {
            if (gStreetVehicles[i].occupied) continue;
            float dx = lead.position.x - gStreetVehicles[i].position.x;
            float dz = lead.position.z - gStreetVehicles[i].position.z;
            if (dx * dx + dz * dz < 18.0f) {
                gGame.inVehicle = true;
                gGame.vehicleIndex = (int)i;
                gStreetVehicles[i].occupied = true;
                gGame.message = "WASD TO DRIVE | F TO EXIT";
                gGame.messageTimer = 2.5f;

                // Trigger startup sound on entry
                if (gStreetVehicles[i].carType == 1) {
                    gVoice.PlayActionSFX("engine_sports_startup.wav");
                } else if (gStreetVehicles[i].carType == 2) {
                    gVoice.PlayActionSFX("engine_truck_startup.wav");
                } else {
                    gVoice.PlayActionSFX("engine_sedan_startup.wav");
                }
                return;
            }
        }
        gGame.message = "NO VEHICLE NEARBY";
        gGame.messageTimer = 1.0f;
    }
}

static void setupCourse() {
    gBuildings.clear(); gObstacles.clear(); gClouds.clear(); gBackdrop.clear(); gTokens.clear(); gCheckpoints.clear(); gTrees.clear(); gRooftopDetails.clear(); gDragons.clear();
    gPlanes.clear(); gFlyingCars.clear(); gBirds.clear(); gPowerUps.clear(); gEnergyDrinks.clear(); gDrones.clear(); gCitizens.clear();
    gMovingPlatforms.clear(); gPuddles.clear();
    gHackTerminals.clear();
    gCityDecorations.clear();
    gStreetVehicles.clear(); gTrafficCars.clear();
    
    gSun.position = Vec3{50.0f, 45.0f, -12.0f}; gSun.radius = 8.5f; gSun.intensity = 1.0f;

    float finishX = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
    COLORREF theme = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].themeColor;

    gGame.loadedChunks.clear();
    // Mission loads always use the bounded rooftop course. Keep the legacy
    // sandbox flags cleared so stale state cannot activate GTA gameplay.
    gGame.openWorldMode = false;
    gGame.gtaMode = false;
    
    // STARTING HUB (Guaranteed safe start)
    if (!gGame.openWorldMode) {
        gBuildings.push_back(Building{0.0f, 0.0f, 60.0f, 18.0f, 0.0f, rgb(43, 61, 78), theme, 0});
    }

    std::vector<Building> proceduralBuildings;
    float cursorX = 52.0f;
    if (!gGame.openWorldMode) {
        while (cursorX < finishX + 60.0f) {
            float bWidth = 18.0f + (float)(rand() % 22);
            float bDepth = 14.0f + (float)(rand() % 8);
            float bHeight = -2.0f + (float)(rand() % 12);
            
            // Difficulty scaling based on distance
            if (cursorX > 400.0f) bHeight += (float)(rand() % 15);
            if (gGame.currentSeason == 2) bHeight += 10.0f; // Industrial Silos

            // MODERN COLORIZATION: Use vibrant, varied colors instead of dark gray
            COLORREF bCol = gEnvVisuals.modernColorScheme ? 
                generateModernBuildingColor(cursorX, (float)(rand()%10-5), rand(), gGame.currentSeason) :
                rgb(30 + rand()%30, 40 + rand()%30, 50 + rand()%40);
            int tex = rand() % 3;
            
            gBuildings.push_back(Building{cursorX, (float)(rand()%10-5), bWidth, bDepth, bHeight, bCol, theme, tex});

            // Auto-Develop Obstacles based on building data
            if (rand() % 100 < 45) {
                float ox = cursorX + (float)(rand()%(int)bWidth - bWidth*0.5f)*0.6f;
                addObstacleOnSurface(ox, (float)(rand()%6-3), 2.5f, 2.5f, 1.2f, shade(bCol, 0.7f), theme, true, "vent");
            }
            
            cursorX += bWidth + 6.0f + (float)(rand() % 12);
        }

        for (const auto& b : gBuildings) {
                // Generate puddles for Season 1 (Rainy)
                if (gGame.currentSeason == 1 && rand() % 100 < 38 && b.x > 30.0f) {
                    gPuddles.push_back(Puddle{{b.x + (float)(rand()%10-5), b.top + 0.02f, b.z + (float)(rand()%8-4)}, 2.2f + (float)(rand()%4)});
                }
                
                // Procedural Rooftop Detail Objects
                if (b.width > 15.0f && rand() % 100 < 60) {
                    int count = 1 + rand() % 2;
                    for (int d = 0; d < count; d++) {
                        float dx = b.x + (float)(rand() % (int)b.width - b.width*0.5f) * 0.8f;
                        float dz = b.z + (float)(rand() % (int)b.depth - b.depth*0.5f) * 0.8f;
                        gRooftopDetails.push_back(RooftopDetail{Vec3{dx, b.top, dz}, rand() % 4, (float)(rand() % 360)});
                    }
                }
        }
        
        struct TempPlatform { float x; float z; float width; float depth; float top; float startX, endX; float startZ, endZ; float speed; float timeOffset; COLORREF color; COLORREF trim; bool isCyber; };
        std::vector<TempPlatform> presetPlatforms = {
            {580.0f, 0.0f, 8.0f, 8.0f, 9.0f, 570.0f, 595.0f, 0.0f, 0.0f, 1.2f, 0.0f, rgb(0, 10, 10), rgb(0, 255, 255), true},
            {625.0f, 5.0f, 10.0f, 6.0f, 12.0f, 625.0f, 625.0f, -6.0f, 6.0f, 1.5f, 1.5f, rgb(10, 0, 10), rgb(255, 0, 255), true},
            {680.0f, -4.0f, 12.0f, 12.0f, 6.0f, 670.0f, 700.0f, -4.0f, -4.0f, 1.0f, 3.0f, rgb(0, 10, 5), rgb(0, 255, 100), true}
        };
        for (const auto& p : presetPlatforms) {
            if (p.x < finishX - 10.0f) {
                gMovingPlatforms.push_back(MovingPlatform{p.x, p.z, p.width, p.depth, p.top, p.startX, p.endX, p.startZ, p.endZ, p.speed, p.timeOffset, p.color, theme, p.isCyber});
            }
        }

        // Spawn Bird Flocks
        for (int i = 0; i < 5; i++) {
            float fx = (float)(i * 200 + rand() % 100);
            for (int j = 0; j < 6; j++) {
                Bird b;
                b.position = Vec3{ fx + (float)(rand() % 20), 40.0f + (float)(rand() % 20), (float)(rand() % 20 - 10) };
                b.velocity = Vec3{ 5.0f + (float)(rand() % 5), 0.0f, 0.0f };
                b.flap = (float)(rand() % 100); b.scale = 0.2f + (float)(rand() % 20) * 0.01f; b.color = rgb(245, 245, 245);
                gBirds.push_back(b);
            }
        }

        for (int i = 0; i < 12; i++) {
            float dx = (float)(i * 80);
            if (dx < finishX + 100.0f) {
                Dragon d;
                d.position = Vec3{ dx, 22.0f + (float)(rand() % 25), (float)(rand() % 40 - 20) };
                d.velocity = Vec3{ (float)(rand() % 6 + 12), 0, 0 };
                d.flapPhase = (float)(rand() % 100);
                d.fireTimer = (float)(rand() % 30) * 0.1f;
                d.active = true;
                gDragons.push_back(d);
            }
        }

        for (int i = 0; i < 60; i++) {
            float tx = (float)(i * 18);
            if (tx < finishX - 10.0f) {
                float tz = (i % 2 == 0) ? -7.2f : 7.2f;
                float top = 0.0f;
                if (roofAt(tx, tz, top)) {
                    Tree tree;
                    tree.position = {tx, top, tz};
                    tree.height = 7.0f + (rand() % 100) * 0.06f;
                    tree.trunkWidth = 0.4f;
                    tree.canopyRadius = 2.0f + (rand() % 100) * 0.01f;
                    tree.trunkColor = rgb(80, 50, 35);
                    tree.leafColor = rgb(30, 110 + (rand() % 40), 40);
                    gTrees.push_back(tree);
                }
            }
        }

        for (int i = 0; i < 24; ++i) {
            float x = (float)(rand() % 1600 - 400);
            float z = 60.0f + (float)(rand() % 200);
            float y = 35.0f + (float)(rand() % 40);
            gClouds.push_back(Cloud{ Vec3{x, y, z}, 20.0f + rand() % 30, 8.0f + rand() % 15, 2.0f + (rand() % 100) * 0.04f });
        }

        auto addJumpPad = [](float x, float z, float width, float depth) {
            float base = 0.0f;
            if (roofAt(x, z, base)) {
                gObstacles.push_back(Obstacle{x, z, width, depth, base, base + 0.4f, rgb(0, 255, 255), rgb(255, 255, 255), true, "jump_pad"});
            }
        };
        if (335.0f < finishX - 10.0f) addJumpPad(335.0f, 0.0f, 6.0f, 6.0f);
        if (535.0f < finishX - 10.0f) addJumpPad(535.0f, 0.0f, 8.0f, 8.0f);
        if (830.0f < finishX - 10.0f) addJumpPad(830.0f, 3.0f, 5.0f, 5.0f);

        struct TempObstacle { float x; float z; float width; float depth; float height; COLORREF color; COLORREF trim; bool climbable; std::string kind; };
        std::vector<TempObstacle> presetObstacles = {
            {12.0f, -2.0f, 2.6f, 2.6f, 0.95f, rgb(28, 48, 62), theme, true, "vent"},
            {27.0f, 2.2f, 1.3f, 5.3f, 1.45f, rgb(20, 35, 48), theme, true, "billboard"},
            {39.0f, 1.0f, 4.2f, 1.6f, 0.72f, rgb(35, 54, 66), theme, true, "duct"},
            {56.0f, -4.5f, 2.0f, 2.6f, 1.75f, rgb(26, 40, 55), theme, true, "wall"},
            {75.0f, -2.5f, 4.5f, 1.3f, 0.55f, rgb(22, 37, 50), theme, true, "rail"},
            {82.5f, -1.8f, 3.3f, 2.0f, 0.68f, rgb(28, 48, 62), theme, true, "step"},
            {90.5f, -2.2f, 3.6f, 2.2f, 0.88f, rgb(31, 52, 67), theme, true, "step"},
            {98.5f, -3.0f, 3.9f, 2.5f, 1.07f, rgb(35, 54, 66), theme, true, "step"},
            {370.0f, 4.0f, 2.6f, 2.6f, 3.25f, rgb(50, 50, 50), theme, false, "tower"},
            {455.0f, 5.0f, 5.2f, 1.3f, 0.98f, rgb(40, 60, 40), theme, true, "solar"},
            {550.0f, -4.0f, 2.6f, 2.6f, 1.95f, rgb(5, 5, 15), theme, true, "cyber_tower"},
            {650.0f, 8.0f, 9.7f, 1.3f, 0.78f, rgb(5, 15, 5), theme, true, "cyber_rail"},
            {790.0f, 3.0f, 12.0f, 2.0f, 1.5f, rgb(40, 40, 50), theme, true, "narrow_ledge"},
            {830.0f, -2.0f, 4.0f, 4.0f, 8.0f, rgb(10, 10, 10), theme, true, "needle_spire"}
        };
        for (const auto& obs : presetObstacles) {
            if (obs.x < finishX - 10.0f) {
                addObstacleOnSurface(obs.x, obs.z, obs.width, obs.depth, obs.height, obs.color, theme, obs.climbable, obs.kind);
            }
        }

        struct TempDrone { float x; float z; float radius; float speed; };
        std::vector<TempDrone> presetDrones = {
            {101.0f, -4.0f, 4.0f, 1.5f},
            {213.0f, -3.0f, 5.0f, 2.0f},
            {410.0f, -2.0f, 6.0f, 1.2f},
            {830.0f, -2.0f, 8.0f, 2.5f},
            {940.0f, 0.0f, 10.0f, 2.0f}
        };
        for (const auto& d : presetDrones) {
            if (d.x < finishX - 10.0f) {
                spawnDrone(d.x, d.z, d.radius, d.speed);
            }
        }

        // Industrial Pipes and Turbines for Season 3
        if (gGame.currentSeason == 2) {
            for (int i = 0; i < 20; i++) {
                float px = 30.0f + i * 45.0f;
                float top = 0;
                if (px < finishX && roofAt(px, 0, top)) {
                    gRooftopDetails.push_back(RooftopDetail{Vec3{px, top, (float)(rand()%10-5)}, (rand()%2 == 0 ? 4 : 5), (float)(rand()%360)});
                }
            }
        }

        struct TempCitizen { float x; float z; };
        std::vector<TempCitizen> presetCitizens = {
            {36.0f, 5.0f},
            {134.0f, -1.0f},
            {252.0f, 3.0f},
            {370.0f, 6.0f}
        };
        for (const auto& c : presetCitizens) {
            if (c.x < finishX - 10.0f) {
                spawnCitizen(c.x, c.z);
            }
        }

        for (int i = 0; i < 60; ++i) {
            float x = -50.0f + i * 13.0f;
            if (x < finishX + 150.0f) {
                float z = 45.0f + (float)((i * 19) % 34);
                float width = 7.0f + (float)((i * 7) % 8); float depth = 7.0f + (float)((i * 5) % 8);
                float top = -18.0f + (float)((i * 11) % 16);
                COLORREF color = rgb(24 + (i % 4) * 8, 37 + (i % 5) * 7, 54 + (i % 3) * 9);
                gBackdrop.push_back(Building{x, z, width, depth, top, color, shade(color, 1.2f)});
            }
        }

        float tokenX[] = {10.0f, 34.0f, 51.0f, 70.0f, 89.0f, 111.0f, 133.0f, 153.0f, 175.0f, 197.0f, 216.0f, 237.0f, 253.0f, 274.0f, 292.0f, 321.0f, 750.0f, 790.0f, 830.0f, 875.0f};
        for (int i = 0; i < 20; ++i) {
            if (tokenX[i] < finishX - 10.0f) {
                float top = 0.0f; float z = (i % 3 == 0) ? 2.0f : ((i % 3 == 1) ? -2.5f : 5.0f);
                roofAt(tokenX[i], z, top);
                gTokens.push_back(Token{Vec3{tokenX[i], top + 4.1f + (i % 2) * 1.3f, z}, false});
            }
        }

        struct TempCheckpoint { float x; std::string label; };
        std::vector<TempCheckpoint> presetCheckpoints = {
            {56.0f, "Checkpoint 1"},
            {126.0f, "Checkpoint 2"},
            {202.0f, "Checkpoint 3"},
            {276.0f, "Checkpoint 4"},
            {410.0f, "Checkpoint 5"},
            {520.0f, "Enter Cyber District"},
            {630.0f, "Checkpoint 7"},
            {750.0f, "Ascending Pinnacle"},
            {860.0f, "Skyline Summit"}
        };
        for (const auto& pc : presetCheckpoints) {
            if (pc.x < finishX - 25.0f) {
                gCheckpoints.push_back(Checkpoint{pc.x, pc.label});
            }
        }
        gCheckpoints.push_back(Checkpoint{finishX, "Level Finish!"});
        
        if (48.0f < finishX - 10.0f) spawnPowerUp(48.0f, 0.0f, "speedboost");
        if (95.0f < finishX - 10.0f) spawnPowerUp(95.0f, 2.0f, "shield");
        
        for (int i = 1; i <= 10; ++i) {
            float drink_x = (float)(i * 50);
            if (i > 6) drink_x = 400.0f + (i - 6) * 120.0f;
            if (drink_x < finishX - 15.0f) {
                float drink_z = (i % 2 == 0) ? 3.0f : -3.0f;
                spawnEnergyDrink(drink_x, drink_z);
            }
        }
    }

    if (gGame.openWorldMode) setupGTAWorld();

    // [Graphics Pack] Visual-only palette upgrade & non-collidable decorations (gameplay unchanged)
    if (!gGame.openWorldMode) {
        envEnhanceBuildingAppearanceInPlace();
        spawnEnvironmentDecorations(finishX);
    }
}

static constexpr int RUNNER_EXTRA_AIR_JUMPS = 1;

static Runner makeRunner(const std::string& name, const std::string& role, const std::string& ability, float x, float y, float z, COLORREF suit, COLORREF trim, COLORREF gear, COLORREF trail, COLORREF hair, COLORREF skin) {
    // Value-initialize the complete gameplay state.  The runner is updated
    // every frame, so an uninitialized timer or action flag can otherwise
    // manifest as unintended movement on a fresh run.
    Runner runner{};
    runner.name = name; runner.position = Vec3{x, y, z}; runner.velocity = Vec3{0.0f, 0.0f, 0.0f};
    runner.suit = suit; runner.trim = trim; runner.gear = gear; runner.trail = trail; runner.hair = hair; runner.skin = skin;
    runner.role = role; runner.ability = ability;
    runner.grounded = true; runner.dashReady = true; runner.dashTimer = 0.0f; runner.facing = 1.0f;
    runner.lastGrounded = 0.0f; runner.lastWall = -99.0f; runner.jumpBuffer = 0.0f; runner.landTimer = 0.0f;
    runner.vaultTimer = 0.0f; runner.slideTimer = 0.0f; runner.abilityCooldown = 0.0f; runner.stamina = 100.0f; runner.focus = 50.0f;
    runner.airTime = 0.0f; runner.combo = 0; runner.wallSide = 0;
    runner.hydroplaneTimer = 0.0f;
    runner.airJumps = RUNNER_EXTRA_AIR_JUMPS;
    runner.hitTimer = 0.0f;
    
    if (name == "Naya") {
        runner.bodyType = BODY_ATHLETIC;
        runner.hairStyle = HAIR_BOB;
        runner.hairColor = COLOR_CRIMSON;
        runner.outfitStyle = OUTFIT_FULLSUIT;
        runner.outfitColor = COLOR_VIOLET;
    }
    return runner;
}

static void applyStoredAppearanceToRunner(Runner& runner, int hairColor, int outfitColor) {
    if (hairColor >= 0 && hairColor < COLOR_COUNT) {
        runner.hairColor = hairColor;
        runner.hair = getPresetColor(hairColor);
    }
    if (outfitColor >= 0 && outfitColor < COLOR_COUNT) {
        runner.outfitColor = outfitColor;
        runner.suit = getPresetColor(outfitColor);
    }
}

static void resetGame(bool playMissionIntro) {
    const int selectedLead = gGame.lead == 1 ? 1 : 0;
    static bool firstLoad = true;
    if (firstLoad) {
        loadProgression();
        gGame.currentSeason = 0;
        gGame.currentLevel = 0;
        gGame.menuSelectedSeason = 0;
        gGame.menuSelectedLevel = 0;
        gGame.menuSelectedCharacter = 0;
        gGame.menuSkillSelectedStat = 0;
        gGame.ghostPlaybackTime = 0.0f;
        gGame.weatherIntensity = 0.0f;
        gGame.storyTrust = 50;
        gGame.storyResolve = 50;
        gGame.storyClarity = 0;
        for (int i = 0; i < STORY_CHOICE_COUNT; ++i) gGame.storyChoice[i] = -1;
        firstLoad = false;
    }

    // Validate mission identifiers at the reset boundary before any level
    // table access or world generation.
    if (gGame.currentSeason < 0 || gGame.currentSeason >= 3) gGame.currentSeason = 0;
    const int levelCount = getSeasonLevelCount(gGame.currentSeason);
    if (gGame.currentLevel < 0 || gGame.currentLevel >= levelCount ||
        LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].name == "") {
        gGame.currentLevel = 0;
    }

    gVoice.StopCharacterVoice();
    gGame.storyChoiceActive = false;
    gGame.automaticMissionAdvancePending = false;
    gGame.completionTransitionTimer = 0.0f;
    gMissionResult = MissionResultSnapshot{};
    gGame.storyChapter = storyChapterForLevel(gGame.currentSeason, gGame.currentLevel);
    setupCourse();
    resetWorldSimulationForMission(gGame.currentSeason, gGame.currentLevel);
    MissionManager::Begin(gGame.missionProgress,
                          LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel],
                          gGame.currentSeason, gGame.currentLevel,
                          std::max(0, (int)gCheckpoints.size() - 1));
    resetKite();
    gParticles.clear();
    // Reserve once per reset so burst feedback cannot reallocate during play.
    gParticles.reserve(GAMEPLAY_PARTICLE_CAP);
    gNayaRadiumTrail.clear();
    gSolRadiumTrail.clear();
    gNayaHairStrands.clear();
    gSolHairStrands.clear();
    gGame.phase = Phase::Ready;
    gGame.naya = makeRunner("Naya", "speed runner", "Vault Boost", -8.0f, 1.5f, -1.6f, rgb(255, 95, 136), rgb(255, 200, 90), rgb(42, 26, 48), rgb(255, 149, 89), rgb(28, 21, 32), rgb(189, 127, 97));
    gGame.sol = makeRunner("Sol", "precision runner", "Anchor Step", -12.2f, 1.5f, 1.9f, rgb(36, 210, 194), rgb(117, 217, 255), rgb(20, 58, 64), rgb(105, 237, 255), rgb(74, 43, 26), rgb(143, 95, 75));
    gGame.naya.glowLevel = gGame.glowUpgrade[0];
    gGame.naya.glowStyle = 1;
    gGame.sol.glowLevel = gGame.glowUpgrade[1];
    gGame.sol.glowStyle = 1;
    applyStoredAppearanceToRunner(gGame.naya, gPlayerAppearance.nayaHairColor,
                                  gPlayerAppearance.nayaOutfitColor);
    applyStoredAppearanceToRunner(gGame.sol, gPlayerAppearance.solHairColor,
                                  gPlayerAppearance.solOutfitColor);
    if (gGame.openWorldMode) {
        gGame.naya.position = Vec3{12.0f, STREET_Y + 1.5f, -2.0f};
        gGame.sol.position = Vec3{12.0f, STREET_Y + 1.5f, 2.0f};
    }
    gGame.lead = selectedLead; gGame.sync = 64.0f; gGame.checkpoint = 0;
    gLeadPathHistory.clear();
    gFollowerPathDistance = 0.0f;
    gFollowerPathAcquired = false;
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
    LogStartup("[ResetMovementDiagnostic] lead=%s Naya=(%.3f,%.3f,%.3f) Sol=(%.3f,%.3f,%.3f)\n",
        gGame.lead == 0 ? "Naya" : "Sol",
        gGame.naya.position.x, gGame.naya.position.y, gGame.naya.position.z,
        gGame.sol.position.x, gGame.sol.position.y, gGame.sol.position.z);
#endif
    gGame.flow = 1.0f;
    gGame.weatherIntensity = 0.0f;
    gGame.eventTimer = 5.0f;
    gGame.checkpointNaya = gGame.naya.position; gGame.checkpointSol = gGame.sol.position;
    gGame.chemistryChat = {"", 0.0f, 0};
    gGame.time = 0.0f; gGame.previousJump = false; gGame.previousDash = false; gGame.previousSwap = false;
    gGame.ghostPlaybackTime = 0.0f;
    gGame.previousSyncLeap = false; gGame.previousPause = false; gGame.previousRestart = false; gGame.previousEnter = false;
    gGame.isFPSMode = false;
    gCameraOrbitYaw = 0.0f;
    gCameraOrbitPitch = 0.0f;
    gCameraNeedsReset = true;
    gGame.wantedLevel = 0;
    gGame.openWorldTokens = 0;
    gGame.policeScannerTimer = 5.0f;
    gGame.inVehicle = false;
    gGame.vehicleIndex = -1;
    // Contracts reference entities rebuilt by setupCourse(), so never carry
    // an active target across a restart or level transition.
    gGame.mission = Mission{};
    if (gGame.gtaMode) gGame.cash = 500;
    clearStoryRuntime();
    gGame.storyCinematic = StoryCinematicState();
    gGame.storyCinematic.setbackTriggerX = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX * 0.45f;
    if (!playMissionIntro && hasMissionStory(gGame.currentSeason, gGame.currentLevel)) {
        gGame.storyCinematic.phase = CinematicStoryPhase::Chase1;
    }

    if (hasMissionStory(gGame.currentSeason, gGame.currentLevel)) {
        gGame.message = "CHAPTER " + std::to_string(gGame.storyChapter + 1) + ": " + currentStoryChapter().title;
    } else {
        gGame.message = "MISSION " + std::to_string(gGame.currentLevel + 1) + ": " + LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].name;
    }
    gGame.messageTimer = 5.0f; gGame.flowCombo = 0; gScore = 0;


    resetLevelStats();
    gCurrentRunFrames.clear(); // Clear frames for current run
}

// ============================================================================
