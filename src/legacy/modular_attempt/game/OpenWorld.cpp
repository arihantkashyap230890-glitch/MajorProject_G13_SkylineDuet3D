#include "SkylineGame.h"

        }
    }
    return false;
}

bool SkylineGame::resolveSideCollision(Runner& runner, Vec3 previous) {
    bool blocked = false;
    for (size_t i = 0; i < gObstacles.size(); ++i) {
        const Obstacle& obs = gObstacles[i];
        float minX = obs.x - obs.width * 0.5f - 0.34f; float maxX = obs.x + obs.width * 0.5f + 0.34f;
        float minZ = obs.z - obs.depth * 0.5f - 0.34f; float maxZ = obs.z + obs.depth * 0.5f + 0.34f;
        bool inside = runner.position.x > minX && runner.position.x < maxX && runner.position.z > minZ && runner.position.z < maxZ;
        float rHeight = (runner.slideTimer > 0.0f) ? 0.7f : 1.8f;
        bool sideHeight = runner.position.y < obs.top - 0.18f && (runner.position.y + rHeight) > obs.bottom + 0.15f;
        if (!inside || !sideHeight) continue;
        float previousDx = std::min(std::fabs(previous.x - minX), std::fabs(previous.x - maxX));
        float previousDz = std::min(std::fabs(previous.z - minZ), std::fabs(previous.z - maxZ));
        if (previousDx <= previousDz) {
            if (previous.x <= minX) { runner.position.x = minX; runner.wallSide = -1; } else { runner.position.x = maxX; runner.wallSide = 1; }
            runner.velocity.x = 0.0f;
        } else {
            runner.position.z = previous.z <= minZ ? minZ : maxZ; runner.velocity.z = 0.0f; runner.wallSide = runner.facing > 0.0f ? 1 : -1;
        }
        runner.lastWall = gGame.time; blocked = true;
    }
    for (size_t i = 0; i < gBuildings.size(); ++i) {
        const Building& b = gBuildings[i];
        float minX = b.x - b.width * 0.5f - 0.34f; float maxX = b.x + b.width * 0.5f + 0.34f;
        float minZ = b.z - b.depth * 0.5f - 0.34f; float maxZ = b.z + b.depth * 0.5f + 0.34f;
        bool inside = runner.position.x > minX && runner.position.x < maxX && runner.position.z > minZ && runner.position.z < maxZ;
        bool sideHeight = runner.position.y > b.top - 7.0f && runner.position.y < b.top - 0.2f;
        if (!inside || !sideHeight) continue;
        float previousDx = std::min(std::fabs(previous.x - minX), std::fabs(previous.x - maxX));
        float previousDz = std::min(std::fabs(previous.z - minZ), std::fabs(previous.z - maxZ));
        if (previousDx <= previousDz) {
            if (previous.x <= minX) { runner.position.x = minX; runner.wallSide = -1; } else { runner.position.x = maxX; runner.wallSide = 1; }
            runner.velocity.x = 0.0f;
        } else {
            runner.position.z = previous.z <= minZ ? minZ : maxZ; runner.velocity.z = 0.0f; runner.wallSide = runner.facing > 0.0f ? 1 : -1;
        }
        runner.lastWall = gGame.time; blocked = true;
    }
    return blocked;
}

void SkylineGame::spawnOpenWorldChunk(int cx, int cz, COLORREF theme) {
    // Deterministic seed for this chunk
    unsigned int chunkSeed = (unsigned int)(cx * 73856093 ^ cz * 19349663);
    srand(chunkSeed);

    float chunkSize = 150.0f;
    float startX = cx * chunkSize;
    float startZ = cz * chunkSize;

    // Spawn a cluster of buildings in this chunk
    int bCount = 6 + rand() % 5;
    for (int i = 0; i < bCount; i++) {
        float bx = startX + (float)(rand() % (int)chunkSize);
        float bz = startZ + (float)(rand() % (int)chunkSize);
        
        // Don't spawn buildings at the absolute origin start
        if (std::fabs(bx) < 20.0f && std::fabs(bz) < 20.0f) continue;

        float bw = 25.0f + (float)(rand() % 20);
        float bd = 20.0f + (float)(rand() % 15);
        float bh = -5.0f + (float)(rand() % 35);
        
        gBuildings.push_back(Building{bx, bz, bw, bd, bh, rgb(30 + rand()%40, 40 + rand()%30, 60 + rand()%30), theme, rand() % 3});
        
        // Add details to the roof
        if (rand() % 100 < 50) {
            gRooftopDetails.push_back(RooftopDetail{Vec3{bx, bh, bz}, rand() % 4, (float)(rand() % 360)});
        }
        
        // Random collectibles on roofs
        if (rand() % 100 < 20) {
            gTokens.push_back(Token{Vec3{bx, bh + 1.5f, bz}, false});
        }

        // Procedural Event: Hack Terminal (Hidden in alleyways at street level)
        if (rand() % 100 < 10) {
            float hx = startX + (float)(rand() % (int)chunkSize);
            float hz = startZ + (float)(rand() % (int)chunkSize);
            gHackTerminals.push_back(HackTerminal{Vec3{hx, STREET_Y + 0.1f, hz}, false, (float)(rand() % 360)});
        }

        // Procedural Event: Rooftop Party
        if (bh > 5.0f && rand() % 100 < 15) {
            int guests = 3 + rand() % 5;
            for (int j = 0; j < guests; j++) {
                spawnCitizen(bx + (rand() % 10 - 5), bz + (rand() % 10 - 5), bh);
            }
            // Party Lights
            for (int k = 0; k < 4; k++) {
                Particle p;
                p.position = {bx, bh + 1.0f, bz};
                p.velocity = {(float)(rand() % 20 - 10) * 0.1f, 2.0f, (float)(rand() % 20 - 10) * 0.1f};
                p.life = 1.5f;
                p.color = (rand() % 2 == 0) ? MAGENTA : SKYBLUE;
                p.active = true;
                gParticles.push_back(p);
            }
        }
    }
}

