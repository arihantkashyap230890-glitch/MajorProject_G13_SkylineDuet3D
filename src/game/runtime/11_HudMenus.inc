// HUD & MENU DRAWING
// ============================================================================
static void DrawTextShadowRaylib(const char* text, int x, int y, int size, Color color) {
    DrawText(text, x + 2, y + 2, size, Fade(BLACK, (float)color.a / 255.0f));
    DrawText(text, x, y, size, color);
}

static void drawStatusBarRaylib(int x, int y, int w, int h, float value, Color color) {
    DrawRectangle(x, y, w, h, Color{15, 20, 32, 255});
    int innerW = std::max(0, w - 4);
    int fillW = (int)clampf((value / 100.0f) * (float)innerW, 0.0f, (float)innerW);
    DrawRectangle(x + 2, y + 2, fillW, h - 4, color);
    DrawRectangleLines(x, y, w, h, Color{100, 120, 170, 255});
}

static float gUiHomeReveal = 0.0f;
static float gUiPauseReveal = 0.0f;
static float gUiControlsReveal = 0.0f;
static float gHomeHoverProgress[5] = {};
static float gPauseHoverProgress[5] = {};
static float gControlsBackHover = 0.0f;

static float uiClamp01(float value) {
    return std::max(0.0f, std::min(1.0f, value));
}

static Color uiFade(Color color, float opacity) {
    color.a = (unsigned char)((float)color.a * uiClamp01(opacity));
    return color;
}

static Color uiBlend(Color from, Color to, float amount) {
    const float t = uiClamp01(amount);
    return Color{
        (unsigned char)((float)from.r + ((float)to.r - (float)from.r) * t),
        (unsigned char)((float)from.g + ((float)to.g - (float)from.g) * t),
        (unsigned char)((float)from.b + ((float)to.b - (float)from.b) * t),
        (unsigned char)((float)from.a + ((float)to.a - (float)from.a) * t)
    };
}

static void updateUiAnimations(float dt) {
    const float safeDt = std::isfinite(dt) ? std::max(0.0f, std::min(dt, 0.1f)) : 0.0f;
    gUiHomeReveal = moveTowards(gUiHomeReveal,
        gGame.phase == Phase::Ready ? 1.0f : 0.0f, safeDt * 5.0f);
    gUiPauseReveal = moveTowards(gUiPauseReveal,
        gGame.phase == Phase::Paused ? 1.0f : 0.0f, safeDt * 9.0f);
    gUiControlsReveal = moveTowards(gUiControlsReveal,
        gGame.phase == Phase::Controls ? 1.0f : 0.0f, safeDt * 7.0f);
}

static float updateUiHover(float& progress, bool hovered) {
    const float frameDt = std::max(0.0f, std::min(GetFrameTime(), 0.05f));
    progress = moveTowards(progress, hovered ? 1.0f : 0.0f, frameDt * 10.0f);
    return progress;
}

static void drawPremiumUiButton(Rectangle bounds, const char* label, bool selected,
                                float hover, float opacity, Color accent, int fontSize) {
    const float reveal = uiClamp01(opacity);
    const float emphasis = std::max(selected ? 0.28f : 0.0f, uiClamp01(hover));
    const float scale = 1.0f + emphasis * 0.012f;
    Rectangle drawBounds = bounds;
    drawBounds.width *= scale;
    drawBounds.height *= scale;
    drawBounds.x -= (drawBounds.width - bounds.width) * 0.5f;
    drawBounds.y -= (drawBounds.height - bounds.height) * 0.5f;

    const Color fill = uiBlend(Color{12, 22, 36, 245}, Color{22, 56, 78, 250}, emphasis);
    const Color border = uiBlend(Color{53, 78, 103, 235}, accent, emphasis);
    DrawRectangleRounded(drawBounds, 0.14f, 8, uiFade(fill, reveal));
    DrawRectangleRoundedLines(drawBounds, 0.14f, 8, selected || hover > 0.18f ? 2.2f : 1.2f,
                              uiFade(border, reveal));
    DrawRectangleRounded(Rectangle{drawBounds.x + 9.0f, drawBounds.y + 10.0f,
                                   3.0f, drawBounds.height - 20.0f},
                         0.5f, 4, uiFade(accent, reveal * (0.48f + emphasis * 0.52f)));

    int fittedSize = fontSize;
    while (fittedSize > 13 && MeasureText(label, fittedSize) > (int)drawBounds.width - 36) {
        --fittedSize;
    }
    const int labelWidth = MeasureText(label, fittedSize);
    const Color text = selected || hover > 0.2f ? WHITE : Color{198, 215, 232, 255};
    DrawTextShadowRaylib(label,
        (int)(drawBounds.x + (drawBounds.width - labelWidth) * 0.5f),
        (int)(drawBounds.y + (drawBounds.height - fittedSize) * 0.5f),
        fittedSize, uiFade(text, reveal));
}

static Rectangle pausePanelBounds() {
    const float width = std::min(820.0f, std::max(360.0f, (float)gWidth - 32.0f));
    const float height = std::min(520.0f, std::max(360.0f, (float)gHeight - 32.0f));
    return Rectangle{((float)gWidth - width) * 0.5f,
                     ((float)gHeight - height) * 0.5f, width, height};
}

