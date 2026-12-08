// ENVIRONMENT VISUALS PACK — additive graphics layer (no gameplay/collision changes)
// ============================================================================

struct EnvVisualSettings {
    bool enabled = true;
    bool modernColorScheme = true;  // Use a curated, physically plausible urban palette
    bool advancedLighting = true;   // Enable restrained AO, reflections and atmospheric depth
    bool cinematicEffects = false;  // Keep traversal legible; no default blur/aberration
};
static EnvVisualSettings gEnvVisuals;

// ---------------------------------------------------------------------------
// Palette & procedural helpers (deterministic per-world-position)
// ---------------------------------------------------------------------------
static int envHashInt(float x, float z, float y, int salt) {
    return (int)(std::fabs(x * 17.3f + z * 11.7f + y * 5.1f + (float)salt * 23.0f)) % 1000;
}

static Color envPaletteGlassBlue(float t) {
    return Color{(unsigned char)(104 + t * 20), (unsigned char)(140 + t * 20), (unsigned char)(180 + t * 20), 255};
}
static Color envPaletteConcrete(float t) {
    return Color{(unsigned char)(118 + t * 24), (unsigned char)(116 + t * 23), (unsigned char)(108 + t * 21), 255};
}
static Color envPaletteSteel(float t) {
    return Color{(unsigned char)(76 + t * 32), (unsigned char)(83 + t * 33), (unsigned char)(90 + t * 37), 255};
}
static Color envPaletteWarmBeige(float t) {
    return Color{(unsigned char)(154 + t * 26), (unsigned char)(143 + t * 24), (unsigned char)(121 + t * 22), 255};
}
static Color envBuildingSurfaceColor(const Building& building) {
    int seed = envHashInt(building.x, building.z, building.top, building.textureType + 41);
    int variation = seed % 11 - 5;
    int greenVariation = envHashInt(building.x, building.z, building.top, building.textureType + 53) % 11 - 5;
    int blueVariation = envHashInt(building.x, building.z, building.top, building.textureType + 67) % 11 - 5;
    int red = 0, green = 0, blue = 0;

    switch (building.textureType) {
        case 0: red = 132 + variation; green = 149 + greenVariation; blue = 171 + blueVariation; break; // cool panel cladding
        case 1: red = 173 + variation; green = 118 + greenVariation; blue = 92 + blueVariation; break; // muted terracotta brick
        case 2: red = 168 + variation; green = 164 + greenVariation; blue = 140 + blueVariation; break; // warm concrete
        case 3: red = 114 + variation; green = 148 + greenVariation; blue = 180 + blueVariation; break; // blue-gray glass
        case 4: red = 150 + variation; green = 168 + greenVariation; blue = 137 + blueVariation; break; // painted mineral finish
        default: return GdiToRaylibColor(building.color);
    }

    return Color{(unsigned char)red, (unsigned char)green, (unsigned char)blue, 255};
}
static unsigned char envBuildingMaterialTag(int textureType) {
    if (textureType < 0 || textureType > 5) return 255;
    int material = textureType;
    return (unsigned char)(250 - material * 2);
}
static Color envPaletteConstructionOrange() { return Color{205, 94, 35, 255}; }
static Color envPaletteWarningYellow() { return Color{212, 174, 45, 255}; }
static Color envPaletteEmergencyRed() { return Color{170, 48, 40, 255}; }
static Color envPaletteRooftopGreen() { return Color{54, 105, 61, 255}; }
static Color envPaletteNeonBlue() { return Color{55, 154, 190, 255}; }
static Color envPaletteNeonPurple() { return Color{132, 74, 170, 255}; }

static float envWetness() {
    // Rain is a local condition, not a permanent global gloss.  Keep a little
    // retained moisture after a storm without turning dry materials into mirrors.
    if (gGame.currentSeason != 1) return 0.0f;
    return clampf(gGame.weatherIntensity * 0.78f, 0.0f, 0.78f);
}

static Color envDarken(Color c, float amount) {
    float multiplier = clampf(1.0f - amount, 0.0f, 1.0f);
    c.r = (unsigned char)(c.r * multiplier);
    c.g = (unsigned char)(c.g * multiplier);
    c.b = (unsigned char)(c.b * multiplier);
    return c;
}

// ============================================================================
// MODERN BUILDING COLOR GENERATION (4K Visual Upgrade)
// ============================================================================
// Generate vibrant, varied building colors using modern palettes
static COLORREF generateModernBuildingColor(float x, float z, int seed, int style) {
    // Architectural finishes are intentionally restrained.  Saturated colour is
    // reserved for wayfinding and safety equipment, so a dense city reads as a
    // coherent place rather than a row of unrelated game pieces.
    static COLORREF urbanPalette[] = {
        RGB(78, 84, 88), RGB(102, 104, 100), RGB(126, 122, 112),
        RGB(72, 86, 94), RGB(88, 102, 108), RGB(122, 112, 96),
        RGB(98, 80, 67), RGB(110, 92, 74), RGB(66, 72, 78)
    };
    static COLORREF industrialPalette[] = {
        RGB(62, 67, 70), RGB(80, 82, 78), RGB(96, 90, 78),
        RGB(90, 72, 58), RGB(73, 82, 79), RGB(108, 102, 89),
        RGB(64, 73, 78), RGB(84, 76, 70), RGB(58, 62, 66)
    };
    // Heritage India 12-color palette: Rajasthani forts, Mughal marble, haveli ochre, festival marigold
    static COLORREF indiaPalette[] = {
        RGB(217, 136, 128), // Jaipur Pink — Hawa Mahal sandstone
        RGB(100, 149, 207), // Jodhpur Blue — the Blue City
        RGB(222, 184, 135), // Sandstone Gold — Rajasthani fort stone
        RGB(235, 168,  36), // Marigold Yellow — festival garlands
        RGB(201, 100,  59), // Terracotta Warm — traditional clay
        RGB(240, 235, 225), // Mughal White Marble — Taj-inspired
        RGB(245, 222, 179), // Temple Cream — South Indian gopuram base
        RGB(204, 153,  50), // Haveli Ochre — Shekhawati mansion walls
        RGB(  0, 128, 128), // Peacock Teal — decorative accent
        RGB(255, 153,  51), // Deep Saffron — cultural warmth
        RGB(219, 112, 147), // Lotus Pink — floral accent
        RGB( 54,  57, 112)  // Indigo Night — Rajasthani textile dye
    };

    int hash = (int)(std::abs(x * 73.5f) + std::abs(z * 91.3f) + (float)seed * 37.7f);

    // Heritage India: pick from Indian palette
    if (style == STYLE_HERITAGE_INDIA) {
        int colorIdx = hash % 12;
        COLORREF base = indiaPalette[colorIdx];
        int r = GetRValue(base), g = GetGValue(base), b = GetBValue(base);
        int rVar = (hash % 60 - 30) / 8;
        int gVar = ((hash / 60) % 60 - 30) / 8;
        int bVar = ((hash / 120) % 60 - 30) / 8;
        r = std::max(20, std::min(255, r + rVar));
        g = std::max(20, std::min(255, g + gVar));
        b = std::max(20, std::min(255, b + bVar));
        return RGB(r, g, b);
    }

    int colorIdx = hash % 9;
    COLORREF base = (style == STYLE_LAVA_MEGACITY || style == STYLE_STORMFALL_WASTELAND)
        ? industrialPalette[colorIdx] : urbanPalette[colorIdx];
    
    int r = GetRValue(base);
    int g = GetGValue(base);
    int b = GetBValue(base);
    
    // Subtle variation to avoid repetition
    int rVar = (hash % 100 - 50) / 10;
    int gVar = ((hash / 100) % 100 - 50) / 10;
    int bVar = ((hash / 200) % 100 - 50) / 10;
    
    r = std::max(20, std::min(255, r + rVar));
    g = std::max(20, std::min(255, g + gVar));
    b = std::max(20, std::min(255, b + bVar));
    
    return RGB(r, g, b);
}


