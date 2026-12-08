#include "SkylineGame.h"

void SkylineGame::addObstacleOnSurface(float x, float z, float width, float depth, float height, COLORREF color, COLORREF trim, bool climbable, const std::string& kind) {
    float base = 0.0f;
    if (roofAt(x, z, base)) {
        gObstacles.push_back(Obstacle{x, z, width, depth, base, base + height, color, trim, climbable, kind});
    }
}

void SkylineGame::spawnPlane(float x, float z, float speed) {
    Plane plane;
    plane.position = Vec3{x, 35.0f + ((int)(x * 7) % 8), z};
    plane.velocity = Vec3{speed, 0.0f, 0.0f};
    plane.rotation = 0.0f; plane.scale = 2.5f + (float)((int)(x * 13) % 2);
    plane.fuselage = rgb(220, 220, 230); plane.wing = rgb(180, 180, 190); plane.active = true;
    gPlanes.push_back(plane);
}

void SkylineGame::spawnPowerUp(float x, float z, const std::string& type) {
    PowerUp power; power.position = Vec3{x, 0.0f, z};
    if (roofAt(x, z, power.position.y)) power.position.y += 3.5f;
    power.type = type; power.collected = false; power.rotation = 0.0f;
    gPowerUps.push_back(power);
}

void SkylineGame::spawnEnergyDrink(float x, float z) {
    EnergyDrink drink; drink.position = Vec3{x, 0.0f, z};
    if (roofAt(x, z, drink.position.y)) drink.position.y += 2.8f;
    drink.collected = false; drink.rotation = 0.0f;
    gEnergyDrinks.push_back(drink);
}

void SkylineGame::spawnDrone(float x, float z, float radius, float speed, bool isPolice, bool isBoss) {
    Drone d;
    float base = 0.0f;
    roofAt(x, z, base);
    d.anchor = Vec3{x, base + 5.0f, z};
    d.position = d.anchor;
    d.angle = (float)(rand() % 360) * 0.0174f;
    d.isPolice = isPolice;
    d.isBoss = isBoss;
    d.speed = speed;
    d.radius = radius;
    d.fireTimer = (float)(rand() % 20) / 10.0f;
    d.isFiring = false;
    d.laserTarget = {0,0,0};
    d.isFiringSecondary = false;
    d.laserTargetSecondary = {0,0,0};
    gDrones.push_back(d);
}

void SkylineGame::spawnCitizen(float x, float z, float height) {
    Citizen c;
    float base = height;
    if (base < -900.0f) roofAt(x, z, base);
    if (base > -900.0f) {
        c.position = Vec3{x, base, z};
        c.bob = (float)(rand() % 100) / 10.0f;
        c.body = rand() % BODY_COUNT;
        c.hair = rand() % HAIR_COUNT;
        c.outfit = rand() % OUTFIT_COUNT;
    c.hairCol = getPresetColor(rand() % COLOR_COUNT);
    c.outfitCol = getPresetColor(rand() % COLOR_COUNT);
        gCitizens.push_back(c);
    }
}

void SkylineGame::spawnExplosion(Vec3 pos, COLORREF color) {
    for (int i = 0; i < 20; ++i) {
        Particle p;
        p.position = pos;
        p.velocity = Vec3{(float)(rand() % 100 - 50) * 0.15f, (float)(rand() % 100 - 30) * 0.15f, (float)(rand() % 100 - 50) * 0.15f};
        p.life = 0.6f + (float)(rand() % 100) * 0.005f;
        p.color = color;
        p.active = true;
        gParticles.push_back(p);

    }
}

void SkylineGame::triggerNearMiss(Runner& runner) {
    gNearMissTimer = 0.45f;
    gGame.flow += 8.0f;
    gGame.flowCombo++;
    runner.focus += 12.0f;
    spawnExplosion(add(runner.position, Vec3{0, 1.0f, 0}), rgb(120, 220, 255));
    gGame.screenShake += 0.35f;
}

void SkylineGame::performSyncLeap() {
    Runner& a = gGame.naya;
    Runner& b = gGame.sol;

    if (!a.grounded || !b.grounded) return;

    a.velocity.y = 15.0f;
    b.velocity.y = 15.0f;
    a.velocity.x += 8.0f;
    b.velocity.x += 8.0f;
    a.grounded = false;
    b.grounded = false;

    gGame.sync += 15.0f;
    gGame.flow += 20.0f;
    gBoostFOV = 0.62f;

    spawnExplosion(a.position, rgb(255, 120, 220));
    spawnExplosion(b.position, rgb(120, 255, 220));

    gGame.message = "SYNC LEAP!";
    triggerChemistryDialogue("TOGETHER!", RGB(255, 255, 255));
    gGame.messageTimer = 1.2f;
}

