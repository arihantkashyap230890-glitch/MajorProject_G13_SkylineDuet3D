// PLAYER PROFILE SCREEN AND PROFILE-AWARE CAMPAIGN PERSISTENCE

struct PlayerProfileScreenState {
    std::string name;
    std::string age;
    std::string message;
    std::string searchedName;
    std::vector<skyline::PlayerProfileSummary> matches;
    int selectedMatch = 0;
    int firstVisibleMatch = 0;
    int focusedField = 0;
    bool allowCancel = false;
};

static PlayerProfileScreenState gPlayerProfileScreen;

static Rectangle playerProfilePanelBounds() {
    const float width = std::min(1080.0f, (float)gWidth - 48.0f);
    const float height = std::min(648.0f, (float)gHeight - 28.0f);
    return Rectangle{((float)gWidth - width) * 0.5f, ((float)gHeight - height) * 0.5f,
                     width, height};
}

static Rectangle playerProfileNameBounds() {
    const Rectangle panel = playerProfilePanelBounds();
    return Rectangle{panel.x + 90.0f, panel.y + 128.0f, panel.width - 180.0f, 48.0f};
}

static Rectangle playerProfileAgeBounds() {
    const Rectangle panel = playerProfilePanelBounds();
    return Rectangle{panel.x + 90.0f, panel.y + 207.0f, panel.width - 180.0f, 48.0f};
}

static Rectangle playerProfileActionBounds(int action) {
    const Rectangle panel = playerProfilePanelBounds();
    const float gap = 14.0f;
    const float width = (panel.width - 180.0f - gap * 2.0f) / 3.0f;
    return Rectangle{panel.x + 90.0f + action * (width + gap), panel.y + 278.0f, width, 48.0f};
}

static Rectangle playerProfileMatchBounds(int row) {
    const Rectangle panel = playerProfilePanelBounds();
    return Rectangle{panel.x + 78.0f, panel.y + 346.0f + row * 48.0f,
                     panel.width - 156.0f, 42.0f};
}

static Rectangle playerProfileRetryBounds() {
    const Rectangle panel = playerProfilePanelBounds();
    return Rectangle{panel.x + panel.width - 150.0f, panel.y + 77.0f, 70.0f, 32.0f};
}

static bool profileNameCharacterAllowed(int codepoint) {
    return (codepoint >= 'A' && codepoint <= 'Z') ||
           (codepoint >= 'a' && codepoint <= 'z') ||
           (codepoint >= '0' && codepoint <= '9') || codepoint == ' ' ||
           codepoint == '-' || codepoint == '_' || codepoint == '\'' || codepoint == '.';
}

static bool parseProfileAge(const std::string& text, int& age, std::string& error) {
    if (text.empty()) {
        error = "Enter your age as a whole number from 1 to 120.";
        return false;
    }
    int value = 0;
    for (unsigned char character : text) {
        if (character < '0' || character > '9') {
            error = "Age must contain digits only.";
            return false;
        }
        value = value * 10 + (character - '0');
        if (value > 120) {
            error = "Enter a whole-number age from 1 to 120.";
            return false;
        }
    }
    if (!skyline::PlayerDatabase::ValidateAge(value, error)) return false;
    age = value;
    return true;
}

static bool validateProfileForm(std::string& normalizedName, int& age) {
    std::string error;
    if (!skyline::PlayerDatabase::NormalizeAndValidateName(gPlayerProfileScreen.name,
                                                            normalizedName, error)) {
        gPlayerProfileScreen.message = error;
        gPlayerProfileScreen.focusedField = 0;
        return false;
    }
    if (!parseProfileAge(gPlayerProfileScreen.age, age, error)) {
        gPlayerProfileScreen.message = error;
        gPlayerProfileScreen.focusedField = 1;
        return false;
    }
    gPlayerProfileScreen.name = normalizedName;
    gPlayerProfileScreen.age = std::to_string(age);
    return true;
}

static void invalidateProfileSearch() {
    gPlayerProfileScreen.matches.clear();
    gPlayerProfileScreen.searchedName.clear();
    gPlayerProfileScreen.selectedMatch = 0;
    gPlayerProfileScreen.firstVisibleMatch = 0;
}

static std::string profilePathToUtf8(const std::wstring& path) {
    if (path.empty()) return std::string();
    const int required = WideCharToMultiByte(CP_UTF8, 0, path.c_str(), (int)path.size(), nullptr, 0, nullptr, nullptr);
    if (required <= 0) return std::string();
    std::string result((size_t)required, '\0');
    WideCharToMultiByte(CP_UTF8, 0, path.c_str(), (int)path.size(), &result[0], required, nullptr, nullptr);
    return result;
}

