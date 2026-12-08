// UNIFIED CHARACTER RENDERING — strand hair, material shader routing, micro-detail
// ============================================================================

enum CharacterMaterial {
    CHAR_MAT_SKIN = 0,
    CHAR_MAT_EYE = 1,
    CHAR_MAT_CLOTH = 2,
    CHAR_MAT_HAIR = 3,
    CHAR_MAT_GEAR = 4
};

struct CharacterRenderCtx {
    Vector3 lightDir;
    Vector3 viewPos;
    float dayFactor;
    float sweatAmount;
    float bloodFlow;
    float pupilLight;
    int fabricType;
    Vector3 eyeForward;
    Vector3 headPos;
};

struct CharacterShaderLocs {
    int lightDir;
    int viewPos;
    int dayFactor;
    int sweatAmount;
    int bloodFlow;
    int pupilLight;
    int time;
    int materialType;
    int fabricType;
    int normalScale;
    int materialRoughness;
    int materialMetalness;
    int usePbrMaps;
};

static CharacterShaderLocs gCharLocs;

static int outfitToFabricType(int outfitStyle) {
    switch (outfitStyle) {
        case OUTFIT_CROPTOP: return 1; // silk-like
        case OUTFIT_SPORTY: return 0;  // athletic
        case OUTFIT_STREET: return 2;  // denim-like
        default: return 0;
    }
}

static void initCharacterShaderLocs() {
    gCharLocs.lightDir = GetShaderLocation(gCharacterShader, "lightDir");
    gCharLocs.viewPos = GetShaderLocation(gCharacterShader, "viewPos");
    gCharLocs.dayFactor = GetShaderLocation(gCharacterShader, "dayFactor");
    gCharLocs.sweatAmount = GetShaderLocation(gCharacterShader, "sweatAmount");
    gCharLocs.bloodFlow = GetShaderLocation(gCharacterShader, "bloodFlow");
    gCharLocs.pupilLight = GetShaderLocation(gCharacterShader, "pupilLight");
    gCharLocs.time = GetShaderLocation(gCharacterShader, "time");
    gCharLocs.materialType = GetShaderLocation(gCharacterShader, "materialType");
    gCharLocs.fabricType = GetShaderLocation(gCharacterShader, "fabricType");
    gCharLocs.normalScale = GetShaderLocation(gCharacterShader, "normalScale");
    gCharLocs.materialRoughness = GetShaderLocation(gCharacterShader, "materialRoughness");
    gCharLocs.materialMetalness = GetShaderLocation(gCharacterShader, "materialMetalness");
    gCharLocs.usePbrMaps = GetShaderLocation(gCharacterShader, "usePbrMaps");

    // Raylib keeps the default diffuse input and named material samplers in
    // the shader-location table. Explicitly connect the GLB's normal and
    // packed metallic/roughness maps to the character shader.
    if (gCharacterShader.locs) {
        gCharacterShader.locs[SHADER_LOC_COLOR_DIFFUSE] = GetShaderLocation(gCharacterShader, "colDiffuse");
        gCharacterShader.locs[SHADER_LOC_MAP_ALBEDO] = GetShaderLocation(gCharacterShader, "texture0");
        gCharacterShader.locs[SHADER_LOC_MAP_NORMAL] = GetShaderLocation(gCharacterShader, "texture2");
        gCharacterShader.locs[SHADER_LOC_MAP_ROUGHNESS] = GetShaderLocation(gCharacterShader, "texture3");
    }
}