// ============================================================================
// FLYING KITE GUIDE UPDATE
// ============================================================================
void SkylineGame::resetKite() {
    gKite.position = Vec3{ -4.0f, 6.0f, 0.0f };
    gKite.velocity = Vec3{ 17.5f, 0.0f, 0.0f };
    gKite.swayTime = 0.0f;
    gKite.tailSegments.clear();
    for (int i = 0; i < 8; ++i) {
        gKite.tailSegments.push_back(gKite.position);
    }
}

void SkylineGame::updateKite(float dt) {
    gKite.swayTime += dt;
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
        gParticles.push_back(p);
    }
}

// ============================================================================
// GAME PROGRESSION & CONFIGURATION
// ============================================================================
void SkylineGame::saveProgression() {
    FILE* f = fopen("progression.dat", "wb");
    if (f) {
        fwrite(gGame.levelCompleted, sizeof(gGame.levelCompleted), 1, f);
        fwrite(gGame.taskCompleted, sizeof(gGame.taskCompleted), 1, f);
        fwrite(&gGame.tokens, sizeof(gGame.tokens), 1, f);
        fwrite(gGame.upgrades, sizeof(gGame.upgrades), 1, f); // Save upgrades

        // Save ghost data
        for (int s = 0; s < 3; ++s) {
            for (int l = 0; l < 10; ++l) {
                fwrite(&gGhostRuns[s][l].bestTime, sizeof(float), 1, f);
                size_t frameCount = gGhostRuns[s][l].frames.size();
                fwrite(&frameCount, sizeof(size_t), 1, f);
                if (frameCount > 0) {
                    fwrite(gGhostRuns[s][l].frames.data(), sizeof(GhostFrame), frameCount, f);
                }
            }
        }
        fclose(f);
    }
}

void SkylineGame::loadProgression() {
    FILE* f = fopen("progression.dat", "rb");
    for (int s = 0; s < 3; ++s) {
        for (int l = 0; l < 10; ++l) {
            gGhostRuns[s][l].bestTime = 999999.0f;
        }
    }
    if (f) {
        fread(gGame.levelCompleted, sizeof(gGame.levelCompleted), 1, f);
        fread(gGame.taskCompleted, sizeof(gGame.taskCompleted), 1, f);
        fread(&gGame.tokens, sizeof(int), 1, f);
        fread(gGame.upgrades, sizeof(gGame.upgrades), 1, f);
        for (int s = 0; s < 3; ++s) {
            for (int l = 0; l < 10; ++l) {
                if (fread(&gGhostRuns[s][l].bestTime, sizeof(float), 1, f) != 1) goto done;
                size_t frameCount = 0;
                if (fread(&frameCount, sizeof(size_t), 1, f) != 1) goto done;
                if (frameCount > 0 && frameCount < 100000) {
                    gGhostRuns[s][l].frames.resize(frameCount);
                    fread(gGhostRuns[s][l].frames.data(), sizeof(GhostFrame), frameCount, f);
                }
            }
        }
        done:
        fclose(f);
    } else {
        memset(gGame.levelCompleted, 0, sizeof(gGame.levelCompleted));
        memset(gGame.taskCompleted, 0, sizeof(gGame.taskCompleted));
        gGame.tokens = 0;
        memset(gGame.upgrades, 0, sizeof(gGame.upgrades));
    }
}

bool SkylineGame::isSeasonUnlocked(int season) {
    if (season == 0) return true;
    int prevSeason = season - 1;
    for (int i = 0; i < 10; ++i) {
        if (LEVEL_DEFS[prevSeason][i].name == "") break;
        if (!gGame.taskCompleted[prevSeason][i]) return false;
    }
    return true;
}

