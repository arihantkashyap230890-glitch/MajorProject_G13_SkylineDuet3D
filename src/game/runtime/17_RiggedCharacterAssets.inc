// Optional skinned Naya/Sol assets. The existing procedural renderer remains
// available per character whenever an asset or required clip cannot load.
#include <cstring>
struct RiggedCharacterAsset {
    Model model = {0};
    ModelAnimation* animations = nullptr;
    int animationCount = 0;
    int stateClip[ANIM_COUNT] = {};
    bool ready = false;
};

static RiggedCharacterAsset gRiggedCharacters[2];

static const char* riggedClipNames[ANIM_COUNT] = {
    "idle", "walk", "run", "sprint", "jump", "fall", "land", "slide",
    "wallrun", "climb", "dodge", "victory"
};

static const char* riggedJointNames[] = {
    "Skyline_root", "Skyline_hips", "Skyline_spine", "Skyline_chest",
    "Skyline_neck", "Skyline_head", "Skyline_left_shoulder", "Skyline_left_elbow",
    "Skyline_left_wrist", "Skyline_left_hand", "Skyline_right_shoulder", "Skyline_right_elbow",
    "Skyline_right_wrist", "Skyline_right_hand", "Skyline_left_upper_leg", "Skyline_left_knee",
    "Skyline_left_ankle", "Skyline_left_foot", "Skyline_right_upper_leg", "Skyline_right_knee",
    "Skyline_right_ankle", "Skyline_right_foot"
};
static const int riggedJointParents[] = {
    -1, 0, 1, 2, 3, 4, 3, 6, 7, 8, 3, 10, 11, 12, 1, 14, 15, 16, 1, 18, 19, 20
};

static bool riggedModelMatchesSkeletonContract(const Model& model, const char* label) {
    const int expectedJointCount = (int)(sizeof(riggedJointNames) / sizeof(riggedJointNames[0]));
    if (model.boneCount != expectedJointCount || !model.bones) {
        LogError("[CharacterModel] %s rig does not match SkylineHumanoidV1 (%d joints required); using procedural renderer.\n",
                 label, expectedJointCount);
        return false;
    }

    for (int joint = 0; joint < expectedJointCount; ++joint) {
        if (std::strncmp(model.bones[joint].name, riggedJointNames[joint],
                         sizeof(model.bones[joint].name)) == 0 &&
            model.bones[joint].parent == riggedJointParents[joint]) continue;
        LogError("[CharacterModel] %s rig joint %d does not match SkylineHumanoidV1: expected %s parent %d, got %.*s parent %d; using procedural renderer.\n",
                 label, joint, riggedJointNames[joint], riggedJointParents[joint],
                 (int)sizeof(model.bones[joint].name), model.bones[joint].name,
                 model.bones[joint].parent);
        return false;
    }
    return true;
}

static bool riggedAnimationMatchesSkeleton(const Model& model, const ModelAnimation& animation,
                                           const char* label) {
    if (animation.boneCount != model.boneCount || !animation.bones) {
        LogError("[CharacterModel] %s clip '%s' has no compatible skeleton; ignoring clip.\n",
                 label, animation.name);
        return false;
    }
    for (int joint = 0; joint < model.boneCount; ++joint) {
        if (std::strncmp(animation.bones[joint].name, model.bones[joint].name,
                         sizeof(model.bones[joint].name)) == 0 &&
            animation.bones[joint].parent == model.bones[joint].parent) continue;
        LogError("[CharacterModel] %s clip '%s' joint %d does not match the rig skeleton; ignoring clip.\n",
                 label, animation.name, joint);
        return false;
    }
    return true;
}

static void releaseRiggedCharacter(RiggedCharacterAsset& asset) {
    if (asset.animations) {
        UnloadModelAnimations(asset.animations, asset.animationCount);
        asset.animations = nullptr;
        asset.animationCount = 0;
    }
    if (IsModelReady(asset.model)) {
        UnloadModel(asset.model);
        asset.model = Model{0};
    }
    asset.ready = false;
}

