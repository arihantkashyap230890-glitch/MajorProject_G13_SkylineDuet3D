// CAMERA MANAGEMENT
// ============================================================================
static bool surfaceAt(float x, float z, SurfaceHit& hit, float margin, int* platformIdx = nullptr, int* obstacleIdx = nullptr);
static Vec3 avoidCameraCollision(const Vec3& desired, const Vec3& focus, float clearance) {
    const int samples = 14;
    Vec3 safePos = desired;
    SurfaceHit hit;
    for (int i = 1; i <= samples; ++i) {
        float t = (float)i / (float)samples;
        Vec3 probe = lerpVec(focus, desired, t);
        if (surfaceAt(probe.x, probe.z, hit, 0.0f) && probe.y < hit.top + clearance) {
            // A blocker very close behind the focus can occur before 15% of
            // the sweep.  Do not force the fallback beyond that blocker;
            // collapsing to the focus is preferable to clipping through it.
            float safeT = clampf(t - 0.12f, 0.0f, 1.0f);
            safePos = lerpVec(focus, desired, safeT);
            if (safePos.y < hit.top + clearance && safePos.y < focus.y + 3.0f) {
                safePos.y = std::min(focus.y + 3.0f, hit.top + clearance);
            }
            break;
        }
    }
    return safePos;
}