static void bindCharacterRenderCtx(const CharacterRenderCtx& ctx) {
    SetShaderValue(gCharacterShader, gCharLocs.lightDir, &ctx.lightDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(gCharacterShader, gCharLocs.viewPos, &ctx.viewPos, SHADER_UNIFORM_VEC3);
    SetShaderValue(gCharacterShader, gCharLocs.dayFactor, &ctx.dayFactor, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gCharacterShader, gCharLocs.sweatAmount, &ctx.sweatAmount, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gCharacterShader, gCharLocs.bloodFlow, &ctx.bloodFlow, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gCharacterShader, gCharLocs.pupilLight, &ctx.pupilLight, SHADER_UNIFORM_FLOAT);
    float timeVal = gGame.time;
    SetShaderValue(gCharacterShader, gCharLocs.time, &timeVal, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gCharacterShader, gCharLocs.fabricType, &ctx.fabricType, SHADER_UNIFORM_INT);
    float neutralNormalScale = 0.0f;
    float neutralRoughness = 0.55f;
    float neutralMetalness = 0.0f;
    int usePbrMaps = 0;
    SetShaderValue(gCharacterShader, gCharLocs.normalScale, &neutralNormalScale, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gCharacterShader, gCharLocs.materialRoughness, &neutralRoughness, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gCharacterShader, gCharLocs.materialMetalness, &neutralMetalness, SHADER_UNIFORM_FLOAT);
    SetShaderValue(gCharacterShader, gCharLocs.usePbrMaps, &usePbrMaps, SHADER_UNIFORM_INT);
}

static void setCharacterMaterial(CharacterMaterial mat) {
    int m = (int)mat;
    SetShaderValue(gCharacterShader, gCharLocs.materialType, &m, SHADER_UNIFORM_INT);
}

static int hairStrandCountForStyle(int hairStyle) {
    switch (hairStyle) {
        case HAIR_PONYTAIL: return 36;
        case HAIR_LONG: return 42;
        case HAIR_SPIKY: return 32;
        case HAIR_SHORT: return 22;
        default: return 28;
    }
}

static void initHairStrandsForStyle(std::vector<HairStrand>& strands, int hairStyle, Vector3 headPos, float scale) {
    strands.clear();
    int count = hairStrandCountForStyle(hairStyle);
    float baseLen = 0.22f * scale;
    switch (hairStyle) {
        case HAIR_PONYTAIL: baseLen = 0.38f * scale; break;
        case HAIR_LONG: baseLen = 0.52f * scale; break;
        case HAIR_SPIKY: baseLen = 0.18f * scale; break;
        case HAIR_SHORT: baseLen = 0.14f * scale; break;
        default: break;
    }
    for (int i = 0; i < count; ++i) {
        float ang = (float)i * (PI * 2.0f / (float)count);
        const float scalpRadius = 0.30f;
        HairStrand s;
        s.root = Vector3{headPos.x + cosf(ang) * scalpRadius, headPos.y + 0.15f, headPos.z + sinf(ang) * scalpRadius};
        s.length = baseLen * (0.85f + (float)(i % 7) * 0.04f);
        s.radius = 0.012f + (float)(i % 3) * 0.003f;
        s.velocity = Vector3{0, 0, 0};
        s.tip = Vector3{s.root.x, s.root.y - s.length, s.root.z};
        strands.push_back(s);
    }
}

static void ensureHairStrands(const Runner& r, std::vector<HairStrand>& strands, Vector3 headPos, float scale) {
    if ((int)strands.size() != hairStrandCountForStyle(r.hairStyle)) {
        initHairStrandsForStyle(strands, r.hairStyle, headPos, scale);
    }
}

static void updateHairStrandPhysics(std::vector<HairStrand>& strands, Vector3 headPos, float dt, float windX, float windZ) {
    const float gravity = 9.8f;
    const float damping = 0.92f;
    const float scalpRadius = 0.30f;
    for (size_t i = 0; i < strands.size(); ++i) {
        HairStrand& s = strands[i];
        float ang = (float)i * (PI * 2.0f / (float)strands.size());
        s.root = Vector3{headPos.x + cosf(ang) * scalpRadius, headPos.y + 0.15f, headPos.z + sinf(ang) * scalpRadius};
        Vector3 toTip = Vector3{s.tip.x - s.root.x, s.tip.y - s.root.y, s.tip.z - s.root.z};
        float dist = sqrtf(toTip.x * toTip.x + toTip.y * toTip.y + toTip.z * toTip.z);
        if (dist < 0.001f) dist = 0.001f;
        Vector3 dir = Vector3{toTip.x / dist, toTip.y / dist, toTip.z / dist};
        Vector3 rest = Vector3{0.0f, -s.length, 0.0f};
        Vector3 spring = Vector3{(rest.x - toTip.x + s.root.x - s.root.x) * 0.0f,
                                 (rest.y - toTip.y) * 18.0f,
                                 (rest.z - toTip.z) * 18.0f};
        s.velocity.x += (spring.x + windX * 2.5f - s.velocity.x * 0.5f) * dt;
        s.velocity.y += (-gravity * 0.35f + spring.y - s.velocity.y * 0.5f) * dt;
        s.velocity.z += (spring.z + windZ * 2.5f - s.velocity.z * 0.5f) * dt;
        s.tip.x += s.velocity.x * dt;
        s.tip.y += s.velocity.y * dt;
        s.tip.z += s.velocity.z * dt;
        Vector3 newDir = Vector3{s.tip.x - s.root.x, s.tip.y - s.root.y, s.tip.z - s.root.z};
        float newDist = sqrtf(newDir.x * newDir.x + newDir.y * newDir.y + newDir.z * newDir.z);
        if (newDist > 0.001f) {
            newDir.x /= newDist; newDir.y /= newDist; newDir.z /= newDist;
            s.tip.x = s.root.x + newDir.x * s.length;
            s.tip.y = s.root.y + newDir.y * s.length;
            s.tip.z = s.root.z + newDir.z * s.length;
        }
        s.velocity.x *= damping; s.velocity.y *= damping; s.velocity.z *= damping;
        (void)dir;
    }
}

static void updateCharacterHairPhysics(const Runner& r, std::vector<HairStrand>& strands, Vector3 headPos, float scale, float dt) {
    ensureHairStrands(r, strands, headPos, scale);
    float windX = gGame.windDir * gGame.windSpeed * 0.4f;
    float windZ = sinf(gGame.time * 1.7f + r.position.x * 0.05f) * gGame.windSpeed * 0.25f;
    updateHairStrandPhysics(strands, headPos, dt, windX, windZ);
}

static void drawCharacterSphere(Vector3 pos, float radius, Color col) {
    DrawSphere(pos, radius, col);
}

static void drawCharacterCylinder(Vector3 start, Vector3 end, float rStart, float rEnd, int sides, Color col) {
    DrawCylinderEx(start, end, rStart, rEnd, sides, col);
}

static void drawCharacterCylinderDetail(Vector3 start, Vector3 end, float rStart, float rEnd, Color col, CharacterMaterial mat, const CharacterRenderCtx& ctx) {
    setCharacterMaterial(mat);
    bindCharacterRenderCtx(ctx);
    DrawCylinderEx(start, end, rStart, rEnd, 16, col);
}

static void drawCharacterSphereDetail(Vector3 pos, float radius, Color col, CharacterMaterial mat, const CharacterRenderCtx& ctx) {
    setCharacterMaterial(mat);
    bindCharacterRenderCtx(ctx);
    DrawSphere(pos, radius, col);
}

inline static Vector3 lerpVec3(const Vector3& a, const Vector3& b, float t) {
    return Vector3{ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
}

inline static Vector3 rotateAroundYAxis(const Vector3& point, float angleRad, Vector3 origin) {
    float s = sinf(angleRad);
    float c = cosf(angleRad);
    float x = point.x - origin.x;
    float z = point.z - origin.z;
    return Vector3{ origin.x + x * c - z * s, point.y, origin.z + x * s + z * c };
}

static void drawCharacterEyes(Vector3 headPos, float facing, Color irisCol, Color skin, const CharacterRenderCtx& ctx, float blinkAmount = 0.0f) {
    setCharacterMaterial(CHAR_MAT_EYE);
    bindCharacterRenderCtx(ctx);
    float eyeY = headPos.y + 0.02f;
    // Keep the eye assembly close to the spherical face surface. The old
    // centers sat well inside the head, so the skin mesh hid most of the eyes.
    Vector3 eyeL = {headPos.x + 0.29f * facing, eyeY, headPos.z - 0.075f};
    Vector3 eyeR = {headPos.x + 0.29f * facing, eyeY, headPos.z + 0.075f};
    float gazeOffsetZ = clampf(ctx.eyeForward.y, -0.25f, 0.25f) * 0.06f;
    Vector3 irisL = {eyeL.x + 0.029f * facing, eyeL.y, eyeL.z + gazeOffsetZ};
    Vector3 irisR = {eyeR.x + 0.029f * facing, eyeR.y, eyeR.z + gazeOffsetZ};
    Vector3 pupilL = {irisL.x + 0.014f * facing, irisL.y, irisL.z};
    Vector3 pupilR = {irisR.x + 0.014f * facing, irisR.y, irisR.z};
    
    // Eye whites (sclera)
    Color sclera = Color{238, 232, 224, 255};
    drawCharacterSphere(eyeL, 0.040f, sclera);
    drawCharacterSphere(eyeR, 0.040f, sclera);
    
    // Slightly smaller irises keep the eyes in proportion with the face.
    drawCharacterSphere(irisL, 0.020f, irisCol);
    drawCharacterSphere(irisR, 0.020f, irisCol);
    
    drawCharacterSphere(pupilL, 0.009f, BLACK);
    drawCharacterSphere(pupilR, 0.009f, BLACK);
    
    // Small forward-facing catchlights keep the gaze readable at gameplay scale.
    Color highlight = Color{255, 255, 255, 255};
    Vector3 hlL = {pupilL.x + 0.008f * facing, pupilL.y + 0.007f, pupilL.z - 0.006f};
    Vector3 hlR = {pupilR.x + 0.008f * facing, pupilR.y + 0.007f, pupilR.z - 0.006f};
    drawCharacterSphere(hlL, 0.0035f, highlight);
    drawCharacterSphere(hlR, 0.0035f, highlight);

    if (blinkAmount > 0.05f) {
        float blinkScale = clampf(blinkAmount, 0.0f, 1.0f);
        Color lidColor = Fade(skin, 0.90f * blinkScale);
        float lidHeight = 0.012f + blinkScale * 0.068f;
        setCharacterMaterial(CHAR_MAT_SKIN);
        bindCharacterRenderCtx(ctx);
        DrawCube(Vector3{eyeL.x, eyeL.y, eyeL.z}, 0.12f, lidHeight, 0.08f, lidColor);
        DrawCube(Vector3{eyeR.x, eyeR.y, eyeR.z}, 0.12f, lidHeight, 0.08f, lidColor);
    }
}

static void drawCharacterAccessoryBelt(const Vector3& waistPos, Color gear, const CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_GEAR);
    bindCharacterRenderCtx(ctx);
    DrawCube(Vector3{waistPos.x, waistPos.y, waistPos.z}, 0.45f, 0.16f, 0.14f, gear);
    DrawCube(Vector3{waistPos.x, waistPos.y - 0.06f, waistPos.z - 0.08f}, 0.12f, 0.10f, 0.08f, BLACK);
}

static void drawCharacterFoot(Vector3 anklePos, float forwardOffset, float heelHeight, Color suit, Color gear, const CharacterRenderCtx& ctx) {
    Vector3 footBase = {anklePos.x + forwardOffset, anklePos.y - 0.06f, anklePos.z};
    drawCharacterCylinderDetail(anklePos, Vector3{footBase.x, footBase.y + 0.04f, footBase.z}, 0.08f, 0.06f, suit, CHAR_MAT_CLOTH, ctx);
    setCharacterMaterial(CHAR_MAT_GEAR);
    bindCharacterRenderCtx(ctx);
    DrawCube(Vector3{footBase.x + 0.06f, footBase.y + 0.02f, footBase.z}, 0.16f, 0.08f, 0.30f, gear);
    DrawCube(Vector3{footBase.x - 0.04f, footBase.y + 0.02f, footBase.z}, 0.14f, 0.06f, 0.24f, BLACK);
}

static void drawCharacterHand(Vector3 wristPos, float handYaw, Color skin, Color suit, const CharacterRenderCtx& ctx) {
    Vector3 palm = {wristPos.x + cosf(handYaw) * 0.05f, wristPos.y - 0.04f, wristPos.z + sinf(handYaw) * 0.05f};
    drawCharacterSphereDetail(palm, 0.065f, skin, CHAR_MAT_SKIN, ctx);
    drawCharacterCylinderDetail(wristPos, palm, 0.06f, 0.05f, skin, CHAR_MAT_SKIN, ctx);
    setCharacterMaterial(CHAR_MAT_CLOTH);
    bindCharacterRenderCtx(ctx);
    DrawCube(Vector3{wristPos.x, wristPos.y - 0.07f, wristPos.z}, 0.08f, 0.04f, 0.12f, suit);
}

static void drawCharacterLimb(Vector3 start, Vector3 center, Vector3 end, float radiusStart, float radiusCenter, float radiusEnd, Color skin, Color suit, const CharacterRenderCtx& ctx) {
    drawCharacterCylinderDetail(start, center, radiusStart, radiusCenter, suit, CHAR_MAT_CLOTH, ctx);
    drawCharacterCylinderDetail(center, end, radiusCenter, radiusEnd, skin, CHAR_MAT_SKIN, ctx);
    drawCharacterSphereDetail(center, radiusCenter, suit, CHAR_MAT_CLOTH, ctx);
}

static void drawCharacterShoulders(Vector3 chestPos, float shoulderWidth, Color suit, Color gear, const CharacterRenderCtx& ctx) {
    drawCharacterSphereDetail(Vector3{chestPos.x, chestPos.y + 0.02f, chestPos.z - shoulderWidth}, 0.18f, suit, CHAR_MAT_CLOTH, ctx);
    drawCharacterSphereDetail(Vector3{chestPos.x, chestPos.y + 0.02f, chestPos.z + shoulderWidth}, 0.18f, suit, CHAR_MAT_CLOTH, ctx);
    setCharacterMaterial(CHAR_MAT_GEAR);
    bindCharacterRenderCtx(ctx);
    DrawCube(Vector3{chestPos.x, chestPos.y, chestPos.z}, 0.40f, 0.18f, shoulderWidth * 1.8f, gear);
}

static void drawCharacterFace(Vector3 headPos, float facing, Color skin, Color hair, const CharacterRenderCtx& ctx) {
    Vector3 noseBase = { headPos.x + 0.265f * facing, headPos.y - 0.012f, headPos.z };
    Vector3 noseTip = { headPos.x + 0.337f * facing, headPos.y - 0.035f, headPos.z };
    setCharacterMaterial(CHAR_MAT_SKIN);
    bindCharacterRenderCtx(ctx);
    DrawCylinderEx(noseBase, noseTip, 0.025f, 0.015f, 10, skin);
    DrawSphere(noseTip, 0.019f, skin);
    DrawSphere(Vector3{headPos.x - 0.015f * facing, headPos.y, headPos.z - 0.26f}, 0.045f, skin);
    DrawSphere(Vector3{headPos.x - 0.015f * facing, headPos.y, headPos.z + 0.26f}, 0.045f, skin);

    Color brow = Color{(unsigned char)(hair.r * 0.42f), (unsigned char)(hair.g * 0.42f), (unsigned char)(hair.b * 0.42f), 255};
    drawCharacterCylinderDetail(Vector3{headPos.x + 0.294f * facing, headPos.y + 0.085f, headPos.z - 0.13f},
                                Vector3{headPos.x + 0.294f * facing, headPos.y + 0.085f, headPos.z - 0.04f},
                                0.008f, 0.009f, brow, CHAR_MAT_HAIR, ctx);
    drawCharacterCylinderDetail(Vector3{headPos.x + 0.294f * facing, headPos.y + 0.085f, headPos.z + 0.04f},
                                Vector3{headPos.x + 0.294f * facing, headPos.y + 0.085f, headPos.z + 0.13f},
                                0.009f, 0.008f, brow, CHAR_MAT_HAIR, ctx);

    Color mouth = Color{(unsigned char)(skin.r * 0.58f), (unsigned char)(skin.g * 0.48f), (unsigned char)(skin.b * 0.48f), 255};
    setCharacterMaterial(CHAR_MAT_SKIN);
    bindCharacterRenderCtx(ctx);
    DrawCylinderEx(Vector3{headPos.x + 0.302f * facing, headPos.y - 0.105f, headPos.z - 0.038f},
                   Vector3{headPos.x + 0.302f * facing, headPos.y - 0.105f, headPos.z + 0.038f},
                   0.005f, 0.005f, 6, mouth);
}

static void drawCharacterHelmetTone(Vector3 headPos, Color gear, const CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_GEAR);
    bindCharacterRenderCtx(ctx);
    DrawSphere(Vector3{headPos.x, headPos.y + 0.14f, headPos.z}, 0.28f, gear);
}