static Color envFogColor(COLORREF col, float dist, Color skyColor) {
    return GdiToRaylibColor(applyFog(col, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
}

static Color getStyleColor(COLORREF originalColor, int seed, int style, bool isTrim, float dist, Color skyColor) {
    COLORREF c = originalColor;
    if (style == 0) { // Volcanic Ruins
        if (isTrim) {
            c = (seed % 3 == 0) ? RGB(220, 60, 20) : ((seed % 3 == 1) ? RGB(160, 40, 10) : RGB(255, 100, 30));
        } else {
            c = (seed % 3 == 0) ? RGB(28, 26, 28) : ((seed % 3 == 1) ? RGB(45, 35, 35) : RGB(32, 28, 30));
        }
    } else if (style == 1) { // Tsunami Apocalypse
        if (isTrim) {
            c = (seed % 3 == 0) ? RGB(180, 20, 30) : ((seed % 3 == 1) ? RGB(220, 180, 40) : RGB(90, 105, 125));
        } else {
            c = (seed % 3 == 0) ? RGB(45, 52, 64) : ((seed % 3 == 1) ? RGB(60, 68, 78) : RGB(52, 58, 68));
        }
    } else if (style == 2) { // Lava Megacity
        if (isTrim) {
            c = (seed % 3 == 0) ? RGB(0, 230, 255) : ((seed % 3 == 1) ? RGB(230, 0, 255) : RGB(255, 110, 0));
        } else {
            c = (seed % 3 == 0) ? RGB(40, 20, 65) : ((seed % 3 == 1) ? RGB(22, 24, 32) : RGB(50, 15, 60));
        }
    } else if (style == 3) { // Stormfall Wasteland
        if (isTrim) {
            c = (seed % 3 == 0) ? RGB(135, 75, 40) : ((seed % 3 == 1) ? RGB(100, 105, 110) : RGB(85, 70, 60));
        } else {
            c = (seed % 3 == 0) ? RGB(85, 88, 92) : ((seed % 3 == 1) ? RGB(95, 90, 85) : RGB(72, 75, 78));
        }
    } else if (style == STYLE_HERITAGE_INDIA) { // Heritage India
        if (isTrim) {
            // Marigold, saffron, peacock teal trims — vivid and festive
            c = (seed % 4 == 0) ? RGB(235, 168, 36)   // Marigold Yellow
              : (seed % 4 == 1) ? RGB(255, 153, 51)    // Deep Saffron
              : (seed % 4 == 2) ? RGB(0, 128, 128)     // Peacock Teal
                                : RGB(219, 112, 147);  // Lotus Pink
        } else {
            // Sandstone, terracotta, haveli ochre, temple cream walls
            c = (seed % 4 == 0) ? RGB(222, 184, 135)  // Sandstone Gold
              : (seed % 4 == 1) ? RGB(201, 100, 59)   // Terracotta Warm
              : (seed % 4 == 2) ? RGB(204, 153, 50)   // Haveli Ochre
                                : RGB(240, 235, 225); // Mughal White Marble
        }
    }
    return GdiToRaylibColor(applyFog(c, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
}

static void DrawLavaOcean(Color skyColor, float time, float dayFactor) {
    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    float y = -26.0f;
    rlPushMatrix();
    rlTranslatef(avgX, y, 0.0f);
    
    Color liquidCol;
    if (gActiveVisualStyle == 0 || gActiveVisualStyle == 2) {
        liquidCol = Color{255, 60, 10, 255};
    } else if (gActiveVisualStyle == 1) {
        liquidCol = Color{20, 28, 48, 255};
    } else if (gActiveVisualStyle == STYLE_HERITAGE_INDIA) {
        liquidCol = Color{180, 130, 80, 255}; // Warm dusty earth — Indian landscape ground plane
    } else {
        liquidCol = Color{35, 38, 42, 255};
    }
    
    float width = 600.0f;
    float depth = 120.0f;
    
    DrawCube(Vector3{0.0f, -2.0f, 0.0f}, width, 4.0f, depth, liquidCol);
    
    if (gActiveVisualStyle == 0 || gActiveVisualStyle == 2) {
        int ridgeCount = gResourcePack.connected ? 8 + (int)(gResourcePack.waterDetail * 4.0f) : 6;
        for (int i = -ridgeCount; i <= ridgeCount; ++i) {
            float offsetZ = i * 8.0f;
            float ridgeX = std::sin(time * 0.7f + offsetZ * 0.25f) * 12.0f;
            float pulse = std::sin(time * 2.5f + offsetZ * 0.4f) * 0.5f + 0.5f;
            Color glowCol = Color{255, (unsigned char)(100 + pulse * 110), 15, 255};
            DrawCube(Vector3{ridgeX, 0.05f, offsetZ}, width * 0.85f, 0.12f, 1.0f, glowCol);
        }
    } else if (gActiveVisualStyle == 1) {
        int waveCount = gResourcePack.connected ? 8 + (int)(gResourcePack.waterDetail * 4.0f) : 6;
        for (int i = -waveCount; i <= waveCount; ++i) {
            float offsetZ = i * 8.0f;
            float waveY = std::sin(time * 1.3f + offsetZ * 0.3f) * (0.35f + gResourcePack.waterDetail * 0.18f);
            Color wave = Color{40, (unsigned char)(58 + gResourcePack.reflectionStrength * 40.0f), 85, 255};
            DrawCube(Vector3{0.0f, waveY, offsetZ}, width, 0.15f, 1.5f, wave);
        }
    }
    rlPopMatrix();
}


// ============================================================================
// HERITAGE INDIA: Procedural Architectural Helper Functions
// ============================================================================

// Chatri: elevated dome pavilion placed on building rooftop corners
// Characteristic of Rajasthani forts and palaces
static void drawChatri(Vector3 pos, float size, Color col) {
    float pillarH = size * 1.2f;
    float pillarR = size * 0.08f;
    float capH    = size * 0.18f;
    Color darkCol = Color{ (unsigned char)(col.r * 0.7f), (unsigned char)(col.g * 0.7f), (unsigned char)(col.b * 0.7f), 255 };
    Color domeCol = Color{ (unsigned char)std::min(255, (int)(col.r * 1.1f)), (unsigned char)std::min(255, (int)(col.g * 0.95f)), (unsigned char)(col.b * 0.8f), 255 };
    // 4 corner pillars
    float offsets[4][2] = {{-size*0.38f,-size*0.38f},{size*0.38f,-size*0.38f},{-size*0.38f,size*0.38f},{size*0.38f,size*0.38f}};
    for (int i = 0; i < 4; i++) {
        DrawCylinder(Vector3{pos.x+offsets[i][0], pos.y, pos.z+offsets[i][1]}, pillarR, pillarR, pillarH, 6, darkCol);
    }
    // Flat canopy slab
    DrawCube(Vector3{pos.x, pos.y + pillarH + capH*0.5f, pos.z}, size*1.0f, capH, size*1.0f, col);
    // Onion dome on top
    DrawSphere(Vector3{pos.x, pos.y + pillarH + capH + size*0.3f, pos.z}, size * 0.38f, domeCol);
    // Finial kalasha (small sphere on tip)
    DrawSphere(Vector3{pos.x, pos.y + pillarH + capH + size*0.72f, pos.z}, size * 0.08f, Color{235, 168, 36, 255});
}

// Jharokha: overhanging enclosed balcony projected from building facades
// Iconic feature of Rajasthani havelis
static void drawJharokha(Vector3 pos, float w, float h, Color col) {
    Color archCol = Color{ (unsigned char)(col.r * 0.85f), (unsigned char)(col.g * 0.85f), (unsigned char)(col.b * 0.85f), 255 };
    // Main balcony box
    DrawCube(Vector3{pos.x, pos.y + h*0.5f, pos.z}, w, h, w*0.55f, col);
    // Scalloped arch keystone on each visible side (front + left + right)
    DrawSphere(Vector3{pos.x, pos.y + h*0.82f, pos.z - w*0.27f}, h*0.2f, archCol);
    // Bracket supports underneath
    DrawCube(Vector3{pos.x - w*0.4f, pos.y - h*0.05f, pos.z - w*0.12f}, w*0.1f, h*0.18f, w*0.25f, archCol);
    DrawCube(Vector3{pos.x + w*0.4f, pos.y - h*0.05f, pos.z - w*0.12f}, w*0.1f, h*0.18f, w*0.25f, archCol);
    // Parapet railing on top
    DrawCube(Vector3{pos.x, pos.y + h + 0.08f, pos.z}, w, 0.16f, w*0.55f, archCol);
}

// Mughal cusped arch: pointed arch doorway typical of Mughal architecture
// Built from stacked tapered cubes with a sphere-cap keystone
static void drawMughalArch(Vector3 pos, float w, float h, Color col) {
    Color keystoneCol = Color{235, 168, 36, 255}; // marigold gold keystone
    // Arch left/right jambs
    DrawCube(Vector3{pos.x - w*0.4f, pos.y + h*0.35f, pos.z}, w*0.15f, h*0.7f, 0.3f, col);
    DrawCube(Vector3{pos.x + w*0.4f, pos.y + h*0.35f, pos.z}, w*0.15f, h*0.7f, 0.3f, col);
    // Arch springer blocks stepping inward
    for (int i = 0; i < 4; i++) {
        float t = (i + 1) / 5.0f;
        float arcH = std::sqrt(1.0f - (1.0f - t) * (1.0f - t));
        DrawCube(Vector3{pos.x - w*(0.32f - t*0.28f), pos.y + h*(0.7f + arcH*0.22f), pos.z}, w*0.1f, h*0.08f, 0.28f, col);
        DrawCube(Vector3{pos.x + w*(0.32f - t*0.28f), pos.y + h*(0.7f + arcH*0.22f), pos.z}, w*0.1f, h*0.08f, 0.28f, col);
    }
    // Keystone sphere at crown
    DrawSphere(Vector3{pos.x, pos.y + h*0.96f, pos.z}, h*0.08f, keystoneCol);
}

// Shikhara: tiered tapering Hindu temple tower
// Stacked cylinders with decreasing radii + amalaka + kalasha finial
static void drawShikhara(Vector3 pos, float height, Color col) {
    int tiers = 7;
    float baseR = height * 0.18f;
    float tierH = height / tiers;
    Color tierCol = col;
    for (int i = 0; i < tiers; i++) {
        float t = (float)i / (tiers - 1);
        float r = baseR * (1.0f - t * 0.72f);
        float ty = pos.y + i * tierH;
        // Alternating light/dark bands
        if (i % 2 == 1) tierCol = Color{(unsigned char)(col.r*0.85f),(unsigned char)(col.g*0.85f),(unsigned char)(col.b*0.85f),255};
        else tierCol = col;
        DrawCylinder(Vector3{pos.x, ty, pos.z}, r, r * 0.88f, tierH, 8, tierCol);
    }
    // Amalaka (ribbed disc) at top
    DrawCylinder(Vector3{pos.x, pos.y + height, pos.z}, baseR * 0.28f, baseR * 0.22f, height * 0.05f, 8, Color{240,235,225,255});
    // Kalasha finial sphere
    DrawSphere(Vector3{pos.x, pos.y + height + height*0.06f, pos.z}, baseR * 0.14f, Color{235,168,36,255});
}

// Gopuram silhouette: South Indian temple gateway tower for distant skyline
// Stacked trapezoids with tier insets — purely decorative backdrop element
static void drawGopuramSilhouette(Vector3 pos, float w, float h, Color col) {
    int tiers = 6;
    float tierH = h / tiers;
    for (int i = 0; i < tiers; i++) {
        float t = (float)i / (tiers - 1);
        float tw = w * (1.0f - t * 0.55f);
        float td = tw * 0.45f;
        float ty = pos.y + i * tierH;
        Color tc = Color{(unsigned char)(col.r*(0.9f + t*0.1f)), (unsigned char)(col.g*(0.88f + t*0.12f)), (unsigned char)(col.b*(0.85f + t*0.15f)), 255};
        DrawCube(Vector3{pos.x, ty + tierH*0.5f, pos.z}, tw, tierH*0.92f, td, tc);
    }
    // Kalasha at crown
    DrawSphere(Vector3{pos.x, pos.y + h + h*0.03f, pos.z}, w * 0.06f, Color{235,168,36,255});
}

// Diya lamp: small oil lamp placed on ledges, parapets, windowsills
// Rendered as a flattened cone with a glowing orange flame sphere
static void drawDiyaLamp(Vector3 pos, float size, Color flameCol) {
    Color clayCol = Color{180, 100, 55, 255};
    // Clay bowl (flattened cone)
    DrawCylinder(Vector3{pos.x, pos.y, pos.z}, size*0.5f, size*0.22f, size*0.35f, 8, clayCol);
    // Flame glow
    DrawSphere(Vector3{pos.x, pos.y + size*0.45f, pos.z}, size * 0.22f, Fade(flameCol, 0.85f));
    DrawSphere(Vector3{pos.x, pos.y + size*0.55f, pos.z}, size * 0.12f, Color{255,255,180,200});
}

// Toran marigold garland: decorative string draped across two points
// Uses a catenary-inspired arc of small orange spheres
static void drawToranGarland(Vector3 start, Vector3 end, Color col) {
    int beads = 12;
    for (int i = 0; i <= beads; i++) {
        float t = (float)i / beads;
        float x = start.x + (end.x - start.x) * t;
        float z = start.z + (end.z - start.z) * t;
        float sag = std::sin(t * PI) * 1.2f;  // catenary sag
        float y = start.y + (end.y - start.y) * t - sag;
        DrawSphere(Vector3{x, y, z}, 0.12f, col);
    }
}

// Rangoli pattern: flat decorative mandala on rooftop surfaces
static void drawRangoliPattern(Vector3 pos, float radius) {
    Color saffron = Color{255, 153, 51, 200};
    Color white   = Color{240, 240, 230, 200};
    Color teal    = Color{0, 128, 128, 200};
    Color pink    = Color{219, 112, 147, 200};
    // Concentric rings (flat discs via DrawCircle3D)
    DrawCircle3D(pos, radius * 1.0f, Vector3{1,0,0}, 90.0f, saffron);
    DrawCircle3D(pos, radius * 0.78f, Vector3{1,0,0}, 90.0f, white);
    DrawCircle3D(pos, radius * 0.56f, Vector3{1,0,0}, 90.0f, teal);
    DrawCircle3D(pos, radius * 0.34f, Vector3{1,0,0}, 90.0f, pink);
    // Petal dots at 8 cardinal directions
    for (int i = 0; i < 8; i++) {
        float angle = i * (PI / 4.0f);
        float px = pos.x + std::cos(angle) * radius * 0.88f;
        float pz = pos.z + std::sin(angle) * radius * 0.88f;
        DrawSphere(Vector3{px, pos.y, pz}, radius * 0.08f, saffron);
    }
}

static void DrawBackgroundScenery(Color skyColor, float time) {
    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    
    if (gActiveVisualStyle == 0 || gActiveVisualStyle == 2) {
        float farZ = 220.0f;
        rlPushMatrix();
        rlTranslatef(avgX, -10.0f, farZ);
        for (int i = -2; i <= 2; ++i) {
            if (i == 0) continue;
            float mx = i * 110.0f;
            float my = 50.0f + std::abs(i) * 15.0f;
            Color mountainCol = GdiToRaylibColor(applyFog(RGB(35, 22, 18), 300.0f, RGB(skyColor.r, skyColor.g, skyColor.b)));
            DrawCylinderEx(Vector3{mx, -20.0f, 0.0f}, Vector3{mx, my, 0.0f}, 55.0f, 5.0f, 6, mountainCol);
            
            float flare = std::sin(time * 2.5f + i) * 0.5f + 0.5f;
            Color lavaTip = Color{255, (unsigned char)(70 + flare * 130), 10, 255};
            DrawSphere(Vector3{mx, my, 0.0f}, 7.0f, lavaTip);
            
            if (i % 2 == 0) {
                float spoutY = my + std::fmod(time * 12.0f, 20.0f);
                float driftX = std::sin(time * 0.6f) * 4.0f;
                DrawSphere(Vector3{mx + driftX, spoutY, 0.0f}, 2.0f, Fade(lavaTip, 0.75f));
            }
        }
        rlPopMatrix();
    } else if (gActiveVisualStyle == 1) {
        float farZ = 180.0f;
        float waveHeight = 30.0f + std::sin(time * 0.35f) * 6.0f;
        rlPushMatrix();
        rlTranslatef(avgX, -15.0f, farZ);
        Color waveCol = GdiToRaylibColor(applyFog(RGB(15, 28, 48), 280.0f, RGB(skyColor.r, skyColor.g, skyColor.b)));
        Color foamCol = Color{200, 225, 245, 255};
        for (int i = -3; i <= 3; ++i) {
            float wx = i * 100.0f;
            float offsetVal = std::sin(time * 1.1f + i) * 2.5f;
            DrawCylinderEx(Vector3{wx, -10.0f, 0.0f}, Vector3{wx + 12.0f, waveHeight + offsetVal, -8.0f}, 50.0f, 38.0f, 5, waveCol);
            DrawSphere(Vector3{wx + 12.0f, waveHeight + offsetVal, -8.0f}, 40.0f, Fade(foamCol, 0.35f));
        }
        rlPopMatrix();
    }
}

// ---------------------------------------------------------------------------
// DrawShadow — elongated ambient contact shadow (visual only)
// ---------------------------------------------------------------------------
static void drawEnvContactShadow(Vector3 pos, float radius, float sunX, float sunY, float dayFactor) {
    if (dayFactor < 0.12f) return;
    float stretch = clampf(1.8f / (std::fabs(sunY) + 0.15f), 1.0f, 6.0f);
    float ang = atan2f(0.3f, -sunX) * RAD2DEG;
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y + 0.02f, pos.z);
    rlRotatef(ang, 0, 1, 0);
    rlScalef(stretch, 1.0f, 1.0f);
    DrawCircle3D(Vector3{radius * 0.5f, 0, 0}, radius, Vector3{1, 0, 0}, 90.0f, Fade(Color{8, 12, 20, 255}, 0.42f * dayFactor));
    rlPopMatrix();
}

// ---------------------------------------------------------------------------
// DrawBuildingWindows — daytime + night window grids on facades
// ---------------------------------------------------------------------------
static void drawBuildingWindows(const Building& b, float minX, float maxX, float minZ, float maxZ, float minY, float maxY,
                                float dist, float dayFactor, Color skyColor) {
    if (!gEnvVisuals.enabled) return;
    if (dist > (gResourcePack.connected ? 260.0f : 220.0f)) return;
    int rows = (int)((maxY - minY) / 2.4f);
    int cols = (int)((maxX - minX) / 2.8f);
    if (rows < 3 || cols < 2) return;

    float dayWin = clampf(dayFactor, 0.15f, 1.0f);
    float nightWin = clampf(1.0f - dayFactor, 0.0f, 1.0f);
    const bool animateAmbientWindows = worldSimulationEnabled() && gWorldSimulation.initialized &&
                                       nightWin > 0.4f;
    const unsigned int ambientWindowCycle = animateAmbientWindows ? worldSimulationWindowCycle() : 0u;
    rlCheckRenderBatchLimit((rows - 1) * cols * 16);
    rlBegin(RL_QUADS);
    for (int i = 1; i < rows; ++i) {
        float winY = maxY - i * 2.4f;
        if (winY < minY + 1.5f) break;
        for (int j = 0; j < cols; ++j) {
            int h = envHashInt(b.x, b.z, winY, j);
            float winX = minX + (j + 0.5f) * ((maxX - minX) / cols);
            const bool ambientWindow = animateAmbientWindows && (h % 13 == 0);
            bool lit = (h % 5 != 0) || nightWin > 0.4f;
            if (ambientWindow) {
                lit = skyline::world_simulation::AmbientWindowIsLit(h, ambientWindowCycle);
            }
            if (!lit && dayWin < 0.5f) continue;

            Color winCol;
            if (ambientWindow && lit) {
                winCol = Color{255, 205, 145, (unsigned char)(105 + nightWin * 130)};
            } else if (b.textureType == 3) {
                winCol = envPaletteGlassBlue(0.3f + (float)(h % 10) * 0.05f);
                winCol.a = (unsigned char)(140 + dayWin * 80);
            } else if (h % 7 == 0) {
                winCol = envPaletteNeonPurple(); winCol.a = (unsigned char)(60 + nightWin * 160);
            } else if (h % 11 == 0) {
                winCol = Color{255, 230, 150, 255}; winCol.a = (unsigned char)(50 + nightWin * 180);
            } else {
                winCol = Color{170, 210, 240, 255}; winCol.a = (unsigned char)(90 + dayWin * 100 + nightWin * 60);
            }
            float hw = 0.55f, hh = 0.42f;
            int face = h % 4;
            rlColor4ub(winCol.r, winCol.g, winCol.b, winCol.a);
            if (face == 0) {
                float z = maxZ + 0.03f;
                rlVertex3f(winX - hw, winY - hh, z); rlVertex3f(winX + hw, winY - hh, z);
                rlVertex3f(winX + hw, winY + hh, z); rlVertex3f(winX - hw, winY + hh, z);
            } else if (face == 1) {
                float z = minZ - 0.03f;
                rlVertex3f(winX + hw, winY - hh, z); rlVertex3f(winX - hw, winY - hh, z);
                rlVertex3f(winX - hw, winY + hh, z); rlVertex3f(winX + hw, winY + hh, z);
            } else if (face == 2) {
                float x = maxX + 0.03f;
                rlVertex3f(x, winY - hh, minZ + (j + 0.5f) * 0.8f - hw);
                rlVertex3f(x, winY - hh, minZ + (j + 0.5f) * 0.8f + hw);
                rlVertex3f(x, winY + hh, minZ + (j + 0.5f) * 0.8f + hw);
                rlVertex3f(x, winY + hh, minZ + (j + 0.5f) * 0.8f - hw);
            } else {
                float x = minX - 0.03f;
                float wz = minZ + (j + 0.5f) * 0.8f;
                rlVertex3f(x, winY - hh, wz + hw); rlVertex3f(x, winY - hh, wz - hw);
                rlVertex3f(x, winY + hh, wz - hw); rlVertex3f(x, winY + hh, wz + hw);
            }
        }
    }
    rlEnd();
}

// ---------------------------------------------------------------------------
// DrawBuilding — facade glass bands, metallic trim, fake reflections
// ---------------------------------------------------------------------------
static void drawBuildingFacadeDetails(const Building& b, float minX, float maxX, float minZ, float maxZ,
                                       float minY, float maxY, float dist, float dayFactor, Color skyColor) {
    if (!gEnvVisuals.enabled || dist > (gResourcePack.connected ? (260.0f / gResourcePack.lodBias) : 190.0f)) return;
    int seed = envHashInt(b.x, b.z, b.top, 0);
    float t = (float)(seed % 100) / 100.0f;
    Vector3 center = {(minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f};
    float h = maxY - minY;

    // Material-specific facade construction.  The detail is attached to the
    // facade and uses plausible spacing, rather than adding arbitrary bright
    // bands to every building.
    if (b.textureType == 3) {
        Color glass = Fade(envPaletteGlassBlue(t), 0.38f + dayFactor * 0.16f + envWetness() * 0.08f);
        DrawCube(Vector3{center.x, minY + h * 0.60f, maxZ + 0.035f}, (maxX - minX) * 0.95f, h * 0.72f, 0.055f, glass);
        Color mullion = Fade(envPaletteSteel(0.20f), 0.78f);
        float bay = 2.7f + (seed % 3) * 0.25f;
        for (float x = minX + bay; x < maxX - 0.4f; x += bay) {
            DrawCube(Vector3{x, minY + h * 0.60f, maxZ + 0.07f}, 0.075f, h * 0.70f, 0.04f, mullion);
        }
        Color refl = Fade(Color{skyColor.r, skyColor.g, skyColor.b, 255}, 0.07f + dayFactor * 0.12f + envWetness() * 0.09f);
        DrawCube(Vector3{center.x - (maxX - minX) * 0.12f, minY + h * 0.73f, maxZ + 0.075f}, (maxX - minX) * 0.36f, h * 0.055f, 0.025f, refl);
    } else if (b.textureType == 2 || b.textureType == 4) {
        Color conc = Fade(envPaletteConcrete(t), 0.32f);
        DrawCube(Vector3{center.x, minY + h * 0.22f, maxZ + 0.025f}, (maxX - minX) * 0.96f, h * 0.06f, 0.035f, conc);
        // Rain streaks begin below joints and parapets, which keeps weathering
        // directional and subtle instead of distributing dirt uniformly.
        Color stain = Fade(Color{48, 50, 47, 255}, 0.16f + envWetness() * 0.16f);
        for (int i = 0; i < 3; ++i) {
            float sx = minX + (maxX - minX) * (0.20f + i * 0.28f);
            float startY = maxY - h * (0.12f + (i % 2) * 0.08f);
            DrawLine3D(Vector3{sx, startY, maxZ + 0.05f}, Vector3{sx + 0.12f, startY - h * (0.13f + (seed % 5) * 0.01f), maxZ + 0.05f}, stain);
        }
    } else {
        // Painted metal cladding has regularly spaced seams and restrained edge wear.
        Color steel = Fade(envPaletteSteel(t), 0.70f);
        for (float tx = minX + 1.8f; tx < maxX - 0.6f; tx += 3.6f) {
            DrawCube(Vector3{tx, center.y, maxZ + 0.04f}, 0.055f, h * 0.91f, 0.04f, steel);
        }
    }

    // Side-face ambient occlusion (darker side faces — visual depth)
    Color aoSide = Fade(Color{20, 28, 42, 255}, 0.22f + gResourcePack.ambientOcclusion * 0.25f);
    DrawCube(Vector3{minX - 0.02f, center.y, center.z}, 0.04f, h * 0.98f, (maxZ - minZ) * 0.98f, aoSide);
}

// ---------------------------------------------------------------------------
// Rooftop decor: helipad, garden, neon billboard, water tank, HVAC extras
// ---------------------------------------------------------------------------
static void drawBuildingRooftopDecor(const Building& b, float minX, float maxX, float minZ, float maxZ,
                                      float maxY, float dist, float dayFactor, float beatIntensity) {
    if (!gEnvVisuals.enabled || dist > (gResourcePack.connected ? (320.0f / gResourcePack.lodBias) : 180.0f)) return;
    int seed = envHashInt(b.x, b.z, maxY, 7);

    // Helipad markings
    if (b.width > 22.0f && seed % 5 == 0) {
        float hx = b.x + b.width * 0.15f;
        float hz = b.z;
        DrawCircle3D(Vector3{hx, maxY + 0.06f, hz}, 3.5f, Vector3{1, 0, 0}, 90.0f, Fade(envPaletteWarningYellow(), 0.55f));
        DrawCircle3D(Vector3{hx, maxY + 0.07f, hz}, 1.2f, Vector3{1, 0, 0}, 90.0f, Fade(envPaletteEmergencyRed(), 0.45f));
        DrawLine3D(Vector3{hx - 3.0f, maxY + 0.08f, hz}, Vector3{hx + 3.0f, maxY + 0.08f, hz}, envPaletteWarningYellow());
        DrawLine3D(Vector3{hx, maxY + 0.08f, hz - 3.0f}, Vector3{hx, maxY + 0.08f, hz + 3.0f}, envPaletteWarningYellow());
    }

    // Rooftop garden planters
    if (seed % 3 == 1) {
        float gx = minX + 3.0f;
        float gz = maxZ - 2.0f;
        DrawCube(Vector3{gx, maxY + 0.25f, gz}, 2.5f, 0.5f, 1.8f, envPaletteWarmBeige(0.2f));
        DrawCube(Vector3{gx, maxY + 0.65f, gz}, 2.3f, 0.5f, 1.6f, envPaletteRooftopGreen());
        DrawSphere(Vector3{gx + 0.5f, maxY + 1.0f, gz}, 0.35f, Color{40, 120, 50, 255});
        DrawSphere(Vector3{gx - 0.4f, maxY + 0.95f, gz + 0.3f}, 0.28f, Color{50, 140, 60, 255});
    }

    // Neon billboard
    if (seed % 4 == 2) {
        float bx = maxX - 2.0f;
        float pulse = sinf(gGame.time * 3.0f + b.x) * 0.5f + 0.5f;
        Color neon = (seed % 2 == 0) ? envPaletteNeonBlue() : envPaletteNeonPurple();
        neon.a = (unsigned char)(160 + pulse * 95 + beatIntensity * 40);
        DrawCube(Vector3{bx, maxY + 2.5f, maxZ + 0.3f}, 4.0f, 3.0f, 0.15f, Fade(neon, 0.7f));
        DrawCube(Vector3{bx, maxY + 1.0f, maxZ + 0.2f}, 0.3f, 2.0f, 0.3f, DARKGRAY);
        // Neon glow halo
        float night = clampf(1.0f - dayFactor, 0.0f, 1.0f);
        DrawCircle3D(Vector3{bx, maxY + 2.5f, maxZ + 0.5f}, 2.5f, Vector3{1, 0, 0}, 90.0f, Fade(neon, 0.15f * night * pulse));
    }

    // Extra water tank + antenna cluster
    if (seed % 6 == 3) {
        float wx = minX + b.width * 0.7f;
        float wz = minZ + b.depth * 0.3f;
        DrawCylinder(Vector3{wx, maxY + 1.2f, wz}, 0.9f, 0.9f, 2.2f, 10, envPaletteSteel(0.3f));
        DrawSphere(Vector3{wx, maxY + 2.4f, wz}, 0.85f, Fade(envPaletteSteel(0.5f), 0.9f));
        DrawCylinderEx(Vector3{wx, maxY + 2.8f, wz}, Vector3{wx, maxY + 5.5f, wz}, 0.04f, 0.02f, 4, LIGHTGRAY);
    }
}

// ---------------------------------------------------------------------------
// DrawBuildingVisualExtensions — called at END of drawBuilding3D (additive)
// ---------------------------------------------------------------------------
static void drawBuildingVisualExtensions(const Building& b, bool isBackdrop, Color skyColor,
                                          float dayFactor, float beatIntensity, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) return;
    float minX = b.x - b.width * 0.5f, maxX = b.x + b.width * 0.5f;
    float minZ = b.z - b.depth * 0.5f, maxZ = b.z + b.depth * 0.5f;
    float minY = isBackdrop ? -35.0f : -28.0f;
    float maxY = b.top;
    Vector3 center = {(minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f};
    float dist = Vector3Distance(toRaylib(gCamPos), center);

    drawBuildingWindows(b, minX, maxX, minZ, maxZ, minY, maxY, dist, dayFactor, skyColor);
    drawBuildingFacadeDetails(b, minX, maxX, minZ, maxZ, minY, maxY, dist, dayFactor, skyColor);
    if (!isBackdrop) {
        drawBuildingRooftopDecor(b, minX, maxX, minZ, maxZ, maxY, dist, dayFactor, beatIntensity);
        drawEnvContactShadow(Vector3{b.x, maxY, b.z}, (b.width + b.depth) * 0.22f, sunX, sunY, dayFactor);
    }
}

// ---------------------------------------------------------------------------
// DrawPlatformSurface — concrete pavement on rooftop play surfaces
// ---------------------------------------------------------------------------
static void drawPlatformSurface(const Building& b, Color skyColor, float dayFactor, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) return;
    float minX = b.x - b.width * 0.5f + 0.8f;
    float maxX = b.x + b.width * 0.5f - 0.8f;
    float minZ = b.z - b.depth * 0.5f + 0.8f;
    float maxZ = b.z + b.depth * 0.5f - 0.8f;
    float y = b.top;
    float dist = Vector3Distance(toRaylib(gCamPos), Vector3{b.x, y, b.z});
    if (dist > (gResourcePack.connected ? (280.0f / gResourcePack.lodBias) : 210.0f)) return;

    int seed = envHashInt(b.x, b.z, y, 3);
    Color concrete = Fade(envPaletteConcrete((float)(seed % 50) / 50.0f), 0.82f);
    Color asphalt = Color{55, 58, 62, 255};

    // Main pavement slab (slightly above roof — visual only, no collision change)
    bool useRooftopAlbedo = gResourcePack.rooftopDetailEnabled && gRooftopAlbedoTextureLoaded;
    if (useRooftopAlbedo && gBuildingTextureTypeLoc >= 0) {
        int roofMaterialType = 5;
        SetShaderValue(gCelShader, gBuildingTextureTypeLoc, &roofMaterialType, SHADER_UNIFORM_INT);
    }
    DrawCube(Vector3{b.x, y + 0.09f, b.z}, (maxX - minX), 0.08f, (maxZ - minZ), concrete);
    if (useRooftopAlbedo && gBuildingTextureTypeLoc >= 0) {
        SetShaderValue(gCelShader, gBuildingTextureTypeLoc, &b.textureType, SHADER_UNIFORM_INT);
    }

    // Edge bevel / curb
    Color curb = Fade(envPaletteSteel(0.2f), 0.9f);
    DrawCube(Vector3{b.x, y + 0.08f, minZ}, (maxX - minX), 0.12f, 0.25f, curb);
    DrawCube(Vector3{b.x, y + 0.08f, maxZ}, (maxX - minX), 0.12f, 0.25f, curb);

    // Safety yellow edge paint
    Color safety = envPaletteWarningYellow();
    DrawLine3D(Vector3{minX, y + 0.10f, minZ + 0.15f}, Vector3{maxX, y + 0.10f, minZ + 0.15f}, safety);
    DrawLine3D(Vector3{minX, y + 0.10f, maxZ - 0.15f}, Vector3{maxX, y + 0.10f, maxZ - 0.15f}, safety);

    // Warning diagonal stripes near edges (construction zones)
    if (seed % 7 == 0) {
        for (float sx = minX + 2.0f; sx < minX + 8.0f; sx += 1.2f) {
            float stripeZ = minZ + 1.5f + (sx - minX) * 0.3f;
            DrawLine3D(Vector3{sx, y + 0.11f, stripeZ}, Vector3{sx + 0.8f, y + 0.11f, stripeZ + 0.8f}, envPaletteConstructionOrange());
        }
    }

    // Surface wear cracks (procedural lines)
    if (seed % 4 == 1) {
        DrawLine3D(Vector3{minX + 3.0f, y + 0.11f, b.z}, Vector3{maxX - 2.0f, y + 0.11f, b.z + 1.5f}, Fade(BLACK, 0.25f));
        DrawLine3D(Vector3{b.x - 2.0f, y + 0.11f, minZ + 4.0f}, Vector3{b.x + 1.0f, y + 0.11f, maxZ - 3.0f}, Fade(BLACK, 0.2f));
    }

    // Dirt variation patches
    DrawCircle3D(Vector3{minX + 4.0f, y + 0.09f, b.z}, 1.8f, Vector3{1, 0, 0}, 90.0f, Fade(asphalt, 0.18f));
    DrawCircle3D(Vector3{maxX - 5.0f, y + 0.09f, b.z - 2.0f}, 1.2f, Vector3{1, 0, 0}, 90.0f, Fade(asphalt, 0.14f));

    // Side safety rails on wide roofs
    if (b.width > 18.0f) {
        Color railCol = Fade(envPaletteSteel(0.4f), 0.95f);
        DrawCylinderEx(Vector3{minX, y + 0.5f, minZ + 0.4f}, Vector3{maxX, y + 0.5f, minZ + 0.4f}, 0.04f, 0.04f, 4, railCol);
        for (float rx = minX + 3.0f; rx < maxX; rx += 6.0f) {
            DrawCylinderEx(Vector3{rx, y + 0.1f, minZ + 0.4f}, Vector3{rx, y + 0.5f, minZ + 0.4f}, 0.03f, 0.03f, 4, railCol);
        }
    }

    drawEnvContactShadow(Vector3{b.x, y, b.z}, (maxX - minX) * 0.35f, sunX, sunY, dayFactor);
    (void)skyColor;
}

// ---------------------------------------------------------------------------
// DrawObstacleModel — believable parkour obstacle overlays (hitbox unchanged)
// ---------------------------------------------------------------------------
static void drawObstacleModelVisuals(const Obstacle& obs, Color skyColor, float dayFactor, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) return;
    float minX = obs.x - obs.width * 0.5f, maxX = obs.x + obs.width * 0.5f;
    float minZ = obs.z - obs.depth * 0.5f, maxZ = obs.z + obs.depth * 0.5f;
    float minY = obs.bottom, maxY = obs.top;
    Vector3 center = {(minX + maxX) * 0.5f, (minY + maxY) * 0.5f, (minZ + maxZ) * 0.5f};
    float dist = Vector3Distance(toRaylib(gCamPos), center);
    if (dist > (gResourcePack.connected ? 350.0f : 200.0f)) return;

    int seed = envHashInt(obs.x, obs.z, maxY, 11);
    Color fogCol = envFogColor(obs.color, dist, skyColor);

    // Kind-specific visual overlays (geometry inside existing AABB)
    if (obs.kind == "vent" || obs.kind == "duct") {
        Color metal = Fade(envPaletteSteel((float)(seed % 20) / 20.0f), 0.9f);
        for (int i = 0; i < 4; ++i) {
            float sy = minY + (i + 1) * (maxY - minY) / 5.0f;
            DrawCube(Vector3{center.x, sy, minZ - 0.06f}, (maxX - minX) * 0.9f, 0.08f, 0.12f, metal);
        }
        DrawSphere(Vector3{maxX - 0.2f, maxY - 0.1f, center.z}, 0.15f, Fade(metal, 0.7f));
    } else if (obs.kind == "wall" || obs.kind == "rail") {
        Color concrete = Fade(envPaletteConcrete(0.3f), 0.85f);
        DrawCube(Vector3{center.x, center.y, maxZ + 0.04f}, (maxX - minX) * 0.95f, (maxY - minY) * 0.9f, 0.06f, concrete);
        // Warning stripe decal
        DrawLine3D(Vector3{minX, maxY - 0.15f, maxZ + 0.08f}, Vector3{maxX, minY + 0.15f, maxZ + 0.08f}, envPaletteWarningYellow());
    } else if (obs.kind == "billboard") {
        Color frame = Fade(envPaletteSteel(0.5f), 0.9f);
        DrawCube(Vector3{center.x, center.y - (maxY - minY) * 0.3f, maxZ + 0.08f}, 0.25f, (maxY - minY) * 0.7f, 0.2f, frame);
        Color ad = (seed % 2 == 0) ? envPaletteNeonBlue() : envPaletteConstructionOrange();
        DrawCube(Vector3{center.x, center.y + (maxY - minY) * 0.1f, maxZ + 0.1f}, (maxX - minX) * 0.8f, (maxY - minY) * 0.6f, 0.05f, Fade(ad, 0.75f));
    } else if (obs.kind == "tower" || obs.kind == "needle_spire" || obs.kind == "cyber_tower") {
        Color steel = Fade(envPaletteSteel(0.6f), 0.95f);
        DrawCylinderEx(Vector3{center.x, minY, center.z}, Vector3{center.x, maxY, center.z}, (maxX - minX) * 0.35f, (maxX - minX) * 0.2f, 8, steel);
        DrawLine3D(Vector3{minX, maxY, minZ}, Vector3{maxX, maxY, maxZ}, Fade(envPaletteNeonBlue(), 0.6f));
    } else if (obs.kind == "jump_pad") {
        DrawCircle3D(Vector3{obs.x, maxY + 0.05f, obs.z}, (maxX - minX) * 0.4f, Vector3{1, 0, 0}, 90.0f, Fade(envPaletteNeonBlue(), 0.45f));
        DrawCircle3D(Vector3{obs.x, maxY + 0.06f, obs.z}, (maxX - minX) * 0.25f, Vector3{1, 0, 0}, 90.0f, Fade(WHITE, 0.3f));
    } else if (obs.kind == "solar") {
        Color panel = Color{30, 50, 80, 255};
        DrawCube(Vector3{center.x, maxY - 0.05f, center.z}, (maxX - minX) * 0.9f, 0.06f, (maxZ - minZ) * 0.9f, panel);
        DrawLine3D(Vector3{minX, maxY, minZ}, Vector3{maxX, maxY, maxZ}, Fade(WHITE, 0.2f * dayFactor));
    } else {
        // Generic: concrete barrier with rust + paint scratches
        Color barrier = Fade(envPaletteConcrete((float)(seed % 30) / 30.0f), 0.88f);
        DrawCube(Vector3{center.x, center.y, maxZ + 0.03f}, (maxX - minX) * 0.92f, (maxY - minY) * 0.85f, 0.05f, barrier);
        if (seed % 3 == 0) {
            DrawLine3D(Vector3{minX, center.y, maxZ + 0.06f}, Vector3{maxX, center.y + 0.2f, maxZ + 0.06f}, Fade(envPaletteEmergencyRed(), 0.5f));
        }
    }

    // Rust edge highlight on top corners
    Color rust = Color{140, 80, 45, 255};
    DrawSphere(Vector3{minX + 0.1f, maxY, minZ + 0.1f}, 0.08f, Fade(rust, 0.55f));
    DrawSphere(Vector3{maxX - 0.1f, maxY, maxZ - 0.1f}, 0.06f, Fade(rust, 0.4f));

    // Metallic edge highlight strip
    DrawLine3D(Vector3{minX, maxY + 0.02f, minZ}, Vector3{maxX, maxY + 0.02f, minZ}, Fade(envPaletteSteel(0.7f), 0.8f));

    drawEnvContactShadow(Vector3{obs.x, obs.bottom, obs.z}, (obs.width + obs.depth) * 0.2f, sunX, sunY, dayFactor);
    (void)fogCol;
}

// ---------------------------------------------------------------------------
// Moving platform surface visuals
// ---------------------------------------------------------------------------
static void drawMovingPlatformSurfaceVisuals(const MovingPlatform& p, Color skyColor, float dayFactor, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) return;
    float y = p.top;
    float dist = Vector3Distance(toRaylib(gCamPos), Vector3{p.x, y, p.z});
    if (dist > (gResourcePack.connected ? 350.0f : 200.0f)) return;

    Color surface = p.isCyber ? Fade(envPaletteNeonBlue(), 0.5f) : Fade(envPaletteConcrete(0.4f), 0.85f);
    DrawCube(Vector3{p.x, y + 0.09f, p.z}, p.width * 0.92f, 0.08f, p.depth * 0.92f, surface);

    // Edge bevel
    DrawCube(Vector3{p.x, y + 0.09f, p.z - p.depth * 0.5f + 0.15f}, p.width * 0.94f, 0.14f, 0.22f, Fade(envPaletteSteel(0.3f), 0.9f));

    // Cyber glow trim
    if (p.isCyber) {
        float pulse = sinf(gGame.time * 4.0f + p.x) * 0.5f + 0.5f;
        DrawLine3D(Vector3{p.x - p.width * 0.45f, y + 0.12f, p.z}, Vector3{p.x + p.width * 0.45f, y + 0.12f, p.z},
                   Fade(envPaletteNeonPurple(), 0.5f + pulse * 0.4f));
    } else {
        DrawLine3D(Vector3{p.x - p.width * 0.45f, y + 0.12f, p.z - p.depth * 0.45f},
                   Vector3{p.x + p.width * 0.45f, y + 0.12f, p.z - p.depth * 0.45f}, envPaletteWarningYellow());
    }

    drawEnvContactShadow(Vector3{p.x, y, p.z}, (p.width + p.depth) * 0.22f, sunX, sunY, dayFactor);
    (void)skyColor;
}

// ---------------------------------------------------------------------------
// DrawCloud3D — atmospheric clouds (data already spawned, never had draw fn)
// ---------------------------------------------------------------------------
static void drawCloud3D(const Cloud& c, Color skyColor, float dayFactor) {
    if (!gEnvVisuals.enabled) return;
    Vector3 pos = toRaylib(c.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    if (dist > 800.0f) return;
    Color cloudCol = Fade(Color{255, 255, 255, 255}, 0.55f + dayFactor * 0.3f);
    cloudCol = GdiToRaylibColor(applyFog(RGB(cloudCol.r, cloudCol.g, cloudCol.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    float w = c.width, h = c.height;
    if (gResourcePack.qualityPreset == "low") {
        DrawSphere(pos, w * 0.36f, cloudCol);
        return;
    }
    if (dist > 500.0f) {
        DrawSphere(pos, w * 0.36f, cloudCol);
        return;
    }
    if (dist > 260.0f) {
        DrawSphere(pos, w * 0.35f, cloudCol);
        DrawSphere(Vector3{pos.x + w * 0.18f, pos.y + h * 0.08f, pos.z}, w * 0.23f, Fade(cloudCol, 0.82f));
        return;
    }
    DrawSphere(Vector3{pos.x, pos.y, pos.z}, w * 0.35f, cloudCol);
    DrawSphere(Vector3{pos.x + w * 0.25f, pos.y + h * 0.1f, pos.z}, w * 0.28f, Fade(cloudCol, 0.85f));
    DrawSphere(Vector3{pos.x - w * 0.2f, pos.y - h * 0.05f, pos.z + w * 0.1f}, w * 0.22f, Fade(cloudCol, 0.75f));
    DrawSphere(Vector3{pos.x + w * 0.1f, pos.y - h * 0.08f, pos.z - w * 0.15f}, w * 0.2f, Fade(cloudCol, 0.7f));
}

static void drawGroundFloraPatch(const Vector3& center, float radius, Color foliage, Color rock, float intensity) {
    if (!gEnvVisuals.enabled) return;
    Color grass = Fade(foliage, 0.18f + 0.05f * intensity);
    DrawCircle3D(Vector3{center.x, center.y + 0.01f, center.z}, radius * 1.1f, Vector3{1, 0, 0}, 90.0f, grass);
    DrawSphere(Vector3{center.x + radius * 0.35f, center.y + 0.05f, center.z - radius * 0.18f}, radius * 0.18f, Fade(rock, 0.85f));
    DrawSphere(Vector3{center.x - radius * 0.28f, center.y + 0.04f, center.z + radius * 0.22f}, radius * 0.15f, Fade(rock, 0.95f));
    DrawSphere(Vector3{center.x, center.y + 0.06f, center.z + radius * 0.32f}, radius * 0.12f, Fade(envPaletteConcrete(0.18f), 0.7f));
}

static void drawEnhancedPuddleVisuals(const Puddle& p, Color skyColor, float dayFactor, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) return;
    Vector3 pos = toRaylib(p.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    if (dist > (gResourcePack.connected ? 350.0f : 220.0f)) return;

    float wetness = envWetness();
    Color puddleBase = GdiToRaylibColor(applyFog(rgb(38, 46, 50), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color skyReflect = Fade(Color{skyColor.r, skyColor.g, skyColor.b, 255}, 0.16f + wetness * 0.34f + dayFactor * 0.08f);
    // Puddles are shallow, irregular collections of rainwater, not blue pools.
    DrawCircle3D(pos, p.radius, Vector3{1, 0, 0}, 90.0f, Fade(puddleBase, 0.78f));
    DrawCircle3D(Vector3{pos.x + p.radius * 0.12f, pos.y + 0.008f, pos.z - p.radius * 0.08f}, p.radius * 0.73f, Vector3{1, 0, 0}, 90.0f, skyReflect);
    DrawCircle3D(Vector3{pos.x - p.radius * 0.22f, pos.y + 0.010f, pos.z + p.radius * 0.12f}, p.radius * 0.38f, Vector3{1, 0, 0}, 90.0f, Fade(Color{18, 20, 20, 255}, 0.26f));

    if (wetness > 0.25f) {
        float ripple = fmodf(gGame.time * 1.35f + pos.x * 0.17f, 1.0f);
        DrawCircle3D(Vector3{pos.x + p.radius * 0.18f, pos.y + 0.014f, pos.z}, p.radius * (0.18f + ripple * 0.52f), Vector3{1, 0, 0}, 90.0f, Fade(WHITE, (1.0f - ripple) * 0.10f));
    }

    if (dayFactor > 0.15f) {
        float glowX = p.radius * (0.35f + sunX * 0.12f);
        float glowZ = p.radius * (0.18f + sunY * 0.08f);
        DrawLine3D(Vector3{pos.x - glowX, pos.y + 0.015f, pos.z - glowZ}, Vector3{pos.x + glowX, pos.y + 0.015f, pos.z + glowZ}, Fade(WHITE, 0.08f + wetness * 0.16f));
    }
}

// ---------------------------------------------------------------------------
// DrawDecorations — street lights, cranes, bushes, utility poles
// ---------------------------------------------------------------------------
static void drawCityDecoration3D(const CityDecoration& d, Color skyColor, float dayFactor) {
    if (!gEnvVisuals.enabled) return;
    Vector3 pos = toRaylib(d.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    if (dist > (gResourcePack.connected ? 300.0f : 220.0f)) return;
    float s = d.scale;
    Color fogged = GdiToRaylibColor(applyFog(rgb(100, 105, 115), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    switch (d.type) {
        case 0: { // Street light
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 5.0f * s, pos.z}, 0.1f * s, 0.07f * s, 6, DARKGRAY);
            DrawSphere(Vector3{pos.x, pos.y + 5.0f * s, pos.z}, 0.3f * s, Color{255, 240, 180, 255});
            DrawLine3D(Vector3{pos.x, pos.y + 4.8f * s, pos.z}, Vector3{pos.x + 0.6f * s, pos.y + 4.8f * s, pos.z - 0.6f * s}, DARKGRAY);
            float night = clampf(1.0f - dayFactor, 0.0f, 1.0f);
            DrawCircle3D(Vector3{pos.x, pos.y + 0.05f, pos.z}, 4.0f * s, Vector3{1, 0, 0}, 90.0f, Fade(Color{255, 240, 180, 255}, 0.12f * night));
            break;
        }
        case 1: { // Utility pole
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 7.0f * s, pos.z}, 0.12f * s, 0.08f * s, 6, Color{90, 75, 60, 255});
            DrawLine3D(Vector3{pos.x - 1.5f * s, pos.y + 6.5f * s, pos.z}, Vector3{pos.x + 1.5f * s, pos.y + 6.5f * s, pos.z}, BLACK);
            DrawLine3D(Vector3{pos.x - 1.4f * s, pos.y + 6.5f * s, pos.z + 0.1f * s}, Vector3{pos.x + 1.4f * s, pos.y + 6.5f * s, pos.z + 0.1f * s}, Fade(BLACK, 0.5f));
            break;
        }
        case 2: { // Construction crane
            DrawCube(Vector3{pos.x, pos.y + 8.0f * s, pos.z}, 0.5f * s, 16.0f * s, 0.5f * s, fogged);
            DrawCube(Vector3{pos.x + 6.0f * s, pos.y + 14.0f * s, pos.z}, 12.0f * s, 0.4f * s, 0.4f * s, envPaletteConstructionOrange());
            DrawLine3D(Vector3{pos.x + 6.0f * s, pos.y + 14.0f * s, pos.z}, Vector3{pos.x + 6.0f * s, pos.y + 4.0f * s, pos.z}, BLACK);
            DrawLine3D(Vector3{pos.x + 6.0f * s, pos.y + 8.0f * s, pos.z}, Vector3{pos.x + 7.6f * s, pos.y + 8.0f * s, pos.z}, BLACK);
            DrawSphere(Vector3{pos.x + 7.6f * s, pos.y + 8.0f * s, pos.z}, 0.22f * s, DARKGRAY);
            DrawCube(Vector3{pos.x + 7.6f * s, pos.y + 6.2f * s, pos.z}, 0.4f * s, 0.4f * s, 0.4f * s, Fade(envPaletteSteel(0.4f), 0.82f));
            break;
        }
        case 3: { // AC unit cluster
            DrawCube(Vector3{pos.x, pos.y + 0.4f * s, pos.z}, 1.8f * s, 0.8f * s, 1.2f * s, fogged);
            DrawCube(Vector3{pos.x + 1.0f * s, pos.y + 0.35f * s, pos.z}, 1.2f * s, 0.7f * s, 1.0f * s, DARKGRAY);
            DrawLine3D(Vector3{pos.x - 0.9f * s, pos.y + 0.2f * s, pos.z}, Vector3{pos.x + 1.1f * s, pos.y + 0.2f * s, pos.z}, Fade(envPaletteSteel(0.2f), 0.75f));
            break;
        }
        case 4: { // Traffic signal
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 4.5f * s, pos.z}, 0.08f * s, 0.06f * s, 6, DARKGRAY);
            DrawSphere(Vector3{pos.x, pos.y + 4.2f * s, pos.z}, 0.15f * s, envPaletteEmergencyRed());
            DrawSphere(Vector3{pos.x, pos.y + 3.8f * s, pos.z}, 0.15f * s, envPaletteWarningYellow());
            DrawSphere(Vector3{pos.x, pos.y + 3.4f * s, pos.z}, 0.15f * s, Color{40, 180, 60, 255});
            DrawCube(Vector3{pos.x, pos.y + 4.2f * s, pos.z - 0.12f * s}, 0.18f * s, 0.8f * s, 0.12f * s, DARKGRAY);
            break;
        }
        case 5: { // Bush cluster
            DrawSphere(Vector3{pos.x, pos.y + 0.4f * s, pos.z}, 0.6f * s, Color{40, 130, 50, 255});
            DrawSphere(Vector3{pos.x + 0.5f * s, pos.y + 0.35f * s, pos.z}, 0.45f * s, Color{50, 150, 55, 255});
            DrawSphere(Vector3{pos.x - 0.4f * s, pos.y + 0.3f * s, pos.z + 0.3f * s}, 0.4f * s, Color{35, 120, 45, 255});
            DrawSphere(Vector3{pos.x + 0.1f * s, pos.y + 0.5f * s, pos.z + 0.2f * s}, 0.18f * s, Color{220, 180, 90, 255});
            break;
        }
        case 6: { // Smoke vent
            float smoke = sinf(gGame.time * 2.0f + pos.x) * 0.5f + 0.5f;
            DrawCylinder(Vector3{pos.x, pos.y + 0.5f * s, pos.z}, 0.4f * s, 0.5f * s, 1.0f * s, 8, DARKGRAY);
            DrawSphere(Vector3{pos.x, pos.y + 1.5f * s + smoke * 0.5f, pos.z}, 0.5f * s + smoke * 0.3f, Fade(LIGHTGRAY, 0.25f));
            DrawSphere(Vector3{pos.x, pos.y + 1.8f * s + smoke * 0.4f, pos.z}, 0.35f * s + smoke * 0.2f, Fade(Color{200, 200, 200, 255}, 0.18f));
            break;
        }
        case 7: { // Stone garden
            drawGroundFloraPatch(pos, 1.2f * s, Color{55, 125, 60, 255}, Color{90, 95, 105, 255}, 1.0f);
            DrawSphere(Vector3{pos.x + 0.5f * s, pos.y + 0.15f * s, pos.z - 0.2f * s}, 0.28f * s, Fade(Color{120, 105, 90, 255}, 0.92f));
            DrawSphere(Vector3{pos.x - 0.35f * s, pos.y + 0.12f * s, pos.z + 0.25f * s}, 0.22f * s, Fade(Color{110, 100, 85, 255}, 0.88f));
            break;
        }
        case 8: { // Urban art installation
            DrawCube(Vector3{pos.x, pos.y + 0.8f * s, pos.z}, 0.4f * s, 1.6f * s, 0.4f * s, DARKGRAY);
            DrawCube(Vector3{pos.x, pos.y + 1.2f * s, pos.z + 0.2f * s}, 0.2f * s, 1.2f * s, 0.05f * s, envPaletteNeonPurple());
            DrawLine3D(Vector3{pos.x - 0.1f * s, pos.y + 1.8f * s, pos.z + 0.2f * s}, Vector3{pos.x + 0.1f * s, pos.y + 1.8f * s, pos.z + 0.2f * s}, Fade(Color{255, 255, 255, 255}, 0.6f));
            break;
        }
    }
}

// ---------------------------------------------------------------------------
// DrawSkylineLayer — enhanced backdrop depth tiers with atmospheric fade
// ---------------------------------------------------------------------------
static void drawSkylineLayerEnhanced(Color skyColor, float dayFactor, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) return;
    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;

    // Midground haze strip
    for (int layer = 0; layer < 3; ++layer) {
        float zBase = 55.0f + layer * 25.0f;
        float alpha = 0.08f + layer * 0.04f;
        Color haze = Fade(Color{skyColor.r, skyColor.g, skyColor.b, 255}, alpha * (1.0f - dayFactor * 0.3f));
        DrawCube(Vector3{avgX, -5.0f + layer * 8.0f, zBase}, 800.0f, 30.0f + layer * 15.0f, 40.0f, haze);
    }

    // Distant background silhouettes with color variation
    for (size_t i = 0; i < gBackdrop.size(); ++i) {
        const Building& b = gBackdrop[i];
        int seed = envHashInt(b.x, b.z, b.top, (int)i);
        Color accent;
        if (seed % 4 == 0) accent = Fade(envPaletteGlassBlue(0.5f), 0.35f);
        else if (seed % 4 == 1) accent = Fade(envPaletteWarmBeige(0.3f), 0.3f);
        else if (seed % 4 == 2) accent = Fade(envPaletteNeonPurple(), 0.15f);
        else accent = Fade(envPaletteSteel(0.4f), 0.25f);

        float minX = b.x - b.width * 0.5f, maxX = b.x + b.width * 0.5f;
        float maxY = b.top;
        float minY = -35.0f;
        float h = maxY - minY;
        DrawCube(Vector3{b.x, minY + h * 0.7f, b.z + b.depth * 0.5f + 0.05f},
                 b.width * 0.98f, h * 0.15f, b.depth * 0.3f, accent);
        (void)minX; (void)maxX; (void)sunX; (void)sunY;
    }
}

// ---------------------------------------------------------------------------
// Enhance building colors in-place (visual only — positions/sizes untouched)
// ---------------------------------------------------------------------------
static void envEnhanceBuildingAppearanceInPlace() {
    if (!gEnvVisuals.enabled) return;
    for (size_t i = 0; i < gBuildings.size(); ++i) {
        Building& b = gBuildings[i];
        int seed = envHashInt(b.x, b.z, b.top, (int)i);
        b.color = generateModernBuildingColor(b.x, b.z, seed, gGame.currentSeason);
        b.trim = (seed % 3 == 0) ? rgb(74, 80, 84) : rgb(116, 108, 94);
        // The material type now describes a physical finish rather than a random
        // effect: painted masonry, brick, concrete, glass or aged roof material.
        b.textureType = (seed % 11 < 3) ? 3 : ((seed % 11 < 6) ? 2 : ((seed % 11 < 8) ? 1 : ((seed % 11 < 10) ? 0 : 4)));
    }
    for (size_t i = 0; i < gBackdrop.size(); ++i) {
        Building& b = gBackdrop[i];
        int seed = envHashInt(b.x, b.z, b.top, (int)i + 500);
        b.color = shade(generateModernBuildingColor(b.x, b.z, seed, gGame.currentSeason), 0.62f);
        b.trim = rgb(64, 71, 77);
        b.textureType = (seed % 4 == 0) ? 2 : 3;
    }
}

// ---------------------------------------------------------------------------
// Spawn decorative scenery (non-collidable)
// ---------------------------------------------------------------------------
static void spawnEnvironmentDecorations(float finishX) {
    if (!gEnvVisuals.enabled) return;
    gCityDecorations.clear();

    // Rooftop equipment follows service logic: it sits close to parapets and
    // away from the intended traversal lane.  These are visual-only assets.
    for (size_t i = 0; i < gBuildings.size(); ++i) {
        const Building& b = gBuildings[i];
        if (b.width < 12.0f || b.x > finishX + 80.0f) continue;
        int seed = envHashInt(b.x, b.z, b.top, (int)i + 190);
        float side = (seed % 2 == 0) ? 1.0f : -1.0f;
        float serviceZ = b.z + side * (b.depth * 0.5f - 1.6f);
        if (seed % 3 != 0) {
            gCityDecorations.push_back(CityDecoration{
                Vec3{b.x - b.width * 0.22f, b.top, serviceZ}, 3, 0.0f, 0.82f + (seed % 18) * 0.01f
            });
        }
        if (seed % 5 == 0) {
            gCityDecorations.push_back(CityDecoration{
                Vec3{b.x + b.width * 0.25f, b.top, serviceZ}, 6, 0.0f, 0.9f
            });
        }
        if (seed % 9 == 0 && b.depth > 17.0f) {
            gCityDecorations.push_back(CityDecoration{
                Vec3{b.x + b.width * 0.28f, b.top, -serviceZ + 2.0f * b.z}, 5, 0.0f, 0.72f
            });
        }
    }

    // Street-level decorations along course (offset from play path — no collision)
    for (int i = 0; i < 25; ++i) {
        float x = 20.0f + (float)(i * 55);
        if (x > finishX) break;
        gCityDecorations.push_back(CityDecoration{
            Vec3{x, -11.0f, 18.0f + (float)(rand() % 10)},
            (i % 3 == 0) ? 2 : 0, // crane or streetlight
            0.0f,
            1.0f + (float)(rand() % 30) * 0.02f
        });
    }

    // Small, non-collidable mission set dressing reuses the existing city
    // props. Each course gets a recognizable pair without changing its route.
    static const int missionPropA[3][10] = {
        {7, 8, 2, 8, 8, -1, -1, -1, -1, -1},
        {0, 8, 7, 1, 7, 8, 2, 4, 6, 2},
        {6, 2, 0, 8, 6, -1, -1, -1, -1, -1}
    };
    static const int missionPropB[3][10] = {
        {5, 3, 0, 4, 2, -1, -1, -1, -1, -1},
        {5, 6, 4, 0, 5, 2, 1, 8, 2, 8},
        {3, 4, 7, 5, 1, -1, -1, -1, -1, -1}
    };
    const int season = gGame.currentSeason;
    const int level = gGame.currentLevel;
    if (season >= 0 && season < 3 && level >= 0 && level < 10) {
        const int propA = missionPropA[season][level];
        const int propB = missionPropB[season][level];
        const int spacing = 2 + (season + level) % 4;
        for (size_t i = 0; i < gBuildings.size(); ++i) {
            const Building& b = gBuildings[i];
            if (b.width < 12.0f || b.x > finishX + 20.0f) continue;
            const int seed = envHashInt(b.x, b.z, b.top, (int)i + season * 31 + level * 17);
            const float side = (seed % 2 == 0) ? 1.0f : -1.0f;
            const float outsideZ = b.z + side * (b.depth * 0.5f + 1.2f);
            if (propA >= 0 && (int)i % spacing == 0) {
                gCityDecorations.push_back(CityDecoration{
                    Vec3{b.x, b.top, outsideZ}, propA, (float)(seed % 360), 0.82f
                });
            }
            if (propB >= 0 && ((int)i + level + 1) % (spacing + 1) == 0) {
                gCityDecorations.push_back(CityDecoration{
                    Vec3{b.x + b.width * 0.24f, b.top, -outsideZ + 2.0f * b.z},
                    propB, (float)((seed + 97) % 360), 0.74f
                });
            }
        }
    }

}

// ---------------------------------------------------------------------------
// GraphicsPack sky and water pass: decorative only, no gameplay data changes.
// ---------------------------------------------------------------------------
static void DrawGraphicsPackSky3D(Color skyColor, float dayFactor, float sunX, float sunY, float weatherFactor) {
    if (!gResourcePack.connected || !gResourcePack.dynamicSky) return;

    float time = gGame.time;
    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;

    DrawBackgroundScenery(skyColor, time);
    if (gResourcePack.waterLoaded) {
        DrawLavaOcean(skyColor, time, dayFactor);
    }

    float night = clampf(1.0f - dayFactor, 0.0f, 1.0f);
    if (night > 0.18f) {
        rlPushMatrix();
        rlTranslatef(avgX, 70.0f, 180.0f);
        for (int i = 0; i < 5; ++i) {
            float z = -35.0f + i * 18.0f;
            float y = std::sin(time * 0.35f + i) * 5.0f;
            float alpha = (0.04f + 0.035f * i) * night;
            Color aurora = (i % 2 == 0) ? envPaletteNeonBlue() : envPaletteNeonPurple();
            aurora.a = (unsigned char)(255.0f * alpha);
            DrawCube(Vector3{0.0f, y, z}, 520.0f, 1.5f + i * 0.3f, 1.0f, aurora);
        }
        rlPopMatrix();
    }

    if (weatherFactor > 0.18f && gResourcePack.dynamicWeather) {
        Color shaft = Fade(Color{210, 225, 255, 255}, 0.05f * weatherFactor);
        for (int i = -3; i <= 3; ++i) {
            float x = avgX + i * 55.0f + std::sin(time * 0.4f + i) * 8.0f;
            DrawCylinderEx(Vector3{x, 90.0f, 130.0f}, Vector3{x + sunX * 30.0f, -10.0f, 30.0f}, 3.5f, 11.0f, 8, shaft);
        }
    }

    (void)sunY;
}

// ============================================================================
// AAA RENDERING UPGRADE FUNCTIONS
// ============================================================================

static void DrawLighting(Shader shader, Vector3 lightDir, Vector3 viewPos, float wetFactor) {
    if (!gEnvVisuals.enabled) {
        SetShaderValue(shader, GetShaderLocation(shader, "lightDir"), &lightDir, SHADER_UNIFORM_VEC3);
        SetShaderValue(shader, GetShaderLocation(shader, "viewPos"), &viewPos, SHADER_UNIFORM_VEC3);
        SetShaderValue(shader, GetShaderLocation(shader, "wetFactor"), &wetFactor, SHADER_UNIFORM_FLOAT);
        return;
    }
    Vector3 finalLightDir = Vector3Normalize(lightDir);
    SetShaderValue(shader, GetShaderLocation(shader, "lightDir"), &finalLightDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader, GetShaderLocation(shader, "viewPos"), &viewPos, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader, GetShaderLocation(shader, "wetFactor"), &wetFactor, SHADER_UNIFORM_FLOAT);
}

static void DrawShadows(Vector3 pos, float radius, float sunX, float sunY, float dayFactor) {
    if (!gEnvVisuals.enabled) {
        drawEnvContactShadow(pos, radius, sunX, sunY, dayFactor);
        return;
    }
    DrawCircle3D(Vector3{pos.x, pos.y + 0.01f, pos.z}, radius, Vector3{1, 0, 0}, 90.0f, Fade(Color{12, 16, 26, 255}, 0.5f));
    if (dayFactor > 0.05f) {
        float stretch = clampf(2.0f / (std::fabs(sunY) + 0.1f), 1.0f, 7.0f);
        float angle = atan2f(0.3f, -sunX) * RAD2DEG;
        rlPushMatrix();
        rlTranslatef(pos.x, pos.y + 0.015f, pos.z);
        rlRotatef(angle, 0, 1, 0);
        rlScalef(stretch, 1.0f, 1.0f);
        DrawCircle3D(Vector3{radius * 0.4f, 0.0f, 0.0f}, radius, Vector3{1, 0, 0}, 90.0f, Fade(Color{5, 8, 15, 255}, 0.35f * dayFactor));
        rlPopMatrix();
    }
}

static void DrawBuilding(const Building& b, bool isBackdrop, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    // Quick validation: if building params are invalid, log and skip rendering.
    if (!gpValidateBuildingParams(b.x, b.z, b.width, b.depth, b.top)) {
        // Draw a subtle debug marker in debug builds (no-op in release if desired)
#ifdef _DEBUG
        LogStartup("[DrawBuilding] Skipping draw for invalid building at x=%f z=%f\n", b.x, b.z);
#endif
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
    float dist = Vector3Distance(toRaylib(gCamPos), center);

    if (!gEnvVisuals.enabled) {
        Color surfaceColor = envBuildingSurfaceColor(b);
        COLORREF fogCol = applyFog(RGB(surfaceColor.r, surfaceColor.g, surfaceColor.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
        Color bodyColor = GdiToRaylibColor(fogCol);
        bodyColor.a = envBuildingMaterialTag(b.textureType);
        DrawCube(center, size.x, size.y, size.z, bodyColor);
        drawBuildingVisualExtensions(b, isBackdrop, skyColor, dayFactor, beatIntensity, sunX, sunY);
        return;
    }

    Color surfaceColor = envBuildingSurfaceColor(b);
    Color baseCol = GdiToRaylibColor(applyFog(RGB(surfaceColor.r, surfaceColor.g, surfaceColor.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    baseCol.a = envBuildingMaterialTag(b.textureType);
    Color trimCol = GdiToRaylibColor(applyFog(b.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    int seed = envHashInt(b.x, b.z, b.top, 42);

    // Only the buildings tagged as curtain-wall glass get a glass upper storey.
    // Concrete and masonry towers keep their actual construction material.
    if (!isBackdrop && b.textureType == 3 && b.width > 12.0f && b.depth > 12.0f) {
        float midY = minY + size.y * 0.6f;
        Vector3 baseCenter = { center.x, (minY + midY) * 0.5f, center.z };
        Vector3 baseSize = { size.x, midY - minY, size.z };
        DrawCube(baseCenter, baseSize.x, baseSize.y, baseSize.z, baseCol);

        Vector3 topCenter = { center.x, (midY + maxY) * 0.5f, center.z };
        Vector3 topSize = { size.x * 0.88f, maxY - midY, size.z * 0.88f };
        Color glassCol = envPaletteGlassBlue((float)(seed % 10) * 0.1f);
        Color glassFog = GdiToRaylibColor(applyFog(RGB(glassCol.r, glassCol.g, glassCol.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        glassFog.a = envBuildingMaterialTag(3);
        DrawCube(topCenter, topSize.x, topSize.y, topSize.z, glassFog);

        Color metalTrim = GdiToRaylibColor(applyFog(RGB(140, 150, 165), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCube(Vector3{minX, baseCenter.y, minZ}, 0.5f, baseSize.y, 0.5f, metalTrim);
        DrawCube(Vector3{maxX, baseCenter.y, minZ}, 0.5f, baseSize.y, 0.5f, metalTrim);
        DrawCube(Vector3{maxX, baseCenter.y, maxZ}, 0.5f, baseSize.y, 0.5f, metalTrim);
        DrawCube(Vector3{minX, baseCenter.y, maxZ}, 0.5f, baseSize.y, 0.5f, metalTrim);
    } else {
        DrawCube(center, size.x, size.y, size.z, baseCol);
    }

    bool lowDetailPreset = gResourcePack.qualityPreset == "low";
    if (!lowDetailPreset || dist < 140.0f) drawBuildingWindows(b, minX, maxX, minZ, maxZ, minY, maxY, dist, dayFactor, skyColor);
    if (!lowDetailPreset || dist < 110.0f) drawBuildingFacadeDetails(b, minX, maxX, minZ, maxZ, minY, maxY, dist, dayFactor, skyColor);

    if (!isBackdrop) {
        if (!lowDetailPreset || dist < 120.0f) drawBuildingRooftopDecor(b, minX, maxX, minZ, maxZ, maxY, dist, dayFactor, beatIntensity);
        if (!lowDetailPreset || dist < 160.0f) DrawShadows(Vector3{b.x, maxY, b.z}, (b.width + b.depth) * 0.22f, sunX, sunY, dayFactor);

        if (dist < (lowDetailPreset ? 90.0f : 220.0f)) {
            float fanAngle = gGame.time * 360.0f;
            float rx = minX + b.width * 0.25f;
            float rz = minZ + b.depth * 0.25f;
            DrawCube(Vector3{rx, maxY + 0.3f, rz}, 1.6f, 0.6f, 1.6f, trimCol);
            rlPushMatrix();
            rlTranslatef(rx, maxY + 0.61f, rz);
            rlRotatef(fanAngle, 0, 1, 0);
            DrawCylinder(Vector3{0, 0, 0}, 0.7f, 0.7f, 0.02f, 4, DARKGRAY);
            rlPopMatrix();
        }
    } else {
        if (seed % 4 == 0) {
            float antennaH = 6.0f + (float)(seed % 5) * 2.0f;
            DrawCylinderEx(Vector3{b.x, maxY, b.z}, Vector3{b.x, maxY + antennaH, b.z}, 0.15f, 0.03f, 4, trimCol);
            float warningBlink = (sinf(gGame.time * 5.0f + b.x) > 0.0f) ? 1.0f : 0.1f;
            DrawSphere(Vector3{b.x, maxY + antennaH, b.z}, 0.25f, Fade(RED, warningBlink));
        }
    }
}

static void DrawPlatform(const Building& b, Color skyColor, float dayFactor, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) {
        drawPlatformSurface(b, skyColor, dayFactor, sunX, sunY);
        return;
    }

    float minX = b.x - b.width * 0.5f + 0.8f;
    float maxX = b.x + b.width * 0.5f - 0.8f;
    float minZ = b.z - b.depth * 0.5f + 0.8f;
    float maxZ = b.z + b.depth * 0.5f - 0.8f;
    float y = b.top;
    float dist = Vector3Distance(toRaylib(gCamPos), Vector3{b.x, y, b.z});
    if (dist > (gResourcePack.connected ? 250.0f : 210.0f)) return;

    int seed = envHashInt(b.x, b.z, y, 99);
    float wetness = envWetness();
    // A usable roof is a layered assembly: a dark waterproof membrane with
    // seams, drains and dirt where water actually collects.  It remains nearly
    // flat so it never changes the gameplay surface or collision height.
    Color roof = (seed % 4 == 0) ? Color{74, 76, 74, 255} : Color{88, 87, 82, 255};
    roof = envDarken(roof, wetness * 0.24f);
    roof = GdiToRaylibColor(applyFog(RGB(roof.r, roof.g, roof.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    roof.a = envBuildingMaterialTag(5);
    DrawCube(Vector3{b.x, y + 0.09f, b.z}, (maxX - minX), 0.08f, (maxZ - minZ), roof);
    if (gResourcePack.qualityPreset == "low") {
        Color seamColor = Fade(Color{39, 42, 42, 255}, 0.68f);
        DrawLine3D(Vector3{minX + 4.0f, y + 0.077f, minZ + 0.35f}, Vector3{minX + 4.0f, y + 0.077f, maxZ - 0.35f}, seamColor);
        DrawLine3D(Vector3{b.x, y + 0.077f, minZ + 0.35f}, Vector3{b.x, y + 0.077f, maxZ - 0.35f}, seamColor);
        return;
    }

    Color seam = Fade(Color{39, 42, 42, 255}, 0.68f);
    float jointStart = minX + 4.0f + (float)(seed % 3);
    for (float jointX = jointStart; jointX < maxX - 1.5f; jointX += 5.8f) {
        DrawLine3D(Vector3{jointX, y + 0.077f, minZ + 0.35f}, Vector3{jointX, y + 0.077f, maxZ - 0.35f}, seam);
    }

    // Low parapet coping catches runoff and visually explains the roof edge.
    Color coping = GdiToRaylibColor(applyFog(RGB(100, 102, 99), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    DrawCube(Vector3{b.x, y + 0.10f, minZ + 0.12f}, (maxX - minX), 0.14f, 0.20f, coping);
    DrawCube(Vector3{b.x, y + 0.10f, maxZ - 0.12f}, (maxX - minX), 0.14f, 0.20f, coping);

    // Surface condition is deliberately sparse and functional: stains trail from
    // drains, while a single repair patch or crack varies a roof without noise.
    float drainX = (seed % 2 == 0) ? minX + 1.35f : maxX - 1.35f;
    float drainZ = (seed % 3 == 0) ? minZ + 1.2f : maxZ - 1.2f;
    DrawCylinder(Vector3{drainX, y + 0.085f, drainZ}, 0.22f, 0.22f, 0.025f, 10, Color{34, 37, 38, 255});
    DrawLine3D(Vector3{drainX, y + 0.082f, drainZ}, Vector3{b.x, y + 0.082f, b.z}, Fade(Color{54, 56, 53, 255}, 0.38f));
    if (seed % 5 == 0) {
        float repairX = b.x + (float)(seed % 7 - 3);
        float repairZ = b.z + (float)((seed / 7) % 5 - 2);
        DrawCube(Vector3{repairX, y + 0.081f, repairZ}, 2.1f, 0.012f, 1.25f, Fade(Color{54, 56, 55, 255}, 0.68f));
        DrawLine3D(Vector3{repairX - 1.0f, y + 0.09f, repairZ - 0.55f}, Vector3{repairX + 1.0f, y + 0.09f, repairZ + 0.55f}, Fade(Color{26, 28, 28, 255}, 0.52f));
    }
    if (seed % 7 == 0) {
        DrawLine3D(Vector3{minX + 2.4f, y + 0.083f, b.z - 0.7f}, Vector3{b.x + 0.8f, y + 0.083f, b.z + 0.2f}, Fade(BLACK, 0.32f));
    }

    if (wetness > 0.08f) {
        Color reflection = Fade(Color{skyColor.r, skyColor.g, skyColor.b, 255}, 0.08f + wetness * 0.20f);
        DrawCircle3D(Vector3{drainX + 0.55f, y + 0.087f, drainZ}, 0.8f + wetness * 0.55f, Vector3{1, 0, 0}, 90.0f, reflection);
        DrawLine3D(Vector3{b.x - b.width * 0.18f, y + 0.088f, b.z}, Vector3{b.x + b.width * 0.12f, y + 0.088f, b.z}, Fade(WHITE, wetness * 0.12f));
    }

    // Only roofs intended for access receive guardrails; the rest retain a
    // simple parapet rather than a repeated warning-striped game boundary.
    if (b.width > 21.0f && seed % 4 == 0) {
        Color railCol = GdiToRaylibColor(applyFog(RGB(93, 99, 102), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        float railZ = (seed % 2 == 0) ? minZ + 0.32f : maxZ - 0.32f;
        DrawCylinderEx(Vector3{minX + 0.45f, y + 1.05f, railZ}, Vector3{maxX - 0.45f, y + 1.05f, railZ}, 0.035f, 0.035f, 6, railCol);
        DrawCylinderEx(Vector3{minX + 0.45f, y + 0.56f, railZ}, Vector3{maxX - 0.45f, y + 0.56f, railZ}, 0.025f, 0.025f, 6, railCol);
        for (float px = minX + 0.7f; px < maxX; px += 2.4f) {
            DrawCylinderEx(Vector3{px, y + 0.10f, railZ}, Vector3{px, y + 1.05f, railZ}, 0.03f, 0.03f, 6, railCol);
        }
    }

    DrawShadows(Vector3{b.x, y, b.z}, (maxX - minX) * 0.35f, sunX, sunY, dayFactor);
}

static void DrawPlatform(const MovingPlatform& p, Color skyColor, float dayFactor, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) {
        drawMovingPlatformSurfaceVisuals(p, skyColor, dayFactor, sunX, sunY);
        return;
    }

    float y = p.top;
    float dist = Vector3Distance(toRaylib(gCamPos), Vector3{p.x, y, p.z});
    if (dist > (gResourcePack.connected ? 350.0f : 200.0f)) return;

    Color surfaceCol = p.isCyber ? envPaletteNeonBlue() : envPaletteConcrete(0.4f);
    surfaceCol = GdiToRaylibColor(applyFog(RGB(surfaceCol.r, surfaceCol.g, surfaceCol.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    DrawCube(Vector3{p.x, y + 0.09f, p.z}, p.width * 0.94f, 0.08f, p.depth * 0.94f, surfaceCol);

    Color mechanicalCol = GdiToRaylibColor(applyFog(RGB(90, 95, 105), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    DrawCylinderEx(Vector3{p.x, -12.0f, p.z}, Vector3{p.x, y, p.z}, 0.4f, 0.3f, 6, mechanicalCol);

    Color steelBumper = GdiToRaylibColor(applyFog(RGB(130, 135, 145), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    DrawCube(Vector3{p.x, y + 0.08f, p.z - p.depth * 0.46f}, p.width * 0.96f, 0.12f, 0.16f, steelBumper);
    DrawCube(Vector3{p.x, y + 0.08f, p.z + p.depth * 0.46f}, p.width * 0.96f, 0.12f, 0.16f, steelBumper);

    if (p.isCyber) {
        float pulse = sinf(gGame.time * 4.0f + p.x) * 0.5f + 0.5f;
        Color neonPurple = envPaletteNeonPurple();
        neonPurple.a = (unsigned char)(140 + pulse * 115);
        DrawLine3D(Vector3{p.x - p.width * 0.45f, y + 0.1f, p.z}, Vector3{p.x + p.width * 0.45f, y + 0.1f, p.z}, neonPurple);
    } else {
        DrawLine3D(Vector3{p.x - p.width * 0.45f, y + 0.1f, p.z}, Vector3{p.x + p.width * 0.45f, y + 0.1f, p.z}, envPaletteWarningYellow());
    }

    DrawShadows(Vector3{p.x, y, p.z}, (p.width + p.depth) * 0.22f, sunX, sunY, dayFactor);
}

static void DrawObstacle(const Obstacle& obs, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) {
        drawObstacleModelVisuals(obs, skyColor, dayFactor, sunX, sunY);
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
    if (dist > (gResourcePack.connected ? 350.0f : 200.0f)) return;

    int seed = envHashInt(obs.x, obs.z, maxY, 73);
    Color baseCol = GdiToRaylibColor(applyFog(obs.color, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color trimCol = GdiToRaylibColor(applyFog(obs.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    if (obs.kind == "vent" || obs.kind == "duct") {
        DrawCube(center, size.x, size.y, size.z, baseCol);
        Color bracketCol = GdiToRaylibColor(applyFog(RGB(110, 115, 125), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCube(Vector3{center.x - size.x * 0.35f, center.y, center.z}, 0.15f, size.y + 0.1f, size.z + 0.1f, bracketCol);
        DrawCube(Vector3{center.x + size.x * 0.35f, center.y, center.z}, 0.15f, size.y + 0.1f, size.z + 0.1f, bracketCol);

        float fanAngle = gGame.time * 500.0f;
        float openingZ = minZ - 0.02f;
        DrawCircle3D(Vector3{center.x, center.y, openingZ}, size.y * 0.38f, Vector3{1, 0, 0}, 90.0f, DARKGRAY);
        DrawSphere(Vector3{center.x, center.y, openingZ - 0.05f}, size.y * 0.12f, bracketCol);
        rlPushMatrix();
        rlTranslatef(center.x, center.y, openingZ - 0.04f);
        rlRotatef(fanAngle, 0, 0, 1);
        DrawCylinderEx(Vector3{-size.y*0.35f, 0, 0}, Vector3{size.y*0.35f, 0, 0}, 0.03f, 0.03f, 4, bracketCol);
        DrawCylinderEx(Vector3{0, -size.y*0.35f, 0}, Vector3{0, size.y*0.35f, 0}, 0.03f, 0.03f, 4, bracketCol);
        rlPopMatrix();

        if (seed % 2 == 0 && (int)(gGame.time * 0.5f) % 2 == 0) {
            float steamOffset = sinf(gGame.time * 3.0f) * 0.2f;
            DrawSphere(Vector3{center.x + steamOffset, maxY + 0.6f + steamOffset * 0.5f, center.z}, 0.3f, Fade(LIGHTGRAY, 0.3f));
        }
    } else if (obs.kind == "wall" || obs.kind == "rail") {
        DrawCube(center, size.x, size.y, size.z, baseCol);
        DrawCube(Vector3{center.x, maxY + 0.05f, center.z}, size.x + 0.1f, 0.1f, size.z + 0.05f, trimCol);
        for (float sx = minX + 0.5f; sx < maxX - 0.5f; sx += 1.2f) {
            DrawLine3D(Vector3{sx, minY + 0.2f, maxZ + 0.02f}, Vector3{sx + 0.5f, maxY - 0.2f, maxZ + 0.02f}, envPaletteWarningYellow());
        }
    } else if (obs.kind == "billboard") {
        Color poleCol = GdiToRaylibColor(applyFog(RGB(90, 95, 105), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCylinderEx(Vector3{center.x - size.x * 0.3f, minY, center.z}, Vector3{center.x - size.x * 0.3f, center.y, center.z}, 0.15f, 0.15f, 6, poleCol);
        DrawCylinderEx(Vector3{center.x + size.x * 0.3f, minY, center.z}, Vector3{center.x + size.x * 0.3f, center.y, center.z}, 0.15f, 0.15f, 6, poleCol);

        DrawCube(Vector3{center.x, center.y + size.y * 0.15f, center.z}, size.x, size.y * 0.75f, size.z, baseCol);
        DrawCube(Vector3{center.x, center.y + size.y * 0.15f, center.z + size.z * 0.52f}, size.x + 0.1f, size.y * 0.77f, 0.04f, trimCol);

        float glow = sinf(gGame.time * 4.0f + obs.x) * 0.5f + 0.5f;
        Color neonCol = (seed % 2 == 0) ? envPaletteNeonBlue() : envPaletteNeonPurple();
        neonCol.a = (unsigned char)(150 + glow * 105 + beatIntensity * 40);
        DrawCube(Vector3{center.x, center.y + size.y * 0.15f, center.z + size.z * 0.55f}, size.x * 0.85f, size.y * 0.62f, 0.02f, neonCol);
    } else if (obs.kind == "generator" || obs.kind == "machinery") {
        DrawCube(center, size.x, size.y, size.z, baseCol);
        Color metalPipe = GdiToRaylibColor(applyFog(RGB(150, 155, 165), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawCylinderEx(Vector3{maxX - 0.4f, maxY, center.z}, Vector3{maxX - 0.4f, maxY + 1.2f, center.z}, 0.08f, 0.06f, 5, metalPipe);
        DrawCylinderEx(Vector3{maxX - 0.4f, maxY + 1.2f, center.z}, Vector3{maxX + 0.2f, maxY + 1.4f, center.z}, 0.06f, 0.04f, 5, metalPipe);
        DrawCube(Vector3{center.x, center.y + size.y*0.1f, maxZ + 0.03f}, size.x * 0.4f, size.y * 0.4f, 0.08f, DARKGRAY);

        float blink = (sinf(gGame.time * 8.0f) > 0.0f) ? 1.0f : 0.2f;
        DrawSphere(Vector3{center.x - size.x * 0.1f, center.y + size.y * 0.2f, maxZ + 0.08f}, 0.08f, Fade(LIME, blink));
        DrawSphere(Vector3{center.x + size.x * 0.1f, center.y + size.y * 0.2f, maxZ + 0.08f}, 0.08f, Fade(RED, 1.0f - blink));
    } else {
        DrawCube(center, size.x, size.y, size.z, baseCol);
        Color steelTruss = GdiToRaylibColor(applyFog(RGB(135, 140, 150), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        DrawLine3D(Vector3{minX, minY, minZ}, Vector3{maxX, maxY, minZ}, steelTruss);
        DrawLine3D(Vector3{maxX, minY, minZ}, Vector3{minX, maxY, minZ}, steelTruss);
    }

    DrawShadows(Vector3{obs.x, obs.bottom, obs.z}, (obs.width + obs.depth) * 0.22f, sunX, sunY, dayFactor);
}

static void DrawSkyline(Color skyColor, float dayFactor, float sunX, float sunY) {
    if (!gEnvVisuals.enabled) {
        drawSkylineLayerEnhanced(skyColor, dayFactor, sunX, sunY);
        return;
    }

    bool lowDetailPreset = gResourcePack.qualityPreset == "low";
    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    float farZ = 160.0f;
    Color farSkyHaze = Fade(Color{skyColor.r, skyColor.g, skyColor.b, 255}, 0.22f);

    rlPushMatrix();
    rlTranslatef(avgX, -15.0f, farZ);
    for (int i = -3; i <= 3; ++i) {
        float mx = i * 200.0f;
        float my = 40.0f + std::abs(i % 2 == 0 ? 30.0f : 15.0f);
        DrawCylinderEx(Vector3{mx, -20.0f, 0.0f}, Vector3{mx, my, 0.0f}, 120.0f, 8.0f, 16, farSkyHaze);
    }
    rlPopMatrix();

    float midZ = 110.0f;
    Color midHaze = Fade(Color{skyColor.r, skyColor.g, skyColor.b, 255}, 0.12f);
    rlPushMatrix();
    rlTranslatef(avgX, 0.0f, midZ);
    for (int i = -15; i <= 15; i += lowDetailPreset ? 2 : 1) {
        float tx = i * 35.0f + (float)(envHashInt((float)i, 0, 0, 3) % 15 - 7);
        float th = 60.0f + (float)(envHashInt((float)i, 1.2f, 0, 11) % 45);
        float tw = 12.0f + (float)(envHashInt((float)i, 4.5f, 0, 17) % 10);
        DrawCube(Vector3{tx, -35.0f + th * 0.5f, 0}, tw, th, 10.0f, midHaze);
        if (i % 3 == 0) {
            DrawLine3D(Vector3{tx, -35.0f + th, 0}, Vector3{tx, -35.0f + th + 10.0f, 0}, Fade(LIGHTGRAY, 0.25f));
        }
    }
    rlPopMatrix();

    for (size_t i = 0; i < gBackdrop.size(); ++i) {
        const Building& b = gBackdrop[i];
        float dist = Vector3Distance(toRaylib(gCamPos), Vector3{b.x, b.top * 0.5f, b.z});
        Color surfaceColor = envBuildingSurfaceColor(b);
        Color bodyCol = GdiToRaylibColor(applyFog(RGB(surfaceColor.r, surfaceColor.g, surfaceColor.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
        bodyCol.a = envBuildingMaterialTag(b.textureType);
        Color trimCol = GdiToRaylibColor(applyFog(b.trim, dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

        float minX = b.x - b.width * 0.5f, maxX = b.x + b.width * 0.5f;
        float maxY = b.top;
        float minY = -35.0f;
        float h = maxY - minY;

        DrawCube(Vector3{b.x, minY + h * 0.5f, b.z}, b.width, h, b.depth, bodyCol);
        if (!lowDetailPreset && dist < 420.0f) {
            drawBuildingWindows(b, minX, maxX, b.z - b.depth*0.5f, b.z + b.depth*0.5f, minY, maxY, dist, dayFactor, skyColor);
        }
        DrawLine3D(Vector3{minX, maxY, b.z + b.depth*0.52f}, Vector3{maxX, maxY, b.z + b.depth*0.52f}, trimCol);
    }
}

static void DrawParticles(float dt, Vector3 center, Color skyColor) {
    if (!gEnvVisuals.enabled) {
        updateAndRenderAtmosphericParticles(dt, center, skyColor);
        return;
    }

    for (int i = 0; i < gMaxAtmosphericParticles; i++) {
        gAtmosphericParticles[i].position.x += gAtmosphericParticles[i].velocity.x * dt;
        gAtmosphericParticles[i].position.y += gAtmosphericParticles[i].velocity.y * dt;
        gAtmosphericParticles[i].position.z += gAtmosphericParticles[i].velocity.z * dt;
        float turbulence = 0.03f * (0.65f + gResourcePack.vegetationMotion * 0.75f);
        gAtmosphericParticles[i].position.z += std::sin(gGame.time * 2.5f + i) * turbulence;

        if (gAtmosphericParticles[i].position.y < -10.0f || gAtmosphericParticles[i].position.x < center.x - 25.0f) {
            gAtmosphericParticles[i].position.x = center.x + 55.0f + (float)(rand() % 30);
            gAtmosphericParticles[i].position.y = center.y + 12.0f + (float)(rand() % 15);
            gAtmosphericParticles[i].position.z = center.z + (float)(rand() % 30 - 15);
            gAtmosphericParticles[i].life = 1.0f;
        }

        float dist = Vector3Distance(center, gAtmosphericParticles[i].position);
        COLORREF foggedCol = applyFog(RGB(gAtmosphericParticles[i].color.r, gAtmosphericParticles[i].color.g, gAtmosphericParticles[i].color.b), dist, RGB(skyColor.r, skyColor.g, skyColor.b));
        Color particleColor = GdiToRaylibColor(foggedCol);
        particleColor.a = (unsigned char)clampf(90.0f + gAtmosphericParticles[i].size * 120.0f * gResourcePack.weatherDensity, 45.0f, 235.0f);

        float size = gAtmosphericParticles[i].size;
        DrawCube(gAtmosphericParticles[i].position, size * 2.0f, size * 0.5f, size * 1.5f, particleColor);
    }

    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    static float lastLandTimer = 0.0f;
    if (lead.landTimer > 0.0f && lastLandTimer <= 0.0f) {
        int burstCount = gResourcePack.connected ? 18 : 12;
        for (int i = 0; i < burstCount; ++i) {
            float angle = (float)i * (2.0f * PI / (float)burstCount);
            float speed = 3.0f + (float)(rand() % 50) * 0.04f;
            Vector3 vel = { cosf(angle) * speed, 0.5f + (float)(rand() % 20) * 0.05f, sinf(angle) * speed };
            for (auto& p : gParticles) {
                if (!p.active) {
                    p.active = true;
                    p.position = lead.position;
                    p.position.y -= 0.8f;
                    p.velocity = Vec3{ vel.x, vel.y, vel.z };
                    p.life = 0.6f + (float)(rand() % 40) * 0.01f;
                    p.color = rgb(190 + rand()%30, 185 + rand()%25, 175 + rand()%20);
                    break;
                }
            }
        }
    }
    lastLandTimer = lead.landTimer;
}

static void DrawDecorations(const CityDecoration& d, Color skyColor, float dayFactor) {
    if (!gEnvVisuals.enabled) {
        drawCityDecoration3D(d, skyColor, dayFactor);
        return;
    }

    Vector3 pos = toRaylib(d.position);
    float dist = Vector3Distance(toRaylib(gCamPos), pos);
    if (dist > (gResourcePack.connected ? 300.0f : 220.0f)) return;
    float s = d.scale;
    Color bodyCol = GdiToRaylibColor(applyFog(RGB(110, 115, 125), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));
    Color orangeCol = GdiToRaylibColor(applyFog(RGB(255, 110, 45), dist, RGB(skyColor.r, skyColor.g, skyColor.b)));

    switch (d.type) {
        case 0: {
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 5.5f * s, pos.z}, 0.12f * s, 0.08f * s, 6, DARKGRAY);
            DrawCylinderEx(Vector3{pos.x, pos.y + 5.5f * s, pos.z}, Vector3{pos.x + 1.2f * s, pos.y + 5.4f * s, pos.z}, 0.08f * s, 0.06f * s, 4, DARKGRAY);
            DrawSphere(Vector3{pos.x + 1.2f * s, pos.y + 5.2f * s, pos.z}, 0.35f * s, Color{255, 235, 170, 255});
            float night = clampf(1.0f - dayFactor, 0.0f, 1.0f);
            if (night > 0.05f) {
                DrawCircle3D(Vector3{pos.x + 1.2f * s, pos.y + 0.05f, pos.z}, 6.0f * s, Vector3{1, 0, 0}, 90.0f, Fade(Color{255, 235, 170, 255}, 0.15f * night));
                DrawCylinderEx(Vector3{pos.x + 1.2f * s, pos.y + 5.0f * s, pos.z}, Vector3{pos.x + 1.2f * s, pos.y + 0.1f, pos.z}, 0.1f * s, 4.0f * s, 8, Fade(Color{255, 235, 170, 255}, 0.06f * night));
            }
            break;
        }
        case 1: {
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 7.5f * s, pos.z}, 0.15f * s, 0.09f * s, 6, Color{85, 70, 55, 255});
            DrawCube(Vector3{pos.x, pos.y + 6.8f * s, pos.z}, 2.2f * s, 0.15f * s, 0.15f * s, Color{60, 50, 40, 255});
            DrawCube(Vector3{pos.x, pos.y + 7.3f * s, pos.z}, 1.8f * s, 0.15f * s, 0.15f * s, Color{60, 50, 40, 255});
            DrawLine3D(Vector3{pos.x - 1.0f * s, pos.y + 7.3f * s, pos.z}, Vector3{pos.x + 30.0f, pos.y + 7.3f * s, pos.z}, Fade(BLACK, 0.6f));
            break;
        }
        case 2: {
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 16.0f * s, pos.z}, 0.4f * s, 0.3f * s, 4, bodyCol);
            DrawCylinderEx(Vector3{pos.x - 4.0f * s, pos.y + 16.0f * s, pos.z}, Vector3{pos.x + 14.0f * s, pos.y + 16.0f * s, pos.z}, 0.25f * s, 0.15f * s, 4, orangeCol);
            DrawCube(Vector3{pos.x + 1.0f * s, pos.y + 15.2f * s, pos.z + 0.6f * s}, 1.5f * s, 1.2f * s, 1.2f * s, Color{30, 45, 65, 255});
            DrawLine3D(Vector3{pos.x + 8.0f * s, pos.y + 16.0f * s, pos.z}, Vector3{pos.x + 8.0f * s, pos.y + 3.0f * s, pos.z}, DARKGRAY);
            DrawSphere(Vector3{pos.x + 8.0f * s, pos.y + 3.0f * s, pos.z}, 0.4f * s, DARKGRAY);
            break;
        }
        case 3: {
            DrawCube(Vector3{pos.x, pos.y + 0.4f * s, pos.z}, 2.0f * s, 0.8f * s, 1.4f * s, bodyCol);
            DrawCube(Vector3{pos.x + 0.8f * s, pos.y + 0.85f * s, pos.z}, 0.8f * s, 0.1f * s, 0.8f * s, DARKGRAY);
            DrawCircle3D(Vector3{pos.x - 0.4f * s, pos.y + 0.81f * s, pos.z}, 0.4f * s, Vector3{0, 1, 0}, 0.0f, DARKGRAY);
            break;
        }
        case 4: {
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 5.0f * s, pos.z}, 0.1f * s, 0.08f * s, 6, DARKGRAY);
            DrawCylinderEx(Vector3{pos.x, pos.y + 5.0f * s, pos.z}, Vector3{pos.x + 1.5f * s, pos.y + 5.0f * s, pos.z}, 0.08f * s, 0.06f * s, 4, DARKGRAY);
            DrawCube(Vector3{pos.x + 1.5f * s, pos.y + 4.0f * s, pos.z}, 0.6f * s, 1.8f * s, 0.6f * s, Color{25, 25, 30, 255});
            DrawSphere(Vector3{pos.x + 1.5f * s, pos.y + 4.5f * s, pos.z + 0.35f * s}, 0.16f * s, RED);
            DrawSphere(Vector3{pos.x + 1.5f * s, pos.y + 4.0f * s, pos.z + 0.35f * s}, 0.16f * s, envPaletteWarningYellow());
            DrawSphere(Vector3{pos.x + 1.5f * s, pos.y + 3.5f * s, pos.z + 0.35f * s}, 0.16f * s, Color{45, 230, 85, 255});
            break;
        }
        case 5: {
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 1.2f * s, pos.z}, 0.15f * s, 0.08f * s, 5, Color{90, 70, 50, 255});
            float sway = sinf(gGame.time * 2.0f + pos.x) * (0.08f + gResourcePack.vegetationMotion * 0.09f);
            Vector3 leafCenter = { pos.x + sway, pos.y + 2.0f * s, pos.z };
            Color leafCol1 = Color{45, 140, 60, 255};
            Color leafCol2 = Color{75, 175, 80, 255};
            Color leafCol3 = Color{35, 115, 40, 255};
            DrawSphere(leafCenter, 1.2f * s, leafCol1);
            DrawSphere(Vector3{leafCenter.x + 0.6f*s, leafCenter.y - 0.4f*s, leafCenter.z + 0.4f*s}, 0.8f * s, leafCol2);
            DrawSphere(Vector3{leafCenter.x - 0.6f*s, leafCenter.y - 0.4f*s, leafCenter.z - 0.4f*s}, 0.7f * s, leafCol3);
            break;
        }
        case 6: {
            float smoke = sinf(gGame.time * 2.5f + pos.x) * 0.5f + 0.5f;
            DrawCylinderEx(pos, Vector3{pos.x, pos.y + 1.4f * s, pos.z}, 0.25f * s, 0.25f * s, 8, DARKGRAY);
            Color steamCol = Fade(LIGHTGRAY, 0.25f - smoke * 0.15f);
            DrawSphere(Vector3{pos.x, pos.y + 1.8f * s + smoke * 1.0f * s, pos.z}, (0.3f + smoke * 0.5f) * s, steamCol);
            break;
        }
    }
}


// ============================================================================