static bool initializePlayerDatabase() {
    std::string error;
    std::wstring databasePath;
    if (!skyline::PlayerDatabase::DefaultLocalAppDataPath(databasePath, error)) {
        gPlayerDatabaseReady = false;
        gPlayerDatabaseError = error;
        LogError("[ProfileDB] ready=false stage=resolve_path decision=path_unavailable source_schema=unknown "
                 "target_schema=4 supported_schema=1..4 migration_result=not_started backup_result=not_attempted "
                 "sqlite_code=0 recovery_attempted=0 mutation_committed=0 error=%s\n", error.c_str());
        return false;
    }
    const size_t pathSeparator = databasePath.find_last_of(L"\\/");
    const std::wstring saveDirectory = pathSeparator == std::wstring::npos
        ? std::wstring() : databasePath.substr(0, pathSeparator);
    const DWORD attributes = GetFileAttributesW(databasePath.c_str());
    const bool databaseExists = attributes != INVALID_FILE_ATTRIBUTES &&
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    LogStartup("[ProfileDB] stage=resolve_path build=%s save_directory=%s database_path=%s database_exists=%d "
               "supported_schema=1..4\n", SKYLINE_BUILD_VERSION,
               profilePathToUtf8(saveDirectory).c_str(), profilePathToUtf8(databasePath).c_str(),
               databaseExists ? 1 : 0);

    if (!gPlayerDatabase.Open(databasePath, error)) {
        gPlayerDatabaseReady = false;
        gPlayerDatabaseError = error;
        const bool migrationFailed = gPlayerDatabase.CompatibilityDecision() == "migration_blocked_backup_failed" ||
            gPlayerDatabase.InitializationStage().find("migration_") == 0;
        const char* migrationResult = migrationFailed
            ? (gPlayerDatabase.MutationCommitted() ? "partial_committed_retryable" : "failed_rolled_back")
            : "not_started";
        LogError("[ProfileDB] ready=false stage=%s decision=%s source_schema=%d target_schema=4 "
                 "supported_schema=1..4 migration_result=%s sqlite_code=%d backup=%s backup_result=%s "
                 "recovery_attempted=%d mutation_committed=%d error=%s\n",
                 gPlayerDatabase.InitializationStage().c_str(),
                 gPlayerDatabase.CompatibilityDecision().c_str(),
                 gPlayerDatabase.DetectedSchemaVersion(), migrationResult,
                 gPlayerDatabase.LastSqliteErrorCode(),
                 profilePathToUtf8(gPlayerDatabase.LastBackupPath()).empty() ? "none" :
                    profilePathToUtf8(gPlayerDatabase.LastBackupPath()).c_str(),
                 gPlayerDatabase.BackupResult().c_str(),
                 gPlayerDatabase.RecoveryAttempted() ? 1 : 0,
                 gPlayerDatabase.MutationCommitted() ? 1 : 0, error.c_str());
        return false;
    }
    gPlayerDatabaseReady = true;
    gPlayerDatabaseError.clear();
    const char* migrationResult = gPlayerDatabase.MutationCommitted() ? "applied" : "not_needed";
    LogStartup("[ProfileDB] ready=true stage=%s decision=%s source_schema=%d target_schema=4 "
               "supported_schema=1..4 migration_result=%s sqlite_code=0 backup=%s backup_result=%s "
               "recovery_attempted=%d mutation_committed=%d\n",
               gPlayerDatabase.InitializationStage().c_str(),
               gPlayerDatabase.CompatibilityDecision().c_str(),
               gPlayerDatabase.DetectedSchemaVersion(), migrationResult,
               profilePathToUtf8(gPlayerDatabase.LastBackupPath()).empty() ? "none" :
                    profilePathToUtf8(gPlayerDatabase.LastBackupPath()).c_str(),
               gPlayerDatabase.BackupResult().c_str(),
               gPlayerDatabase.RecoveryAttempted() ? 1 : 0,
               gPlayerDatabase.MutationCommitted() ? 1 : 0);
    return true;
}

static const char* playerDatabaseStatusLabel() {
    if (gPlayerDatabaseReady) return "DATABASE READY";
    if (gPlayerDatabaseError.find("LOCALAPPDATA") != std::string::npos ||
        gPlayerDatabaseError.find("Could not create the Skyline Duet 3D profile folder") != std::string::npos ||
        gPlayerDatabaseError.find("profile path is not a directory") != std::string::npos) {
        return "DATABASE INACCESSIBLE";
    }
    const std::string& decision = gPlayerDatabase.CompatibilityDecision();
    if (decision == "unsupported_newer_schema") return "DATABASE VERSION MISMATCH";
    if (decision == "schema_3_layout_not_compatible" || decision == "schema_4_layout_not_compatible" ||
        decision == "unrecognized_schema_layout" ||
        decision == "invalid_schema_metadata" || decision == "unversioned_database_objects") {
        return "DATABASE SCHEMA UNRECOGNIZED";
    }
    if (decision == "migration_blocked_backup_failed" ||
        gPlayerDatabase.InitializationStage().find("migration_") == 0) {
        return "DATABASE UPDATE FAILED";
    }
    if (decision == "database_unreadable" || decision == "database_integrity_failed") {
        return "DATABASE NEEDS RECOVERY";
    }
    if (gPlayerDatabaseError.find("locked") != std::string::npos ||
        gPlayerDatabaseError.find("busy") != std::string::npos) {
        return "DATABASE BUSY";
    }
    if (gPlayerDatabaseError.find("permission") != std::string::npos ||
        gPlayerDatabaseError.find("access") != std::string::npos) {
        return "DATABASE INACCESSIBLE";
    }
    return "DATABASE UNAVAILABLE";
}

