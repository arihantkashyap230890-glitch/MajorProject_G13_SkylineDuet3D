// 3D MODEL RENDERING MODULE
// ============================================================================
static Vector3 sampleFootGround(const Runner& r, float footXOffset, float footZOffset) {
    float rx = r.position.x + footXOffset;
    float rz = r.position.z + footZOffset;
    SurfaceHit hit;
    if (surfaceAt(rx, rz, hit, 0.12f)) {
        return Vector3{rx, hit.top + 0.03f, rz};
    }
    return Vector3{rx, r.position.y + 0.03f, rz};
}

static float getStepStretch(const Runner& r) {
    float base = (r.animationState == ANIM_SPRINT) ? 1.2f : (r.animationState == ANIM_RUN ? 1.0f : 0.65f);
    return base * (1.0f + clampf(std::fabs(r.velocity.x) / 28.0f, 0.0f, 0.25f));
}

static void drawDynamicShadow3D(Vector3 pos, float height, float radius, float sunX, float sunY, float dayFactor) {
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

static void drawRooftopDetail3D(const RooftopDetail& d, Color skyColor) {
    Vector3 pos = toRaylib(d.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    COLORREF fogCol = applyFog(rgb(100, 105, 120), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    Color col = GdiToRaylibColor(fogCol);
    Color darkMetal = envDarken(col, 0.28f + envWetness() * 0.10f);
    Color oxidized = Color{112, 72, 48, 255};
    if (gResourcePack.qualityPreset == "low") {
        DrawCube(Vector3{pos.x, pos.y + 0.55f, pos.z}, 1.4f, 1.1f, 1.4f, darkMetal);
        return;
    }

    switch (d.type) {
        case 0: // Water tower
            DrawCylinder(Vector3{pos.x, pos.y + 2.15f, pos.z}, 1.10f, 1.10f, 2.5f, 12, col);
            DrawSphere(Vector3{pos.x, pos.y + 3.38f, pos.z}, 1.08f, col);
            DrawCylinder(Vector3{pos.x, pos.y + 1.18f, pos.z}, 1.14f, 1.14f, 0.12f, 12, darkMetal);
            for (int i = 0; i < 4; ++i) {
                float a = i * PI * 0.5f + 0.35f;
                Vector3 foot = {pos.x + cosf(a) * 0.72f, pos.y, pos.z + sinf(a) * 0.72f};
                Vector3 tank = {pos.x + cosf(a) * 0.82f, pos.y + 1.2f, pos.z + sinf(a) * 0.82f};
                DrawCylinderEx(foot, tank, 0.07f, 0.07f, 6, darkMetal);
            }
            DrawCylinder(Vector3{pos.x, pos.y + 2.20f, pos.z}, 1.16f, 1.16f, 0.05f, 12, Fade(oxidized, 0.48f));
            for (int rung = 0; rung < 5; ++rung) {
                float rungY = pos.y + 0.38f + rung * 0.38f;
                DrawLine3D(Vector3{pos.x - 0.22f, rungY, pos.z - 1.10f}, Vector3{pos.x + 0.22f, rungY, pos.z - 1.10f}, darkMetal);
            }
            break;
        case 1: // Antenna
            DrawCube(Vector3{pos.x, pos.y + 0.08f, pos.z}, 1.4f, 0.16f, 1.4f, darkMetal);
            DrawCylinderEx(Vector3{pos.x, pos.y + 0.08f, pos.z}, Vector3{pos.x, pos.y + 5.0f, pos.z}, 0.09f, 0.025f, 6, col);
            DrawCylinderEx(Vector3{pos.x - 0.55f, pos.y + 0.1f, pos.z}, Vector3{pos.x, pos.y + 2.2f, pos.z}, 0.025f, 0.015f, 4, darkMetal);
            DrawCylinderEx(Vector3{pos.x + 0.55f, pos.y + 0.1f, pos.z}, Vector3{pos.x, pos.y + 2.2f, pos.z}, 0.025f, 0.015f, 4, darkMetal);
            DrawSphere(Vector3{pos.x, pos.y + 5.05f, pos.z}, 0.08f, Fade(envPaletteEmergencyRed(), 0.5f + 0.35f * (sinf(gGame.time * 4.0f) * 0.5f + 0.5f)));
            break;
        case 2: // Satellite Dish
            rlPushMatrix();
            rlTranslatef(pos.x, pos.y + 1.0f, pos.z);
            rlRotatef(d.rotation, 0, 1, 0);
            DrawCube(Vector3{0, -0.68f, 0}, 1.1f, 0.15f, 0.9f, darkMetal);
            DrawCylinderEx(Vector3{0, -0.60f, 0}, Vector3{0.18f, -0.05f, 0}, 0.12f, 0.08f, 6, darkMetal);
            DrawCylinderEx(Vector3{0.18f, -0.05f, 0}, Vector3{0.65f, 0.48f, 0}, 0.78f, 0.0f, 12, col);
            DrawCylinderEx(Vector3{0.18f, -0.05f, 0}, Vector3{0.55f, 0.35f, 0}, 0.035f, 0.025f, 5, darkMetal);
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
            DrawCylinder(Vector3{pos.x, pos.y + 2.0f, pos.z}, 1.8f, 2.0f, 4.0f, 12, col);
            DrawSphere(Vector3{pos.x, pos.y + 4.0f, pos.z}, 1.8f, col);
            for (int band = 0; band < 3; ++band) {
                DrawCylinder(Vector3{pos.x, pos.y + 0.85f + band * 1.05f, pos.z}, 1.86f, 1.86f, 0.07f, 12, darkMetal);
            }
            DrawLine3D(Vector3{pos.x - 1.55f, pos.y + 0.35f, pos.z}, Vector3{pos.x - 1.55f, pos.y + 3.1f, pos.z}, Fade(oxidized, 0.40f));
            break;
        case 5: // Industrial Turbine
        {
            float fanRot = gGame.time * 8.0f;
            DrawCylinder(pos, 1.55f, 1.55f, 0.55f, 12, darkMetal);
            DrawCylinder(pos, 1.35f, 1.35f, 0.58f, 12, Color{40, 44, 44, 255});
            for(int i=0; i<4; i++) {
                float angle = fanRot + i * (PI/2.0f);
                DrawLine3D(pos, Vector3{pos.x + cosf(angle)*1.4f, pos.y + 0.3f, pos.z + sinf(angle)*1.4f}, col);
            }
            DrawSphere(Vector3{pos.x, pos.y + 0.31f, pos.z}, 0.16f, col);
            break;
        }
        // [Graphics Pack] Extended rooftop prop types (decorative only)
        case 6: // Helipad marker
            DrawCircle3D(pos, 2.5f, Vector3{1, 0, 0}, 90.0f, Fade(envPaletteWarningYellow(), 0.5f));
            DrawLine3D(Vector3{pos.x - 2.0f, pos.y + 0.05f, pos.z}, Vector3{pos.x + 2.0f, pos.y + 0.05f, pos.z}, envPaletteWarningYellow());
            break;
        case 7: // Rooftop garden bed
            DrawCube(Vector3{pos.x, pos.y + 0.3f, pos.z}, 2.0f, 0.6f, 1.5f, envPaletteRooftopGreen());
            DrawSphere(Vector3{pos.x + 0.3f, pos.y + 0.7f, pos.z}, 0.4f, Color{45, 140, 55, 255});
            break;
        case 8: // Neon sign post
        {
            float pulse = sinf(gGame.time * 4.0f) * 0.5f + 0.5f;
            DrawCube(Vector3{pos.x, pos.y + 1.5f, pos.z}, 2.5f, 1.8f, 0.1f, Fade(envPaletteNeonBlue(), 0.5f + pulse * 0.3f));
            DrawCube(Vector3{pos.x, pos.y + 0.5f, pos.z}, 0.2f, 1.0f, 0.2f, DARKGRAY);
            break;
        }
        case 9: // Satellite dish array
            rlPushMatrix();
            rlTranslatef(pos.x, pos.y + 0.8f, pos.z);
            rlRotatef(d.rotation, 0, 1, 0);
            DrawCylinderEx(Vector3{0, 0, 0}, Vector3{0.6f, 0.5f, 0}, 0.6f, 0.0f, 10, col);
            DrawCylinderEx(Vector3{0, 0, 0}, Vector3{-0.5f, 0.4f, 0}, 0.4f, 0.0f, 8, Fade(col, 0.7f));
            rlPopMatrix();
            break;
        case 10: // Smoke vent
            DrawCylinder(Vector3{pos.x, pos.y + 0.5f, pos.z}, 0.35f, 0.4f, 0.8f, 8, DARKGRAY);
            DrawSphere(Vector3{pos.x, pos.y + 1.2f, pos.z}, 0.4f, Fade(LIGHTGRAY, 0.2f));
            break;
    }
}

static void drawBird3D(const Bird& b, Color skyColor) {
    Vector3 pos = toRaylib(b.position);
    float wing = sinf(b.flap) * 0.4f;
    DrawLine3D(pos, Vector3{pos.x - 0.3f, pos.y + wing, pos.z - 0.4f}, BLACK);
    DrawLine3D(pos, Vector3{pos.x - 0.3f, pos.y + wing, pos.z + 0.4f}, BLACK);
    DrawSphere(pos, 0.1f, DARKGRAY);
}

static float getBeatIntensity() {
    float t = (float)GetTime();
    if (IsMusicReady(gBGM) && IsMusicStreamPlaying(gBGM)) t = GetMusicTimePlayed(gBGM);
    float bps = 130.0f / 60.0f; // 130 BPM pulse
    return powf(1.0f - fmodf(t * bps, 1.0f), 3.0f);
}

static bool isBeatTick() {
    return getBeatIntensity() > 0.65f;
}

static void drawBuilding3D(const Building& b, bool isBackdrop, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    if (gEnvVisuals.enabled) {
        DrawBuilding(b, isBackdrop, skyColor, dayFactor, beatIntensity, sunX, sunY);
        return;
    }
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
    Color surfaceColor = envBuildingSurfaceColor(b);
    COLORREF fogCol = applyFog(RGB(surfaceColor.r, surfaceColor.g, surfaceColor.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
    COLORREF fogTrim = applyFog(b.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b));

    

    Color baseBody = GdiToRaylibColor(fogCol);
    baseBody.a = envBuildingMaterialTag(b.textureType);
    Color accentBody = GdiToRaylibColor(fogTrim);
    DrawCube(center, size.x, size.y, size.z, baseBody);

    int facadeSeed = (int)(std::abs(b.x * 3.0f) + std::abs(b.z * 5.0f) + b.top * 2.0f);
    Color panelColor = (facadeSeed % 3 == 0) ? Color{245, 225, 185, 255} : ((facadeSeed % 3 == 1) ? Color{210, 232, 255, 255} : Color{255, 192, 142, 255});
    DrawCube(Vector3{center.x, center.y + size.y * 0.16f, center.z}, size.x * 0.98f, size.y * 0.05f, size.z * 0.98f, Fade(panelColor, 0.55f));
    DrawCube(Vector3{center.x, center.y - size.y * 0.22f, center.z}, size.x * 0.96f, size.y * 0.04f, size.z * 0.96f, Fade(accentBody, 0.7f));
    DrawCube(Vector3{center.x, center.y, center.z}, size.x * 0.96f, size.y * 0.02f, size.z * 0.96f, Fade(accentBody, 0.35f));

    if (dist < (gResourcePack.connected ? 400.0f : 220.0f)) {
        int rows = (int)(size.y / 2.8f);
        int cols = (int)(size.x / 3.2f);
        if (rows > 2 && cols > 1) {
            float nightPresence = clampf(1.0f - dayFactor, 0.0f, 1.0f);
            if (nightPresence > 0.05f) {
                rlCheckRenderBatchLimit((rows - 2) * cols * 8);
                rlBegin(RL_QUADS);
                for (int i = 1; i < rows - 1; i++) {
                    float winY = maxY - i * 2.8f;
                    if (winY < minY + 2.0f) break;
                    for (int j = 0; j < cols; j++) {
                        unsigned int h = (unsigned int)(b.x * 17.0f + b.z * 11.0f + i * 19 + j * 7);
                        if (h % 4 == 0 || (h % 13 == 0)) {
                            float winX = minX + (j + 0.5f) * (size.x / cols);
                            Color winColor = (h % 5 == 0) ? Color{255, 222, 145, 255} : ((h % 7 == 0) ? Color{145, 220, 255, 255} : Color{255, 255, 255, 255});
                            winColor.a = (unsigned char)(95.0f + nightPresence * 125.0f + beatIntensity * 45.0f);

                            rlColor4ub(winColor.r, winColor.g, winColor.b, winColor.a);
                            float hw = 0.45f;
                            float hh = 0.35f;

                            float z1 = maxZ + 0.02f;
                            rlVertex3f(winX - hw, winY - hh, z1);
                            rlVertex3f(winX + hw, winY - hh, z1);
                            rlVertex3f(winX + hw, winY + hh, z1);
                            rlVertex3f(winX - hw, winY + hh, z1);

                            float z2 = minZ - 0.02f;
                            rlVertex3f(winX + hw, winY - hh, z2);
                            rlVertex3f(winX - hw, winY - hh, z2);
                            rlVertex3f(winX - hw, winY + hh, z2);
                            rlVertex3f(winX + hw, winY + hh, z2);
                        }
                    }
                }
                rlEnd();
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

        // Rooftop Street Lights / Floodlights along the way for better night view
        float nightPresence = clampf(1.0f - dayFactor, 0.0f, 1.0f);
        if (b.width > 15.0f) {
            Color bulbColor = Color{255, 240, 180, 255};
            for (float lx = minX + 5.0f; lx < maxX - 4.0f; lx += 20.0f) {
                // Lamppost pole
                DrawCylinderEx(Vector3{lx, maxY + ledgeH, minZ + 0.5f}, Vector3{lx, maxY + ledgeH + 4.0f, minZ + 0.5f}, 0.12f, 0.08f, 6, DARKGRAY);
                // Lamppost arm
                DrawCylinderEx(Vector3{lx, maxY + ledgeH + 4.0f, minZ + 0.5f}, Vector3{lx, maxY + ledgeH + 4.0f, minZ + 2.5f}, 0.08f, 0.05f, 6, DARKGRAY);
                // Glowing light bulb
                float flicker = (sinf(gGame.time * 3.0f + lx) * 0.1f + 0.9f);
                DrawSphere(Vector3{lx, maxY + ledgeH + 3.9f, minZ + 2.5f}, 0.35f, bulbColor);
                if (nightPresence > 0.05f) {
                    // Spotlight cone to the roof
                    DrawCylinderEx(Vector3{lx, maxY + ledgeH + 3.8f, minZ + 2.5f}, Vector3{lx, maxY + ledgeH, minZ + 2.5f}, 0.2f, 3.5f, 8, Fade(bulbColor, 0.12f * flicker * nightPresence));
                    // Illuminated patch on the roof
                    DrawCircle3D(Vector3{lx, maxY + 0.05f, minZ + 2.5f}, 5.0f, Vector3{1, 0, 0}, 90.0f, Fade(bulbColor, 0.22f * flicker * nightPresence));
                }
            }
        }

        // Roof Clutter: Decorative mechanical units (HVAC, Pipes)
        if (dist < (gResourcePack.connected ? 300.0f : 150.0f)) {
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

    // [Graphics Pack] Extended environment visuals — additive, no collision changes
    drawBuildingVisualExtensions(b, isBackdrop, skyColor, dayFactor, beatIntensity, sunX, sunY);
}

static void drawObstacle3D(const Obstacle& obs, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    if (gEnvVisuals.enabled) {
        DrawObstacle(obs, skyColor, dayFactor, beatIntensity, sunX, sunY);
        return;
    }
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
    if (obs.kind == "billboard" && dist < (gResourcePack.connected ? 320.0f : 180.0f)) {
        Color bCol = GdiToRaylibColor(obs.trim);
        DrawCube(Vector3{obs.x, center.y, maxZ + 0.05f}, size.x * 0.85f, size.y * 0.85f, 0.1f, bCol);
    } else if (obs.kind == "vent" && dist < (gResourcePack.connected ? 240.0f : 120.0f)) {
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

    // [Graphics Pack] Obstacle surface detail overlays — hitbox unchanged
    drawObstacleModelVisuals(obs, skyColor, dayFactor, sunX, sunY);
}

static void drawMovingPlatform3D(const MovingPlatform& p, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    if (gEnvVisuals.enabled) {
        DrawPlatform(p, skyColor, dayFactor, sunX, sunY);
        return;
    }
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

    // [Graphics Pack] Platform surface pavement overlay — dimensions unchanged
    drawMovingPlatformSurfaceVisuals(p, skyColor, dayFactor, sunX, sunY);
}

static void drawHair3D(Vector3 headPos, Color hairColor, int hairStyle, float scale) {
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

static Color runnerNeonColor(const Runner& r) {
    COLORREF identityNeon = (r.name == "Naya") ? RGB(255, 40, 210) : RGB(65, 245, 255);
    return GdiToRaylibColor(lerpColor(r.trail, identityNeon, 0.45f));
}

static Color runnerRadiumColor(const Runner& r) {
    COLORREF radiumBase = (r.name == "Naya") ? RGB(110, 255, 95) : RGB(85, 255, 175);
    COLORREF identityNeon = (r.name == "Naya") ? RGB(255, 40, 210) : RGB(65, 245, 255);
    float pulse = sinf(gGame.time * 4.2f + r.position.x * 0.08f) * 0.5f + 0.5f;
    COLORREF mixed = lerpColor(radiumBase, identityNeon, 0.35f + pulse * 0.15f);
    mixed = lerpColor(mixed, RGB(210, 255, 190), pulse * 0.22f);
    return GdiToRaylibColor(mixed);
}

static float radiumPulse(float phaseOffset = 0.0f) {
    float slow = sinf(gGame.time * 2.8f + phaseOffset) * 0.5f + 0.5f;
    float fast = sinf(gGame.time * 7.5f + phaseOffset * 1.7f) * 0.5f + 0.5f;
    return clampf(0.55f + slow * 0.28f + fast * 0.17f, 0.0f, 1.0f);
}

static void drawRadiumGlowTube3D(Vector3 start, Vector3 end, float radius, Color radium, float strength) {
    float s = clampf(strength, 0.0f, 1.0f);
    if (s <= 0.01f) return;
    DrawCylinderEx(start, end, radius * 5.5f, radius * 5.0f, 10, Fade(radium, 0.08f * s));
    DrawCylinderEx(start, end, radius * 3.2f, radius * 2.8f, 10, Fade(radium, 0.22f * s));
    DrawCylinderEx(start, end, radius * 1.6f, radius * 1.4f, 10, Fade(radium, 0.55f * s));
    DrawCylinderEx(start, end, radius, radius, 10, radium);
    DrawCylinderEx(start, end, radius * 0.35f, radius * 0.35f, 8, Fade(WHITE, 0.82f * s));
}

static void pushRadiumTrailPoint(std::vector<RadiumPathPoint>& trail, const Runner& runner) {
    float roofY = runner.position.y + 0.08f;
    Vec3 sample = Vec3{runner.position.x, roofY, runner.position.z};
    if (!trail.empty()) {
        float dx = sample.x - trail.back().position.x;
        float dz = sample.z - trail.back().position.z;
        if (dx * dx + dz * dz < 0.10f) return;
    }
    RadiumPathPoint pt;
    pt.position = sample;
    pt.life = 1.0f;
    trail.push_back(pt);
    if ((int)trail.size() > RADIUM_TRAIL_MAX) trail.erase(trail.begin());
}

static void updateRadiumPathTrails(float dt) {
    if (gGame.phase != Phase::Running || gGame.inVehicle) return;
    pushRadiumTrailPoint(gNayaRadiumTrail, gGame.naya);
    pushRadiumTrailPoint(gSolRadiumTrail, gGame.sol);
    auto fadeTrail = [dt](std::vector<RadiumPathPoint>& trail) {
        for (size_t i = 0; i < trail.size(); ++i) {
            float ageRate = 0.35f + (float)(trail.size() - 1 - i) / (float)RADIUM_TRAIL_MAX;
            trail[i].life = clampf(trail[i].life - dt * ageRate, 0.0f, 1.0f);
        }
        while (!trail.empty() && trail.front().life <= 0.02f) trail.erase(trail.begin());
    };
    fadeTrail(gNayaRadiumTrail);
    fadeTrail(gSolRadiumTrail);
}

static void drawRadiumPathTrail3D(const std::vector<RadiumPathPoint>& trail, Color radium) {
    if (trail.size() < 2) return;
    float pulse = radiumPulse();
    for (size_t i = 1; i < trail.size(); ++i) {
        const RadiumPathPoint& a = trail[i - 1];
        const RadiumPathPoint& b = trail[i];
        float segLife = (a.life + b.life) * 0.5f;
        if (segLife <= 0.03f) continue;
        float t = (float)i / (float)trail.size();
        float strength = segLife * (0.45f + t * 0.55f) * pulse;
        Vector3 start = Vector3{a.position.x, a.position.y, a.position.z};
        Vector3 end = Vector3{b.position.x, b.position.y, b.position.z};
        drawRadiumGlowTube3D(start, end, 0.045f + t * 0.025f, radium, strength);
        if ((int)i % 4 == 0) {
            DrawSphere(Vector3{(start.x + end.x) * 0.5f, start.y + 0.04f, (start.z + end.z) * 0.5f},
                       0.10f + t * 0.06f, Fade(radium, 0.35f * strength));
        }
    }
    const RadiumPathPoint& tip = trail.back();
    if (tip.life > 0.05f) {
        Vector3 tipPos = Vector3{tip.position.x, tip.position.y + 0.05f, tip.position.z};
        DrawSphere(tipPos, 0.18f, Fade(radium, 0.42f * tip.life * pulse));
        DrawCircle3D(tipPos, 0.55f, Vector3{1, 0, 0}, 90.0f, Fade(radium, 0.28f * tip.life * pulse));
    }
}

static void drawRadiumPathTrails3D() {
    if (gGame.gtaMode) return;
    drawRadiumPathTrail3D(gNayaRadiumTrail, runnerRadiumColor(gGame.naya));
    drawRadiumPathTrail3D(gSolRadiumTrail, runnerRadiumColor(gGame.sol));
}

static void drawRadiumRunnerIllumination(const Runner& r, Vector3 posHead, Vector3 posChest, Vector3 posHips, float groundY, Color radium, float strength, float height) {
    float pulse = radiumPulse(r.position.x * 0.05f);
    float s = clampf(strength * pulse, 0.0f, 1.0f);
    DrawSphere(posChest, (0.68f + 0.10f * s) * height, Fade(radium, 0.10f * s));
    DrawSphere(posHead, 0.38f * height, Fade(radium, 0.08f * s));
    DrawSphere(posHips, 0.48f * height, Fade(radium, 0.07f * s));
    DrawCircle3D(Vector3{posChest.x, groundY + 0.06f, posChest.z}, 1.35f + s * 0.45f, Vector3{1, 0, 0}, 90.0f, Fade(radium, 0.30f * s));
    DrawCircle3D(Vector3{posChest.x, groundY + 0.08f, posChest.z}, 0.85f + s * 0.25f, Vector3{1, 0, 0}, 90.0f, Fade(WHITE, 0.14f * s));
    for (int i = 0; i < 4; ++i) {
        float ang = (float)i * (PI * 0.5f) + gGame.time * 1.6f;
        float ringR = 0.42f + sinf(gGame.time * 5.0f + i) * 0.06f;
        Vector3 mark = {posChest.x + cosf(ang) * ringR, posChest.y + sinf(gGame.time * 3.0f + i) * 0.08f, posChest.z + sinf(ang) * ringR};
        DrawSphere(mark, 0.07f, Fade(WHITE, 0.75f * s));
        DrawSphere(mark, 0.12f, Fade(radium, 0.45f * s));
    }
    drawRadiumGlowTube3D(Vector3{posHead.x - 0.14f, posHead.y - 0.04f, posHead.z + 0.18f},
                         Vector3{posHead.x + 0.14f, posHead.y - 0.04f, posHead.z + 0.18f},
                         0.035f, radium, s * 0.95f);
    drawRadiumGlowTube3D(Vector3{posChest.x, posChest.y + 0.18f, posChest.z + 0.34f},
                         Vector3{posHips.x, posHips.y - 0.05f, posHips.z + 0.28f},
                         0.028f, radium, s * 0.88f);
}

static void drawNeonTube3D(Vector3 start, Vector3 end, float radius, Color neon, float glowStrength) {
    float strength = clampf(glowStrength, 0.0f, 1.0f);
    if (strength <= 0.01f) return;

    DrawCylinderEx(start, end, radius * 4.0f, radius * 3.6f, 10, Fade(neon, 0.10f * strength));
    DrawCylinderEx(start, end, radius * 2.1f, radius * 1.9f, 10, Fade(neon, 0.32f * strength));
    DrawCylinderEx(start, end, radius, radius, 10, neon);
    DrawCylinderEx(start, end, radius * 0.35f, radius * 0.35f, 8, Fade(WHITE, 0.75f * strength));
}

static void drawRunnerNeonAura3D(Vector3 posHead, Vector3 posChest, Vector3 posHips, float groundY, Color neon, float glowStrength, float heightScale, int glowLevel, int glowStyle) {
    float strength = clampf(glowStrength, 0.0f, 1.0f + (float)glowLevel * 0.1f);
    if (strength <= 0.01f) return;

    // Enhance aura sphere sizes based on glow level
    float sizeMult = 1.0f + (float)glowLevel * 0.12f;
    float auraAlpha = 0.055f + (float)glowLevel * 0.025f;

    // Large glow volumes crowd the close-up customization viewport. Keep the
    // rings and suit lines there so the runner remains easy to inspect.
    if (gGame.phase != Phase::Customization) {
        DrawSphere(posChest, (0.52f + 0.12f * strength) * heightScale * sizeMult, Fade(neon, auraAlpha * strength));
        DrawSphere(posHead, 0.31f * heightScale * sizeMult, Fade(neon, (auraAlpha * 0.8f) * strength));
        DrawSphere(posHips, 0.39f * heightScale * sizeMult, Fade(neon, (auraAlpha * 0.7f) * strength));
    }
    
    // Ground underglow circle
    float circleSize = 1.15f + 0.5f * strength;
    if (glowLevel > 0) {
        float sizeUnder = 1.0f + (float)glowLevel * 0.25f;
        float alphaUnder = 0.22f + (float)glowLevel * 0.08f;
        DrawCircle3D(Vector3{posChest.x, groundY + 0.05f, posChest.z}, circleSize * sizeUnder, Vector3{1, 0, 0}, 90.0f, Fade(neon, alphaUnder * strength));
        DrawCircle3D(Vector3{posChest.x, groundY + 0.06f, posChest.z}, (0.68f + 0.25f * strength) * sizeUnder, Vector3{1, 0, 0}, 90.0f, Fade(WHITE, 0.12f * strength));
        
        // Draw secondary wider outer ring for high levels or Light Engine style
        if (glowLevel >= 3 || glowStyle == 2) {
            DrawCircle3D(Vector3{posChest.x, groundY + 0.03f, posChest.z}, circleSize * sizeUnder * 1.6f, Vector3{1, 0, 0}, 90.0f, Fade(neon, 0.08f * strength));
        }
    } else {
        DrawCircle3D(Vector3{posChest.x, groundY + 0.05f, posChest.z}, circleSize, Vector3{1, 0, 0}, 90.0f, Fade(neon, 0.22f * strength));
        DrawCircle3D(Vector3{posChest.x, groundY + 0.06f, posChest.z}, 0.68f + 0.25f * strength, Vector3{1, 0, 0}, 90.0f, Fade(WHITE, 0.10f * strength));
    }
}

static void drawArm3D(Vector3 jointPos, int side, float swingAngle, Color skin, Color suit, Color gear, Color neon, float glowStrength) {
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

    drawNeonTube3D(jointPos, elbowPos, 0.026f, neon, glowStrength * 0.82f);
    drawNeonTube3D(elbowPos, handPos, 0.022f, neon, glowStrength * 0.78f);
    DrawSphere(handPos, 0.13f, Fade(neon, 0.30f * glowStrength));
}

static void drawLeg3D(Vector3 jointPos, int side, float strideAngle, Color suit, Color gear, float heightScale, Color neon, float glowStrength) {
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

    drawNeonTube3D(jointPos, kneePos, 0.030f, neon, glowStrength * 0.78f);
    drawNeonTube3D(kneePos, footPos, 0.026f, neon, glowStrength * 0.82f);
    DrawSphere(kneePos, 0.20f, Fade(neon, 0.18f * glowStrength));
    DrawCircle3D(Vector3{footPos.x, footPos.y - 0.12f, footPos.z}, 0.30f, Vector3{1, 0, 0}, 90.0f, Fade(neon, 0.32f * glowStrength));
}

static void drawHackTerminal3D(const HackTerminal& ht, Color skyColor) {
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

static void drawHazard3D(const Hazard& h, Color skyColor) {
    Vector3 pos = toRaylib(h.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    
    if (h.type == HazardType::Barrel) {
        Color col = GdiToRaylibColor(applyFog(rgb(200, 40, 40), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCylinder(Vector3{pos.x, pos.y + 0.8f, pos.z}, 0.5f, 0.5f, 1.6f, 8, col);
        DrawCylinderWires(Vector3{pos.x, pos.y + 0.8f, pos.z}, 0.51f, 0.51f, 1.6f, 8, BLACK);
    } else if (h.type == HazardType::Substation) {
        Color body = GdiToRaylibColor(applyFog(rgb(60, 60, 70), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCube(Vector3{pos.x, pos.y + 1.5f, pos.z}, 2.0f, 3.0f, 2.0f, body);
        
        if (h.triggered) {
            float beat = getBeatIntensity();
            DrawCircle3D(Vector3{pos.x, pos.y + 0.1f, pos.z}, 12.0f, Vector3{1,0,0}, 90.0f, Fade(SKYBLUE, 0.3f + 0.2f * beat));
            // Electricity bolts
            for (int i = 0; i < 3; i++) {
                Vector3 start = { pos.x, pos.y + 2.5f, pos.z };
                Vector3 hPos = { h.position.x + (float)(rand()%20-10)*0.5f, h.position.y + (float)(rand()%10)*0.3f, h.position.z + (float)(rand()%20-10)*0.5f };
                DrawLine3D(start, hPos, SKYBLUE);
            }
        }
    }
}

static void drawRunner3D(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor) {
    float locomotion = clampf(std::fabs(r.velocity.x) / 18.0f, 0.0f, 1.0f);
    float bob = r.grounded ? std::sin(r.animationPhase * 2.2f) * 0.045f * locomotion : 0.0f;
    float rx = r.position.x;
    float ry = r.position.y + bob;
    float rz = r.position.z;
    float cameraDistance = Vector3Distance(toRaylib(gCamPos), Vector3{rx, ry, rz});
    bool useSimpleCharacterLod = gResourcePack.qualityPreset == "low" ||
        (gResourcePack.qualityPreset == "high" && gGame.phase != Phase::Customization && cameraDistance > 28.0f);
    float renderFacing = std::fabs(r.visualFacing) > 0.08f ? r.visualFacing : r.facing;
    float slideAmount = clampf(r.slideBlend, 0.0f, 1.0f);
    float landingSquash = clampf(r.impactSquash + r.landingImpact * 0.08f, 0.0f, 0.24f);
    
    float chest = 1.0f; float hips = 1.0f; float height = 1.0f; float shoulder = 1.0f;
    switch (r.bodyType) {
        case BODY_CURVY: chest = 1.35f; hips = 1.5f; break;
        case BODY_SLIM: chest = 0.8f; hips = 0.8f; shoulder = 0.85f; break;
        case BODY_TALL: height = 1.2f; break;
    }

    // The controller already exposes landing impact; consume it here so a
    // hard landing visibly compresses and recovers instead of only changing a
    // timer. The adjustment stays deliberately small to keep the stylized rig
    // clean and avoid foot clipping.
    if (landingSquash > 0.001f) {
        height *= 1.0f - landingSquash * 0.30f;
        chest *= 1.0f + landingSquash * 0.14f;
        hips *= 1.0f + landingSquash * 0.18f;
    }
    
    if (slideAmount > 0.01f) {
        height *= lerpf(1.0f, 0.48f, slideAmount);
        chest *= lerpf(1.0f, 1.30f, slideAmount);
        hips *= lerpf(1.0f, 1.30f, slideAmount);
        ry -= 0.3f * slideAmount;
    }

    // Breathing expansion cycle logic
    float breath = 1.0f + 0.04f * sinf(r.breathingCycle);
    chest *= breath;

    float statePhase = r.animationPhase * 1.8f;
    float stepWave = std::sin(statePhase);
    float moveEnergy = clampf(std::fabs(r.velocity.x) / 32.0f, 0.0f, 0.24f);
    float liftEnergy = clampf(r.velocity.y * 0.012f, -0.10f, 0.10f);
    float driftEnergy = clampf(r.velocity.z * 0.048f, -0.10f, 0.10f);
    float jumpKick = (r.animationState == ANIM_JUMP) ? clampf(r.jumpHoldTimer / 0.16f, 0.0f, 1.0f) : 0.0f;
    float bounce = r.landingBounceFactor * 0.35f;
    float torsoLean = r.bodyLean * 0.16f + moveEnergy * 0.08f + jumpKick * 0.055f;
    float leanForward = torsoLean * renderFacing;
    float turnDrift = r.turnLean * 0.18f;
    float headDrift = driftEnergy * 0.5f + turnDrift;
    float headBob = (r.animationState == ANIM_IDLE) ? std::sin(gGame.time * 0.62f + r.position.x) * 0.02f : stepWave * 0.03f;

    Vector3 posHead = { rx + leanForward * 0.6f, ry + 1.65f * height + headBob + bounce * 0.6f + liftEnergy * 0.18f, rz + headDrift };
    Vector3 posChest = { rx + leanForward * 0.9f, ry + 1.30f * height + bounce * 0.3f + liftEnergy * 0.10f, rz + headDrift * 0.7f };
    Vector3 posWaist = { rx + leanForward * 0.5f, ry + 0.85f * height + bounce * 0.14f, rz + headDrift * 0.4f };
    Vector3 posHips = { rx + leanForward * 0.2f, ry + 0.6f * height, rz };
    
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
    Color cNeon = runnerNeonColor(r);
    if (r.glowLevel > 0) {
        if (r.glowStyle == 3) { // RAINBOW SHIFT
            float t = gGame.time * 2.2f;
            float r_val = sinf(t) * 0.5f + 0.5f;
            float g_val = sinf(t + 2.0f * PI / 3.0f) * 0.5f + 0.5f;
            float b_val = sinf(t + 4.0f * PI / 3.0f) * 0.5f + 0.5f;
            cNeon = Color{(unsigned char)(r_val * 255), (unsigned char)(g_val * 255), (unsigned char)(b_val * 255), 255};
        } else if (r.glowStyle == 4) { // HYPER PULSE
            float pulse = sinf(gGame.time * 22.0f) * 0.38f + 0.62f;
            cNeon = Color{cNeon.r, cNeon.g, cNeon.b, (unsigned char)(cNeon.a * pulse)};
        }
    }

    float nightFactor = clampf(1.0f - dayFactor, 0.0f, 1.0f);
    float beatGlow = getBeatIntensity();
    float motionGlow = clampf((std::fabs(r.velocity.x) + std::fabs(r.velocity.y) * 0.35f) / 32.0f, 0.0f, 1.0f);
    float actionGlow = (r.dashTimer > 0.0f || r.vaultTimer > 0.0f || r.isGrappling || r.isFiringWeapon) ? 0.28f : 0.0f;
    float syncGlow = clampf(gGame.sync / 100.0f, 0.0f, 1.0f) * 0.18f;
    
    float baseNeon = 0.52f + nightFactor * 0.38f + beatGlow * 0.24f + motionGlow * 0.22f + actionGlow + syncGlow;
    if (r.glowLevel > 0) {
        baseNeon += (float)r.glowLevel * 0.18f;
    }
    float neonStrength = clampf(baseNeon, 0.48f, 1.0f + (float)r.glowLevel * 0.1f);
    Color cRadium = runnerRadiumColor(r);

    // A restrained ground-hugging dust cue makes hard landings read clearly.
    // It uses the existing impact state and leaves movement/collision untouched.
    if (r.grounded && r.landingImpact > 0.03f) {
        float dustStrength = clampf(r.landingImpact / 1.2f, 0.0f, 1.0f);
        float dustRadius = 0.55f + dustStrength * 1.10f;
        Color dustColor{174, 164, 148, 255};
        DrawCircle3D(Vector3{rx, r.position.y + 0.035f, rz}, dustRadius,
                     Vector3{1, 0, 0}, 90.0f, Fade(dustColor, 0.16f * dustStrength));
    }

    if (useSimpleCharacterLod) {
        drawDynamicShadow3D(Vector3{rx, r.position.y, rz}, 1.8f * height, 0.55f, sunX, sunY, dayFactor);
        DrawCylinderEx(posHips, posWaist, 0.25f * hips, 0.24f * hips, 8, cSuit);
        DrawCylinderEx(posWaist, posChest, 0.24f * hips, 0.31f * chest, 8, cSuit);
        DrawCylinderEx(posChest, posHead, 0.12f, 0.10f, 6, cSkin);
        DrawSphere(posHead, 0.28f, cSkin);
        DrawSphere(Vector3{posHead.x - 0.06f * renderFacing, posHead.y + 0.12f, posHead.z}, 0.25f, cHair);

        float stride = std::sin(r.animationPhase * 2.0f) * clampf(std::fabs(r.velocity.x) / 18.0f, 0.0f, 1.0f) * 0.18f;
        Vector3 leftShoulder{posChest.x, posChest.y + 0.02f, posChest.z - 0.30f * shoulder};
        Vector3 rightShoulder{posChest.x, posChest.y + 0.02f, posChest.z + 0.30f * shoulder};
        Vector3 leftHand{posWaist.x - stride * renderFacing, posWaist.y + 0.02f, posWaist.z - 0.38f * shoulder};
        Vector3 rightHand{posWaist.x + stride * renderFacing, posWaist.y + 0.02f, posWaist.z + 0.38f * shoulder};
        DrawCylinderEx(leftShoulder, leftHand, 0.105f, 0.075f, 6, cSuit);
        DrawCylinderEx(rightShoulder, rightHand, 0.105f, 0.075f, 6, cSuit);

        Vector3 leftLeg{posHips.x - stride * renderFacing, ry + 0.04f, rz - 0.15f};
        Vector3 rightLeg{posHips.x + stride * renderFacing, ry + 0.04f, rz + 0.15f};
        DrawCylinderEx(Vector3{posHips.x, posHips.y, rz - 0.15f}, leftLeg, 0.15f, 0.085f, 6, cSuit);
        DrawCylinderEx(Vector3{posHips.x, posHips.y, rz + 0.15f}, rightLeg, 0.15f, 0.085f, 6, cSuit);
        return;
    }

    // Dynamic Stretching Shadow
    drawDynamicShadow3D(Vector3{rx, r.position.y, rz}, 1.8f * height, 0.55f, sunX, sunY, dayFactor);
    // Aura spheres are translucent and must not occlude the opaque character mesh.
    rlDisableDepthMask();
    drawRunnerNeonAura3D(posHead, posChest, posHips, r.position.y, cNeon, neonStrength, height, r.glowLevel, r.glowStyle);
    if (gGame.phase != Phase::Customization) {
        drawRadiumRunnerIllumination(r, posHead, posChest, posHips, r.position.y, cRadium, neonStrength, height);
    }
    rlEnableDepthMask();

    // 3D Mesh Assemblies — unified character shader pipeline
    CharacterRenderCtx charCtx = makeCharacterRenderCtx(r, skyColor, sunX, sunY, dayFactor, posHead);
    std::vector<HairStrand>& hairStrands = (r.name == "Naya") ? gNayaHairStrands : gSolHairStrands;
    // Menu and character-preview phases do not run gameplay hair physics, so
    // prepare strands here as well; this also rebuilds immediately on style change.
    ensureHairStrands(r, hairStrands, posHead, 0.30f);

    bool riggedCharacterDrawn = drawRiggedRunner(
        r, rx, ry, rz, renderFacing, height, skyColor, sunX, sunY, dayFactor,
        cSkin, cSuit, cHair, cGear, cTrim, posHead);
    if (riggedCharacterDrawn) {
        drawHairStrands3D(hairStrands, cHair, posHead, gGame.phase == Phase::Customization);
        float modelFrontX = rx + renderFacing * 0.16f;
        drawNeonTube3D(Vector3{modelFrontX, posChest.y + 0.06f, rz - 0.17f},
                       Vector3{modelFrontX, posChest.y + 0.06f, rz + 0.17f},
                       0.024f, cNeon, neonStrength * 0.86f);
        drawNeonTube3D(Vector3{modelFrontX, posChest.y + 0.06f, rz},
                       Vector3{modelFrontX, posWaist.y - 0.05f, rz},
                       0.027f, cNeon, neonStrength);
        if (r.glowLevel == 5) {
            float angle = gGame.time * 2.5f;
            Vector3 haloPos = { rx, posHead.y + 0.38f * height + sinf(angle)*0.04f, rz };
            DrawCircle3D(haloPos, 0.34f, Vector3{0, 1, 0}, 0.0f, Fade(cNeon, 0.75f));
            DrawCircle3D(haloPos, 0.37f, Vector3{0, 1, 0}, 0.0f, Fade(WHITE, 0.55f));
        }
    } else {

    drawCharacterFaceVolume(posHead, 0.31f, cSkin, charCtx);  // Reduce the oversized avatar head while keeping a smooth face silhouette.
    Vector3 posJaw = { rx + 0.05f * renderFacing, posHead.y - 0.12f, posHead.z };
    drawCharacterFaceVolume(posJaw, 0.18f, cSkin, charCtx);  // Keep the jaw edge smooth beside the face.

    drawCharacterEyes(posHead, renderFacing, Color{80, 50, 30, 255}, cSkin, charCtx, r.blinkAmount);
    drawCharacterFace(posHead, renderFacing, cSkin, cHair, charCtx);

    drawNeonTube3D(Vector3{rx - 0.18f, posHead.y + 0.02f, rz + 0.20f}, Vector3{rx + 0.18f, posHead.y + 0.02f, rz + 0.20f}, 0.060f, cNeon, neonStrength);
    // A low-cost scalp layer gives the existing animated strands a natural base.
    drawCharacterHairCap(posHead, cHair, charCtx);
    drawHairStrands3D(hairStrands, cHair, posHead, gGame.phase == Phase::Customization);

    if (r.glowLevel == 5) {
        float angle = gGame.time * 2.5f;
        Vector3 haloPos = { rx, posHead.y + 0.38f * height + sinf(angle)*0.04f, rz };
        DrawCircle3D(haloPos, 0.34f, Vector3{0, 1, 0}, 0.0f, Fade(cNeon, 0.75f));
        DrawCircle3D(haloPos, 0.37f, Vector3{0, 1, 0}, 0.0f, Fade(WHITE, 0.55f));
    }

    drawCharacterSkinCylinder(posChest, posHead, 0.12f, 0.10f, cSkin, charCtx);
    drawCharacterShoulders(posChest, 0.32f * shoulder, cSuit, cGear, charCtx);
    drawCharacterChestPlate(posChest, chest, cSuit, cTrim, charCtx);
    drawCharacterHipArmor(posHips, hips, cSuit, cTrim, charCtx);
    drawCharacterAccessoryBelt(posWaist, cGear, charCtx);

    drawCharacterClothPart(posChest, 0.42f * chest, cSuit, charCtx);
    drawCharacterClothCylinder(posWaist, posChest, 0.26f * hips, 0.38f * chest, cSuit, charCtx);
    drawCharacterClothPart(posHips, 0.34f * hips, cSuit, charCtx);

    drawCharacterGearCube(Vector3{rx - 0.25f, posChest.y - 0.1f, rz}, 0.22f, 0.50f * height, 0.38f * chest, cGear);
    drawCharacterGearCube(Vector3{rx - 0.25f, posChest.y - 0.15f, rz}, 0.24f, 0.12f, 0.28f, cTrim);
    drawNeonTube3D(Vector3{rx, posChest.y + 0.20f, rz + 0.37f}, Vector3{rx, posWaist.y - 0.08f, rz + 0.32f}, 0.030f, cNeon, neonStrength);
    drawNeonTube3D(Vector3{rx - 0.22f, posChest.y + 0.02f, rz + 0.39f}, Vector3{rx + 0.22f, posChest.y + 0.02f, rz + 0.39f}, 0.024f, cNeon, neonStrength * 0.86f);
    drawNeonTube3D(Vector3{rx - 0.36f, posChest.y + 0.12f, rz - 0.22f}, Vector3{rx - 0.36f, posChest.y - 0.34f, rz - 0.22f}, 0.020f, cNeon, neonStrength * 0.75f);

    float armSwing = 0.0f;
    if (r.grounded) {
        float speedFactor = clampf(std::fabs(r.velocity.x) / 4.0f, 0.0f, 1.0f);
        if (r.animationState == ANIM_IDLE) speedFactor = 0.0f;
        float armRate = (r.animationState == ANIM_WALK) ? 1.9f : 2.2f;
        float motionMod = 0.72f + r.armIntensity * 0.28f;
        armSwing = (std::sin(r.animationPhase * armRate) * 34.0f * motionMod + r.bodyLean * 38.0f * renderFacing) * speedFactor;
        if (r.animationState == ANIM_WALK) armSwing *= 0.78f;
        if (r.animationState == ANIM_SPRINT) armSwing *= 1.08f;
    } else {
        if (r.animationState == ANIM_JUMP) armSwing = renderFacing * (-26.0f - jumpKick * 24.0f);
        else if (r.animationState == ANIM_LAND) armSwing = renderFacing * -24.0f;
        else if (r.animationState == ANIM_FALL) armSwing = renderFacing * -18.0f;
        else armSwing = renderFacing * -22.0f;
    }
    if (r.grounded && r.animationState == ANIM_LAND) {
        armSwing = lerpf(armSwing, renderFacing * -16.0f, clampf(landingSquash * 3.5f, 0.0f, 0.75f));
    }
    armSwing = lerpf(armSwing, 82.0f, slideAmount);
    drawCharacterArmAdvanced(Vector3{rx, posChest.y + 0.1f, rz - 0.36f * shoulder}, -1, armSwing, cSkin, cSuit, cGear, cNeon, neonStrength, charCtx);
    drawCharacterArmAdvanced(Vector3{rx, posChest.y + 0.1f, rz + 0.36f * shoulder}, 1, -armSwing, cSkin, cSuit, cGear, cNeon, neonStrength, charCtx);

    Vector3 leftFootTarget = sampleFootGround(r, -0.12f, -0.16f);
    Vector3 rightFootTarget = sampleFootGround(r, 0.12f, -0.16f);
    if (!r.grounded) {
        float airLift = clampf(std::fabs(r.velocity.y) * 0.03f, 0.20f, 0.42f);
        leftFootTarget.y = std::max(leftFootTarget.y, ry - 0.20f - airLift);
        rightFootTarget.y = std::max(rightFootTarget.y, ry - 0.20f - airLift);
    }
    float stride = 0.0f;
    if (r.grounded) {
        float speedFactor = clampf(std::fabs(r.velocity.x) / 4.0f, 0.0f, 1.0f);
        if (r.animationState == ANIM_IDLE) speedFactor = 0.0f;
        float stepRate = 1.7f + clampf(std::fabs(r.velocity.x) / 20.0f, 0.0f, 1.1f);
        stride = std::sin(r.animationPhase * stepRate) * 44.0f * getStepStretch(r) * speedFactor;
        if (r.animationState == ANIM_WALK) stride *= 0.82f;
        if (r.animationState == ANIM_SPRINT) stride *= 1.12f;
        if (r.animationState == ANIM_LAND) stride = lerpf(stride, 8.0f, clampf(landingSquash * 3.5f, 0.0f, 0.75f));
    } else if (r.animationState == ANIM_JUMP) {
        // Tuck the legs just after takeoff, then open them again into the fall.
        stride = -34.0f - jumpKick * 24.0f;
    } else if (r.animationState == ANIM_FALL) {
        stride = 18.0f + stepWave * 8.0f;
    }
    stride = lerpf(stride, -82.0f, slideAmount);
    drawCharacterLegAdvanced(Vector3{rx, posHips.y - 0.1f, rz - 0.16f}, -1, stride, leftFootTarget, cSuit, cGear, height, cNeon, neonStrength, charCtx);
    drawCharacterLegAdvanced(Vector3{rx, posHips.y - 0.1f, rz + 0.16f}, 1, -stride, rightFootTarget, cSuit, cGear, height, cNeon, neonStrength, charCtx);
    }
    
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

    if (r.isGrappling) {
        Vector3 start = { rx, posHead.y, rz };
        Vector3 end = toRaylib(r.grappleAnchor);
        DrawLine3D(start, end, LIGHTGRAY);
        DrawSphere(end, 0.3f, GdiToRaylibColor(r.trail));
        DrawCircle3D(end, 0.6f, Vector3{1, 0, 0}, 90.0f, Fade(WHITE, 0.5f));
    }

    // Sync overlink makes the always-on neon bloom harder.
    if (gGame.sync > 70.0f) {
        float pulse = (sinf(gGame.time * 8.0f) * 0.5f + 0.5f);
        DrawSphere(posChest, 0.44f + pulse * 0.18f, Fade(cNeon, 0.26f * (gGame.sync / 100.0f)));
        DrawCircle3D(Vector3{rx, r.position.y + 0.08f, rz}, 1.75f + pulse * 0.35f, Vector3{1, 0, 0}, 90.0f, Fade(cNeon, 0.22f * (gGame.sync / 100.0f)));
    }
}

static void drawGhostRunner3D(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor) {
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

static void drawKite3D() {
    Vector3 center = Vector3{ gKite.position.x, gKite.position.y, gKite.position.z };
    rlPushMatrix();
    rlTranslatef(center.x, center.y, center.z);
    rlRotatef(gKite.yawAngle * (180.0f / PI), 0, 1, 0);
    rlRotatef(gKite.pitchAngle * (180.0f / PI), 0, 0, 1);
    rlRotatef(gKite.rollAngle * (180.0f / PI), 1, 0, 0);
    
    Vector3 top = { 0.0f, 0.6f, 0.0f };
    Vector3 bottom = { 0.0f, -0.6f, 0.0f };
    Vector3 left = { -0.3f, 0.0f, -0.5f };
    Vector3 right = { -0.3f, 0.0f, 0.5f };
    
    DrawTriangle3D(top, left, bottom, GOLD);
    DrawTriangle3D(top, bottom, right, ORANGE);
    DrawTriangle3D(top, right, left, YELLOW);
    
    DrawLine3D(top, bottom, BLACK);
    DrawLine3D(left, right, BLACK);
    DrawLine3D(Vector3{-0.3f, 0.0f, -0.5f}, Vector3{-0.3f, 0.0f, 0.5f}, BROWN);
    DrawSphere(Vector3{0.0f, 0.0f, 0.0f}, 0.09f, WHITE);
    rlPopMatrix();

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

static void drawDrone3D(const Drone& d, Color skyColor) {
    Vector3 center = Vector3{ d.position.x, d.position.y, d.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    COLORREF baseCol = d.isBoss ? rgb(40, 20, 60) : rgb(60, 60, 70);
    Color body = GdiToRaylibColor(applyFog(baseCol, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color glow = GdiToRaylibColor(applyFog(rgb(255,0,0), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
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

static void drawFlyingCar3D(const FlyingCar& car, Color skyColor) {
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

static void drawPlane3D(const Plane& plane, Color skyColor) {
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
    Color cGlow = Fade(WHITE, 0.35f);

    DrawCylinderEx(tail, nose, plane.scale * 0.24f, plane.scale * 0.14f, 8, cFuse);
    DrawCube(Vector3{center.x + plane.scale * 0.2f, center.y, center.z}, plane.scale * 0.55f, plane.scale * 0.24f, plane.scale * 1.1f, Fade(cFuse, 0.9f));
    DrawCylinderEx(wingA, wingB, plane.scale * 0.12f, plane.scale * 0.12f, 6, cWing);
    DrawCylinderEx(tailA, tailB, plane.scale * 0.08f, plane.scale * 0.08f, 6, cWing);
    DrawSphere(Vector3{nose.x, nose.y, nose.z}, plane.scale * 0.24f, Fade(cGlow, 0.7f));
    DrawSphere(Vector3{tail.x + plane.scale * 0.25f, tail.y, tail.z}, plane.scale * 0.16f, Fade(RED, 0.45f));
    DrawCylinderEx(Vector3{center.x + plane.scale * 0.8f, center.y + 0.1f, center.z}, Vector3{center.x + plane.scale * 1.4f, center.y + 0.1f, center.z}, plane.scale * 0.05f, plane.scale * 0.02f, 6, Fade(YELLOW, 0.4f));
    DrawLine3D(Vector3{tail.x, tail.y + plane.scale * 0.5f, tail.z}, Vector3{tail.x - plane.scale * 0.8f, tail.y + plane.scale * 0.8f, tail.z}, Fade(cWing, 0.55f));
    DrawLine3D(Vector3{tail.x, tail.y - plane.scale * 0.5f, tail.z}, Vector3{tail.x - plane.scale * 0.8f, tail.y - plane.scale * 0.8f, tail.z}, Fade(cWing, 0.55f));
}

static void drawTree3D(const Tree& t, Color skyColor) {
    float swayScale = 0.65f + gResourcePack.vegetationMotion * 0.9f;
    float swayX = std::sin(gGame.time * 1.5f + t.position.x * 0.2f) * 0.4f * swayScale;
    float swayZ = std::cos(gGame.time * 1.1f + t.position.x * 0.15f) * 0.3f * swayScale;
    
    Vector3 basePos = Vector3{ t.position.x, t.position.y, t.position.z };
    Vector3 topPos = Vector3{ t.position.x + swayX, t.position.y + t.height, t.position.z + swayZ };
    
    float dist = Vector3Distance(toRaylib(gCamPos), basePos);
    Color cTrunk = GdiToRaylibColor(applyFog(t.trunkColor, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color cLeaf = GdiToRaylibColor(applyFog(t.leafColor, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    if (gResourcePack.qualityPreset == "low") {
        DrawCylinderEx(basePos, topPos, t.trunkWidth, t.trunkWidth * 0.7f, 6, cTrunk);
        DrawSphere(topPos, t.canopyRadius, cLeaf);
        return;
    }

    DrawCylinderEx(basePos, topPos, t.trunkWidth, t.trunkWidth * 0.7f, 10, cTrunk);
    DrawSphere(Vector3{basePos.x, basePos.y + 0.04f, basePos.z}, t.trunkWidth * 0.75f, Fade(cTrunk, 0.85f));
    DrawSphere(Vector3{basePos.x + t.trunkWidth * 0.4f, basePos.y + 0.03f, basePos.z - t.trunkWidth * 0.3f}, t.trunkWidth * 0.22f, Fade(envPaletteSteel(0.25f), 0.92f));
    DrawSphere(Vector3{basePos.x - t.trunkWidth * 0.38f, basePos.y + 0.02f, basePos.z + t.trunkWidth * 0.18f}, t.trunkWidth * 0.18f, Fade(envPaletteConcrete(0.2f), 0.88f));
    drawGroundFloraPatch(Vector3{basePos.x, basePos.y, basePos.z}, t.trunkWidth * 1.8f, Color{45, 120, 55, 255}, Color{80, 90, 102, 255}, 1.0f);

    DrawSphere(topPos, t.canopyRadius, cLeaf);
    DrawSphere(Vector3{topPos.x - 0.6f, topPos.y + 0.25f, topPos.z + 0.15f}, t.canopyRadius * 0.72f, Fade(cLeaf, 0.94f));
    DrawSphere(Vector3{topPos.x + 0.55f, topPos.y - 0.18f, topPos.z - 0.35f}, t.canopyRadius * 0.68f, Fade(cLeaf, 0.86f));
    DrawSphere(Vector3{topPos.x + swayZ * 0.35f, topPos.y + 0.05f, topPos.z - swayX * 0.35f}, t.canopyRadius * 0.5f, Fade(cLeaf, 0.8f));
    if (gResourcePack.vegetationLoaded && dist < 180.0f) {
        DrawSphere(Vector3{topPos.x + swayZ * 0.4f, topPos.y + 0.15f, topPos.z - swayX * 0.4f}, t.canopyRadius * 0.55f, Fade(cLeaf, 0.82f));
        DrawLine3D(Vector3{basePos.x, basePos.y + t.height * 0.45f, basePos.z}, topPos, Fade(cTrunk, 0.55f));
    }
}

static void drawDragon3D(const Dragon& d, Color skyColor) {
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

static void drawCitizen3D(const Citizen& c, Color skyColor) {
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

static void drawPowerUp3D(const PowerUp& p, Color skyColor) {
    if (p.collected) return;
    Vector3 pos = Vector3{ p.position.x, p.position.y + 0.5f * std::sin(gGame.time * 4.0f), p.position.z };
    COLORREF color = p.type == "speedboost" ? rgb(255, 100, 100) : rgb(100, 150, 255);
    
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color cPower = GdiToRaylibColor(applyFog(color, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    
    DrawSphere(pos, 0.6f, cPower);
    DrawSphere(pos, 0.4f, WHITE);
}

static void drawDestructibleProp3D(const DestructibleProp& p, Color skyColor) {
    if (!p.active) return;
    Vector3 pos = toRaylib(p.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    
    if (p.type == PropType::Barrel) {
        Color bCol = GdiToRaylibColor(applyFog(rgb(180, 50, 40), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCylinder(pos, 0.6f, 0.6f, 1.2f, 16, bCol);
        DrawCylinderWires(pos, 0.6f, 0.6f, 1.2f, 16, DARKGRAY);
    } else if (p.type == PropType::Crate) {
        Color cCol = GdiToRaylibColor(applyFog(rgb(160, 110, 60), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCube(Vector3{pos.x, pos.y + 0.6f, pos.z}, 1.2f, 1.2f, 1.2f, cCol);
        DrawCubeWires(Vector3{pos.x, pos.y + 0.6f, pos.z}, 1.2f, 1.2f, 1.2f, BLACK);
    } else {
        Color fCol = GdiToRaylibColor(applyFog(rgb(120, 120, 120), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCube(Vector3{pos.x, pos.y + 0.8f, pos.z}, 2.0f, 1.6f, 0.2f, fCol);
        DrawCubeWires(Vector3{pos.x, pos.y + 0.8f, pos.z}, 2.0f, 1.6f, 0.2f, BLACK);
    }
}

static void drawGangMember3D(const GangMember& gm, Color skyColor) {
    if (!gm.active) return;
    Vector3 pos = toRaylib(gm.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    
    Color gCol = gm.gangId == 0 ? RED : PURPLE;
    gCol = GdiToRaylibColor(applyFog(RGB(gCol.r, gCol.g, gCol.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    
    DrawCylinder(pos, 0.4f, 0.4f, 1.8f, 12, gCol);
    DrawSphere(Vector3{pos.x, pos.y + 1.0f, pos.z}, 0.3f, Fade(BLACK, 0.8f));
}

static void drawTurfZone3D(const TurfZone& t, Color skyColor) {
    Vector3 pos = toRaylib(t.position);
    Color tCol = t.ownerGangId == 0 ? RED : PURPLE;
    DrawCircle3D(Vector3{pos.x, pos.y + 0.1f, pos.z}, t.radius, Vector3{1,0,0}, 90.0f, Fade(tCol, 0.2f));
}

static void drawHelicopter3D(const Helicopter& h, Color skyColor) {
    Vector3 pos = toRaylib(h.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color hCol = GdiToRaylibColor(applyFog(rgb(40, 40, 50), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color rotorCol = GdiToRaylibColor(applyFog(rgb(20, 20, 20), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(-h.heading * RAD2DEG, 0, 1, 0);
    rlRotatef(h.pitch * RAD2DEG, 1, 0, 0);
    rlRotatef(h.roll * RAD2DEG, 0, 0, 1);
    
    // Body
    DrawCube(Vector3{0, 1.0f, 0}, 1.5f, 1.5f, 4.0f, hCol);
    DrawCubeWires(Vector3{0, 1.0f, 0}, 1.5f, 1.5f, 4.0f, BLACK);
    DrawCube(Vector3{0, 1.5f, -2.5f}, 0.5f, 0.5f, 3.0f, hCol); // Tail
    DrawCube(Vector3{0, 2.0f, -3.8f}, 0.2f, 1.5f, 0.8f, hCol); // Tail fin
    
    // Main Rotor
    rlPushMatrix();
    rlTranslatef(0, 1.8f, 0);
    rlRotatef(gGame.time * h.rotorSpeed * 50.0f, 0, 1, 0);
    DrawCube(Vector3{0,0,0}, 8.0f, 0.1f, 0.4f, rotorCol);
    DrawCube(Vector3{0,0,0}, 0.4f, 0.1f, 8.0f, rotorCol);
    rlPopMatrix();
    
    // Tail Rotor
    rlPushMatrix();
    rlTranslatef(0.3f, 2.0f, -3.8f);
    rlRotatef(gGame.time * h.rotorSpeed * 50.0f, 1, 0, 0);
    DrawCube(Vector3{0,0,0}, 0.1f, 1.5f, 0.2f, rotorCol);
    DrawCube(Vector3{0,0,0}, 0.1f, 0.2f, 1.5f, rotorCol);
    rlPopMatrix();
    
    rlPopMatrix();
}

static void drawEnergyDrink3D(const EnergyDrink& ed, Color skyColor) {
    if (ed.collected) return;
    Vector3 pos = Vector3{ ed.position.x, ed.position.y + 0.3f * std::sin(gGame.time * 3.0f), ed.position.z };
    
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color cDrink = GdiToRaylibColor(applyFog(rgb(255,60,60), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    
    DrawCube(pos, 0.35f, 0.70f, 0.35f, cDrink);
    DrawSphere(Vector3{pos.x, pos.y + 0.4f, pos.z}, 0.18f, GdiToRaylibColor(applyFog(rgb(255,180,100), dist, RGB(skyColor.r, skyColor.g, skyColor.b))));
}

static void drawPlayfieldGuides3D() {
    if (gGame.gtaMode) return;
    const float lanes[] = {-6.0f, 0.0f, 6.0f};
    float centerX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    float minVisibleX = centerX - 80.0f;
    float maxVisibleX = centerX + 155.0f;
    float pulse = radiumPulse(centerX * 0.02f);
    Color nayaRadium = runnerRadiumColor(gGame.naya);
    Color solRadium = runnerRadiumColor(gGame.sol);
    Color laneRadium = Color{
        (unsigned char)clampf((nayaRadium.r + solRadium.r) * 0.5f, 0.0f, 255.0f),
        (unsigned char)clampf((nayaRadium.g + solRadium.g) * 0.5f, 0.0f, 255.0f),
        (unsigned char)clampf((nayaRadium.b + solRadium.b) * 0.5f, 0.0f, 255.0f),
        255
    };

    for (size_t i = 0; i < gBuildings.size(); ++i) {
        const Building& b = gBuildings[i];
        float minX = b.x - b.width * 0.5f;
        float maxX = b.x + b.width * 0.5f;
        if (maxX < minVisibleX || minX > maxVisibleX) continue;

        float minZ = b.z - b.depth * 0.5f;
        float maxZ = b.z + b.depth * 0.5f;
        float y = b.top + 0.10f;
        float runMinX = minX + 1.2f;
        float runMaxX = maxX - 1.2f;
        if (runMaxX <= runMinX) continue;

        // Radium center runway strip
        drawRadiumGlowTube3D(Vector3{runMinX, y + 0.03f, 0.0f}, Vector3{runMaxX, y + 0.03f, 0.0f}, 0.055f, laneRadium, 0.72f * pulse);
        DrawLine3D(Vector3{runMinX, y + 0.04f, 0.0f}, Vector3{runMaxX, y + 0.04f, 0.0f}, Fade(WHITE, 0.18f * pulse));

        // Radium edge beacons along rooftop perimeter
        float edgeStep = 3.5f;
        for (float lx = runMinX; lx < runMaxX; lx += edgeStep) {
            float beaconPulse = sinf(gGame.time * 5.5f + lx * 0.12f) * 0.5f + 0.5f;
            drawRadiumGlowTube3D(Vector3{lx, y + 0.05f, minZ + 0.35f}, Vector3{lx, y + 0.22f, minZ + 0.35f}, 0.028f, laneRadium, (0.45f + beaconPulse * 0.35f) * pulse);
            drawRadiumGlowTube3D(Vector3{lx, y + 0.05f, maxZ - 0.35f}, Vector3{lx, y + 0.22f, maxZ - 0.35f}, 0.028f, laneRadium, (0.45f + beaconPulse * 0.35f) * pulse);
        }

        for (int lane = 0; lane < 3; ++lane) {
            float z = lanes[lane];
            if (z > minZ + 0.6f && z < maxZ - 0.6f) {
                Color laneCol = (lane == 0) ? nayaRadium : ((lane == 2) ? solRadium : laneRadium);
                float laneStrength = (lane == 1) ? 0.85f : 0.62f;
                drawRadiumGlowTube3D(Vector3{runMinX, y + 0.02f, z}, Vector3{runMaxX, y + 0.02f, z}, 0.038f, laneCol, laneStrength * pulse);
                for (float lx = runMinX + 1.5f; lx < runMaxX; lx += 4.0f) {
                    float localPulse = sinf(gGame.time * 6.0f + lx * 0.15f + z) * 0.5f + 0.5f;
                    DrawSphere(Vector3{lx, y + 0.06f, z}, 0.08f, Fade(laneCol, (0.35f + localPulse * 0.25f) * pulse));
                }
            }
        }
    }

    for (size_t i = 0; i < gCheckpoints.size(); ++i) {
        float x = gCheckpoints[i].x;
        if (x < minVisibleX || x > maxVisibleX) continue;
        float top = 0.0f;
        if (!roofAt(x, 0.0f, top)) top = 0.0f;
        Color color = ((int)i == gGame.checkpoint) ? Color{255, 230, 120, 255} : Color{75, 220, 230, 255};
        Color radiumGate = ((int)i == gGame.checkpoint) ? Color{180, 255, 120, 255} : Color{90, 255, 170, 255};
        drawRadiumGlowTube3D(Vector3{x, top + 0.2f, -8.5f}, Vector3{x, top + 8.0f, -8.5f}, 0.14f, radiumGate, 0.78f * pulse);
        drawRadiumGlowTube3D(Vector3{x, top + 0.2f, 8.5f}, Vector3{x, top + 8.0f, 8.5f}, 0.14f, radiumGate, 0.78f * pulse);
        drawRadiumGlowTube3D(Vector3{x, top + 7.4f, -8.5f}, Vector3{x, top + 7.4f, 8.5f}, 0.10f, radiumGate, 0.65f * pulse);
        DrawCylinderEx(Vector3{x, top + 0.2f, -8.5f}, Vector3{x, top + 8.0f, -8.5f}, 0.12f, 0.12f, 8, color);
        DrawCylinderEx(Vector3{x, top + 0.2f, 8.5f}, Vector3{x, top + 8.0f, 8.5f}, 0.12f, 0.12f, 8, color);
        DrawLine3D(Vector3{x, top + 7.4f, -8.5f}, Vector3{x, top + 7.4f, 8.5f}, color);
    }
}

static void drawWindIndicator2D(int x, int y) {
    DrawCircle(x, y, 30, Color{20, 25, 35, 200});
    DrawCircleLines(x, y, 30, Color{100, 150, 255, 180});
    
    float ang = (gGame.windDir > 0) ? 0.0f : PI;
    Vector2 end = { (float)x + cosf(ang) * gGame.windSpeed * 2.0f, (float)y + sinf(ang) * gGame.windSpeed * 2.0f };
    DrawLineEx(Vector2{(float)x, (float)y}, end, 3.0f, SKYBLUE);
    DrawText("WIND", x - 15, y + 35, 10, WHITE);
}

static void drawMinimap2D(int x, int y, int w, int h) {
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

static void drawSyncTether3D(Color tetherCol) {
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

static void drawAnalysisDashboard2D() {
    if (!keyDown(VK_F3)) return;
    
    int x = gWidth - 320, y = 120;
    DrawRectangle(x, y, 300, 200, Color{10, 10, 15, 220});
    DrawRectangleLines(x, y, 300, 200, SKYBLUE);
    
    DrawText("NEURAL SYSTEM ANALYSIS", x + 15, y + 15, 16, SKYBLUE);
    DrawLine(x + 15, y + 35, x + 285, y + 35, GRAY);
    
    char buf[128];
    sprintf(buf, "FRAME RATE: %.1f FPS", gGame.analysis.fps);
    DrawText(buf, x + 20, y + 50, 14, gGame.analysis.fps < 30 ? RED : LIME);
    
    sprintf(buf, "RENDER LATENCY: %.2f ms", gGame.analysis.frameTime);
    DrawText(buf, x + 20, y + 75, 14, WHITE);
    
    sprintf(buf, "WORLD GEOMETRY: %d units", gGame.analysis.buildingCount);
    DrawText(buf, x + 20, y + 100, 14, LIGHTGRAY);
    
    sprintf(buf, "ACTIVE PARTICLES: %d", gGame.analysis.particleCount);
    DrawText(buf, x + 20, y + 125, 14, LIGHTGRAY);
    
    sprintf(buf, "ENGINE STATUS: %s", gGame.analysis.loadStatus.c_str());
    DrawText(buf, x + 20, y + 160, 16, GOLD);
}

static void drawPoliceVehicle3D(const PoliceVehicle& pv) {
    Vector3 pos = toRaylib(pv.position);
    float len = 4.2f;
    float wid = 1.8f;
    float beat = getBeatIntensity();
    
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(pv.heading * RAD2DEG, 0, 1, 0);
    
    DrawCube(Vector3{0, 0.06f, 0}, wid, 1.0f, len, BLACK);
    DrawCube(Vector3{0, 0.02f, 0.18f}, wid * 1.01f, 0.95f, len * 0.42f, WHITE);
    DrawCube(Vector3{0, 0.4f, len * 0.34f}, wid * 0.82f, 0.5f, len * 0.43f, BLACK);
    DrawCube(Vector3{0, 0.58f, len * 0.03f}, wid * 0.72f, 0.42f, len * 0.36f, Color{44, 54, 74, 220});
    DrawCube(Vector3{0, 0.14f, -len * 0.28f}, wid * 0.64f, 0.22f, len * 0.14f, Fade(Color{25, 25, 30, 255}, 0.7f));
    DrawCube(Vector3{0, 0.6f, -len * 0.14f}, wid * 0.54f, 0.18f, len * 0.08f, Fade(WHITE, 0.24f));
    
    // Wheels
    Color wheelCol = Color{30, 30, 35, 255};
    float wheelR = 0.45f;
    DrawCylinderEx(Vector3{-wid*0.5f, -0.2f, len*0.3f}, Vector3{-wid*0.5f-0.1f, -0.2f, len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{wid*0.5f, -0.2f, len*0.3f}, Vector3{wid*0.5f+0.1f, -0.2f, len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{-wid*0.5f, -0.2f, -len*0.3f}, Vector3{-wid*0.5f-0.1f, -0.2f, -len*0.3f}, wheelR, wheelR, 8, wheelCol);
    DrawCylinderEx(Vector3{wid*0.5f, -0.2f, -len*0.3f}, Vector3{wid*0.5f+0.1f, -0.2f, -len*0.3f}, wheelR, wheelR, 8, wheelCol);
    
    // Headlights (White spotlights)
    DrawSphere(Vector3{-wid*0.35f, 0.1f, len*0.5f}, 0.2f, WHITE);
    DrawSphere(Vector3{wid*0.35f, 0.1f, len*0.5f}, 0.2f, WHITE);
    
    // Headlight cone beams
    DrawCylinderEx(Vector3{-wid*0.35f, 0.1f, len*0.5f}, Vector3{-wid*0.35f, -0.1f, len*0.5f + 8.0f}, 0.2f, 1.8f, 8, Fade(WHITE, 0.12f));
    DrawCylinderEx(Vector3{wid*0.35f, 0.1f, len*0.5f}, Vector3{wid*0.35f, -0.1f, len*0.5f + 8.0f}, 0.2f, 1.8f, 8, Fade(WHITE, 0.12f));

    // Taillights (Red)
    DrawSphere(Vector3{-wid*0.35f, 0.1f, -len*0.5f}, 0.2f, RED);
    DrawSphere(Vector3{wid*0.35f, 0.1f, -len*0.5f}, 0.2f, RED);
    
    // Siren Bar (Flashing Red and Blue)
    bool flashState = ((int)(GetTime() * 10.0f) % 2 == 0);
    Color leftSiren = flashState ? RED : Color{0, 0, 150, 255};
    Color rightSiren = flashState ? Color{150, 0, 0, 255} : BLUE;
    
    DrawCube(Vector3{0, 0.85f, -len*0.05f}, wid * 0.6f, 0.15f, 0.2f, DARKGRAY);
    DrawSphere(Vector3{-wid * 0.2f, 0.95f, -len*0.05f}, 0.18f, leftSiren);
    DrawSphere(Vector3{wid * 0.2f, 0.95f, -len*0.05f}, 0.18f, rightSiren);
    
    rlPopMatrix();

    // Projected flashing light on the street underneath
    DrawCircle3D(Vector3{pv.position.x, STREET_Y + 0.05f, pv.position.z}, 6.0f, Vector3{1, 0, 0}, 90.0f, Fade(flashState ? RED : BLUE, 0.15f + 0.05f * beat));
}

static void drawPedestrian3D(const Pedestrian& ped, Color skyColor) {
    float stride = sinf(ped.movePhase) * 0.22f * (ped.speed / 3.0f);
    float bounce = sinf(ped.bob) * 0.12f;
    float jumpOffset = ped.isJumping ? 0.28f : 0.0f;
    float climbLean = ped.isClimbing ? -0.18f : 0.0f;
    Vector3 pos = Vector3{ ped.position.x, ped.position.y + bounce + jumpOffset, ped.position.z };

    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    Color bodyColor = GdiToRaylibColor(applyFog(ped.outfitColor, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color skinColor = GdiToRaylibColor(applyFog(rgb(230, 200, 180), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color hairColor = GdiToRaylibColor(applyFog(ped.hairColor, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color eyeColor = (ped.emotion == EMOTION_PANICKED) ? RED : (ped.emotion == EMOTION_CONFIDENT ? LIME : Fade(WHITE, 0.45f));

    Vector3 torsoTop = { pos.x, pos.y + 1.2f, pos.z };
    Vector3 torsoBottom = { pos.x, pos.y + 0.35f, pos.z };
    DrawCylinderEx(torsoTop, torsoBottom, 0.24f, 0.26f, 12, bodyColor);

    Vector3 leftKnee = { pos.x - 0.14f, pos.y + 0.45f, pos.z + stride * 0.4f };
    Vector3 rightKnee = { pos.x + 0.14f, pos.y + 0.45f, pos.z - stride * 0.4f };
    Vector3 leftFoot = { pos.x - 0.14f, pos.y - 0.08f, pos.z - stride * 0.3f };
    Vector3 rightFoot = { pos.x + 0.14f, pos.y - 0.08f, pos.z + stride * 0.3f };
    DrawCylinderEx(leftFoot, leftKnee, 0.07f, 0.08f, 8, bodyColor);
    DrawCylinderEx(rightFoot, rightKnee, 0.07f, 0.08f, 8, bodyColor);

    Vector3 leftHand = { pos.x - 0.22f, pos.y + 0.7f, pos.z - stride * 0.25f };
    Vector3 rightHand = { pos.x + 0.22f, pos.y + 0.7f, pos.z + stride * 0.25f };
    Vector3 leftShoulder = { pos.x - 0.18f, pos.y + 1.02f + climbLean, pos.z };
    Vector3 rightShoulder = { pos.x + 0.18f, pos.y + 1.02f + climbLean, pos.z };
    DrawCylinderEx(leftHand, leftShoulder, 0.06f, 0.07f, 8, bodyColor);
    DrawCylinderEx(rightHand, rightShoulder, 0.06f, 0.07f, 8, bodyColor);

    Vector3 headPos = { pos.x, pos.y + 1.48f, pos.z };
    DrawSphere(headPos, 0.18f, skinColor);
    drawHair3D(headPos, hairColor, HAIR_SHORT, 0.9f);
    DrawSphere(Vector3{headPos.x - 0.05f, headPos.y + 0.03f, headPos.z + 0.15f}, 0.04f, eyeColor);
    DrawSphere(Vector3{headPos.x + 0.05f, headPos.y + 0.03f, headPos.z + 0.15f}, 0.04f, eyeColor);
    DrawCylinderEx(Vector3{headPos.x, headPos.y - 0.04f, headPos.z + 0.15f}, Vector3{headPos.x, headPos.y, headPos.z + 0.08f}, 0.02f, 0.01f, 6, DARKGRAY);

    Color shadowColor = Fade(BLACK, 0.18f);
    DrawCircle3D(Vector3{pos.x, pos.y - 0.05f, pos.z}, 0.28f, Vector3{1, 0, 0}, 90.0f, shadowColor);
}

static void drawLocalRadar2D(int cx, int cy, int radius) {
    // Dark transparent backing circle
    DrawCircle(cx, cy, (float)radius, Color{10, 15, 25, 220});
    // Outer border
    DrawCircleLines(cx, cy, (float)radius, Color{0, 255, 100, 255});
    // Inner range grid rings
    DrawCircleLines(cx, cy, (float)radius * 0.66f, Color{0, 200, 80, 80});
    DrawCircleLines(cx, cy, (float)radius * 0.33f, Color{0, 200, 80, 80});
    // Crosshairs
    DrawLine(cx - radius, cy, cx + radius, cy, Color{0, 200, 80, 60});
    DrawLine(cx, cy - radius, cx, cy + radius, Color{0, 200, 80, 60});

    // Radar scan sweep line
    float sweepAngle = gGame.time * 3.5f;
    DrawLine(cx, cy, cx + (int)(cosf(sweepAngle) * radius), cy + (int)(sinf(sweepAngle) * radius), Fade(LIME, 0.4f));

    // Player position (always center of the radar)
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    float leadRot = lead.facing >= 0.0f ? 0.0f : PI;
    if (gGame.inVehicle && gGame.vehicleIndex >= 0) leadRot = gStreetVehicles[gGame.vehicleIndex].heading;

    // Draw small green triangle for player
    Vector2 p1 = { (float)cx + cosf(leadRot) * 6.0f, (float)cy + sinf(leadRot) * 6.0f };
    Vector2 p2 = { (float)cx + cosf(leadRot + 2.5f) * 4.0f, (float)cy + sinf(leadRot + 2.5f) * 4.0f };
    Vector2 p3 = { (float)cx + cosf(leadRot - 2.5f) * 4.0f, (float)cy + sinf(leadRot - 2.5f) * 4.0f };
    DrawTriangle(p1, p2, p3, LIME);

    // Scaling factor (radar covers about 120 meters radius)
    float radarRange = 120.0f;
    float radarScale = (float)radius / radarRange;

    // Helper lambda to draw entities on the radar
    auto drawBlip = [&](Vec3 entPos, Color col, float size, bool flashing = false) {
        float dx = entPos.x - lead.position.x;
        float dz = entPos.z - lead.position.z;
        float dist = sqrtf(dx * dx + dz * dz);
        if (dist < radarRange) {
            float rx = cx + dx * radarScale;
            float ry = cy + dz * radarScale;
            
            float alpha = 1.0f;
            if (flashing) {
                alpha = ((int)(GetTime() * 8.0f) % 2 == 0) ? 1.0f : 0.2f;
            }
            DrawCircle((int)rx, (int)ry, size, Fade(col, alpha));
        }
    };

    // 1. Draw traffic and parked vehicles
    for (const auto& v : gTrafficCars) {
        drawBlip(v.position, GRAY, 3.0f);
    }
    for (size_t i = 0; i < gStreetVehicles.size(); i++) {
        if (gGame.inVehicle && (int)i == gGame.vehicleIndex) continue;
        drawBlip(gStreetVehicles[i].position, LIGHTGRAY, 3.0f);
    }

    // 2. Draw police vehicles
    for (const auto& pv : gPoliceVehicles) {
        if (pv.active) {
            bool copFlash = ((int)(GetTime() * 10.0f) % 2 == 0);
            drawBlip(pv.position, copFlash ? RED : BLUE, 4.0f, true);
        }
    }

    // 3. Draw police drones
    for (const auto& dr : gDrones) {
        if (dr.isPolice) {
            bool copFlash = ((int)(GetTime() * 10.0f) % 2 == 0);
            drawBlip(dr.position, copFlash ? RED : BLUE, 3.0f, true);
        }
    }

    // 4. Draw Safehouses (Green squares)
    for (const auto& sh : gSafeHouses) {
        float dx = sh.position.x - lead.position.x;
        float dz = sh.position.z - lead.position.z;
        float dist = sqrtf(dx*dx + dz*dz);
        if (dist < radarRange) {
            int rx = cx + (int)(dx * radarScale);
            int ry = cy + (int)(dz * radarScale);
            DrawRectangle(rx - 4, ry - 4, 8, 8, GREEN);
        }
    }

    // 5. Draw shops (Weapon Shop = Orange, Car Shop = Lime)
    drawBlip(gGame.weaponShopPos, ORANGE, 4.5f);
    drawBlip(gGame.carShopPos, LIME, 4.5f);

    // 6. Draw active mission target
    if (gGame.mission.active) {
        bool missionFlash = ((int)(GetTime() * 6.0f) % 2 == 0);
        Color mCol = (gGame.mission.type == MissionType::Delivery) ? LIME : GOLD;
        drawBlip(gGame.mission.targetPos, mCol, 5.0f, missionFlash);
    }

    // 7. Draw Hack Terminals
    for (const auto& ht : gHackTerminals) {
        if (!ht.used) {
            drawBlip(ht.position, SKYBLUE, 3.0f);
        }
    }

    // 8. Draw cash/tokens in area
    for (const auto& t : gTokens) {
        if (!t.collected) {
            drawBlip(t.position, GOLD, 3.0f);
        }
    }

    // Label radar
    DrawText("GPS LOCAL RADAR", cx - radius, cy + radius + 8, 10, GREEN);
}

// ============================================================================
