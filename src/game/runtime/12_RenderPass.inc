// MAIN RENDER PASS
// ============================================================================
struct CameraCullFrustum {
    Vector3 origin;
    Vector3 forward;
    Vector3 right;
    Vector3 up;
    float tanHalfVertical;
    float tanHalfHorizontal;

    bool containsSphere(Vector3 center, float radius) const {
        Vector3 offset = Vector3Subtract(center, origin);
        const float depth = Vector3DotProduct(offset, forward);
        if (depth + radius < 0.1f) return false;

        const float visibleDepth = std::max(0.0f, depth);
        const float paddedRadius = radius * 1.10f + 0.1f;
        return std::fabs(Vector3DotProduct(offset, right)) <= visibleDepth * tanHalfHorizontal + paddedRadius &&
               std::fabs(Vector3DotProduct(offset, up)) <= visibleDepth * tanHalfVertical + paddedRadius;
    }
};

static CameraCullFrustum makeCameraCullFrustum(const Camera3D& camera) {
    CameraCullFrustum frustum{};
    frustum.origin = camera.position;
    frustum.forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    Vector3 cameraUp = Vector3Normalize(camera.up);
    if (Vector3Length(frustum.forward) < 0.001f) frustum.forward = Vector3{1.0f, 0.0f, 0.0f};
    if (Vector3Length(cameraUp) < 0.001f) cameraUp = Vector3{0.0f, 1.0f, 0.0f};
    frustum.right = Vector3Normalize(Vector3CrossProduct(frustum.forward, cameraUp));
    if (Vector3Length(frustum.right) < 0.001f) frustum.right = Vector3{0.0f, 0.0f, 1.0f};
    frustum.up = Vector3Normalize(Vector3CrossProduct(frustum.right, frustum.forward));

    const float verticalFov = clampf(camera.fovy, 1.0f, 179.0f) * DEG2RAD;
    const float aspect = (gRenderHeight > 0) ? (float)gRenderWidth / (float)gRenderHeight : 16.0f / 9.0f;
    frustum.tanHalfVertical = std::tan(verticalFov * 0.5f);
    frustum.tanHalfHorizontal = frustum.tanHalfVertical * aspect;
    return frustum;
}

static void restoreOpaque3DState() {
    rlEnableDepthTest();
    rlEnableDepthMask();
    rlSetBlendMode(RL_BLEND_ALPHA);
}