static bool loadRiggedCharacter(RiggedCharacterAsset& asset, const char* path, const char* label) {
    for (int i = 0; i < ANIM_COUNT; ++i) asset.stateClip[i] = -1;
    if (!FileExists(path)) {
        LogStartup("[CharacterModel] %s rig missing; using procedural renderer: %s\n", label, path);
        return false;
    }

    asset.model = LoadModel(path);
    if (!IsModelReady(asset.model) || asset.model.meshCount <= 0 || asset.model.boneCount <= 0) {
        LogError("[CharacterModel] %s rig could not be loaded; using procedural renderer.\n", label);
        if (IsModelReady(asset.model)) UnloadModel(asset.model);
        asset.model = Model{0};
        return false;
    }
    if (!riggedModelMatchesSkeletonContract(asset.model, label)) {
        UnloadModel(asset.model);
        asset.model = Model{0};
        return false;
    }

    asset.animations = LoadModelAnimations(path, &asset.animationCount);
    if (!asset.animations || asset.animationCount <= 0) {
        LogError("[CharacterModel] %s animation clips could not be loaded; using procedural renderer.\n", label);
        if (asset.animations) UnloadModelAnimations(asset.animations, asset.animationCount);
        asset.animations = nullptr;
        asset.animationCount = 0;
        UnloadModel(asset.model);
        asset.model = Model{0};
        return false;
    }

    for (int animationIndex = 0; animationIndex < asset.animationCount; ++animationIndex) {
        const ModelAnimation& animation = asset.animations[animationIndex];
        if (animation.frameCount <= 0 ||
            !riggedAnimationMatchesSkeleton(asset.model, animation, label)) continue;
        for (int state = 0; state < ANIM_COUNT; ++state) {
            if (std::strcmp(animation.name, riggedClipNames[state]) == 0) {
                asset.stateClip[state] = animationIndex;
                break;
            }
        }
    }

    const int requiredStates[] = { ANIM_IDLE, ANIM_RUN, ANIM_JUMP, ANIM_FALL, ANIM_LAND, ANIM_SLIDE };
    for (int i = 0; i < (int)(sizeof(requiredStates) / sizeof(requiredStates[0])); ++i) {
        if (asset.stateClip[requiredStates[i]] < 0) {
            LogError("[CharacterModel] %s rig is missing required '%s' clip; using procedural renderer.\n",
                     label, riggedClipNames[requiredStates[i]]);
            releaseRiggedCharacter(asset);
            return false;
        }
    }

    asset.ready = true;
    LogStartup("[CharacterModel] %s ready: %d meshes, %d joints, %d animation clips.\n",
               label, asset.model.meshCount, asset.model.boneCount, asset.animationCount);
    return true;
}

static void loadRiggedCharacterAssets() {
    loadRiggedCharacter(gRiggedCharacters[0],
        "assets/character_upgrade/rigged/naya_parkour_rigged.glb", "Naya");
    loadRiggedCharacter(gRiggedCharacters[1],
        "assets/character_upgrade/rigged/sol_parkour_rigged.glb", "Sol");
}

static void unloadRiggedCharacterAssets() {
    releaseRiggedCharacter(gRiggedCharacters[0]);
    releaseRiggedCharacter(gRiggedCharacters[1]);
}

static int riggedMaterialType(int materialIndex) {
    switch (materialIndex) {
        case 0: case 12: return CHAR_MAT_SKIN; // skin, lip
        case 9: case 10: case 11: return CHAR_MAT_EYE; // sclera, iris, pupil
        case 4: case 5: return CHAR_MAT_HAIR;
        case 2: case 6: case 7: case 8: return CHAR_MAT_GEAR;
        default: return CHAR_MAT_CLOTH;
    }
}

static Color riggedMaterialTint(int materialIndex, Color skin, Color suit, Color hair,
                                Color gear, Color trim, Color authoredTint) {
    switch (materialIndex) {
        case 0: return skin;
        case 1: return suit;
        case 3: case 13: case 14: return trim;
        case 2: case 6: case 7: case 8: return gear;
        case 4: case 5: return hair;
        default: return authoredTint;
    }
}

// The GLTF importer reserves material slot 0 for Raylib's default material;
// these scales are the authored glTF normalTexture.scale values for slots 0-14.
static float riggedMaterialNormalScale(int materialIndex) {
    static const float normalScales[] = {
        0.20f, 0.14f, 0.13f, 0.16f, 0.12f, 0.12f, 0.22f, 0.12f,
        0.16f, 0.05f, 0.08f, 0.03f, 0.05f, 0.15f, 0.15f
    };
    if (materialIndex < 0 || materialIndex >= (int)(sizeof(normalScales) / sizeof(normalScales[0]))) return 0.0f;
    return normalScales[materialIndex];
}

static int riggedFrameForRunner(const Runner& runner, const ModelAnimation& animation) {
    if (animation.frameCount <= 1) return 0;
    float normalized = 0.0f;
    switch (runner.animationState) {
        case ANIM_JUMP:
            normalized = clampf(runner.airTime / 0.60f, 0.0f, 1.0f);
            break;
        case ANIM_LAND:
            normalized = 1.0f - clampf(runner.landTimer / 0.40f, 0.0f, 1.0f);
            break;
        case ANIM_DODGE:
            normalized = 1.0f - clampf(runner.dashTimer / 0.36f, 0.0f, 1.0f);
            break;
        default: {
            float phase = runner.animationPhase * 1.8f;
            float cycle = phase / (2.0f * PI);
            normalized = cycle - std::floor(cycle);
            break;
        }
    }
    int frame = (int)std::floor(normalized * (animation.frameCount - 1));
    return (int)clampf((float)frame, 0.0f, (float)(animation.frameCount - 1));
}