void SkylineGame::setupCourse() {
    gBuildings.clear(); gObstacles.clear(); gClouds.clear(); gBackdrop.clear(); gTokens.clear(); gCheckpoints.clear(); gTrees.clear(); gRooftopDetails.clear(); gDragons.clear();
    gPlanes.clear(); gFlyingCars.clear(); gBirds.clear(); gPowerUps.clear(); gEnergyDrinks.clear(); gDrones.clear(); gCitizens.clear();
    gMovingPlatforms.clear(); gPuddles.clear();
    gHackTerminals.clear();
    
    gSun.position = Vec3{50.0f, 45.0f, -12.0f}; gSun.radius = 8.5f; gSun.intensity = 1.0f;

    float finishX = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
    COLORREF theme = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].themeColor;

    gGame.loadedChunks.clear();
    gGame.openWorldMode = (LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].name == "Open District");
    if (gGame.openWorldMode) {
        gGame.gtaMode = true; 
        setupGTAWorld();
    }

    struct TempBuilding { float x; float z; float width; float depth; float top; COLORREF color; COLORREF trim; };
    std::vector<TempBuilding> presetBuildings = {
        {0.0f, 0.0f, 30.0f, 16.0f, 0.0f, rgb(43, 61, 78), rgb(117, 217, 255)},
        {36.0f, 3.0f, 23.0f, 15.0f, 3.6f, rgb(52, 67, 89), rgb(255, 200, 90)},
        {68.0f, -2.5f, 25.0f, 14.0f, 7.4f, rgb(39, 51, 74), rgb(255, 95, 136)},
        {101.0f, -4.0f, 20.0f, 14.5f, 3.2f, rgb(57, 65, 89), rgb(36, 210, 194)},
        {134.0f, 2.0f, 29.0f, 17.0f, 8.8f, rgb(37, 59, 71), rgb(255, 200, 90)},
        {174.0f, 5.0f, 24.0f, 16.0f, 4.2f, rgb(59, 67, 84), rgb(117, 217, 255)},
        {213.0f, -3.0f, 28.0f, 15.5f, 7.8f, rgb(44, 58, 74), rgb(255, 95, 136)},
        {252.0f, 1.0f, 24.0f, 15.0f, 12.4f, rgb(37, 57, 75), rgb(36, 210, 194)},
        {288.0f, -6.0f, 23.0f, 16.0f, 5.0f, rgb(58, 63, 82), rgb(255, 200, 90)},
        {328.0f, 0.0f, 36.0f, 18.0f, 10.0f, rgb(43, 61, 78), rgb(117, 217, 255)},
        {370.0f, 4.0f, 20.0f, 20.0f, 15.0f, rgb(30, 40, 60), rgb(255, 255, 255)},
        {410.0f, -2.0f, 35.0f, 18.0f, 8.0f, rgb(40, 30, 50), rgb(200, 100, 255)},
        {455.0f, 5.0f, 25.0f, 25.0f, 20.0f, rgb(20, 50, 40), rgb(100, 255, 150)},
        {500.0f, 0.0f, 40.0f, 20.0f, 12.0f, rgb(50, 45, 30), rgb(255, 200, 50)},
        {550.0f, -2.0f, 40.0f, 25.0f, 5.0f, rgb(10, 10, 20), rgb(0, 255, 255)},
        {600.0f, 4.0f, 35.0f, 20.0f, 8.0f, rgb(15, 10, 25), rgb(255, 0, 255)},
        {650.0f, 0.0f, 45.0f, 30.0f, 2.0f, rgb(10, 15, 20), rgb(0, 255, 100)},
        {710.0f, 5.0f, 40.0f, 20.0f, 15.0f, rgb(20, 10, 10), rgb(255, 50, 50)},
        {750.0f, 0.0f, 20.0f, 20.0f, 25.0f, rgb(30, 30, 40), rgb(200, 200, 200)},
        {790.0f, 3.0f, 20.0f, 20.0f, 38.0f, rgb(20, 20, 30), rgb(255, 255, 255)},
        {830.0f, -2.0f, 20.0f, 20.0f, 50.0f, rgb(25, 25, 40), rgb(180, 200, 255)},
        {875.0f, 4.0f, 25.0f, 20.0f, 40.0f, rgb(30, 30, 50), rgb(255, 100, 255)},
        {940.0f, 0.0f, 60.0f, 30.0f, 30.0f, rgb(40, 40, 60), rgb(100, 255, 200)}
    };

    bool hasEndBuilding = false;
    for (const auto& pb : presetBuildings) {
        if (!gGame.openWorldMode && pb.x < finishX + 45.0f) {
            int textureType = rand() % 3; // 0: default, 1: brick, 2: concrete
            gBuildings.push_back(Building{pb.x, pb.z, pb.width, pb.depth, pb.top, pb.color, theme, textureType});
            if (std::fabs(pb.x - finishX) < 30.0f) hasEndBuilding = true;

            // Generate puddles for Season 1 (Rainy)
            if (gGame.currentSeason == 1 && rand() % 100 < 38 && pb.x > 30.0f) {
                gPuddles.push_back(Puddle{{pb.x + (float)(rand()%10-5), pb.top + 0.02f, pb.z + (float)(rand()%8-4)}, 2.2f + (float)(rand()%4)});
            }
            
            // Procedural Rooftop Detail Objects
            if (pb.width > 15.0f && rand() % 100 < 60) {
                int count = 1 + rand() % 2;
                for (int d = 0; d < count; d++) {
                    float dx = pb.x + (float)(rand() % (int)pb.width - pb.width*0.5f) * 0.8f;
                    float dz = pb.z + (float)(rand() % (int)pb.depth - pb.depth*0.5f) * 0.8f;
                    gRooftopDetails.push_back(RooftopDetail{Vec3{dx, pb.top, dz}, rand() % 4, (float)(rand() % 360)});
                }
            }
        }
    }
    
    if (!gGame.openWorldMode && !hasEndBuilding) {
        gBuildings.push_back(Building{finishX, 0.0f, 60.0f, 20.0f, 5.0f, rgb(43, 61, 78), theme});
        gBuildings.back().textureType = rand() % 3; // Assign a texture type to the dynamically added building
    } 

    struct TempPlatform { float x; float z; float width; float depth; float top; float startX, endX; float startZ, endZ; float speed; float timeOffset; COLORREF color; COLORREF trim; bool isCyber; };
    std::vector<TempPlatform> presetPlatforms = {
        {580.0f, 0.0f, 8.0f, 8.0f, 9.0f, 570.0f, 595.0f, 0.0f, 0.0f, 1.2f, 0.0f, rgb(0, 10, 10), rgb(0, 255, 255), true},
        {625.0f, 5.0f, 10.0f, 6.0f, 12.0f, 625.0f, 625.0f, -6.0f, 6.0f, 1.5f, 1.5f, rgb(10, 0, 10), rgb(255, 0, 255), true},
        {680.0f, -4.0f, 12.0f, 12.0f, 6.0f, 670.0f, 700.0f, -4.0f, -4.0f, 1.0f, 3.0f, rgb(0, 10, 5), rgb(0, 255, 100), true}
    };
    for (const auto& p : presetPlatforms) {
        if (p.x < finishX - 10.0f) {
            gMovingPlatforms.push_back(MovingPlatform{p.x, p.z, p.width, p.depth, p.top, p.startX, p.endX, p.startZ, p.endZ, p.speed, p.timeOffset, p.color, theme, p.isCyber});
        }
    }

    // Spawn Bird Flocks
    for (int i = 0; i < 5; i++) {
        float fx = (float)(i * 200 + rand() % 100);
        for (int j = 0; j < 6; j++) {
            Bird b;
            b.position = Vec3{ fx + (float)(rand() % 20), 40.0f + (float)(rand() % 20), (float)(rand() % 20 - 10) };
            b.velocity = Vec3{ 5.0f + (float)(rand() % 5), 0.0f, 0.0f };
            b.flap = (float)(rand() % 100); b.scale = 0.2f + (float)(rand() % 20) * 0.01f; b.color = rgb(245, 245, 245);
            gBirds.push_back(b);
        }
    }

    for (int i = 0; i < 12; i++) {
        float dx = (float)(i * 80);
        if (dx < finishX + 100.0f) {
            Dragon d;
            d.position = Vec3{ dx, 22.0f + (float)(rand() % 25), (float)(rand() % 40 - 20) };
            d.velocity = Vec3{ (float)(rand() % 6 + 12), 0, 0 };
            d.flapPhase = (float)(rand() % 100);
            d.fireTimer = (float)(rand() % 30) * 0.1f;
            d.active = true;
            gDragons.push_back(d);
        }
    }

    for (int i = 0; i < 60; i++) {
        float tx = (float)(i * 18);
        if (tx < finishX - 10.0f) {
            float tz = (i % 2 == 0) ? -7.2f : 7.2f;
            float top = 0.0f;
            if (roofAt(tx, tz, top)) {
                Tree tree;
                tree.position = {tx, top, tz};
                tree.height = 7.0f + (rand() % 100) * 0.06f;
                tree.trunkWidth = 0.4f;
                tree.canopyRadius = 2.0f + (rand() % 100) * 0.01f;
                tree.trunkColor = rgb(80, 50, 35);
                tree.leafColor = rgb(30, 110 + (rand() % 40), 40);
                gTrees.push_back(tree);
            }
        }
    }

    for (int i = 0; i < 24; ++i) {
        float x = (float)(rand() % 1600 - 400);
        float z = 60.0f + (float)(rand() % 200);
        float y = 35.0f + (float)(rand() % 40);
        gClouds.push_back(Cloud{ Vec3{x, y, z}, 20.0f + rand() % 30, 8.0f + rand() % 15, 2.0f + (rand() % 100) * 0.04f });
    }

    auto addJumpPad = [this](float x, float z, float width, float depth) {
        float base = 0.0f;
        if (roofAt(x, z, base)) {
            gObstacles.push_back(Obstacle{x, z, width, depth, base, base + 0.4f, rgb(0, 255, 255), rgb(255, 255, 255), true, "jump_pad"});
        }
    };
    if (335.0f < finishX - 10.0f) addJumpPad(335.0f, 0.0f, 6.0f, 6.0f);
    if (535.0f < finishX - 10.0f) addJumpPad(535.0f, 0.0f, 8.0f, 8.0f);
    if (830.0f < finishX - 10.0f) addJumpPad(830.0f, 3.0f, 5.0f, 5.0f);

    struct TempObstacle { float x; float z; float width; float depth; float height; COLORREF color; COLORREF trim; bool climbable; std::string kind; };
    std::vector<TempObstacle> presetObstacles = {
        {12.0f, -2.0f, 2.6f, 2.6f, 0.95f, rgb(28, 48, 62), theme, true, "vent"},
        {27.0f, 2.2f, 1.3f, 5.3f, 1.45f, rgb(20, 35, 48), theme, true, "billboard"},
        {39.0f, 1.0f, 4.2f, 1.6f, 0.72f, rgb(35, 54, 66), theme, true, "duct"},
        {56.0f, -4.5f, 2.0f, 2.6f, 1.75f, rgb(26, 40, 55), theme, true, "wall"},
        {75.0f, -2.5f, 4.5f, 1.3f, 0.55f, rgb(22, 37, 50), theme, true, "rail"},
        {82.5f, -1.8f, 3.3f, 2.0f, 0.68f, rgb(28, 48, 62), theme, true, "step"},
        {90.5f, -2.2f, 3.6f, 2.2f, 0.88f, rgb(31, 52, 67), theme, true, "step"},
        {98.5f, -3.0f, 3.9f, 2.5f, 1.07f, rgb(35, 54, 66), theme, true, "step"},
        {370.0f, 4.0f, 2.6f, 2.6f, 3.25f, rgb(50, 50, 50), theme, false, "tower"},
        {455.0f, 5.0f, 5.2f, 1.3f, 0.98f, rgb(40, 60, 40), theme, true, "solar"},
        {550.0f, -4.0f, 2.6f, 2.6f, 1.95f, rgb(5, 5, 15), theme, true, "cyber_tower"},
        {650.0f, 8.0f, 9.7f, 1.3f, 0.78f, rgb(5, 15, 5), theme, true, "cyber_rail"},
        {790.0f, 3.0f, 12.0f, 2.0f, 1.5f, rgb(40, 40, 50), theme, true, "narrow_ledge"},
        {830.0f, -2.0f, 4.0f, 4.0f, 8.0f, rgb(10, 10, 10), theme, true, "needle_spire"}
    };
    for (const auto& obs : presetObstacles) {
        if (obs.x < finishX - 10.0f) {
            addObstacleOnSurface(obs.x, obs.z, obs.width, obs.depth, obs.height, obs.color, theme, obs.climbable, obs.kind);
        }
    }

    struct TempDrone { float x; float z; float radius; float speed; };
    std::vector<TempDrone> presetDrones = {
        {101.0f, -4.0f, 4.0f, 1.5f},
        {213.0f, -3.0f, 5.0f, 2.0f},
        {410.0f, -2.0f, 6.0f, 1.2f},
        {830.0f, -2.0f, 8.0f, 2.5f},
        {940.0f, 0.0f, 10.0f, 2.0f}
    };
    for (const auto& d : presetDrones) {
        if (d.x < finishX - 10.0f) {
            spawnDrone(d.x, d.z, d.radius, d.speed);
        }
    }

    // Industrial Pipes and Turbines for Season 3
    if (gGame.currentSeason == 2) {
        for (int i = 0; i < 20; i++) {
            float px = 30.0f + i * 45.0f;
            float top = 0;
            if (px < finishX && roofAt(px, 0, top)) {
                gRooftopDetails.push_back(RooftopDetail{Vec3{px, top, (float)(rand()%10-5)}, (rand()%2 == 0 ? 4 : 5), (float)(rand()%360)});
            }
        }
    }

    struct TempCitizen { float x; float z; };
    std::vector<TempCitizen> presetCitizens = {
        {36.0f, 5.0f},
        {134.0f, -1.0f},
        {252.0f, 3.0f},
        {370.0f, 6.0f}
    };
    for (const auto& c : presetCitizens) {
        if (c.x < finishX - 10.0f) {
            spawnCitizen(c.x, c.z);
        }
    }

    for (int i = 0; i < 60; ++i) {
        float x = -50.0f + i * 13.0f;
        if (x < finishX + 150.0f) {
            float z = 45.0f + (float)((i * 19) % 34);
            float width = 7.0f + (float)((i * 7) % 8); float depth = 7.0f + (float)((i * 5) % 8);
            float top = -18.0f + (float)((i * 11) % 16);
            COLORREF color = rgb(24 + (i % 4) * 8, 37 + (i % 5) * 7, 54 + (i % 3) * 9);
            gBackdrop.push_back(Building{x, z, width, depth, top, color, shade(color, 1.2f)});
        }
    }

    float tokenX[] = {10.0f, 34.0f, 51.0f, 70.0f, 89.0f, 111.0f, 133.0f, 153.0f, 175.0f, 197.0f, 216.0f, 237.0f, 253.0f, 274.0f, 292.0f, 321.0f, 750.0f, 790.0f, 830.0f, 875.0f};
    for (int i = 0; i < 20; ++i) {
        if (tokenX[i] < finishX - 10.0f) {
            float top = 0.0f; float z = (i % 3 == 0) ? 2.0f : ((i % 3 == 1) ? -2.5f : 5.0f);
            roofAt(tokenX[i], z, top);
            gTokens.push_back(Token{Vec3{tokenX[i], top + 4.1f + (i % 2) * 1.3f, z}, false});
        }
    }

    struct TempCheckpoint { float x; std::string label; };
    std::vector<TempCheckpoint> presetCheckpoints = {
        {56.0f, "Checkpoint 1"},
        {126.0f, "Checkpoint 2"},
        {202.0f, "Checkpoint 3"},
        {276.0f, "Checkpoint 4"},
        {410.0f, "Checkpoint 5"},
        {520.0f, "Enter Cyber District"},
        {630.0f, "Checkpoint 7"},
        {750.0f, "Ascending Pinnacle"},
        {860.0f, "Skyline Summit"}
    };
    for (const auto& pc : presetCheckpoints) {
        if (pc.x < finishX - 25.0f) {
            gCheckpoints.push_back(Checkpoint{pc.x, pc.label});
        }
    }
    gCheckpoints.push_back(Checkpoint{finishX, "Level Finish!"});
    
    if (48.0f < finishX - 10.0f) spawnPowerUp(48.0f, 0.0f, "speedboost");
    if (95.0f < finishX - 10.0f) spawnPowerUp(95.0f, 2.0f, "shield");
    
    for (int i = 1; i <= 10; ++i) {
        float drink_x = (float)(i * 50);
        if (i > 6) drink_x = 400.0f + (i - 6) * 120.0f;
        if (drink_x < finishX - 15.0f) {
            float drink_z = (i % 2 == 0) ? 3.0f : -3.0f;
            spawnEnergyDrink(drink_x, drink_z);
        }
    }
}

