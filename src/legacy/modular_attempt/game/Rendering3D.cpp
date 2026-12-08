#include "SkylineGame.h"

void SkylineGame::drawDynamicShadow3D(Vector3 pos, float height, float radius, float sunX, float sunY, float dayFactor) {
    if (dayFactor < 0.15f || sunY < 0.05f) return;
    float stretch = clampf(height / (sunY + 0.12f), 1.0f, 10.0f);
    float angle = atan2f(0.3f, -sunX) * RAD2DEG;

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y + 0.01f, pos.z);
    rlRotatef(angle, 0, 1, 0);
    rlScalef(stretch, 1.0f, 1.0f);
    
    // Draw elongated shadow blob using feet-base pivot
    DrawCircle3D(Vector3{ radius * 0.6f, 0, 0 }, radius, Vector3{1, 0, 0}, 90.0f, Fade(Color{10, 18, 28, 255}, 0.55f * dayFactor));
    rlPopMatrix();
}

void SkylineGame::drawRooftopDetail3D(const RooftopDetail& d, Color skyColor) {
    Vector3 pos = toRaylib(d.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    COLORREF fogCol = applyFog(rgb(100, 105, 120), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    Color col = GdiToRaylibColor(fogCol);

    switch (d.type) {
        case 0: // Water tower
            DrawCylinder(Vector3{pos.x, pos.y + 1.5f, pos.z}, 1.2f, 1.2f, 3.0f, 8, col);
            DrawSphere(Vector3{pos.x, pos.y + 3.0f, pos.z}, 1.2f, col);
            break;
        case 1: // Antenna
            DrawCylinderEx(Vector3{pos.x, pos.y, pos.z}, Vector3{pos.x, pos.y + 5.0f, pos.z}, 0.1f, 0.02f, 4, col);
            break;
        case 2: // Satellite Dish
            rlPushMatrix();
            rlTranslatef(pos.x, pos.y + 1.0f, pos.z);
            rlRotatef(d.rotation, 0, 1, 0);
            DrawCylinderEx(Vector3{0, 0, 0}, Vector3{0.5f, 0.5f, 0}, 0.8f, 0.0f, 10, col);
            rlPopMatrix();
            break;
        case 3: // Clothesline
        {
            Vector3 endPos = {pos.x + 4.0f, pos.y, pos.z};
            DrawLine3D(Vector3{pos.x, pos.y, pos.z}, Vector3{pos.x, pos.y + 1.5f, pos.z}, col);
            DrawLine3D(Vector3{endPos.x, endPos.y, endPos.z}, Vector3{endPos.x, endPos.y + 1.5f, endPos.z}, col);
            
            Vector3 wireStart = {pos.x, pos.y + 1.4f, pos.z};
        
            Vector3 wireEnd = {endPos.x, endPos.y + 1.4f, endPos.z};
            DrawLine3D(wireStart, wireEnd, BLACK);
            
            for (int i = 1; i <= 3; i++) {
                float t = (float)i / 4.0f;
                Vector3 p = Vector3Lerp(wireStart, wireEnd, t);
                float swing = sinf(gGame.time * 2.0f + i + gGame.windSpeed * 0.2f) * 0.1f * (1.0f + gGame.windSpeed * 0.1f);
                p.x += gGame.windDir * gGame.windSpeed * 0.05f;
                DrawCube(Vector3{p.x, p.y - 0.4f, p.z + swing}, 0.5f, 0.7f, 0.1f, GdiToRaylibColor((i % 2 == 0) ? rgb(180, 40, 40) : rgb(40, 80, 180)));
            }
            break;
        }
            case 4: // Cooling Silo
            DrawCylinder(Vector3{pos.x, pos.y + 2.0f, pos.z}, 1.8f, 2.0f, 4.0f, 10, col);
            DrawSphere(Vector3{pos.x, pos.y + 4.0f, pos.z}, 1.8f, col);
            break;
        case 5: // Industrial Turbine
        {
            float fanRot = gGame.time * 8.0f;
            DrawCylinder(pos, 1.5f, 1.5f, 0.5f, 8, DARKGRAY);
            for(int i=0; i<4; i++) {
                float angle = fanRot + i * (PI/2.0f);
                DrawLine3D(pos, Vector3{pos.x + cosf(angle)*1.4f, pos.y + 0.3f, pos.z + sinf(angle)*1.4f}, col);
            }
            break;
        }
    }
}

void SkylineGame::drawBird3D(const Bird& b, Color skyColor) {
    Vector3 pos = toRaylib(b.position);
    float wing = sinf(b.flap) * 0.4f;
    DrawLine3D(pos, Vector3{pos.x - 0.3f, pos.y + wing, pos.z - 0.4f}, BLACK);
    DrawLine3D(pos, Vector3{pos.x - 0.3f, pos.y + wing, pos.z + 0.4f}, BLACK);
    DrawSphere(pos, 0.1f, DARKGRAY);
}

float SkylineGame::getBeatIntensity() {
    float t = (float)GetTime();
    if (IsMusicReady(gBGM) && IsMusicStreamPlaying(gBGM)) t = GetMusicTimePlayed(gBGM);
    float bps = 130.0f / 60.0f; // 130 BPM pulse
    return powf(1.0f - fmodf(t * bps, 1.0f), 3.0f);
}

bool SkylineGame::isBeatTick() {
    return getBeatIntensity() > 0.65f;
}

void SkylineGame::drawBuilding3D(const Building& b, bool isBackdrop, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    float minX = b.x - b.width * 0.5f;
    float maxX = b.x + b.width * 0.5f;
    float minZ = b.z - b.depth * 0.5f;
    float maxZ = b.z + b.depth * 0.5f;
    float minY = isBackdrop ? -35.0f : -28.0f;
    float maxY = b.top;

    Vector3 center = { (minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f };
    Vector3 size = { maxX - minX, maxY - minY, maxZ - minZ };

    // Dynamic Fog
   
    // Dynamic Fog
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    COLORREF fogCol = applyFog(b.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fogTrim = applyFog(b.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    

    DrawCube(center, size.x, size.y, size.z, GdiToRaylibColor(fogCol));

    // Procedural Windows Grid for advanced facade detail
    if (dist < 220.0f) {
        int rows = (int)(size.y / 2.8f);
        int cols = (int)(size.x / 3.2f);
        if (rows > 2 && cols > 1) {
            for (int i = 1; i < rows - 1; i++) {
                float winY = maxY - i * 2.8f;
                if (winY < minY + 2.0f) break;
                for (int j = 0; j < cols; j++) {
                    // Hash-like deterministic randomness for window states
                    unsigned int h = (unsigned int)(b.x * 10 + b.z + i * 13 + j);
                    if (h % 6 == 0) {
                        float winX = minX + (j + 0.5f) * (size.x / cols);
                        Color winColor = (h % 11 == 0) ? MAGENTA : ((h % 13 == 0) ? SKYBLUE : Color{255, 240, 150, 180});
                        float nightPresence = clampf(1.0f - dayFactor, 0.0f, 1.0f);
                        winColor.a = (unsigned char)(nightPresence * (120.0f + 135.0f * beatIntensity));
                        // Only draw windows on the visible side faces (Z planes)
                        DrawCube(Vector3{winX, winY, minZ - 0.02f}, 0.9f, 0.7f, 0.05f, winColor);
                        DrawCube(Vector3{winX, winY, maxZ + 0.02f}, 0.9f, 0.7f, 0.05f, winColor);
                    }
                }
            }
        }
    }

    if (!isBackdrop) {
        float ledgeH = 0.75f;
        float ledgeT = 0.45f;
        Color trimColor = GdiToRaylibColor(fogTrim);
        float pulse = clampf(1.0f - dayFactor, 0.0f, 1.0f) * 90.0f * beatIntensity;
        trimColor.r = (unsigned char)std::min(255.0f, (float)trimColor.r + pulse);
        trimColor.g = (unsigned char)std::min(255.0f, (float)trimColor.g + pulse);
        trimColor.b = (unsigned char)std::min(255.0f, (float)trimColor.b + pulse);

        // Realistic Rooftop: Parapet Walls (Ledges)
        Color ledgeCol = GdiToRaylibColor(shade(fogCol, 0.75f));
        DrawCube(Vector3{b.x, maxY + ledgeH*0.5f, minZ}, b.width, ledgeH, ledgeT, ledgeCol);
        DrawCube(Vector3{b.x, maxY + ledgeH*0.5f, maxZ}, b.width, ledgeH, ledgeT, ledgeCol);
        DrawCube(Vector3{minX, maxY + ledgeH*0.5f, b.z}, ledgeT, ledgeH, b.depth, ledgeCol);
        DrawCube(Vector3{maxX, maxY + ledgeH*0.5f, b.z}, ledgeT, ledgeH, b.depth, ledgeCol);

        // Advanced Neon Accents along the ledge top
        DrawLine3D(Vector3{minX, maxY + ledgeH, minZ}, Vector3{maxX, maxY + ledgeH, minZ}, trimColor);
        DrawLine3D(Vector3{maxX, maxY + ledgeH, minZ}, Vector3{maxX, maxY + ledgeH, maxZ}, trimColor);
        DrawLine3D(Vector3{maxX, maxY + ledgeH, maxZ}, Vector3{minX, maxY + ledgeH, maxZ}, trimColor);
        DrawLine3D(Vector3{minX, maxY + ledgeH, maxZ}, Vector3{minX, maxY + ledgeH, minZ}, trimColor);

        // Roof Clutter: Decorative mechanical units (HVAC, Pipes)
        if (dist < 150.0f) {
            DrawCube(Vector3{minX + b.width*0.2f, maxY + 0.5f, minZ + b.depth*0.4f}, 1.5f, 1.0f, 1.5f, GRAY);
            DrawSphere(Vector3{minX + b.width*0.2f, maxY + 1.1f, minZ + b.depth*0.4f}, 0.6f, DARKGRAY);
            if (b.width > 20.0f) {
                DrawCube(Vector3{maxX - 5.0f, maxY + 0.4f, b.z}, 2.2f, 0.8f, 3.5f, Color{40, 45, 55, 255});
            }
        }

        // Side vertical neon tubes
        DrawLine3D(Vector3{minX, minY, minZ}, Vector3{minX, maxY + ledgeH, minZ}, trimColor);
        DrawLine3D(Vector3{maxX, minY, minZ}, Vector3{maxX, maxY + ledgeH, minZ}, trimColor);
        DrawLine3D(Vector3{maxX, minY, maxZ}, Vector3{maxX, maxY + ledgeH, maxZ}, trimColor);
        DrawLine3D(Vector3{minX, minY, maxZ}, Vector3{minX, maxY + ledgeH, maxZ}, trimColor);
    }
}

void SkylineGame::drawObstacle3D(const Obstacle& obs, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    float minX = obs.x - obs.width * 0.5f;
    float maxX = obs.x + obs.width * 0.5f;
    float minZ = obs.z - obs.depth * 0.5f;
    float maxZ = obs.z + obs.depth * 0.5f;
    float minY = obs.bottom;
    float maxY = obs.top;

    Vector3 center = { (minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f };
    Vector3 size = { maxX - minX, maxY - minY, maxZ - minZ };

    float dist = Vector3Distance(toRaylib(gCamPos), center);
    COLORREF fogCol = applyFog(obs.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fogTrim = applyFog(obs.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    // Dynamic Shadow for Obstacles
    drawDynamicShadow3D(Vector3{obs.x, obs.bottom, obs.z}, (maxY - minY), (size.x + size.z)*0.25f, sunX, sunY, dayFactor);

    DrawCube(center, size.x, size.y, size.z, GdiToRaylibColor(fogCol));

    // Advanced geometry for specific obstacle types
    if (obs.kind == "billboard" && dist < 180.0f) {
        Color bCol = GdiToRaylibColor(obs.trim);
        DrawCube(Vector3{obs.x, center.y, maxZ + 0.05f}, size.x * 0.85f, size.y * 0.85f, 0.1f, bCol);
    } else if (obs.kind == "vent" && dist < 120.0f) {
        for (int i = 0; i < 3; i++) {
            float slatY = minY + (i + 1) * (size.y / 4.0f);
            DrawLine3D(Vector3{minX, slatY, minZ - 0.01f}, Vector3{maxX, slatY, minZ - 0.01f}, BLACK);
        }
    }

    float y = obs.top + 0.05f;
    Color trimColor = GdiToRaylibColor(fogTrim);
    float pulse = clampf(1.0f - dayFactor, 0.0f, 1.0f) * 80.0f * beatIntensity;
    trimColor.r = (unsigned char)std::min(255.0f, (float)trimColor.r + pulse);
    trimColor.g = (unsigned char)std::min(255.0f, (float)trimColor.g + pulse);
    trimColor.b = (unsigned char)std::min(255.0f, (float)trimColor.b + pulse);

    DrawLine3D(Vector3{minX, y, minZ}, Vector3{maxX, y, minZ}, trimColor);
    DrawLine3D(Vector3{maxX, y, minZ}, Vector3{maxX, y, maxZ}, trimColor);
    DrawLine3D(Vector3{maxX, y, maxZ}, Vector3{minX, y, maxZ}, trimColor);
    DrawLine3D(Vector3{minX, y, maxZ}, Vector3{minX, y, minZ}, trimColor);
}

void SkylineGame::drawMovingPlatform3D(const MovingPlatform& p, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    float minX = p.x - p.width * 0.5f;
    float maxX = p.x + p.width * 0.5f;
    float minZ = p.z - p.depth * 0.5f;
    float maxZ = p.z + p.depth * 0.5f;
    float minY = -12.0f;
    float maxY = p.top;

    Vector3 center = { (minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f };
    Vector3 size = { maxX - minX, maxY - minY, maxZ - minZ };

    float dist = Vector3Distance(toRaylib(gCamPos), center);
    COLORREF fogCol = applyFog(p.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fogTrim = applyFog(p.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    // Dynamic Shadow for Moving Platforms
    drawDynamicShadow3D(Vector3{p.x, p.top - 0.1f, p.z}, 6.0f, (size.x + size.z)*0.25f, sunX, sunY, dayFactor);

    DrawCube(center, size.x, size.y, size.z, GdiToRaylibColor(fogCol));

    float y = p.top + 0.05f;
    Color trimColor = GdiToRaylibColor(fogTrim);
    float pulse = clampf(1.0f - dayFactor, 0.0f, 1.0f) * 100.0f * beatIntensity;
    trimColor.r = (unsigned char)std::min(255.0f, (float)trimColor.r + pulse);
    trimColor.g = (unsigned char)std::min(255.0f, (float)trimColor.g + pulse);
    trimColor.b = (unsigned char)std::min(255.0f, (float)trimColor.b + pulse);

    DrawLine3D(Vector3{minX, y, minZ}, Vector3{maxX, y, minZ}, trimColor);
    DrawLine3D(Vector3{maxX, y, minZ}, Vector3{maxX, y, maxZ}, trimColor);
    DrawLine3D(Vector3{maxX, y, maxZ}, Vector3{minX, y, maxZ}, trimColor);
    DrawLine3D(Vector3{minX, y, maxZ}, Vector3{minX, y, minZ}, trimColor);
}

void SkylineGame::drawHair3D(Vector3 headPos, Color hairColor, int hairStyle, float scale) {
    switch (hairStyle) {
        case HAIR_BOB:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 1.1f, hairColor);
            DrawSphere(Vector3{headPos.x - 0.15f, headPos.y - 0.12f, headPos.z}, scale * 0.9f, hairColor);
            DrawSphere(Vector3{headPos.x + 0.15f, headPos.y - 0.12f, headPos.z}, scale * 0.9f, hairColor);
            break;
        case HAIR_PONYTAIL:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 1.0f, hairColor);
            for (int i = 0; i < 5; i++) {
                float t = (float)i * 0.15f;
                float wave = std::sin(gGame.time * 10.0f - i) * 0.08f;
                DrawSphere(Vector3{headPos.x - 0.2f - t, headPos.y + wave, headPos.z}, scale * (0.8f - i * 0.1f), hairColor);
            }
            break;
        case HAIR_SHORT:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 1.0f, hairColor);
            break;
        case HAIR_LONG:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 1.1f, hairColor);
            DrawCube(Vector3{headPos.x - 0.18f, headPos.y - 0.2f, headPos.z}, 0.15f, 0.6f, 0.5f, hairColor);
            break;
        case HAIR_SPIKY:
            DrawSphere(Vector3{headPos.x, headPos.y + 0.1f, headPos.z}, scale * 0.9f, hairColor);
            for (int i = 0; i < 6; i++) {
                float angle = (float)i * (PI / 3.0f);
                Vector3 tip = {headPos.x + std::cos(angle)*0.25f, headPos.y + 0.3f, headPos.z + std::sin(angle)*0.25f};
                DrawCylinderEx(headPos, tip, 0.1f, 0.0f, 4, hairColor);
            }
            break;
    }
}

void SkylineGame::drawArm3D(Vector3 jointPos, int side, float swingAngle, Color skin, Color suit, Color gear) {
    float angleRad = swingAngle * DEG2RAD;
    float segLen = 0.38f;
    Vector3 elbowPos = {
        jointPos.x + std::sin(angleRad) * segLen,
        jointPos.y - std::cos(angleRad) * segLen,
        jointPos.z + side * 0.04f
    };
    Vector3 handPos = {
        elbowPos.x + std::sin(angleRad * 1.2f) * (segLen * 0.9f),
        elbowPos.y - std::cos(angleRad * 1.2f) * (segLen * 0.9f),
        elbowPos.z
    };
    
    // Shoulder volume
    DrawSphere(jointPos, 0.14f, gear);
    // Bicep/Tricep - Anatomical taper
    DrawCylinderEx(jointPos, elbowPos, 0.11f, 0.09f, 8, suit);
    // Forearm
    DrawCylinderEx(elbowPos, handPos, 0.09f, 0.07f, 8, skin);
    // Elbow and Hand
    DrawSphere(elbowPos, 0.10f, gear);
    DrawSphere(handPos, 0.09f, gear);
}

void SkylineGame::drawLeg3D(Vector3 jointPos, int side, float strideAngle, Color suit, Color gear, float heightScale) {
    float angleRad = strideAngle * DEG2RAD;
    float segLen = 0.48f * heightScale;
    Vector3 kneePos = {
        jointPos.x + std::sin(angleRad) * segLen,
        jointPos.y - std::cos(angleRad) * segLen,
        jointPos.z
    };
    Vector3 footPos = {
        kneePos.x + std::sin(angleRad * 0.85f) * segLen,
        kneePos.y - std::cos(angleRad * 0.85f) * segLen,
        kneePos.z
    };
    
    // Thigh - Humanly muscularity
    DrawCylinderEx(jointPos, kneePos, 0.18f, 0.14f, 10, suit);
    // Calf
    DrawCylinderEx(kneePos, footPos, 0.14f, 0.11f, 8, suit);
    // Knee Joint
    DrawSphere(kneePos, 0.15f, gear);
    
    // Refined Boot with distinct sole
    DrawCube(footPos, 0.32f, 0.18f, 0.22f, gear);
    DrawCube(Vector3{footPos.x + 0.08f, footPos.y - 0.05f, footPos.z}, 0.15f, 0.10f, 0.20f, BLACK); 
    DrawCube(Vector3{footPos.x, footPos.y - 0.10f, footPos.z}, 0.34f, 0.04f, 0.24f, BLACK); 
}

void SkylineGame::drawHackTerminal3D(const HackTerminal& ht, Color skyColor) {
    if (ht.used) return;
    Vector3 pos = toRaylib(ht.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color bodyCol = GdiToRaylibColor(applyFog(rgb(40, 40, 50), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color screenCol = GdiToRaylibColor(applyFog(rgb(0, 255, 100), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    float glow = (sinf(gGame.time * 5.0f) * 0.5f + 0.5f) * 0.5f;
    screenCol.a = (unsigned char)((0.5f + glow) * 255);

    DrawCube(Vector3{pos.x, pos.y + 0.75f, pos.z}, 0.8f, 1.5f, 0.4f, bodyCol);
    DrawCube(Vector3{pos.x + 0.35f, pos.y + 1.1f, pos.z}, 0.15f, 0.6f, 0.3f, screenCol);
}

void SkylineGame::drawRunner3D(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor) {
    float bob = r.grounded ? std::sin(gGame.time * 14.0f + r.position.x) * 0.12f : 0.0f;
    float rx = r.position.x;
    float ry = r.position.y + bob;
    float rz = r.position.z;
    
    float chest = 1.0f; float hips = 1.0f; float height = 1.0f; float shoulder = 1.0f;
    switch (r.bodyType) {
        case BODY_CURVY: chest = 1.35f; hips = 1.5f; break;
        case BODY_SLIM: chest = 0.8f; hips = 0.8f; shoulder = 0.85f; break;
        case BODY_TALL: height = 1.2f; break;
    }
    
    if (r.slideTimer > 0.0f) {
        height *= 0.48f;
        chest *= 1.30f;
        hips *= 1.30f;
        ry -= 0.3f;
    }

    // Breathing expansion cycle logic
    float breath = 1.0f + 0.04f * sinf(r.breathingCycle);
    chest *= breath;

    Vector3 posHead = { rx, ry + 1.65f * height, rz };
    Vector3 posChest = { rx, ry + 1.30f * height, rz };
    Vector3 posWaist = { rx, ry + 0.85f * height, rz };
    Vector3 posHips = { rx, ry + 0.6f * height, rz };
    
    float dist = Vector3Distance(toRaylib(gCamPos), posChest);
    COLORREF fSkin = applyFog(r.skin, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fSuit = applyFog(r.hitTimer > 0.0f ? rgb(255, 50, 50) : r.suit, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fHair = applyFog(r.hair, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fGear = applyFog(r.gear, dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fTrim = applyFog(r.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    Color cSkin = GdiToRaylibColor(fSkin);
    Color cSuit = GdiToRaylibColor(fSuit);
    Color cHair = GdiToRaylibColor(fHair);
    Color cGear = GdiToRaylibColor(fGear);
    Color cTrim = GdiToRaylibColor(fTrim);

    // Night factor (1.0 at full night, 0.0 at day)
    float nightFactor = clampf(1.0f - dayFactor, 0.0f, 1.0f);
    // Base glow color derived from the runner's trail color (brightened at night)
    Color glowCol = GdiToRaylibColor(applyFog(r.trail, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    if (nightFactor > 0.05f) {
        glowCol.r = (unsigned char)std::min(255, (int)glowCol.r + (int)(100 * nightFactor));
        glowCol.g = (unsigned char)std::min(255, (int)glowCol.g + (int)(100 * nightFactor));
        glowCol.b = (unsigned char)std::min(255, (int)glowCol.b + (int)(100 * nightFactor));
    }

    // Dynamic Stretching Shadow
    drawDynamicShadow3D(Vector3{rx, r.position.y, rz}, 1.8f * height, 0.55f, sunX, sunY, dayFactor);

    // 3D Mesh Assemblies - Humanly Features
    // Head: Braincase + Jawline profile
    DrawSphere(posHead, 0.28f, cSkin);
    Vector3 posJaw = { rx + 0.06f * r.facing, posHead.y - 0.12f, rz };
    DrawSphere(posJaw, 0.18f, cSkin);
    
    // Contoured Visor (brighten at night)
    Color visorColor = (r.name == "Naya") ? PINK : SKYBLUE;
    if (nightFactor > 0.0f) {
        visorColor.r = (unsigned char)std::min(255, (int)visorColor.r + (int)(120 * nightFactor));
        visorColor.g = (unsigned char)std::min(255, (int)visorColor.g + (int)(120 * nightFactor));
        visorColor.b = (unsigned char)std::min(255, (int)visorColor.b + (int)(120 * nightFactor));
    }
    DrawCylinderEx(Vector3{rx - 0.18f, posHead.y + 0.02f, rz + 0.20f}, Vector3{rx + 0.18f, posHead.y + 0.02f, rz + 0.20f}, 0.09f, 0.09f, 10, visorColor);

    drawHair3D(posHead, cHair, r.hairStyle, 0.30f);
    
    // Neck transition
    DrawCylinderEx(posChest, posHead, 0.12f, 0.10f, 8, cSkin);

    // Torso: Tapered Chest to Waist
    DrawSphere(posChest, 0.38f * chest, cSuit);
    DrawCylinderEx(posWaist, posChest, 0.24f * hips, 0.34f * chest, 12, cSuit);
    DrawSphere(posHips, 0.30f * hips, cSuit);

    // Night glow halo around chest/head for Naya and Sol
    if (nightFactor > 0.05f) {
        float pulse = (sinf(gGame.time * 3.0f) * 0.5f + 0.5f);
        DrawSphere(posChest, 0.38f + 0.4f * nightFactor, Fade(glowCol, 0.25f * nightFactor * (0.6f + 0.4f * pulse)));
        DrawSphere(posHead, 0.28f + 0.25f * nightFactor, Fade(glowCol, 0.2f * nightFactor * (0.6f + 0.4f * pulse)));
    }
    
    // Backpack
    DrawCube(Vector3{rx - 0.25f, posChest.y - 0.1f, rz}, 0.22f, 0.50f * height, 0.38f * chest, cGear);
    DrawCube(Vector3{rx - 0.25f, posChest.y - 0.15f, rz}, 0.24f, 0.12f, 0.28f, cTrim);

    // Limb Animations (simplified for 3D)
    float armSwing = (r.grounded) ? std::sin(gGame.time * 12.0f + r.position.x) * 35.0f : 0.0f;
    if (r.slideTimer > 0.0f) armSwing = 82.0f;
    drawArm3D(Vector3{rx, posChest.y + 0.1f, rz - 0.36f * shoulder}, -1, armSwing, cSkin, cSuit, cGear);
    drawArm3D(Vector3{rx, posChest.y + 0.1f, rz + 0.36f * shoulder}, 1, -armSwing, cSkin, cSuit, cGear);
    
    float stride = (r.grounded) ? std::sin(gGame.time * 16.0f + r.position.x) * 45.0f : 0.0f;
    if (r.slideTimer > 0.0f) stride = -82.0f;
    drawLeg3D(Vector3{rx, posHips.y - 0.1f, rz - 0.16f}, -1, stride, cSuit, cGear, height);
    drawLeg3D(Vector3{rx, posHips.y - 0.1f, rz + 0.16f}, 1, -stride, cSuit, cGear, height);
    
    // Trail Effects
    if (r.dashTimer > 0.0f || r.vaultTimer > 0.0f) {
        int side = r.facing >= 0.0f ? 1 : -1;
        Vector3 start = { rx, posChest.y, rz };
        Vector3 end = { rx - side * 2.8f, posChest.y - 0.2f, rz };
        DrawLine3D(start, end, GdiToRaylibColor(r.trail));
        DrawLine3D(Vector3{start.x, start.y + 0.15f, start.z}, Vector3{end.x, end.y + 0.15f, end.z}, WHITE);
    }

    if (r.isFiringWeapon) {
        Vector3 start = { rx, posChest.y, rz };
        Vector3 end = toRaylib(r.weaponTarget);
        DrawLine3D(start, end, GdiToRaylibColor(r.trail));
        DrawLine3D(Vector3{start.x, start.y + 0.05f, start.z}, Vector3{end.x, end.y + 0.05f, end.z}, WHITE);
        DrawSphere(end, 0.45f, GdiToRaylibColor(r.trail));
    }

    // Advanced high-level Neon Glow when Sync is high
    if (gGame.sync > 70.0f) {
        float pulse = (sinf(gGame.time * 8.0f) * 0.5f + 0.5f);
        DrawSphere(posChest, 0.38f + pulse * 0.15f, Fade(GdiToRaylibColor(r.trail), 0.25f * (gGame.sync / 100.0f)));
    }
}

void SkylineGame::drawGhostRunner3D(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor) {
    // Check if ghost data exists for the current level
    if (gGhostRuns[gGame.currentSeason][gGame.currentLevel].bestTime == 999999.0f || gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames.empty()) {
        return; // No ghost to draw
    }

    // Determine current ghost frame based on playback time
    int frameIndex = (int)(gGame.ghostPlaybackTime * 60.0f); // Assuming 60 FPS recording
    if (frameIndex >= gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames.size()) {
        frameIndex = gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames.size() - 1; // Clamp to last frame
    }
    if (frameIndex < 0) frameIndex = 0;

    const GhostFrame& ghostFrame = gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames[frameIndex];

    // Create a temporary runner for rendering the ghost
    Runner ghostR = r; // Copy current runner's appearance
    ghostR.position = ghostFrame.position;
    ghostR.facing = ghostFrame.facing;

    // Translucent Dynamic Shadow for Ghost
    drawDynamicShadow3D(Vector3{ghostR.position.x, ghostR.position.y, ghostR.position.z}, 1.8f, 0.55f, sunX, sunY, dayFactor * 0.3f);

    // Apply translucency
    float alpha = 0.35f; // Adjust as needed
    Color cSkin = Fade(GdiToRaylibColor(applyFog(ghostR.skin, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);
    Color cSuit = Fade(GdiToRaylibColor(applyFog(ghostR.suit, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);
    Color cHair = Fade(GdiToRaylibColor(applyFog(ghostR.hair, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);
    Color cGear = Fade(GdiToRaylibColor(applyFog(ghostR.gear, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);
    Color cTrim = Fade(GdiToRaylibColor(applyFog(ghostR.trim, Vector3Distance(toRaylib(gCamPos), toRaylib(ghostR.position)), RGB(skyColor.r, skyColor.g, skyColor.b))), alpha);

    // Mirror humanly anatomical logic for the ghost
    Vector3 posHead = { ghostR.position.x, ghostR.position.y + 1.65f, ghostR.position.z };
    Vector3 posChest = { ghostR.position.x, ghostR.position.y + 1.30f, ghostR.position.z };
    Vector3 posWaist = { ghostR.position.x, ghostR.position.y + 0.85f, ghostR.position.z };
    Vector3 posHips = { ghostR.position.x, ghostR.position.y + 0.6f, ghostR.position.z };

    DrawSphere(posHead, 0.28f, cSkin);
    Vector3 posJaw = { ghostR.position.x + 0.06f * ghostR.facing, posHead.y - 0.12f, ghostR.position.z };
    DrawSphere(posJaw, 0.18f, cSkin);
    
    DrawSphere(posChest, 0.38f, cSuit);
    DrawCylinderEx(posWaist, posChest, 0.24f, 0.34f, 12, cSuit);
    DrawSphere(posHips, 0.30f, cSuit);

    // Ghosts keep simplified limbs for performance but follow anatomical attachment
    DrawCylinderEx(posChest, Vector3{posChest.x, posChest.y - 0.5f, posChest.z - 0.4f}, 0.10f, 0.08f, 6, cSuit);
    DrawCylinderEx(posChest, Vector3{posChest.x, posChest.y - 0.5f, posChest.z + 0.4f}, 0.10f, 0.08f, 6, cSuit);
}

void SkylineGame::drawKite3D() {
    Vector3 center = Vector3{ gKite.position.x, gKite.position.y, gKite.position.z };
    
    Vector3 top = { center.x, center.y + 0.6f, center.z };
    Vector3 bottom = { center.x, center.y - 0.6f, center.z };
    Vector3 left = { center.x - 0.3f, center.y, center.z - 0.5f };
    Vector3 right = { center.x - 0.3f, center.y, center.z + 0.5f };
    
    DrawTriangle3D(top, left, bottom, GOLD);
    DrawTriangle3D(top, bottom, right, ORANGE);
    DrawTriangle3D(top, right, left, YELLOW);
    
    DrawLine3D(top, bottom, BLACK);
    DrawLine3D(left, right, BLACK);
    
    for (size_t i = 1; i < gKite.tailSegments.size(); ++i) {
        Vector3 p1 = Vector3{ gKite.tailSegments[i-1].x, gKite.tailSegments[i-1].y, gKite.tailSegments[i-1].z };
        Vector3 p2 = Vector3{ gKite.tailSegments[i].x, gKite.tailSegments[i].y, gKite.tailSegments[i].z };
        Color col = GdiToRaylibColor(lerpColor(RGB(255,0,0), RGB(255,255,0), (float)i / (float)gKite.tailSegments.size()));
        DrawLine3D(p1, p2, col);
        if (i % 2 == 0) {
            DrawSphere(p2, 0.08f, col);
        }
    }
}

void SkylineGame::drawDrone3D(const Drone& d, Color skyColor) {
    Vector3 center = Vector3{ d.position.x, d.position.y, d.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    Color body = GdiToRaylibColor(applyFog(rgb(60,60,70), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    COLORREF baseCol = d.isBoss ? rgb(40, 20, 60) : rgb(60, 60, 70);
    Color body = GdiToRaylibColor(applyFog(baseCol, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color glow = GdiToRaylibColor(applyFog(rgb(255,0,0), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawSphere(center, 0.4f, body);
    DrawSphere(Vector3{center.x + 0.25f, center.y, center.z}, 0.15f, glow);
    float scale = d.isBoss ? 3.0f : 1.0f;

    DrawSphere(center, 0.4f * scale, body);
    DrawSphere(Vector3{center.x + 0.25f * scale, center.y, center.z}, 0.15f * scale, glow);
    
    if (d.isBoss) {
        // Multiple "eye" scanners for the boss
        DrawSphere(Vector3{center.x + 0.15f * scale, center.y + 0.2f * scale, center.z + 0.2f * scale}, 0.08f * scale, glow);
        DrawSphere(Vector3{center.x + 0.15f * scale, center.y + 0.2f * scale, center.z - 0.2f * scale}, 0.08f * scale, glow);
    }

    float rotorAngle = gGame.time * 20.0f;
    Vector3 rotorL = Vector3{ center.x, center.y, center.z - 0.6f };
    Vector3 rotorR = Vector3{ center.x, center.y, center.z + 0.6f };
    
    DrawCylinderEx(center, rotorL, 0.05f, 0.05f, 6, body);
    DrawCylinderEx(center, rotorR, 0.05f, 0.05f, 6, body);
    
    Vector3 bladeL1 = { rotorL.x + std::cos(rotorAngle)*0.3f, rotorL.y, rotorL.z + std::sin(rotorAngle)*0.3f };
    Vector3 bladeL2 = { rotorL.x - std::cos(rotorAngle)*0.3f, rotorL.y, rotorL.z - std::sin(rotorAngle)*0.3f };
    DrawLine3D(bladeL1, bladeL2, BLACK);
    
    Vector3 bladeR1 = { rotorR.x + std::sin(rotorAngle)*0.3f, rotorR.y, rotorR.z + std::cos(rotorAngle)*0.3f };
    Vector3 bladeR2 = { rotorR.x - std::sin(rotorAngle)*0.3f, rotorR.y, rotorR.z - std::cos(rotorAngle)*0.3f };
    DrawLine3D(bladeR1, bladeR2, BLACK);
    
    if (d.isFiring) {
        Vector3 target = Vector3{ d.laserTarget.x, d.laserTarget.y, d.laserTarget.z };
        DrawLine3D(center, target, RED);
        if (d.isBoss) DrawLine3D(Vector3{center.x, center.y + 0.2f, center.z}, target, WHITE);
        DrawSphere(target, 0.12f, RED);
    }

    if (d.isBoss && d.isFiringSecondary) {
        Vector3 target = Vector3{ d.laserTargetSecondary.x, d.laserTargetSecondary.y, d.laserTargetSecondary.z };
        DrawLine3D(center, target, RED);
        DrawLine3D(Vector3{center.x, center.y + 0.2f, center.z}, target, WHITE);
        DrawSphere(target, 0.12f, RED);
    }
}

void SkylineGame::drawFlyingCar3D(const FlyingCar& car, Color skyColor) {
    Vector3 dir = { car.velocity.x, car.velocity.y, car.velocity.z };
    float len = length(car.velocity);
    if (len > 0.001f) {
        dir = { dir.x / len, dir.y / len, dir.z / len };
    } else {
        dir = { 1, 0, 0 };
    }
    
    Vector3 head = Vector3{ car.position.x, car.position.y, car.position.z };
    Vector3 tail = Vector3{ car.position.x - dir.x * car.length, car.position.y - dir.y * car.length, car.position.z - dir.z * car.length };
    
    float dist = Vector3Distance(toRaylib(gCamPos), head);
    Color cChassis = GdiToRaylibColor(applyFog(car.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCylinderEx(tail, head, 0.25f, 0.25f, 6, cChassis);
    DrawSphere(head, 0.35f, WHITE);
    DrawSphere(tail, 0.30f, RED);
}

void SkylineGame::drawPlane3D(const Plane& plane, Color skyColor) {
    if (!plane.active) return;
    
    Vector3 center = Vector3{ plane.position.x, plane.position.y, plane.position.z };
    Vector3 nose = Vector3{ plane.position.x + plane.scale * 2.8f, plane.position.y, plane.position.z };
    Vector3 tail = Vector3{ plane.position.x - plane.scale * 2.5f, plane.position.y, plane.position.z };
    Vector3 wingA = Vector3{ plane.position.x - plane.scale * 0.2f, plane.position.y, plane.position.z - plane.scale * 2.6f };
    Vector3 wingB = Vector3{ plane.position.x - plane.scale * 0.2f, plane.position.y, plane.position.z + plane.scale * 2.6f };
    Vector3 tailA = Vector3{ tail.x, tail.y + plane.scale * 1.1f, tail.z - plane.scale * 0.8f };
    Vector3 tailB = Vector3{ tail.x, tail.y + plane.scale * 1.1f, tail.z + plane.scale * 0.8f };
    
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    Color cFuse = GdiToRaylibColor(applyFog(plane.fuselage, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cWing = GdiToRaylibColor(applyFog(plane.wing, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCylinderEx(tail, nose, plane.scale * 0.25f, plane.scale * 0.15f, 8, cFuse);
    DrawCylinderEx(wingA, wingB, plane.scale * 0.12f, plane.scale * 0.12f, 6, cWing);
    DrawCylinderEx(tailA, tailB, plane.scale * 0.08f, plane.scale * 0.08f, 6, cWing);
}

void SkylineGame::drawTree3D(const Tree& t, Color skyColor) {
    float swayX = std::sin(gGame.time * 1.5f + t.position.x * 0.2f) * 0.4f;
    float swayZ = std::cos(gGame.time * 1.1f + t.position.x * 0.15f) * 0.3f;
    
    Vector3 basePos = Vector3{ t.position.x, t.position.y, t.position.z };
    Vector3 topPos = Vector3{ t.position.x + swayX, t.position.y + t.height, t.position.z + swayZ };
    
    float dist = Vector3Distance(toRaylib(gCamPos), basePos);
    Color cTrunk = GdiToRaylibColor(applyFog(t.trunkColor, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cLeaf = GdiToRaylibColor(applyFog(t.leafColor, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCylinderEx(basePos, topPos, t.trunkWidth, t.trunkWidth * 0.7f, 8, cTrunk);
    DrawSphere(topPos, t.canopyRadius, cLeaf);
    DrawSphere(Vector3{topPos.x - 0.5f, topPos.y + 0.3f, topPos.z}, t.canopyRadius * 0.7f, cLeaf);
    DrawSphere(Vector3{topPos.x + 0.5f, topPos.y - 0.2f, topPos.z + 0.4f}, t.canopyRadius * 0.7f, cLeaf);
}

void SkylineGame::drawDragon3D(const Dragon& d, Color skyColor) {
    if (!d.active) return;
    Vector3 center = Vector3{ d.position.x, d.position.y, d.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    Color cBody = GdiToRaylibColor(applyFog(RGB(160, 20, 40), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cWing = GdiToRaylibColor(applyFog(RGB(220, 60, 20), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cHead = GdiToRaylibColor(applyFog(RGB(120, 10, 30), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawSphere(center, 1.4f, cBody);
    
    Vector3 headPos = Vector3{ d.position.x + 3.2f, d.position.y + 0.4f, d.position.z };
    DrawCylinderEx(center, headPos, 0.4f, 0.25f, 8, cHead);
    DrawSphere(headPos, 0.7f, cHead);
    
    float flap = std::sin(d.flapPhase) * 3.5f;
    Vector3 wingLeftTip = Vector3{ d.position.x - 0.5f, d.position.y + flap, d.position.z - 5.5f };
    Vector3 wingRightTip = Vector3{ d.position.x - 0.5f, d.position.y + flap, d.position.z + 5.5f };
    
    DrawTriangle3D(center, Vector3{center.x - 1.0f, center.y, center.z}, wingLeftTip, cWing);
    DrawTriangle3D(center, wingRightTip, Vector3{center.x - 1.0f, center.y, center.z}, cWing);
    
    if (d.fireTimer > 2.0f && d.fireTimer < 2.8f) {
        DrawSphere(headPos, 1.2f, ORANGE);
    }
}

void SkylineGame::drawCitizen3D(const Citizen& c, Color skyColor) {
    float bobOffset = sinf(c.bob) * 0.2f;
    Vector3 pos = Vector3{ c.position.x, c.position.y + 1.0f + bobOffset, c.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color cCit = GdiToRaylibColor(applyFog(c.outfitCol, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color hCit = GdiToRaylibColor(applyFog(c.hairCol, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCylinder(pos, 0.22f, 0.22f, 1.2f, 8, cCit);
    DrawSphere(Vector3{pos.x, pos.y + 0.8f, pos.z}, 0.28f, hCit);

    // Cheering animation: waving arms
    if (std::fabs(sinf(c.bob)) > 0.7f) {
        DrawLine3D(pos, Vector3{pos.x, pos.y + 0.5f, pos.z - 0.5f}, BLACK);
        DrawLine3D(pos, Vector3{pos.x, pos.y + 0.5f, pos.z + 0.5f}, BLACK);
    }
}

void SkylineGame::drawPowerUp3D(const PowerUp& p, Color skyColor) {
    if (p.collected) return;
    Vector3 pos = Vector3{ p.position.x, p.position.y + 0.5f * std::sin(gGame.time * 4.0f), p.position.z };
    COLORREF color = p.type == "speedboost" ? rgb(255, 100, 100) : rgb(100, 150, 255);
    
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color cPower = GdiToRaylibColor(applyFog(color, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    
    DrawSphere(pos, 0.6f, cPower);
    DrawSphere(pos, 0.4f, WHITE);
}

void SkylineGame::drawEnergyDrink3D(const EnergyDrink& ed, Color skyColor) {
    if (ed.collected) return;
    Vector3 pos = Vector3{ ed.position.x, ed.position.y + 0.3f * std::sin(gGame.time * 3.0f), ed.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color cDrink = GdiToRaylibColor(applyFog(rgb(255,60,60), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    
    DrawCube(pos, 0.35f, 0.70f, 0.35f, cDrink);
    DrawSphere(Vector3{pos.x, pos.y + 0.4f, pos.z}, 0.18f, GdiToRaylibColor(applyFog(rgb(255,180,100), dist, RGB(skyColor.r, skyColor.g, skyColor.b))));
}

void SkylineGame::drawPlayfieldGuides3D() {
    const float lanes[] = {-6.0f, 0.0f, 6.0f};
    float centerX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    float minVisibleX = centerX - 80.0f;
    float maxVisibleX = centerX + 155.0f;

    for (size_t i = 0; i < gBuildings.size(); ++i) {
        const Building& b = gBuildings[i];
        float minX = b.x - b.width * 0.5f;
        float maxX = b.x + b.width * 0.5f;
        if (maxX < minVisibleX || minX > maxVisibleX) continue;

        float minZ = b.z - b.depth * 0.5f;
        float maxZ = b.z + b.depth * 0.5f;
        float y = b.top + 0.10f;
        
        for (int lane = 0; lane < 3; ++lane) {
            float z = lanes[lane];
            if (z > minZ + 0.6f && z < maxZ - 0.6f) {
                DrawLine3D(Vector3{minX + 1.2f, y + 0.02f, z}, Vector3{maxX - 1.2f, y + 0.02f, z}, Color{85, 125, 155, 180});
            }
        }
    }

    for (size_t i = 0; i < gCheckpoints.size(); ++i) {
        float x = gCheckpoints[i].x;
        if (x < minVisibleX || x > maxVisibleX) continue;
        float top = 0.0f;
        if (!roofAt(x, 0.0f, top)) top = 0.0f;
        Color color = ((int)i == gGame.checkpoint) ? Color{255, 230, 120, 255} : Color{75, 220, 230, 255};
        DrawCylinderEx(Vector3{x, top + 0.2f, -8.5f}, Vector3{x, top + 8.0f, -8.5f}, 0.12f, 0.12f, 8, color);
        DrawCylinderEx(Vector3{x, top + 0.2f, 8.5f}, Vector3{x, top + 8.0f, 8.5f}, 0.12f, 0.12f, 8, color);
        DrawLine3D(Vector3{x, top + 7.4f, -8.5f}, Vector3{x, top + 7.4f, 8.5f}, color);
    }
}

void SkylineGame::drawWindIndicator2D(int x, int y) {
    DrawCircle(x, y, 30, Color{20, 25, 35, 200});
    DrawCircleLines(x, y, 30, Color{100, 150, 255, 180});
    
    float ang = (gGame.windDir > 0) ? 0.0f : PI;
    Vector2 end = { (float)x + cosf(ang) * gGame.windSpeed * 2.0f, (float)y + sinf(ang) * gGame.windSpeed * 2.0f };
    DrawLineEx(Vector2{(float)x, (float)y}, end, 3.0f, SKYBLUE);
    DrawText("WIND", x - 15, y + 35, 10, WHITE);
}

void SkylineGame::drawMinimap2D(int x, int y, int w, int h) {
    DrawRectangle(x, y, w, h, Color{10, 15, 25, 180});
    DrawRectangleLines(x, y, w, h, Color{50, 80, 120, 255});
    
    float levelW = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
    float scale = (float)w / levelW;
    
    // Course outline
    for (const auto& b : gBuildings) {
        DrawRectangle(x + (int)((b.x - b.width*0.5f) * scale), y + h - 20, (int)(b.width * scale), 15, Color{40, 60, 90, 150});
    }
    
    // Checkpoint markers
    for (const auto& cp : gCheckpoints) {
        DrawRectangle(x + (int)(cp.x * scale), y, 2, h, Color{255, 255, 0, 100});
    }
    
    // Runner positions
    int nx = x + (int)(gGame.naya.position.x * scale);
    int sx = x + (int)(gGame.sol.position.x * scale);
    DrawCircle(nx, y + h/2 - 5, 4, PINK);
    DrawCircle(sx, y + h/2 + 5, 4, SKYBLUE);
}

void SkylineGame::drawSyncTether3D(Color tetherCol) {
    if (gGame.sync < 100.0f) return;
    
    Vector3 posA = Vector3{ gGame.naya.position.x, gGame.naya.position.y + 1.3f, gGame.naya.position.z };
    Vector3 posB = Vector3{ gGame.sol.position.x, gGame.sol.position.y + 1.3f, gGame.sol.position.z };

    DrawLine3D(posA, posB, tetherCol);
    for (int i = 0; i < 5; i++) {
        float t = std::fmod((float)i * 0.2f + gGame.time * 0.8f, 1.0f);
        Vector3 node = Vector3Lerp(posA, posB, t);
        DrawSphere(node, 0.18f, WHITE);
    }
}

