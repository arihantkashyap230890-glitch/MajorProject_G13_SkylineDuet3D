// Optional, cosmetic world simulation that sits alongside the existing game
// state. It owns only its small procedural banner set and never changes runner
// physics, mission progression, or shared Raylib resources.
#ifndef SKYLINE_ENABLE_WORLD_SIMULATION
#define SKYLINE_ENABLE_WORLD_SIMULATION 1
#endif

#ifndef SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
#define SKYLINE_WORLD_SIMULATION_DIAGNOSTICS 0
#endif

static const int WORLD_SIMULATION_MAX_BANNERS = 4;
static const int WORLD_SIMULATION_MAX_INTERACTIONS = 4;

struct WorldSimulationBanner {
    Vector3 base;
    float phase;
    float scale;
    Color color;
};

struct WorldSimulationInteraction {
    const char* id;
    const char* displayName;
    Vector3 position;
    float activationRadius;
    float cooldownSeconds;
    skyline::world_simulation::InteractionLifecycle lifecycle;

    WorldSimulationInteraction()
        : id(nullptr), displayName(nullptr), position{0.0f, 0.0f, 0.0f},
          activationRadius(0.0f), cooldownSeconds(0.0f), lifecycle() {}
};

struct WorldSimulationState {
    bool initialized;
    bool missionLoaded;
    int season;
    int level;
    unsigned int seed;
    unsigned int randomState;
    double simulationTime;
    float windPhase;
    float windDirection;
    float gustStrength;
    float gustTarget;
    float nextGustIn;
    unsigned long long updateCount;
    unsigned long long eventCount;
    unsigned long long invalidDeltaCount;
    unsigned long long resetCount;
    double lastUpdateMilliseconds;
    int bannerCount;
    WorldSimulationBanner banners[WORLD_SIMULATION_MAX_BANNERS];
    int interactionCount;
    int nearbyInteractionIndex;
    WorldSimulationInteraction interactions[WORLD_SIMULATION_MAX_INTERACTIONS];
    skyline::world_simulation::CheckpointEventState missionEventState;
    float missionEventRemaining;
    Vector3 missionEventPosition;

    WorldSimulationState()
        : initialized(false), missionLoaded(false), season(-1), level(-1), seed(0), randomState(0),
          simulationTime(0.0), windPhase(0.0f), windDirection(1.0f), gustStrength(0.25f),
          gustTarget(0.25f), nextGustIn(0.0f), updateCount(0), eventCount(0), invalidDeltaCount(0),
          resetCount(0), lastUpdateMilliseconds(0.0), bannerCount(0), banners{},
          interactionCount(0), nearbyInteractionIndex(-1), interactions{},
          missionEventState(skyline::world_simulation::CheckpointEventState::WaitingForCheckpoint),
          missionEventRemaining(0.0f), missionEventPosition{0.0f, 0.0f, 0.0f} {}
};

static WorldSimulationState gWorldSimulation;

static bool worldSimulationEnabled() {
    return SKYLINE_ENABLE_WORLD_SIMULATION != 0;
}

static unsigned int worldSimulationMix(unsigned int value) {
    return skyline::world_simulation::MixWorldSimulationSeed(value);
}

static unsigned int worldSimulationWindowCycle() {
    if (!worldSimulationEnabled() || !gWorldSimulation.initialized ||
        !std::isfinite(gWorldSimulation.simulationTime) || gWorldSimulation.simulationTime < 0.0) {
        return 0;
    }
    return (unsigned int)(gWorldSimulation.simulationTime / 12.0);
}

static unsigned int worldSimulationNextRandom() {
    unsigned int value = gWorldSimulation.randomState;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    if (value == 0) value = 0xA341316Cu;
    gWorldSimulation.randomState = value;
    return value;
}

static bool worldSimulationRegisterInteraction(const char* id, const char* displayName,
                                               Vector3 position, float activationRadius,
                                               float cooldownSeconds) {
    if (!id || !*id || !displayName || !*displayName ||
        !std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z) ||
        !std::isfinite(activationRadius) || activationRadius <= 0.0f ||
        !std::isfinite(cooldownSeconds) || cooldownSeconds < 0.0f ||
        gWorldSimulation.interactionCount < 0 ||
        gWorldSimulation.interactionCount >= WORLD_SIMULATION_MAX_INTERACTIONS) {
        return false;
    }
    for (int i = 0; i < gWorldSimulation.interactionCount; ++i) {
        if (strcmp(gWorldSimulation.interactions[i].id, id) == 0) return false;
    }

    WorldSimulationInteraction& interaction =
        gWorldSimulation.interactions[gWorldSimulation.interactionCount++];
    interaction.id = id;
    interaction.displayName = displayName;
    interaction.position = position;
    interaction.activationRadius = activationRadius;
    interaction.cooldownSeconds = cooldownSeconds;
    interaction.lifecycle.registered = true;
    return true;
}

