#include "SkylineGame.h"

void SkylineGame::render() {
    float skyAngle = gGame.time * 0.05f;
    float sunY = std::cos(skyAngle);
    float sunX = std::sin(skyAngle);
    float dayFactor = clampf(sunY + 0.2f, 0.0f, 1.0f);
    float horizonGlow = std::pow(1.0f - std::abs(sunY), 4.0f);
    
    COLORREF dayTop = RGB(60, 140, 240); COLORREF dayBot = RGB(160, 210, 255);
    COLORREF nightTop = RGB(2, 2, 8); COLORREF nightBot = RGB(10, 10, 30);
    COLORREF glowBot = (sunX > 0) ? RGB(255, 100, 50) : RGB(255, 200, 150);
    COLORREF glowTop = (sunX > 0) ? RGB(60, 40, 100) : RGB(80, 100, 180);

    COLORREF curTop = lerpColor(nightTop, dayTop, dayFactor);
    COLORREF curBot = lerpColor(nightBot, dayBot, dayFactor);
    curTop = lerpColor(curTop, glowTop, horizonGlow);
    curBot = lerpColor(curBot, glowBot, horizonGlow);

    if (gLightningFlash > 0.01f) {
        float intensity = clampf(gLightningFlash / 0.38f, 0.0f, 1.0f);
        curTop = lerpColor(curTop, RGB(255, 255, 255), intensity);
        curBot = lerpColor(curBot, RGB(200, 220, 255), intensity);
    }

    Color skyTopColor = GdiToRaylibColor(curTop);
    Color skyBotColor = GdiToRaylibColor(curBot);

    // =====================================================
    // 3D VIEWPORT RENDERING (RENDER TO BUFFER)
    // =====================================================
    BeginTextureMode(gScreenTarget);
    ClearBackground(BLACK);

    // Draw sky gradient in background of the target texture
    DrawRectangleGradientV(0, 0, gWidth, gHeight, skyTopColor, skyBotColor);

    GameCamera gcam = makeCamera();
    static GameCamera lastCamera = gcam;
    float camLerp = (gGame.isFPSMode && gGame.phase == Phase::Running) ? 0.85f : 0.10f;
    gcam.position = lerpVec(lastCamera.position, gcam.position, camLerp);
    gcam.target = lerpVec(lastCamera.target, gcam.target, camLerp);
    gcam.focal = lerpf(lastCamera.focal, gcam.focal, camLerp);

    if (gGame.screenShake > 0.01f) {
        gcam.position.x += ((float)(rand() % 100) / 50.0f - 1.0f) * gGame.screenShake * 6.0f;
        gcam.position.y += ((float)(rand() % 100) / 50.0f - 1.0f) * gGame.screenShake * 6.0f;
    }
    lastCamera = gcam;

    Camera3D camera = { 0 };
    camera.position = Vector3{ gcam.position.x, gcam.position.y, gcam.position.z };
    camera.target = Vector3{ gcam.target.x, gcam.target.y, gcam.target.z };
    camera.up = Vector3{ gcam.up.x, gcam.up.y, gcam.up.z };
    camera.fovy = 2.0f * atanf((float)gHeight / (2.0f * gcam.focal)) * (180.0f / PI);
    camera.projection = CAMERA_PERSPECTIVE;

    BeginMode3D(camera);

    // Set shaders uniforms
    BeginShaderMode(gCelShader);
    Vector3 lightDir = { sunX, (sunY > 0 ? sunY : -sunY), -0.3f };
    lightDir = Vector3Normalize(lightDir); // Normalize light direction
    float beatIntensity = getBeatIntensity();
    Vector3 viewPos = { camera.position.x, camera.position.y, camera.position.z };
    float wetVal = (gGame.currentSeason == 1) ? gGame.weatherIntensity : 0.0f;

    SetShaderValue(gCelShader, GetShaderLocation(gCelShader, "lightDir"), &lightDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(gCelShader, GetShaderLocation(gCelShader, "viewPos"), &viewPos, SHADER_UNIFORM_VEC3);
    SetShaderValue(gCelShader, GetShaderLocation(gCelShader, "wetFactor"), &wetVal, SHADER_UNIFORM_FLOAT);

    // Render 3D backdrops (city skyline)
    SetShaderValue(gCelShader, gBuildingTextureTypeLoc, &gBackdrop[0].textureType, SHADER_UNIFORM_INT);
    for (const auto& b : gBackdrop) drawBuilding3D(b, true, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
    
    // Render 3D playfield buildings
    for (const auto& b : gBuildings) {
        SetShaderValue(gCelShader, gBuildingTextureTypeLoc, &b.textureType, SHADER_UNIFORM_INT);
        drawBuilding3D(b, false, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
    }

    // Render 3D obstacles & moving platforms
    for (const auto& obs : gObstacles) drawObstacle3D(obs, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
    for (const auto& p : gMovingPlatforms) drawMovingPlatform3D(p, skyBotColor, dayFactor, beatIntensity, sunX, sunY);

    // Render rooftop details
    for (const auto& detail : gRooftopDetails) drawRooftopDetail3D(detail, skyBotColor);

    // Render bird flocks
    for (const auto& bird : gBirds) drawBird3D(bird, skyBotColor);
    
    // Render trees
    for (const auto& t : gTrees) drawTree3D(t, skyBotColor);

    // Render dragons & security drones
    for (const auto& dragon : gDragons) drawDragon3D(dragon, skyBotColor);
    for (const auto& drone : gDrones) drawDrone3D(drone, skyBotColor);

    // Render flying cars & jets
    for (const auto& car : gFlyingCars) drawFlyingCar3D(car, skyBotColor);
    for (const auto& plane : gPlanes) drawPlane3D(plane, skyBotColor);

    // Render Puddles (Hydroplaning zones)
    for (const auto& p : gPuddles) {
        float dist = Vector3Distance(toRaylib(gCamPos), toRaylib(p.position));
        Color pCol = GdiToRaylibColor(applyFog(rgb(25, 75, 140), dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
        DrawCircle3D(toRaylib(p.position), p.radius, Vector3{1,0,0}, 90.0f, Fade(pCol, 0.65f));
    }

    // Citizens
    for (const auto& c : gCitizens) drawCitizen3D(c, skyBotColor);

    // Hack Terminals
    for (const auto& ht : gHackTerminals) drawHackTerminal3D(ht, skyBotColor);

    // Collectibles & powerups
    for (const auto& p : gPowerUps) drawPowerUp3D(p, skyBotColor);
    for (const auto& ed : gEnergyDrinks) drawEnergyDrink3D(ed, skyBotColor);
    for (const auto& t : gTokens) {
        if (!t.collected) {
            float spinAngle = gGame.time * 3.0f;
            Vector3 pos = Vector3{t.position.x, t.position.y + 0.2f * std::sin(gGame.time * 5.0f), t.position.z};
            float dist = Vector3Distance(toRaylib(gCamPos), pos);
            Color tokenCol = GdiToRaylibColor(applyFog(RGB(255, 215, 0), dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
            
            rlPushMatrix();
            rlTranslatef(pos.x, pos.y, pos.z);
            rlRotatef(spinAngle * (180.0f / PI), 0, 1, 0);
            DrawCylinder(Vector3{0, 0, 0}, 0.35f, 0.35f, 0.1f, 16, tokenCol);
            rlPopMatrix();
        }
    }

    // Render general spark particles
    for (const auto& p : gParticles) {
        float dist = Vector3Distance(toRaylib(gCamPos), Vector3{p.position.x, p.position.y, p.position.z});
        Color partCol = GdiToRaylibColor(applyFog(p.color, dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
        DrawSphere(Vector3{p.position.x, p.position.y, p.position.z}, 0.15f * p.life, partCol);
    }

    // Render atmospheric particles (Cherry blossoms & gold dust)
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    updateAndRenderAtmosphericParticles(GetFrameTime(), Vector3{lead.position.x, lead.position.y, lead.position.z}, skyBotColor);

    // Draw Runners
    if (gGame.isFPSMode && gGame.phase == Phase::Running) {
        // Skip lead in FPS to prevent face clipping, only draw follower
        Runner& follower = (gGame.lead == 0) ? gGame.sol : gGame.naya;
        drawRunner3D(follower, skyBotColor, sunX, sunY, dayFactor);
    } else {
        if (gGame.naya.position.x < gGame.sol.position.x) {
            drawRunner3D(gGame.naya, skyBotColor, sunX, sunY, dayFactor);
            drawRunner3D(gGame.sol, skyBotColor, sunX, sunY, dayFactor);
        } else {
            drawRunner3D(gGame.sol, skyBotColor, sunX, sunY, dayFactor);
            drawRunner3D(gGame.naya, skyBotColor, sunX, sunY, dayFactor);
        }
    }
    if (gGame.phase == Phase::Running) {
        drawGhostRunner3D(gGame.lead == 0 ? gGame.naya : gGame.sol, skyBotColor, sunX, sunY, dayFactor);
    }

    // Render Flying Kite Guide
    drawKite3D();

    drawPlayfieldGuides3D();
    
     if (gGame.phase == Phase::Ready) {
        float pulse = std::sin(gGame.time * 4.0f) * 0.5f + 0.5f;
        DrawCircle3D(toRaylib(gGame.naya.position), 2.5f, Vector3{1,0,0}, 90.0f, Fade(PINK, 0.4f * pulse));
        DrawCircle3D(toRaylib(gGame.sol.position), 2.5f, Vector3{1,0,0}, 90.0f, Fade(SKYBLUE, 0.4f * pulse));
        DrawCircle3D(toRaylib(gGame.naya.position), 2.8f, Vector3{1,0,0}, 90.0f, Fade(WHITE, 0.2f * pulse));
        DrawCircle3D(toRaylib(gGame.sol.position), 2.8f, Vector3{1,0,0}, 90.0f, Fade(WHITE, 0.2f * pulse));
    }
    // Draw Tether
    COLORREF tetherGdi = isBeatTick() ? RGB(255,255,255) : RGB(0, 255, 255);
    drawSyncTether3D(GdiToRaylibColor(tetherGdi));

    // Render Lightning Bolt Weather Effect
    if (gLightningFlash > 0.25f) {
        Vec3 lp = gLightningPos;
        Color lCol = GdiToRaylibColor(applyFog(RGB(220, 245, 255), 10.0f, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
        for (int i = 0; i < 7; i++) {
            Vec3 next = {lp.x + (rand() % 12 - 6) * 0.4f, lp.y - 7.5f, lp.z + (rand() % 12 - 6) * 0.4f};
            DrawLine3D(Vector3{lp.x, lp.y, lp.z}, Vector3{next.x, next.y, next.z}, lCol);
            DrawLine3D(Vector3{lp.x, lp.y, lp.z}, Vector3{next.x, next.y, next.z}, WHITE);
            lp = next;
        }
    }

    // Render Rain drops
    Color rainCol = GdiToRaylibColor(applyFog(RGB(130, 150, 200), 50.0f, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
    for (const auto& drop : gRainDrops) {
        DrawLine3D(Vector3{drop.position.x, drop.position.y, drop.position.z}, 
                   Vector3{drop.position.x, drop.position.y - drop.length, drop.position.z}, rainCol);
    }

    EndShaderMode(); // End Cel Shader

    EndMode3D();
    EndTextureMode();

    // =====================================================
    // POST-PROCESSING SCREEN RENDERING & 2D HUD
    // =====================================================
    BeginDrawing();
    ClearBackground(BLACK);

    // Apply screen space bloom / vignette shader
    BeginShaderMode(gBloomShader);
    float bIntensity = 1.35f;
    float timeVal = (float)GetTime();
    float heatVal = (gGame.currentSeason == 0) ? 0.5f : 0.0f;

    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "bloomIntensity"), &bIntensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "time"), &timeVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "heatHaze"), &heatVal, SHADER_UNIFORM_FLOAT);
    DrawTextureRec(gScreenTarget.texture, Rectangle{0, 0, (float)gWidth, -(float)gHeight}, Vector2{0, 0}, WHITE);
    EndShaderMode();

    if (gGame.phase == Phase::SkillTree) {
        drawSkillTree2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::CharacterSelect) {
        drawCharacterSelect2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::LevelSelect) {
        drawLevelSelect2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::Customization) {
        drawCustomizationMenu2D();
        
        // Draw 3D Rotating Preview on the right panel
        Camera3D previewCam = { 0 };
        previewCam.position = Vector3{ 0.0f, 1.2f, 3.2f };
        previewCam.target = Vector3{ 0.0f, 0.9f, 0.0f };
        previewCam.up = Vector3{ 0.0f, 1.0f, 0.0f };
        previewCam.fovy = 38.0f;
        previewCam.projection = CAMERA_PERSPECTIVE;
        
        // Define scissor box for rendering inside the right panel
        BeginMode3D(previewCam);
        rlPushMatrix();
        rlRotatef(gGame.naya.previewRotation * (180.0f / PI), 0, 1, 0);
        
        // Render 3D preview runner at (0, 0, 0)
        Runner dummy = gGame.naya;
        dummy.position = {0,0,0};
        drawRunner3D(dummy, GdiToRaylibColor(RGB(22, 22, 28)), 0.0f, 1.0f, 0.5f);
        
        rlPopMatrix();
        EndMode3D();
        
        EndDrawing();
        return;
    }

    drawSpeedLines2D(gGame.flow);

    // FPS Toggle Button (Top Right HUD)
    Rectangle fpsBtn = { (float)gWidth - 360, 20, 60, 45 };
    Vector2 mousePos = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mousePos, fpsBtn)) {
        gGame.isFPSMode = !gGame.isFPSMode;
        gGame.message = gGame.isFPSMode ? "ENGAGING NEURAL VIEW" : "TACTICAL SENSORS RESTORED";
        gGame.messageTimer = 1.2f;
    }
    DrawRectangleRounded(fpsBtn, 0.15f, 6, gGame.isFPSMode ? GOLD : Color{45, 55, 75, 200});
    DrawRectangleRoundedLines(fpsBtn, 0.15f, 6, 2.0f, WHITE);
    DrawText("VIEW", (int)fpsBtn.x + 12, (int)fpsBtn.y + 15, 14, WHITE);

    drawMinimap2D(gWidth - 220, 20, 200, 80);
    drawWindIndicator2D(gWidth - 280, 50);

    // 2D Gameplay HUD overlays
    if (gGame.phase == Phase::Running || gGame.phase == Phase::Paused) {
        int panelW = 280;
        int panelH = gGame.openWorldMode ? 210 : 180;
        DrawRectangle(12, 12, panelW, panelH, Color{8, 12, 22, 200});
        DrawRectangleLines(12, 12, panelW, panelH, Color{40, 50, 70, 255});
        
        char syncText[32];
        sprintf(syncText, "SYNC: %.0f%%", gGame.sync);
        DrawTextShadowRaylib(syncText, 24, 22, 20, Color{180, 240, 255, 255});
        drawStatusBarRaylib(24, 44, 256, 14, gGame.sync, Color{70, 180, 255, 255});
        
        if (gGame.flow > 1.05f) {
            sprintf(syncText, "FLOW: x%.1f", gGame.flow);
            DrawTextShadowRaylib(syncText, 24, 62, 20, Color{255, 255, 100, 255});
        }
        
        int hudY = 86;
        std::string leadText = "Lead: " + (gGame.lead == 0 ? gGame.naya.name : gGame.sol.name);
        DrawTextShadowRaylib(leadText.c_str(), 24, hudY, 18, Color{220, 220, 255, 255}); hudY += 22;
        
        sprintf(syncText, "Score: %d", gScore);
        DrawTextShadowRaylib(syncText, 24, hudY, 18, Color{240, 240, 180, 255}); hudY += 22;
        
        if (gGame.openWorldMode) {
            DrawText("WANTED", 24, hudY, 14, GRAY);
            for (int i = 0; i < 5; i++) {
                Color starCol = (i < gGame.wantedLevel) ? RED : Color{40, 40, 55, 200};
                DrawRectangle(85 + i * 18, hudY + 2, 14, 10, starCol);
                DrawRectangleLines(85 + i * 18, hudY + 2, 14, 10, Color{80, 80, 100, 255});
            }
            hudY += 22;
        }

        DrawTextShadowRaylib(gGame.naya.name.c_str(), 24, hudY, 18, Color{255, 180, 180, 255});
        drawStatusBarRaylib(24, hudY + 18, 256, 12, gGame.naya.stamina, Color{255, 120, 120, 255}); hudY += 36;
        
        char hrText[32];
        sprintf(hrText, "HEART: %.0f BPM", gGame.naya.heartRate);
        DrawTextShadowRaylib(hrText, 24, hudY - 50, 14, (gGame.naya.heartRate > 140) ? RED : WHITE);

        DrawTextShadowRaylib(gGame.sol.name.c_str(), 24, hudY, 18, Color{140, 220, 255, 255});
        drawStatusBarRaylib(24, hudY + 18, 256, 12, gGame.sol.stamina, Color{100, 190, 255, 255});

        if (!gGame.message.empty() && gGame.messageTimer > 0.0f) {
            int messageWidth = MeasureText(gGame.message.c_str(), 24);
            DrawTextShadowRaylib(gGame.message.c_str(), gWidth / 2 - messageWidth / 2, 18, 24, Color{255, 255, 220, 255});
        }

        // Dialogue Chemistry Chat Bubble
        if (gGame.chemistryChat.timer > 0.0f) {
            int chatX = gWidth - 350;
            int chatY = gHeight - 100;
            DrawTextShadowRaylib(gGame.chemistryChat.text.c_str(), chatX, chatY, 20, GdiToRaylibColor(gGame.chemistryChat.color));
            DrawRectangle(chatX, chatY + 22, (int)(300 * (gGame.chemistryChat.timer / 2.5f)), 2, GdiToRaylibColor(gGame.chemistryChat.color));
        }
    }
    
    if (gGame.phase == Phase::Ready) {
        DrawRectangle(0, 0, gWidth, gHeight, Color{10, 10, 15, 180}); // Darken
        int titleW = MeasureText("SKYLINE DUET 3D", 50);
        DrawTextShadowRaylib("SKYLINE DUET 3D", gWidth / 2 - titleW / 2, gHeight / 2 - 100, 50, WHITE);
        
        int mW = MeasureText("PRESS ENTER FOR MISSION SELECT", 24);
        DrawTextShadowRaylib("PRESS ENTER FOR MISSION SELECT", gWidth / 2 - mW / 2, gHeight / 2, 24, GdiToRaylibColor(RGB(255, 255, 0)));
        
        int cW = MeasureText("PRESS C TO CUSTOMIZE NAYA", 20);
        DrawTextShadowRaylib("PRESS C TO CUSTOMIZE NAYA", gWidth / 2 - cW / 2, gHeight / 2 + 50, 20, Color{150, 150, 150, 255});

        int kW = MeasureText("PRESS K FOR SKILL TREE", 20);
        DrawTextShadowRaylib("PRESS K FOR SKILL TREE", gWidth / 2 - kW / 2, gHeight / 2 + 80, 20, Color{150, 150, 150, 255});
    }
    if (gGame.phase == Phase::Won) {
        DrawRectangle(0, 0, gWidth, gHeight, Color{10, 10, 15, 180});
        int titleW = MeasureText("ROOFTOP FINISH", 50);
        DrawTextShadowRaylib("ROOFTOP FINISH", gWidth / 2 - titleW / 2, gHeight / 2 - 100, 50, WHITE);
        
        int mW = MeasureText("PRESS ENTER FOR MISSION SELECT", 24);
        DrawTextShadowRaylib("PRESS ENTER FOR MISSION SELECT", gWidth / 2 - mW / 2, gHeight / 2, 24, GdiToRaylibColor(RGB(255, 255, 0)));
    }

    EndDrawing();
}

// ============================================================================