Runner SkylineGame::makeRunner(const std::string& name, const std::string& role, const std::string& ability, float x, float y, float z, COLORREF suit, COLORREF trim, COLORREF gear, COLORREF trail, COLORREF hair, COLORREF skin) {
    Runner runner;
    runner.name = name; runner.position = Vec3{x, y, z}; runner.velocity = Vec3{0.0f, 0.0f, 0.0f};
    runner.suit = suit; runner.trim = trim; runner.gear = gear; runner.trail = trail; runner.hair = hair; runner.skin = skin;
    runner.role = role; runner.ability = ability;
    runner.grounded = true; runner.dashReady = true; runner.dashTimer = 0.0f; runner.facing = 1.0f;
    runner.lastGrounded = 0.0f; runner.lastWall = -99.0f; runner.jumpBuffer = 0.0f; runner.landTimer = 0.0f;
    runner.vaultTimer = 0.0f; runner.abilityCooldown = 0.0f; runner.stamina = 100.0f; runner.focus = 50.0f;
    runner.airTime = 0.0f; runner.combo = 0; runner.wallSide = 0;
    runner.hydroplaneTimer = 0.0f;
    runner.airJumps = (name == "Sol" ? 1 : 0);
    runner.hitTimer = 0.0f;
    runner.weaponCooldown = 0.0f;
    runner.isFiringWeapon = false;
    runner.weaponTarget = {0.0f, 0.0f, 0.0f};
    
    if (name == "Naya") {
        runner.bodyType = BODY_ATHLETIC;
        runner.hairStyle = HAIR_BOB;
        runner.hairColor = COLOR_CRIMSON;
        runner.outfitStyle = OUTFIT_FULLSUIT;
        runner.outfitColor = COLOR_VIOLET;
    }
    return runner;
}

