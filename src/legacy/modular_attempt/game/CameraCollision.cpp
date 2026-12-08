#include "SkylineGame.h"

GameCamera SkylineGame::makeCamera() {
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;

    if (gGame.inVehicle && gGame.gtaMode && gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size()) {
        StreetVehicle& v = gStreetVehicles[gGame.vehicleIndex];
        float ch = cosf(v.heading), sh = sinf(v.heading);
        GameCamera camera;
        camera.position = Vec3{v.position.x - ch * 12.0f, v.position.y + 6.5f, v.position.z - sh * 12.0f};
        camera.target = Vec3{v.position.x + ch * 8.0f, v.position.y + 1.2f, v.position.z + sh * 8.0f};
        camera.forward = normalize(sub(camera.target, camera.position));
        camera.right = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
        camera.up = normalize(cross(camera.forward, camera.right));
        float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.72f;
        float speedRatio = clampf(std::fabs(v.speed) / 35.0f, 0.0f, 1.0f);
        camera.focal = baseFocal * (1.0f - speedRatio * 0.15f);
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

        float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.75f;
        float speedRatio = clampf((std::fabs(lead.velocity.x) - 16.0f) / 24.0f, 0.0f, 1.2f);
        if (lead.dashTimer > 0.0f || lead.vaultTimer > 0.0f) gBoostFOV = lerpf(gBoostFOV, 0.75f, 0.22f);
        else gBoostFOV = lerpf(gBoostFOV, 1.0f, 0.12f);
        camera.focal = baseFocal * gBoostFOV * (1.0f - speedRatio * 0.18f);

        return camera;
    }

    Vec3 targetBase = Vec3{ lead.position.x + 18.0f, lead.position.y + 1.2f, lead.position.z };
    Vec3 posBase = Vec3{ lead.position.x - 12.5f, lead.position.y + 5.0f, lead.position.z };
    
    
    if (gGame.phase == Phase::Ready) {
        float rot = gGame.time * 0.35f;
        posBase = Vec3{ lead.position.x + std::cos(rot) * 16.0f, lead.position.y + 8.5f, lead.position.z + std::sin(rot) * 16.0f };
        targetBase = Vec3{ lead.position.x, lead.position.y + 2.0f, lead.position.z };
    }
    

    if (lead.slideTimer > 0.0f) {
        posBase.y -= 1.1f;
        targetBase.y -= 0.4f;
    }

    static bool cameraInit = false;
    if (!cameraInit) {
        gCamPos = posBase;
        gCamTarget = targetBase;
        cameraInit = true;
    }

    gCamPos.x = lerpf(gCamPos.x, posBase.x, 0.12f);
    gCamPos.y = lerpf(gCamPos.y, posBase.y, 0.07f); 
    gCamPos.z = lerpf(gCamPos.z, posBase.z, 0.10f); 

    gCamTarget.x = lerpf(gCamTarget.x, targetBase.x, 0.12f);
    gCamTarget.y = lerpf(gCamTarget.y, targetBase.y, 0.07f);
    gCamTarget.z = lerpf(gCamTarget.z, targetBase.z, 0.10f);

    gCamTiltTarget = 0.0f;

    if (lead.grounded && std::fabs(lead.velocity.x) > 5.0f) {
        float bobFreq = std::fabs(lead.velocity.x) * 0.70f;
        float bobAmp = 0.04f * clampf(std::fabs(lead.velocity.x) / 17.5f, 0.0f, 1.5f);
        gCamBobY = std::abs(std::sin(gGame.time * bobFreq)) * bobAmp;
        gCamTiltTarget = std::sin(gGame.time * bobFreq * 0.5f) * 0.005f;
    } else {
        gCamBobY = lerpf(gCamBobY, 0.0f, 0.10f);
    }

    if (lead.landTimer > 0.0f) {
        float landFactor = lead.landTimer / 0.22f;
        gCamBobY -= 0.35f * landFactor * landFactor;
    }

    if (std::fabs(lead.velocity.x) > 18.0f || lead.dashTimer > 0.0f) {
        float swayFreq = 4.0f;
        float swayIntensity = clampf((std::fabs(lead.velocity.x) - 15.0f) / 15.0f, 0.0f, 1.0f);
        gCamSwayZ = std::sin(gGame.time * swayFreq) * 0.22f * swayIntensity;
        gCamSwayY = std::cos(gGame.time * swayFreq * 2.0f) * 0.10f * swayIntensity;
        gCamTiltTarget += std::sin(gGame.time * swayFreq) * 0.012f * swayIntensity;
    } else {
        gCamSwayZ = lerpf(gCamSwayZ, 0.0f, 0.10f);
        gCamSwayY = lerpf(gCamSwayY, 0.0f, 0.10f);
    }

    if (std::fabs(lead.velocity.z) > 0.1f) {
        gCamTiltTarget += -lead.velocity.z * 0.015f;
    }

    gCamTilt = lerpf(gCamTilt, gCamTiltTarget, 0.12f);

    GameCamera camera;
    camera.position = add(gCamPos, Vec3{ 0.0f, gCamBobY + gCamSwayY, gCamSwayZ });
    camera.target = gCamTarget;
    camera.forward = normalize(sub(camera.target, camera.position));

    Vec3 baseRight = normalize(cross(Vec3{0.0f, 1.0f, 0.0f}, camera.forward));
    Vec3 baseUp = normalize(cross(camera.forward, baseRight));
    float c = std::cos(gCamTilt);
    float s = std::sin(gCamTilt);
    camera.right = add(mul(baseRight, c), mul(baseUp, s));
    camera.up = add(mul(baseRight, -s), mul(baseUp, c));

    float baseFocal = (float)(gHeight < gWidth ? gHeight : gWidth) * 0.82f; 
    // Dynamic FOV based on forward velocity: stretches as the runner hits higher speeds
    float speedRatio = clampf((std::fabs(lead.velocity.x) - 16.0f) / 24.0f, 0.0f, 1.2f);
    
    if (lead.dashTimer > 0.0f || lead.vaultTimer > 0.0f) {
        gBoostFOV = lerpf(gBoostFOV, 0.65f, 0.20f); 
    } else {
        gBoostFOV = lerpf(gBoostFOV, 1.0f, 0.10f);
    }

    float finalFocal = baseFocal * gBoostFOV * (1.0f - speedRatio * 0.22f);

    if (gNearMissTimer > 0.0f) {
        float zoomFactor = std::sin((gNearMissTimer / 0.45f) * PI) * 0.28f;
        finalFocal *= (1.0f + zoomFactor);
    }

    camera.focal = finalFocal;
    return camera;
}

