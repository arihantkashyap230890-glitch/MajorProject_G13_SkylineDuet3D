#ifndef SKYLINE_BUILD_VERSION
#define SKYLINE_BUILD_VERSION "development"
#endif
#ifndef SKYLINE_PROFILE_SCHEMA_VERSION
#define SKYLINE_PROFILE_SCHEMA_VERSION 4
#endif
#define SKYLINE_STRINGIFY_INNER(value) #value
#define SKYLINE_STRINGIFY(value) SKYLINE_STRINGIFY_INNER(value)

#include "game/SkylineRuntime.h"
#include "game/MovementControls.h"
#include "game/WorldInteraction.h"
#include "core/Platform.h"
#include "persistence/PlayerDatabase.h"

#include <cstring>

#include "game/runtime/01_TypesStateGlobals.inc"
#include "game/runtime/02_Atmosphere.inc"
#include "game/runtime/03_LevelContent.inc"
#include "game/runtime/04_Shaders.inc"
#include "game/runtime/05_Camera.inc"
#include "game/runtime/06_GameLogicPhysics.inc"
#include "game/runtime/07_KiteGuide.inc"
#include "game/runtime/15_StoryCinematics.inc"
#include "game/runtime/13_CharacterRender.inc"
#include "game/runtime/17_RiggedCharacterAssets.inc"
#include "game/runtime/18_WorldSimulation.inc"
#include "game/runtime/14_EnvironmentVisuals.inc"
#include "game/runtime/08_ProgressionWorld.inc"
#include "game/runtime/09_GameplayUpdates.inc"
#include "game/runtime/10_Rendering3D.inc"
#include "game/runtime/11_HudMenus.inc"
#include "game/runtime/16_PlayerProfiles.inc"
#include "game/runtime/12_RenderPass.inc"