static void updatePauseMenu(bool enterPressed) {
    static bool previousUp = false;
    static bool previousDown = false;
    static bool previousEscape = false;
    const bool up = keyDown(VK_UP) || keyDown('W');
    const bool down = keyDown(VK_DOWN) || keyDown('S');
    const bool escape = keyDown(VK_ESCAPE);
    const bool pauseDown = keyDown('P');
    const bool restartDown = keyDown('R');
    const bool pausePressed = pauseDown && !gGame.previousPause;
    const bool restartPressed = restartDown && !gGame.previousRestart;
    const bool escapePressed = escape && !previousEscape;
    gGame.previousPause = pauseDown;
    gGame.previousRestart = restartDown;

    if (up && !previousUp) {
        gGame.pauseMenuSelected = (gGame.pauseMenuSelected + 4) % 5;
        gVoice.PlayUISelect();
    }
    if (down && !previousDown) {
        gGame.pauseMenuSelected = (gGame.pauseMenuSelected + 1) % 5;
        gVoice.PlayUISelect();
    }
    previousUp = up;
    previousDown = down;
    previousEscape = escape;

    int action = -1;
    if (!gTransition.active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        const Vector2 mouse = GetMousePosition();
        for (int i = 0; i < 5; ++i) {
            if (CheckCollisionPointRec(mouse, pauseMenuActionBounds(i))) {
                gGame.pauseMenuSelected = i;
                action = i;
                break;
            }
        }
    }
    if (action < 0 && !gTransition.active) {
        if (pausePressed || escapePressed) action = 0;
        else if (restartPressed) action = 1;
        else if (enterPressed) action = gGame.pauseMenuSelected;
    }
    if (action < 0 || action >= 5 || gTransition.active) return;

    switch (action) {
        case 0:
            gGame.phase = Phase::Running;
            gVoice.PlayUIResume();
            break;
        case 1:
            if (beginProfileMissionAttempt(gGame.currentSeason, gGame.currentLevel)) {
                resetGame(false);
                gGame.phase = Phase::Running;
            } else {
                gVoice.PlayUIBack();
            }
            break;
        case 2:
            gGame.audioReturnPhase = Phase::Paused;
            gGame.audioMenuSelected = 0;
            gGame.phase = Phase::AudioSettings;
            gVoice.PlayUIConfirm();
            break;
        case 3:
            gGame.controlsReturnPhase = Phase::Paused;
            gGame.phase = Phase::Controls;
            gVoice.PlayUIConfirm();
            break;
        case 4:
            gGame.menuSelectedSeason = gGame.currentSeason;
            gGame.menuSelectedLevel = gGame.currentLevel;
            startTransition(TransitionType::Fade, 0.45f, Phase::Ready, false);
            gVoice.PlayUIBack();
            break;
    }
}

static void updateControlsMenu(bool enterPressed) {
    static bool previousEscape = false;
    const bool escape = keyDown(VK_ESCAPE);
    const bool escapePressed = escape && !previousEscape;
    previousEscape = escape;
    const bool backClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), controlsBackBounds());
    if (enterPressed || escapePressed || backClicked) {
        gGame.phase = gGame.controlsReturnPhase;
        gVoice.PlayUIBack();
    }
}

static void drawPauseMenuOverlay() {
    const float reveal = uiClamp01(gUiPauseReveal);
    if (reveal <= 0.005f) return;
    DrawRectangle(0, 0, gWidth, gHeight, uiFade(Color{4, 9, 17, 194}, reveal));

    const Rectangle panel = pausePanelBounds();
    DrawRectangleRounded(panel, 0.035f, 12, uiFade(Color{8, 16, 28, 247}, reveal));
    DrawRectangleGradientH((int)panel.x, (int)panel.y, (int)panel.width, 4,
                           uiFade(Color{76, 210, 229, 245}, reveal),
                           uiFade(Color{246, 177, 87, 225}, reveal));
    DrawRectangleRoundedLines(panel, 0.035f, 12, 2.0f,
                              uiFade(Color{70, 112, 148, 235}, reveal));

    DrawTextShadowRaylib("RUN PAUSED", (int)panel.x + 30, (int)panel.y + 26,
                         32, uiFade(WHITE, reveal));
    const LevelDef& mission = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel];
    DrawTextShadowRaylib(mission.name.c_str(), (int)panel.x + 32, (int)panel.y + 70,
                         17, uiFade(Color{143, 214, 229, 255}, reveal));

    const char* actions[] = {
        "RESUME RUN",
        "RESTART MISSION",
        "AUDIO SETTINGS",
        "CONTROLS",
        "RETURN TO HOME"
    };
    const Vector2 mouse = GetMousePosition();
    for (int i = 0; i < 5; ++i) {
        const Rectangle bounds = pauseMenuActionBounds(i);
        const bool hovered = CheckCollisionPointRec(mouse, bounds);
        const float hover = updateUiHover(gPauseHoverProgress[i], hovered);
        drawPremiumUiButton(bounds, actions[i], gGame.pauseMenuSelected == i || hovered,
                            hover, reveal, i == 4 ? Color{240, 174, 91, 255} : Color{72, 203, 224, 255}, 17);
    }

    const float sideX = panel.x + panel.width * 0.62f;
    const float sideTop = std::min(145.0f, panel.height * 0.30f);
    const float sideY = panel.y + sideTop;
    const float sideWidth = panel.width * 0.33f;
    const float sideHeight = std::max(128.0f, panel.height - sideTop - 72.0f);
    DrawRectangleRounded(Rectangle{sideX, sideY, sideWidth, sideHeight},
                         0.06f, 8, uiFade(Color{12, 25, 40, 230}, reveal));
    DrawRectangleRoundedLines(Rectangle{sideX, sideY, sideWidth, sideHeight},
                              0.06f, 8, 1.0f, uiFade(Color{48, 82, 111, 220}, reveal));
    DrawTextShadowRaylib("FIELD NOTES", (int)sideX + 18, (int)sideY + 18, 15,
                         uiFade(Color{246, 183, 94, 255}, reveal));
    const char* controlLines[] = {
        "A/D, LEFT/RIGHT   Run",
        "W   Right slide",
        "UP/DOWN   Shift lanes",
        "SPACE   Jump   SHIFT   Dash",
        "CTRL   Slide / air slam",
        "Q   Focus   TAB   Swap lead"
    };
    const int lineCount = 6;
    const float lineGap = std::max(20.0f, std::min(39.0f, (sideHeight - 86.0f) / lineCount));
    for (int i = 0; i < lineCount; ++i) {
        DrawTextShadowRaylib(controlLines[i], (int)sideX + 18,
            (int)(sideY + 54.0f + i * lineGap), 15,
            uiFade(Color{190, 211, 229, 255}, reveal));
    }
    DrawTextShadowRaylib("UP / DOWN  Select    ENTER  Confirm    ESC  Resume",
        (int)panel.x + 30, (int)(panel.y + panel.height - 34.0f), 13,
        uiFade(Color{143, 166, 190, 255}, reveal));
}