static void render() {
    double profileStageStart = GetTime();
    const bool dawnMission = (gGame.currentSeason == 0 && gGame.currentLevel == 0) ||
                             (gGame.currentSeason == 1 && gGame.currentLevel == 0);
    const bool neonNightMission =
        (gGame.currentSeason == 0 && (gGame.currentLevel == 1 || gGame.currentLevel == 4)) ||
        (gGame.currentSeason == 1 && (gGame.currentLevel == 1 || gGame.currentLevel == 5 || gGame.currentLevel == 7)) ||
        (gGame.currentSeason == 2 && (gGame.currentLevel == 2 || gGame.currentLevel == 3));
    float skyAngle = gGame.time * 0.05f;
    if (dawnMission) skyAngle = 1.20f + std::sin(gGame.time * 0.12f) * 0.04f;
    else if (neonNightMission) skyAngle = 3.14159265f + std::sin(gGame.time * 0.10f) * 0.025f;
    float sunY = std::cos(skyAngle);
    float sunX = std::sin(skyAngle);
    float dayFactor = clampf(sunY + 0.2f, 0.0f, 1.0f);
    float horizonGlow = std::pow(1.0f - std::abs(sunY), 4.0f);
    float weatherFactor = clampf(gGame.weatherIntensity * gResourcePack.weatherDensity, 0.0f, 1.0f);
    float cloudFactor = clampf(weatherFactor * 0.7f + (1.0f - dayFactor) * 0.14f, 0.0f, 1.0f);

    COLORREF dayTop = RGB(60, 140, 240); COLORREF dayBot = RGB(160, 210, 255);
    // Upgraded night colors for better visibility
    COLORREF nightTop = RGB(18, 22, 45); COLORREF nightBot = RGB(35, 45, 80);
    COLORREF glowBot = (sunX > 0) ? RGB(255, 100, 50) : RGB(255, 200, 150);
    COLORREF glowTop = (sunX > 0) ? RGB(60, 40, 100) : RGB(80, 100, 180);

    COLORREF curTop = lerpColor(nightTop, dayTop, dayFactor);
    COLORREF curBot = lerpColor(nightBot, dayBot, dayFactor);
    curTop = lerpColor(curTop, glowTop, horizonGlow);
    curBot = lerpColor(curBot, glowBot, horizonGlow);
    curTop = lerpColor(curTop, RGB(90, 110, 160), 0.08f * cloudFactor);
    curBot = lerpColor(curBot, RGB(210, 220, 240), 0.10f * cloudFactor);

    // Heritage India sky override: warm golden haze, saffron horizon
    {
        int earlyVisualStyle = gGame.currentSeason % STYLE_COUNT;
        if (earlyVisualStyle == STYLE_HERITAGE_INDIA) {
            COLORREF indDayTop = RGB(100, 160, 210);
            COLORREF indDayBot = RGB(255, 200, 120);
            COLORREF indNightTop = RGB(20, 20, 60);
            COLORREF indNightBot = RGB(60, 35, 20);
            COLORREF indGlowBot = (sunX > 0) ? RGB(255, 120, 40) : RGB(255, 170, 80);
            COLORREF indGlowTop = (sunX > 0) ? RGB(80, 40, 100) : RGB(60, 60, 130);
            curTop = lerpColor(indNightTop, indDayTop, dayFactor);
            curBot = lerpColor(indNightBot, indDayBot, dayFactor);
            curTop = lerpColor(curTop, indGlowTop, horizonGlow * 1.3f);
            curBot = lerpColor(curBot, indGlowBot, horizonGlow * 1.3f);
            curTop = lerpColor(curTop, RGB(200, 170, 120), 0.12f * cloudFactor);
            curBot = lerpColor(curBot, RGB(240, 210, 160), 0.15f * cloudFactor);
        }
    }

    if (gLightningFlash > 0.01f) {
        float intensity = clampf(gLightningFlash / 0.38f, 0.0f, 1.0f);
        curTop = lerpColor(curTop, RGB(255, 255, 255), intensity);
        curBot = lerpColor(curBot, RGB(200, 220, 255), intensity);
    }

    Color skyTopColor = GdiToRaylibColor(curTop);
    Color skyBotColor = GdiToRaylibColor(curBot);
    int targetW = (int)gScreenTarget.texture.width;
    int targetH = (int)gScreenTarget.texture.height;

    // 3D VIEWPORT RENDERING (RENDER TO BUFFER)
    BeginTextureMode(gScreenTarget);
    ClearBackground(BLACK);

    // Draw sky gradient in background of the target texture
    // Sky is a 2D backdrop.  Do not write depth or later 3D rooftops fail the
    // depth test and look missing, clipped, or washed into the sky gradient.
    rlDisableDepthMask();
    DrawRectangleGradientV(0, 0, targetW, targetH, skyTopColor, skyBotColor);
    if (weatherFactor > 0.06f) {
        Color haze = Fade(Color{230, 235, 245, 255}, 0.08f + 0.14f * weatherFactor);
        DrawRectangle(0, (int)(targetH * 0.56f), targetW, (int)(targetH * 0.44f), Fade(haze, 0.16f + 0.18f * weatherFactor));
    }
    rlDrawRenderBatchActive();
    rlEnableDepthMask();

    float dt = gSafeFrameDeltaTime;
    const bool cameraResetForDiagnostics = gCameraNeedsReset;
    GameCamera gcam = makeCamera(dt);
    {
        static double nextRuntimeStateLog = 0.0;
        static unsigned int runtimeStateLogCount = 0;
        static int previousPhase = -1;
        static int previousSeason = -1;
        static int previousLevel = -1;
        static unsigned int cameraAnomalyLogCount = 0;
        static bool hasPreviousCamera = false;
        static GameCamera previousCamera{};

        const int currentPhase = (int)gGame.phase;
        const bool sceneChanged = currentPhase != previousPhase ||
                                  gGame.currentSeason != previousSeason ||
                                  gGame.currentLevel != previousLevel;
        const bool cameraReset = cameraResetForDiagnostics || sceneChanged;
        const double diagnosticNow = GetTime();
        if (runtimeStateLogCount < 360 && (sceneChanged || diagnosticNow >= nextRuntimeStateLog)) {
            const Runner& naya = gGame.naya;
            const Runner& sol = gGame.sol;
            LogStartup("[RuntimeState] phase=%d season=%d level=%d dt=%.4f Naya pos=(%.2f,%.2f,%.2f) vel=(%.2f,%.2f,%.2f) grounded=%d grapple=%d anim=%d Sol pos=(%.2f,%.2f,%.2f) vel=(%.2f,%.2f,%.2f) grounded=%d grapple=%d anim=%d camera pos=(%.2f,%.2f,%.2f) target=(%.2f,%.2f,%.2f) focal=%.2f\n",
                currentPhase, gGame.currentSeason, gGame.currentLevel, gSafeFrameDeltaTime,
                naya.position.x, naya.position.y, naya.position.z,
                naya.velocity.x, naya.velocity.y, naya.velocity.z,
                naya.grounded ? 1 : 0, naya.isGrappling ? 1 : 0, naya.animationState,
                sol.position.x, sol.position.y, sol.position.z,
                sol.velocity.x, sol.velocity.y, sol.velocity.z,
                sol.grounded ? 1 : 0, sol.isGrappling ? 1 : 0, sol.animationState,
                gcam.position.x, gcam.position.y, gcam.position.z,
                gcam.target.x, gcam.target.y, gcam.target.z, gcam.focal);
            ++runtimeStateLogCount;
            nextRuntimeStateLog = diagnosticNow + 5.0;
        }

        if (hasPreviousCamera && !cameraReset && cameraAnomalyLogCount < 128 &&
            std::isfinite(gSafeFrameDeltaTime) && gSafeFrameDeltaTime > 0.000001f) {
            const float cameraStep = length(sub(gcam.position, previousCamera.position));
            const float cameraStepThreshold = std::max(3.0f, 45.0f * gSafeFrameDeltaTime + 1.25f);
            if (!std::isfinite(cameraStep) || cameraStep > cameraStepThreshold) {
                LogWarning("[CameraDiagnostic] unexpected_step phase=%d season=%d level=%d dt=%.4f distance=%.2f previous=(%.2f,%.2f,%.2f) current=(%.2f,%.2f,%.2f) target=(%.2f,%.2f,%.2f) focal=%.2f\n",
                    currentPhase, gGame.currentSeason, gGame.currentLevel, gSafeFrameDeltaTime,
                    cameraStep,
                    previousCamera.position.x, previousCamera.position.y, previousCamera.position.z,
                    gcam.position.x, gcam.position.y, gcam.position.z,
                    gcam.target.x, gcam.target.y, gcam.target.z, gcam.focal);
                ++cameraAnomalyLogCount;
            }
        }

        previousCamera = gcam;
        hasPreviousCamera = true;
        previousPhase = currentPhase;
        previousSeason = gGame.currentSeason;
        previousLevel = gGame.currentLevel;
    }
    static GameCamera lastCamera = gcam;


    // Apply camera zoom/dolly for transitions (ZoomIn effect) with easing
    if (gTransition.active && gTransition.type == TransitionType::ZoomIn) {
        if (gTransition.duration <= 0.0f) {
            // immediate
        } else if (gTransition.stage == 0) {
            float raw = 1.0f - (gTransition.timer / gTransition.duration); // 0->1
            float eased = easeOutQuad(raw);
            // zoom in by reducing focal length up to 45%
            gcam.focal = gcam.focal * (1.0f - eased * 0.45f);
        } else {
            float raw = 1.0f - (gTransition.timer / gTransition.duration); // 0->1 (inward)
            float eased = easeInOutCubic(raw);
            // subtle return to normal focal
            gcam.focal = gcam.focal * (1.0f - eased * 0.15f);
        }
    }

    // makeCamera owns follow smoothing and collision.  A second render-pass
    // lerp added latency, while random shake made otherwise stable landings
    // look like camera faults, so retain the authored camera result here.
    Vector3 cameraDelta = Vector3Subtract(toRaylib(gcam.position), toRaylib(lastCamera.position));
    lastCamera = gcam;

    Camera3D camera = { 0 };
    camera.position = Vector3{ gcam.position.x, gcam.position.y, gcam.position.z };
    camera.target = Vector3{ gcam.target.x, gcam.target.y, gcam.target.z };
    camera.up = Vector3{ gcam.up.x, gcam.up.y, gcam.up.z };
    camera.fovy = 2.0f * atanf((float)gHeight / (2.0f * gcam.focal)) * (180.0f / PI);
    camera.projection = CAMERA_PERSPECTIVE;
    float upLen = sqrtf(camera.up.x * camera.up.x + camera.up.y * camera.up.y + camera.up.z * camera.up.z);
    if (upLen < 0.001f) camera.up = Vector3{0.0f, 1.0f, 0.0f};

    BeginMode3D(camera);
    restoreOpaque3DState();
    const CameraCullFrustum cameraCull = makeCameraCullFrustum(camera);

    Vector3 sunPos = Vector3{sunX * 220.0f, 90.0f + sunY * 45.0f, -250.0f};
    Color sunHalo = Fade(Color{255, 225, 160, 255}, 0.18f + 0.16f * dayFactor);
    DrawSphere(sunPos, 9.0f + dayFactor * 3.0f, Fade(sunHalo, 0.55f));
    DrawSphere(sunPos, 16.0f, Fade(sunHalo, 0.12f));
    DrawGraphicsPackSky3D(skyBotColor, dayFactor, sunX, sunY, weatherFactor);

    // Set shaders uniforms
    BeginShaderMode(gCelShader);
    int noBuildingMaterial = -1;
    if (gBuildingTextureTypeLoc >= 0) SetShaderValue(gCelShader, gBuildingTextureTypeLoc, &noBuildingMaterial, SHADER_UNIFORM_INT);
    gActiveVisualStyle = gGame.currentSeason % STYLE_COUNT;
    float shaderTime = (float)GetTime();
    int useRooftopDetail = (gResourcePack.rooftopDetailEnabled && gRooftopDetailTextureLoaded) ? 1 : 0;
    if (gRooftopDetailEnabledLoc >= 0) SetShaderValue(gCelShader, gRooftopDetailEnabledLoc, &useRooftopDetail, SHADER_UNIFORM_INT);
    int useRooftopAlbedo = (gResourcePack.rooftopDetailEnabled && gRooftopAlbedoTextureLoaded) ? 1 : 0;
    if (gRooftopAlbedoEnabledLoc >= 0) SetShaderValue(gCelShader, gRooftopAlbedoEnabledLoc, &useRooftopAlbedo, SHADER_UNIFORM_INT);
    if (gCelShaderTimeLoc >= 0) SetShaderValue(gCelShader, gCelShaderTimeLoc, &shaderTime, SHADER_UNIFORM_FLOAT);
    if (gCelShaderStyleLoc >= 0) SetShaderValue(gCelShader, gCelShaderStyleLoc, &gActiveVisualStyle, SHADER_UNIFORM_INT);
    float sceneExposure = clampf(gResourcePack.exposure, 0.95f, 1.08f);
    if (gCelShaderExposureLoc >= 0) SetShaderValue(gCelShader, gCelShaderExposureLoc, &sceneExposure, SHADER_UNIFORM_FLOAT);
    if (gCelShaderAoLoc >= 0) SetShaderValue(gCelShader, gCelShaderAoLoc, &gResourcePack.ambientOcclusion, SHADER_UNIFORM_FLOAT);
    if (gCelShaderReflectionLoc >= 0) SetShaderValue(gCelShader, gCelShaderReflectionLoc, &gResourcePack.reflectionStrength, SHADER_UNIFORM_FLOAT);
    if (gCelShaderFogDensityLoc >= 0) SetShaderValue(gCelShader, gCelShaderFogDensityLoc, &gResourcePack.fogDensity, SHADER_UNIFORM_FLOAT);
    Vector3 lightDir = { sunX, (sunY > 0 ? sunY : -sunY), -0.3f };
    lightDir = Vector3Normalize(lightDir); // Normalize light direction
    float beatIntensity = getBeatIntensity();
    Vector3 viewPos = { camera.position.x, camera.position.y, camera.position.z };
    float wetVal = (gGame.currentSeason == 1) ? gGame.weatherIntensity : 0.0f;

    DrawLighting(gCelShader, lightDir, viewPos, wetVal);
    gPerformanceSceneSetupSeconds += std::max(0.0, GetTime() - profileStageStart);
    profileStageStart = GetTime();

    // Render 3D backdrops (city skyline)
    if (gEnvVisuals.enabled) {
        DrawSkyline(skyBotColor, dayFactor, sunX, sunY);
    } else {
        for (const auto& b : gBackdrop) drawBuilding3D(b, true, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
        drawSkylineLayerEnhanced(skyBotColor, dayFactor, sunX, sunY);
    }
    if (gBuildingTextureTypeLoc >= 0) SetShaderValue(gCelShader, gBuildingTextureTypeLoc, &noBuildingMaterial, SHADER_UNIFORM_INT);
    gPerformanceSkylineSeconds += std::max(0.0, GetTime() - profileStageStart);

    // [Graphics Pack] Cloud layer (uses existing gClouds data)
    profileStageStart = GetTime();
    for (size_t cloudIndex = 0; cloudIndex < gClouds.size(); ++cloudIndex) {
        if (gResourcePack.qualityPreset == "low" && cloudIndex % 6 != 0) continue;
        if (gResourcePack.qualityPreset == "high" && cloudIndex % 2 != 0) continue;
        drawCloud3D(gClouds[cloudIndex], skyBotColor, dayFactor);
    }
    gPerformanceCloudSeconds += std::max(0.0, GetTime() - profileStageStart);

    if (gGame.gtaMode) {
        Runner& camLead = gGame.lead == 0 ? gGame.naya : gGame.sol;
        drawStreet3D(camLead.position);
        drawMissionObjective3D();

        // Tuning Garage Pillar
        Vector3 sp = toRaylib(gGame.carShopPos);
        float pulse = sinf(GetTime() * 4.0f) * 0.5f + 0.5f;
        DrawCylinderEx(Vector3{sp.x, sp.y + 15.0f, sp.z}, Vector3{sp.x, sp.y + 0.5f, sp.z}, 1.2f, 1.2f, 16, Fade(LIME, 0.3f * pulse));
        DrawCircle3D(sp, 8.0f, Vector3{1,0,0}, 90.0f, Fade(LIME, 0.4f));

        // Cull playfield details and vehicles dynamically
        float cullDistDetails = gResourcePack.connected ? (400.0f / gResourcePack.lodBias) : 200.0f;
        float cullDistDetailsSq = cullDistDetails * cullDistDetails;

        for (size_t i = 0; i < gTrafficCars.size(); i++) {
            float dx = gTrafficCars[i].position.x - camera.position.x;
            float dz = gTrafficCars[i].position.z - camera.position.z;
            if (dx*dx + dz*dz > cullDistDetailsSq ||
                !cameraCull.containsSphere(toRaylib(gTrafficCars[i].position), 8.0f)) continue;
            drawStreetVehicle3D(gTrafficCars[i]);
        }
        for (size_t i = 0; i < gStreetVehicles.size(); i++) {
            if (gGame.inVehicle && (int)i == gGame.vehicleIndex) continue;
            float dx = gStreetVehicles[i].position.x - camera.position.x;
            float dz = gStreetVehicles[i].position.z - camera.position.z;
            if (dx*dx + dz*dz > cullDistDetailsSq ||
                !cameraCull.containsSphere(toRaylib(gStreetVehicles[i].position), 8.0f)) continue;
            drawStreetVehicle3D(gStreetVehicles[i]);
        }
        for (size_t i = 0; i < gPoliceVehicles.size(); i++) {
            if (gPoliceVehicles[i].active) {
                float dx = gPoliceVehicles[i].position.x - camera.position.x;
                float dz = gPoliceVehicles[i].position.z - camera.position.z;
                if (dx*dx + dz*dz > cullDistDetailsSq ||
                    !cameraCull.containsSphere(toRaylib(gPoliceVehicles[i].position), 8.0f)) continue;
                drawPoliceVehicle3D(gPoliceVehicles[i]);
            }
        }
    }
    
    bool lowDetailPreset = gResourcePack.qualityPreset == "low";
    bool mediumDetailPreset = gResourcePack.qualityPreset == "medium";
    bool highDetailPreset = gResourcePack.qualityPreset == "high";
    float cullDistDetails = lowDetailPreset ? 120.0f : (mediumDetailPreset ? 280.0f : (highDetailPreset ? 300.0f : (gResourcePack.connected ? (400.0f / gResourcePack.lodBias) : 200.0f)));
    float cullDistBuildings = lowDetailPreset ? 200.0f : (mediumDetailPreset ? 430.0f : (gResourcePack.connected ? (600.0f / gResourcePack.lodBias) : 350.0f));
    float cullDistDetailsSq = cullDistDetails * cullDistDetails;
    float cullDistBuildingsSq = cullDistBuildings * cullDistBuildings;
    float cullDist300Sq = (lowDetailPreset ? 120.0f : 300.0f) * (lowDetailPreset ? 120.0f : 300.0f);
    float cullDist500Sq = (lowDetailPreset ? 180.0f : 500.0f) * (lowDetailPreset ? 180.0f : 500.0f);
    float cullDist600Sq = (lowDetailPreset ? 200.0f : 600.0f) * (lowDetailPreset ? 200.0f : 600.0f);
    float cullDist150Sq = 150.0f * 150.0f;
    
    // Render 3D playfield buildings with distance culling
    profileStageStart = GetTime();
    for (const auto& b : gBuildings) {
        float dx = b.x - camera.position.x;
        float dz = b.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistBuildingsSq) continue;
        const float buildingHalfHeight = (b.top + 28.0f) * 0.5f;
        const float buildingRadius = std::sqrt(b.width * b.width + b.depth * b.depth +
                                                (b.top + 28.0f) * (b.top + 28.0f)) * 0.5f + 12.0f;
        if (!cameraCull.containsSphere(Vector3{b.x, b.top - buildingHalfHeight, b.z}, buildingRadius)) continue;
        drawBuilding3D(b, false, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
        // [Graphics Pack] Concrete pavement overlay on rooftop play surfaces
        if (gEnvVisuals.enabled) {
            DrawPlatform(b, skyBotColor, dayFactor, sunX, sunY);
        } else {
            drawPlatformSurface(b, skyBotColor, dayFactor, sunX, sunY);
        }
    }
    gPerformanceBuildingSeconds += std::max(0.0, GetTime() - profileStageStart);
    drawWorldSimulationEffects(camera.position, cullDistDetailsSq);

    // Render 3D obstacles & moving platforms with culling
    profileStageStart = GetTime();
    for (const auto& obs : gObstacles) {
        float dx = obs.x - camera.position.x;
        float dz = obs.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq) continue;
        const float halfHeight = (obs.top - obs.bottom) * 0.5f;
        const float radius = std::sqrt(obs.width * obs.width + obs.depth * obs.depth +
                                       (obs.top - obs.bottom) * (obs.top - obs.bottom)) * 0.5f + 1.0f;
        if (!cameraCull.containsSphere(Vector3{obs.x, obs.bottom + halfHeight, obs.z}, radius)) continue;
        drawObstacle3D(obs, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
    }
    for (const auto& p : gProps) {
        float dx = p.position.x - camera.position.x;
        float dz = p.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq ||
            !cameraCull.containsSphere(toRaylib(p.position), 6.0f)) continue;
        drawDestructibleProp3D(p, skyBotColor);
    }
    for (const auto& t : gTurfs) {
        float dx = t.position.x - camera.position.x;
        float dz = t.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDist300Sq ||
            !cameraCull.containsSphere(toRaylib(t.position), t.radius + 0.5f)) continue;
        drawTurfZone3D(t, skyBotColor);
    }
    for (const auto& gm : gGangs) {
        float dx = gm.position.x - camera.position.x;
        float dz = gm.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq ||
            !cameraCull.containsSphere(toRaylib(gm.position), 2.0f)) continue;
        drawGangMember3D(gm, skyBotColor);
    }
    for (const auto& h : gHelicopters) {
        if (!cameraCull.containsSphere(toRaylib(h.position), 18.0f)) continue;
        drawHelicopter3D(h, skyBotColor);
    }
    for (const auto& p : gMovingPlatforms) {
        float dx = p.x - camera.position.x;
        float dz = p.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq) continue;
        const float platformRadius = std::sqrt(p.width * p.width + p.depth * p.depth) * 0.5f + 4.0f;
        if (!cameraCull.containsSphere(Vector3{p.x, p.top, p.z}, platformRadius)) continue;
        drawMovingPlatform3D(p, skyBotColor, dayFactor, beatIntensity, sunX, sunY);
    }

    // Render rooftop details
    for (const auto& detail : gRooftopDetails) {
        float dx = detail.position.x - camera.position.x;
        float dz = detail.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq ||
            !cameraCull.containsSphere(toRaylib(detail.position), 9.0f)) continue;
        drawRooftopDetail3D(detail, skyBotColor);
    }

    // Render bird flocks
    for (size_t birdIndex = 0; birdIndex < gBirds.size(); ++birdIndex) {
        if (lowDetailPreset && birdIndex % 3 != 0) continue;
        const auto& bird = gBirds[birdIndex];
        float dx = bird.position.x - camera.position.x;
        float dz = bird.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq) continue;
        if (!cameraCull.containsSphere(toRaylib(bird.position), 7.0f * bird.scale)) continue;
        drawBird3D(bird, skyBotColor);
    }
    
    // Render trees
    for (const auto& t : gTrees) {
        float dx = t.position.x - camera.position.x;
        float dz = t.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq) continue;
        if (!cameraCull.containsSphere(toRaylib(t.position), t.height + t.canopyRadius)) continue;
        drawTree3D(t, skyBotColor);
    }

    // [Graphics Pack] City decorations (street lights, cranes, bushes — non-collidable)
    for (size_t decorationIndex = 0; decorationIndex < gCityDecorations.size(); ++decorationIndex) {
        if (lowDetailPreset && decorationIndex % 2 != 0) continue;
        const auto& dec = gCityDecorations[decorationIndex];
        float dx = dec.position.x - camera.position.x;
        float dz = dec.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq) continue;
        if (!cameraCull.containsSphere(toRaylib(dec.position), 22.0f * dec.scale)) continue;
        if (gEnvVisuals.enabled) {
            DrawDecorations(dec, skyBotColor, dayFactor);
        } else {
            drawCityDecoration3D(dec, skyBotColor, dayFactor);
        }
    }

    // Render dragons & security drones
    for (const auto& dragon : gDragons) {
        float dx = dragon.position.x - camera.position.x;
        float dz = dragon.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDist500Sq) continue;
        if (!cameraCull.containsSphere(toRaylib(dragon.position), 12.0f)) continue;
        drawDragon3D(dragon, skyBotColor);
    }
    for (const auto& drone : gDrones) {
        float dx = drone.position.x - camera.position.x;
        float dz = drone.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq) continue;
        if (!cameraCull.containsSphere(toRaylib(drone.position), drone.radius + 4.0f)) continue;
        drawDrone3D(drone, skyBotColor);
    }

    // Render flying cars & jets
    for (const auto& car : gFlyingCars) {
        float dx = car.position.x - camera.position.x;
        float dz = car.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDist500Sq) continue;
        if (!cameraCull.containsSphere(toRaylib(car.position), car.length * 0.75f + 4.0f)) continue;
        drawFlyingCar3D(car, skyBotColor);
    }
    for (const auto& plane : gPlanes) {
        float dx = plane.position.x - camera.position.x;
        float dz = plane.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDist600Sq) continue;
        if (!cameraCull.containsSphere(toRaylib(plane.position), 24.0f * plane.scale)) continue;
        drawPlane3D(plane, skyBotColor);
    }

    // Render Puddles (Hydroplaning zones)
    for (const auto& p : gPuddles) {
        float dx = p.position.x - camera.position.x;
        float dz = p.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq) continue;
        if (!cameraCull.containsSphere(toRaylib(p.position), p.radius + 0.5f)) continue;
        if (gEnvVisuals.enabled) {
            drawEnhancedPuddleVisuals(p, skyBotColor, dayFactor, sunX, sunY);
        } else {
            float dist = std::sqrt(dx*dx + dz*dz);
            Color pCol = GdiToRaylibColor(applyFog(rgb(25, 75, 140), dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
            DrawCircle3D(toRaylib(p.position), p.radius, Vector3{1,0,0}, 90.0f, Fade(pCol, 0.65f));
        }
    }

    // Citizens & Pedestrians
    for (const auto& c : gCitizens) {
        float dx = c.position.x - camera.position.x;
        float dz = c.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq ||
            !cameraCull.containsSphere(toRaylib(c.position), 2.0f)) continue;
        drawCitizen3D(c, skyBotColor);
    }
    for (const auto& ped : gPedestrians) {
        float dx = ped.position.x - camera.position.x;
        float dz = ped.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq ||
            !cameraCull.containsSphere(toRaylib(ped.position), 2.5f)) continue;
        drawPedestrian3D(ped, skyBotColor);
    }

    // Hazards
    for (const auto& h : gHazards) {
        float dx = h.position.x - camera.position.x;
        float dz = h.position.z - camera.position.z;
        if (dx*dx + dz*dz > cullDistDetailsSq ||
            !cameraCull.containsSphere(toRaylib(h.position), 10.0f)) continue;
        drawHazard3D(h, skyBotColor);
    }

    // Grapple Anchors
    for (const auto& a : gGrappleAnchors) {
        float dx = gCamPos.x - a.position.x;
        float dy = gCamPos.y - a.position.y;
        float dz = gCamPos.z - a.position.z;
        if (dx*dx + dy*dy + dz*dz < cullDist150Sq &&
            cameraCull.containsSphere(toRaylib(a.position), 0.7f)) {
            DrawSphereWires(toRaylib(a.position), 0.4f, 8, 8, Fade(SKYBLUE, 0.6f));
        }
    }

    // Hack Terminals
    for (const auto& ht : gHackTerminals) {
        if (!cameraCull.containsSphere(toRaylib(ht.position), 2.0f)) continue;
        drawHackTerminal3D(ht, skyBotColor);
    }

    // Collectibles & powerups
    for (const auto& p : gPowerUps) {
        if (!p.collected && !cameraCull.containsSphere(toRaylib(p.position), 1.5f)) continue;
        drawPowerUp3D(p, skyBotColor);
    }
    for (const auto& ed : gEnergyDrinks) {
        if (!cameraCull.containsSphere(toRaylib(ed.position), 1.5f)) continue;
        drawEnergyDrink3D(ed, skyBotColor);
    }
    for (const auto& t : gTokens) {
        if (!t.collected) {
            float dx = t.position.x - camera.position.x;
            float dz = t.position.z - camera.position.z;
            if (dx*dx + dz*dz > cullDistDetailsSq * 1.5f) continue;
            float spinAngle = gGame.time * 3.0f;
            Vector3 pos = Vector3{t.position.x, t.position.y + 0.2f * std::sin(gGame.time * 5.0f), t.position.z};
            if (!cameraCull.containsSphere(pos, 0.8f)) continue;
            float dist = Vector3Distance(toRaylib(gCamPos), pos);
            Color tokenCol = GdiToRaylibColor(applyFog(RGB(255, 215, 0), dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
            
            rlPushMatrix();
            rlTranslatef(pos.x, pos.y, pos.z);
            rlRotatef(spinAngle * (180.0f / PI), 0, 1, 0);
            DrawCylinder(Vector3{0, 0, 0}, 0.35f, 0.35f, 0.1f, 16, tokenCol);
            rlPopMatrix();
        }
    }
    // Render general spark particles. Keep the dense action read around the
    // player, while avoiding tiny off-camera spheres costing fill/geometry.
    // Translucent sprites must not write depth or they punch holes in Naya/Sol.
    rlDisableDepthMask();
    const float particleCullDistanceSq = 120.0f * 120.0f;
    for (const auto& p : gParticles) {
        float dx = p.position.x - camera.position.x;
        float dy = p.position.y - camera.position.y;
        float dz = p.position.z - camera.position.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > particleCullDistanceSq) continue;
        if (!cameraCull.containsSphere(toRaylib(p.position), 0.2f)) continue;
        float dist = sqrtf(distSq);
        Color partCol = GdiToRaylibColor(applyFog(p.color, dist, RGB(skyBotColor.r, skyBotColor.g, skyBotColor.b)));
        partCol.a = (unsigned char)(clampf(p.life * 255.0f, 32.0f, 255.0f));
        DrawSphere(Vector3{p.position.x, p.position.y, p.position.z}, 0.15f * clampf(p.life, 0.24f, 1.0f), partCol);
    }

    // Render atmospheric particles (Cherry blossoms & gold dust)
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    if (gEnvVisuals.enabled) {
        DrawParticles(gSafeFrameDeltaTime, Vector3{lead.position.x, lead.position.y, lead.position.z}, skyBotColor);
    } else {
        updateAndRenderAtmosphericParticles(gSafeFrameDeltaTime, Vector3{lead.position.x, lead.position.y, lead.position.z}, skyBotColor);
    }
    restoreOpaque3DState();
    gPerformanceEntitySeconds += std::max(0.0, GetTime() - profileStageStart);
    profileStageStart = GetTime();
    // Draw Runners (hidden while driving) — unified character shader
    if (!gGame.inVehicle) {
        EndShaderMode();
        BeginShaderMode(gCharacterShader);

        if (gGame.isFPSMode && gGame.phase == Phase::Running) {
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

        EndShaderMode();
        BeginShaderMode(gCelShader);
        DrawLighting(gCelShader, lightDir, viewPos, wetVal);
    } else if (gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size()) {
        drawStreetVehicle3D(gStreetVehicles[gGame.vehicleIndex]);
    }
    if (gGame.phase == Phase::Running) {
        drawGhostRunner3D(gGame.lead == 0 ? gGame.naya : gGame.sol, skyBotColor, sunX, sunY, dayFactor);
    }
    gPerformanceCharacterSeconds += std::max(0.0, GetTime() - profileStageStart);

    // Render Flying Kite Guide (skip in GTA mode — not relevant for open world driving)
    if (!gGame.gtaMode) drawKite3D();

    drawRadiumPathTrails3D();
    drawPlayfieldGuides3D();

     if (gGame.phase == Phase::Ready && gGame.storyCinematic.phase == CinematicStoryPhase::None) {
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
    rlDisableDepthMask();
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
        Vector3 start{drop.position.x, drop.position.y, drop.position.z};
        Vector3 end{drop.position.x, drop.position.y - drop.length, drop.position.z};
        if (!cameraCull.containsSphere(Vector3{drop.position.x, drop.position.y - drop.length * 0.5f, drop.position.z},
                                       drop.length * 0.5f + 0.1f)) continue;
        DrawLine3D(start, end, rainCol);
    }
    restoreOpaque3DState();

    EndShaderMode(); // End Cel Shader

    EndMode3D();
    EndTextureMode();
    rlDisableDepthTest();
    rlSetBlendMode(RL_BLEND_ALPHA);
    double postStageStart = GetTime();

    // =====================================================
    // POST-PROCESSING SCREEN RENDERING & 2D HUD
    // =====================================================
    BeginDrawing();
    ClearBackground(BLACK);

    Vector2 screenSizeVal = { (float)gScreenTarget.texture.width, (float)gScreenTarget.texture.height };
    Vector2 sunScreen = GetWorldToScreen(sunPos, camera);
    sunScreen.x /= screenSizeVal.x;
    sunScreen.y = 1.0f - (sunScreen.y / screenSizeVal.y);
    Runner& focusRunner = (gGame.lead == 0) ? gGame.naya : gGame.sol;
    float focusDistance = Vector3Distance(camera.position, toRaylib(focusRunner.position));
    // Keep the camera clear while preserving contact depth and atmosphere.
    // Packed depth is nonlinear and Y-flipped vs the color buffer, so the
    // screen-space AO/SSR path darkens/washes the whole frame. Keep it off.
    float ssaoVal = 0.0f;
    float volumetricVal = 0.0f;
    float ssrVal = 0.0f;
    float dofVal = 0.0f;
    float motionBlurAmount = clampf(Vector3Length(cameraDelta) * 0.0006f, 0.0f, 0.018f);
    Vector2 motionVec = { cameraDelta.x * 0.0010f, cameraDelta.z * 0.0010f };
    float nearVal = 0.1f;
    float farVal = 900.0f;

    // Apply screen space bloom / vignette shader
    BeginShaderMode(gBloomShader);
    float bIntensity = (gResourcePack.qualityPreset == "low") ? 0.0f :
        ((gResourcePack.qualityPreset == "medium") ? 0.025f : (gResourcePack.connected ? std::min(gResourcePack.bloomIntensity, 0.08f) : 0.04f));
    float timeVal = (float)GetTime();
    float heatVal = (gGame.currentSeason == 0) ? 0.04f : 0.0f;

    float caVal = std::min(gResourcePack.chromaticAberration, 0.00018f);
    float satVal = clampf(gResourcePack.saturation, 0.92f, 1.08f);
    float contrastVal = clampf(std::max(gResourcePack.contrast, 1.14f), 1.10f, 1.28f);
    float vignetteVal = clampf(gResourcePack.vignette, 0.72f, 0.92f);
    float postExposure = 1.0f;
    if (gGame.focusMode) {
        caVal = 0.00045f;
        satVal = std::max(0.78f, satVal * 0.90f);
        contrastVal = std::min(1.28f, contrastVal * 1.04f);
        bIntensity = std::min(0.16f, bIntensity * 1.10f);
    }

    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "bloomIntensity"), &bIntensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "time"), &timeVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "heatHaze"), &heatVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "exposure"), &postExposure, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "contrast"), &contrastVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "saturation"), &satVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "vignetteStrength"), &vignetteVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "chromaticAberration"), &caVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "screenSize"), &screenSizeVal, SHADER_UNIFORM_VEC2);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "sunScreen"), &sunScreen, SHADER_UNIFORM_VEC2);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "motionVec"), &motionVec, SHADER_UNIFORM_VEC2);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "focusDistance"), &focusDistance, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "dofStrength"), &dofVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "ssaoIntensity"), &ssaoVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "motionBlurAmount"), &motionBlurAmount, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "volumetricIntensity"), &volumetricVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "ssrIntensity"), &ssrVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "nearPlane"), &nearVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gBloomShader, GetShaderLocation(gBloomShader, "farPlane"), &farVal, SHADER_UNIFORM_FLOAT);
    SetShaderValueTexture(gBloomShader, GetShaderLocation(gBloomShader, "depthMap"), gScreenTarget.depth);
    DrawTexturePro(
        gScreenTarget.texture,
        Rectangle{0, 0, (float)gScreenTarget.texture.width, -(float)gScreenTarget.texture.height},
        Rectangle{0, 0, (float)gWidth, (float)gHeight},
        Vector2{0, 0},
        0.0f,
        WHITE);
    EndShaderMode();
    gPerformancePostSeconds += std::max(0.0, GetTime() - postStageStart);

    // Helper to compute X slide offset (in pixels) for menus when transition is active
    auto computeSlideOffset = [&](TransitionType leftType, TransitionType rightType) -> float {
        if (!gTransition.active) return 0.0f;
        if (gTransition.type != leftType && gTransition.type != rightType) return 0.0f;
        float w = (float)gWidth;
        if (gTransition.duration <= 0.0f) return 0.0f;
        if (gTransition.stage == 0) {
            // outgoing: 0->1 progress
            float raw = 1.0f - (gTransition.timer / gTransition.duration);
            float eased = easeInOutCubic(raw);
            int sign = (gTransition.type == leftType) ? -1 : +1; // SlideLeft moves left
            return sign * eased * w;
        } else {
            // incoming menu: progress 1->0 mapped to 0->1
            float raw = 1.0f - (gTransition.timer / gTransition.duration);
            float eased = easeInOutCubic(1.0f - raw);
            int sign = (gTransition.type == leftType) ? +1 : -1; // incoming for SlideLeft comes from +w
            return sign * eased * w;
        }
    };

    if (gGame.phase == Phase::SkillTree) {
        drawSkillTree2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::CarShop) {
        drawCarShop2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::AudioSettings) {
        drawAudioSettings2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::Controls) {
        drawControlsMenu2D();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::Profile) {
        drawPlayerProfileScreen();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::WeaponShop) {
        float ofs = computeSlideOffset(TransitionType::SlideLeft, TransitionType::SlideRight);
        rlPushMatrix(); rlTranslatef(ofs, 0.0f, 0.0f);
        drawWeaponShop2D();
        rlPopMatrix();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::CharacterSelect) {
        float ofs = computeSlideOffset(TransitionType::SlideRight, TransitionType::SlideLeft);
        rlPushMatrix(); rlTranslatef(ofs, 0.0f, 0.0f);
        drawCharacterSelect2D();
        rlPopMatrix();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::LevelSelect) {
        float ofs = computeSlideOffset(TransitionType::SlideLeft, TransitionType::SlideRight);
        rlPushMatrix(); rlTranslatef(ofs, 0.0f, 0.0f);
        drawLevelSelect2D();
        rlPopMatrix();
        EndDrawing();
        return;
    }

    if (gGame.phase == Phase::Customization) {
        float ofs = computeSlideOffset(TransitionType::SlideLeft, TransitionType::SlideRight);
        rlPushMatrix(); rlTranslatef(ofs, 0.0f, 0.0f);
        drawCustomizationMenu2D();
        rlPopMatrix();
        
        // Draw 3D Rotating Preview on the right panel
        Camera3D previewCam = { 0 };
        // The scissor keeps the preview inside the right-hand panel, but the
        // 3D viewport still spans the full window. Offset the view so the
        // character lands in the panel center, then leave room around the rig.
        previewCam.position = Vector3{ -1.05f, 1.02f, 3.45f };
        previewCam.target = Vector3{ -1.05f, 0.86f, 0.0f };
        previewCam.up = Vector3{ 0.0f, 1.0f, 0.0f };
        previewCam.fovy = 40.0f;
        previewCam.projection = CAMERA_PERSPECTIVE;
        
        BeginScissorMode(600, 40, 640, 620);
        BeginMode3D(previewCam);
        BeginShaderMode(gCharacterShader);
        rlPushMatrix();
        Runner& rSelected = (gCustomize.selectedRunner == 0) ? gCustomize.draftNaya : gCustomize.draftSol;
        rlRotatef(rSelected.previewRotation * (180.0f / PI), 0, 1, 0);
        
        Runner dummy = rSelected;
        dummy.position = {0,0,0};
        Vec3 savedCameraPosition = gCamPos;
        gCamPos = Vec3{previewCam.position.x, previewCam.position.y, previewCam.position.z};
        drawRunner3D(dummy, skyBotColor, 0.35f, 0.82f, 0.82f);
        gCamPos = savedCameraPosition;
        
        rlPopMatrix();
        EndShaderMode();
        EndMode3D();
        EndScissorMode();
        
        EndDrawing();
        return;
    }

    drawStoryChoice2D();

    drawSpeedLines2D(gGame.flow);

    // VIEW toggle stays in the top-right margin so it does not sit on the runners.
    int fpsX = gWidth - 70, fpsY = 14, fpsW = 54, fpsH = 28;
    Vector2 mousePos = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
        mousePos.x >= fpsX && mousePos.x <= fpsX + fpsW &&
        mousePos.y >= fpsY && mousePos.y <= fpsY + fpsH) {
        gGame.isFPSMode = !gGame.isFPSMode;
        gGame.message = gGame.isFPSMode ? "ENGAGING NEURAL VIEW" : "TACTICAL SENSORS RESTORED";
        gGame.messageTimer = 1.2f;
    }
    DrawRectangle(fpsX, fpsY, fpsW, fpsH, gGame.isFPSMode ? GOLD : Color{45, 55, 75, 200});
    DrawRectangleLines(fpsX, fpsY, fpsW, fpsH, WHITE);
    DrawText("VIEW", fpsX + 8, fpsY + 7, 14, WHITE);

    if (gGame.openWorldMode) {
        drawLocalRadar2D(gWidth - 96, 52, 64);
    } else {
        drawMinimap2D(gWidth - 186, 48, 160, 52);
    }
    drawWindIndicator2D(gWidth - 48, 128);

    drawAnalysisDashboard2D();

    // 2D Gameplay HUD overlays
    if (gGame.phase == Phase::Running || gGame.phase == Phase::Paused) {
        int panelW = gGame.openWorldMode ? 228 : 350;
        int panelH = gGame.openWorldMode ? 168 : 236;
        DrawRectangleRounded(Rectangle{12, 12, (float)panelW, (float)panelH}, 0.06f, 6, Color{7, 14, 24, 226});
        DrawRectangleGradientH(12, 12, panelW, 3, Color{65, 203, 224, 235}, Color{239, 176, 87, 215});
        DrawRectangleRoundedLines(Rectangle{12, 12, (float)panelW, (float)panelH}, 0.06f, 6, 1.5f, Color{69, 109, 140, 230});
        DrawRectangle(14, 30, 3, panelH - 44, Color{63, 188, 211, 150});
        
        char syncText[32];
        sprintf(syncText, "SYNC: %.0f%%", gGame.sync);
        DrawTextShadowRaylib(syncText, 22, 18, 16, Color{180, 240, 255, 255});
        drawStatusBarRaylib(22, 38, 196, 8, gGame.sync, Color{70, 180, 255, 255});
        
        if (gGame.flow > 1.05f) {
            sprintf(syncText, "FLOW: x%.1f", gGame.flow);
            DrawTextShadowRaylib(syncText, 22, 50, 14, Color{255, 255, 100, 255});
        }
        
        int hudY = 50;
        sprintf(syncText, "%s  %d", (gGame.lead == 0 ? gGame.naya.name.c_str() : gGame.sol.name.c_str()), gScore);
        DrawTextShadowRaylib(syncText, 22, hudY, 15, Color{220, 220, 255, 255}); hudY += 18;
        
        if (gGame.syncMultiplier > 1.05f) {
            sprintf(syncText, "SYNC COMBO: x%.1f", gGame.syncMultiplier);
            DrawTextShadowRaylib(syncText, 24, hudY, 16, GOLD);
            hudY += 20;
        }

        if (gGame.openWorldMode) {
            sprintf(syncText, "CASH: $%d", gGame.cash);
            DrawTextShadowRaylib(syncText, 24, hudY, 16, Color{120, 255, 140, 255}); hudY += 20;
            if (gGame.inVehicle && gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size()) {
                sprintf(syncText, "MPH: %.0f", std::fabs(gStreetVehicles[gGame.vehicleIndex].speed) * 2.2f);
                DrawTextShadowRaylib(syncText, 24, hudY, 16, Color{255, 220, 100, 255}); 
                Runner& leadR = gGame.lead == 0 ? gGame.naya : gGame.sol;
                drawStatusBarRaylib(110, hudY + 4, 150, 8, leadR.nitroStamina, Color{255, 100, 0, 255});
                hudY += 20;
            }
            if (gGame.inVehicle && gGame.radioTrackIndex != -1) {
                char radTxt[64];
                sprintf(radTxt, "STATION: %s", gRadioTracks[gGame.radioTrackIndex].name.c_str());
                DrawTextShadowRaylib(radTxt, 24, hudY, 14, SKYBLUE);
                hudY += 18;
            }
            DrawText("WANTED", 24, hudY, 14, GRAY);
            for (int i = 0; i < 5; i++) {
                Color starCol = (i < gGame.wantedLevel) ? RED : Color{40, 40, 55, 200};
                DrawRectangle(85 + i * 18, hudY + 2, 14, 10, starCol);
                DrawRectangleLines(85 + i * 18, hudY + 2, 14, 10, Color{80, 80, 100, 255});
            }
            hudY += 22;
            if (gGame.mission.active) {
                int mY = gHeight - 82;
                Color border = gGame.mission.timer < 15.0f ? Color{255, 80, 80, 255} : LIME;
                DrawRectangleRounded(Rectangle{12, (float)mY, 280, 68}, 0.08f, 6, Color{8, 22, 14, 200});
                DrawRectangleRoundedLines(Rectangle{12, (float)mY, 280, 68}, 0.08f, 6, 1.4f, border);
                const char* desc = (gGame.mission.type == MissionType::Delivery) ? "Deliver vehicle to LZ" : "Hack the terminal";
                DrawText(desc, 22, mY + 8, 14, WHITE);
                char timeBuf[32];
                sprintf(timeBuf, "%.0fs", gGame.mission.timer);
                DrawText(timeBuf, 22, mY + 30, 14, gGame.mission.timer < 15.0f ? RED : YELLOW);
                if (gGame.mission.type == MissionType::Hacking) {
                    drawStatusBarRaylib(70, mY + 32, 200, 10, gGame.mission.progress, GOLD);
                }
            }
        }

        DrawTextShadowRaylib("N", 22, hudY, 14, Color{255, 180, 180, 255});
        drawStatusBarRaylib(40, hudY + 2, 182, 8, gGame.naya.stamina, Color{255, 120, 120, 255}); hudY += 18;
        DrawTextShadowRaylib("S", 22, hudY, 14, Color{140, 220, 255, 255});
        drawStatusBarRaylib(40, hudY + 2, 182, 8, gGame.sol.stamina, Color{100, 190, 255, 255});

        if (!gGame.openWorldMode) {
            const LevelDef& hudMission = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel];
            char missionLine[128];
            sprintf(missionLine, "MISSION: %s  [%s]", hudMission.name.c_str(),
                    getMissionDifficultyName(gGame.currentSeason, gGame.currentLevel));
            DrawTextShadowRaylib(missionLine, 22, 128, 13, Color{225, 232, 246, 255});

            const float routeDistance = MissionManager::ProgressDistance(gGame.missionProgress);
            const bool hasDistanceTarget = std::isfinite(hudMission.finishX) && hudMission.finishX > 0.0f;
            char goalLine[128];
            if (hasDistanceTarget) {
                const float progress = clampf(routeDistance / hudMission.finishX, 0.0f, 1.0f);
                const float remaining = std::max(0.0f, hudMission.finishX - routeDistance);
                sprintf(goalLine, "GOAL  %.0f / %.0f m  |  %.0f m LEFT  |  %d%%",
                        routeDistance, hudMission.finishX, remaining,
                        (int)std::lround(progress * 100.0f));
                DrawTextShadowRaylib(goalLine, 22, 147, 12, Color{170, 220, 255, 255});
                drawStatusBarRaylib(22, 164, 230, 7, progress * 100.0f, Color{90, 220, 210, 255});
            } else {
                sprintf(goalLine, "GOAL DISTANCE  UNAVAILABLE");
                DrawTextShadowRaylib(goalLine, 22, 147, 12, Color{255, 170, 145, 255});
            }

            char tokenLine[64];
            if (hudMission.targetTokens > 0) {
                sprintf(tokenLine, "TOKENS: %d / %d", gGame.missionProgress.tokensCollected, hudMission.targetTokens);
            } else {
                sprintf(tokenLine, "TOKENS: %d", gGame.missionProgress.tokensCollected);
            }
            DrawTextShadowRaylib(tokenLine, 22, 178, 12, GOLD);

            const int checkpointTarget = std::max(0, (int)gCheckpoints.size() - 1);
            char checkpointLine[64];
            sprintf(checkpointLine, "CHECKPOINTS: %d / %d",
                    std::min(gGame.missionProgress.checkpointsReached, checkpointTarget), checkpointTarget);
            DrawTextShadowRaylib(checkpointLine, 150, 178, 12, Color{125, 230, 220, 255});

            const int elapsedSeconds = (int)gGame.levelTimer;
            char timeLine[96];
            if (hudMission.timeLimit > 0.0f) {
                sprintf(timeLine, "TIME: %02d:%02d  |  BONUS TARGET: %02d:%02d",
                        elapsedSeconds / 60, elapsedSeconds % 60,
                        (int)hudMission.timeLimit / 60, (int)hudMission.timeLimit % 60);
            } else {
                sprintf(timeLine, "TIME: %02d:%02d", elapsedSeconds / 60, elapsedSeconds % 60);
            }
            DrawTextShadowRaylib(timeLine, 22, 196, 12, Color{210, 220, 238, 255});

            std::string bonusLine = "BONUS OBJECTIVE: NONE";
            Color bonusColor = Color{150, 165, 185, 255};
            for (const MissionObjective& objective : gGame.missionProgress.objectives) {
                if (objective.type == MissionObjectiveType::ReachDestination ||
                    objective.type == MissionObjectiveType::ReachCheckpoint) continue;
                if (objective.type == MissionObjectiveType::CollectTokens) {
                    bonusLine = std::string("BONUS TOKENS: ") +
                        (objective.complete ? "COMPLETE" : "IN PROGRESS");
                } else {
                    bonusLine = std::string("BONUS: ") + objective.label +
                        (objective.complete ? "  COMPLETE" : "  IN PROGRESS");
                }
                bonusColor = objective.complete ? LIME : Color{220, 205, 150, 255};
                break;
            }
            const int bonusFontSize = 12;
            while (!bonusLine.empty() && MeasureText(bonusLine.c_str(), bonusFontSize) > panelW - 22) {
                bonusLine.pop_back();
            }
            DrawTextShadowRaylib(bonusLine.c_str(), 22, 214, bonusFontSize, bonusColor);
        }

        if (!gGame.message.empty() && gGame.messageTimer > 0.0f) {
            float fade = (gGame.messageTimer < 0.35f) ? clampf(gGame.messageTimer / 0.35f, 0.0f, 1.0f) : 1.0f;
            int messageWidth = MeasureText(gGame.message.c_str(), 24);
            Color msgCol = Color{255, 255, 220, (unsigned char)(fade * 255.0f)};
            DrawTextShadowRaylib(gGame.message.c_str(), gWidth / 2 - messageWidth / 2, 18, 24, msgCol);
        }

        // Dialogue Chemistry Chat Bubble
        if (gGame.chemistryChat.timer > 0.0f) {
            int chatX = gWidth - 350;
            int chatY = gHeight - 100;
            DrawTextShadowRaylib(gGame.chemistryChat.text.c_str(), chatX, chatY, 20, GdiToRaylibColor(gGame.chemistryChat.color));
            const float chatProgress = gGame.chemistryChat.duration > 0.0f
                ? clampf(gGame.chemistryChat.timer / gGame.chemistryChat.duration, 0.0f, 1.0f) : 0.0f;
            DrawRectangle(chatX, chatY + 22, (int)(300 * chatProgress), 2,
                          GdiToRaylibColor(gGame.chemistryChat.color));
        }
    }
    
    if (gGame.phase == Phase::Ready && !storyCinematicActive()) {
        const float reveal = uiClamp01(gUiHomeReveal);
        if (reveal > 0.005f) {
            const float panelX = gWidth * 0.06f;
            const float panelY = gHeight * 0.14f + (1.0f - reveal) * 18.0f;
            const float panelW = gWidth * 0.88f;
            const float panelH = gHeight * 0.70f;
            const Rectangle panel{panelX, panelY, panelW, panelH};
            DrawRectangleRounded(panel, 0.035f, 12, uiFade(Color{7, 14, 24, 226}, reveal));
            DrawRectangleGradientH((int)panelX, (int)panelY, (int)panelW, 4,
                                   uiFade(Color{65, 203, 224, 235}, reveal),
                                   uiFade(Color{239, 176, 87, 215}, reveal));
            DrawRectangleRoundedLines(panel, 0.035f, 12, 1.7f,
                                      uiFade(Color{64, 104, 137, 230}, reveal));

            DrawTextShadowRaylib("ROOFTOP STORY CAMPAIGN", (int)panelX + 34,
                                 (int)panelY + 18, 13,
                                 uiFade(Color{246, 183, 94, 255}, reveal));
            DrawTextShadowRaylib("SKYLINE DUET 3D", (int)panelX + 32,
                                 (int)panelY + 43, 48, uiFade(WHITE, reveal));
            DrawTextShadowRaylib("NAYA  +  SOL     /     TWO RUNNERS. ONE SHARED ROUTE.",
                                 (int)panelX + 36, (int)panelY + 100, 17,
                                 uiFade(Color{135, 208, 226, 255}, reveal));

            if (gResourcePack.connected) {
                const char* packStatus = "HD CITY PACK  /  CONNECTED";
                const int packWidth = MeasureText(packStatus, 13);
                DrawTextShadowRaylib(packStatus, (int)(panelX + panelW - packWidth - 36),
                                     (int)panelY + 20, 13,
                                     uiFade(Color{130, 221, 177, 255}, reveal));
            }

            if (gPlayerProfileSelected) {
                const std::string profileLabel = "PROFILE  /  " + gActivePlayerProfile.playerName +
                    "  /  " + gActiveGameId;
                const int profileWidth = MeasureText(profileLabel.c_str(), 13);
                DrawTextShadowRaylib(profileLabel.c_str(), (gWidth - profileWidth) / 2,
                                     (int)(gHeight * 0.32f) + (int)((1.0f - reveal) * 10.0f),
                                     13, uiFade(Color{154, 214, 185, 255}, reveal));
            }

            const char* description = "Choose a runner, review the route, and set out together.";
            DrawTextShadowRaylib(description,
                (gWidth - MeasureText(description, 17)) / 2,
                (int)(gHeight * 0.385f) + (int)((1.0f - reveal) * 10.0f),
                17, uiFade(Color{178, 195, 214, 255}, reveal));

            const char* labels[] = {
                "ENTER   PLAY CAMPAIGN",
                "C   CUSTOMIZE",
                "K   SKILL TREE",
                "O   AUDIO",
                "H   CONTROLS"
            };
            const Vector2 mouse = GetMousePosition();
            for (int i = 0; i < static_cast<int>(HomeAction::Count); ++i) {
                const HomeAction action = static_cast<HomeAction>(i);
                Rectangle button = homeActionBounds(action);
                button.y += (1.0f - reveal) * 12.0f;
                const bool hovered = CheckCollisionPointRec(mouse, homeActionBounds(action));
                const float hover = updateUiHover(gHomeHoverProgress[i], hovered);
                const bool focused = gGame.homeMenuSelected == i || hovered;
                const Color accent = action == HomeAction::Play || action == HomeAction::Controls
                    ? Color{73, 205, 225, 255} : Color{241, 180, 94, 255};
                drawPremiumUiButton(button, labels[i], focused, hover, reveal, accent,
                                    action == HomeAction::Play ? 19 : 16);
            }
            const char* footer = "UP / DOWN  Navigate     ENTER  Select     WASD  Move     SPACE  Jump     SHIFT  Dash";
            DrawTextShadowRaylib(footer,
                (gWidth - MeasureText(footer, 13)) / 2,
                (int)(gHeight * 0.72f), 13,
                uiFade(Color{145, 166, 188, 255}, reveal));
            const char* profileHint = "F2  Switch player profile";
            DrawTextShadowRaylib(profileHint, (int)panelX + 34,
                                 (int)(panelY + panelH - 26.0f), 12,
                                 uiFade(Color{119, 144, 169, 255}, reveal));
        }
    }
    if (gGame.phase == Phase::Paused || gUiPauseReveal > 0.01f) {
        drawPauseMenuOverlay();
    }
    if (gGame.phase == Phase::Won) {
        DrawRectangle(0, 0, gWidth, gHeight, Color{5, 8, 14, 218});
        const float panelX = 44.0f;
        const float panelY = 28.0f;
        const float panelW = (float)gWidth - panelX * 2.0f;
        const float panelH = (float)gHeight - panelY * 2.0f;
        const Rectangle panel = {panelX, panelY, panelW, panelH};
        DrawRectangleRounded(panel, 0.035f, 12, Color{13, 19, 29, 250});
        DrawRectangleGradientV((int)panelX, (int)panelY, (int)panelW, 7,
                               Color{255, 190, 82, 245}, Color{73, 197, 231, 180});
        DrawRectangleRoundedLines(panel, 0.035f, 12, 2.0f, Color{60, 92, 122, 230});

        const char* title = "MISSION COMPLETED";
        const int titleW = MeasureText(title, 40);
        DrawTextShadowRaylib(title, gWidth / 2 - titleW / 2, 52, 40, WHITE);
        const LevelDef& completedMission = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel];
        char missionNameLine[160];
        sprintf(missionNameLine, "SEASON %d  /  MISSION %02d   |   %s   |   %s",
                gGame.currentSeason + 1, gGame.currentLevel + 1, completedMission.name.c_str(),
                getMissionDifficultyName(gGame.currentSeason, gGame.currentLevel));
        const int missionNameWidth = MeasureText(missionNameLine, 18);
        DrawTextShadowRaylib(missionNameLine, gWidth / 2 - missionNameWidth / 2,
                             105, 18, Color{190, 215, 245, 255});

        // Draw five-point stars with earned and unearned colors; stagger the
        // subtle pulse so the rating reads clearly without delaying results.
        const int earnedStars = std::max(1, std::min(3, gGame.completionStars));
        const float starY = 176.0f;
        for (int star = 0; star < 3; ++star) {
            const float centerX = (float)gWidth * 0.5f + (float)(star - 1) * 78.0f;
            const float pulse = star < earnedStars
                ? 1.0f + 0.06f * std::sin(gGame.time * 3.2f - (float)star * 0.55f) : 1.0f;
            const float outerRadius = 33.0f * pulse;
            const float innerRadius = outerRadius * 0.46f;
            Vector2 points[12];
            points[0] = Vector2{centerX, starY};
            for (int point = 0; point < 10; ++point) {
                const float angle = -PI * 0.5f + (float)point * PI / 5.0f;
                const float radius = (point % 2 == 0) ? outerRadius : innerRadius;
                points[point + 1] = Vector2{centerX + std::cos(angle) * radius,
                                             starY + std::sin(angle) * radius};
            }
            points[11] = points[1];
            const Color starFill = star < earnedStars
                ? Color{255, 191, 76, 255} : Color{44, 55, 70, 255};
            const Color starLine = star < earnedStars
                ? Color{255, 226, 151, 255} : Color{82, 101, 122, 255};
            DrawTriangleFan(points, 12, starFill);
            for (int point = 1; point <= 10; ++point) {
                DrawLineV(points[point], points[point + 1], starLine);
            }
        }
        char ratingLine[48];
        sprintf(ratingLine, "%d / 3 STARS EARNED", earnedStars);
        const int ratingWidth = MeasureText(ratingLine, 14);
        DrawTextShadowRaylib(ratingLine, gWidth / 2 - ratingWidth / 2, 218, 14,
                             Color{211, 222, 237, 255});

        const MissionResultSnapshot& result = gMissionResult;
        const float routeDistance = result.valid ? (float)std::max(0.0, result.distance)
            : MissionManager::ProgressDistance(gGame.missionProgress);
        const float targetDistance = result.valid ? result.targetDistance : completedMission.finishX;
        const double completionTime = result.valid ? result.completionTime : std::max(0.0f, gGame.levelTimer);
        const int finalScore = result.valid ? result.score : gScore;
        const int finalTokens = result.valid ? result.tokens : gGame.missionProgress.tokensCollected;
        const long totalCentiseconds = (long)std::lround(std::max(0.0, completionTime) * 100.0);
        const long totalSeconds = totalCentiseconds / 100;
        const long totalMinutes = totalSeconds / 60;
        char timeBuf[32];
        sprintf(timeBuf, "%02ld:%02ld.%02ld", totalMinutes, totalSeconds % 60,
                totalCentiseconds % 100);
        char distanceBuf[48];
        if (std::isfinite(targetDistance) && targetDistance > 0.0f) {
            sprintf(distanceBuf, "%.0f / %.0f m", routeDistance, targetDistance);
        } else {
            sprintf(distanceBuf, "%.0f m / N/A", routeDistance);
        }
        char scoreBuf[48];
        sprintf(scoreBuf, "%d", finalScore);
        char tokensBuf[48];
        sprintf(tokensBuf, "%d", finalTokens);
        const char* statLabels[] = {"GAMEPLAY TIME", "FINAL DISTANCE", "TOTAL SCORE", "TOKENS"};
        const char* statValues[] = {timeBuf, distanceBuf, scoreBuf, tokensBuf};
        const Color statColors[] = {
            Color{235, 243, 255, 255}, Color{116, 218, 235, 255},
            Color{255, 205, 105, 255}, Color{255, 226, 151, 255}
        };
        const float cardGap = 12.0f;
        const float cardW = std::min(250.0f, (panelW - 88.0f - cardGap * 3.0f) / 4.0f);
        const float cardsTotalW = cardW * 4.0f + cardGap * 3.0f;
        const float cardsStartX = ((float)gWidth - cardsTotalW) * 0.5f;
        for (int stat = 0; stat < 4; ++stat) {
            const float cardX = cardsStartX + (float)stat * (cardW + cardGap);
            const Rectangle card = {cardX, 244.0f, cardW, 86.0f};
            DrawRectangleRounded(card, 0.12f, 8, Color{21, 31, 44, 245});
            DrawRectangleRoundedLines(card, 0.12f, 8, 1.0f, Color{57, 79, 101, 230});
            const int valueWidth = MeasureText(statValues[stat], 26);
            DrawTextShadowRaylib(statValues[stat], (int)(cardX + (cardW - valueWidth) * 0.5f),
                                 254, 26, statColors[stat]);
            const int labelWidth = MeasureText(statLabels[stat], 12);
            DrawTextShadowRaylib(statLabels[stat], (int)(cardX + (cardW - labelWidth) * 0.5f),
                                 301, 12, Color{142, 166, 190, 255});
        }

        std::string personalBestLine;
        Color personalBestColor = Color{158, 178, 198, 255};
        const skyline::MissionRecordSummary* displayedRecord = nullptr;
        if (result.persistenceVerified) displayedRecord = &result.savedRun.personalBest;
        else if (result.previousRecordRead) displayedRecord = &result.previousRecord;
        if (result.persistenceVerified && result.personalBestImproved) {
            personalBestLine = "NEW PERSONAL BEST";
            personalBestColor = Color{255, 218, 122, 255};
        } else if (gPendingCampaignCompletion.active) {
            personalBestLine = "PERSONAL BEST WILL BE SHOWN AFTER SAVE VERIFICATION";
            personalBestColor = Color{255, 170, 145, 255};
        } else if (displayedRecord && displayedRecord->completionCount > 0) {
            personalBestLine = "PERSONAL BEST";
        } else if (result.persistenceVerified) {
            personalBestLine = "FIRST COMPLETION  |  PERSONAL RECORD SAVED";
            personalBestColor = Color{170, 232, 196, 255};
        } else {
            personalBestLine = "PERSONAL BEST COULD NOT BE VERIFIED";
            personalBestColor = Color{255, 170, 145, 255};
        }
        if (displayedRecord && displayedRecord->completionCount > 0) {
            const long bestCentiseconds = (long)std::lround(std::max(0.0, displayedRecord->bestCompletionTime) * 100.0);
            char bestTimeBuf[32];
            sprintf(bestTimeBuf, "%02ld:%02ld.%02ld", bestCentiseconds / 6000,
                    (bestCentiseconds / 100) % 60, bestCentiseconds % 100);
            char bestLine[160];
            sprintf(bestLine, "PERSONAL BEST  |  %d STARS  |  %s  |  %d TOKENS  |  %d PTS",
                    displayedRecord->bestStars, bestTimeBuf,
                    displayedRecord->bestCollectibles, displayedRecord->bestScore);
            if (result.persistenceVerified && result.personalBestImproved) {
                personalBestLine += "  |  ";
                personalBestLine += bestLine;
            } else {
                personalBestLine = bestLine;
            }
        }
        const int personalBestWidth = MeasureText(personalBestLine.c_str(), 13);
        DrawTextShadowRaylib(personalBestLine.c_str(), gWidth / 2 - personalBestWidth / 2,
                             336, 13, personalBestColor);

        const int checkpointTarget = std::max(0, (int)gCheckpoints.size() - 1);
        const int finalCheckpoints = result.valid ? result.checkpoints : gGame.missionProgress.checkpointsReached;
        const int finalCheckpointTarget = result.valid ? result.checkpointTarget : checkpointTarget;
        const int finalSyncLeaps = result.valid ? result.syncLeaps : gGame.syncLeapCount;
        char distanceLine[96];
        if (std::isfinite(targetDistance) && targetDistance > 0.0f) {
            sprintf(distanceLine, "DISTANCE OBJECTIVE  %.0f / %.0f m  COMPLETE", routeDistance, targetDistance);
        } else {
            sprintf(distanceLine, "DISTANCE OBJECTIVE  TARGET UNAVAILABLE");
        }
        char checkpointLine[96];
        sprintf(checkpointLine, "CHECKPOINTS  %d / %d  |  SYNC LEAPS  %d",
                std::min(finalCheckpoints, finalCheckpointTarget), finalCheckpointTarget, finalSyncLeaps);
        const bool destinationComplete = gGame.missionProgress.destinationReached;
        const std::string requiredLine = distanceLine;
        std::string bonusLine = "BONUS OBJECTIVE  NONE";
        bool bonusObjectiveComplete = false;
        for (const MissionObjective& objective : gGame.missionProgress.objectives) {
            if (objective.type == MissionObjectiveType::ReachDestination ||
                objective.type == MissionObjectiveType::ReachCheckpoint) continue;
            bonusObjectiveComplete = objective.complete;
            bonusLine = std::string("BONUS OBJECTIVE  ") +
                (bonusObjectiveComplete ? "COMPLETE" : "NOT COMPLETED");
            break;
        }
        DrawLine((int)(panelX + 38.0f), 348, (int)(panelX + panelW - 38.0f), 348,
                 Color{46, 64, 82, 255});
        const int objectiveY[] = {362, 389, 416};
        const Color objectiveColors[] = {
            destinationComplete ? LIME : Color{255, 150, 136, 255},
            Color{125, 220, 220, 255},
            bonusLine == "BONUS OBJECTIVE  NONE" ? Color{177, 191, 208, 255} :
                (bonusObjectiveComplete ? LIME : Color{177, 191, 208, 255})
        };
        const std::string resultLines[] = {requiredLine, checkpointLine, bonusLine};
        for (int line = 0; line < 3; ++line) {
            const int lineWidth = MeasureText(resultLines[line].c_str(), 15);
            DrawTextShadowRaylib(resultLines[line].c_str(), gWidth / 2 - lineWidth / 2,
                                 objectiveY[line], 15, objectiveColors[line]);
        }

        const char* rewardText = gGame.missionProgress.rewardGrantedThisRun
            ? "MISSION REWARD: +50 TOKENS" : "MISSION REWARD: ONE-TIME REWARD ALREADY CLAIMED";
        const int rewardW = MeasureText(rewardText, 14);
        DrawTextShadowRaylib(rewardText, gWidth / 2 - rewardW / 2, 444, 14, GOLD);
        std::string unlockText = gGame.missionProgress.unlockedMissionName.empty()
            ? "REPLAY ANY UNLOCKED MISSION TO IMPROVE YOUR BEST TIME"
            : "NEW MISSION UNLOCKED: " + gGame.missionProgress.unlockedMissionName;
        const int unlockW = MeasureText(unlockText.c_str(), 13);
        DrawTextShadowRaylib(unlockText.c_str(), gWidth / 2 - unlockW / 2,
                             464, 13, gGame.missionProgress.unlockedMissionName.empty() ? SKYBLUE : LIME);
        const bool hasOptionalStoryChoice = gGame.storyChoiceActive && !gPendingCampaignCompletion.active &&
            isStoryMission(gGame.currentSeason, gGame.currentLevel) &&
            gGame.storyChapter >= 0 && gGame.storyChapter < STORY_CHOICE_COUNT &&
            gGame.storyChoice[gGame.storyChapter] == -1;
        if (hasOptionalStoryChoice) {
            const StoryChapter& chapter = currentStoryChapter();
            const int promptWidth = MeasureText(chapter.choicePrompt.c_str(), 14);
            DrawTextShadowRaylib(chapter.choicePrompt.c_str(), gWidth / 2 - promptWidth / 2,
                                 482, 14, Color{196, 207, 223, 255});
            const std::string choiceLabels[] = {chapter.choiceA, chapter.choiceB};
            const Color choiceColors[] = {Color{255, 170, 190, 255}, Color{130, 223, 216, 255}};
            const Vector2 mouse = GetMousePosition();
            for (int choice = 0; choice < 2; ++choice) {
                const Rectangle bounds = missionResultStoryChoiceBounds(choice);
                const bool hovered = CheckCollisionPointRec(mouse, bounds);
                DrawRectangleRounded(bounds, 0.10f, 6,
                    hovered ? Color{48, 74, 100, 255} : Color{25, 39, 54, 245});
                DrawRectangleRoundedLines(bounds, 0.10f, 6, hovered ? 2.5f : 1.0f,
                    hovered ? SKYBLUE : Color{66, 91, 116, 255});
                std::string label = choiceLabels[choice];
                while (!label.empty() && MeasureText(label.c_str(), 13) > bounds.width - 18.0f) {
                    label.pop_back();
                }
                DrawTextShadowRaylib(label.c_str(),
                    (int)(bounds.x + (bounds.width - MeasureText(label.c_str(), 13)) * 0.5f),
                    (int)(bounds.y + 12.0f), 13, choiceColors[choice]);
            }
        }
        int nextSeason = -1;
        int nextLevel = -1;
        const bool hasNextMission = findNextCampaignMission(gGame.currentSeason, gGame.currentLevel,
                                                             nextSeason, nextLevel);
        if (gPendingCampaignCompletion.active) {
            const char* saveError = "DATABASE SAVE FAILED — PRESS Y TO RETRY";
            const int saveErrorWidth = MeasureText(saveError, 20);
            DrawTextShadowRaylib(saveError, gWidth / 2 - saveErrorWidth / 2,
                                 472, 20, Color{255, 140, 130, 255});
            if (!gGame.message.empty()) {
                const int detailWidth = MeasureText(gGame.message.c_str(), 14);
                const int clippedX = std::max(18, (gWidth - detailWidth) / 2);
                DrawTextShadowRaylib(gGame.message.c_str(), clippedX,
                                     493, 14, Color{230, 190, 180, 255});
            }
        } else {
            const char* resultActions[] = {
                hasNextMission ? "C  NEXT MISSION" : "C  FINISH / HOME",
                "R  RESTART MISSION",
                "ENTER  MISSION SELECT"
            };
            const Vector2 mouse = GetMousePosition();
            for (int action = 0; action < 3; ++action) {
                const Rectangle bounds = missionResultActionBounds(action);
                const bool hovered = CheckCollisionPointRec(mouse, bounds);
                DrawRectangleRounded(bounds, 0.12f, 8,
                                     hovered ? Color{42, 90, 128, 255} : Color{26, 56, 82, 255});
                DrawRectangleRoundedLines(bounds, 0.12f, 8, hovered ? 3.0f : 2.0f,
                                          hovered ? SKYBLUE : Color{76, 132, 174, 255});
                const int labelWidth = MeasureText(resultActions[action], 18);
                DrawTextShadowRaylib(resultActions[action],
                                     (int)(bounds.x + (bounds.width - labelWidth) * 0.5f),
                                     (int)(bounds.y + 17.0f), 18, WHITE);
            }
            const char* resultHint = "Click an action or use C / R / ENTER. Story choice is optional.";
            const int hintWidth = MeasureText(resultHint, 13);
            DrawTextShadowRaylib(resultHint, gWidth / 2 - hintWidth / 2,
                                 616, 13, Color{142, 163, 187, 255});
        }
    }

    // Draw transition overlay (fade / simple crossfade) with easing
    if (gTransition.active) {
        float a = 0.0f;
        if (gTransition.duration <= 0.0f) {
            a = 1.0f;
        } else {
            float raw = 1.0f - (gTransition.timer / gTransition.duration); // 0->1 during a stage
            if (gTransition.stage == 0) {
                // outward: alpha ramps up 0->1
                a = easeInOutCubic(raw);
            } else {
                // inward: alpha ramps down 1->0 (use reversed curve)
                a = easeInOutCubic(1.0f - raw);
            }
        }
        unsigned char aa = (unsigned char)(clampf(a, 0.0f, 1.0f) * 255.0f);
        DrawRectangle(0, 0, gWidth, gHeight, Color{0, 0, 0, aa});
    }
    drawStoryCinematicOverlay();
    drawWorldSimulationDiagnosticsOverlay();
    drawWorldSimulationMissionEventFeedback();
    drawWorldSimulationInteractionPrompt();

    EndDrawing();
}