static bool drawRiggedRunner(const Runner& runner, float x, float y, float z,
                             float facing, float heightScale, Color skyColor, float sunX, float sunY,
                             float dayFactor, Color skin, Color suit, Color hair,
                             Color gear, Color trim, Vector3 headPosition) {
    const int characterIndex = (runner.name == "Sol") ? 1 : 0;
    RiggedCharacterAsset& asset = gRiggedCharacters[characterIndex];
    if (!asset.ready) return false;

    int state = (gGame.phase == Phase::Customization) ? ANIM_IDLE : runner.animationState;
    if (state < 0 || state >= ANIM_COUNT) state = ANIM_IDLE;
    int clipIndex = asset.stateClip[state];
    if (clipIndex < 0) clipIndex = asset.stateClip[ANIM_IDLE];
    if (clipIndex < 0) return false;
    const ModelAnimation& animation = asset.animations[clipIndex];
    int animationFrame = (gGame.phase == Phase::Customization) ? 0 : riggedFrameForRunner(runner, animation);
    UpdateModelAnimation(asset.model, animation, animationFrame);

    float bodyWidth = 1.0f;
    switch (runner.bodyType) {
        case BODY_CURVY: bodyWidth = 1.22f; break;
        case BODY_SLIM: bodyWidth = 0.84f; break;
        case BODY_TALL: bodyWidth = 0.96f; break;
        default: break;
    }
    Vector3 modelScale = { bodyWidth, heightScale, 1.0f };
    float modelY = y;
    float yaw = (gGame.phase == Phase::Customization) ? 0.0f : (facing >= 0.0f ? 90.0f : -90.0f);
    Color hitTint = runner.hitTimer > 0.0f ? Color{255, 128, 128, 255} : WHITE;
    CharacterRenderCtx renderCtx = makeCharacterRenderCtx(
        runner, skyColor, sunX, sunY, dayFactor, headPosition);

    // Draw one material group at a time so the existing character shader can
    // retain per-surface skin, eye, cloth, hair, and gear lighting.
    for (int meshIndex = 0; meshIndex < asset.model.meshCount; ++meshIndex) {
        int materialIndex = asset.model.meshMaterial ? asset.model.meshMaterial[meshIndex] : 0;
        if (materialIndex < 0 || materialIndex >= asset.model.materialCount) continue;
        // Raylib places GLTF materials after its default material, so the
        // renderer's authored material tables use an index one lower.
        int characterMaterialIndex = materialIndex - 1;
        int materialType = riggedMaterialType(characterMaterialIndex);
        SetShaderValue(gCharacterShader, gCharLocs.materialType, &materialType, SHADER_UNIFORM_INT);
        bindCharacterRenderCtx(renderCtx);

        Material material = asset.model.materials[materialIndex];
        material.shader = gCharacterShader;
        Color authoredTint = material.maps ? material.maps[MATERIAL_MAP_DIFFUSE].color : WHITE;
        Color mapTint = riggedMaterialTint(characterMaterialIndex, skin, suit, hair, gear, trim, authoredTint);
        // These GLBs are authored as opaque characters; keep every face and
        // body surface opaque even if a tint source later carries alpha.
        mapTint.a = 255;
        if (material.maps) material.maps[MATERIAL_MAP_DIFFUSE].color = mapTint;

        float normalScale = riggedMaterialNormalScale(characterMaterialIndex);
        float roughness = material.maps ? material.maps[MATERIAL_MAP_ROUGHNESS].value : 0.55f;
        float metalness = material.maps ? material.maps[MATERIAL_MAP_METALNESS].value : 0.0f;
        int usePbrMaps = 1;
        SetShaderValue(gCharacterShader, gCharLocs.normalScale, &normalScale, SHADER_UNIFORM_FLOAT);
        SetShaderValue(gCharacterShader, gCharLocs.materialRoughness, &roughness, SHADER_UNIFORM_FLOAT);
        SetShaderValue(gCharacterShader, gCharLocs.materialMetalness, &metalness, SHADER_UNIFORM_FLOAT);
        SetShaderValue(gCharacterShader, gCharLocs.usePbrMaps, &usePbrMaps, SHADER_UNIFORM_INT);

        int onlyMaterial = 0;
        Model oneMesh = asset.model;
        oneMesh.meshCount = 1;
        oneMesh.meshes = &asset.model.meshes[meshIndex];
        oneMesh.materialCount = 1;
        oneMesh.materials = &material;
        oneMesh.meshMaterial = &onlyMaterial;
        DrawModelEx(oneMesh, Vector3{x, modelY, z}, Vector3{0.0f, 1.0f, 0.0f},
                    yaw, modelScale, hitTint);
    }
    int disablePbrMaps = 0;
    SetShaderValue(gCharacterShader, gCharLocs.usePbrMaps, &disablePbrMaps, SHADER_UNIFORM_INT);
    return true;
}