static std::vector<skyline::MissionDefinition> playerMissionCatalog() {
    std::vector<skyline::MissionDefinition> missions;
    for (int season = 0; season < 3; ++season) {
        for (int level = 0; level < getSeasonLevelCount(season); ++level) {
            const LevelDef& definition = LEVEL_DEFS[season][level];
            if (definition.name.empty()) break;
            if (definition.missionId.empty()) continue;
            missions.push_back(skyline::MissionDefinition{
                definition.missionId, definition.nextMissionId, season, level
            });
        }
    }
    return missions;
}

static skyline::PlayerProgressState capturePlayerProgressState() {
    skyline::PlayerProgressState progress = gPlayerProfileProgress;
    for (int season = 0; season < 3; ++season) {
        for (int level = 0; level < 10; ++level) {
            progress.levelCompleted[season][level] = gGame.levelCompleted[season][level] ? 1 : 0;
            progress.taskCompleted[season][level] = gGame.taskCompleted[season][level] ? 1 : 0;
            progress.missionRewardsPaid[season][level] = gGame.missionRewardsPaid[season][level] ? 1 : 0;
        }
    }
    progress.tokens = gGame.tokens;
    for (int runner = 0; runner < 2; ++runner) {
        for (int stat = 0; stat < 4; ++stat) progress.upgrades[runner][stat] = gGame.upgrades[runner][stat];
        progress.glowUpgrades[runner] = gGame.glowUpgrade[runner];
    }
    return progress;
}

static void applyPlayerProgressState(const skyline::PlayerProgressState& progress) {
    gPlayerProfileProgress = progress;
    for (int season = 0; season < 3; ++season) {
        for (int level = 0; level < 10; ++level) {
            gGame.levelCompleted[season][level] = progress.levelCompleted[season][level] != 0;
            gGame.taskCompleted[season][level] = progress.taskCompleted[season][level] != 0;
            gGame.missionRewardsPaid[season][level] = progress.missionRewardsPaid[season][level] != 0;
        }
    }
    gGame.tokens = progress.tokens;
    for (int runner = 0; runner < 2; ++runner) {
        for (int stat = 0; stat < 4; ++stat) gGame.upgrades[runner][stat] = progress.upgrades[runner][stat];
        gGame.glowUpgrade[runner] = progress.glowUpgrades[runner];
    }
}

static bool persistActivePlayerProgress(std::string& error) {
    if (!gPlayerProfileSelected || gActiveGameId.empty()) {
        error = "No player profile is selected.";
        return false;
    }
    if (!gPlayerDatabaseReady || !gPlayerDatabase.IsOpen()) {
        error = gPlayerDatabaseError.empty() ? "The player database is unavailable." : gPlayerDatabaseError;
        return false;
    }
    const skyline::PlayerProgressState progress = capturePlayerProgressState();
    if (!gPlayerDatabase.SaveProgression(gActiveGameId, playerMissionCatalog(), progress, error)) return false;
    gPlayerProfileProgress = progress;
    return true;
}

static bool commitCustomizationDraft() {
    if (!gPlayerProfileSelected || gActiveGameId.empty() ||
        !gPlayerDatabaseReady || !gPlayerDatabase.IsOpen()) {
        gGame.message = "Appearance could not be saved: the active profile database is unavailable.";
        gGame.messageTimer = 3.0f;
        return false;
    }

    skyline::PlayerAppearanceState appearance = gPlayerAppearance;
    if (gCustomize.nayaHairTouched) appearance.nayaHairColor = gCustomize.draftNaya.hairColor;
    if (gCustomize.nayaOutfitTouched) appearance.nayaOutfitColor = gCustomize.draftNaya.outfitColor;
    if (gCustomize.solHairTouched) appearance.solHairColor = gCustomize.draftSol.hairColor;
    if (gCustomize.solOutfitTouched) appearance.solOutfitColor = gCustomize.draftSol.outfitColor;

    std::string error;
    if (!gPlayerDatabase.SaveAppearance(gActiveGameId, appearance, error)) {
        gGame.message = "Appearance was not saved: " + error;
        gGame.messageTimer = 4.0f;
        return false;
    }

    gPlayerAppearance = appearance;
    if (gCustomize.nayaHairTouched) {
        gGame.naya.hairColor = gCustomize.draftNaya.hairColor;
        gGame.naya.hair = gCustomize.draftNaya.hair;
    }
    if (gCustomize.nayaOutfitTouched) {
        gGame.naya.outfitColor = gCustomize.draftNaya.outfitColor;
        gGame.naya.suit = gCustomize.draftNaya.suit;
    }
    if (gCustomize.solHairTouched) {
        gGame.sol.hairColor = gCustomize.draftSol.hairColor;
        gGame.sol.hair = gCustomize.draftSol.hair;
    }
    if (gCustomize.solOutfitTouched) {
        gGame.sol.outfitColor = gCustomize.draftSol.outfitColor;
        gGame.sol.suit = gCustomize.draftSol.suit;
    }
    gGame.message = "Appearance saved to this profile.";
    gGame.messageTimer = 2.5f;
    return true;
}

