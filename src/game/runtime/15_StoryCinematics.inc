// CINEMATIC STORY DIRECTOR
// ============================================================================
// The director only owns authored story moments. Normal gameplay, open-world
// mode, menus, and the existing physics remain unchanged.

struct StoryReplayReturnSnapshot {
    bool active = false;
    GameState game{};
    Kite kite{};
    Vec3 cameraPosition{};
    Vec3 cameraTarget{};
    float cameraTilt = 0.0f;
    float cameraTiltTarget = 0.0f;
    float cameraBobY = 0.0f;
    float cameraSwayZ = 0.0f;
    float cameraSwayY = 0.0f;
    bool cameraNeedsReset = true;
    float cameraActionFov = 1.0f;
    float cameraOrbitYaw = 0.0f;
    float cameraOrbitPitch = 0.0f;
    int score = 0;
    std::vector<GhostFrame> currentRunFrames;
};

static StoryReplayReturnSnapshot gStoryReplayReturnSnapshot;
static bool gStoryReplayExitedThisFrame = false;
static bool gStoryReplaySuppressEscape = false;
static void finishStoryReplay(bool playBackSound = false, bool escapeTriggered = false);
static void skipStoryCinematic();

static bool storyCinematicActive() {
    const CinematicStoryPhase phase = gGame.storyCinematic.phase;
    return phase == CinematicStoryPhase::OpeningIntro ||
           phase == CinematicStoryPhase::Setback ||
           phase == CinematicStoryPhase::Payoff;
}