static void drawControlsMenu2D() {
    const float reveal = uiClamp01(gUiControlsReveal);
    DrawRectangleGradientV(0, 0, gWidth, gHeight,
                           uiFade(Color{7, 15, 26, 255}, reveal),
                           uiFade(Color{13, 24, 39, 255}, reveal));
    for (int x = 0; x < gWidth; x += 64) {
        DrawLine(x, 0, x, gHeight, uiFade(Color{38, 69, 94, 48}, reveal));
    }

    const float panelWidth = std::min(940.0f, std::max(360.0f, (float)gWidth - 32.0f));
    const float panelHeight = std::min(620.0f, std::max(360.0f, (float)gHeight - 32.0f));
    const Rectangle panel{((float)gWidth - panelWidth) * 0.5f,
                          ((float)gHeight - panelHeight) * 0.5f, panelWidth, panelHeight};
    DrawRectangleRounded(panel, 0.035f, 12, uiFade(Color{8, 16, 28, 246}, reveal));
    DrawRectangleGradientH((int)panel.x, (int)panel.y, (int)panel.width, 4,
                           uiFade(Color{76, 210, 229, 245}, reveal),
                           uiFade(Color{246, 177, 87, 225}, reveal));
    DrawRectangleRoundedLines(panel, 0.035f, 12, 2.0f,
                              uiFade(Color{70, 112, 148, 235}, reveal));
    DrawTextShadowRaylib("FIELD GUIDE", (int)panel.x + 32, (int)panel.y + 24, 14,
                         uiFade(Color{246, 183, 94, 255}, reveal));
    DrawTextShadowRaylib("CONTROLS", (int)panel.x + 32, (int)panel.y + 50, 34,
                         uiFade(WHITE, reveal));
    DrawTextShadowRaylib("A quick reference for the rooftop run.",
        (int)panel.x + 34, (int)panel.y + 96, 16,
        uiFade(Color{157, 184, 208, 255}, reveal));

    const char* actions[] = {
        "MOVE / STEER", "JUMP", "DASH", "SLIDE", "FOCUS MODE",
        "SWITCH LEAD RUNNER", "PAUSE / RESUME", "RESTART RUN (ON FOOT)",
        "SYNC LEAP / CONTEXT INTERACT"
    };
    const char* keys[] = {
        "A/D  ARROWS", "SPACE", "LEFT SHIFT", "W RIGHT / CTRL", "Q",
        "TAB", "P", "R", "E"
    };
    const float firstRowOffset = std::min(132.0f, panel.height * 0.29f);
    const float rowGap = std::min(52.0f, (panel.height - 102.0f - firstRowOffset) / 8.0f);
    const float firstRowY = panel.y + firstRowOffset;
    const float keyHeight = std::max(18.0f, std::min(32.0f, rowGap - 4.0f));
    const int rowFontSize = rowGap < 28.0f ? 13 : 16;
    const int keyFontSize = rowGap < 28.0f ? 12 : 15;
    for (int i = 0; i < 9; ++i) {
        const float y = firstRowY + i * rowGap;
        DrawLine((int)panel.x + 32, (int)(y + rowGap - 5.0f),
                 (int)(panel.x + panel.width - 32), (int)(y + rowGap - 5.0f),
                 uiFade(Color{45, 67, 88, 150}, reveal));
        DrawTextShadowRaylib(actions[i], (int)panel.x + 38, (int)(y + (rowGap - rowFontSize) * 0.5f), rowFontSize,
                             uiFade(Color{188, 207, 225, 255}, reveal));
        const int keyWidth = MeasureText(keys[i], keyFontSize);
        const Rectangle keyBounds{panel.x + panel.width - keyWidth - 62.0f,
                                  y + (rowGap - keyHeight) * 0.5f,
                                  (float)keyWidth + 28.0f, keyHeight};
        DrawRectangleRounded(keyBounds,
                             0.18f, 6, uiFade(Color{18, 40, 57, 240}, reveal));
        DrawRectangleRoundedLines(keyBounds,
                                  0.18f, 6, 1.0f,
                                  uiFade(Color{68, 121, 148, 220}, reveal));
        DrawTextShadowRaylib(keys[i], (int)(keyBounds.x + 14.0f),
                             (int)(keyBounds.y + (keyHeight - keyFontSize) * 0.5f),
                             keyFontSize, uiFade(Color{126, 218, 232, 255}, reveal));
    }

    const Rectangle back = controlsBackBounds();
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), back);
    const float hover = updateUiHover(gControlsBackHover, hovered);
    drawPremiumUiButton(back, "ESC / ENTER   BACK", true, hover, reveal,
                        Color{72, 203, 224, 255}, 15);
}