static void refreshWorldSimulationInteractionPrompt() {
    gWorldSimulation.nearbyInteractionIndex = -1;
    if (!worldSimulationEnabled() || !gWorldSimulation.initialized ||
        !gWorldSimulation.missionLoaded || gGame.phase != Phase::Running ||
        gGame.lead < 0 || gGame.lead > 1) {
        return;
    }

    const Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    float nearestDistanceSquared = 0.0f;
    for (int i = 0; i < gWorldSimulation.interactionCount; ++i) {
        const WorldSimulationInteraction& interaction = gWorldSimulation.interactions[i];
        if (!interaction.lifecycle.registered) continue;
        const float dx = lead.position.x - interaction.position.x;
        const float dy = lead.position.y - interaction.position.y;
        const float dz = lead.position.z - interaction.position.z;
        if (std::fabs(dy) > 3.0f) continue;
        const float distanceSquared = dx * dx + dz * dz;
        const float radiusSquared = interaction.activationRadius * interaction.activationRadius;
        if (distanceSquared > radiusSquared) continue;
        if (gWorldSimulation.nearbyInteractionIndex < 0 || distanceSquared < nearestDistanceSquared) {
            gWorldSimulation.nearbyInteractionIndex = i;
            nearestDistanceSquared = distanceSquared;
        }
    }
}

static bool tryActivateWorldSimulationInteraction(bool pressed) {
    refreshWorldSimulationInteractionPrompt();
    const int index = gWorldSimulation.nearbyInteractionIndex;
    if (!pressed) return false;
    if (index < 0 || index >= gWorldSimulation.interactionCount) {
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
        if (gGame.lead >= 0 && gGame.lead <= 1 && gWorldSimulation.interactionCount > 0) {
            const Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
            const WorldSimulationInteraction& nearest = gWorldSimulation.interactions[0];
            const float dx = lead.position.x - nearest.position.x;
            const float dy = lead.position.y - nearest.position.y;
            const float dz = lead.position.z - nearest.position.z;
            const float distance = std::sqrt(dx * dx + dz * dz);
            LogStartup("[WorldSimulation] interaction input out-of-range id=%s lead=(%.2f,%.2f,%.2f) target=(%.2f,%.2f,%.2f) distance=%.2f vertical=%.2f radius=%.2f phase=%d\n",
                       nearest.id, lead.position.x, lead.position.y, lead.position.z,
                       nearest.position.x, nearest.position.y, nearest.position.z,
                       distance, std::fabs(dy), nearest.activationRadius, (int)gGame.phase);
        } else {
            LogStartup("[WorldSimulation] interaction input has no registered target phase=%d\n",
                       (int)gGame.phase);
        }
#endif
        return false;
    }

    WorldSimulationInteraction& interaction = gWorldSimulation.interactions[index];
    const skyline::world_simulation::InteractionAttempt attempt =
        skyline::world_simulation::TryActivateInteraction(
            interaction.lifecycle, true, true,
            gWorldSimulation.missionLoaded && gGame.phase == Phase::Running,
            interaction.cooldownSeconds);
    if (attempt == skyline::world_simulation::InteractionAttempt::Activated) {
        // The relay only changes the cosmetic wind envelope. It never touches
        // runner velocity, collisions, camera state, or mission progression.
        gWorldSimulation.gustTarget = 0.96f;
        gWorldSimulation.gustStrength = std::max(gWorldSimulation.gustStrength, 0.72f);
        gWorldSimulation.nextGustIn = std::min(gWorldSimulation.nextGustIn, 0.75f);
        ++gWorldSimulation.eventCount;
        gGame.message = "WIND RELAY ONLINE - ROOFTOP BANNERS RESPOND";
        gGame.messageTimer = 2.2f;
        gVoice.PlayUIToggle();
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
        LogStartup("[WorldSimulation] interaction activated id=%s activation=%llu cooldown=%.2f\n",
                   interaction.id, interaction.lifecycle.activationCount,
                   interaction.cooldownSeconds);
#endif
    } else if (attempt == skyline::world_simulation::InteractionAttempt::Blocked) {
        gGame.message = "WIND RELAY IS RECHARGING";
        gGame.messageTimer = 0.8f;
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
        LogStartup("[WorldSimulation] interaction blocked id=%s cooldownRemaining=%.2f\n",
                   interaction.id, interaction.lifecycle.cooldownRemaining);
#endif
    }
    return attempt != skyline::world_simulation::InteractionAttempt::Unhandled;
}

