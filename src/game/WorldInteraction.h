#pragma once

#include <algorithm>
#include <cmath>

namespace skyline {
namespace world_simulation {

enum class InteractionAttempt {
    Unhandled,
    Blocked,
    Activated
};

enum class CheckpointEventState {
    WaitingForCheckpoint,
    WindSurge,
    Settled
};

struct InteractionLifecycle {
    bool registered;
    float cooldownRemaining;
    unsigned long long activationCount;

    InteractionLifecycle()
        : registered(false), cooldownRemaining(0.0f), activationCount(0) {}
};

inline bool ConsumePressedEdge(bool down, bool& previousDown) {
    const bool pressed = down && !previousDown;
    previousDown = down;
    return pressed;
}

inline void ResetInteraction(InteractionLifecycle& interaction) {
    interaction = InteractionLifecycle();
}

inline void TickInteraction(InteractionLifecycle& interaction, float dt) {
    if (!interaction.registered || !std::isfinite(dt) || dt <= 0.0f) return;
    const float boundedDt = std::min(dt, 0.10f);
    interaction.cooldownRemaining = std::max(0.0f, interaction.cooldownRemaining - boundedDt);
}

inline bool TryBeginCheckpointEvent(CheckpointEventState& state,
                                    int checkpointsReached,
                                    int checkpointTarget) {
    if (state != CheckpointEventState::WaitingForCheckpoint ||
        checkpointTarget <= 0 || checkpointsReached <= 0 ||
        checkpointsReached > checkpointTarget) {
        return false;
    }
    state = CheckpointEventState::WindSurge;
    return true;
}

inline bool CompleteCheckpointEvent(CheckpointEventState& state) {
    if (state != CheckpointEventState::WindSurge) return false;
    state = CheckpointEventState::Settled;
    return true;
}

inline unsigned int MixWorldSimulationSeed(unsigned int value) {
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    value ^= value >> 16;
    return value == 0 ? 0xA341316Cu : value;
}

inline bool AmbientWindowIsLit(int stableWindowKey, unsigned int timeCycle) {
    const unsigned int cycleSeed = timeCycle * 0x9E3779B9u;
    return (MixWorldSimulationSeed((unsigned int)stableWindowKey ^ cycleSeed) % 4u) == 0u;
}

inline InteractionAttempt TryActivateInteraction(InteractionLifecycle& interaction,
                                                  bool pressed,
                                                  bool inRange,
                                                  bool conditionsMet,
                                                  float cooldownSeconds) {
    if (!pressed || !inRange) return InteractionAttempt::Unhandled;
    if (!interaction.registered || !conditionsMet ||
        !std::isfinite(cooldownSeconds) || cooldownSeconds < 0.0f ||
        interaction.cooldownRemaining > 0.0f) {
        return InteractionAttempt::Blocked;
    }
    interaction.cooldownRemaining = cooldownSeconds;
    ++interaction.activationCount;
    return InteractionAttempt::Activated;
}

} // namespace world_simulation
} // namespace skyline