static void drawCharacterHairCap(Vector3 headPos, Color hair, const CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_HAIR);
    bindCharacterRenderCtx(ctx);
    DrawSphere(Vector3{headPos.x, headPos.y + 0.20f, headPos.z}, 0.31f, hair);
}

static void drawCharacterChestPlate(Vector3 chestPos, float chestScale, Color suit, Color trim, const CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_CLOTH);
    bindCharacterRenderCtx(ctx);
    DrawCube(Vector3{chestPos.x, chestPos.y, chestPos.z}, 0.44f * chestScale, 0.42f * chestScale, 0.28f * chestScale, suit);
    setCharacterMaterial(CHAR_MAT_GEAR);
    bindCharacterRenderCtx(ctx);
    DrawCube(Vector3{chestPos.x, chestPos.y - 0.06f, chestPos.z - 0.1f}, 0.24f * chestScale, 0.08f, 0.10f, trim);
}

static void drawCharacterHipArmor(Vector3 hipPos, float hipScale, Color suit, Color trim, const CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_CLOTH);
    bindCharacterRenderCtx(ctx);
    DrawCube(Vector3{hipPos.x, hipPos.y, hipPos.z}, 0.38f * hipScale, 0.18f, 0.28f * hipScale, suit);
    setCharacterMaterial(CHAR_MAT_GEAR);
    bindCharacterRenderCtx(ctx);
    DrawCube(Vector3{hipPos.x, hipPos.y - 0.06f, hipPos.z}, 0.30f * hipScale, 0.12f, 0.18f * hipScale, trim);
}

