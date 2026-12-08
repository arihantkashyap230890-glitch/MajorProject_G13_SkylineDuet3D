#include "SkylineGame.h"

SkylineGame::SkylineGame() {
    gVoice.SetDialogueSink([this](const std::string& text, COLORREF color) {
        triggerChemistryDialogue(text, color);
    });
}

void SkylineGame::Run() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Skyline Duet 3D");
    SetTargetFPS(60);

    gCelShader = LoadShaderFromMemory(celVertexShader, celFragmentShader);
    gBloomShader = LoadShaderFromMemory(nullptr, bloomFragmentShader);
    gScreenTarget = LoadRenderTexture(1280, 720);
    gBuildingTextureTypeLoc = GetShaderLocation(gCelShader, "buildingTextureType");

    initAtmosphericParticles();
    gVoice.Init();
    resetGame();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.033f) dt = 0.033f;

        updateGame(dt);
        render();
    }

    UnloadShader(gCelShader);
    UnloadShader(gBloomShader);
    UnloadRenderTexture(gScreenTarget);
    gVoice.Shutdown();
    CloseWindow();
}

    if (t > 1.0f) t = 1.0f;
    t = 1.0f - powf(1.0f - t, 1.5f);
    return lerpColor(color, skyHorizon, t);
}

COLORREF SkylineGame::getPresetColor(int preset) {
    switch (preset) {
        case COLOR_CRIMSON: return rgb(220, 50, 70);
        case COLOR_MINT:    return rgb(80, 255, 190);
        case COLOR_VIOLET:  return rgb(180, 100, 255);
        case COLOR_GOLD:    return rgb(255, 210, 60);
        case COLOR_NEON:    return rgb(60, 240, 255);
        case COLOR_BLACK:   return rgb(40, 40, 50);
    }
    return RGB(255, 255, 255);
}


// ============================================================================
// WEATHER AND ATMOSPHERIC PARTICLES

void SkylineGame::initAtmosphericParticles() {
    for (int i = 0; i < MAX_ATMOSPHERIC_PARTICLES; i++) {
        gAtmosphericParticles[i].position = {
            (float)(rand() % 80 - 40),
            (float)(rand() % 40 + 2),
            (float)(rand() % 30 - 15)
        };
        gAtmosphericParticles[i].velocity = {
            -3.0f - (float)(rand() % 20) * 0.1f,
            -0.5f - (float)(rand() % 10) * 0.05f,
            (float)(rand() % 20 - 10) * 0.05f
        };
        gAtmosphericParticles[i].color = (rand() % 2 == 0) ? MAGENTA : GOLD;
        gAtmosphericParticles[i].size = 0.04f + (float)(rand() % 4) * 0.02f;
        gAtmosphericParticles[i].life = (float)(rand() % 100) * 0.01f;
    }
}

void SkylineGame::updateAndRenderAtmosphericParticles(float dt, Vector3 center, Color skyColor) {
    for (int i = 0; i < MAX_ATMOSPHERIC_PARTICLES; i++) {
        gAtmosphericParticles[i].position.x += gAtmosphericParticles[i].velocity.x * dt;
        gAtmosphericParticles[i].position.y += gAtmosphericParticles[i].velocity.y * dt;
        gAtmosphericParticles[i].position.z += gAtmosphericParticles[i].velocity.z * dt;
        
        gAtmosphericParticles[i].position.z += std::sin(gGame.time * 2.0f + i) * 0.02f;
        
        if (gAtmosphericParticles[i].position.y < -10.0f || gAtmosphericParticles[i].position.x < center.x - 20.0f) {
            gAtmosphericParticles[i].position.x = center.x + 50.0f + (float)(rand() % 30);
            gAtmosphericParticles[i].position.y = center.y + 10.0f + (float)(rand() % 15);
            gAtmosphericParticles[i].position.z = center.z + (float)(rand() % 30 - 15);
            gAtmosphericParticles[i].life = 1.0f;
        }
        
        // Dynamic fog for particles
        float dist = Vector3Distance(center, gAtmosphericParticles[i].position);
        COLORREF foggedCol = applyFog(RGB(gAtmosphericParticles[i].color.r, gAtmosphericParticles[i].color.g, gAtmosphericParticles[i].color.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
        
        DrawSphere(gAtmosphericParticles[i].position, gAtmosphericParticles[i].size, GdiToRaylibColor(foggedCol));
    }
}

// ============================================================================