static void resetWorldSimulationForMission(int season, int level) {
    const unsigned long long priorResets = gWorldSimulation.resetCount;
    const unsigned long long priorInvalidDeltas = gWorldSimulation.invalidDeltaCount;
    gWorldSimulation = WorldSimulationState();
    gWorldSimulation.resetCount = priorResets + 1;
    gWorldSimulation.invalidDeltaCount = priorInvalidDeltas;

    if (!worldSimulationEnabled() || season < 0 || season >= 3 ||
        level < 0 || level >= getSeasonLevelCount(season)) {
        return;
    }

    gWorldSimulation.initialized = true;
    gWorldSimulation.missionLoaded = !gBuildings.empty();
    gWorldSimulation.season = season;
    gWorldSimulation.level = level;
    gWorldSimulation.seed = worldSimulationMix(0x9E3779B9u ^
        (unsigned int)(season + 1) * 0x85EBCA6Bu ^
        (unsigned int)(level + 1) * 0xC2B2AE35u);
    gWorldSimulation.randomState = gWorldSimulation.seed;
    gWorldSimulation.windDirection = (worldSimulationNextRandom() & 1u) ? 1.0f : -1.0f;
    gWorldSimulation.gustStrength = 0.22f;
    gWorldSimulation.gustTarget = 0.22f;
    gWorldSimulation.nextGustIn = 2.0f + (float)(worldSimulationNextRandom() % 4000u) / 1000.0f;

    static const Color bannerPalette[] = {
        Color{255, 151, 91, 232},
        Color{64, 218, 208, 232},
        Color{226, 117, 220, 232},
        Color{255, 219, 120, 232}
    };
    const size_t availableBuildings = gBuildings.size() > 1 ? gBuildings.size() - 1 : 0;
    const size_t bannerCount = std::min((size_t)WORLD_SIMULATION_MAX_BANNERS, availableBuildings);
    for (size_t i = 0; i < bannerCount; ++i) {
        const size_t buildingIndex = 1 + (i * availableBuildings) / bannerCount;
        const Building& building = gBuildings[buildingIndex];
        if (!std::isfinite(building.x) || !std::isfinite(building.z) ||
            !std::isfinite(building.top) || !std::isfinite(building.depth)) {
            continue;
        }

        WorldSimulationBanner& banner = gWorldSimulation.banners[gWorldSimulation.bannerCount];
        banner.base = Vector3{building.x, building.top + 0.12f,
                              building.z + building.depth * 0.34f};
        banner.phase = (float)(worldSimulationNextRandom() % 6283u) / 1000.0f;
        banner.scale = 0.82f + (float)(worldSimulationNextRandom() % 36u) / 100.0f;
        banner.color = bannerPalette[(season + (int)i) % (sizeof(bannerPalette) / sizeof(bannerPalette[0]))];
        ++gWorldSimulation.bannerCount;
    }

    // The relay is an optional, non-colliding prop on the guaranteed start
    // hub. Its stable ID and fixed-cap registration are rebuilt per mission.
    if (!gBuildings.empty()) {
        const Building& hub = gBuildings.front();
        if (std::isfinite(hub.x) && std::isfinite(hub.z) && std::isfinite(hub.width) &&
            std::isfinite(hub.top) && hub.width > 0.0f) {
            const Vector3 relayPosition = {
                hub.x - hub.width * 0.08f, hub.top + 0.62f, hub.z - 0.03f * hub.depth
            };
            worldSimulationRegisterInteraction("skyline.wind-relay.primary", "WIND RELAY",
                                               relayPosition, 4.2f, 3.0f);
        }
    }
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
    LogStartup("[WorldSimulation] reset season=%d level=%d seed=%u banners=%d interactions=%d\n",
               season, level, gWorldSimulation.seed, gWorldSimulation.bannerCount,
               gWorldSimulation.interactionCount);
#endif
}