static void drawHairStrands3D(const std::vector<HairStrand>& strands, Color hairCol,
                              Vector3 headPos, bool keepFaceClear) {
    if (strands.empty()) return;
    float viewX = gCamPos.x - headPos.x;
    float viewZ = gCamPos.z - headPos.z;
    float viewLength = sqrtf(viewX * viewX + viewZ * viewZ);
    if (viewLength > 0.001f) {
        viewX /= viewLength;
        viewZ /= viewLength;
    }
    setCharacterMaterial(CHAR_MAT_HAIR);
    for (size_t i = 0; i < strands.size(); ++i) {
        const HairStrand& s = strands[i];
        float towardViewer = (s.root.x - headPos.x) * viewX + (s.root.z - headPos.z) * viewZ;
        if (keepFaceClear && towardViewer > 0.035f) continue;
        float depthFade = clampf(1.0f - (float)(i % 5) * 0.06f, 0.55f, 1.0f);
        Color strandCol = Fade(hairCol, depthFade);
        drawCharacterCylinder(s.root, s.tip, s.radius, s.radius * 0.55f, 5, strandCol);
        // Deep opacity shadowing along root
        DrawSphere(s.root, s.radius * 1.6f, Fade(BLACK, 0.18f));
    }
}

static CharacterRenderCtx makeCharacterRenderCtx(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor, Vector3 headPos) {
    CharacterRenderCtx ctx;
    float previewFill = (gGame.phase == Phase::Customization) ? 0.50f : -0.3f;
    ctx.lightDir = Vector3{sunX, (sunY > 0.0f ? sunY : -sunY), previewFill};
    ctx.viewPos = Vector3{gCamPos.x, gCamPos.y, gCamPos.z};
    ctx.dayFactor = dayFactor;
    ctx.sweatAmount = clampf((r.heartRate - 100.0f) / 80.0f, 0.0f, 1.0f);
    ctx.bloodFlow = clampf((r.heartRate - 70.0f) / 90.0f, 0.0f, 1.0f);
    ctx.pupilLight = clampf(dayFactor * 0.85f + (1.0f - dayFactor) * 0.25f, 0.0f, 1.0f);
    ctx.fabricType = outfitToFabricType(r.outfitStyle);
    float lookZ = clampf(r.velocity.z * 0.04f, -0.25f, 0.25f);
    ctx.eyeForward = Vector3{r.facing * 0.92f, lookZ, 0.0f};
    ctx.headPos = headPos;
    (void)skyColor;
    return ctx;
}

