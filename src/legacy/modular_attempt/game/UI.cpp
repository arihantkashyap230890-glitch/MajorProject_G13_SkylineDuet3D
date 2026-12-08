#include "SkylineGame.h"

void SkylineGame::DrawTextShadowRaylib(const char* text, int x, int y, int size, Color color) {
    DrawText(text, x + 2, y + 2, size, BLACK);
    DrawText(text, x, y, size, color);
}

void SkylineGame::drawStatusBarRaylib(int x, int y, int w, int h, float value, Color color) {
    DrawRectangle(x, y, w, h, Color{15, 20, 32, 255});
    int innerW = std::max(0, w - 4);
    int fillW = (int)clampf((value / 100.0f) * (float)innerW, 0.0f, (float)innerW);
    DrawRectangle(x + 2, y + 2, fillW, h - 4, color);
    DrawRectangleLines(x, y, w, h, Color{100, 120, 170, 255});
}

void SkylineGame::drawSkillTree2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 15, 25, 255});
    for (int x = 0; x < gWidth; x += 60) DrawLine(x, 0, x, gHeight, Color{30, 40, 60, 80});
    for (int y = 0; y < gHeight; y += 60) DrawLine(0, y, gWidth, y, Color{30, 40, 60, 80});

    DrawTextShadowRaylib("NEURAL LINK & SKILL ENHANCEMENT", 50, 40, 36, WHITE);
    
    char tokensTxt[64];
    sprintf(tokensTxt, "AVAILABLE NEON TOKENS: %d", gGame.tokens);
    DrawTextShadowRaylib(tokensTxt, 50, 90, 24, GOLD);

    const char* statNames[] = { "VELOCITY MOD", "ENDURANCE RECOVERY", "FLOW COGNITION", "SYNC RESONANCE" };
    Color charCols[] = { PINK, SKYBLUE };

    for (int r = 0; r < 2; r++) {
        int startX = 100 + r * 580;
        int startY = 160;
        
        DrawTextShadowRaylib(r == 0 ? "NAYA" : "SOL", startX, startY, 28, charCols[r]);
        
        for (int s = 0; s < 4; s++) {
            int y = startY + 60 + s * 95;
            bool isSelected = (gGame.menuSelectedCharacter == r && gGame.menuSkillSelectedStat == s);
            
            if (isSelected) {
                DrawRectangle(startX - 15, y - 10, 480, 80, Color{40, 55, 90, 180});
                DrawRectangleLines(startX - 15, y - 10, 480, 80, charCols[r]);
            }

            DrawText(statNames[s], startX, y, 17, Color{200, 210, 230, 255});
            
            int level = gGame.upgrades[r][s];
            for (int i = 0; i < 5; i++) {
                Color slotCol = (i < level) ? charCols[r] : Color{35, 38, 50, 255};
                DrawRectangle(startX + (i * 45), y + 35, 38, 18, slotCol);
                DrawRectangleLines(startX + (i * 45), y + 35, 38, 18, Color{70, 80, 100, 255});
            }
            
            if (level < 5) {
                int cost = (level + 1) * 2;
                char costTxt[16];
                sprintf(costTxt, "COST: %d", cost);
                DrawText(costTxt, startX + 240, y + 36, 17, gGame.tokens >= cost ? GOLD : Color{80,80,80,255});
            } else {
                DrawText("MAX LEVEL", startX + 240, y + 36, 17, LIME);
            }
        }
    }
    
    DrawTextShadowRaylib("W/S: Navigate Stats   A/D: Swap Runner   ENTER: Upgrade   ESC: Exit", 50, gHeight - 50, 19, Color{150, 160, 180, 255});
}