static float storyEase(float t) {
    t = clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static void setStorySubtitle(const char* speaker, const char* text, COLORREF color, float duration) {
    gGame.storyCinematic.speakerName = speaker;
    gGame.storyCinematic.subtitleText = text;
    gGame.storyCinematic.speakerColor = color;
    gGame.storyCinematic.subtitleTimer = duration;
}

static void beginStoryShot(CinematicStoryPhase phase, float duration, int shotIndex) {
    gGame.storyCinematic.phase = phase;
    gGame.storyCinematic.stateTimer = 0.0f;
    gGame.storyCinematic.shotTimer = 0.0f;
    gGame.storyCinematic.shotDuration = duration;
    gGame.storyCinematic.shotIndex = shotIndex;
    gGame.storyCinematic.letterboxTarget = 1.0f;
    gGame.storyCinematic.canSkip = true;
    gGame.storyCinematic.skipHoldElapsed = 0.0f;
}

static void playShot(const CinematicShot& shot) {
    StoryCinematicState& story = gGame.storyCinematic;
    story.shotTimer = 0.0f;
    story.shotDuration = shot.duration;
    story.camPosStart = shot.camPosOffsetStart;
    story.camPosEnd = shot.camPosOffsetEnd;
    story.camTargetStart = shot.camTargetOffsetStart;
    story.camTargetEnd = shot.camTargetOffsetEnd;
    story.camFocalStart = shot.focalStart;
    story.camFocalEnd = shot.focalEnd;
    story.nayaGesture = shot.nayaGesture;
    story.solGesture = shot.solGesture;
    story.nayaCutsceneFacing = shot.nayaFacing;
    story.solCutsceneFacing = shot.solFacing;
    story.letterboxTarget = shot.letterboxTarget;
    story.canSkip = shot.canSkip;
    story.skipHoldElapsed = 0.0f;
    story.isFlashbackActive = shot.isFlashback;
    story.flashbackTarget = shot.isFlashback ? 0.75f : 0.0f;
    const float voiceDuration = gVoice.PlayDialogueAsset(
        shot.lineId, shot.speaker, shot.text, shot.voiceAudioPath);
    if (voiceDuration > 0.0f) {
        story.shotDuration = std::max(shot.duration, voiceDuration + 0.30f);
        setStorySubtitle(shot.speaker.c_str(), shot.text.c_str(), shot.speakerColor,
                         voiceDuration + 0.15f);
    } else {
        story.speakerName.clear();
        story.subtitleText.clear();
        story.subtitleTimer = 0.0f;
    }
    if (!shot.soundFx.empty()) {
        gVoice.PlayActionSFX(shot.soundFx);
    }
}

static void finishStoryMission() {
    gVoice.StopCharacterVoice();
    gGame.storyCinematic.phase = CinematicStoryPhase::Complete;
    gGame.storyCinematic.letterboxTarget = 0.0f;
    gGame.storyCinematic.flashbackTarget = 0.0f;
    gGame.storyCinematic.subtitleTimer = 0.0f;
    gGame.storyCinematic.nayaGesture = 0;
    gGame.storyCinematic.solGesture = 0;
    if (gGame.storyCinematic.replayMode) {
        finishStoryReplay();
        return;
    }
    if (isStoryMission(gGame.currentSeason, gGame.currentLevel) &&
        gGame.storyChapter >= 0 && gGame.storyChapter < STORY_CHOICE_COUNT &&
        gGame.storyChoice[gGame.storyChapter] == -1) {
        // Keep the authored choice available on the results screen, but never
        // make a narrative input a prerequisite for mission completion.
        gGame.storyChoiceActive = true;
    }
    gGame.phase = Phase::Running;
    completeCurrentCampaignMission();
}

static void startSequence(CinematicStoryPhase phase, const std::vector<CinematicShot>& seq) {
    StoryCinematicState& story = gGame.storyCinematic;
    if (seq.empty()) {
        if (phase == CinematicStoryPhase::Payoff) finishStoryMission();
        else {
            story.phase = (phase == CinematicStoryPhase::OpeningIntro) ? CinematicStoryPhase::Chase1 : CinematicStoryPhase::Chase2;
            story.letterboxTarget = 0.0f;
            story.subtitleTimer = 0.0f;
            gGame.phase = Phase::Running;
        }
        return;
    }
    story.phase = phase;
    story.stateTimer = 0.0f;
    story.shotIndex = 0;
    story.canSkip = true;
    story.skipHoldElapsed = 0.0f;
    story.activeSequence = seq;
    story.letterboxTarget = 1.0f;
    story.nayaCutscenePos = gGame.naya.position;
    story.solCutscenePos = gGame.sol.position;
    gGame.phase = Phase::Ready;
    playShot(seq[0]);
}

static void startStoryIntro() {
    StoryCinematicState& story = gGame.storyCinematic;
    story.currentChapter = storyChapterForLevel(gGame.currentSeason, gGame.currentLevel);
    const StoryChapter& chap = currentStoryChapter();
    if (!chap.introShots.empty()) {
        startSequence(CinematicStoryPhase::OpeningIntro, chap.introShots);
    } else startSequence(CinematicStoryPhase::OpeningIntro, chap.introShots);
    story.skipHoldElapsed = 0.0f;
    if (story.currentChapter == 0) {
        gKite.storyFlightMode = KiteStoryFlightMode::IntroHeldBySol;
        gKite.flightTimer = 0.0f;
    }
}

static void finishStoryReplay(bool playBackSound, bool escapeTriggered) {
    gVoice.StopCharacterVoice();
    gStoryReplaySuppressEscape = escapeTriggered && keyDown(VK_ESCAPE);
    if (!gStoryReplayReturnSnapshot.active) {
        gGame.storyCinematic.phase = CinematicStoryPhase::Complete;
        gGame.storyCinematic.letterboxTarget = 0.0f;
        gGame.storyCinematic.replayMode = false;
        gGame.phase = Phase::LevelSelect;
        gStoryReplayExitedThisFrame = true;
        return;
    }

    gGame = gStoryReplayReturnSnapshot.game;
    gKite = gStoryReplayReturnSnapshot.kite;
    gCamPos = gStoryReplayReturnSnapshot.cameraPosition;
    gCamTarget = gStoryReplayReturnSnapshot.cameraTarget;
    gCamTilt = gStoryReplayReturnSnapshot.cameraTilt;
    gCamTiltTarget = gStoryReplayReturnSnapshot.cameraTiltTarget;
    gCamBobY = gStoryReplayReturnSnapshot.cameraBobY;
    gCamSwayZ = gStoryReplayReturnSnapshot.cameraSwayZ;
    gCamSwayY = gStoryReplayReturnSnapshot.cameraSwayY;
    gCameraNeedsReset = gStoryReplayReturnSnapshot.cameraNeedsReset;
    gSmoothedActionFOV = gStoryReplayReturnSnapshot.cameraActionFov;
    gCameraOrbitYaw = gStoryReplayReturnSnapshot.cameraOrbitYaw;
    gCameraOrbitPitch = gStoryReplayReturnSnapshot.cameraOrbitPitch;
    gScore = gStoryReplayReturnSnapshot.score;
    gCurrentRunFrames = gStoryReplayReturnSnapshot.currentRunFrames;
    gStoryReplayReturnSnapshot.active = false;
    gStoryReplayExitedThisFrame = true;
    if (playBackSound) gVoice.PlayUIBack();
}

static bool startStoryCinematicReplay(int season, int level) {
    if (gStoryReplayReturnSnapshot.active || gGame.phase != Phase::LevelSelect ||
        gTransition.active || season < 0 || season >= 3 ||
        level < 0 || level >= getSeasonLevelCount(season) ||
        !hasMissionStory(season, level) || !gGame.levelCompleted[season][level]) {
        return false;
    }

    gStoryReplayReturnSnapshot.game = gGame;
    gStoryReplayReturnSnapshot.kite = gKite;
    gStoryReplayReturnSnapshot.cameraPosition = gCamPos;
    gStoryReplayReturnSnapshot.cameraTarget = gCamTarget;
    gStoryReplayReturnSnapshot.cameraTilt = gCamTilt;
    gStoryReplayReturnSnapshot.cameraTiltTarget = gCamTiltTarget;
    gStoryReplayReturnSnapshot.cameraBobY = gCamBobY;
    gStoryReplayReturnSnapshot.cameraSwayZ = gCamSwayZ;
    gStoryReplayReturnSnapshot.cameraSwayY = gCamSwayY;
    gStoryReplayReturnSnapshot.cameraNeedsReset = gCameraNeedsReset;
    gStoryReplayReturnSnapshot.cameraActionFov = gSmoothedActionFOV;
    gStoryReplayReturnSnapshot.cameraOrbitYaw = gCameraOrbitYaw;
    gStoryReplayReturnSnapshot.cameraOrbitPitch = gCameraOrbitPitch;
    gStoryReplayReturnSnapshot.score = gScore;
    gStoryReplayReturnSnapshot.currentRunFrames = gCurrentRunFrames;
    gStoryReplayReturnSnapshot.active = true;

    gGame.currentSeason = season;
    gGame.currentLevel = level;
    gGame.openWorldMode = false;
    gGame.gtaMode = false;
    resetGame();
    gGame.storyCinematic.replayMode = true;
    startStoryIntro();
    gVoice.PlayUIConfirm();
    return true;
}

static void skipStoryCinematic() {
    StoryCinematicState& story = gGame.storyCinematic;
    if (!story.canSkip) return;
    story.skipHoldElapsed = 0.0f;
    if (story.replayMode) {
        finishStoryReplay(true);
        return;
    }
    gVoice.StopCharacterVoice();
    story.speakerName.clear();
    story.subtitleText.clear();
    story.subtitleTimer = 0.0f;
    // The held skip key must not become a fresh jump on the first gameplay frame.
    gGame.previousJump = keyDown(VK_SPACE);
    gGame.naya.jumpHeld = gGame.previousJump;
    gGame.sol.jumpHeld = gGame.previousJump;

    if (story.phase == CinematicStoryPhase::OpeningIntro) {
        gKite.storyFlightMode = KiteStoryFlightMode::NormalGuide;
        story.letterboxTarget = 0.0f;
        story.phase = CinematicStoryPhase::Chase1;
        story.stateTimer = 0.0f;
        story.shotTimer = 0.0f;
        story.nayaGesture = 0;
        story.solGesture = 0;
        gGame.phase = Phase::Running;
    } else if (story.phase == CinematicStoryPhase::Setback) {
        story.phase = CinematicStoryPhase::Chase2;
        story.stateTimer = 0.0f;
        story.shotTimer = 0.0f;
        story.letterboxTarget = 0.0f;
        story.nayaGesture = 0;
        story.solGesture = 0;
        gGame.phase = Phase::Running;
        gKite.storyFlightMode = KiteStoryFlightMode::ClimaxDash;
    } else if (story.phase == CinematicStoryPhase::Payoff) {
        finishStoryMission();
    }
}

static void updateStoryCinematics(float dt) {
    StoryCinematicState& story = gGame.storyCinematic;
    if (!hasMissionStory(gGame.currentSeason, gGame.currentLevel)) return;

    story.letterboxAmount = lerpf(story.letterboxAmount, story.letterboxTarget,
                                  1.0f - expf(-8.0f * dt));
    story.subtitleTimer = std::max(0.0f, story.subtitleTimer - dt);

    // Ready is also the title/home state. Only start authored story content
    // after a mission has been explicitly launched from mission select.
    if (story.phase == CinematicStoryPhase::None && gGame.phase == Phase::Running) {
        startStoryIntro();
    }
    if (!storyCinematicActive()) return;

    if (story.replayMode && keyDown(VK_ESCAPE)) {
        finishStoryReplay(true, true);
        return;
    }

    const bool skipHeld = story.canSkip && keyDown(VK_SPACE);
    if (skipHeld && story.stateTimer >= 0.65f) {
        story.skipHoldElapsed = std::min(0.85f, story.skipHoldElapsed + dt);
        if (story.skipHoldElapsed >= 0.85f) {
            skipStoryCinematic();
            return;
        }
    } else {
        story.skipHoldElapsed = 0.0f;
    }

    story.stateTimer += dt;
    story.shotTimer += dt;

    if (story.shotIndex < 0 || story.shotIndex >= (int)story.activeSequence.size()) return;
    if (story.shotTimer < story.shotDuration) return;

    const int nextShot = story.shotIndex + 1;
    if (nextShot < (int)story.activeSequence.size()) {
        story.shotIndex = nextShot;
        story.skipHoldElapsed = 0.0f;
        playShot(story.activeSequence[nextShot]);
        if (story.currentChapter == 0 && story.phase == CinematicStoryPhase::OpeningIntro) {
            gKite.storyFlightMode = nextShot == 1 ? KiteStoryFlightMode::IntroLiftOff
                                                  : KiteStoryFlightMode::IntroSoaringAway;
        } else if (story.currentChapter == 0 && story.phase == CinematicStoryPhase::Setback) {
            gKite.storyFlightMode = KiteStoryFlightMode::SetbackThermalAscent;
        }
        return;
    }

    story.speakerName.clear();
    story.subtitleText.clear();
    story.subtitleTimer = 0.0f;
    story.nayaGesture = 0;
    story.solGesture = 0;
    if (story.phase == CinematicStoryPhase::OpeningIntro) {
        if (story.replayMode) { finishStoryReplay(); return; }
        story.phase = CinematicStoryPhase::Chase1;
        story.letterboxTarget = 0.0f;
        story.stateTimer = 0.0f;
        gGame.phase = Phase::Running;
        if (story.currentChapter == 0) gKite.storyFlightMode = KiteStoryFlightMode::NormalGuide;
    } else if (story.phase == CinematicStoryPhase::Setback) {
        story.phase = CinematicStoryPhase::Chase2;
        story.letterboxTarget = 0.0f;
        story.stateTimer = 0.0f;
        gGame.phase = Phase::Running;
        if (story.currentChapter == 0) gKite.storyFlightMode = KiteStoryFlightMode::ClimaxDash;
    } else if (story.phase == CinematicStoryPhase::Payoff) {
        finishStoryMission();
    }
}

static void triggerStorySetback() {
    StoryCinematicState& story = gGame.storyCinematic;
    if (story.setbackTriggered || story.phase != CinematicStoryPhase::Chase1) return;
    story.setbackTriggered = true;
    story.nayaCutscenePos = gGame.naya.position;
    story.solCutscenePos = gGame.sol.position;
    if (story.currentChapter == 0) gKite.storyFlightMode = KiteStoryFlightMode::SetbackDisappear;
    startSequence(CinematicStoryPhase::Setback, currentStoryChapter().midShots);
}

static void triggerStoryPayoff() {
    StoryCinematicState& story = gGame.storyCinematic;
    if (story.payoffTriggered ||
        (story.phase != CinematicStoryPhase::Chase2 && story.phase != CinematicStoryPhase::Chase1)) return;
    story.payoffTriggered = true;
    story.nayaCutscenePos = gGame.naya.position;
    story.solCutscenePos = gGame.sol.position;
    if (story.currentChapter == 0) gKite.storyFlightMode = KiteStoryFlightMode::PayoffHoverCatch;
    gVoice.PlayActionSFX("win.wav");
    startSequence(CinematicStoryPhase::Payoff, currentStoryChapter().payoffShots);
}

static bool getStoryCamera(GameCamera& camera) {
    if (!storyCinematicActive()) return false;
    const StoryCinematicState& story = gGame.storyCinematic;
    const Vec3 focus = lerpVec(gGame.naya.position, gGame.sol.position, 0.5f);
    float t = storyEase(story.shotDuration > 0.0f ? story.shotTimer / story.shotDuration : 1.0f);
    const Vec3 positionOffset = lerpVec(story.camPosStart, story.camPosEnd, t);
    const Vec3 targetOffset = lerpVec(story.camTargetStart, story.camTargetEnd, t);
    camera.position = add(focus, positionOffset);
    camera.target = add(focus, targetOffset);
    camera.forward = normalize(sub(camera.target, camera.position));
    camera.right = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
    camera.up = normalize(cross(camera.forward, camera.right));
    camera.focal = lerpf(story.camFocalStart, story.camFocalEnd, t);
    return true;
}

static std::vector<std::string> wrapStorySubtitle(const std::string& text, int maxWidth, int fontSize) {
    std::vector<std::string> lines;
    std::string line;
    size_t cursor = 0;
    while (cursor < text.size()) {
        while (cursor < text.size() && (text[cursor] == ' ' || text[cursor] == '\n' || text[cursor] == '\r')) ++cursor;
        if (cursor >= text.size()) break;
        size_t end = text.find_first_of(" \n\r", cursor);
        if (end == std::string::npos) end = text.size();
        const std::string word = text.substr(cursor, end - cursor);
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureText(candidate.c_str(), fontSize) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else line = candidate;
        cursor = end;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

static void drawStoryCinematicOverlay() {
    const StoryCinematicState& story = gGame.storyCinematic;
    if (story.letterboxAmount <= 0.01f && story.subtitleTimer <= 0.0f) return;

    int barHeight = (int)(gHeight * 0.115f * story.letterboxAmount);
    if (barHeight > 0) {
        DrawRectangle(0, 0, gWidth, barHeight, BLACK);
        DrawRectangle(0, gHeight - barHeight, gWidth, barHeight, BLACK);
        if (story.replayMode) {
            const std::string replayTitle = "STORY REPLAY: " + currentStoryChapter().title;
            DrawText(replayTitle.c_str(), 48, std::max(8, barHeight / 2 - 9), 16,
                     Color{205, 218, 236, 235});
        }
        if (story.stateTimer >= 0.65f) {
            const int promptX = gWidth - 245;
            const int promptY = gHeight - barHeight + 7;
            if (story.canSkip) {
                DrawText("HOLD SPACE TO SKIP", promptX, promptY, 14, Color{220, 226, 240, 235});
                const int progressX = promptX;
                const int progressY = promptY + 20;
                const int progressWidth = 156;
                const float skipProgress = clampf(story.skipHoldElapsed / 0.85f, 0.0f, 1.0f);
                DrawRectangle(progressX, progressY, progressWidth, 8, Color{45, 52, 64, 255});
                if (skipProgress > 0.0f) {
                    DrawRectangle(progressX, progressY, (int)(progressWidth * skipProgress), 8,
                                  Color{72, 196, 236, 255});
                }
                char skipPercent[8];
                sprintf(skipPercent, "%d%%", (int)(skipProgress * 100.0f));
                DrawText(skipPercent, progressX + progressWidth + 8, progressY - 4, 14,
                         Color{220, 226, 240, 235});
            }
            if (story.replayMode) {
                DrawText("ESC  EXIT REPLAY", promptX, promptY + (story.canSkip ? 36 : 0),
                         14, Color{220, 226, 240, 235});
            }
        }
    }
    if (story.subtitleTimer > 0.0f && !story.subtitleText.empty()) {
        const int speakerY = std::max(28, gHeight - barHeight - 82);
        const int textY = speakerY + 24;
        const int textWidth = std::max(300, gWidth - 96);
        const std::vector<std::string> lines = wrapStorySubtitle(story.subtitleText, textWidth, 22);
        DrawTextShadowRaylib(story.speakerName.c_str(), 48, speakerY, 18,
                             GdiToRaylibColor(story.speakerColor));
        for (size_t i = 0; i < lines.size(); ++i) {
            DrawTextShadowRaylib(lines[i].c_str(), 48, textY + (int)i * 24, 22, WHITE);
        }
    }
}

static void assignStoryDialogueAssets() {
    gDialogueAssetRecords.clear();
    char lineId[64];
    const auto assignShots = [&](std::vector<CinematicShot>& shots, int chapter, const char* segment) {
        for (size_t i = 0; i < shots.size(); ++i) {
            CinematicShot& shot = shots[i];
            sprintf(lineId, "story_%02d_%s_%02d", chapter, segment, (int)i);
            shot.lineId = lineId;
            shot.voiceAudioPath = std::string("Sfx/StoryVoices/") + lineId + ".wav";
            registerDialogueAsset(shot.lineId, shot.speaker, shot.text, shot.voiceAudioPath);
        }
    };

    for (int chapter = 0; chapter < STORY_CHAPTER_COUNT; ++chapter) {
        StoryChapter& data = STORY_CHAPTER_DATA[chapter];
        assignShots(data.introShots, chapter, "intro");
        assignShots(data.midShots, chapter, "mid");
        assignShots(data.payoffShots, chapter, "ending");
        for (size_t i = 0; i < data.beats.size(); ++i) {
            CinematicLine& beat = data.beats[i];
            sprintf(lineId, "story_%02d_gameplay_%02d", chapter, (int)i);
            beat.lineId = lineId;
            beat.voiceAudioPath = std::string("Sfx/StoryVoices/") + lineId + ".wav";
            registerDialogueAsset(beat.lineId, beat.speaker, beat.text, beat.voiceAudioPath);
        }
        for (size_t i = 0; i < data.intro.size(); ++i) {
            CinematicLine& line = data.intro[i];
            sprintf(lineId, "story_%02d_legacy_intro_%02d", chapter, (int)i);
            line.lineId = lineId;
            line.voiceAudioPath = std::string("Sfx/StoryVoices/") + lineId + ".wav";
            registerDialogueAsset(line.lineId, line.speaker, line.text, line.voiceAudioPath);
        }
    }
}

static std::string storyVoiceCsvField(const std::string& value) {
    std::string escaped = "\"";
    for (char c : value) {
        if (c == '"') escaped += "\"\"";
        else escaped += c;
    }
    escaped += '"';
    return escaped;
}

static void writeStoryVoiceValidationReport() {
    const std::string reportPath = runtimeDataPath("logs\\story_voice_validation.csv");
    if (reportPath.empty()) return;
    std::ofstream report(reportPath.c_str(), std::ios::out | std::ios::trunc);
    if (!report.is_open()) {
        LogWarning("[Dialogue] Could not write voice validation report.\n");
        return;
    }

    report << "LineId,Speaker,Text,AudioPath,Status\n";
    int loadOk = 0;
    int missing = 0;
    int loadFailed = 0;
    for (DialogueAssetRecord& record : gDialogueAssetRecords) {
        record.status = gVoice.ValidateDialogueAsset(record.audioPath);
        if (record.status == "LOAD_OK") ++loadOk;
        else if (record.status == "MISSING_ASSET") ++missing;
        else if (record.status == "LOAD_FAILED") ++loadFailed;
        report << storyVoiceCsvField(record.lineId) << ','
               << storyVoiceCsvField(record.speaker) << ','
               << storyVoiceCsvField(record.text) << ','
               << storyVoiceCsvField(record.audioPath) << ','
               << storyVoiceCsvField(record.status) << '\n';
    }
    report.close();
    LogStartup("[Dialogue] Voice assets: %d loaded, %d missing, %d failed; report=%s\n",
               loadOk, missing, loadFailed, reportPath.c_str());
}