static bool beginProfileMissionAttempt(int season, int level) {
    if (!gPlayerProfileSelected || gActiveGameId.empty() || !gPlayerDatabaseReady ||
        season < 0 || season >= 3 || level < 0 || level >= getSeasonLevelCount(season)) {
        gGame.message = "Select a valid player profile before starting a mission.";
        gGame.messageTimer = 3.0f;
        return false;
    }
    const LevelDef& mission = LEVEL_DEFS[season][level];
    if (mission.missionId.empty()) {
        gGame.message = "This mission is missing its stable campaign ID.";
        gGame.messageTimer = 3.0f;
        return false;
    }
    std::string runId;
    std::string error;
    if (!gPlayerDatabase.CreateRunId(runId, error)) {
        gGame.message = "Could not start this mission safely: " + error;
        gGame.messageTimer = 5.0f;
        return false;
    }
    skyline::PlayerProgressState progress = capturePlayerProgressState();
    if (!gPlayerDatabase.BeginMission(gActiveGameId, mission.missionId,
                                     runId, playerMissionCatalog(), progress, error)) {
        gGame.message = "Mission could not be recorded for this profile: " + error;
        gGame.messageTimer = 5.0f;
        return false;
    }
    gPlayerProfileProgress = progress;
    gCurrentMissionRunId = runId;
    return true;
}

static void beginPlayerProfileSelection(bool allowCancel) {
    gPlayerProfileScreen = PlayerProfileScreenState{};
    gPlayerProfileScreen.allowCancel = allowCancel;
    gPlayerProfileScreen.focusedField = 0;
    if (allowCancel && gPlayerProfileSelected) {
        gPlayerProfileScreen.name = gActivePlayerProfile.playerName;
        gPlayerProfileScreen.age = std::to_string(gActivePlayerProfile.age);
        gPlayerProfileScreen.message = "Enter the profile name and age, then find it to resume or create another profile.";
    } else if (gHasLegacyProgression) {
        gPlayerProfileScreen.message = "A previous local campaign save will be assigned to the first profile created here.";
    } else {
        gPlayerProfileScreen.message = "Enter a name and age to create a profile or resume saved progress.";
    }
    if (!gPlayerDatabaseReady) gPlayerProfileScreen.message = gPlayerDatabaseError;
    gGame.phase = Phase::Profile;
}

static void refreshActiveAchievementCount() {
    if (!gPlayerProfileSelected || gActiveGameId.empty() || !gPlayerDatabaseReady) return;
    std::vector<skyline::PlayerAchievementRecord> achievements;
    std::string error;
    if (gPlayerDatabase.ListAchievements(gActiveGameId, achievements, error)) {
        gActiveAchievementCount = (int)achievements.size();
    } else {
        LogWarning("[ProfileDB] Could not refresh achievement count: %s\n", error.c_str());
    }
}

static void activatePlayerProfile(const skyline::PlayerProfileSummary& profile,
                                  const skyline::PlayerProgressState& progress,
                                  const std::vector<skyline::PlayerAchievementRecord>& achievements) {
    gActivePlayerProfile = profile;
    gActiveGameId = profile.gameId;
    gPlayerProfileSelected = true;
    gPlayerAppearance = skyline::PlayerAppearanceState{};
    std::string appearanceError;
    if (!gPlayerDatabase.LoadAppearance(gActiveGameId, gPlayerAppearance, appearanceError)) {
        gPlayerAppearance = skyline::PlayerAppearanceState{};
        LogWarning("[ProfileDB] Could not load saved character appearance; authored defaults will be used. %s\n",
                   appearanceError.c_str());
    }
    gActiveAchievementCount = (int)achievements.size();
    applyPlayerProgressState(progress);
    gPendingCampaignCompletion = PendingCampaignCompletion{};
    gCurrentMissionRunId.clear();

    int selectedSeason = 0;
    int selectedLevel = 0;
    bool selectionFound = false;
    const std::vector<skyline::MissionDefinition> missions = playerMissionCatalog();
    for (const skyline::MissionDefinition& mission : missions) {
        if (progress.inProgress[mission.season][mission.level]) {
            selectedSeason = mission.season;
            selectedLevel = mission.level;
            selectionFound = true;
            break;
        }
    }
    if (!selectionFound) {
        for (const skyline::MissionDefinition& mission : missions) {
            gGame.menuSelectedSeason = mission.season;
            gGame.menuSelectedLevel = mission.level;
            if (!gGame.levelCompleted[mission.season][mission.level] && isMenuMissionUnlocked()) {
                selectedSeason = mission.season;
                selectedLevel = mission.level;
                selectionFound = true;
                break;
            }
        }
    }
    if (!selectionFound && !missions.empty()) {
        selectedSeason = missions.back().season;
        selectedLevel = missions.back().level;
    }

    gGame.currentSeason = selectedSeason;
    gGame.currentLevel = selectedLevel;
    gGame.menuSelectedSeason = selectedSeason;
    gGame.menuSelectedLevel = selectedLevel;
    resetGame(false);
    gGame.phase = Phase::Ready;
    gGame.menuSelectedSeason = selectedSeason;
    gGame.menuSelectedLevel = selectedLevel;
    gGame.previousEnter = keyDown(VK_RETURN);
    gGame.previousRestart = false;
    gGame.previousPause = false;
    gGame.automaticMissionAdvancePending = false;
    gGame.completionTransitionTimer = 0.0f;
    gVoice.PlayUIConfirm();
    LogStartup("[ProfileDB] Selected profile loaded; %d achievements loaded.\n",
               gActiveAchievementCount);
}