void SkylineGame::drawCharacterSelect2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 12, 18, 255});
    
    // Grid background
    for (int x = 0; x < gWidth; x += 50) DrawLine(x, 0, x, gHeight, Color{30, 40, 60, 100});
    for (int y = 0; y < gHeight; y += 50) DrawLine(0, y, gWidth, y, Color{30, 40, 60, 100});

    DrawTextShadowRaylib("CHARACTER DOSSIER & RESONANCE", 50, 40, 36, WHITE);
    
    int cardW = 540;
    int cardH = 500;
    int spacing = 60;
    int startX = (gWidth - (cardW * 2 + spacing)) / 2;
    int startY = 140;

    auto drawCharCard = [&](int index, const char* name, const char* role, const char* ability, const char* lore, int speed, int prec, int stam, int focus, Color theme) {
        int x = startX + index * (cardW + spacing);
        bool selected = (gGame.menuSelectedCharacter == index);
        
        Color bg = selected ? Color{25, 30, 45, 255} : Color{18, 20, 26, 255};
        Color border = selected ? theme : Color{50, 55, 70, 255};
        
        DrawRectangleRounded(Rectangle{(float)x, (float)startY, (float)cardW, (float)cardH}, 0.04f, 8, bg);
        DrawRectangleRoundedLines(Rectangle{(float)x, (float)startY, (float)cardW, (float)cardH}, 0.04f, 8, 3.0f, border);
        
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
            DrawTextShadowRaylib(">>> DEPLOY AS LEAD <<<", x + cardW/2 - 110, startY + cardH + 30, 22, GdiToRaylibColor(lerpColor(RGB(theme.r, theme.g, theme.b), RGB(255,255,255), pulse)));
        }
    };

    drawCharCard(0, "NAYA", "SPEED RUNNER", "Vault Boost", 
        "Born in the neon shadows of the Low Sector, Naya turned to rooftop racing to fund her family's escape. She views gravity as a suggestion rather than a law. Her momentum-based style is the core of the duet.", 
        95, 60, 70, 65, PINK);

    drawCharCard(1, "SOL", "PRECISION RUNNER", "Anchor Step", 
        "A disgraced urban engineer who discovered a passion for the edges of the sky. Sol uses his knowledge of structural geometry to find the most efficient paths. He provides the stability Naya needs.", 
        65, 90, 85, 95, SKYBLUE);

    DrawTextShadowRaylib("A/D or LEFT/RIGHT: Pick Lead    ENTER: Proceed to Level Select    ESC: Back", 50, gHeight - 50, 20, Color{150, 150, 160, 255});
}

void SkylineGame::drawCustomizationMenu2D() {
    Runner& r = gGame.naya;

    DrawRectangleRounded({40, 40, 500, 620}, 0.03f, 8, Color{28, 28, 35, 255});
    DrawRectangleRounded({600, 40, 640, 620}, 0.03f, 8, Color{22, 22, 28, 255});
    DrawRectangleRounded(Rectangle{40, 40, 500, 620}, 0.03f, 8, Color{28, 28, 35, 255});
    DrawRectangleRounded(Rectangle{600, 40, 640, 620}, 0.03f, 8, Color{22, 22, 28, 255});

    DrawTextShadowRaylib("NAYA CUSTOMIZATION", 70, 60, 34, WHITE);

    const char* labels[] = {"Body", "Hair Style", "Hair Color", "Outfit", "Suit Color"};
    const char* values[] = {BODY_NAMES[r.bodyType], HAIR_NAMES[r.hairStyle], COLOR_NAMES[r.hairColor], OUTFIT_NAMES[r.outfitStyle], COLOR_NAMES[r.outfitColor]};

    int baseY = 160;
    for (int i = 0; i < 5; i++) {
        int y = baseY + i * 90;
        bool selected = (i == gCustomize.selectedIndex);

        if (selected) {
            DrawRectangleRounded(Rectangle{55, (float)(y - 10), 460, 70}, 0.2f, 8, GdiToRaylibColor(shade(getPresetColor(r.outfitColor), 0.5f)));
        }

        DrawTextShadowRaylib(labels[i], 80, y, 26, selected ? WHITE : Color{150, 150, 150, 255});
        DrawTextShadowRaylib(values[i], 300, y, 26, selected ? YELLOW : Color{200, 200, 200, 255});

        if (i == 2 || i == 4) {
            COLORREF swatch = (i == 2) ? getPresetColor(r.hairColor) : getPresetColor(r.outfitColor);
            DrawCircle(460, y + 20, 14, GdiToRaylibColor(swatch));
        }
    }

    DrawTextShadowRaylib("W/S / UP/DOWN : Navigate", 80, 590, 20, Color{180, 180, 180, 255});
    DrawTextShadowRaylib("A/D / L/R : Change Option", 80, 620, 20, Color{180, 180, 180, 255});
    DrawTextShadowRaylib("ENTER/ESC : Save & Return", 80, 650, 20, WHITE);

    DrawTextShadowRaylib("LIVE PREVIEW", 840, 70, 30, WHITE);
}