static void updateAudioSettingsMenu(float dt) {
    (void)dt;
    static bool previousUp = false;
    static bool previousDown = false;
    static bool previousLeft = false;
    static bool previousRight = false;
    static bool previousEnter = false;
    static bool previousEscape = false;

    const int optionCount = 8;
    bool up = keyDown(VK_UP) || keyDown('W');
    bool down = keyDown(VK_DOWN) || keyDown('S');
    bool left = keyDown(VK_LEFT) || keyDown('A');
    bool right = keyDown(VK_RIGHT) || keyDown('D');
    bool enter = keyDown(VK_RETURN);
    bool escape = keyDown(VK_ESCAPE);

    if (up && !previousUp) {
        gGame.audioMenuSelected = (gGame.audioMenuSelected + optionCount - 1) % optionCount;
        gVoice.PlayUISelect();
    }
    if (down && !previousDown) {
        gGame.audioMenuSelected = (gGame.audioMenuSelected + 1) % optionCount;
        gVoice.PlayUISelect();
    }

    int direction = (right && !previousRight) ? 1 : ((left && !previousLeft) ? -1 : 0);
    if (direction != 0) {
        const float step = 0.05f;
        switch (gGame.audioMenuSelected) {
            case 0: gVoice.SetMasterAudioVolume(gVoice.masterVolume + direction * step); break;
            case 1: gVoice.SetMusicCategoryVolume(gVoice.musicVolume + direction * step); break;
            case 2: gVoice.SetAmbientCategoryVolume(gVoice.ambientVolume + direction * step); break;
            case 3: gVoice.SetSFXCategoryVolume(gVoice.sfxVolume + direction * step); break;
            case 4: gVoice.SetUICategoryVolume(gVoice.uiVolume + direction * step); break;
            case 5: gVoice.SetVoiceCategoryVolume(gVoice.voiceVolume + direction * step); break;
            case 6: gVoice.SetMute(!gVoice.audioMuted); break;
            default: break;
        }
        if (gGame.audioMenuSelected < 7) gVoice.PlayUISelect();
    }

    bool leaveMenu = (escape && !previousEscape) ||
                     (enter && !previousEnter && gGame.audioMenuSelected == 7);
    if (leaveMenu) {
        gGame.phase = gGame.audioReturnPhase;
        saveProgression();
        saveRuntimeConfig();
        gVoice.PlayUIBack();
    }

    previousUp = up;
    previousDown = down;
    previousLeft = left;
    previousRight = right;
    previousEnter = enter;
    previousEscape = escape;
}

static void drawAudioSettings2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{8, 12, 22, 255});
    for (int x = 0; x < gWidth; x += 48) DrawLine(x, 0, x, gHeight, Color{24, 39, 62, 90});
    for (int y = 0; y < gHeight; y += 48) DrawLine(0, y, gWidth, y, Color{24, 39, 62, 90});

    DrawTextShadowRaylib("AUDIO SETTINGS", 70, 54, 42, WHITE);
    DrawTextShadowRaylib("Tune the skyline mix without leaving the game.", 72, 110, 20, Color{164, 188, 218, 255});

    const char* labels[] = { "MASTER VOLUME", "MUSIC", "AMBIENCE", "SOUND EFFECTS", "UI SOUNDS", "CHARACTER VOICES", "MUTE ALL", "BACK" };
    float values[] = { gVoice.masterVolume, gVoice.musicVolume, gVoice.ambientVolume, gVoice.sfxVolume, gVoice.uiVolume, gVoice.voiceVolume };
    const int optionCount = 8;
    const int panelX = 170;
    const int panelY = 170;
    const int panelW = 940;
    const int rowH = 58;

    for (int i = 0; i < optionCount; ++i) {
        int y = panelY + i * rowH;
        bool selected = i == gGame.audioMenuSelected;
        Color background = selected ? Color{34, 68, 106, 235} : Color{17, 26, 42, 225};
        Color border = selected ? SKYBLUE : Color{48, 68, 94, 255};
        DrawRectangleRounded(Rectangle{(float)panelX, (float)y, (float)panelW, (float)(rowH - 8)}, 0.10f, 8, background);
        DrawRectangleRoundedLines(Rectangle{(float)panelX, (float)y, (float)panelW, (float)(rowH - 8)}, 0.10f, 8, 2.0f, border);
        DrawTextShadowRaylib(labels[i], panelX + 26, y + 13, 22, selected ? WHITE : Color{185, 202, 224, 255});

        if (i < 6) {
            int barX = panelX + 430;
            int barY = y + 18;
            int barW = 360;
            DrawRectangle(barX, barY, barW, 16, Color{7, 12, 22, 255});
            DrawRectangle(barX + 2, barY + 2, (int)((barW - 4) * values[i]), 12, selected ? SKYBLUE : Color{93, 158, 210, 255});
            DrawRectangleLines(barX, barY, barW, 16, Color{101, 136, 175, 255});
            char percent[16];
            sprintf(percent, "%3d%%", (int)(values[i] * 100.0f + 0.5f));
            DrawTextShadowRaylib(percent, panelX + 820, y + 13, 20, selected ? GOLD : WHITE);
        } else if (i == 6) {
            DrawTextShadowRaylib(gVoice.audioMuted ? "ON" : "OFF", panelX + 820, y + 13, 20, gVoice.audioMuted ? RED : LIME);
        } else {
            DrawTextShadowRaylib("RETURN", panelX + 790, y + 13, 20, selected ? GOLD : Color{170, 190, 214, 255});
        }
    }

    DrawTextShadowRaylib("W/S or UP/DOWN: Select    A/D or LEFT/RIGHT: Adjust / Toggle    ENTER: Return    ESC: Back", 120, 630, 18, Color{172, 190, 214, 255});
}