static void searchForPlayerProfiles() {
    if (!gPlayerDatabaseReady || !gPlayerDatabase.IsOpen()) {
        gPlayerProfileScreen.message = gPlayerDatabaseError.empty()
            ? "The profile database is unavailable. Press F5 to retry." : gPlayerDatabaseError;
        return;
    }
    std::string name;
    int age = 0;
    if (!validateProfileForm(name, age)) return;
    std::string error;
    if (!gPlayerDatabase.FindProfiles(name, gPlayerProfileScreen.matches, error)) {
        gPlayerProfileScreen.message = "Profile search failed: " + error;
        return;
    }
    gPlayerProfileScreen.searchedName = name;
    gPlayerProfileScreen.selectedMatch = 0;
    gPlayerProfileScreen.firstVisibleMatch = 0;
    if (gPlayerProfileScreen.matches.empty()) {
        gPlayerProfileScreen.message = "No saved profile matches this name. Choose CREATE NEW PROFILE.";
    } else {
        gPlayerProfileScreen.message = std::to_string(gPlayerProfileScreen.matches.size()) +
            " saved profile(s) found. Select one to resume, or create a new profile.";
    }
}

static void createPlayerProfile() {
    if (!gPlayerDatabaseReady || !gPlayerDatabase.IsOpen()) {
        gPlayerProfileScreen.message = gPlayerDatabaseError.empty()
            ? "The profile database is unavailable. Press F5 to retry." : gPlayerDatabaseError;
        return;
    }
    std::string name;
    int age = 0;
    if (!validateProfileForm(name, age)) return;
    skyline::PlayerProfileSummary profile;
    skyline::PlayerProgressState initialProgress;
    bool importedLegacy = false;
    std::string error;
    const skyline::PlayerProgressState legacyProgress = capturePlayerProgressState();
    if (!gPlayerDatabase.CreateProfile(name, age, playerMissionCatalog(), legacyProgress,
                                       profile, initialProgress, importedLegacy, error)) {
        gPlayerProfileScreen.message = "Profile could not be created: " + error;
        return;
    }
    std::vector<skyline::PlayerAchievementRecord> achievements;
    if (!gPlayerDatabase.ListAchievements(profile.gameId, achievements, error)) achievements.clear();
    activatePlayerProfile(profile, initialProgress, achievements);
    gPlayerProfileScreen.message = importedLegacy
        ? "Profile created. Previous local campaign progress was attached to this Game ID."
        : "Profile created and ready to play.";
}

static void resumeSelectedPlayerProfile() {
    if (!gPlayerDatabaseReady || !gPlayerDatabase.IsOpen()) {
        gPlayerProfileScreen.message = gPlayerDatabaseError.empty()
            ? "The profile database is unavailable. Press F5 to retry." : gPlayerDatabaseError;
        return;
    }
    std::string name;
    int age = 0;
    if (!validateProfileForm(name, age)) return;
    if (gPlayerProfileScreen.searchedName != name || gPlayerProfileScreen.matches.empty() ||
        gPlayerProfileScreen.selectedMatch < 0 ||
        gPlayerProfileScreen.selectedMatch >= (int)gPlayerProfileScreen.matches.size()) {
        gPlayerProfileScreen.message = "Find a matching profile first, then select it to resume.";
        return;
    }
    const std::string gameId = gPlayerProfileScreen.matches[gPlayerProfileScreen.selectedMatch].gameId;
    skyline::PlayerProfileSummary profile;
    skyline::PlayerProgressState progress;
    std::vector<skyline::PlayerAchievementRecord> achievements;
    std::string error;
    if (!gPlayerDatabase.ResumeProfile(gameId, age, playerMissionCatalog(), profile,
                                       progress, achievements, error)) {
        gPlayerProfileScreen.message = "Profile could not be resumed: " + error;
        return;
    }
    activatePlayerProfile(profile, progress, achievements);
}