static GameCamera makeCamera(float dt) {
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    static bool vehicleCameraWasActive = false;
    static Vec3 smoothVehicleCamPos = {0, 0, 0};
    static Vec3 smoothVehicleCamTarget = {0, 0, 0};
    const bool useVehicleCamera = gGame.inVehicle && gGame.gtaMode &&
        gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size();

    if (!useVehicleCamera && vehicleCameraWasActive) {
        // Hand the last vehicle-camera pose back to the gameplay camera so
        // exiting a vehicle does not resume from stale pre-entry coordinates.
        gCamPos = smoothVehicleCamPos;
        gCamTarget = smoothVehicleCamTarget;
        vehicleCameraWasActive = false;
    }

    GameCamera storyCamera;
    if (getStoryCamera(storyCamera)) {
        // Keep the follow rig synchronized while authored shots own the view.
        // Gameplay then eases from the final story pose instead of an old menu
        // or pre-cutscene camera position.
        gCamPos = storyCamera.position;
        gCamTarget = storyCamera.target;
        gCameraNeedsReset = false;
        vehicleCameraWasActive = false;
        return storyCamera;
    }

    if (useVehicleCamera) {
        StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];
        float ch = cosf(v.heading), sh = sinf(v.heading);

        float speedRatio = clampf(std::fabs(v.speed) / 45.0f, 0.0f, 1.2f);
        Vec3 targetPos = {v.position.x - ch * (12.0f + speedRatio * 5.0f), v.position.y + (5.0f + speedRatio * 2.0f), v.position.z - sh * (12.0f + speedRatio * 5.0f)};
        Vec3 targetFocus = {v.position.x + ch * 6.0f, v.position.y + 1.0f, v.position.z + sh * 6.0f};
        if (!vehicleCameraWasActive) {
            // Preserve the current view on entry, or seed directly at the
            // vehicle pose after a full camera reset. Never lerp from origin.
            if (gCameraNeedsReset) {
                smoothVehicleCamPos = targetPos;
                smoothVehicleCamTarget = targetFocus;
            } else {
                smoothVehicleCamPos = gCamPos;
                smoothVehicleCamTarget = gCamTarget;
            }
            gCameraNeedsReset = false;
            vehicleCameraWasActive = true;
        }

        const float vehicleFollow = 1.0f - expf(-8.0f * dt);
        smoothVehicleCamPos = lerpVec(smoothVehicleCamPos, targetPos, vehicleFollow);
        smoothVehicleCamTarget = lerpVec(smoothVehicleCamTarget, targetFocus, vehicleFollow);

        GameCamera camera;
        camera.position = smoothVehicleCamPos;
        camera.target = smoothVehicleCamTarget;
        camera.forward = normalize(sub(camera.target, camera.position));
        camera.right = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
        camera.up = normalize(cross(camera.forward, camera.right));

        const float impact = sqrtf(clampf(gGame.screenShake, 0.0f, 1.0f));
        if (impact > 0.001f) {
            const float phase = gGame.time;
            Vec3 offset = add(mul(camera.right, sinf(phase * 31.0f) * 0.065f * impact),
                              mul(camera.up, sinf(phase * 47.0f + 0.9f) * 0.042f * impact));
            camera.position = add(camera.position, offset);
            camera.target = add(camera.target, mul(offset, 0.18f));
        }
        
        float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.75f;
        camera.focal = baseFocal * (1.0f - speedRatio * 0.22f);
        return camera;
    }

    if (gGame.isFPSMode && gGame.phase == Phase::Running) {
        float heightMult = 1.0f;
        if (lead.bodyType == BODY_TALL) heightMult = 1.2f;
        if (lead.slideTimer > 0.0f) heightMult *= 0.48f;

        float headY = 1.65f * heightMult;
        float bobY = 0.0f;
        float bobZ = 0.0f;
        float tilt = 0.0f;

        // Physical movement simulation
        if (lead.grounded && std::fabs(lead.velocity.x) > 1.0f) {
            float bobFreq = std::fabs(lead.velocity.x) * 0.85f;
            float bobAmp = 0.065f * clampf(std::fabs(lead.velocity.x) / 15.0f, 0.0f, 1.2f);
            bobY = std::abs(std::sin(gGame.time * bobFreq)) * bobAmp;
            bobZ = std::sin(gGame.time * bobFreq * 0.5f) * bobAmp * 0.5f;
            tilt = std::sin(gGame.time * bobFreq * 0.5f) * 0.02f;
        }
        
        // Landing impact compression
        if (lead.landTimer > 0.0f) {
            float landFactor = lead.landTimer / 0.22f;
            bobY -= 0.35f * landFactor * landFactor;
        }

        // Lean into turns and slides
        tilt += -lead.velocity.z * 0.018f;
        if (lead.slideTimer > 0.0f) tilt += lead.facing * 0.04f;

        Vec3 headPos = { lead.position.x, lead.position.y + headY + bobY, lead.position.z + bobZ };
        // Offset slightly forward to avoid model clipping
        headPos.x += lead.facing * 0.4f;

        GameCamera camera;
        camera.position = headPos;
        camera.target = { headPos.x + lead.facing * 20.0f, headPos.y - 0.15f, headPos.z };
        camera.forward = normalize(sub(camera.target, camera.position));

        Vec3 baseRight = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
        Vec3 baseUp = normalize(cross(camera.forward, baseRight));
        float c = std::cos(tilt);
        float s = std::sin(tilt);
        camera.right = add(mul(baseRight, c), mul(baseUp, s));
        camera.up = add(mul(baseRight, -s), mul(baseUp, c));

        const float impact = sqrtf(clampf(gGame.screenShake, 0.0f, 1.0f));
        if (impact > 0.001f) {
            const float phase = gGame.time;
            Vec3 offset = add(mul(camera.right, sinf(phase * 29.0f) * 0.032f * impact),
                              mul(camera.up, sinf(phase * 43.0f + 0.7f) * 0.024f * impact));
            camera.position = add(camera.position, offset);
            camera.target = add(camera.target, mul(offset, 0.15f));
        }

        float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.75f;
        float speedRatio = clampf((std::fabs(lead.velocity.x) - 16.0f) / 24.0f, 0.0f, 1.2f);
        if (lead.dashTimer > 0.0f || lead.vaultTimer > 0.0f) gBoostFOV = lerpf(gBoostFOV, 0.90f, 1.0f - expf(-10.0f * dt));
        else gBoostFOV = lerpf(gBoostFOV, 1.0f, 1.0f - expf(-6.0f * dt));
        camera.focal = baseFocal * gBoostFOV * (1.0f - speedRatio * 0.06f);

        return camera;
    }

    const float travelFacing = lead.facing >= 0.0f ? 1.0f : -1.0f;
    float speedLead = 18.0f + clampf(std::fabs(lead.velocity.x), 0.0f, 24.0f) * 0.16f;
    float speedBias = clampf(std::fabs(lead.velocity.x) / 22.0f, 0.0f, 1.0f);
    float parkourLift = clampf(lead.velocity.y * 0.14f, -1.0f, 1.0f);
    float framingOffset = clampf(lead.velocity.z * 0.65f, -1.4f, 1.4f);
    float actionHeight = (lead.vaultTimer > 0.0f) ? 0.28f : 0.0f;
    float slideDrop = (lead.slideTimer > 0.0f) ? -0.72f : 0.0f;

    Vec3 targetBase = Vec3{
        lead.position.x + travelFacing * (speedLead + speedBias * 2.2f),
        lead.position.y + 1.3f + parkourLift * 0.15f + actionHeight - std::max(0.0f, slideDrop * 0.7f),
        lead.position.z + lead.velocity.z * 0.14f + framingOffset * 0.08f
    };

    Vec3 posBase = Vec3{
        lead.position.x - travelFacing * (gCameraDistance - speedBias * 1.8f),
        lead.position.y + gCameraHeight + clampf(std::fabs(lead.velocity.x) - 18.0f, 0.0f, 8.0f) * 0.02f + actionHeight + slideDrop,
        lead.position.z + lead.velocity.z * 0.09f
    };
    if (!lead.grounded) {
        posBase.y += clampf(lead.velocity.y * 0.05f, -0.35f, 0.55f);
        if (lead.velocity.y < -4.0f) {
            float fallLook = clampf((-lead.velocity.y - 4.0f) * 0.05f, 0.0f, 0.62f);
            targetBase.y -= fallLook;
            posBase.y += fallLook * 0.18f;
        } else {
            targetBase.y += 0.20f;
        }
    }

    if (gGame.phase == Phase::Ready) {
        float rot = gGame.time * 0.35f;
        posBase = Vec3{ lead.position.x + std::cos(rot) * 16.0f, lead.position.y + 8.5f, lead.position.z + std::sin(rot) * 16.0f };
        targetBase = Vec3{ lead.position.x, lead.position.y + 2.0f, lead.position.z };
    }

    if (lead.slideTimer > 0.0f) {
        posBase.y -= 0.9f;
        targetBase.y -= 0.32f;
        targetBase.z += lead.facing * 0.38f;
    }

    if (gCameraNeedsReset) {
        gCamPos = posBase;
        gCamTarget = targetBase;
        gSmoothedActionFOV = 1.0f;
        gCameraOrbitYaw = 0.0f;
        gCameraOrbitPitch = 0.0f;
        gCameraNeedsReset = false;
    }

    float cameraPolish = (gResourcePack.connected ? 1.12f : 1.0f) * gCameraSensitivity;
    float speedRatio = clampf((std::fabs(lead.velocity.x) - 12.0f) / 26.0f, 0.0f, 1.0f);
    float followLerpX = 1.0f - expf(-(10.0f + speedRatio * 3.5f) * cameraPolish * dt);
    float followLerpY = 1.0f - expf(-(8.0f + speedRatio * 2.2f) * cameraPolish * dt);
    float followLerpZ = 1.0f - expf(-(8.0f + speedRatio * 2.8f) * cameraPolish * dt);

    gCamPos.x = lerpf(gCamPos.x, posBase.x, followLerpX);
    gCamPos.y = lerpf(gCamPos.y, posBase.y, followLerpY);
    gCamPos.z = lerpf(gCamPos.z, posBase.z, followLerpZ);

    gCamTarget.x = lerpf(gCamTarget.x, targetBase.x, 1.0f - expf(-(11.0f + speedRatio * 3.0f) * cameraPolish * dt));
    gCamTarget.y = lerpf(gCamTarget.y, targetBase.y, 1.0f - expf(-(9.0f + speedRatio * 2.0f) * cameraPolish * dt));
    gCamTarget.z = lerpf(gCamTarget.z, targetBase.z, 1.0f - expf(-(9.0f + speedRatio * 2.4f) * cameraPolish * dt));

    gCamTiltTarget = 0.0f;

    if (lead.grounded && std::fabs(lead.velocity.x) > 5.0f) {
        float bobFreq = std::fabs(lead.velocity.x) * 0.70f;
        float bobAmp = 0.01f * clampf(std::fabs(lead.velocity.x) / 17.5f, 0.0f, 1.5f);
        float speedPulse = clampf((std::fabs(lead.velocity.x) - 14.0f) / 14.0f, 0.0f, 1.0f);
        gCamBobY = std::abs(std::sin(gGame.time * bobFreq)) * bobAmp * (gResourcePack.connected ? 0.82f : 1.0f);
        gCamTiltTarget = std::sin(gGame.time * bobFreq * 0.5f) * (0.002f + 0.002f * speedPulse);
    } else {
        gCamBobY = lerpf(gCamBobY, 0.0f, 1.0f - expf(-6.0f * dt));
    }

    if (lead.landTimer > 0.0f) {
        float landFactor = lead.landTimer / 0.22f;
        gCamBobY -= 0.10f * landFactor * landFactor;
        gCamTiltTarget += std::sin(lead.landTimer * 45.0f) * 0.012f * landFactor;
    }

    if (lead.slideTimer > 0.0f) {
        gCamTiltTarget += lead.facing * 0.024f;
    }

    gCamTiltTarget += clampf(lead.velocity.y * 0.003f, -0.018f, 0.018f);
    if (lead.vaultTimer > 0.0f || !lead.grounded) {
        gCamTiltTarget -= 0.008f;
    }

    if (std::fabs(lead.velocity.x) > 18.0f || lead.dashTimer > 0.0f) {
        float swayFreq = 4.0f;
        float swayIntensity = clampf((std::fabs(lead.velocity.x) - 15.0f) / 15.0f, 0.0f, 1.0f);
        gCamSwayZ = std::sin(gGame.time * swayFreq) * 0.024f * swayIntensity;
        gCamSwayY = std::cos(gGame.time * swayFreq * 2.0f) * 0.010f * swayIntensity;
        gCamTiltTarget += std::sin(gGame.time * swayFreq) * 0.004f * swayIntensity;
        if (lead.dashTimer > 0.0f) {
            gCamTiltTarget += std::sin(gGame.time * 30.0f) * 0.002f;
        }
    } else {
        gCamSwayZ = lerpf(gCamSwayZ, 0.0f, 1.0f - expf(-6.0f * dt));
        gCamSwayY = lerpf(gCamSwayY, 0.0f, 1.0f - expf(-6.0f * dt));
    }

    if (std::fabs(lead.velocity.z) > 0.1f) {
        gCamTiltTarget += -lead.velocity.z * 0.007f;
    }

    gCamTilt = lerpf(gCamTilt, gCamTiltTarget, 1.0f - expf(-(8.0f * cameraPolish) * dt));

    GameCamera camera;
    Vec3 desiredCamPos = add(gCamPos, Vec3{ 0.0f, gCamBobY + gCamSwayY, gCamSwayZ });
    if (gGame.phase == Phase::Running && IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
        Vector2 mouseDelta = GetMouseDelta();
        gCameraOrbitYaw = clampf(gCameraOrbitYaw - mouseDelta.x * 0.0022f, -0.52f, 0.52f);
        gCameraOrbitPitch = clampf(gCameraOrbitPitch + mouseDelta.y * 0.0016f, -0.16f, 0.14f);
    } else if (gGame.phase != Phase::Ready) {
        gCameraOrbitYaw = lerpf(gCameraOrbitYaw, 0.0f, 1.0f - expf(-3.5f * dt));
        gCameraOrbitPitch = lerpf(gCameraOrbitPitch, 0.0f, 1.0f - expf(-3.5f * dt));
    }
    if (std::fabs(gCameraOrbitYaw) > 0.0001f || std::fabs(gCameraOrbitPitch) > 0.0001f) {
        Vec3 offset = sub(desiredCamPos, gCamTarget);
        float yawCos = cosf(gCameraOrbitYaw);
        float yawSin = sinf(gCameraOrbitYaw);
        float horizontalX = offset.x * yawCos - offset.z * yawSin;
        float horizontalZ = offset.x * yawSin + offset.z * yawCos;
        float horizontalLength = sqrtf(horizontalX * horizontalX + horizontalZ * horizontalZ);
        float pitchCos = cosf(gCameraOrbitPitch);
        desiredCamPos.x = gCamTarget.x + horizontalX * pitchCos;
        desiredCamPos.z = gCamTarget.z + horizontalZ * pitchCos;
        desiredCamPos.y = gCamTarget.y + offset.y + sinf(gCameraOrbitPitch) * horizontalLength;
    }
    // Deterministic trauma shake gives landings, pulses, and explosions a
    // tactile hit without the noisy random jitter that made the follow camera
    // look unstable. Apply it before collision resolution so it cannot shove
    // the lens through rooftop geometry.
    Vec3 shakeTarget = gCamTarget;
    const float impact = sqrtf(clampf(gGame.screenShake, 0.0f, 1.0f));
    if (impact > 0.001f) {
        Vec3 preShakeForward = normalize(sub(gCamTarget, desiredCamPos));
        Vec3 preShakeRight = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, preShakeForward));
        Vec3 preShakeUp = normalize(cross(preShakeForward, preShakeRight));
        const float phase = gGame.time;
        Vec3 shakeOffset = add(mul(preShakeRight, sinf(phase * 29.0f) * 0.085f * impact),
                               add(mul(preShakeUp, sinf(phase * 47.0f + 0.7f) * 0.055f * impact),
                                   mul(preShakeForward, sinf(phase * 19.0f + 1.8f) * 0.028f * impact)));
        desiredCamPos = add(desiredCamPos, shakeOffset);
        shakeTarget = add(shakeTarget, mul(shakeOffset, 0.16f));
    }
    camera.position = avoidCameraCollision(desiredCamPos, shakeTarget, gCameraCollisionClearance + 0.12f + clampf(speedRatio * 0.12f, 0.0f, 0.20f));
    camera.target = shakeTarget;
    camera.forward = normalize(sub(camera.target, camera.position));

    Vec3 baseRight = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
    Vec3 baseUp = normalize(cross(camera.forward, baseRight));
    float c = std::cos(gCamTilt);
    float s = std::sin(gCamTilt);
    camera.right = add(mul(baseRight, c), mul(baseUp, s));
    camera.up = add(mul(baseRight, -s), mul(baseUp, c));

    float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.94f;
    float fovSpeedRatio = clampf((std::fabs(lead.velocity.x) - 16.0f) / 24.0f, 0.0f, 1.2f);
    float fovParkourRatio = clampf((std::fabs(lead.velocity.y) + std::fabs(lead.velocity.z)) / 24.0f, 0.0f, 1.0f);

    if (lead.dashTimer > 0.0f || lead.vaultTimer > 0.0f) {
        gBoostFOV = lerpf(gBoostFOV, 0.90f, 1.0f - expf(-10.0f * dt));
    } else {
        gBoostFOV = lerpf(gBoostFOV, 1.0f, 1.0f - expf(-6.0f * dt));
    }

    float actionFOVTarget = 1.0f - fovSpeedRatio * 0.06f - fovParkourRatio * 0.025f;
    gSmoothedActionFOV = lerpf(gSmoothedActionFOV, actionFOVTarget, 1.0f - expf(-8.0f * dt));
    float finalFocal = baseFocal * gBoostFOV * clampf(gSmoothedActionFOV, 0.88f, 1.0f);

    if (gNearMissTimer > 0.0f) {
        float zoomFactor = std::sin((gNearMissTimer / 0.45f) * PI) * 0.045f;
        finalFocal *= (1.0f + zoomFactor);
    }

    camera.focal = finalFocal;
    return camera;
}

// ============================================================================