static void updateWorldSimulation(float dt) {
    if (!worldSimulationEnabled() || !gWorldSimulation.initialized || !gWorldSimulation.missionLoaded ||
        gGame.phase == Phase::Paused || gGame.phase == Phase::Controls) {
        return;
    }

    if (gWorldSimulation.season != gGame.currentSeason || gWorldSimulation.level != gGame.currentLevel) {
        if (gGame.phase == Phase::Running || gGame.phase == Phase::Ready) {
            resetWorldSimulationForMission(gGame.currentSeason, gGame.currentLevel);
        }
        return;
    }

    const double updateStarted = GetTime();
    if (!std::isfinite(dt) || dt < 0.0f) {
        ++gWorldSimulation.invalidDeltaCount;
        dt = 0.0f;
    }
    if (dt > 0.10f) dt = 0.10f;
    for (int i = 0; i < gWorldSimulation.interactionCount; ++i) {
        skyline::world_simulation::TickInteraction(gWorldSimulation.interactions[i].lifecycle, dt);
    }
    if (dt > 0.0f) {
        gWorldSimulation.simulationTime += dt;
        gWorldSimulation.windPhase += dt * (0.8f + gWorldSimulation.gustStrength * 1.8f);
        if (gWorldSimulation.windPhase >= 2.0f * PI) {
            gWorldSimulation.windPhase = std::fmod(gWorldSimulation.windPhase, 2.0f * PI);
        }
        gWorldSimulation.nextGustIn -= dt;
        if (gWorldSimulation.nextGustIn <= 0.0f) {
            ++gWorldSimulation.eventCount;
            gWorldSimulation.gustTarget = 0.24f + (float)(worldSimulationNextRandom() % 700u) / 1000.0f;
            if ((worldSimulationNextRandom() & 3u) == 0u) {
                gWorldSimulation.windDirection = -gWorldSimulation.windDirection;
            }
            gWorldSimulation.nextGustIn = 4.0f + (float)(worldSimulationNextRandom() % 8000u) / 1000.0f;
        }
        const float blend = 1.0f - expf(-1.4f * dt);
        gWorldSimulation.gustStrength += (gWorldSimulation.gustTarget - gWorldSimulation.gustStrength) * blend;
        if (gWorldSimulation.simulationTime >= 3600.0) {
            gWorldSimulation.simulationTime = std::fmod(gWorldSimulation.simulationTime, 3600.0);
        }
        ++gWorldSimulation.updateCount;
    }

    // The first validated route checkpoint in the active mission produces a
    // one-shot environmental response. MissionManager remains authoritative;
    // this sequence reads its checkpoint count and never writes progression.
    const int checkpointTarget = std::max(0, (int)gCheckpoints.size() - 1);
    if (gGame.phase == Phase::Running &&
        skyline::world_simulation::TryBeginCheckpointEvent(
            gWorldSimulation.missionEventState,
            gGame.missionProgress.checkpointsReached, checkpointTarget)) {
        const Vector3 checkpointNaya = toRaylib(gGame.checkpointNaya);
        const Vector3 checkpointSol = toRaylib(gGame.checkpointSol);
        const Vector3 checkpointMidpoint = {
            (checkpointNaya.x + checkpointSol.x) * 0.5f,
            (checkpointNaya.y + checkpointSol.y) * 0.5f,
            (checkpointNaya.z + checkpointSol.z) * 0.5f
        };
        if (std::isfinite(checkpointMidpoint.x) && std::isfinite(checkpointMidpoint.y) &&
            std::isfinite(checkpointMidpoint.z)) {
            gWorldSimulation.missionEventPosition = checkpointMidpoint;
        } else {
            const Runner& lead = (gGame.lead == 0) ? gGame.naya : gGame.sol;
            gWorldSimulation.missionEventPosition = toRaylib(lead.position);
        }
        gWorldSimulation.missionEventRemaining = 3.5f;
        gWorldSimulation.gustTarget = 0.94f;
        gWorldSimulation.gustStrength = std::max(gWorldSimulation.gustStrength, 0.68f);
        gWorldSimulation.nextGustIn = std::min(gWorldSimulation.nextGustIn, 0.8f);
        ++gWorldSimulation.eventCount;
        gGame.message = "CHECKPOINT LINKED - WIND SURGE ACROSS THE ROOFTOPS";
        gGame.messageTimer = 2.6f;
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
        LogStartup("[WorldSimulation] checkpoint wind surge started progress=%d/%d\n",
                   gGame.missionProgress.checkpointsReached, checkpointTarget);
#endif
    }
    if (gWorldSimulation.missionEventState == skyline::world_simulation::CheckpointEventState::WindSurge &&
        dt > 0.0f) {
        gWorldSimulation.missionEventRemaining = std::max(
            0.0f, gWorldSimulation.missionEventRemaining - std::min(dt, 0.10f));
        if (gWorldSimulation.missionEventRemaining <= 0.0f) {
            skyline::world_simulation::CompleteCheckpointEvent(gWorldSimulation.missionEventState);
        }
    }
    gWorldSimulation.lastUpdateMilliseconds = std::max(0.0, (GetTime() - updateStarted) * 1000.0);
}