int RunSkylineDuetGame() {
    char launchWorkingDirectory[MAX_PATH] = {};
    char executablePath[MAX_PATH] = {};
    GetCurrentDirectoryA(MAX_PATH, launchWorkingDirectory);
    const DWORD executableLength = GetModuleFileNameA(nullptr, executablePath, MAX_PATH);
    if (executableLength >= MAX_PATH) executablePath[MAX_PATH - 1] = '\0';
    initializeRuntimePaths();

    LogStartup("\n╔═══════════════════════════════════════════════════════╗\n");
    LogStartup("║       SKYLINE DUET 3D - GAME STARTUP SEQUENCE       ║\n");
    LogStartup("╚═══════════════════════════════════════════════════════╝\n\n");
    LogStartup("[Startup] Version: %s\n", SKYLINE_BUILD_VERSION);
    LogStartup("[Startup] Profile schema build tag: schema-" SKYLINE_STRINGIFY(SKYLINE_PROFILE_SCHEMA_VERSION) "\n");
    LogStartup("[Startup] Executable path: %s\n", executablePath[0] ? executablePath : "unavailable");
    LogStartup("[Startup] Launch working directory: %s\n",
               launchWorkingDirectory[0] ? launchWorkingDirectory : "unavailable");
    char effectiveWorkingDirectory[MAX_PATH] = {};
    GetCurrentDirectoryA(MAX_PATH, effectiveWorkingDirectory);
    LogStartup("[Startup] Effective working directory: %s\n",
               effectiveWorkingDirectory[0] ? effectiveWorkingDirectory : "unavailable");
    LogStartup("[Startup] Runtime root: %s\n", gRuntimeRoot.empty() ? "unavailable" : gRuntimeRoot.c_str());
    LogStartup("[Startup] Writable data root: %s\n", gWritableDataRoot.empty() ? "unavailable" : gWritableDataRoot.c_str());
    
    LogStartup("[Startup] Stage 1: Configuring graphics flags...\n");
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    LogStartup("[Startup] ✓ MSAA 4X hint set\n\n");
    
    LogStartup("[Startup] Stage 2: Initializing window (1280x720)...\n");
    InitWindow(1280, 720, "Skyline Duet 3D");
    if (!IsWindowReady()) {
        LogFatal("Window initialization failed; game startup aborted safely.\n");
        if (g_LogFile) {
            fclose(g_LogFile);
            g_LogFile = nullptr;
        }
        return 1;
    }
    // Escape is used by the menus for back/save-and-return; keep Raylib's
    // default exit binding from closing the application before those handlers run.
    SetExitKey(KEY_NULL);
    LogStartup("[Startup] ✓ Window initialized\n\n");
    
    LogStartup("[Startup] Stage 3: Setting target FPS to 60...\n");
    SetTargetFPS(60);
    LogStartup("[Startup] ✓ Target FPS set\n\n");

    LogStartup("[Startup] Stage 4: Loading resource pack...\n");
    verifyAndLoadGraphicsPack();
    LogStartup("[Startup] Stage 4 complete\n\n");
    
    LogStartup("[Startup] Stage 5: Compiling shaders...\n");
    gCelShader = LoadShaderFromMemory(celVertexShader, celFragmentShader);
    LogStartup("[Startup] ✓ Cel shader compiled\n");
    gCharacterShader = LoadShaderFromMemory(characterVertexShader, characterFragmentShader);
    LogStartup("[Startup] ✓ Character shader compiled\n");
    gBloomShader = LoadShaderFromMemory(nullptr, bloomFragmentShader);
    LogStartup("[Startup] ✓ Bloom shader compiled\n\n");
    
    LogStartup("[Startup] Stage 6: Initializing render targets...\n");
    if (gResourcePack.connected) {
        gScreenTarget = LoadRenderTexture(gRenderWidth, gRenderHeight);
        LogStartup("[Startup] ✓ HD render target created (%dx%d) - Resource pack connected\n", gRenderWidth, gRenderHeight);
    } else {
        gScreenTarget = LoadRenderTexture(gRenderWidth, gRenderHeight);
        LogStartup("[Startup] ✓ Standard render target created (1280x720) - Resource pack NOT connected\n");
    }
    LogStartup("\n");
    
    LogStartup("[Startup] Stage 7: Initializing shader uniforms...\n");
    gBuildingTextureTypeLoc = GetShaderLocation(gCelShader, "buildingTextureType");
    gRooftopDetailMapLoc = GetShaderLocation(gCelShader, "rooftopDetailMap");
    gRooftopDetailEnabledLoc = GetShaderLocation(gCelShader, "rooftopDetailEnabled");
    gRooftopAlbedoMapLoc = GetShaderLocation(gCelShader, "rooftopAlbedoMap");
    gRooftopAlbedoEnabledLoc = GetShaderLocation(gCelShader, "rooftopAlbedoEnabled");
    gCelShaderQualityLoc = GetShaderLocation(gCelShader, "packShaderQuality");
    gCharacterShaderQualityLoc = GetShaderLocation(gCharacterShader, "packShaderQuality");
    if (gCelShaderQualityLoc >= 0) SetShaderValue(gCelShader, gCelShaderQualityLoc, &gResourcePack.shaderQuality, SHADER_UNIFORM_INT);
    if (gCharacterShaderQualityLoc >= 0) SetShaderValue(gCharacterShader, gCharacterShaderQualityLoc, &gResourcePack.shaderQuality, SHADER_UNIFORM_INT);
    if (gRooftopDetailTextureLoaded && gRooftopDetailMapLoc >= 0) {
        SetShaderValueTexture(gCelShader, gRooftopDetailMapLoc, gRooftopDetailTexture);
        LogStartup("[Startup] ✓ Tiled rooftop material map bound\n");
    }
    if (gRooftopAlbedoTextureLoaded && gRooftopAlbedoMapLoc >= 0) {
        SetShaderValueTexture(gCelShader, gRooftopAlbedoMapLoc, gRooftopAlbedoTexture);
        LogStartup("[Startup] ✓ Tiled rooftop concrete albedo bound\n");
    }
    gCelShaderTimeLoc = GetShaderLocation(gCelShader, "time");
    gCelShaderStyleLoc = GetShaderLocation(gCelShader, "visualStyle");
    gCelShaderExposureLoc = GetShaderLocation(gCelShader, "packExposure");
    gCelShaderAoLoc = GetShaderLocation(gCelShader, "packAmbientOcclusion");
    gCelShaderReflectionLoc = GetShaderLocation(gCelShader, "packReflectionStrength");
    gCelShaderFogDensityLoc = GetShaderLocation(gCelShader, "packFogDensity");
    LogStartup("[Startup] ✓ Building texture, quality, and visual style uniforms located\n");
    initCharacterShaderLocs();
    LogStartup("[Startup] ✓ Character shader uniforms initialized\n\n");
    loadRiggedCharacterAssets();

    LogStartup("[Startup] Stage 8: Initializing game systems...\n");
    initAtmosphericParticles();
    LogStartup("[Startup] ✓ Atmospheric particles initialized\n");
    initStoryContent();
    LogStartup("[Startup] ✓ Story content initialized\n");
    gVoice.Init();
    gVoice.RegisterContextualDialogueAssets();
    writeStoryVoiceValidationReport();
    LogStartup("[Startup] ✓ Voice system initialized\n");
    resetGame();
    if (initializePlayerDatabase()) {
        LogStartup("[ProfileDB] Local AppData profile database is ready (schema %d).\n",
                   gPlayerDatabase.SchemaVersion());
    } else {
        LogError("[ProfileDB] Profile selection is blocked until the database is repaired: %s\n",
                 gPlayerDatabaseError.c_str());
    }
    beginPlayerProfileSelection(false);
    loadRuntimeConfig();
    LogStartup("[Startup] ✓ Game state reset\n\n");
    
    LogStartup("╔═══════════════════════════════════════════════════════╗\n");
    LogStartup("║            STARTUP COMPLETE - ENTERING LOOP          ║\n");
    LogStartup("║  Resource Pack Connected: %s                       ║\n", gResourcePack.connected ? "YES" : "NO");
    LogStartup("║  Max Particles: %d                                 ║\n", gMaxAtmosphericParticles);
    LogStartup("║  Render Target: %dx%d                              ║\n", (int)gScreenTarget.texture.width, (int)gScreenTarget.texture.height);
    LogStartup("╚═══════════════════════════════════════════════════════╝\n\n");

    gPerformanceFrameTimes.reserve(1200);
    while (!WindowShouldClose()) {
        float measuredFrameTime = GetFrameTime();
        if (std::isfinite(measuredFrameTime) && measuredFrameTime > 0.0f && measuredFrameTime < 5.0f) {
            gPerformanceFrameTimes.push_back(measuredFrameTime);
            gPerformanceWindowSeconds += measuredFrameTime;
            if (gPerformanceWindowSeconds >= 10.0 && gPerformanceFrameTimes.size() >= 60) {
                std::vector<float> orderedFrameTimes = gPerformanceFrameTimes;
                std::sort(orderedFrameTimes.begin(), orderedFrameTimes.end());
                size_t p95Index = (size_t)std::floor((orderedFrameTimes.size() - 1) * 0.95);
                size_t p99Index = (size_t)std::floor((orderedFrameTimes.size() - 1) * 0.99);
                float p95FrameTime = orderedFrameTimes[p95Index];
                float p99FrameTime = orderedFrameTimes[p99Index];
                size_t framesWithin60FpsBudget = 0;
                for (float frameTime : orderedFrameTimes) {
                    if (frameTime <= (1.0f / 60.0f)) ++framesWithin60FpsBudget;
                }
                float framesWithin60FpsBudgetPercent = 100.0f * (float)framesWithin60FpsBudget / (float)orderedFrameTimes.size();
                float averageFps = (float)(gPerformanceFrameTimes.size() / gPerformanceWindowSeconds);
                float onePercentLowFps = 1.0f / std::max(p99FrameTime, 0.0001f);
                LogStartup("[Perf] window=%.1fs preset=%s frames=%u avg=%.1f_fps low1=%.1f_fps avgFrame=%.2f_ms p95=%.2f_ms p99=%.2f_ms budget60=%.1f%% update=%.2f_ms render=%.2f_ms setup=%.2f_ms skyline=%.2f_ms clouds=%.2f_ms buildings=%.2f_ms entities=%.2f_ms characters=%.2f_ms post=%.2f_ms\n",
                    gPerformanceWindowSeconds, gResourcePack.qualityPreset.c_str(), (unsigned)gPerformanceFrameTimes.size(),
                    averageFps, onePercentLowFps, (gPerformanceWindowSeconds * 1000.0) / gPerformanceFrameTimes.size(),
                    p95FrameTime * 1000.0f, p99FrameTime * 1000.0f, framesWithin60FpsBudgetPercent,
                    gPerformanceUpdateSeconds * 1000.0 / gPerformanceFrameTimes.size(), gPerformanceRenderSeconds * 1000.0 / gPerformanceFrameTimes.size(),
                    gPerformanceSceneSetupSeconds * 1000.0 / gPerformanceFrameTimes.size(), gPerformanceSkylineSeconds * 1000.0 / gPerformanceFrameTimes.size(),
                    gPerformanceCloudSeconds * 1000.0 / gPerformanceFrameTimes.size(), gPerformanceBuildingSeconds * 1000.0 / gPerformanceFrameTimes.size(),
                    gPerformanceEntitySeconds * 1000.0 / gPerformanceFrameTimes.size(), gPerformanceCharacterSeconds * 1000.0 / gPerformanceFrameTimes.size(),
                    gPerformancePostSeconds * 1000.0 / gPerformanceFrameTimes.size());
                gPerformanceFrameTimes.clear();
                gPerformanceWindowSeconds = 0.0;
                gPerformanceUpdateSeconds = 0.0;
                gPerformanceRenderSeconds = 0.0;
                gPerformanceSceneSetupSeconds = 0.0;
                gPerformanceSkylineSeconds = 0.0;
                gPerformanceCloudSeconds = 0.0;
                gPerformanceBuildingSeconds = 0.0;
                gPerformanceEntitySeconds = 0.0;
                gPerformanceCharacterSeconds = 0.0;
                gPerformancePostSeconds = 0.0;
            }
        }
        float dt = measuredFrameTime;
        if (!std::isfinite(dt) || dt < 0.0f) dt = 0.0f;
        // Keep simulation time aligned with slow frames without allowing an
        // unbounded physics step after a stall. Movement uses swept collision
        // and landing checks, so a bounded 100 ms step remains detectable.
        if (dt > 0.10f) dt = 0.10f;
        gSafeFrameDeltaTime = dt;

        double updateStarted = GetTime();
        updateGame(dt);
        gPerformanceUpdateSeconds += std::max(0.0, GetTime() - updateStarted);
        double renderStarted = GetTime();
        render();
        gPerformanceRenderSeconds += std::max(0.0, GetTime() - renderStarted);
    }

    LogStartup("\n[Shutdown] Cleaning up resources...\n");
    shutdownWorldSimulation();
    if (gRooftopDetailTextureLoaded) {
        UnloadTexture(gRooftopDetailTexture);
        LogStartup("[Shutdown] ✓ Rooftop detail texture unloaded\n");
    }
    if (gRooftopAlbedoTextureLoaded) {
        UnloadTexture(gRooftopAlbedoTexture);
        LogStartup("[Shutdown] ✓ Rooftop albedo texture unloaded\n");
    }
    unloadRiggedCharacterAssets();
    UnloadShader(gCelShader);
    LogStartup("[Shutdown] ✓ Cel shader unloaded\n");
    UnloadShader(gCharacterShader);
    LogStartup("[Shutdown] ✓ Character shader unloaded\n");
    UnloadShader(gBloomShader);
    LogStartup("[Shutdown] ✓ Bloom shader unloaded\n");
    UnloadRenderTexture(gScreenTarget);
    LogStartup("[Shutdown] ✓ Render target unloaded\n");
    gVoice.Shutdown();
    LogStartup("[Shutdown] ✓ Voice system shutdown\n");
    gPlayerDatabase.Close();
    LogStartup("[Shutdown] ✓ Player database closed\n");
    CloseWindow();
    LogStartup("[Shutdown] ✓ Window closed\n");
    LogStartup("[Shutdown] Goodbye!\n\n");
    
    if (g_LogFile) {
        fclose(g_LogFile);
        g_LogFile = nullptr;
    }

    return 0;
}