static void drawCharacterSkinPart(Vector3 pos, float radius, Color skin, CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_SKIN);
    bindCharacterRenderCtx(ctx);
    drawCharacterSphere(pos, radius, skin);
}

static void drawCharacterFaceVolume(Vector3 pos, float radius, Color skin, CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_SKIN);
    bindCharacterRenderCtx(ctx);
    // The face is viewed close-up more often than other body primitives.
    DrawSphereEx(pos, radius, 24, 24, skin);
}

static void drawCharacterClothPart(Vector3 pos, float radius, Color cloth, CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_CLOTH);
    bindCharacterRenderCtx(ctx);
    drawCharacterSphere(pos, radius, cloth);
}

static void drawCharacterClothCylinder(Vector3 a, Vector3 b, float r0, float r1, Color cloth, CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_CLOTH);
    bindCharacterRenderCtx(ctx);
    drawCharacterCylinder(a, b, r0, r1, 10, cloth);
}

static void drawCharacterSkinCylinder(Vector3 a, Vector3 b, float r0, float r1, Color skin, CharacterRenderCtx& ctx) {
    setCharacterMaterial(CHAR_MAT_SKIN);
    bindCharacterRenderCtx(ctx);
    drawCharacterCylinder(a, b, r0, r1, 8, skin);
}