void SkylineGame::resetGame() {
    static bool firstLoad = true;
    if (firstLoad) {
        loadProgression();
        gGame.currentSeason = 0;
        gGame.currentLevel = 0;
        gGame.menuSelectedSeason = 0;
        gGame.menuSelectedLevel = 0;
        gGame.menuSelectedCharacter = 0;
        gGame.menuSkillSelectedStat = 0;
        gGame.ghostPlaybackTime = 0.0f;
        gGame.weatherIntensity = 0.0f;
        firstLoad = false;
    }

    setupCourse();
    resetKite();
    gParticles.clear();
    gGame.phase = Phase::Ready;
    gGame.naya = makeRunner("Naya", "speed runner", "Vault Boost", -8.0f, 1.0f, -1.6f, rgb(255, 95, 136), rgb(255, 200, 90), rgb(42, 26, 48), rgb(255, 149, 89), rgb(28, 21, 32), rgb(189, 127, 97));
    gGame.sol = makeRunner("Sol", "precision runner", "Anchor Step", -12.2f, 1.0f, 1.9f, rgb(36, 210, 194), rgb(117, 217, 255), rgb(20, 58, 64), rgb(105, 237, 255), rgb(74, 43, 26), rgb(143, 95, 75));
    gGame.lead = 0; gGame.sync = 64.0f; gGame.checkpoint = 0;
    gGame.flow = 1.0f;
    gGame.weatherIntensity = 0.0f;
    gGame.eventTimer = 5.0f;
    gGame.checkpointNaya = gGame.naya.position; gGame.checkpointSol = gGame.sol.position;
    gGame.chemistryChat = {"", 0.0f, 0};
    gGame.time = 0.0f; gGame.previousJump = false; gGame.previousDash = false; gGame.previousSwap = false;
    gGame.ghostPlaybackTime = 0.0f;
    gGame.previousSyncLeap = false; gGame.previousPause = false; gGame.previousRestart = false; gGame.previousEnter = false;
    gGame.isFPSMode = false;
    gGame.openWorldMode = false; gGame.gtaMode = false;
    gGame.wantedLevel = 0; gGame.openWorldTokens = 0;

    if (gGame.openWorldMode) {
        gGame.message = "OPEN DISTRICT - Free roam the city! Collect tokens to raise wanted level.";
    } else {
        gGame.message = "MISSION " + std::to_string(gGame.currentLevel + 1) + ": " + LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].name;
    }
    
    gGame.message = "MISSION " + std::to_string(gGame.currentLevel + 1) + ": " + LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].name;
    gGame.messageTimer = 5.0f; gGame.flowCombo = 0; gScore = 0;

    resetLevelStats();
    triggerChemistryDialogue("Naya: Ready to break some records?", RGB(255, 100, 200));
    gCurrentRunFrames.clear(); // Clear frames for current run
}

// ============================================================================
// GAMEPLAY UPDATES