static void drawWorldSimulationEffects(Vector3 cameraPosition, float maximumDistanceSquared) {
    if (!worldSimulationEnabled() || !gWorldSimulation.initialized || !gWorldSimulation.missionLoaded ||
        !std::isfinite(maximumDistanceSquared) || maximumDistanceSquared <= 0.0f) {
        return;
    }

    for (int i = 0; i < gWorldSimulation.bannerCount; ++i) {
        const WorldSimulationBanner& banner = gWorldSimulation.banners[i];
        const float dx = banner.base.x - cameraPosition.x;
        const float dz = banner.base.z - cameraPosition.z;
        if (dx * dx + dz * dz > maximumDistanceSquared) continue;

        const float flutter = sinf((float)gWorldSimulation.simulationTime * 2.1f + banner.phase) *
                              (0.08f + 0.42f * gWorldSimulation.gustStrength) * banner.scale;
        const float direction = gWorldSimulation.windDirection;
        const Vector3 poleTop = {banner.base.x, banner.base.y + 2.2f * banner.scale, banner.base.z};
        const Vector3 flagTop = {poleTop.x + direction * 1.25f * banner.scale,
                                 poleTop.y - 0.08f * banner.scale, poleTop.z};
        const Vector3 flagTip = {poleTop.x + direction * (1.20f + flutter) * banner.scale,
                                 poleTop.y - 0.92f * banner.scale + flutter * 0.12f, poleTop.z};
        DrawLine3D(banner.base, poleTop, Color{74, 83, 93, 255});
        DrawTriangle3D(poleTop, flagTop, flagTip, banner.color);
    }

    for (int i = 0; i < gWorldSimulation.interactionCount; ++i) {
        const WorldSimulationInteraction& interaction = gWorldSimulation.interactions[i];
        const float dx = interaction.position.x - cameraPosition.x;
        const float dz = interaction.position.z - cameraPosition.z;
        if (dx * dx + dz * dz > maximumDistanceSquared) continue;
        const bool ready = interaction.lifecycle.cooldownRemaining <= 0.0f;
        const float pulse = 0.78f + 0.22f * sinf((float)gWorldSimulation.simulationTime * 3.0f);
        const Color body = ready ? Color{38, 92, 105, 255} : Color{87, 76, 46, 255};
        const Color indicator = ready ? Color{84, 235, 223, (unsigned char)(190.0f * pulse)}
                                      : Color{246, 178, 84, 190};
        DrawCube(interaction.position, 0.82f, 1.12f, 0.72f, body);
        DrawCubeWires(interaction.position, 0.84f, 1.14f, 0.74f, Color{160, 207, 211, 255});
        DrawSphere(Vector3{interaction.position.x, interaction.position.y + 0.63f,
                           interaction.position.z}, 0.14f, indicator);
        DrawLine3D(Vector3{interaction.position.x, interaction.position.y + 0.18f,
                           interaction.position.z},
                   Vector3{interaction.position.x, interaction.position.y + 0.63f,
                           interaction.position.z}, indicator);
    }

    if (gWorldSimulation.missionEventState == skyline::world_simulation::CheckpointEventState::WindSurge) {
        const Vector3& eventPosition = gWorldSimulation.missionEventPosition;
        const float dx = eventPosition.x - cameraPosition.x;
        const float dz = eventPosition.z - cameraPosition.z;
        if (std::isfinite(eventPosition.x) && std::isfinite(eventPosition.y) &&
            std::isfinite(eventPosition.z) && dx * dx + dz * dz <= maximumDistanceSquared) {
            const float surgeAlpha = clampf(gWorldSimulation.missionEventRemaining / 3.5f, 0.0f, 1.0f);
            const float surgeRadius = 1.45f + (1.0f - surgeAlpha) * 2.2f;
            DrawCircle3D(Vector3{eventPosition.x, eventPosition.y + 0.14f, eventPosition.z},
                         surgeRadius, Vector3{1, 0, 0}, 90.0f,
                         Fade(Color{93, 228, 220, 255}, surgeAlpha * 0.68f));
        }
    }
}