// ============================================================================
// GAME LOGIC & PHYSICS
// ============================================================================
bool SkylineGame::surfaceAt(float x, float z, SurfaceHit& hit, float margin, int* platformIdx, int* obstacleIdx) {
    hit.found = false; hit.top = -1000.0f; hit.minX = hit.maxX = hit.minZ = hit.maxZ = 0.0f; hit.climbable = false;
    if (platformIdx) *platformIdx = -1;
    if (obstacleIdx) *obstacleIdx = -1;

    for (size_t i = 0; i < gBuildings.size(); ++i) {
        const Building& b = gBuildings[i];
        float minX = b.x - b.width * 0.5f - margin; float maxX = b.x + b.width * 0.5f + margin;
        float minZ = b.z - b.depth * 0.5f - margin; float maxZ = b.z + b.depth * 0.5f + margin;
        if (x >= minX && x <= maxX && z >= minZ && z <= maxZ) {
            if (!hit.found || b.top > hit.top) {
                hit.found = true; hit.top = b.top; hit.minX = minX; hit.maxX = maxX; hit.minZ = minZ; hit.maxZ = maxZ; hit.climbable = true;
                if (platformIdx) *platformIdx = -1;
                if (obstacleIdx) *obstacleIdx = -1;
            }
        }
    }
    for (size_t i = 0; i < gObstacles.size(); ++i) {
        const Obstacle& obs = gObstacles[i];
        float minX = obs.x - obs.width * 0.5f - margin; float maxX = obs.x + obs.width * 0.5f + margin;
        float minZ = obs.z - obs.depth * 0.5f - margin; float maxZ = obs.z + obs.depth * 0.5f + margin;
        if (x >= minX && x <= maxX && z >= minZ && z <= maxZ) {
            if (!hit.found || obs.top > hit.top) {
                hit.found = true; hit.top = obs.top; hit.minX = minX; hit.maxX = maxX; hit.minZ = minZ; hit.maxZ = maxZ; hit.climbable = obs.climbable;
                if (platformIdx) *platformIdx = -1;
                if (obstacleIdx) *obstacleIdx = (int)i;
            }
        }
    }
    for (size_t i = 0; i < gMovingPlatforms.size(); ++i) {
        const auto& p = gMovingPlatforms[i];
        float minX = p.x - p.width * 0.5f - margin; float maxX = p.x + p.width * 0.5f + margin;
        float minZ = p.z - p.depth * 0.5f - margin; float maxZ = p.z + p.depth * 0.5f + margin;
        if (x >= minX && x <= maxX && z >= minZ && z <= maxZ) {
            if (!hit.found || p.top > hit.top) {
                hit.found = true; hit.top = p.top; hit.minX = minX; hit.maxX = maxX; hit.minZ = minZ; hit.maxZ = maxZ; hit.climbable = true;
                if (platformIdx) *platformIdx = (int)i;
                if (obstacleIdx) *obstacleIdx = -1;
            }
        }
    }
    if (gGame.gtaMode && (!gGame.openWorldMode ? (std::fabs(z) <= 10.5f + margin) : true)) {
        float streetTop = STREET_Y + 0.1f;
        if (!hit.found || streetTop > hit.top) {
            hit.found = true;
            hit.top = streetTop;
            hit.minX = -99999.0f; hit.maxX = 99999.0f;
            hit.minZ = -99999.0f; hit.maxZ = 99999.0f;
            hit.climbable = true;
            if (platformIdx) *platformIdx = -1;
            if (obstacleIdx) *obstacleIdx = -1;
        }
    }
    return hit.found;
}