static void drawSkillTree2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 15, 25, 255});
    for (int x = 0; x < gWidth; x += 60) DrawLine(x, 0, x, gHeight, Color{30, 40, 60, 80});
    for (int y = 0; y < gHeight; y += 60) DrawLine(0, y, gWidth, y, Color{30, 40, 60, 80});

    DrawTextShadowRaylib("NEURAL LINK & SKILL ENHANCEMENT", 50, 40, 36, WHITE);
    
    char tokensTxt[64];
    sprintf(tokensTxt, "AVAILABLE NEON TOKENS: %d", gGame.tokens);
    DrawTextShadowRaylib(tokensTxt, 50, 90, 24, GOLD);

    const char* statNames[] = { "VELOCITY MOD", "ENDURANCE RECOVERY", "FLOW COGNITION", "SYNC RESONANCE", "NEURAL GLOW LINK" };
    Color charCols[] = { PINK, SKYBLUE };

    for (int r = 0; r < 2; r++) {
        int startX = 100 + r * 580;
        int startY = 160;
        
        DrawTextShadowRaylib(r == 0 ? "NAYA" : "SOL", startX, startY, 28, charCols[r]);
        
        for (int s = 0; s < 5; s++) {
            int y = startY + 60 + s * 85;
            bool isSelected = (gGame.menuSelectedCharacter == r && gGame.menuSkillSelectedStat == s);
            
            if (isSelected) {
                DrawRectangle(startX - 15, y - 6, 480, 72, Color{40, 55, 90, 180});
                DrawRectangleLines(startX - 15, y - 6, 480, 72, charCols[r]);
            }

            DrawText(statNames[s], startX, y, 17, Color{200, 210, 230, 255});
            
            int level = getUpgradeLevel(r, s);
            for (int i = 0; i < 5; i++) {
                Color slotCol = (i < level) ? charCols[r] : Color{35, 38, 50, 255};
                DrawRectangle(startX + (i * 45), y + 30, 38, 18, slotCol);
                DrawRectangleLines(startX + (i * 45), y + 30, 38, 18, Color{70, 80, 100, 255});
            }
            
            if (level < 5) {
                int cost = (level + 1) * 2;
                char costTxt[16];
                sprintf(costTxt, "COST: %d", cost);
                DrawText(costTxt, startX + 240, y + 31, 17, gGame.tokens >= cost ? GOLD : Color{80,80,80,255});
            } else {
                DrawText("MAX LEVEL", startX + 240, y + 31, 17, LIME);
            }
        }
    }
    
    DrawTextShadowRaylib("W/S: Navigate Stats   A/D: Swap Runner   ENTER: Upgrade   ESC: Exit", 50, gHeight - 50, 19, Color{150, 160, 180, 255});
}

static void drawCharacterSelect2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 12, 18, 255});
    
    // Grid background
    for (int x = 0; x < gWidth; x += 50) DrawLine(x, 0, x, gHeight, Color{30, 40, 60, 100});
    for (int y = 0; y < gHeight; y += 50) DrawLine(0, y, gWidth, y, Color{30, 40, 60, 100});

    DrawTextShadowRaylib("CHARACTER DOSSIER & RESONANCE", 50, 40, 36, WHITE);
    
    const Vector2 mouse = GetMousePosition();
    const int cardW = 540;
    const int cardH = 500;
    const int startY = 140;

    auto drawCharCard = [&](int index, const char* name, const char* role, const char* ability, const char* lore, int speed, int prec, int stam, int focus, Color theme) {
        const Rectangle card = characterCardBounds(index);
        const int x = (int)card.x;
        const bool hovered = CheckCollisionPointRec(mouse, card);
        bool selected = (gGame.menuSelectedCharacter == index);
        
        Color bg = selected ? Color{25, 30, 45, 255} : (hovered ? Color{24, 30, 42, 255} : Color{18, 20, 26, 255});
        Color border = selected ? theme : (hovered ? Color{150, 185, 220, 255} : Color{50, 55, 70, 255});
        
        DrawRectangleRounded(card, 0.04f, 8, bg);
        DrawRectangleRoundedLines(card, 0.04f, 8, 3.0f, border);
        
        DrawTextShadowRaylib(name, x + 30, startY + 30, 32, WHITE);
        DrawTextShadowRaylib(role, x + 30, startY + 75, 18, theme);
        DrawTextShadowRaylib(("Ability: " + std::string(ability)).c_str(), x + 30, startY + 105, 18, Color{180, 200, 220, 255});
        
        // Stats
        int statY = startY + 150;
        auto drawStat = [&](const char* label, int val, int sy) {
            DrawText(label, x + 30, sy, 15, Color{160, 170, 190, 255});
            DrawRectangle(x + 130, sy + 4, 370, 10, Color{10, 10, 15, 255});
            DrawRectangle(x + 132, sy + 6, (int)(366 * (val/100.0f)), 6, theme);
        };
        drawStat("VELOCITY", speed, statY);
        drawStat("PRECISION", prec, statY + 25);
        drawStat("STAMINA", stam, statY + 50);
        drawStat("FLOW SENSE", focus, statY + 75);

        // Lore
        DrawRectangle(x + 30, startY + 255, cardW - 60, 1, Color{60, 70, 90, 255});
        DrawText("LOG_DATA_RECOVERY:", x + 30, startY + 270, 16, theme);
        
        std::string loreStr = lore;
        int loreY = startY + 300;
        int charLimit = 55;
        for (size_t i = 0; i < loreStr.size(); i += charLimit) {
            std::string line = loreStr.substr(i, charLimit);
            DrawText(line.c_str(), x + 30, loreY, 17, Color{220, 230, 240, 255});
            loreY += 22;
        }

        if (selected) {
            float pulse = std::sin((float)GetTime() * 8.0f) * 0.5f + 0.5f;
            DrawTextShadowRaylib("SELECTED LEAD", x + cardW/2 - 78, startY + cardH - 42, 18, GdiToRaylibColor(lerpColor(RGB(theme.r, theme.g, theme.b), RGB(255,255,255), pulse)));
        }
    };

    drawCharCard(0, "NAYA", "SPEED RUNNER", "Vault Boost", 
        "Born in the neon shadows of the Low Sector, Naya turned to rooftop racing to fund her family's escape. She views gravity as a suggestion rather than a law. Her momentum-based style is the core of the duet.", 
        95, 60, 70, 65, PINK);

    drawCharCard(1, "SOL", "PRECISION RUNNER", "Anchor Step", 
        "A disgraced urban engineer who discovered a passion for the edges of the sky. Sol uses her knowledge of structural geometry to find the most efficient paths. She provides the stability Naya needs.", 
        65, 90, 85, 95, SKYBLUE);

    const Rectangle continueButton = characterContinueBounds();
    const bool continueHovered = CheckCollisionPointRec(mouse, continueButton);
    DrawRectangleRounded(continueButton, 0.18f, 8,
                         continueHovered ? Color{40, 92, 132, 255} : Color{28, 58, 86, 255});
    DrawRectangleRoundedLines(continueButton, 0.18f, 8, 2.0f,
                              continueHovered ? SKYBLUE : Color{75, 125, 168, 255});
    const char* continueText = gGame.menuSelectedCharacter == 0 ? "CONTINUE AS NAYA" : "CONTINUE AS SOL";
    const int continueTextWidth = MeasureText(continueText, 19);
    DrawTextShadowRaylib(continueText,
                         (int)(continueButton.x + (continueButton.width - continueTextWidth) * 0.5f),
                         (int)(continueButton.y + 13), 19, WHITE);
    DrawTextShadowRaylib("Click a runner card to choose  •  ENTER Continue  •  ESC Back",
                         50, gHeight - 13, 14, Color{150, 160, 180, 255});
}