static void drawWorldSimulationInteractionPrompt() {
    const int index = gWorldSimulation.nearbyInteractionIndex;
    if (!worldSimulationEnabled() || gGame.phase != Phase::Running || index < 0 ||
        index >= gWorldSimulation.interactionCount) return;
    const WorldSimulationInteraction& interaction = gWorldSimulation.interactions[index];
    const bool ready = interaction.lifecycle.cooldownRemaining <= 0.0f;
    const int width = 310;
    const int x = (gWidth - width) / 2;
    const int y = gHeight - 70;
    DrawRectangleRounded(Rectangle{(float)x, (float)y, (float)width, 38.0f},
                         0.18f, 8, Fade(Color{8, 20, 30, 255}, 0.94f));
    DrawRectangleRoundedLines(Rectangle{(float)x, (float)y, (float)width, 38.0f},
                              0.18f, 8, 1.2f,
                              ready ? Color{79, 197, 207, 230} : Color{183, 136, 75, 210});
    const char* label = ready ? "E  ACTIVATE WIND RELAY" : "WIND RELAY  RECHARGING";
    const int textWidth = MeasureText(label, 16);
    DrawTextShadowRaylib(label, x + (width - textWidth) / 2, y + 10, 16,
                         ready ? Color{197, 247, 239, 255} : Color{238, 202, 151, 255});
}

static void drawWorldSimulationMissionEventFeedback() {
    if (!worldSimulationEnabled() || !gWorldSimulation.initialized ||
        gWorldSimulation.missionEventState != skyline::world_simulation::CheckpointEventState::WindSurge ||
        gWorldSimulation.missionEventRemaining <= 0.0f) {
        return;
    }

    const float fade = gWorldSimulation.missionEventRemaining < 0.35f
        ? clampf(gWorldSimulation.missionEventRemaining / 0.35f, 0.0f, 1.0f)
        : 1.0f;
    const float width = 420.0f;
    const float height = 38.0f;
    const float x = ((float)gWidth - width) * 0.5f;
    const float y = 54.0f;
    const Rectangle bounds{x, y, width, height};
    DrawRectangleRounded(bounds, 0.18f, 8, Fade(Color{8, 22, 34, 255}, 0.94f * fade));
    DrawRectangleRoundedLines(bounds, 0.18f, 8, 1.4f,
                              Fade(Color{83, 222, 218, 255}, 0.96f * fade));
    const char* label = "CHECKPOINT LINKED - WIND SURGE";
    const int textWidth = MeasureText(label, 18);
    DrawTextShadowRaylib(label, (int)(x + (width - (float)textWidth) * 0.5f),
                         (int)y + 10, 18, Fade(Color{202, 250, 243, 255}, fade));
}

static void drawWorldSimulationDiagnosticsOverlay() {
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
    if (!worldSimulationEnabled() || !IsKeyDown(KEY_F3)) return;
    DrawRectangle(10, 150, 400, 70, Fade(BLACK, 0.78f));
    DrawText(TextFormat("WORLD SIM | seed %u | t %.0fs | B:%d I:%d Birds:%d",
        gWorldSimulation.seed, (float)gWorldSimulation.simulationTime,
        gWorldSimulation.bannerCount, gWorldSimulation.interactionCount, (int)gBirds.size()),
        20, 160, 14, RAYWHITE);
    DrawText(TextFormat("events %llu | updates %llu | invalid dt %llu | %.3f ms",
        gWorldSimulation.eventCount, gWorldSimulation.updateCount,
        gWorldSimulation.invalidDeltaCount, (float)gWorldSimulation.lastUpdateMilliseconds),
        20, 182, 12, LIGHTGRAY);
#endif
}

static void shutdownWorldSimulation() {
    const unsigned long long priorResets = gWorldSimulation.resetCount;
    const unsigned long long priorInvalidDeltas = gWorldSimulation.invalidDeltaCount;
    gWorldSimulation = WorldSimulationState();
    gWorldSimulation.resetCount = priorResets;
    gWorldSimulation.invalidDeltaCount = priorInvalidDeltas;
}