static void drawCharacterGearPart(Vector3 pos, float radius, Color gear) {
    setCharacterMaterial(CHAR_MAT_GEAR);
    drawCharacterSphere(pos, radius, gear);
}

static void drawCharacterGearCube(Vector3 pos, float w, float h, float d, Color gear) {
    setCharacterMaterial(CHAR_MAT_GEAR);
    DrawCube(pos, w, h, d, gear);
}

static void drawCharacterArmAdvanced(Vector3 jointPos, int side, float swingAngle, Color skin, Color suit, Color gear, Color neon, float glowStrength, CharacterRenderCtx& ctx) {
    float angleRad = swingAngle * DEG2RAD;
    float segLen = 0.38f;
    Vector3 elbowPos = {jointPos.x + std::sin(angleRad) * segLen, jointPos.y - std::cos(angleRad) * segLen, jointPos.z + side * 0.04f};
    Vector3 handPos = {elbowPos.x + std::sin(angleRad * 1.2f) * (segLen * 0.9f), elbowPos.y - std::cos(angleRad * 1.2f) * (segLen * 0.9f), elbowPos.z};
    drawCharacterGearPart(jointPos, 0.14f, gear);
    drawCharacterClothCylinder(jointPos, elbowPos, 0.11f, 0.09f, suit, ctx);
    drawCharacterSkinCylinder(elbowPos, handPos, 0.09f, 0.07f, skin, ctx);
    drawCharacterGearPart(elbowPos, 0.10f, gear);
    drawCharacterGearPart(handPos, 0.09f, gear);
    drawNeonTube3D(jointPos, elbowPos, 0.026f, neon, glowStrength * 0.82f);
    drawNeonTube3D(elbowPos, handPos, 0.022f, neon, glowStrength * 0.78f);
}