static void drawCustomizationMenu2D() {
    Runner& r = (gCustomize.selectedRunner == 0) ? gCustomize.draftNaya : gCustomize.draftSol;

    DrawRectangleRounded(Rectangle{40, 40, 500, 620}, 0.03f, 8, Color{28, 28, 35, 255});
    DrawRectangleRounded(Rectangle{600, 40, 640, 620}, 0.03f, 8, Color{22, 22, 28, 255});

    DrawTextShadowRaylib("CHARACTER CUSTOMIZATION", 70, 60, 34, WHITE);

    const char* labels[] = {"Runner", "Hair Color", "Suit Color"};
    const char* values[] = {
        (gCustomize.selectedRunner == 0) ? "Naya" : "Sol",
        COLOR_NAMES[r.hairColor],
        COLOR_NAMES[r.outfitColor]
    };

    const int baseY = 170;
    const int spacing = 104;
    for (int i = 0; i < 3; i++) {
        int y = baseY + i * spacing;
        bool selected = (i == gCustomize.selectedIndex);

        if (selected) {
            DrawRectangleRounded(Rectangle{55, (float)(y - 8), 460, 54}, 0.2f, 8, GdiToRaylibColor(shade(getPresetColor(r.outfitColor), 0.5f)));
        }

        DrawTextShadowRaylib(labels[i], 80, y, 22, selected ? WHITE : Color{150, 150, 150, 255});
        DrawTextShadowRaylib(values[i], 300, y, 22, selected ? YELLOW : Color{200, 200, 200, 255});

        if (i == 1 || i == 2) {
            COLORREF swatch = (i == 1) ? getPresetColor(r.hairColor) : getPresetColor(r.outfitColor);
            DrawCircle(460, y + 12, 11, GdiToRaylibColor(swatch));
        }
    }

    DrawTextShadowRaylib("W/S or UP/DOWN: Select a row", 80, 510, 17, Color{180, 180, 180, 255});
    DrawTextShadowRaylib("A/D or LEFT/RIGHT: Change value", 80, 538, 17, Color{180, 180, 180, 255});
    DrawTextShadowRaylib("ENTER: Apply and save to profile", 80, 566, 17, WHITE);
    DrawTextShadowRaylib("ESC: Cancel and discard edits", 80, 594, 17, Color{180, 180, 180, 255});
    DrawTextShadowRaylib("Hair and suit colors use the live rigged materials.", 80, 632, 14, Color{145, 155, 170, 255});

    DrawTextShadowRaylib("LIVE PREVIEW", 840, 70, 30, WHITE);
}