static void updatePlayerProfileScreen() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (gPlayerProfileScreen.allowCancel && gPlayerProfileSelected) {
            gGame.phase = Phase::Ready;
            gVoice.PlayUIBack();
        } else {
            gPlayerProfileScreen.message = "Create or resume a profile before entering the game.";
        }
        return;
    }
    if (IsKeyPressed(KEY_F5)) {
        gPlayerDatabaseError.clear();
        if (initializePlayerDatabase()) {
            gPlayerProfileScreen.message = "Profile database ready. Enter a name and age.";
        } else {
            gPlayerProfileScreen.message = gPlayerDatabaseError;
        }
    }

    if (IsKeyPressed(KEY_TAB)) gPlayerProfileScreen.focusedField = 1 - gPlayerProfileScreen.focusedField;
    const Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mouse, playerProfileNameBounds())) gPlayerProfileScreen.focusedField = 0;
        else if (CheckCollisionPointRec(mouse, playerProfileAgeBounds())) gPlayerProfileScreen.focusedField = 1;
        else if (CheckCollisionPointRec(mouse, playerProfileRetryBounds()) && !gPlayerDatabaseReady) {
            gPlayerDatabaseError.clear();
            gPlayerProfileScreen.message = initializePlayerDatabase()
                ? "Profile database ready. Enter a name and age." : gPlayerDatabaseError;
        } else {
            bool handled = false;
            if (gPlayerDatabaseReady && gPlayerProfileScreen.matches.size() > 4) {
                for (int row = 0; row < 4; ++row) {
                    if (CheckCollisionPointRec(mouse, playerProfileMatchBounds(row))) {
                        const int index = gPlayerProfileScreen.firstVisibleMatch + row;
                        if (index < (int)gPlayerProfileScreen.matches.size()) {
                            gPlayerProfileScreen.selectedMatch = index;
                            handled = true;
                        }
                        break;
                    }
                }
            } else {
                for (int row = 0; row < 4; ++row) {
                    if (CheckCollisionPointRec(mouse, playerProfileMatchBounds(row))) {
                        const int index = gPlayerProfileScreen.firstVisibleMatch + row;
                        if (index < (int)gPlayerProfileScreen.matches.size()) {
                            gPlayerProfileScreen.selectedMatch = index;
                            handled = true;
                        }
                        break;
                    }
                }
            }
            if (!handled && CheckCollisionPointRec(mouse, playerProfileActionBounds(0))) {
                searchForPlayerProfiles();
                handled = true;
            }
            if (!handled && CheckCollisionPointRec(mouse, playerProfileActionBounds(1))) {
                createPlayerProfile();
                handled = true;
            }
            if (!handled && CheckCollisionPointRec(mouse, playerProfileActionBounds(2))) {
                resumeSelectedPlayerProfile();
                handled = true;
            }
        }
    }

    if (gPlayerProfileScreen.focusedField == 0) {
        int codepoint = 0;
        while ((codepoint = GetCharPressed()) > 0) {
            if (profileNameCharacterAllowed(codepoint) && gPlayerProfileScreen.name.size() < 32) {
                gPlayerProfileScreen.name.push_back((char)codepoint);
                invalidateProfileSearch();
                gPlayerProfileScreen.message.clear();
            } else if (codepoint >= 32) {
                gPlayerProfileScreen.message = "Use letters, numbers, spaces, apostrophes, hyphens, underscores, or periods.";
            }
        }
    } else {
        int codepoint = 0;
        while ((codepoint = GetCharPressed()) > 0) {
            if (codepoint >= '0' && codepoint <= '9' && gPlayerProfileScreen.age.size() < 3) {
                gPlayerProfileScreen.age.push_back((char)codepoint);
                invalidateProfileSearch();
                gPlayerProfileScreen.message.clear();
            } else if (codepoint >= 32) {
                gPlayerProfileScreen.message = "Age must contain digits only.";
            }
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE)) {
        std::string& input = gPlayerProfileScreen.focusedField == 0
            ? gPlayerProfileScreen.name : gPlayerProfileScreen.age;
        if (!input.empty()) input.pop_back();
        invalidateProfileSearch();
        gPlayerProfileScreen.message.clear();
    }

    if (!gPlayerProfileScreen.matches.empty() &&
        gPlayerProfileScreen.searchedName == gPlayerProfileScreen.name) {
        if (IsKeyPressed(KEY_UP)) gPlayerProfileScreen.selectedMatch =
            (gPlayerProfileScreen.selectedMatch + (int)gPlayerProfileScreen.matches.size() - 1) %
            (int)gPlayerProfileScreen.matches.size();
        if (IsKeyPressed(KEY_DOWN)) gPlayerProfileScreen.selectedMatch =
            (gPlayerProfileScreen.selectedMatch + 1) % (int)gPlayerProfileScreen.matches.size();
        if (gPlayerProfileScreen.selectedMatch < gPlayerProfileScreen.firstVisibleMatch)
            gPlayerProfileScreen.firstVisibleMatch = gPlayerProfileScreen.selectedMatch;
        if (gPlayerProfileScreen.selectedMatch >= gPlayerProfileScreen.firstVisibleMatch + 4)
            gPlayerProfileScreen.firstVisibleMatch = gPlayerProfileScreen.selectedMatch - 3;
    }

    if (IsKeyPressed(KEY_ENTER)) {
        std::string name;
        int age = 0;
        if (validateProfileForm(name, age) && gPlayerProfileScreen.searchedName == name &&
            !gPlayerProfileScreen.matches.empty()) {
            resumeSelectedPlayerProfile();
        } else {
            searchForPlayerProfiles();
        }
    }
}