void SkylineGame::updateOpenWorldProcedural() {
    if (!gGame.openWorldMode) return;

    Vec3 pPos = (gGame.lead == 0 ? gGame.naya.position : gGame.sol.position);
    float chunkSize = 150.0f;
    int curCX = (int)std::floor(pPos.x / chunkSize);
    int curCZ = (int)std::floor(pPos.z / chunkSize);
    COLORREF theme = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].themeColor;

    // Load chunks in a 3x3 radius
    for (int x = -1; x <= 1; x++) {
        for (int z = -1; z <= 1; z++) {
            GameState::ChunkCoord coord = { curCX + x, curCZ + z };
            bool alreadyLoaded = false;
            for (const auto& c : gGame.loadedChunks) {
                if (c == coord) { alreadyLoaded = true; break; }
            }
            if (!alreadyLoaded) {
                spawnOpenWorldChunk(coord.x, coord.z, theme);
                gGame.loadedChunks.push_back(coord);
            }
        }
    }

    // Random Event: Police Drone Chase
    gGame.eventTimer -= GetFrameTime();
    if (gGame.eventTimer <= 0.0f) {
        float cooldown = 35.0f / (gGame.wantedLevel + 1.0f) + (float)(rand() % 10);
        gGame.eventTimer = cooldown;

        int spawnCount = 1 + gGame.wantedLevel / 2;
        float baseSpeed = 15.0f + gGame.wantedLevel * 1.5f;
        if (gGame.wantedLevel >= 5 && (rand() % 100 < 50)) {
            spawnDrone(pPos.x + 100.0f, pPos.z, 0.0f, 22.0f, true, true);
            gGame.message = "SECURITY OVERLORD DETECTED!";
            gGame.messageTimer = 3.0f;
            gVoice.PlayActionSFX("alarm.wav");
        } else {
            for (int i = 0; i < spawnCount; i++) {
                spawnDrone(pPos.x + 80.0f + i * 5.0f, pPos.z + (rand() % 20 - 10), 0.0f, baseSpeed, true);
            }
            gGame.message = gGame.wantedLevel > 0 ? "POLICE INTERCEPTORS DEPLOYED!" : "PATROL DRONE DETECTED";
            gGame.messageTimer = 2.0f;
        }
    }

    // Cleanup distant objects to keep performance high
    float unloadDist = 600.0f;
    auto tooFar = [&](Vec3 pos) { return std::fabs(pos.x - pPos.x) > unloadDist || std::fabs(pos.z - pPos.z) > unloadDist; };

    gBuildings.erase(std::remove_if(gBuildings.begin(), gBuildings.end(), [&](const Building& b){ return tooFar({b.x, 0, b.z}); }), gBuildings.end());
    gRooftopDetails.erase(std::remove_if(gRooftopDetails.begin(), gRooftopDetails.end(), [&](const RooftopDetail& d){ return tooFar(d.position); }), gRooftopDetails.end());
    gTokens.erase(std::remove_if(gTokens.begin(), gTokens.end(), [&](const Token& t){ return !t.collected && tooFar(t.position); }), gTokens.end());
    gHackTerminals.erase(std::remove_if(gHackTerminals.begin(), gHackTerminals.end(), [&](const HackTerminal& ht){ return tooFar(ht.position); }), gHackTerminals.end());
    // Clean up loaded chunks list to allow re-entry
    gGame.loadedChunks.erase(std::remove_if(gGame.loadedChunks.begin(), gGame.loadedChunks.end(), [&](const GameState::ChunkCoord& c){ return std::abs(c.x - curCX) > 3 || std::abs(c.z - curCZ) > 3; }), gGame.loadedChunks.end());
}