void SkylineGame::drawLevelSelect2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{12, 14, 20, 255});
    
    // Grid Lines background
    for (int x = 0; x < gWidth; x += 40) {
        DrawLine(x, 0, x, gHeight, Color{25, 30, 45, 100});
    }
    for (int y = 0; y < gHeight; y += 40) {
        DrawLine(0, y, gWidth, y, Color{25, 30, 45, 100});
    }

    DrawTextShadowRaylib("SELECT MISSION", 50, 40, 38, WHITE);
    
    std::string s1_status = gGame.menuSelectedSeason == 0 ? "> S1: ROOFTOP RUNS <" : "  S1: ROOFTOP RUNS  ";
    std::string s2_status = isSeasonUnlocked(1) ? (gGame.menuSelectedSeason == 1 ? "> S2: PINNACLE SUMMIT <" : "  S2: PINNACLE SUMMIT  ") : "S2: [LOCKED]";
    std::string s3_status = isSeasonUnlocked(2) ? (gGame.menuSelectedSeason == 2 ? "> S3: INDUSTRIAL ECLIPSE <" : "  S3: INDUSTRIAL ECLIPSE  ") : "S3: [LOCKED]";
    
    DrawTextShadowRaylib(s1_status.c_str(), 50, 110, 18, (gGame.menuSelectedSeason == 0 ? SKYBLUE : GRAY));
    DrawTextShadowRaylib(s2_status.c_str(), 350, 110, 18, (gGame.menuSelectedSeason == 1 ? VIOLET : GRAY));
    DrawTextShadowRaylib(s3_status.c_str(), 650, 110, 18, (gGame.menuSelectedSeason == 2 ? GOLD : GRAY));
    
    DrawLine(50, 150, gWidth - 50, 150, Color{40, 50, 70, 255});
    
    int listX = 50;
    int listY = 170;
    int listW = 500;
    int itemH = 46;
    
    for (int i = 0; i < 10; ++i) {
        int y = listY + i * (itemH + 6);
        bool isSelected = (i == gGame.menuSelectedLevel);
        
        bool isUnlocked = isSeasonUnlocked(gGame.menuSelectedSeason);
        if (isUnlocked && i > 0) {
            isUnlocked = gGame.levelCompleted[gGame.menuSelectedSeason][i - 1];
        }
        
        bool isDone = gGame.levelCompleted[gGame.menuSelectedSeason][i];
        bool isTaskDone = gGame.taskCompleted[gGame.menuSelectedSeason][i];
        
        Color itemBg = isSelected ? Color{25, 35, 55, 255} : Color{18, 20, 26, 255};
        Color itemBorder = isSelected ? GdiToRaylibColor(LEVEL_DEFS[gGame.menuSelectedSeason][i].themeColor) : Color{35, 40, 50, 255};
        
        DrawRectangleRounded(Rectangle{(float)listX, (float)y, (float)listW, (float)itemH}, 0.2f, 8, itemBg);
        DrawRectangleRoundedLines(Rectangle{(float)listX, (float)y, (float)listW, (float)itemH}, 0.2f, 8, 2.0f, itemBorder);
        
        std::string lvlNum = (i < 9 ? "0" : "") + std::to_string(i + 1) + ". ";
        std::string lvlName = LEVEL_DEFS[gGame.menuSelectedSeason][i].name;
        
        Color textCol = isUnlocked ? (isSelected ? WHITE : Color{180, 200, 220, 255}) : Color{80, 90, 100, 255};
        DrawTextShadowRaylib((lvlNum + lvlName).c_str(), listX + 15, y + 10, 20, textCol);
        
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
    
    DrawRectangleRounded(Rectangle{(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 0.03f, 8, Color{20, 23, 30, 255});
    DrawRectangleRoundedLines(Rectangle{(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 0.03f, 8, 3.0f, GdiToRaylibColor(LEVEL_DEFS[gGame.menuSelectedSeason][gGame.menuSelectedLevel].themeColor));
    
    const LevelDef& selLvl = LEVEL_DEFS[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
    
    DrawTextShadowRaylib(selLvl.name.c_str(), cardX + 30, cardY + 30, 26, WHITE);
    
    char distText[64];
    sprintf(distText, "MISSION LENGTH: %.0f METERS", selLvl.finishX);
    DrawTextShadowRaylib(distText, cardX + 30, cardY + 80, 18, Color{180, 200, 220, 255});
    
    int boxY = cardY + 130;
    int boxH = 180;
    DrawRectangleRounded(Rectangle{(float)(cardX + 20), (float)boxY, (float)(cardW - 40), (float)boxH}, 0.06f, 8, Color{14, 16, 21, 255});
    DrawLine(cardX + 30, boxY + 35, cardX + cardW - 30, boxY + 35, Color{40, 50, 70, 255});
    
    DrawTextShadowRaylib("SYSTEM GOAL & OBJECTIVE", cardX + 40, boxY + 10, 18, GOLD);
    DrawTextShadowRaylib(selLvl.taskDesc.c_str(), cardX + 40, boxY + 55, 20, Color{240, 240, 255, 255});
    
    bool isSelLvlUnlocked = isSeasonUnlocked(gGame.menuSelectedSeason);
    if (isSelLvlUnlocked && gGame.menuSelectedLevel > 0) {
        isSelLvlUnlocked = gGame.levelCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel - 1];
    }
    
    if (!isSelLvlUnlocked || selLvl.name == "") {
        DrawTextShadowRaylib("MISSION STATUS: LOCKING ACTIVE", cardX + 40, boxY + 120, 18, RED);
    } else {
        bool isTaskDone = gGame.taskCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
        if (isTaskDone) {
            DrawTextShadowRaylib("OBJECTIVE STATUS: COMPLETED", cardX + 40, boxY + 120, 18, LIME);
        } else {
            DrawTextShadowRaylib("OBJECTIVE STATUS: PENDING", cardX + 40, boxY + 120, 18, GOLD);
        }
    }
    
    int launchY = cardY + 350;
    if (!isSelLvlUnlocked) {
        DrawTextShadowRaylib("🔒 MISSION ENVELOPE SECURED", cardX + 30, launchY, 22, Color{180, 80, 80, 255});
        DrawTextShadowRaylib("Complete all prior levels/tasks to authorize launch.", cardX + 30, launchY + 40, 18, Color{140, 140, 150, 255});
    } else {
        float pulse = std::sin(gGame.time * 6.0f) * 0.5f + 0.5f;
        Color launchCol = GdiToRaylibColor(lerpColor(RGB(255, 255, 0), RGB(255, 250, 180), pulse));
        DrawTextShadowRaylib("PRESS ENTER TO LAUNCH MISSION", cardX + 30, launchY, 22, launchCol);
        DrawTextShadowRaylib("Rooftops are clear for immediate deployment.", cardX + 30, launchY + 40, 18, Color{140, 180, 160, 255});
    }
    
    DrawTextShadowRaylib("W/S or UP/DOWN: Select Level   A/D or LEFT/RIGHT: Toggle Season   ESC: Back", 50, 660, 18, Color{150, 150, 160, 255});
}

void SkylineGame::drawSpeedLines2D(float flow) {
    if (flow < 1.2f) return;
    int count = (int)((flow - 1.0f) * 15.0f);
    for (int i = 0; i < count; i++) {
        int x = rand() % gWidth;
        int y = rand() % gHeight;
        int len = rand() % 60 + 30;
        DrawLine(x, y, x + len, y, Color{220, 240, 255, 120});
    }
}

// ============================================================================
// MAIN RENDER PASS