static std::vector<std::string> wrapPlayerProfileMessage(const std::string& message,
                                                         int fontSize, int maxWidth,
                                                         int maxLines) {
    std::vector<std::string> lines;
    std::istringstream words(message);
    std::string word;
    std::string line;
    while (words >> word) {
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureText(candidate.c_str(), fontSize) > maxWidth) {
            lines.push_back(line);
            line = word;
            if ((int)lines.size() >= maxLines) break;
        } else {
            line = candidate;
        }
    }
    if ((int)lines.size() < maxLines && !line.empty()) lines.push_back(line);
    if (!lines.empty() && (int)lines.size() == maxLines) {
        while (!lines.back().empty() && MeasureText(lines.back().c_str(), fontSize) > maxWidth - 22)
            lines.back().pop_back();
        if (!message.empty() && lines.back().size() < message.size()) lines.back() += "...";
    }
    return lines;
}

static void drawProfileButton(const Rectangle& bounds, const char* label, bool enabled,
                              bool hovered) {
    const Color fill = !enabled ? Color{25, 29, 38, 255} :
        (hovered ? Color{42, 90, 128, 255} : Color{25, 55, 80, 255});
    const Color border = !enabled ? Color{50, 55, 65, 255} :
        (hovered ? SKYBLUE : Color{72, 126, 166, 255});
    DrawRectangleRounded(bounds, 0.14f, 8, fill);
    DrawRectangleRoundedLines(bounds, 0.14f, 8, hovered ? 3.0f : 2.0f, border);
    const int width = MeasureText(label, 16);
    DrawTextShadowRaylib(label, (int)(bounds.x + (bounds.width - width) * 0.5f),
                         (int)(bounds.y + 15.0f), 16,
                         enabled ? Color{220, 232, 246, 255} : Color{108, 116, 128, 255});
}