static void drawLevelSelect2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{12, 14, 20, 255});
    
    // Grid Lines background
    for (int x = 0; x < gWidth; x += 40) {
        DrawLine(x, 0, x, gHeight, Color{25, 30, 45, 100});
    }
    for (int y = 0; y < gHeight; y += 40) {
        DrawLine(0, y, gWidth, y, Color{25, 30, 45, 100});
    }

    DrawTextShadowRaylib("SELECT MISSION", 50, 40, 38, WHITE);
    
    std::string s1_status = gGame.menuSelectedSeason == 0 ? "> S1: EASY / ROOFTOPS <" : "S1: EASY / ROOFTOPS";
    std::string s2_status = gGame.menuSelectedSeason == 1 ? "> S2: MEDIUM / HARD <" : "S2: MEDIUM / HARD";
    std::string s3_status = gGame.menuSelectedSeason == 2 ? "> S3: MASTER TRIALS <" : "S3: MASTER TRIALS";
    const Vector2 mouse = GetMousePosition();
    const char* seasonLabels[] = { s1_status.c_str(), s2_status.c_str(), s3_status.c_str() };
    const Color seasonColors[] = { SKYBLUE, VIOLET, GOLD };
    for (int season = 0; season < 3; ++season) {
        const Rectangle tab = missionSeasonBounds(season);
        const bool selected = gGame.menuSelectedSeason == season;
        const bool hovered = CheckCollisionPointRec(mouse, tab);
        const bool available = isSeasonUnlocked(season);
        DrawRectangleRounded(tab, 0.12f, 8,
                             selected ? Color{28, 48, 68, 255} : (hovered ? Color{24, 34, 48, 255} : Color{16, 20, 28, 255}));
        DrawRectangleRoundedLines(tab, 0.12f, 8, selected || hovered ? 2.0f : 1.0f,
                                  selected ? seasonColors[season] : (available ? Color{62, 78, 100, 255} : Color{50, 53, 60, 255}));
        DrawTextShadowRaylib(seasonLabels[season], (int)tab.x + 8, (int)tab.y + 11, 18,
                             available ? (selected ? seasonColors[season] : Color{175, 190, 210, 255}) : GRAY);
    }
    
    DrawLine(50, 150, gWidth - 50, 150, Color{40, 50, 70, 255});
    
    int lvlCount = getSeasonLevelCount(gGame.menuSelectedSeason);
    for (int i = 0; i < lvlCount; ++i) {
        const Rectangle itemBounds = missionLevelBounds(i);
        const int listX = (int)itemBounds.x;
        const int listY = (int)itemBounds.y;
        const int listW = (int)itemBounds.width;
        int y = listY;
        bool isSelected = (i == gGame.menuSelectedLevel);
        
        const bool isUnlocked = LEVEL_DEFS[gGame.menuSelectedSeason][i].name != "" &&
            getMissionDifficulty(gGame.menuSelectedSeason, i) != MissionDifficulty::Sandbox;
        
        bool isDone = gGame.levelCompleted[gGame.menuSelectedSeason][i];
        bool isTaskDone = gGame.taskCompleted[gGame.menuSelectedSeason][i];
        
        const bool hovered = CheckCollisionPointRec(mouse, itemBounds);
        Color itemBg = isSelected ? Color{25, 35, 55, 255} : (hovered ? Color{24, 28, 38, 255} : Color{18, 20, 26, 255});
        Color itemBorder = isSelected ? GdiToRaylibColor(LEVEL_DEFS[gGame.menuSelectedSeason][i].themeColor) : (hovered ? Color{100, 125, 155, 255} : Color{35, 40, 50, 255});
        
        DrawRectangleRounded(itemBounds, 0.2f, 8, itemBg);
        DrawRectangleRoundedLines(itemBounds, 0.2f, 8, 2.0f, itemBorder);
        
        std::string lvlNum = (i < 9 ? "0" : "") + std::to_string(i + 1) + ". ";
        std::string lvlName = LEVEL_DEFS[gGame.menuSelectedSeason][i].name;
        
        Color textCol = isUnlocked ? (isSelected ? WHITE : Color{180, 200, 220, 255}) : Color{80, 90, 100, 255};
        DrawTextShadowRaylib((lvlNum + lvlName).c_str(), listX + 15, y + 10, 20, textCol);
        const MissionDifficulty difficulty = getMissionDifficulty(gGame.menuSelectedSeason, i);
        const char* tierLabel = getMissionDifficultyName(gGame.menuSelectedSeason, i);
        Color tierColor = difficulty == MissionDifficulty::Easy ? LIME :
                          difficulty == MissionDifficulty::Medium ? SKYBLUE :
                          difficulty == MissionDifficulty::Hard ? ORANGE :
                          difficulty == MissionDifficulty::Master ? VIOLET : GRAY;
        DrawTextShadowRaylib(tierLabel, listX + 310, y + 12, 15, isUnlocked ? tierColor : GRAY);
        
        if (!isUnlocked) {
            DrawTextShadowRaylib("LOCKED", listX + listW - 100, y + 10, 18, RED);
        } else {
            if (isTaskDone) {
                DrawTextShadowRaylib("TASK OK", listX + listW - 110, y + 10, 18, GOLD);
            } else if (isDone) {
                DrawTextShadowRaylib("DONE", listX + listW - 90, y + 10, 18, LIME);
            } else {
                DrawTextShadowRaylib("READY", listX + listW - 90, y + 10, 18, SKYBLUE);
            }
        }
    }
    
    int cardX = 580;
    int cardY = 170;
    int cardW = gWidth - cardX - 50;
    int cardH = 470;
    
    DrawRectangleRounded({(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 0.03f, 8, Color{20, 23, 30, 255});
    DrawRectangleRoundedLines({(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 0.03f, 8, 3.0f, GdiToRaylibColor(LEVEL_DEFS[gGame.menuSelectedSeason][gGame.menuSelectedLevel].themeColor));
    
    const LevelDef& selLvl = LEVEL_DEFS[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
    
    DrawTextShadowRaylib(selLvl.name.c_str(), cardX + 30, cardY + 30, 26, WHITE);
    
    char distText[96];
    sprintf(distText, "DIFFICULTY: %s    MISSION LENGTH: %.0f METERS",
            getMissionDifficultyName(gGame.menuSelectedSeason, gGame.menuSelectedLevel), selLvl.finishX);
    DrawTextShadowRaylib(distText, cardX + 30, cardY + 80, 17, Color{180, 200, 220, 255});
    
    int boxY = cardY + 130;
    int boxH = 190;
    DrawRectangleRounded({(float)(cardX + 20), (float)boxY, (float)(cardW - 40), (float)boxH}, 0.06f, 8, Color{14, 16, 21, 255});
    DrawLine(cardX + 30, boxY + 35, cardX + cardW - 30, boxY + 35, Color{40, 50, 70, 255});
    
    DrawTextShadowRaylib("REQUIRED OBJECTIVE", cardX + 40, boxY + 10, 18, GOLD);
    char requiredObjective[96];
    sprintf(requiredObjective, "Reach destination at %.0f meters", selLvl.finishX);
    DrawTextShadowRaylib(requiredObjective, cardX + 40, boxY + 45, 18, Color{240, 240, 255, 255});
    std::string bonusText = "BONUS: " + selLvl.taskDesc;
    while (!bonusText.empty() && MeasureText(bonusText.c_str(), 16) > cardW - 90) {
        bonusText.pop_back();
    }
    if (bonusText.size() < selLvl.taskDesc.size() + 7) bonusText += "...";
    DrawTextShadowRaylib(bonusText.c_str(), cardX + 40, boxY + 72, 16, Color{195, 205, 220, 255});

    const int runTokens = (gGame.currentSeason == gGame.menuSelectedSeason &&
                           gGame.currentLevel == gGame.menuSelectedLevel)
        ? gGame.missionProgress.tokensCollected : 0;
    char tokensText[96];
    if (selLvl.targetTokens > 0) {
        sprintf(tokensText, "TOKEN CHALLENGE: %d / %d    REWARD: +50 TOKENS (ONCE)",
                runTokens, selLvl.targetTokens);
    } else {
        sprintf(tokensText, "REWARD: +50 TOKENS (ONCE)");
    }
    DrawTextShadowRaylib(tokensText, cardX + 40, boxY + 100, 16, GOLD);

    const GhostRun& selectedBestRun = gGhostRuns[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
    char bestTimeText[80];
    if (selectedBestRun.bestTime < 999999.0f) {
        int bestMinutes = (int)(selectedBestRun.bestTime / 60.0f);
        int bestSeconds = (int)selectedBestRun.bestTime % 60;
        sprintf(bestTimeText, "BEST TIME: %02d:%02d", bestMinutes, bestSeconds);
    } else {
        sprintf(bestTimeText, "BEST TIME: --:--");
    }
    DrawTextShadowRaylib(bestTimeText, cardX + 40, boxY + 127, 16, Color{180, 200, 220, 255});
    
    bool isSelLvlUnlocked = isMenuMissionUnlocked();
    const Rectangle launchButton = missionLaunchBounds();
    const bool launchHovered = CheckCollisionPointRec(mouse, launchButton);
    
    if (!isSelLvlUnlocked || selLvl.name == "") {
        std::string lockCondition = "MISSION UNAVAILABLE";
        while (!lockCondition.empty() && MeasureText(lockCondition.c_str(), 15) > cardW - 90) {
            lockCondition.pop_back();
        }
        if (lockCondition.size() < 60) lockCondition += "...";
        DrawTextShadowRaylib(lockCondition.c_str(), cardX + 40, boxY + 154, 15, RED);
    } else {
        const bool missionDone = gGame.levelCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
        const bool bonusDone = gGame.taskCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
        const char* statusText = missionDone
            ? (bonusDone ? "MISSION COMPLETE  |  BONUS CLEARED" : "MISSION COMPLETE  |  BONUS PENDING")
            : "MISSION STATUS: READY TO PLAY";
        DrawTextShadowRaylib(statusText, cardX + 40, boxY + 154, 15, missionDone ? LIME : SKYBLUE);
    }
    
    if (!isSelLvlUnlocked) {
        DrawRectangleRounded(launchButton, 0.12f, 8, Color{44, 26, 30, 255});
        DrawRectangleRoundedLines(launchButton, 0.12f, 8, 2.0f, Color{116, 58, 64, 255});
        DrawTextShadowRaylib("MISSION UNAVAILABLE", (int)launchButton.x + 20,
                             (int)launchButton.y + 21, 18, Color{205, 128, 132, 255});
    } else {
        DrawRectangleRounded(launchButton, 0.12f, 8,
                             launchHovered ? Color{42, 90, 128, 255} : Color{26, 56, 82, 255});
        DrawRectangleRoundedLines(launchButton, 0.12f, 8, launchHovered ? 3.0f : 2.0f,
                                  launchHovered ? SKYBLUE : Color{76, 132, 174, 255});
        const char* launchText = "ENTER  /  CLICK TO LAUNCH MISSION";
        DrawTextShadowRaylib(launchText, (int)launchButton.x + 26,
                             (int)launchButton.y + 21, 18, WHITE);
    }

    const bool replayStoryAvailable = hasMissionStory(gGame.menuSelectedSeason, gGame.menuSelectedLevel) &&
        gGame.levelCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
    if (replayStoryAvailable) {
        const Rectangle replayButton = storyReplayBounds();
        const bool replayHovered = CheckCollisionPointRec(mouse, replayButton);
        DrawRectangleRounded(replayButton, 0.12f, 8,
                             replayHovered ? Color{48, 68, 94, 255} : Color{28, 38, 55, 255});
        DrawRectangleRoundedLines(replayButton, 0.12f, 8, replayHovered ? 3.0f : 2.0f,
                                  replayHovered ? SKYBLUE : Color{76, 112, 148, 255});
        const char* replayText = "V  /  CLICK TO REPLAY MISSION INTRO";
        DrawTextShadowRaylib(replayText, (int)replayButton.x + 26,
                             (int)replayButton.y + 13, 16, Color{220, 232, 246, 255});
    }
    
    DrawTextShadowRaylib("Click tabs/levels to select  •  ENTER launch  •  V replay completed mission intro  •  ESC Back",
                         50, 660, 15, Color{150, 160, 180, 255});
}

static void drawSpeedLines2D(float flow) {
    if (flow < 1.2f) return;
    int count = std::min(42, (int)((flow - 1.0f) * 15.0f));
    for (int i = 0; i < count; i++) {
        // Keep streaks coherent between frames instead of producing noisy random flicker.
        float seed = (float)(i * 37 + 11);
        float phase = (float)gGame.time * (2.0f + std::fmod(seed, 3.0f));
        int x = (int)std::fmod(seed * 83.0f + phase * 120.0f, (float)(gWidth + 100)) - 50;
        int y = (int)std::fmod(seed * 47.0f, (float)gHeight);
        int len = 30 + (int)std::fmod(seed * 13.0f, 60.0f);
        unsigned char alpha = (unsigned char)(70 + (int)(std::fmod(seed, 4.0f) * 15.0f));
        DrawLine(x, y, x + len, y, Color{220, 240, 255, alpha});
    }
}

// ============================================================================