bool SkylineGame::roofAt(float x, float z, float& top) {
    SurfaceHit hit;
    if (surfaceAt(x, z, hit, 0.0f)) { top = hit.top; return true; }
    top = -1000.0f; return false;
}

bool SkylineGame::landingSurfaceBetween(Vec3 previous, Vec3 current, float& top, int* platformIdx, int* obstacleIdx) {
    const int samples = 8; bool found = false; float best = -1000.0f;
    int bestP = -1, bestO = -1;
    for (int i = 0; i <= samples; ++i) {
        float t = (float)i / (float)samples;
        float x = lerpf(previous.x, current.x, t); float z = lerpf(previous.z, current.z, t);
        SurfaceHit hit;
        int curP = -1, curO = -1;
        if (!surfaceAt(x, z, hit, 0.45f, &curP, &curO)) continue;
        if (previous.y >= hit.top - 0.15f && current.y <= hit.top + 0.24f) {
            if (!found || hit.top > best) { found = true; best = hit.top; bestP = curP; bestO = curO; }
        }
    }
    if (found) {
        if (platformIdx) *platformIdx = bestP;
        if (obstacleIdx) *obstacleIdx = bestO;
    }
    top = best; return found;
}

bool SkylineGame::findMantleSurface(const Runner& runner, float& top, Vec3& snapPosition) {
    float ahead = runner.facing * 1.85f;
    for (int zi = -1; zi <= 1; ++zi) {
        float z = runner.position.z + zi * 0.7f;
        SurfaceHit hit;
        if (!surfaceAt(runner.position.x + ahead, z, hit, 0.18f)) continue;
        bool reachableHeight = hit.top > runner.position.y + 0.3f && hit.top < runner.position.y + 3.25f;
        bool atEdge = runner.position.x < hit.minX || runner.position.x > hit.maxX || runner.position.z < hit.minZ || runner.position.z > hit.maxZ;
        if (reachableHeight && atEdge && hit.climbable) {