static void drawPlayerProfileScreen() {
    const Rectangle panel = playerProfilePanelBounds();
    const Vector2 mouse = GetMousePosition();
    DrawRectangle(0, 0, gWidth, gHeight, Color{5, 9, 18, 216});
    DrawRectangleRounded(panel, 0.035f, 10, Color{15, 21, 33, 250});
    DrawRectangleRoundedLines(panel, 0.035f, 10, 2.0f, Color{52, 102, 148, 255});

    const char* title = "PLAYER PROFILE";
    DrawTextShadowRaylib(title, (int)(panel.x + 90.0f), (int)(panel.y + 34.0f), 34, WHITE);
    const char* subtitle = "Local save | progress stays with your unique Game ID";
    DrawTextShadowRaylib(subtitle, (int)(panel.x + 92.0f), (int)(panel.y + 79.0f), 16,
                         Color{165, 190, 220, 255});
    if (!gPlayerDatabaseReady) {
        DrawTextShadowRaylib(playerDatabaseStatusLabel(), (int)(panel.x + panel.width - 300.0f),
                             (int)(panel.y + 38.0f), 16, Color{255, 130, 130, 255});
        const Rectangle retry = playerProfileRetryBounds();
        drawProfileButton(retry, "F5 RETRY", true, CheckCollisionPointRec(mouse, retry));
    } else if (gPlayerProfileSelected) {
        std::string active = "CURRENT: " + gActivePlayerProfile.playerName + "  |  " + gActiveGameId;
        DrawTextShadowRaylib(active.c_str(), (int)(panel.x + panel.width - 575.0f),
                             (int)(panel.y + 81.0f), 14, Color{168, 222, 198, 255});
    }

    DrawTextShadowRaylib("PLAYER NAME", (int)(panel.x + 92.0f), (int)(panel.y + 111.0f), 14,
                         Color{180, 196, 218, 255});
    DrawTextShadowRaylib("AGE", (int)(panel.x + 92.0f), (int)(panel.y + 190.0f), 14,
                         Color{180, 196, 218, 255});
    const Rectangle nameBounds = playerProfileNameBounds();
    const Rectangle ageBounds = playerProfileAgeBounds();
    DrawRectangleRounded(nameBounds, 0.10f, 8, Color{9, 13, 22, 255});
    DrawRectangleRoundedLines(nameBounds, 0.10f, 8, gPlayerProfileScreen.focusedField == 0 ? 2.5f : 1.0f,
                              gPlayerProfileScreen.focusedField == 0 ? SKYBLUE : Color{58, 70, 90, 255});
    DrawRectangleRounded(ageBounds, 0.10f, 8, Color{9, 13, 22, 255});
    DrawRectangleRoundedLines(ageBounds, 0.10f, 8, gPlayerProfileScreen.focusedField == 1 ? 2.5f : 1.0f,
                              gPlayerProfileScreen.focusedField == 1 ? SKYBLUE : Color{58, 70, 90, 255});
    const std::string nameDisplay = gPlayerProfileScreen.name.empty() && gPlayerProfileScreen.focusedField != 0
        ? "Type your name" : gPlayerProfileScreen.name;
    const std::string ageDisplay = gPlayerProfileScreen.age.empty() && gPlayerProfileScreen.focusedField != 1
        ? "Type your age" : gPlayerProfileScreen.age;
    DrawTextShadowRaylib(nameDisplay.c_str(), (int)(nameBounds.x + 18.0f), (int)(nameBounds.y + 13.0f), 20,
                         gPlayerProfileScreen.name.empty() ? Color{105, 118, 138, 255} : WHITE);
    DrawTextShadowRaylib(ageDisplay.c_str(), (int)(ageBounds.x + 18.0f), (int)(ageBounds.y + 13.0f), 20,
                         gPlayerProfileScreen.age.empty() ? Color{105, 118, 138, 255} : WHITE);

    const char* actions[] = { "FIND PROFILES", "CREATE NEW PROFILE", "RESUME SELECTED" };
    for (int i = 0; i < 3; ++i) {
        const Rectangle bounds = playerProfileActionBounds(i);
        const bool hasSelected = !gPlayerProfileScreen.matches.empty() &&
            gPlayerProfileScreen.selectedMatch >= 0 &&
            gPlayerProfileScreen.selectedMatch < (int)gPlayerProfileScreen.matches.size() &&
            gPlayerProfileScreen.searchedName == gPlayerProfileScreen.name;
        const bool enabled = gPlayerDatabaseReady && (i != 2 || hasSelected);
        drawProfileButton(bounds, actions[i], enabled, CheckCollisionPointRec(mouse, bounds));
    }

    DrawTextShadowRaylib("SAVED PROFILES WITH THIS NAME", (int)(panel.x + 80.0f),
                         (int)(panel.y + 334.0f), 14, Color{180, 196, 218, 255});
    const bool matchesCurrentName = gPlayerProfileScreen.searchedName == gPlayerProfileScreen.name;
    for (int row = 0; row < 4; ++row) {
        const int matchIndex = gPlayerProfileScreen.firstVisibleMatch + row;
        if (!matchesCurrentName || matchIndex >= (int)gPlayerProfileScreen.matches.size()) continue;
        const skyline::PlayerProfileSummary& profile = gPlayerProfileScreen.matches[matchIndex];
        const Rectangle bounds = playerProfileMatchBounds(row);
        const bool selected = matchIndex == gPlayerProfileScreen.selectedMatch;
        const bool hovered = CheckCollisionPointRec(mouse, bounds);
        DrawRectangleRounded(bounds, 0.10f, 7,
            selected ? Color{26, 57, 78, 255} : (hovered ? Color{24, 34, 48, 255} : Color{11, 16, 26, 255}));
        DrawRectangleRoundedLines(bounds, 0.10f, 7, selected ? 2.0f : 1.0f,
            selected ? Color{68, 154, 190, 255} : Color{43, 55, 74, 255});
        const std::string rowText = profile.playerName + "  |  AGE " + std::to_string(profile.age) +
            "  |  GAME ID " + profile.gameId + "  |  LAST PLAYED " + profile.lastPlayedAt;
        DrawTextShadowRaylib(rowText.c_str(), (int)(bounds.x + 14.0f), (int)(bounds.y + 12.0f), 14,
                             selected ? WHITE : Color{186, 200, 218, 255});
    }
    if (matchesCurrentName && gPlayerProfileScreen.matches.size() > 4) {
        const std::string page = std::to_string(gPlayerProfileScreen.selectedMatch + 1) + "/" +
            std::to_string(gPlayerProfileScreen.matches.size()) + "  |  UP/DOWN to choose";
        DrawTextShadowRaylib(page.c_str(), (int)(panel.x + panel.width - 280.0f),
                             (int)(panel.y + 337.0f), 13, Color{128, 150, 177, 255});
    }

    const int messageWidth = (int)panel.width - 170;
    const std::vector<std::string> messageLines = wrapPlayerProfileMessage(
        gPlayerProfileScreen.message, 14, messageWidth, 2);
    Color messageColor = (!gPlayerDatabaseReady || gPlayerProfileScreen.message.find("failed") != std::string::npos ||
                          gPlayerProfileScreen.message.find("Enter") != std::string::npos ||
                          gPlayerProfileScreen.message.find("must") != std::string::npos)
        ? Color{255, 170, 150, 255} : Color{164, 210, 188, 255};
    for (size_t i = 0; i < messageLines.size(); ++i) {
        DrawTextShadowRaylib(messageLines[i].c_str(), (int)(panel.x + 86.0f),
                             (int)(panel.y + 572.0f + i * 19.0f), 14, messageColor);
    }
    const char* footer = gPlayerProfileScreen.allowCancel
        ? "TAB switch field | ENTER find/resume | ESC return to current profile"
        : "TAB switch field | ENTER find/resume | A valid profile is required before mission play";
    DrawTextShadowRaylib(footer, (int)(panel.x + 86.0f), (int)(panel.y + panel.height - 28.0f),
                         13, Color{126, 145, 170, 255});
}