static void drawCharacterLegAdvanced(Vector3 jointPos, int side, float strideAngle, Vector3 footTarget, Color suit, Color gear, float heightScale, Color neon, float glowStrength, CharacterRenderCtx& ctx) {
    float angleRad = strideAngle * DEG2RAD;
    float segLen = 0.48f * heightScale;
    Vector3 kneePos = {jointPos.x + std::sin(angleRad) * segLen * 0.82f, jointPos.y - std::cos(angleRad) * segLen * 0.86f, jointPos.z};
    Vector3 footPos = footTarget;
    float toeOffset = side * 0.05f;
    footPos.x += toeOffset;
    footPos.y += 0.02f; // keep the foot just above the ground contact plane for stylized animation
    drawCharacterClothCylinder(jointPos, kneePos, 0.18f, 0.14f, suit, ctx);
    drawCharacterClothCylinder(kneePos, footPos, 0.14f, 0.11f, suit, ctx);
    drawCharacterGearPart(kneePos, 0.15f, gear);
    drawCharacterFoot(Vector3{footPos.x - toeOffset * 0.5f, footPos.y + 0.08f, footPos.z}, side * 0.08f, 0.05f, suit, gear, ctx);
    drawNeonTube3D(jointPos, kneePos, 0.030f, neon, glowStrength * 0.78f);
    drawNeonTube3D(kneePos, footPos, 0.026f, neon, glowStrength * 0.82f);
}

static void updateRunnerCharacterSystems(const Runner& r, std::vector<HairStrand>& hairStrands, Vector3 headPos, float scale, float dt) {
    updateCharacterHairPhysics(r, hairStrands, headPos, scale, dt);
}

// ============================================================================
