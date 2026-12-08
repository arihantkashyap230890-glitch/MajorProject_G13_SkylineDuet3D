// FLYING KITE GUIDE UPDATE
// ============================================================================
static void resetKite() {
    gKite.position = Vec3{ -4.0f, 6.0f, 0.0f };
    gKite.velocity = Vec3{ 17.5f, 0.0f, 0.0f };
    gKite.swayTime = 0.0f;
    gKite.storyFlightMode = KiteStoryFlightMode::NormalGuide;
    gKite.flightTimer = 0.0f;
    gKite.rollAngle = 0.0f;
    gKite.pitchAngle = 0.0f;
    gKite.yawAngle = 0.0f;
    gKite.tailSegments.clear();
    for (int i = 0; i < 8; ++i) {
        gKite.tailSegments.push_back(gKite.position);
    }
}

static void updateKite(float dt) {
    gKite.swayTime += dt;
    gKite.flightTimer += dt;
    if (gKite.storyFlightMode != KiteStoryFlightMode::NormalGuide) {
        float wave = std::sin(gKite.flightTimer * 3.2f);
        if (gKite.storyFlightMode == KiteStoryFlightMode::IntroHeldBySol) {
            gKite.position = add(gGame.sol.position, Vec3{1.0f, 2.0f, 0.0f});
        } else if (gKite.storyFlightMode == KiteStoryFlightMode::IntroLiftOff ||
                   gKite.storyFlightMode == KiteStoryFlightMode::IntroSoaringAway) {
            gKite.position.x += dt * (gKite.storyFlightMode == KiteStoryFlightMode::IntroLiftOff ? 5.0f : 14.0f);
            gKite.position.y += dt * (gKite.storyFlightMode == KiteStoryFlightMode::IntroLiftOff ? 2.5f : 0.7f);
            gKite.position.z += wave * dt * 2.0f;
        } else if (gKite.storyFlightMode == KiteStoryFlightMode::SetbackDisappear) {
            gKite.position.x += dt * 8.0f;
            gKite.position.y -= dt * 4.0f;
        } else if (gKite.storyFlightMode == KiteStoryFlightMode::SetbackThermalAscent) {
            gKite.position.x += dt * 4.0f;
            gKite.position.y += dt * 5.0f;
            gKite.position.z += wave * dt * 3.0f;
        } else if (gKite.storyFlightMode == KiteStoryFlightMode::ClimaxDash) {
            gKite.position.x += dt * 18.0f;
            gKite.position.y = std::max(gKite.position.y, gGame.naya.position.y + 5.0f) + wave * 0.02f;
        } else if (gKite.storyFlightMode == KiteStoryFlightMode::PayoffHoverCatch) {
            Vec3 center = lerpVec(gGame.naya.position, gGame.sol.position, 0.5f);
            gKite.position = add(center, Vec3{0.0f, 2.8f + std::sin(gKite.flightTimer * 2.0f) * 0.3f, 0.0f});
        } else if (gKite.storyFlightMode == KiteStoryFlightMode::PayoffSoarToInfinity) {
            gKite.position.y += dt * 4.0f;
            gKite.position.x += dt * 3.0f;
        }
        gKite.rollAngle = wave * 0.18f;
        gKite.pitchAngle = std::cos(gKite.flightTimer * 2.7f) * 0.10f;
        gKite.yawAngle = std::sin(gKite.flightTimer * 1.8f) * 0.16f;
        if (!gKite.tailSegments.empty()) {
            gKite.tailSegments[0] = gKite.position;
            for (size_t i = 1; i < gKite.tailSegments.size(); ++i) {
                gKite.tailSegments[i] = lerpVec(gKite.tailSegments[i], gKite.tailSegments[i - 1], dt * 8.0f);
            }
        }
        return;
    }
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    
    float targetX = lead.position.x + 15.0f;
    float targetZ = lead.position.z + std::sin(gKite.swayTime * 2.5f) * 4.0f;
    
    float roofY = 0.0f;
    roofAt(targetX, targetZ, roofY);
    float targetY = std::max(roofY + 4.5f, lead.position.y + 3.0f) + std::sin(gKite.swayTime * 4.0f) * 0.8f;
    
    gKite.position.x = lerpf(gKite.position.x, targetX, dt * 5.0f);
    gKite.position.y = lerpf(gKite.position.y, targetY, dt * 4.0f);
    gKite.position.z = lerpf(gKite.position.z, targetZ, dt * 4.0f);
    
    if (!gKite.tailSegments.empty()) {
        gKite.tailSegments[0] = gKite.position;
        for (size_t i = 1; i < gKite.tailSegments.size(); ++i) {
            Vec3 prev = gKite.tailSegments[i - 1];
            Vec3& curr = gKite.tailSegments[i];
            
            Vec3 diff = sub(curr, prev);
            float dLen = length(diff);
            if (dLen > 0.45f) {
                diff = mul(normalize(diff), 0.45f);
                curr = add(prev, diff);
            }
            curr.y -= 2.5f * dt; 
            curr.z += std::sin(gKite.swayTime * 5.0f + i) * 0.35f * dt; 
            curr.x -= 10.0f * dt; 
        }
    }
    
    if (fmod(gGame.time * 60.0f, 1.0f) < 0.2f && !gKite.tailSegments.empty()) {
        Particle p;
        p.position = gKite.tailSegments.back();
        p.velocity = Vec3{ -5.0f, (float)(rand()%10 - 5)*0.1f, (float)(rand()%10 - 5)*0.1f };
        p.life = 0.5f;
        p.color = RGB(255, 215, 0);
        p.active = true;
        emitGameplayParticle(p);
    }
}

// ============================================================================
