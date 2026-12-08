// GAME LOGIC & PHYSICS
// ============================================================================
static bool surfaceAt(float x, float z, SurfaceHit& hit, float margin, int* platformIdx, int* obstacleIdx) {
    hit.found = false; hit.top = -1000.0f; hit.minX = hit.maxX = hit.minZ = hit.maxZ = 0.0f; hit.climbable = false;
    if (platformIdx) *platformIdx = -1;
    if (obstacleIdx) *obstacleIdx = -1;

    for (size_t i = 0; i < gBuildings.size(); ++i) {
        const Building& b = gBuildings[i];
        if (std::fabs(b.x - x) > b.width * 0.5f + margin + 2.0f || std::fabs(b.z - z) > b.depth * 0.5f + margin + 2.0f) continue;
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
        if (std::fabs(obs.x - x) > obs.width * 0.5f + margin + 2.0f || std::fabs(obs.z - z) > obs.depth * 0.5f + margin + 2.0f) continue;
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

static bool roofAt(float x, float z, float& top) {
    SurfaceHit hit;
    if (surfaceAt(x, z, hit, 0.0f)) { top = hit.top; return true; }
    top = -1000.0f; return false;
}

static bool landingSurfaceBetween(Vec3 previous, Vec3 current, float& top, int* platformIdx = nullptr, int* obstacleIdx = nullptr) {
    const int samples = 12; bool found = false; float best = -1000.0f;
    int bestP = -1, bestO = -1;
    for (int i = 0; i <= samples; ++i) {
        float t = (float)i / (float)samples;
        float x = lerpf(previous.x, current.x, t); float z = lerpf(previous.z, current.z, t);
        float y = lerpf(previous.y, current.y, t);
        SurfaceHit hit;
        int curP = -1, curO = -1;
        if (!surfaceAt(x, z, hit, 0.22f, &curP, &curO)) continue;
        // Test the runner at the same point along both axes of the sweep.
        // Using the frame's final Y for every horizontal sample could accept a
        // roof before the descending runner had actually reached its height.
        if (previous.y >= hit.top - 0.35f && y <= hit.top + 0.30f && y >= hit.top - 3.8f) {
            if (!found || hit.top > best) { found = true; best = hit.top; bestP = curP; bestO = curO; }
        }
    }
    if (found) {
        if (platformIdx) *platformIdx = bestP;
        if (obstacleIdx) *obstacleIdx = bestO;
    }
    top = best; return found;
}

static bool findMantleSurface(const Runner& runner, float& top, Vec3& snapPosition) {
    float ahead = runner.facing * 1.85f;
    for (int zi = -1; zi <= 1; ++zi) {
        float z = runner.position.z + zi * 0.7f;
        SurfaceHit hit;
        if (!surfaceAt(runner.position.x + ahead, z, hit, 0.18f)) continue;
        bool reachableHeight = hit.top > runner.position.y + 0.3f && hit.top < runner.position.y + 3.25f;
        bool atEdge = runner.position.x < hit.minX || runner.position.x > hit.maxX || runner.position.z < hit.minZ || runner.position.z > hit.maxZ;
        if (reachableHeight && atEdge && hit.climbable) {
            // Snap to the safe interior of the ledge, never its collision edge.
            // This avoids a mantle resolving inside geometry on narrow props.
            const float inset = 0.42f;
            float insetX = std::min(inset, (hit.maxX - hit.minX) * 0.25f);
            float insetZ = std::min(inset, (hit.maxZ - hit.minZ) * 0.25f);
            float safeX = clampf(runner.position.x + runner.facing * 1.2f, hit.minX + insetX, hit.maxX - insetX);
            float safeZ = clampf(z, hit.minZ + insetZ, hit.maxZ - insetZ);
            top = hit.top; snapPosition = Vec3{safeX, hit.top, safeZ}; return true;
        }
    }
    return false;
}

inline static bool sweptIntoBounds(Vec3 previous, Vec3 current, float minX, float maxX, float minZ, float maxZ, bool& crossedX, bool& crossedZ) {
    crossedX = false;
    crossedZ = false;
    float segmentMinZ = std::min(previous.z, current.z);
    float segmentMaxZ = std::max(previous.z, current.z);
    float segmentMinX = std::min(previous.x, current.x);
    float segmentMaxX = std::max(previous.x, current.x);

    crossedX = ((previous.x <= minX && current.x >= minX) || (previous.x >= maxX && current.x <= maxX)) &&
               segmentMaxZ >= minZ && segmentMinZ <= maxZ;
    crossedZ = ((previous.z <= minZ && current.z >= minZ) || (previous.z >= maxZ && current.z <= maxZ)) &&
               segmentMaxX >= minX && segmentMinX <= maxX;
    return crossedX || crossedZ;
}

static bool resolveSideCollision(Runner& runner, Vec3 previous) {
    bool collided = false;
    const float radiusX = 0.45f;
    const float radiusZ = 0.35f;

    // Check buildings
    for (const auto& p : gBuildings) {
        float minX = p.x - p.width * 0.5f;
        float maxX = p.x + p.width * 0.5f;
        float minZ = p.z - p.depth * 0.5f;
        float maxZ = p.z + p.depth * 0.5f;
        float top = p.top;
        float bottom = STREET_Y - 20.0f;
        // Let the vertical landing pass own a downward crossing of a roof top.
        // Resolving this as a side penetration first can shove a runner from
        // the roof interior to its edge before landingSurfaceBetween runs.
        const bool descendingOntoRoof = runner.velocity.y <= 0.0f &&
            previous.y >= top - 0.35f && runner.position.y <= top + 0.30f;

        // Only collide with sides if runner is below the roof top
        if (!descendingOntoRoof && runner.position.y < top - 0.15f && runner.position.y > bottom) {
            // Check if runner is within or penetrating the building bounding box
            if (runner.position.x + radiusX > minX && runner.position.x - radiusX < maxX &&
                runner.position.z + radiusZ > minZ && runner.position.z - radiusZ < maxZ) {
                
                // Step-up / low curb handling (up to 0.35m)
                if (top - runner.position.y <= 0.35f && runner.velocity.y >= -2.0f) {
                    runner.position.y = top;
                    runner.grounded = true;
                    runner.velocity.y = 0.0f;
                    continue;
                }

                // Determine shortest axis penetration to push out
                float overlapLeft = (runner.position.x + radiusX) - minX;
                float overlapRight = maxX - (runner.position.x - radiusX);
                float overlapFront = (runner.position.z + radiusZ) - minZ;
                float overlapBack = maxZ - (runner.position.z - radiusZ);

                float minOverlapX = std::min(overlapLeft, overlapRight);
                float minOverlapZ = std::min(overlapFront, overlapBack);

                if (minOverlapX < minOverlapZ) {
                    if (previous.x <= minX || overlapLeft < overlapRight) {
                        runner.position.x = minX - radiusX;
                        runner.wallSide = 1;
                    } else {
                        runner.position.x = maxX + radiusX;
                        runner.wallSide = -1;
                    }
                    runner.velocity.x = 0.0f;
                } else {
                    if (previous.z <= minZ || overlapFront < overlapBack) {
                        runner.position.z = minZ - radiusZ;
                    } else {
                        runner.position.z = maxZ + radiusZ;
                    }
                    runner.velocity.z = 0.0f;
                }
                runner.lastWall = gGame.time;
                collided = true;
            }
        }
    }

    // Check obstacles
    for (const auto& obs : gObstacles) {
        if (obs.kind == "jump_pad" || obs.kind == "slide_barrier") continue;
        float minX = obs.x - obs.width * 0.5f;
        float maxX = obs.x + obs.width * 0.5f;
        float minZ = obs.z - obs.depth * 0.5f;
        float maxZ = obs.z + obs.depth * 0.5f;
        float top = obs.top;
        float bottom = obs.bottom;
        const bool descendingOntoObstacleTop = runner.velocity.y <= 0.0f &&
            previous.y >= top - 0.35f && runner.position.y <= top + 0.30f;

        if (!descendingOntoObstacleTop && runner.position.y < top - 0.15f && runner.position.y >= bottom) {
            if (runner.position.x + radiusX > minX && runner.position.x - radiusX < maxX &&
                runner.position.z + radiusZ > minZ && runner.position.z - radiusZ < maxZ) {
                
                float overlapLeft = (runner.position.x + radiusX) - minX;
                float overlapRight = maxX - (runner.position.x - radiusX);
                float overlapFront = (runner.position.z + radiusZ) - minZ;
                float overlapBack = maxZ - (runner.position.z - radiusZ);

                float minOverlapX = std::min(overlapLeft, overlapRight);
                float minOverlapZ = std::min(overlapFront, overlapBack);

                if (minOverlapX < minOverlapZ) {
                    if (previous.x <= minX || overlapLeft < overlapRight) {
                        runner.position.x = minX - radiusX;
                        runner.wallSide = 1;
                    } else {
                        runner.position.x = maxX + radiusX;
                        runner.wallSide = -1;
                    }
                    runner.velocity.x = 0.0f;
                } else {
                    if (previous.z <= minZ || overlapFront < overlapBack) {
                        runner.position.z = minZ - radiusZ;
                    } else {
                        runner.position.z = maxZ + radiusZ;
                    }
                    runner.velocity.z = 0.0f;
                }
                runner.lastWall = gGame.time;
                collided = true;
            }
        }
    }

    return collided;
}

static void updateWeaponShopMenu(float dt) {
    static bool pUp = false, pDown = false, pEnter = false, pEsc = false, pLeft = false, pRight = false;
    bool up = keyDown(VK_UP) || keyDown('W'), down = keyDown(VK_DOWN) || keyDown('S');
    bool left = keyDown(VK_LEFT) || keyDown('A'), right = keyDown(VK_RIGHT) || keyDown('D');
    bool enter = keyDown(VK_RETURN), esc = keyDown(VK_ESCAPE);
    if (left && !pLeft) gGame.menuSelectedCharacter = 0;
    if (right && !pRight) gGame.menuSelectedCharacter = 1;
    Runner& r = (gGame.menuSelectedCharacter == 0) ? gGame.naya : gGame.sol;
    if (up && !pUp) gGame.menuSelectedWeaponItem = (gGame.menuSelectedWeaponItem + 2) % 3;
    if (down && !pDown) gGame.menuSelectedWeaponItem = (gGame.menuSelectedWeaponItem + 1) % 3;
    if (enter && !pEnter) {
        int* lvl = (gGame.menuSelectedWeaponItem == 0) ? &r.weaponRangeLevel : (gGame.menuSelectedWeaponItem == 1 ? &r.weaponCooldownLevel : &r.weaponEfficiencyLevel);
        int cost = (*lvl + 1) * (gGame.menuSelectedWeaponItem == 1 ? 1000 : 750);
        if (*lvl < 5 && gGame.cash >= cost) { gGame.cash -= cost; (*lvl)++; gVoice.PlayActionSFX("upgrade.wav"); }
    }
    if (esc && !pEsc) gGame.phase = Phase::Running;
    pUp = up; pDown = down; pEnter = enter; pEsc = esc; pLeft = left; pRight = right;
}

static void drawWeaponShop2D() {
    DrawRectangle(0, 0, gWidth, gHeight, Color{25, 12, 12, 245});
    DrawTextShadowRaylib("CYBER WEAPON ARMORY", 50, 40, 36, ORANGE);
    char cashTxt[64]; sprintf(cashTxt, "CASH: $%d", gGame.cash);
    DrawTextShadowRaylib(cashTxt, 50, 90, 24, GOLD);
    Runner& r = (gGame.menuSelectedCharacter == 0) ? gGame.naya : gGame.sol;
    DrawTextShadowRaylib(r.name == "Naya" ? "UPGRADING: NAYA" : "UPGRADING: SOL", 50, 130, 22, r.name == "Naya" ? PINK : SKYBLUE);
    const char* options[] = { "PULSE RANGE", "RECHARGE SPEED", "ENERGY EFFICIENCY" };
    int levels[] = { r.weaponRangeLevel, r.weaponCooldownLevel, r.weaponEfficiencyLevel };
    for (int i = 0; i < 3; i++) {
        int y = 200 + i * 140;
        bool sel = (gGame.menuSelectedWeaponItem == i);
        if (sel) { DrawRectangle(40, y - 15, 600, 110, Color{60, 30, 30, 200}); DrawRectangleLines(40, y - 15, 600, 110, ORANGE); }
        DrawText(options[i], 60, y, 22, sel ? WHITE : GRAY);
        for (int j = 0; j < 5; j++) {
            DrawRectangle(60 + j * 45, y + 45, 38, 15, j < levels[i] ? ORANGE : Color{40, 30, 30, 255});
            DrawRectangleLines(60 + j * 45, y + 45, 38, 15, GRAY);
        }
        if (levels[i] < 5) {
            char buf[32]; sprintf(buf, "UPGRADE: $%d", (levels[i] + 1) * (i == 1 ? 1000 : 750));
            DrawText(buf, 300, y + 45, 18, gGame.cash >= ((levels[i]+1)*(i==1?1000:750)) ? GOLD : RED);
        } else DrawText("MAX POWER REACHED", 300, y + 45, 18, LIME);
    }
    DrawTextShadowRaylib("W/S: Navigate  A/D: Switch Runner  ENTER: Upgrade  ESC: Leave Armory", 50, gHeight - 60, 20, GRAY);
}

static void addObstacleOnSurface(float x, float z, float width, float depth, float height, COLORREF color, COLORREF trim, bool climbable, const std::string& kind) {
    float base = 0.0f;
    if (roofAt(x, z, base)) {
        gObstacles.push_back(Obstacle{x, z, width, depth, base, base + height, color, trim, climbable, kind});
    }
}

static void spawnPlane(float x, float z, float speed) {
    Plane plane;
    plane.position = Vec3{x, 35.0f + ((int)(x * 7) % 8), z};
    plane.velocity = Vec3{speed, 0.0f, 0.0f};
    plane.rotation = 0.0f; plane.scale = 2.5f + (float)((int)(x * 13) % 2);
    plane.fuselage = rgb(220, 220, 230); plane.wing = rgb(180, 180, 190); plane.active = true;
    gPlanes.push_back(plane);
}

static void spawnPowerUp(float x, float z, const std::string& type) {
    PowerUp power; power.position = Vec3{x, 0.0f, z};
    if (roofAt(x, z, power.position.y)) power.position.y += 3.5f;
    power.type = type; power.collected = false; power.rotation = 0.0f;
    gPowerUps.push_back(power);
}

static void spawnEnergyDrink(float x, float z) {
    EnergyDrink drink; drink.position = Vec3{x, 0.0f, z};
    if (roofAt(x, z, drink.position.y)) drink.position.y += 2.8f;
    drink.collected = false; drink.rotation = 0.0f;
    gEnergyDrinks.push_back(drink);
}

static void spawnDrone(float x, float z, float radius, float speed, bool isPolice = false, bool isBoss = false) {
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

static void spawnCitizen(float x, float z, float height = -1000.0f) {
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

static void spawnExplosion(Vec3 pos, COLORREF color, float shakeStrength = 1.0f, int particleCount = 20) {
    // Camera shake is normalized here because the camera consumes a 0..1 value.
    // Full explosions keep their strong hit; movement cues can request a short,
    // controlled pulse without changing the shared particle effect.
    gGame.screenShake = std::max(gGame.screenShake, clampf(shakeStrength, 0.0f, 1.0f));

    for (int i = 0; i < std::max(0, particleCount); ++i) {
        Particle p;
        p.position = pos;
        p.velocity = Vec3{(float)(rand() % 100 - 50) * 0.15f, (float)(rand() % 100 - 30) * 0.15f, (float)(rand() % 100 - 50) * 0.15f};
        p.life = 0.6f + (float)(rand() % 100) * 0.005f;
        p.color = color;
        p.active = true;
        emitGameplayParticle(p);

    }
}

static void triggerNearMiss(Runner& runner) {
    gNearMissTimer = 0.45f;
    gGame.flow += 8.0f;
    gGame.flowCombo++;
    runner.focus += 12.0f;
    spawnExplosion(add(runner.position, Vec3{0, 1.0f, 0}), rgb(120, 220, 255));
    gGame.screenShake += 0.35f;
}

static void performSyncLeap() {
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
    gGame.syncMultiplier = std::min(5.0f, gGame.syncMultiplier + 1.0f);
    gGame.syncMultiplierTimer = 5.0f;
    gBoostFOV = 0.90f;

    spawnExplosion(a.position, rgb(255, 120, 220));
    spawnExplosion(b.position, rgb(120, 255, 220));

    gGame.message = "SYNC LEAP!";
    triggerChemistryDialogue("TOGETHER!", RGB(255, 255, 255));
    gGame.messageTimer = 1.2f;
}

// ============================================================================

