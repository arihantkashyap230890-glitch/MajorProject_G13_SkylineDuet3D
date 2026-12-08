// GAMEPLAY UPDATES
// ============================================================================
static Color runnerNeonColor(const Runner& r);

static std::string getSurfaceType(const Runner& runner) {
    // 1. Check water puddles first
    for (const auto& p : gPuddles) {
        float dx = runner.position.x - p.position.x;
        float dz = runner.position.z - p.position.z;
        if (dx*dx + dz*dz < p.radius * p.radius) {
            return "water";
        }
    }

    // 2. Query surface beneath
    SurfaceHit hit;
    int platformIdx = -1;
    int obstacleIdx = -1;
    if (surfaceAt(runner.position.x, runner.position.z, hit, 0.45f, &platformIdx, &obstacleIdx)) {
        if (std::fabs(runner.position.y - hit.top) < 0.5f) {
            // Check if it's an obstacle
            if (obstacleIdx >= 0 && obstacleIdx < (int)gObstacles.size()) {
                const auto& obs = gObstacles[obstacleIdx];
                if (obs.kind.find("vent") != std::string::npos || 
                    obs.kind.find("duct") != std::string::npos ||
                    obs.kind.find("rail") != std::string::npos ||
                    obs.kind.find("tower") != std::string::npos ||
                    obs.kind.find("spire") != std::string::npos ||
                    obs.kind.find("cyber") != std::string::npos ||
                    obs.kind == "jump_pad") {
                    return "metal";
                }
                if (obs.kind.find("board") != std::string::npos ||
                    obs.kind.find("wood") != std::string::npos) {
                    return "wood";
                }
                return "concrete";
            }
            
            // Check if it's a moving platform
            if (platformIdx >= 0 && platformIdx < (int)gMovingPlatforms.size()) {
                return "metal";
            }

            // Check if it's a building
            for (const auto& b : gBuildings) {
                if (std::fabs(b.top - hit.top) < 0.01f) {
                    float minX = b.x - b.width * 0.5f - 0.45f;
                    float maxX = b.x + b.width * 0.5f + 0.45f;
                    float minZ = b.z - b.depth * 0.5f - 0.45f;
                    float maxZ = b.z + b.depth * 0.5f + 0.45f;
                    if (runner.position.x >= minX && runner.position.x <= maxX &&
                        runner.position.z >= minZ && runner.position.z <= maxZ) {
                        // Match audible feedback to the physical facade/roof
                        // finish used by the realism material pass.
                        if (b.textureType == 0) return "metal";
                        if (b.textureType == 1 || b.textureType == 2 || b.textureType == 4) return "concrete";
                        return "concrete"; // glass facades still use a concrete roof deck
                    }
                }
            }
            
            // If on street level
            if (gGame.gtaMode && std::fabs(hit.top - (STREET_Y + 0.1f)) < 0.01f) {
                // Determine zone based on x-coordinate
                if (runner.position.x < -100.0f || runner.position.x > 500.0f) {
                    if (std::fabs(runner.position.z) > 10.0f) {
                        return ((int)(runner.position.x) % 2 == 0) ? "grass" : "dirt";
                    }
                    return "dirt";
                } else if (150.0f <= runner.position.x && runner.position.x < 300.0f) {
                    if (std::fabs(runner.position.z) > 10.0f) {
                        return "grass";
                    }
                    return "concrete";
                } else if (300.0f <= runner.position.x && runner.position.x <= 500.0f) {
                    if (std::fabs(runner.position.z) > 10.0f) {
                        return "metal";
                    }
                    return "concrete";
                }
                return "concrete";
            }
        }
    }

    return "concrete"; // Fallback to concrete
}

static int chooseRunnerAnimationState(const Runner& runner) {
    if (gGame.phase == Phase::Won) return ANIM_VICTORY;
    if (runner.slideTimer > 0.0f) return ANIM_SLIDE;
    if (runner.vaultTimer > 0.0f) return ANIM_CLIMB;
    if (runner.isGrappling) return ANIM_WALLRUN;
    if (runner.landTimer > 0.0f) return ANIM_LAND;
    if (!runner.grounded) {
        return (runner.velocity.y > 2.5f) ? ANIM_JUMP : ANIM_FALL;
    }
    float speed = sqrtf(runner.velocity.x * runner.velocity.x + runner.velocity.z * runner.velocity.z);
    if (speed > 15.5f || runner.dashTimer > 0.0f) return ANIM_SPRINT;
    if (speed > 7.0f) return ANIM_RUN;
    if (speed > 1.1f) return ANIM_WALK;
    return ANIM_IDLE;
}

static void updateRunnerAnimationState(Runner& runner, float dt) {
    runner.animationState = chooseRunnerAnimationState(runner);
    const float visualTurn = 1.0f - expf(-11.0f * dt);
    runner.visualFacing = lerpf(runner.visualFacing, runner.facing, visualTurn);
    // Preserve immediate movement input while letting the character counter-
    // lean for a few frames as the visible rig catches up with a reversal.
    const float turnTarget = clampf((runner.facing - runner.visualFacing) * 0.23f, -0.32f, 0.32f);
    runner.turnLean = lerpf(runner.turnLean, turnTarget, 1.0f - expf(-15.0f * dt));
    runner.slideBlend = lerpf(runner.slideBlend, runner.slideTimer > 0.0f ? 1.0f : 0.0f, 1.0f - expf(-14.0f * dt));
    runner.airborneBlend = lerpf(runner.airborneBlend, runner.grounded ? 0.0f : 1.0f, 1.0f - expf(-10.0f * dt));
    float targetLean = 0.0f;
    float targetArmIntensity = 0.0f;
    float targetSquash = 0.0f;
    float targetBounce = 0.0f;
    float speed = sqrtf(runner.velocity.x * runner.velocity.x + runner.velocity.z * runner.velocity.z);

    switch (runner.animationState) {
        case ANIM_IDLE:
            targetLean = 0.02f;
            targetArmIntensity = 0.2f;
            break;
        case ANIM_WALK:
            targetLean = 0.08f;
            targetArmIntensity = 0.65f;
            break;
        case ANIM_RUN:
            targetLean = 0.16f;
            targetArmIntensity = 0.92f;
            break;
        case ANIM_SPRINT:
            targetLean = 0.28f;
            targetArmIntensity = 1.15f;
            break;
        case ANIM_JUMP:
            targetLean = 0.18f;
            targetArmIntensity = 1.0f;
            targetBounce = 0.10f;
            break;
        case ANIM_FALL:
            targetLean = 0.12f;
            targetArmIntensity = 0.8f;
            targetSquash = 0.04f;
            break;
        case ANIM_LAND:
            targetLean = 0.22f;
            targetArmIntensity = 1.05f;
            targetSquash = 0.18f;
            targetBounce = 0.18f;
            break;
        case ANIM_SLIDE:
            targetLean = 0.42f;
            targetArmIntensity = 0.4f;
            targetSquash = 0.16f;
            break;
        case ANIM_WALLRUN:
            targetLean = 0.34f;
            targetArmIntensity = 0.9f;
            break;
        case ANIM_CLIMB:
            targetLean = 0.22f;
            targetArmIntensity = 0.95f;
            break;
        case ANIM_DODGE:
            targetLean = 0.18f;
            targetArmIntensity = 1.1f;
            targetSquash = 0.08f;
            break;
        case ANIM_VICTORY:
            targetLean = 0.05f;
            targetArmIntensity = 1.3f;
            break;
        default:
            break;
    }

    runner.bodyLean = approach(runner.bodyLean, targetLean, dt * 5.0f);
    runner.armIntensity = approach(runner.armIntensity, targetArmIntensity, dt * 7.0f);
    runner.impactSquash = approach(runner.impactSquash, targetSquash, dt * 8.0f);
    runner.landingBounceFactor = approach(runner.landingBounceFactor, targetBounce, dt * 5.5f);
    float phaseSpeed = 1.0f + std::min(speed, 28.0f) * 0.16f;
    if (runner.animationState == ANIM_IDLE) phaseSpeed *= 0.82f;
    if (runner.animationState == ANIM_SLIDE || runner.animationState == ANIM_WALLRUN) phaseSpeed *= 1.08f;
    runner.animationPhase += dt * phaseSpeed;
    if (runner.animationPhase > 1000.0f) runner.animationPhase = fmodf(runner.animationPhase, 1000.0f);

    runner.blinkTimer -= dt;
    if (runner.blinkTimer <= 0.0f) {
        runner.blinkTimer = 2.8f + (float)(rand() % 32) * 0.06f;
        runner.blinkAmount = 1.0f;
    }
    runner.blinkAmount = approach(runner.blinkAmount, 0.0f, dt * 5.5f);
}

static inline int getUpgradeLevel(int character, int stat) {
    if (stat == 4) return gGame.glowUpgrade[character];
    return gGame.upgrades[character][stat];
}

static inline void setUpgradeLevel(int character, int stat, int val) {
    if (stat == 4) {
        gGame.glowUpgrade[character] = val;
    } else {
        gGame.upgrades[character][stat] = val;
    }
}

static float moveTowards(float current, float target, float maxDelta) {
    float delta = target - current;
    if (std::fabs(delta) <= maxDelta) return target;
    return current + (delta > 0.0f ? maxDelta : -maxDelta);
}

// Tunable movement feel in one place.  Keep these values explicit so playtest
// adjustments do not get lost among the collision and ability rules below.
static constexpr float JUMP_BUFFER_SECONDS = 0.16f;
static constexpr float COYOTE_TIME_NAYA = 0.16f;
static constexpr float COYOTE_TIME_SOL = 0.20f;
static constexpr float JUMP_RELEASE_CUT = 0.55f;
static constexpr float DOUBLE_JUMP_IMPULSE = 14.8f;

static bool isFiniteMovementVector(const Vec3& value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

static void logRunnerMotionDiagnostic(const Runner& runner, Vec3 previousPosition,
                                      Vec3 previousVelocity, float dt,
                                      const char* movementMode, bool intentionalReposition) {
    static unsigned int diagnosticEvents = 0;
    if (diagnosticEvents >= 128) return;

    const bool finiteState = isFiniteMovementVector(previousPosition) &&
                             isFiniteMovementVector(previousVelocity) &&
                             isFiniteMovementVector(runner.position) &&
                             isFiniteMovementVector(runner.velocity);
    const float displacement = finiteState ? length(sub(runner.position, previousPosition)) : 0.0f;
    const float expectedTravel = finiteState
        ? 0.5f * (length(previousVelocity) + length(runner.velocity)) * dt
        : 0.0f;
    const float anomalyThreshold = std::max(8.0f, expectedTravel + 1.5f);
    if (finiteState && !intentionalReposition && displacement <= anomalyThreshold) return;

    LogWarning("[MotionDiagnostic] kind=%s mode=%s runner=%s dt=%.4f displacement=%.2f previous=(%.3f,%.3f,%.3f) current=(%.3f,%.3f,%.3f) velocity=(%.3f,%.3f,%.3f) grounded=%d grappling=%d\n",
        intentionalReposition ? "checkpoint_reposition" : "unexpected_transform",
        movementMode, runner.name.c_str(), dt, displacement,
        previousPosition.x, previousPosition.y, previousPosition.z,
        runner.position.x, runner.position.y, runner.position.z,
        runner.velocity.x, runner.velocity.y, runner.velocity.z,
        runner.grounded ? 1 : 0, runner.isGrappling ? 1 : 0);
    ++diagnosticEvents;
}

static void updateRunnerMovement(Runner& runner, float dt, bool isLead, float moveXInput, float moveZInput, bool jumpHeld, bool dashHeld, bool slideHeld, bool rightSlideHeld, bool grappleHeld) {
    if (!std::isfinite(dt) || dt <= 0.000001f) return;
    Vec3 previous = runner.position;
    Vec3 previousVelocity = runner.velocity;
    bool checkpointReposition = false;

    // Gameplay actions are pressed once, while grapple remains a hold action.
    // This prevents buffered jumps, slides, and dashes from repeating while a
    // key is held through a landing.
    bool jumpStarted = jumpHeld && !runner.jumpHeld;
    bool jumpReleased = !jumpHeld && runner.jumpHeld;
    bool dashStarted = dashHeld && !runner.dashHeld;
    bool slideStarted = slideHeld && !runner.slideHeld;
    bool rightSlideStarted = rightSlideHeld && !runner.rightSlideHeld;
    runner.jumpHeld = jumpHeld;
    runner.dashHeld = dashHeld;
    runner.slideHeld = slideHeld;
    runner.rightSlideHeld = rightSlideHeld;

    // Grapple Hook logic
    if (grappleHeld && !runner.isGrappling && !runner.grounded) {
        float minDist = 35.0f;
        int bestIdx = -1;
        for (int i = 0; i < (int)gGrappleAnchors.size(); ++i) {
            float d = length(sub(gGrappleAnchors[i].position, runner.position));
            if (d < minDist && gGrappleAnchors[i].position.y > runner.position.y + 1.0f) {
                minDist = d;
                bestIdx = i;
            }
        }
        if (bestIdx != -1) {
            runner.isGrappling = true;
            runner.grappleAnchor = gGrappleAnchors[bestIdx].position;
            runner.grappleRadius = length(sub(runner.position, runner.grappleAnchor));
            gVoice.PlayActionSFX("laser.wav"); 
        }
    }

    if (runner.isGrappling) {
        if (!grappleHeld || jumpStarted || runner.grounded) {
            runner.isGrappling = false;
            if (jumpStarted) {
                runner.velocity.y = 16.0f;
                runner.velocity.x += runner.facing * 8.0f;
                runner.jumpHoldTimer = 0.14f;
            }
        } else {
            // Pendulum Swing Physics
            runner.velocity.x += moveXInput * 25.0f * dt; 
            runner.velocity.z += moveZInput * 20.0f * dt;
            runner.velocity.y -= 32.0f * dt; 

            Vec3 nextPos = add(runner.position, mul(runner.velocity, dt));
            Vec3 dir = sub(nextPos, runner.grappleAnchor);
            float currentDist = length(dir);

            if (currentDist > runner.grappleRadius) {
                nextPos = add(runner.grappleAnchor, mul(normalize(dir), runner.grappleRadius));
            }

            runner.velocity = mul(sub(nextPos, runner.position), 1.0f / dt);
            runner.position = nextPos;
            
            resolveSideCollision(runner, previous);
            updateRunnerAnimationState(runner, dt);
            logRunnerMotionDiagnostic(runner, previous, previousVelocity, dt, "grapple", false);
            return; 
        }
    }

    runner.jumpBuffer = std::max(0.0f, runner.jumpBuffer - dt);
    runner.jumpHoldTimer = std::max(0.0f, runner.jumpHoldTimer - dt);
    runner.dashTimer = std::max(0.0f, runner.dashTimer - dt);
    runner.landTimer = std::max(0.0f, runner.landTimer - dt);
    runner.vaultTimer = std::max(0.0f, runner.vaultTimer - dt);
    runner.slideTimer = std::max(0.0f, runner.slideTimer - dt);
    if (runner.slideTimer <= 0.0f) runner.slideLaneDirection = 0.0f;
    runner.hydroplaneTimer = std::max(0.0f, runner.hydroplaneTimer - dt);
    runner.abilityCooldown = std::max(0.0f, runner.abilityCooldown - dt);

    // Wind force effect
    float windForce = gGame.windSpeed * gGame.windDir;
    if (!runner.grounded) {
        runner.velocity.x += windForce * 0.15f * dt;
    } else {
        runner.velocity.x += windForce * 0.05f * dt;
    }

    // Fatigue and breathing cycle update
    float exertion = length(runner.velocity) / 20.0f;
    if (runner.dashTimer > 0.0f) exertion += 1.5f;
    if (runner.stamina < 30.0f) exertion += 1.0f;
    
    runner.heartRate = approach(runner.heartRate, 60.0f + exertion * 80.0f, dt * 0.1f);
    runner.breathingCycle += dt * (runner.heartRate / 60.0f) * 2.0f;

    runner.breathTimer -= dt;
    if (runner.breathTimer <= 0.0f && runner.grounded && std::fabs(runner.velocity.x) > 6.0f && runner.heartRate > 100.0f) {
        float intensity = clampf((runner.heartRate - 90.0f) / 70.0f, 0.0f, 1.0f);
        gVoice.PlayBreathSFX(add(runner.position, Vec3{0.0f, 1.4f, 0.0f}), intensity);
        runner.breathTimer = 0.9f - intensity * 0.32f;
    }

    // Sweat drops particles
    if (runner.heartRate > 130.0f) {
        runner.sweatTimer -= dt;
        if (runner.sweatTimer <= 0.0f) {
            Particle p;
            p.position = add(runner.position, Vec3{0, 1.5f, 0});
            p.velocity = Vec3{ -runner.facing * 2.0f, -1.0f, (float)(rand()%10-5)*0.1f };
            p.life = 0.5f;
            p.color = RGB(150, 200, 255);
            p.active = true;
            emitGameplayParticle(p);
            runner.sweatTimer = 0.2f;
        }
    }

    // Footstep dust emission
    if (runner.grounded && std::fabs(runner.velocity.x) > 2.0f) {
        runner.stepTimer += dt * std::fabs(runner.velocity.x) * (runner.slideTimer > 0.0f ? 1.8f : 1.0f);
        if (runner.stepTimer > 4.0f) {
            std::string surf = getSurfaceType(runner);
            if (surf == "water") {
                // A low, short-lived spray reads as displaced water; dust would
                // make a wet roof feel disconnected from the runner's feet.
                Particle p;
                p.position = runner.position;
                p.velocity = Vec3{ -runner.facing * 1.4f, 0.55f, (float)(rand() % 12 - 6) * 0.14f };
                p.life = 0.22f;
                p.color = RGB(145, 170, 180);
                p.active = true;
                emitGameplayParticle(p);
            } else if (runner.glowLevel > 0) {
                Particle p;
                p.position = runner.position;
                p.velocity = Vec3{ -runner.facing * 2.0f, (float)(rand() % 10) * 0.2f, (float)(rand() % 20 - 10) * 0.1f };
                p.life = 0.6f + (float)runner.glowLevel * 0.1f;
                Color rayColor = runnerNeonColor(runner);
                p.color = RGB(rayColor.r, rayColor.g, rayColor.b);
                p.active = true;
                emitGameplayParticle(p);
            } else if (surf != "metal") {
                Particle p;
                p.position = runner.position;
                p.velocity = Vec3{ -runner.facing * 3.0f, 1.5f, (float)(rand() % 10 - 5) * 0.2f };
                p.life = 0.4f;
                p.color = RGB(180, 180, 180);
                p.active = true;
                emitGameplayParticle(p);
            }

            gVoice.PlayFootstepSFX(surf, add(runner.position, Vec3{0.0f, 0.75f, 0.0f}), std::fabs(runner.velocity.x), runner.heartRate);
            if (std::fabs(runner.velocity.x) > 18.5f && runner.slideTimer <= 0.0f) {
                gVoice.PlayWindRushSFX(add(runner.position, Vec3{0.0f, 1.2f, 0.0f}), 0.32f);
            }
            runner.stepTimer = 0.0f;
        }
    }

    // Hydroplaning detection logic: triggers when sliding into deep puddles
    if (runner.grounded && runner.slideTimer > 0.0f && gGame.currentSeason == 1 && gGame.weatherIntensity > 0.45f) {
        for (const auto& p : gPuddles) {
            float dx = runner.position.x - p.position.x;
            float dz = runner.position.z - p.position.z;
            if (sqrtf(dx*dx + dz*dz) < p.radius) {
                if (runner.hydroplaneTimer <= 0.0f) {
                    runner.hydroplaneTimer = 1.35f;
                    gGame.message = "HYDROPLANING!";
                    gGame.messageTimer = 1.0f;
                    gVoice.PlayActionSFX("splash.wav");
                    spawnExplosion(runner.position, rgb(102, 191, 255), 0.20f, 10);
                }
            }
        }
    }

    int rIdx = (runner.name == "Naya" ? 0 : 1);
    float speedBonus = 1.0f + (float)gGame.upgrades[rIdx][0] * 0.05f;
    float stamBonus = 1.0f + (float)gGame.upgrades[rIdx][1] * 0.15f;
    float focusBonus = 1.0f + (float)gGame.upgrades[rIdx][2] * 0.15f;

    runner.focus = clampf(runner.focus + (runner.grounded ? 10.0f : 4.0f) * focusBonus * dt, 0.0f, 100.0f);
    runner.stamina = clampf(runner.stamina + (runner.grounded ? 22.0f : 8.0f) * stamBonus * dt, 0.0f, 100.0f);

    if (jumpStarted) {
        runner.jumpBuffer = JUMP_BUFFER_SECONDS;
    }

    if (slideStarted || rightSlideStarted) {
        if (runner.grounded) {
            if (runner.slideTimer <= 0.0f) {
                runner.slideTimer = 0.6f;
                runner.velocity.x = runner.facing * std::max(std::fabs(runner.velocity.x), (isLead ? 19.5f : 16.5f));
                gVoice.PlaySlideSFX(runner.position);
                spawnExplosion(runner.position, runner.trail, 0.12f, 8);
            }
            if (rightSlideStarted) {
                // Keep the right-slide impulse on the same world-Z side as
                // W's regular rightward lane movement.
                runner.slideLaneDirection = skyline::movement::RIGHT_SLIDE_WORLD_Z;
                runner.velocity.z = runner.slideLaneDirection *
                    std::max(std::fabs(runner.velocity.z), runner.name == "Naya" ? 9.3f : 8.4f);
            }
        } else {
            if (slideStarted && !rightSlideStarted && runner.velocity.y > -22.0f) {
                runner.velocity.y = -26.0f;
                runner.slideTimer = 0.5f; 
                gVoice.PlayActionSFX("slam.wav");
            }
        }
    }

    if (runner.grounded) runner.airTime = 0.0f; else runner.airTime += dt;

    float flowMult = 1.0f + (gGame.flow - 1.0f) * 0.5f;
    float runnerBonus = runner.name == "Naya" ? 1.14f : 1.0f;
    float precisionBonus = runner.name == "Sol" ? 1.18f : 1.0f;

    float speed = (isLead ? 17.5f : 15.5f);
    if (runner.hydroplaneTimer > 0.0f) speed = 45.0f; // Massive speed boost

    speed *= runnerBonus * flowMult * speedBonus * (runner.stamina < 18.0f ? 0.78f : 1.0f);
    float groundAccel = (isLead ? 78.0f : 62.0f) * precisionBonus;
    float airAccel = 24.0f;
    float groundFriction = 16.5f;
    float airFriction = 4.8f;
    float accel = runner.grounded ? groundAccel : airAccel;
    float friction = runner.grounded ? groundFriction : airFriction;
    if (gGame.currentSeason == 1 && runner.grounded) {
        friction *= (1.0f - gGame.weatherIntensity * 0.45f);
        accel *= (1.0f - gGame.weatherIntensity * 0.35f);
    }
    if (runner.hydroplaneTimer > 0.0f) {
        friction = 0.05f; // Near-zero friction
        accel = 120.0f;
    }

    float inX = moveXInput;
    float inZ = moveZInput;
    float inLen = sqrtf(inX * inX + inZ * inZ);
    if (inLen > 1.0f) {
        inX /= inLen;
        inZ /= inLen;
    }

    float desiredX = (runner.slideTimer > 0.0f) ? runner.facing * speed : (inX * speed);
    const float laneSpeed = runner.name == "Sol" ? 10.2f : 9.3f;
    float desiredZ = (runner.hydroplaneTimer > 0.0f) ? 0.0f :
        (runner.slideTimer > 0.0f && std::fabs(runner.slideLaneDirection) > 0.5f
            ? runner.slideLaneDirection * laneSpeed : (inZ * laneSpeed)); // Zero steering on hydroplane

    if (std::fabs(moveXInput) > 0.01f && runner.slideTimer <= 0.0f) runner.facing = moveXInput > 0.0f ? 1.0f : -1.0f;

    // The dash has a deliberate, short carry.  Every other movement state
    // responds directly to current intent so releasing movement never turns
    // into an unintended auto-run.
    if (runner.dashTimer > 0.0f) {
        float dashSpeed = runner.name == "Naya" ? 31.5f : 27.5f;
        desiredX = runner.facing * dashSpeed;
    }

    const bool hasXInput = std::fabs(moveXInput) > 0.01f || runner.slideTimer > 0.0f || runner.dashTimer > 0.0f;
    const bool hasZInput = std::fabs(moveZInput) > 0.01f ||
        (runner.slideTimer > 0.0f && std::fabs(runner.slideLaneDirection) > 0.5f);
    if (runner.grounded) {
        float xResponse = hasXInput ? accel : friction * 5.5f;
        if (hasXInput && desiredX * runner.velocity.x < 0.0f) xResponse *= 1.32f;
        runner.velocity.x = moveTowards(runner.velocity.x, desiredX, xResponse * dt);

        float zResponse = hasZInput ? accel * 0.50f : friction * 4.6f;
        runner.velocity.z = moveTowards(runner.velocity.z, desiredZ, zResponse * dt);
    } else {
        // Air steering can alter a trajectory, but it cannot erase momentum.
        if (hasXInput) runner.velocity.x = moveTowards(runner.velocity.x, desiredX, accel * dt);
        else runner.velocity.x *= expf(-0.62f * dt);
        if (hasZInput) runner.velocity.z = moveTowards(runner.velocity.z, desiredZ, 14.0f * dt);
        else runner.velocity.z *= expf(-0.82f * dt);
    }

    if (std::fabs(runner.velocity.x) < 0.04f && !hasXInput) runner.velocity.x = 0.0f;
    if (std::fabs(runner.velocity.z) < 0.04f && !hasZInput) runner.velocity.z = 0.0f;

    bool bufferedJump = runner.jumpBuffer > 0.0f;
    float coyoteWindow = runner.name == "Sol" ? COYOTE_TIME_SOL : COYOTE_TIME_NAYA;
    bool coyote = gGame.time - runner.lastGrounded < coyoteWindow;
    bool wallGrace = gGame.time - runner.lastWall < 0.22f;
    if (bufferedJump) {
        // Grounded is authoritative; lastGrounded only supplies the short
        // grace period after leaving an edge.
        if (runner.grounded || coyote) {
            runner.velocity.y = runner.name == "Naya" ? 17.2f : 16.4f;
            runner.grounded = false;
            runner.jumpBuffer = 0.0f;
            runner.jumpHoldTimer = 0.16f;
            runner.lastGrounded = -999.0f; // Invalidate coyote time immediately so it can never double jump
            runner.stamina = std::max(0.0f, runner.stamina - 8.0f);
            gVoice.PlayActionSFX("jump.wav");
            gVoice.PlaySpatialSFX("char_jump.wav", runner.position, 0.68f, 1.06f);
        } else if (wallGrace) {
            int side = runner.wallSide == 0 ? (runner.facing > 0.0f ? 1 : -1) : runner.wallSide;
            runner.velocity.y = 15.8f;
            runner.velocity.x = -side * (runner.name == "Naya" ? 19.5f : 17.8f);
            runner.facing = runner.velocity.x >= 0.0f ? 1.0f : -1.0f;
            runner.jumpBuffer = 0.0f;
            runner.jumpHoldTimer = 0.12f;
            runner.lastWall = -999.0f; // Invalidate wall grace so player cannot infinite jump on same wall touch
            runner.focus = std::min(100.0f, runner.focus + 8.0f);
            gVoice.PlayActionSFX("jump.wav");
            gGame.syncMultiplier = std::min(5.0f, gGame.syncMultiplier + 0.25f);
            gGame.syncMultiplierTimer = 4.0f;
            gVoice.PlaySpatialSFX("char_jump.wav", runner.position, 0.72f, 1.02f);
        } else if (runner.airJumps > 0) {
            // Each Runner owns one bounded follow-up jump, consumed here and
            // restored only by a resolved landing below.
            runner.velocity.y = DOUBLE_JUMP_IMPULSE;
            runner.airJumps--;
            runner.jumpBuffer = 0.0f;
            runner.jumpHoldTimer = 0.12f;
            spawnExplosion(runner.position, runner.trail, 0.20f, 10);
            gVoice.PlayActionSFX("jump.wav");
            gVoice.PlaySpatialSFX("char_jump.wav", runner.position, 0.7f, 1.08f);
        }
    }

    if (dashStarted && runner.dashReady && gGame.sync >= 10.0f && runner.stamina >= 12.0f) {
        float dashSpeed = runner.name == "Naya" ? 31.5f : 27.5f;
        runner.velocity.x = runner.facing * dashSpeed; runner.velocity.y = std::max(runner.velocity.y, 4.2f);
        runner.dashReady = false; runner.dashTimer = runner.name == "Naya" ? 0.24f : 0.18f;
        runner.stamina = std::max(0.0f, runner.stamina - 18.0f); gGame.sync -= 5.0f;
        gVoice.PlayActionSFX("dash.wav");
        gVoice.PlayWindRushSFX(add(runner.position, Vec3{0.0f, 1.2f, 0.0f}), 0.55f);
        gBoostFOV = 0.90f;
        spawnExplosion(runner.position, rgb(100, 200, 255), 0.22f, 10);
    }

    // Releasing jump early shortens the ascent without affecting buffered
    // presses.  This makes low-clearance jumps and corrective taps readable.
    if (jumpReleased && runner.velocity.y > 0.0f && runner.jumpHoldTimer > 0.0f) {
        runner.velocity.y *= JUMP_RELEASE_CUT;
        runner.jumpHoldTimer = 0.0f;
    }

    // Shortcut Zone detection: sliding through alleyways
    if (runner.slideTimer > 0.0f && gGame.gtaMode) {
        for (const auto& obs : gObstacles) {
            if (obs.kind == "slide_barrier") {
                float dx = std::fabs(runner.position.x - obs.x);
                float dz = std::fabs(runner.position.z - obs.z);
                if (dx < obs.width * 0.5f && dz < obs.depth * 0.5f) {
                    gGame.syncMultiplier = std::min(5.0f, gGame.syncMultiplier + 2.5f * dt);
                    gGame.syncMultiplierTimer = 4.0f;
                }
            }
        }
    }

    float gravity = runner.dashTimer > 0.0f ? 23.0f : 32.0f;
    if (runner.velocity.y < 0.0f) gravity *= 1.18f;                         // heavier fall for satisfying weight
    else if (!runner.grounded && jumpHeld && runner.jumpHoldTimer > 0.0f) gravity *= 0.78f; // short, controllable jump hold
    runner.velocity.y -= gravity * dt;
    runner.velocity.y = std::max(runner.velocity.y, -38.0f);
    runner.position = add(runner.position, mul(runner.velocity, dt));
    if (!gGame.openWorldMode) runner.position.z = clampf(runner.position.z, -10.5f, 10.5f);

    bool sideBlocked = resolveSideCollision(runner, previous);
    if (sideBlocked && runner.jumpBuffer > 0.0f && runner.focus >= 16.0f) {
        int side = runner.wallSide == 0 ? (runner.facing > 0.0f ? 1 : -1) : runner.wallSide;
        runner.velocity.y = 15.2f;
        runner.velocity.x = -side * 18.0f;
        runner.facing = runner.velocity.x >= 0.0f ? 1.0f : -1.0f;
        runner.jumpBuffer = 0.0f;
        runner.vaultTimer = 0.24f;
        runner.focus -= 12.0f;
        gVoice.PlayVaultSFX(runner.position);
    }

    if (runner.position.y < -50.0f) {
        runner.position = runner.name == "Naya" ? gGame.checkpointNaya : gGame.checkpointSol;
        runner.velocity = {0.0f, 0.0f, 0.0f};
        checkpointReposition = true;
        if (!gGame.openWorldMode && gPlayerProfileSelected && !gActiveGameId.empty()) {
            std::string metricError;
            if (!gPlayerDatabase.RecordMissionFailure(
                    gActiveGameId, LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].missionId,
                    metricError)) {
                LogWarning("[ProfileDB] Could not record mission recovery: %s\n", metricError.c_str());
            }
        }
        gGame.sync = std::max(0.0f, gGame.sync - 20.0f);
        gGame.flow = std::max(1.0f, gGame.flow - 0.5f);
        gGame.message = runner.name + " recovered at checkpoint";
        gGame.messageTimer = 2.0f;
    }

    float landingTop = 0.0f; bool landed = false; bool falling = runner.velocity.y <= 0.0f; int platformIdx = -1; int obstacleIdx = -1;
    if (falling && landingSurfaceBetween(previous, runner.position, landingTop, &platformIdx, &obstacleIdx)) {
        landed = true;
    } else {
        SurfaceHit hit;
        if (falling && surfaceAt(runner.position.x, runner.position.z, hit, runner.name == "Sol" ? 0.55f : 0.38f, &platformIdx, &obstacleIdx) &&
            runner.position.y <= hit.top + 0.18f && runner.position.y > hit.top - 2.45f) {
            landingTop = hit.top; landed = true;
        }
    }

    if (!landed && !runner.grounded && runner.velocity.y < 2.6f && runner.focus >= 20.0f) {
        Vec3 snapPosition;
        float mantleTop = 0.0f;
        if (findMantleSurface(runner, mantleTop, snapPosition)) {
            runner.position = snapPosition;
            runner.velocity.y = 0.0f;
            runner.velocity.x = runner.facing * 9.2f;
            runner.vaultTimer = 0.30f;
            runner.focus -= 18.0f;
            gVoice.PlayVaultSFX(runner.position);
            runner.stamina = std::max(0.0f, runner.stamina - 10.0f);
            landingTop = mantleTop;
            landed = true;
        }
    }

    if (landed && runner.airTime > 0.5f && isLead) {
        Runner& other = (runner.name == "Naya") ? gGame.sol : gGame.naya;
        if (other.stamina < 30.0f) {
             gVoice.CharacterSpeakContextual(other, 1); 
        } else {
             gVoice.CharacterSpeakContextual(other, 0); 
        }
    }

    float impactVelocity = std::max(0.0f, -runner.velocity.y);
    if (landed) {
        runner.position.y = landingTop;
        if (runner.velocity.y < 0.0f) runner.velocity.y = 0.0f;
        runner.grounded = true; runner.dashReady = true; runner.lastGrounded = gGame.time;
        float airborneTime = runner.airTime;
        float impactStrength = clampf(std::max((impactVelocity - 4.0f) / 22.0f, (airborneTime - 0.18f) / 1.15f), 0.0f, 1.0f);
        runner.landingImpact = impactStrength;
        runner.airJumps = RUNNER_EXTRA_AIR_JUMPS;

        if (airborneTime > 0.18f) {
            bool isHard = (impactVelocity > 17.5f || impactStrength > 0.80f);
            gVoice.PlayLandingSFX(runner.position, impactStrength, isHard);
            runner.landTimer = 0.14f + impactStrength * 0.12f;
            runner.combo++;
            gGame.flowCombo = std::max(gGame.flowCombo, runner.combo);
            gVoice.PlayActionSFX("grunt.wav");

            // Keep landing feedback readable and inexpensive: one small dust
            // ring for hard impacts, rather than duplicate emission passes.
            if (impactStrength > 0.45f) {
                const std::string impactSurface = getSurfaceType(runner);
                COLORREF impactColor = RGB(200, 200, 200);
                float impactLift = 0.45f;
                if (impactSurface == "metal") {
                    impactColor = RGB(145, 195, 225);
                    impactLift = 0.75f;
                } else if (impactSurface == "water") {
                    impactColor = RGB(125, 175, 220);
                    impactLift = 1.15f;
                } else if (impactSurface == "wood") {
                    impactColor = RGB(175, 132, 84);
                    impactLift = 0.58f;
                }
                for (int i = 0; i < 8; i++) {
                    float ang = (float)i * (PI * 2.0f / 8.0f);
                    Particle p;
                    p.position = runner.position;
                    float spread = 2.5f + impactStrength * 2.5f;
                    p.velocity = Vec3{ cosf(ang) * spread, impactLift, sinf(ang) * spread };
                    p.life = 0.36f + impactStrength * 0.22f;
                    p.color = impactColor;
                    p.active = true;
                    emitGameplayParticle(p);
                }
            }
            gGame.screenShake = std::max(gGame.screenShake, impactStrength * 0.35f);
        }
        runner.airTime = 0.0f;

        if (obstacleIdx != -1 && gObstacles[obstacleIdx].kind == "jump_pad") {
            runner.velocity.y = 28.0f;
            runner.grounded = false;
            runner.jumpHoldTimer = 0.0f;
            gGame.message = runner.name + " launched!";
            gGame.messageTimer = 1.0f;
            spawnExplosion(runner.position, rgb(0, 255, 255));
        }
    } else {
        runner.grounded = false;
        runner.landingImpact = std::max(0.0f, runner.landingImpact - dt * 4.0f);
    }

    // The normal movement path must advance the animation controller too;
    // previously it only ran while grappling, leaving locomotion visually idle.
    updateRunnerAnimationState(runner, dt);
    logRunnerMotionDiagnostic(runner, previous, previousVelocity, dt,
                              checkpointReposition ? "checkpoint_reposition" : "runner",
                              checkpointReposition);
}

// Keep enough samples for a long detour while bounding memory. Samples belong
// to the selected leader and are recorded after collision/landing resolution,
// so the companion replays the same safe route instead of cutting corners.
static const size_t SOL_PATH_HISTORY_LIMIT = 2048;

static Runner& activeLeadRunner() {
    return gGame.lead == 0 ? gGame.naya : gGame.sol;
}

static Runner& activeFollowerRunner() {
    return gGame.lead == 0 ? gGame.sol : gGame.naya;
}

static LeadPathSample makeLeadPathSample() {
    const Runner& lead = activeLeadRunner();
    LeadPathSample sample{};
    sample.position = lead.position;
    sample.velocity = lead.velocity;
    sample.distance = 0.0f;
    sample.facing = lead.facing;
    sample.dashTimer = lead.dashTimer;
    sample.slideTimer = lead.slideTimer;
    sample.vaultTimer = lead.vaultTimer;
    sample.landTimer = lead.landTimer;
    sample.airTime = lead.airTime;
    sample.grounded = lead.grounded;
    sample.dashReady = lead.dashReady;
    sample.grappling = lead.isGrappling;
    return sample;
}

static bool pathStateChanged(const LeadPathSample& a, const LeadPathSample& b) {
    return a.grounded != b.grounded ||
           a.dashReady != b.dashReady ||
           a.grappling != b.grappling ||
           std::fabs(a.facing - b.facing) > 0.01f ||
           std::fabs(a.dashTimer - b.dashTimer) > 0.035f ||
           std::fabs(a.slideTimer - b.slideTimer) > 0.035f ||
           std::fabs(a.vaultTimer - b.vaultTimer) > 0.035f ||
           std::fabs(a.landTimer - b.landTimer) > 0.035f;
}

static void recordLeadPathSample() {
    LeadPathSample sample = makeLeadPathSample();
    if (gLeadPathHistory.empty()) {
        gLeadPathHistory.push_back(sample);
        gFollowerPathDistance = sample.distance;
        return;
    }

    LeadPathSample& previous = gLeadPathHistory.back();
    const float segmentLength = length(sub(sample.position, previous.position));
    sample.distance = previous.distance + segmentLength;
    const bool velocityChanged = length(sub(sample.velocity, previous.velocity)) > 0.05f;

    // A stopped leader does not need 60 identical samples each second. Keep
    // the latest state in place without growing history while both runners idle.
    if (segmentLength < 0.001f && !velocityChanged && !pathStateChanged(sample, previous)) {
        sample.distance = previous.distance;
        previous = sample;
        return;
    }

    gLeadPathHistory.push_back(sample);
    while (gLeadPathHistory.size() > SOL_PATH_HISTORY_LIMIT) {
        gLeadPathHistory.pop_front();
    }

    // If a long interruption made the old portion unavailable, restart from
    // the oldest retained valid segment rather than snapping across the map.
    if (gFollowerPathDistance < gLeadPathHistory.front().distance) {
        gFollowerPathDistance = gLeadPathHistory.front().distance;
        gFollowerPathAcquired = false;
    }
}

static LeadPathSample interpolateLeadPathSample(const LeadPathSample& a, const LeadPathSample& b, float t, float distance) {
    LeadPathSample result = t < 0.5f ? a : b;
    result.position = add(a.position, mul(sub(b.position, a.position), t));
    result.velocity = add(a.velocity, mul(sub(b.velocity, a.velocity), t));
    result.distance = distance;
    result.facing = lerpf(a.facing, b.facing, t);
    result.dashTimer = lerpf(a.dashTimer, b.dashTimer, t);
    result.slideTimer = lerpf(a.slideTimer, b.slideTimer, t);
    result.vaultTimer = lerpf(a.vaultTimer, b.vaultTimer, t);
    result.landTimer = lerpf(a.landTimer, b.landTimer, t);
    result.airTime = lerpf(a.airTime, b.airTime, t);
    return result;
}

static LeadPathSample sampleLeadPath(float distance) {
    if (distance <= gLeadPathHistory.front().distance) return gLeadPathHistory.front();
    if (distance >= gLeadPathHistory.back().distance) return gLeadPathHistory.back();

    size_t low = 0;
    size_t high = gLeadPathHistory.size() - 1;
    while (low + 1 < high) {
        const size_t middle = low + (high - low) / 2;
        if (gLeadPathHistory[middle].distance < distance) low = middle;
        else high = middle;
    }

    const LeadPathSample& a = gLeadPathHistory[low];
    const LeadPathSample& b = gLeadPathHistory[high];
    const float span = b.distance - a.distance;
    const float t = span > 0.0001f ? clampf((distance - a.distance) / span, 0.0f, 1.0f) : 1.0f;
    return interpolateLeadPathSample(a, b, t, distance);
}

static void applyFollowerPathState(const LeadPathSample& sample, float dt) {
    Runner& follower = activeFollowerRunner();
    follower.facing = sample.facing;
    follower.grounded = sample.grounded;
    follower.dashReady = sample.dashReady;
    follower.dashTimer = std::max(0.0f, sample.dashTimer);
    follower.slideTimer = std::max(0.0f, sample.slideTimer);
    follower.vaultTimer = std::max(0.0f, sample.vaultTimer);
    follower.landTimer = std::max(0.0f, sample.landTimer);
    follower.airTime = std::max(0.0f, sample.airTime);
    follower.isGrappling = sample.grappling;
    follower.jumpHeld = false;
    follower.dashHeld = false;
    follower.slideHeld = false;
    follower.rightSlideHeld = false;
    follower.slideLaneDirection = 0.0f;
    if (follower.grounded) follower.lastGrounded = gGame.time;
    updateRunnerAnimationState(follower, dt);
}

static bool advanceFollowerAlongRecordedPath(float nextDistance, float dt) {
    Runner& follower = activeFollowerRunner();
    const Vec3 previousPosition = follower.position;
    const LeadPathSample sample = sampleLeadPath(nextDistance);
    follower.position = sample.position;

    // The path itself has already been collision-resolved by the leader. This
    // check protects the follower from later dynamic obstructions without
    // applying a corrective steering response that could leave the route.
    if (resolveSideCollision(follower, previousPosition)) {
        follower.position = previousPosition;
        follower.velocity = Vec3{0.0f, 0.0f, 0.0f};
        return false;
    }

    follower.velocity = dt > 0.0001f ? mul(sub(follower.position, previousPosition), 1.0f / dt) : Vec3{0.0f, 0.0f, 0.0f};
    gFollowerPathDistance = nextDistance;
    applyFollowerPathState(sample, dt);
    return true;
}

static void updateFollowerPath(float dt) {
    if (gLeadPathHistory.empty() || dt <= 0.0f) return;

    const float oldestDistance = gLeadPathHistory.front().distance;
    const float newestDistance = gLeadPathHistory.back().distance;
    Runner& lead = activeLeadRunner();
    Runner& follower = activeFollowerRunner();
    const float leaderSpeed = length(lead.velocity);
    const float desiredGap = clampf(3.75f + leaderSpeed * 0.08f, 3.75f, 5.25f);
    const float targetDistance = std::max(oldestDistance, newestDistance - desiredGap);

    if (gFollowerPathDistance < oldestDistance || gFollowerPathDistance > newestDistance) {
        gFollowerPathDistance = oldestDistance;
        gFollowerPathAcquired = false;
    }

    if (!gFollowerPathAcquired) {
        const LeadPathSample anchor = sampleLeadPath(gFollowerPathDistance);
        const Vec3 previousPosition = follower.position;
        const Vec3 toAnchor = sub(anchor.position, previousPosition);
        const float distanceToAnchor = length(toAnchor);
        const float reacquireSpeed = clampf(12.0f + leaderSpeed, 12.0f, 28.0f);
        if (distanceToAnchor > 0.0001f) {
            const float step = std::min(distanceToAnchor, reacquireSpeed * dt);
            follower.position = add(previousPosition, mul(toAnchor, step / distanceToAnchor));
            if (resolveSideCollision(follower, previousPosition)) {
                follower.position = previousPosition;
                follower.velocity = Vec3{0.0f, 0.0f, 0.0f};
                return;
            }
            follower.velocity = mul(sub(follower.position, previousPosition), 1.0f / dt);
        } else {
            follower.velocity = Vec3{0.0f, 0.0f, 0.0f};
        }
        applyFollowerPathState(anchor, dt);
        if (length(sub(anchor.position, follower.position)) <= 0.05f) {
            follower.position = anchor.position;
            gFollowerPathAcquired = true;
        }
        return;
    }

    // Do not move backward when the leader rapidly slows down. Preserve path
    // order and restore the normal gap as the leader continues along the route.
    const float progressTarget = std::max(gFollowerPathDistance, targetDistance);
    const float remainingDistance = progressTarget - gFollowerPathDistance;
    const LeadPathSample target = sampleLeadPath(progressTarget);
    const float catchUpSpeed = clampf(remainingDistance * 4.0f, 0.0f, 8.0f);
    const float replaySpeed = std::max(0.35f, length(target.velocity)) + catchUpSpeed;
    const float advance = std::min(remainingDistance, replaySpeed * dt);
    advanceFollowerAlongRecordedPath(gFollowerPathDistance + advance, dt);
}

static void updateDualRunnerSystem(float dt) {
    auto updateWeaponLogic = [&](Runner& r, bool firePressed) {
        float oldCd = r.weaponCooldown;
        r.weaponCooldown -= dt;
        
        // Trigger reload sound effect when cooldown finishes
        if (oldCd > 0.0f && r.weaponCooldown <= 0.0f && gGame.gtaMode) {
            gVoice.PlaySpatialSFX("gun_reload.wav", r.position, 0.6f);
        }

        float range = 40.0f + (float)r.weaponRangeLevel * 12.0f;
        float cdBase = 0.8f - (float)r.weaponCooldownLevel * 0.1f;
        float stamCost = 12.0f - (float)r.weaponEfficiencyLevel * 1.5f;
        
        if (r.weaponCooldown < cdBase * 0.25f) r.isFiringWeapon = false;
        if (firePressed && r.weaponCooldown <= 0.0f && r.stamina >= (stamCost + 3.0f) && gGame.gtaMode) {
            int targetIdx = -1;
            int hazardIdx = -1;
            float minDist = range;

            // Check Drones
            for (int i = 0; i < (int)gDrones.size(); i++) {
                if (!gDrones[i].isPolice) continue;
                float d = length(sub(gDrones[i].position, r.position));
                if (d < minDist) {
                    minDist = d;
                    targetIdx = i;
                    hazardIdx = -1;
                }
            }

            // Check Hazards
            for (int i = 0; i < (int)gHazards.size(); i++) {
                if (gHazards[i].triggered && gHazards[i].type == HazardType::Barrel) continue;
                float d = length(sub(gHazards[i].position, r.position));
                if (d < minDist) {
                    minDist = d;
                    hazardIdx = i;
                    targetIdx = -1;
                }
            }

            if (hazardIdx != -1) {
                r.isFiringWeapon = true;
                r.weaponTarget = gHazards[hazardIdx].position;
                r.weaponCooldown = cdBase;
                r.stamina -= stamCost;
                
                // Play runner-specific gunshot sound
                if (r.name == "Naya") {
                    gVoice.PlaySpatialSFX("gun_pistol.wav", r.position, 0.85f);
                } else {
                    gVoice.PlaySpatialSFX("gun_rifle.wav", r.position, 0.85f);
                }

                Hazard& h = gHazards[hazardIdx];
                if (h.type == HazardType::Barrel) {
                    h.triggered = true;
                    spawnExplosion(h.position, rgb(255, 50, 50));
                    gVoice.PlayActionSFX("explosion.wav");
                    for (int j = (int)gDrones.size() - 1; j >= 0; j--) {
                        if (length(sub(gDrones[j].position, h.position)) < 15.0f) {
                            spawnExplosion(gDrones[j].position, r.trail);
                            gDrones.erase(gDrones.begin() + j);
                            gScore += (int)(100 * gGame.syncMultiplier);
                        }
                    }
                } else {
                    h.triggered = true;
                    h.activeTimer = 5.0f;
                    gVoice.PlayActionSFX("electricity.wav");
                }
                
                // Play bullet impact sound at target position
                gVoice.PlaySpatialSFX("bullet_impact.wav", h.position, 0.9f);

                gGame.message = "HAZARD TRIGGERED!";
                gGame.messageTimer = 1.0f;
            } else if (targetIdx != -1) {
                r.isFiringWeapon = true;
                r.weaponTarget = gDrones[targetIdx].position;
                r.weaponCooldown = cdBase;
                r.stamina -= stamCost;
                
                // Play runner-specific gunshot sound
                if (r.name == "Naya") {
                    gVoice.PlaySpatialSFX("gun_pistol.wav", r.position, 0.85f);
                } else {
                    gVoice.PlaySpatialSFX("gun_rifle.wav", r.position, 0.85f);
                }

                // Play bullet impact sound at target position
                gVoice.PlaySpatialSFX("bullet_impact.wav", gDrones[targetIdx].position, 0.9f);

                spawnExplosion(gDrones[targetIdx].position, r.trail);
                gDrones.erase(gDrones.begin() + targetIdx);
                gScore += (int)(250 * gGame.syncMultiplier);
                gGame.message = "NEURAL PULSE: DRONE NEUTRALIZED";
                gGame.messageTimer = 1.0f;
            } else {
                // Shoot but miss (play gunshot and spatial ricochet sound ahead)
                r.isFiringWeapon = true;
                r.weaponCooldown = cdBase;
                r.stamina -= stamCost * 0.5f;
                
                if (r.name == "Naya") {
                    gVoice.PlaySpatialSFX("gun_pistol.wav", r.position, 0.85f);
                } else {
                    gVoice.PlaySpatialSFX("gun_rifle.wav", r.position, 0.85f);
                }
                
                Vec3 ricochetPos = add(r.position, Vec3{r.facing * 15.0f, 0.0f, 0.0f});
                gVoice.PlaySpatialSFX("ricochet.wav", ricochetPos, 0.7f, 0.9f + (float)(rand() % 30) * 0.01f);
            }
        }
    };

    if (gGame.inVehicle && gGame.gtaMode) {
        updateWeaponLogic(gGame.naya, keyDown('X'));
        updateWeaponLogic(gGame.sol, keyDown('M'));
        recordLeadPathSample();
        updateVehicleDriving(dt);
        recordLeadPathSample();
        updateFollowerPath(dt);
        return;
    }

    if (gGame.gtaMode && !gGame.inVehicle) {
        float dNaya = length(sub(gGame.naya.position, gGame.weaponShopPos)), dSol = length(sub(gGame.sol.position, gGame.weaponShopPos));
        if (dNaya < 8.0f || dSol < 8.0f) {
            gGame.message = "PRESS 'H' TO ENTER WEAPON ARMORY"; gGame.messageTimer = 0.1f;
            if (keyDown('H')) { gGame.phase = Phase::WeaponShop; gGame.menuSelectedWeaponItem = 0; }
        }
    }

    const skyline::movement::KeyboardIntent movementIntent = skyline::movement::ResolveKeyboardIntent(
        keyDown('A'), keyDown('D'), keyDown(VK_LEFT), keyDown(VK_RIGHT),
        keyDown('W'), keyDown('S'), keyDown(VK_UP), keyDown(VK_DOWN),
        keyDown(VK_CONTROL), keyDown(VK_SPACE), keyDown(VK_SHIFT), keyDown('V'));
    Runner& controlledRunner = activeLeadRunner();
    bool nayaFirePressed = keyDown('X');

    bool solFirePressed = keyDown('M');

    updateWeaponLogic(gGame.naya, nayaFirePressed);
    updateWeaponLogic(gGame.sol, solFirePressed);

    recordLeadPathSample();
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
    static unsigned int movementInputDiagnosticCount = 0;
    static bool movementDiagnosticPreviousW = false;
    static bool movementDiagnosticPreviousControl = false;
    const bool movementDiagnosticW = keyDown('W');
    const bool movementDiagnosticControl = keyDown(VK_CONTROL);
    const Vec3 movementDiagnosticBefore = controlledRunner.position;
    if (movementInputDiagnosticCount < 256 &&
        ((movementDiagnosticW && !movementDiagnosticPreviousW) ||
         (movementDiagnosticControl && !movementDiagnosticPreviousControl))) {
        LogStartup("[MovementInputDiagnostic] stage=pre runner=%s selectedLead=%s W=%d Ctrl=%d laneInput=(%.1f,%.1f) pos=(%.3f,%.3f,%.3f) vel=(%.3f,%.3f,%.3f) slide=%.3f grounded=%d anim=%d dt=%.4f\n",
            controlledRunner.name.c_str(),
            gGame.lead == 0 ? "Naya" : "Sol", movementDiagnosticW ? 1 : 0,
            movementDiagnosticControl ? 1 : 0, movementIntent.moveX, movementIntent.moveZ,
            movementDiagnosticBefore.x, movementDiagnosticBefore.y, movementDiagnosticBefore.z,
            controlledRunner.velocity.x, controlledRunner.velocity.y, controlledRunner.velocity.z,
            controlledRunner.slideTimer, controlledRunner.grounded ? 1 : 0,
            controlledRunner.animationState, dt);
        ++movementInputDiagnosticCount;
    }
#endif
    updateRunnerMovement(controlledRunner, dt, true, movementIntent.moveX, movementIntent.moveZ,
        movementIntent.jumpHeld, movementIntent.dashHeld, movementIntent.slideHeld,
        movementIntent.rightSlideHeld, movementIntent.grappleHeld);
#if SKYLINE_WORLD_SIMULATION_DIAGNOSTICS
    if (movementInputDiagnosticCount < 256 &&
        (movementDiagnosticW || movementDiagnosticControl || controlledRunner.slideTimer > 0.0f)) {
        SurfaceHit movementRoof;
        const bool hasRoof = surfaceAt(controlledRunner.position.x, controlledRunner.position.z, movementRoof, 0.0f);
        LogStartup("[MovementInputDiagnostic] stage=post runner=%s selectedLead=%s W=%d Ctrl=%d rightSlide=%d laneInput=(%.1f,%.1f) pos=(%.3f,%.3f,%.3f) delta=(%.3f,%.3f,%.3f) vel=(%.3f,%.3f,%.3f) slide=%.3f slideDir=%.1f grounded=%d anim=%d roof=%d roofZ=(%.3f,%.3f) dt=%.4f\n",
            controlledRunner.name.c_str(),
            gGame.lead == 0 ? "Naya" : "Sol", movementDiagnosticW ? 1 : 0,
            movementDiagnosticControl ? 1 : 0, movementIntent.rightSlideHeld ? 1 : 0,
            movementIntent.moveX, movementIntent.moveZ,
            controlledRunner.position.x, controlledRunner.position.y, controlledRunner.position.z,
            controlledRunner.position.x - movementDiagnosticBefore.x,
            controlledRunner.position.y - movementDiagnosticBefore.y,
            controlledRunner.position.z - movementDiagnosticBefore.z,
            controlledRunner.velocity.x, controlledRunner.velocity.y, controlledRunner.velocity.z,
            controlledRunner.slideTimer, controlledRunner.slideLaneDirection,
            controlledRunner.grounded ? 1 : 0,
            controlledRunner.animationState, hasRoof ? 1 : 0,
            hasRoof ? movementRoof.minZ : 0.0f, hasRoof ? movementRoof.maxZ : 0.0f, dt);
        ++movementInputDiagnosticCount;
    }
    movementDiagnosticPreviousW = movementDiagnosticW;
    movementDiagnosticPreviousControl = movementDiagnosticControl;
#endif
    recordLeadPathSample();
    updateFollowerPath(dt);
    float syncBonus = 1.0f + (float)(gGame.upgrades[0][3] + gGame.upgrades[1][3]) * 0.05f;

    float dist = length(sub(gGame.naya.position, gGame.sol.position));
    if (dist >= 2.5f && dist <= 7.0f) {
        gGame.sync += dt * 18.0f * syncBonus;
    } else {
        gGame.sync -= dt * 10.0f;
    }

    gGame.sync = clampf(gGame.sync, 0.0f, 100.0f);

    bool comboPressed = keyDown('E');
    if (comboPressed && gGame.sync > 70.0f) {
        performSyncLeap();
        gGame.sync = 20.0f;
    }

    gGame.flow -= dt * 2.5f;
    if (gGame.flow < 0.0f) gGame.flow = 0.0f;

    gGame.syncMultiplierTimer = std::max(0.0f, gGame.syncMultiplierTimer - dt);
    if (gGame.syncMultiplierTimer <= 0.0f) {
        gGame.syncMultiplier = approach(gGame.syncMultiplier, 1.0f, dt * 0.5f);
    }

    gGame.screenShake = gGame.screenShake * expf(-5.0f * dt);
    if (gNearMissTimer > 0.0f) gNearMissTimer -= dt;
}

static void updateWind(float dt) {
    gGame.windTimer -= dt;
    if (gGame.windTimer <= 0.0f) {
        gGame.windTarget = (float)(rand() % 15);
        gGame.windDir = (rand() % 2 == 0) ? 1.0f : -1.0f;
        gGame.windTimer = 5.0f + (float)(rand() % 10);
    }
    gGame.windSpeed = approach(gGame.windSpeed, gGame.windTarget, dt * 0.2f);
}

static void updateBirds(float dt) {
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    for (auto& b : gBirds) {
        b.flap += dt * 10.0f;
        b.position = add(b.position, mul(b.velocity, dt));
        b.position.x += gGame.windSpeed * gGame.windDir * dt * 0.1f;
        
        float dNaya = length(sub(b.position, gGame.naya.position));
        float dSol = length(sub(b.position, gGame.sol.position));
        float dMin = std::min(dNaya, dSol);

        if (dMin < 12.0f) {
            Vec3 escapeDir = normalize(sub(b.position, (dNaya < dSol ? gGame.naya.position : gGame.sol.position)));
            b.velocity = add(b.velocity, mul(escapeDir, dt * 40.0f));
            if (length(b.velocity) > 20.0f) b.velocity = mul(normalize(b.velocity), 20.0f);
        } else {
            b.velocity = lerpVec(b.velocity, Vec3{5.0f, 0.0f, 0.0f}, dt * 0.5f);
            b.velocity.y = lerpf(b.velocity.y, std::sin(b.flap * 0.42f + b.scale * 6.0f) * 1.35f, 1.0f - expf(-3.0f * dt));
        }
        if (b.position.x > lead.position.x + 100.0f) b.position.x = lead.position.x - 100.0f;
        if (b.position.x < lead.position.x - 120.0f) b.position.x = lead.position.x + 80.0f;
    }
}

static void updatePlanes(float dt) {
    for (size_t i = 0; i < gPlanes.size(); ++i) {
        if (!gPlanes[i].active) continue;
        gPlanes[i].position = add(gPlanes[i].position, mul(gPlanes[i].velocity, dt));
        float avg_runner_x = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
        if (gPlanes[i].position.x > avg_runner_x + 150.0f) gPlanes[i].active = false;
    }
    
    static float plane_timer = 0.0f;
    plane_timer += dt;
    if (plane_timer > (4.0f - gDifficulty * 0.5f)) {
        float avg_x = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
        float spawn_x = avg_x - 50.0f - ((int)(gGame.time * 11) % 40);
        float spawn_z = -8.0f + ((int)(gGame.time * 17) % 5) * 3.0f;
        float speed = 25.0f + gDifficulty * 3.0f;
        spawnPlane(spawn_x, spawn_z, speed);
        plane_timer = 0.0f;
    }
}

static void updateFlyingCars(float dt) {
    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    if (avgX < 650.0f) return;

    static float carTimer = 0.0f;
    carTimer += dt;
    if (carTimer > 0.35f) {
        FlyingCar car;
        bool leftToRight = (rand() % 2 == 0);
        car.position = Vec3{avgX + 130.0f + (float)(rand() % 70), 12.0f + (float)(rand() % 40), leftToRight ? -70.0f : 70.0f};
        car.velocity = Vec3{(float)(rand() % 20 - 10), 0.0f, leftToRight ? 60.0f : -60.0f};
        car.length = 3.5f + (float)(rand() % 3);
        car.color = rgb(100 + rand() % 100, 150 + rand() % 100, 255);
        car.active = true;
        gFlyingCars.push_back(car);
        carTimer = 0.0f;
    }

    for (int i = (int)gFlyingCars.size() - 1; i >= 0; i--) {
        gFlyingCars[i].position = add(gFlyingCars[i].position, mul(gFlyingCars[i].velocity, dt));
        if (std::fabs(gFlyingCars[i].position.z) > 80.0f || gFlyingCars[i].position.x < avgX - 120.0f) {
            gFlyingCars.erase(gFlyingCars.begin() + i);
        }
    }
}

static void updateDragons(float dt) {
    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    for (auto& d : gDragons) {
        if (!d.active) continue;
        d.position = add(d.position, mul(d.velocity, dt));
        d.position.y += std::sin(gGame.time * 2.0f + d.flapPhase) * 0.05f;
        d.flapPhase += dt * 10.0f;
        
        d.fireTimer -= dt;
        if (d.fireTimer <= 0.0f) {
            d.fireTimer = 3.0f + (float)(rand() % 40) * 0.1f;
        }

        if (d.fireTimer > 2.0f && d.fireTimer < 2.8f) {
            Vec3 headPos = add(d.position, Vec3{3.5f, 0.5f, 0.0f});
            for (int i = 0; i < 2; i++) {
                Particle p;
                p.position = headPos;
                p.velocity = Vec3{
                    d.velocity.x + 12.0f + (float)(rand() % 100) * 0.08f,
                    (float)(rand() % 100 - 50) * 0.12f,
                    (float)(rand() % 100 - 50) * 0.12f
                };
                p.life = 0.4f + (float)(rand() % 60) * 0.01f;
                p.color = (rand() % 3 == 0) ? RGB(255, 255, 0) : RGB(255, 100, 0);
                p.active = true;
                emitGameplayParticle(p);
            }
        }

        if (d.position.x > avgX + 220.0f) {
            d.position.x = avgX - 120.0f;
        } else if (d.position.x < avgX - 160.0f) {
            d.position.x = avgX + 180.0f;
        }
    }
}

static void collectEnergyDrinks() {
    Runner* runners[] = { &gGame.naya, &gGame.sol };
    for (size_t i = 0; i < gEnergyDrinks.size(); ++i) {
        if (gEnergyDrinks[i].collected) continue;
        for (int r = 0; r < 2; ++r) {
            Vec3 d = sub(runners[r]->position, gEnergyDrinks[i].position);
            if (std::fabs(d.x) < 2.0f && std::fabs(d.z) < 2.0f && std::fabs(d.y) < 3.5f) {
                gEnergyDrinks[i].collected = true;
                runners[r]->stamina = std::min(100.0f, runners[r]->stamina + 45.0f);
                gScore += (int)(50 * gGame.syncMultiplier);
                gGame.sync = std::min(100.0f, gGame.sync + 2.0f);
                gGame.message = runners[r]->name + " grabbed energy";
                gGame.messageTimer = 1.0f;
                gVoice.PlayActionSFX("drink.wav");
                break;
            }
        }
    }
}

static void updateChemistry(float dt) {
    gGame.chemistryChat.timer = std::max(0.0f, gGame.chemistryChat.timer - dt);
    static float chemistryCooldown = 12.0f;
    chemistryCooldown -= dt;
    if (gGame.sync > 90.0f && chemistryCooldown <= 0.0f && gGame.chemistryChat.timer <= 0.0f) {
        chemistryCooldown = 14.0f;
        Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
        if (lead.stamina < 35.0f) {
            gVoice.CharacterSpeakContextual(lead, 1); 
        } else if (gGame.flow > 1.35f) {
            gVoice.CharacterSpeakContextual(lead, 2); 
        } else {
            gVoice.CharacterSpeakContextual(lead, 0); 
        }
    }

    static bool reachedMaxSync = false;
    if (gGame.sync >= 100.0f) {
        if (!reachedMaxSync && gVoice.dialogueCooldown <= 0.0f) {
            gVoice.CharacterSpeak(true, "MAX SYNC: NEON OVERLINK!");
            reachedMaxSync = true;
        }
    } else {
        reachedMaxSync = false;
    }
}

static void triggerChemistryDialogue(const std::string& text, COLORREF color, float duration) {
    gGame.chemistryChat.text = text;
    gGame.chemistryChat.timer = clampf(duration, 0.5f, 12.0f);
    gGame.chemistryChat.color = color;
    gGame.chemistryChat.duration = gGame.chemistryChat.timer;
}

static void updateCustomizationMenu(float dt) {
    Runner& r = (gCustomize.selectedRunner == 0) ? gCustomize.draftNaya : gCustomize.draftSol;
    gCustomize.selectorLerp = approach(gCustomize.selectorLerp, (float)gCustomize.selectedIndex, 0.15f);
    r.previewRotation += dt * 0.12f;
    r.previewBob += dt * 3.0f;

    bool up = keyDown(VK_UP) || keyDown('W');
    bool down = keyDown(VK_DOWN) || keyDown('S');
    bool left = keyDown(VK_LEFT) || keyDown('A');
    bool right = keyDown(VK_RIGHT) || keyDown('D');
    bool enter = keyDown(VK_RETURN);
    bool escape = keyDown(VK_ESCAPE);

    if (up && !gCustomize.previousUp) {
        gCustomize.selectedIndex = (gCustomize.selectedIndex + 2) % 3;
        gVoice.PlayUISelect();
    }
    if (down && !gCustomize.previousDown) {
        gCustomize.selectedIndex = (gCustomize.selectedIndex + 1) % 3;
        gVoice.PlayUISelect();
    }

    int dir = 0;
    if (left && !gCustomize.previousLeft) dir = -1;
    if (right && !gCustomize.previousRight) dir = 1;

    if (dir != 0) {
        gVoice.PlayUIToggle();
        switch (gCustomize.selectedIndex) {
            case 0: gCustomize.selectedRunner = (gCustomize.selectedRunner + dir + 2) % 2; break;
            case 1:
                r.hairColor = (r.hairColor + dir + COLOR_COUNT) % COLOR_COUNT;
                if (gCustomize.selectedRunner == 0) gCustomize.nayaHairTouched = true;
                else gCustomize.solHairTouched = true;
                break;
            case 2:
                r.outfitColor = (r.outfitColor + dir + COLOR_COUNT) % COLOR_COUNT;
                if (gCustomize.selectedRunner == 0) gCustomize.nayaOutfitTouched = true;
                else gCustomize.solOutfitTouched = true;
                break;
        }
    }

    // Render the color changes through the real rigged-model material path,
    // but keep them on draft copies until the profile save succeeds.
    gCustomize.draftNaya.suit = getPresetColor(gCustomize.draftNaya.outfitColor);
    gCustomize.draftNaya.hair = getPresetColor(gCustomize.draftNaya.hairColor);
    gCustomize.draftSol.suit = getPresetColor(gCustomize.draftSol.outfitColor);
    gCustomize.draftSol.hair = getPresetColor(gCustomize.draftSol.hairColor);

    if (enter && !gCustomize.previousApply && commitCustomizationDraft()) {
        gGame.phase = Phase::Ready;
        gVoice.PlayUIConfirm();
    }
    if (escape && !gCustomize.previousCancel) {
        gGame.phase = Phase::Ready;
        gGame.message = "Appearance changes canceled.";
        gGame.messageTimer = 2.0f;
        gVoice.PlayUIBack();
    }

    gCustomize.previousUp = up;
    gCustomize.previousDown = down;
    gCustomize.previousLeft = left;
    gCustomize.previousRight = right;
    gCustomize.previousApply = enter;
    gCustomize.previousCancel = escape;
}

static void applyStoryChoice(int choice) {
    if (!gGame.storyChoiceActive || (choice != 0 && choice != 1) ||
        gGame.storyChapter < 0 || gGame.storyChapter >= STORY_CHOICE_COUNT) return;

    gGame.storyChoice[gGame.storyChapter] = choice;
    gGame.storyChoiceActive = false;
    StoryChapter& chap = currentStoryChapter();
    if (choice == 0) {
        gGame.message = chap.choiceImpactA;
        gGame.storyTrust += 5;
        gGame.storyResolve += 2;
    } else {
        gGame.message = chap.choiceImpactB;
        gGame.storyTrust -= 5;
        gGame.storyResolve += 10;
    }
    gGame.messageTimer = 4.0f;
    gVoice.PlayUISFX("upgrade.wav");
    saveProgression();
}

static void updateStoryChoice(float dt) {
    if (!gGame.storyChoiceActive) return;

    static bool pUp = false, pDown = false, pEnter = false;
    bool up = keyDown(VK_UP) || keyDown('W') || keyDown(VK_LEFT) || keyDown('A');
    bool down = keyDown(VK_DOWN) || keyDown('S') || keyDown(VK_RIGHT) || keyDown('D');
    bool enter = keyDown(VK_RETURN);

    if (up && !pUp) { gGame.storyChoiceSelection = 0; gVoice.PlayUISFX("select.wav"); }
    if (down && !pDown) { gGame.storyChoiceSelection = 1; gVoice.PlayUISFX("select.wav"); }

    if (enter && !pEnter) {
        applyStoryChoice(gGame.storyChoiceSelection);
    }

    pUp = up; pDown = down; pEnter = enter;
}

static void drawStoryChoice2D() {
    if (!gGame.storyChoiceActive || gGame.phase == Phase::Won) return;
    StoryChapter& chap = currentStoryChapter();
    
    // Dim background
    DrawRectangle(0, 0, gWidth, gHeight, Color{10, 10, 15, 200});
    
    int panelW = 740, panelH = 380;
    int px = (gWidth - panelW)/2, py = (gHeight - panelH)/2;
    
    DrawRectangleRounded(Rectangle{(float)px, (float)py, (float)panelW, (float)panelH}, 0.05f, 10, Color{25, 35, 50, 255});
    DrawRectangleRoundedLines(Rectangle{(float)px, (float)py, (float)panelW, (float)panelH}, 0.05f, 10, 3.0f, GOLD);
    
    DrawTextShadowRaylib("CRITICAL NARRATIVE CHOICE", px + 40, py + 35, 28, GOLD);
    
    // Prompt
    DrawText(chap.choicePrompt.c_str(), px + 45, py + 90, 20, LIGHTGRAY);
    
    for (int i = 0; i < 2; i++) {
        bool sel = (gGame.storyChoiceSelection == i);
        int cy = py + 180 + i * 85;
        
        DrawRectangle(px + 40, cy, panelW - 80, 70, sel ? Color{50, 70, 100, 255} : Color{20, 25, 35, 255});
        DrawRectangleLines(px + 40, cy, panelW - 80, 70, sel ? SKYBLUE : GRAY);
        
        const char* choiceText = (i == 0) ? chap.choiceA.c_str() : chap.choiceB.c_str();
        DrawText(choiceText, px + 70, cy + 22, 22, sel ? WHITE : GRAY);
        
        if (sel) {
            DrawTriangle(Vector2{(float)px + 20, (float)cy + 25}, Vector2{(float)px + 20, (float)cy + 45}, Vector2{(float)px + 35, (float)cy + 35}, SKYBLUE);
        }
    }
    
    DrawTextShadowRaylib("W/S or L/R: SELECT  |  ENTER: CONFIRM", px + 40, py + panelH - 35, 16, GRAY);
}

static void spawnOpenWorldChunk(int cx, int cz, COLORREF theme) {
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
        
        // Validate building parameters before adding to world
        if (gpValidateBuildingParams(bx, bz, bw, bd, bh)) {
            gBuildings.push_back(Building{bx, bz, bw, bd, bh, rgb(30 + rand()%40, 40 + rand()%30, 60 + rand()%30), theme, rand() % 3});
        } else {
            LogStartup("[ChunkSpawn] Skipped invalid building at chunk %d,%d (bx=%f bz=%f bw=%f bd=%f bh=%f)\n", cx, cz, bx, bz, bw, bd, bh);
        }
        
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

        // Procedural Event: Grapple Anchors (High building points)
        if (bh > 5.0f && rand() % 100 < 30) {
            gGrappleAnchors.push_back(GrappleAnchor{Vec3{bx + (float)(rand()%10-5), bh + 8.0f + (float)(rand()%5), bz + (float)(rand()%10-5)}});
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
                p.color = (rand() % 2 == 0) ? rgb(255, 0, 255) : rgb(102, 191, 255);
                p.active = true;
                emitGameplayParticle(p);
            }
        }
    }
}

static void updateDestructibleProps(float dt) {
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    
    for (int i = (int)gProps.size() - 1; i >= 0; i--) {
        auto& p = gProps[i];
        if (!p.active) {
            gProps.erase(gProps.begin() + i);
            continue;
        }

        // Collision with player
        if (length(sub(lead.position, p.position)) < 2.5f) {
            bool inFastVehicle = (gGame.inVehicle && gGame.vehicleIndex >= 0 && gGame.vehicleIndex < gStreetVehicles.size() && std::fabs(gStreetVehicles[gGame.vehicleIndex].speed) > 10.0f);
            if (lead.isFiringWeapon || std::fabs(lead.velocity.x) > 12.0f || inFastVehicle) {
                p.health -= 60.0f;
                if (p.health <= 0.0f) {
                    p.active = false;
                    spawnExplosion(p.position, p.type == PropType::Barrel ? RGB(255, 100, 50) : RGB(200, 150, 100));
                    gVoice.PlaySpatialSFX("explosion.wav", p.position, 1.0f);
                    
                    if (p.type == PropType::Barrel) {
                        lead.velocity.y += 18.0f;
                        lead.velocity.x -= lead.facing * 12.0f;
                        lead.hitTimer = 0.5f;
                        lead.stamina = std::max(0.0f, lead.stamina - 20.0f);
                        gGame.screenShake = 1.0f;
                    } else {
                        gGame.tokens += 10;
                        gScore += (int)(25 * gGame.syncMultiplier);
                        gGame.screenShake = 0.3f;
                    }
                }
            } else {
                // simple wall collision
                if (lead.position.x < p.position.x) lead.position.x = p.position.x - 2.5f;
                else lead.position.x = p.position.x + 2.5f;
                lead.velocity.x = 0;
            }
        }
    }
}

static void updateGangs(float dt) {
    Runner* targets[] = { &gGame.naya, &gGame.sol };
    for (auto& gm : gGangs) {
        if (!gm.active) continue;
        
        // Find closest target (player or police)
        gm.targetIndex = -1;
        float closestDist = 40.0f;
        for (int i = 0; i < 2; i++) {
            float d = length(sub(targets[i]->position, gm.position));
            if (d < closestDist) {
                closestDist = d;
                gm.targetIndex = i;
            }
        }
        
        if (gm.targetIndex != -1) {
            Vec3 tPos = targets[gm.targetIndex]->position;
            Vec3 dir = normalize(sub(tPos, gm.position));
            
            // Move towards target if too far, back away if too close
            if (closestDist > 15.0f) {
                gm.position.x += dir.x * 6.0f * dt;
                gm.position.z += dir.z * 6.0f * dt;
                gm.targetAngle = std::atan2(dir.z, dir.x);
            }
            
            gm.fireTimer -= dt;
            if (gm.fireTimer <= 0.0f && closestDist < 25.0f) {
                // Shoot target
                targets[gm.targetIndex]->stamina = std::max(0.0f, targets[gm.targetIndex]->stamina - 15.0f);
                targets[gm.targetIndex]->hitTimer = 0.4f;
                gGame.screenShake = 0.5f;
                gm.fireTimer = 2.0f;
                gVoice.PlaySpatialSFX("bullet_impact.wav", targets[gm.targetIndex]->position, 0.9f);
                spawnExplosion(gm.position, RGB(255, 200, 100)); // Muzzle flash
            }
        } else {
            // Patrol
            gm.position.x += std::cos(gm.targetAngle) * 3.0f * dt;
            gm.position.z += std::sin(gm.targetAngle) * 3.0f * dt;
            if ((int)(gGame.time * 10) % 50 == 0) gm.targetAngle += (float)(rand() % 200 - 100) / 100.0f;
        }

        // Collision with player attacks
        for (int i = 0; i < 2; i++) {
            if (targets[i]->isFiringWeapon && length(sub(targets[i]->position, gm.position)) < 3.5f) {
                gm.health -= 50.0f;
                if (gm.health <= 0.0f) {
                    gm.active = false;
                    gGame.tokens += 20;
                    spawnExplosion(gm.position, RGB(255, 50, 50));
                }
            }
        }
    }
}

static void updateHelicopters(float dt) {
    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;
    Runner& follow = gGame.lead == 0 ? gGame.sol : gGame.naya;

    for (size_t i = 0; i < gHelicopters.size(); i++) {
        Helicopter& h = gHelicopters[i];
        if (h.occupied && gGame.inHelicopter && gGame.helicopterIndex == (int)i) {
            // Player controlled
            h.rotorSpeed = std::min(20.0f, h.rotorSpeed + dt * 5.0f);
            
            float targetPitch = 0.0f;
            float targetRoll = 0.0f;
            
            if (keyDown('W')) targetPitch = 0.3f;
            if (keyDown('S')) targetPitch = -0.3f;
            if (keyDown('A')) { h.heading -= dt * 1.5f; targetRoll = -0.3f; }
            if (keyDown('D')) { h.heading += dt * 1.5f; targetRoll = 0.3f; }
            if (keyDown(VK_SPACE)) h.verticalSpeed += dt * 15.0f;
            if (keyDown(VK_CONTROL)) h.verticalSpeed -= dt * 15.0f;
            
            h.pitch = lerpf(h.pitch, targetPitch, dt * 2.0f);
                        h.roll = lerpf(h.roll, targetRoll, dt * 2.0f);
            
            // Gravity and lift
            h.verticalSpeed -= dt * 9.8f;
            if (h.rotorSpeed > 10.0f) h.verticalSpeed += dt * 9.8f; // Hover
            h.verticalSpeed *= 0.95f; // drag
            
            h.altitude += h.verticalSpeed * dt;
            if (h.altitude < STREET_Y) { h.altitude = STREET_Y; h.verticalSpeed = 0.0f; }
            
            h.speed = h.pitch * 30.0f;
            h.position.x += std::sin(h.heading) * h.speed * dt;
            h.position.z += std::cos(h.heading) * h.speed * dt;
            h.position.y = h.altitude;
            
            lead.position = h.position;
            follow.position = h.position;
        } else {
            // Idle
            h.rotorSpeed = std::max(0.0f, h.rotorSpeed - dt * 2.0f);
            h.pitch = lerpf(h.pitch, 0.0f, dt);
                        h.roll = lerpf(h.roll, 0.0f, dt);
            if (h.altitude > STREET_Y) {
                h.verticalSpeed -= dt * 9.8f;
                h.altitude += h.verticalSpeed * dt;
                if (h.altitude < STREET_Y) { h.altitude = STREET_Y; h.verticalSpeed = 0.0f; }
                h.position.y = h.altitude;
            }
        }
    }
}

static void updateOpenWorldProcedural() {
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
    gGame.eventTimer -= gSafeFrameDeltaTime;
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

    // Police Scanner Chatter: Periodic audio cues that increase in frequency with Wanted Level
    if (gGame.wantedLevel >= 1) {
        gGame.policeScannerTimer -= gSafeFrameDeltaTime;
        if (gGame.policeScannerTimer <= 0.0f) {
            // Higher wanted level = more frequent scanner activity
            float cooldown = (14.0f / (float)gGame.wantedLevel) + (float)(rand() % 8);
            gGame.policeScannerTimer = cooldown;
            
            int chatterIdx = rand() % 5;
            char chatterFile[64];
            sprintf(chatterFile, "police_chatter_%d.wav", chatterIdx + 1);
            gVoice.PlayActionSFX(chatterFile);
            
            const char* transmissions[] = {
                "SCANNER: Suspects spotted on north sector rooftops.",
                "SCANNER: Intercept pattern 4-beta. Do not lose them.",
                "SCANNER: All aerial units, visual lock confirmed.",
                "SCANNER: Targets showing high sync resonance. Caution.",
                "SCANNER: Dispatch, we need immediate drone reinforcement."
            };
            gGame.message = transmissions[chatterIdx];
            gGame.messageTimer = 2.5f;
        }
    }

    // Cleanup distant objects to keep performance high
    float unloadDist = 600.0f;
    auto tooFar = [&](Vec3 pos) { return std::fabs(pos.x - pPos.x) > unloadDist || std::fabs(pos.z - pPos.z) > unloadDist; };

    gBuildings.erase(std::remove_if(gBuildings.begin(), gBuildings.end(), [&](const Building& b){ return tooFar({b.x, 0, b.z}); }), gBuildings.end());
    gRooftopDetails.erase(std::remove_if(gRooftopDetails.begin(), gRooftopDetails.end(), [&](const RooftopDetail& d){ return tooFar(d.position); }), gRooftopDetails.end());
    gTokens.erase(std::remove_if(gTokens.begin(), gTokens.end(), [&](const Token& t){ return !t.collected && tooFar(t.position); }), gTokens.end());
    gHackTerminals.erase(std::remove_if(gHackTerminals.begin(), gHackTerminals.end(), [&](const HackTerminal& ht){ return tooFar(ht.position); }), gHackTerminals.end());
    gHazards.erase(std::remove_if(gHazards.begin(), gHazards.end(), [&](const Hazard& h){ return tooFar(h.position); }), gHazards.end());
    gGrappleAnchors.erase(std::remove_if(gGrappleAnchors.begin(), gGrappleAnchors.end(), [&](const GrappleAnchor& a){ return tooFar(a.position); }), gGrappleAnchors.end());
    // Clean up loaded chunks list to allow re-entry
    gGame.loadedChunks.erase(std::remove_if(gGame.loadedChunks.begin(), gGame.loadedChunks.end(), [&](const GameState::ChunkCoord& c){ return std::abs(c.x - curCX) > 3 || std::abs(c.z - curCZ) > 3; }), gGame.loadedChunks.end());
}

static void updateSystemAnalysis(float dt) {
    gGame.analysis.fps = dt > 0.000001f ? 1.0f / dt : 0.0f;
    gGame.analysis.frameTime = dt * 1000.0f;
    gGame.analysis.buildingCount = (int)gBuildings.size() + (int)gBackdrop.size();
    gGame.analysis.droneCount = (int)gDrones.size();
    gGame.analysis.particleCount = (int)gParticles.size() + (int)gRainDrops.size();
    gGame.analysis.entityCount = gGame.analysis.buildingCount + gGame.analysis.droneCount + (int)gCitizens.size();
    
    if (gGame.analysis.fps > 55) gGame.analysis.loadStatus = "OPTIMAL";
    else if (gGame.analysis.fps > 30) gGame.analysis.loadStatus = "NOMINAL";
    else gGame.analysis.loadStatus = "STRESSED";
}

static bool isValidMenuMissionSelection() {
    return gGame.menuSelectedSeason >= 0 && gGame.menuSelectedSeason < 3 &&
           gGame.menuSelectedLevel >= 0 &&
           gGame.menuSelectedLevel < getSeasonLevelCount(gGame.menuSelectedSeason) &&
           LEVEL_DEFS[gGame.menuSelectedSeason][gGame.menuSelectedLevel].name != "" &&
           getMissionDifficulty(gGame.menuSelectedSeason, gGame.menuSelectedLevel) != MissionDifficulty::Sandbox;
}

static bool isMenuMissionUnlocked() {
    return isValidMenuMissionSelection();
}

static bool launchSelectedMission() {
    if (!gPlayerProfileSelected || !gPlayerDatabaseReady || !gPlayerDatabase.IsOpen()) {
        gGame.message = "Create or resume a player profile before starting a mission.";
        gGame.messageTimer = 3.0f;
        if (!gPlayerProfileSelected) beginPlayerProfileSelection(false);
        return false;
    }
    if (!isValidMenuMissionSelection()) {
        gGame.message = "INVALID MISSION SELECTION";
        gGame.messageTimer = 1.5f;
        gVoice.PlayUIBack();
        return false;
    }
    if (!isMenuMissionUnlocked()) {
        gGame.message = "MISSION UNAVAILABLE";
        gGame.messageTimer = 2.0f;
        gVoice.PlayUIBack();
        return false;
    }

    gGame.currentSeason = gGame.menuSelectedSeason;
    gGame.currentLevel = gGame.menuSelectedLevel;
    if (!beginProfileMissionAttempt(gGame.currentSeason, gGame.currentLevel)) return false;
    gGame.automaticMissionAdvancePending = false;
    gGame.completionTransitionTimer = 0.0f;
    gGame.openWorldMode = false;
    gGame.gtaMode = false;
    gVoice.PlayUIConfirm();
    gVoice.PlayMissionStartStinger();
    startTransition(TransitionType::ZoomIn, 0.7f, Phase::Running, true);
    return true;
}

static void activateHomeAction(HomeAction action) {
    switch (action) {
        case HomeAction::Play:
            gVoice.PlayUIConfirm();
            startTransition(TransitionType::SlideRight, 0.40f, Phase::CharacterSelect, false);
            break;
        case HomeAction::Customize:
            gVoice.PlayUIConfirm();
            gCustomize.draftNaya = gGame.naya;
            gCustomize.draftSol = gGame.sol;
            gCustomize.draftNaya.previewRotation = 0.0f;
            gCustomize.draftSol.previewRotation = 0.0f;
            gCustomize.selectedRunner = 0;
            gCustomize.selectedIndex = 0;
            gCustomize.selectorLerp = 0.0f;
            gCustomize.previousUp = false;
            gCustomize.previousDown = false;
            gCustomize.previousLeft = false;
            gCustomize.previousRight = false;
            gCustomize.previousApply = false;
            gCustomize.previousCancel = false;
            gCustomize.nayaHairTouched = false;
            gCustomize.nayaOutfitTouched = false;
            gCustomize.solHairTouched = false;
            gCustomize.solOutfitTouched = false;
            gGame.phase = Phase::Customization;
            break;
        case HomeAction::Skills:
            gVoice.PlayUIConfirm();
            gGame.phase = Phase::SkillTree;
            break;
        case HomeAction::Audio:
            gGame.audioReturnPhase = Phase::Ready;
            gGame.audioMenuSelected = 0;
            gGame.phase = Phase::AudioSettings;
            gVoice.PlayUIConfirm();
            break;
        case HomeAction::Controls:
            gGame.controlsReturnPhase = Phase::Ready;
            gGame.phase = Phase::Controls;
            gVoice.PlayUIConfirm();
            break;
        case HomeAction::Count:
            break;
    }
}

static void updateAudioOnEarlyReturn(float dt) {
    // Keep menu and cinematic music streams advancing through phase-specific early returns.
    gVoice.updateDynamicMusic(dt);
    gVoice.updateAllStreams(dt);
}

static void updateGame(float dt) {
    // Capture front-end key edges before any phase-specific early return. This
    // prevents a held key from becoming a fresh action after a menu transition.
    static bool previousHomeC = false;
    static bool previousHomeK = false;
    static bool previousHomeO = false;
    static bool previousHomeH = false;
    const bool homeC = keyDown('C');
    const bool homeK = keyDown('K');
    const bool homeO = keyDown('O');
    const bool homeH = keyDown('H');
    const bool homeCPressed = homeC && !previousHomeC;
    const bool homeKPressed = homeK && !previousHomeK;
    const bool homeOPressed = homeO && !previousHomeO;
    const bool homeHPressed = homeH && !previousHomeH;
    previousHomeC = homeC;
    previousHomeK = homeK;
    previousHomeO = homeO;
    previousHomeH = homeH;

    updateUiAnimations(dt);
    if (gGame.phase != Phase::Paused && gGame.phase != Phase::Controls) {
        updateWorldSimulation(dt);
    }

    const bool enterDown = keyDown(VK_RETURN);
    const bool enterPressed = enterDown && !gGame.previousEnter;
    gGame.previousEnter = enterDown;

    if (gGame.phase == Phase::Profile) {
        updatePlayerProfileScreen();
        updateAudioOnEarlyReturn(dt);
        return;
    }
    if (gGame.phase == Phase::Ready && IsKeyPressed(KEY_F2) && !storyCinematicActive()) {
        beginPlayerProfileSelection(true);
        updateAudioOnEarlyReturn(dt);
        return;
    }

    if (gGame.phase == Phase::Paused || gGame.phase == Phase::Controls) {
        updateTransition(dt);
        if (gGame.phase == Phase::Paused) updatePauseMenu(enterPressed);
        else if (gGame.phase == Phase::Controls) updateControlsMenu(enterPressed);
        updateAudioOnEarlyReturn(dt);
        return;
    }

    for (int i = (int)gHazards.size() - 1; i >= 0; i--) {
        if (gHazards[i].type == HazardType::Substation && gHazards[i].triggered) {
            gHazards[i].activeTimer -= dt;
            if (gHazards[i].activeTimer <= 0.0f) {
                gHazards[i].triggered = false;
            } else {
                // Zap nearby drones
                for (int d = (int)gDrones.size() - 1; d >= 0; d--) {
                    if (length(sub(gDrones[d].position, gHazards[i].position)) < 12.0f) {
                        spawnExplosion(gDrones[d].position, rgb(102, 191, 255));
                        gDrones.erase(gDrones.begin() + d);
                        gScore += (int)(50 * gGame.syncMultiplier);
                    }
                }
            }
        }
        if (gHazards[i].type == HazardType::Barrel && gHazards[i].triggered) {
             gHazards.erase(gHazards.begin() + i);
        }
    }

    gNearMissTimer = std::max(0.0f, gNearMissTimer - dt);
    if (gNearMissTimer > 0.0f) {
        dt *= 0.40f; // Bullet time
    }

    // Update scene/UI transition state each frame
    updateTransition(dt);

    gStoryReplayExitedThisFrame = false;
    updateStoryCinematics(dt);
    if (gStoryReplayExitedThisFrame) {
        updateAudioOnEarlyReturn(dt);
        return;
    }
    if (storyCinematicActive()) {
        gGame.naya.position = gGame.storyCinematic.nayaCutscenePos;
        gGame.sol.position = gGame.storyCinematic.solCutscenePos;
        updateKite(dt);
        updateAudioOnEarlyReturn(dt);
        return;
    }

    if (gGame.storyChoiceActive && gGame.phase != Phase::Won) {
        updateStoryChoice(dt);
        updateAudioOnEarlyReturn(dt);
        return;
    }

    gVoice.dialogueCooldown = std::max(0.0f, gVoice.dialogueCooldown - dt);
    updateChemistry(dt);

    // Modular audio system ticks
    gVoice.updateDynamicMusic(dt);
    Vec3 listenerPos = gGame.lead == 0 ? gGame.naya.position : gGame.sol.position;
    gVoice.updateAmbientZones(dt, listenerPos);
    
    float dayFactor = clampf((gSun.position.y + 120.0f) / 240.0f, 0.0f, 1.0f);
    gVoice.updateWeatherAndDayNight(dt, dayFactor);
    
    if (gGame.inVehicle && gGame.vehicleIndex >= 0 && gGame.vehicleIndex < (int)gStreetVehicles.size()) {
        const auto& v = gStreetVehicles[gGame.vehicleIndex];
        gVoice.updatePlayerEngine(dt, true, v.speed, v.carType);
    } else {
        gVoice.updatePlayerEngine(dt, false, 0.0f, 0);
    }
    
    gVoice.updateTrafficEngineSounds(dt);

    // Skip to next pop music track when 'N' is pressed
    if (keyDown('N')) {
        static float skipCooldown = 0.0f;
        skipCooldown -= dt;
        if (skipCooldown <= 0.0f) {
            gVoice.playlistSkipRequested = true;
            gGame.message = ">> NEXT TRACK >>";
            gGame.messageTimer = 1.5f;
            skipCooldown = 0.5f;  // Prevent rapid-fire skipping
        }
    }

    gVoice.updateAllStreams(dt);

    if (IsMusicReady(gBGM)) UpdateMusicStream(gBGM);

    updateWind(dt);

    updateBirds(dt);

    gGame.time += dt;
    float weatherWave = 0.5f + 0.5f * std::sin(gGame.time * 0.12f + 0.35f);
    float climateBias = 0.0f;
    if (gGame.currentSeason == 0) {
        climateBias = 0.12f;
        gGame.weatherIntensity = clampf(0.08f + weatherWave * 0.16f + climateBias, 0.0f, 0.35f);
    } else if (gGame.currentSeason == 1) {
        gGame.weatherIntensity = clampf(0.32f + weatherWave * 0.45f + 0.08f * std::sin(gGame.time * 0.07f), 0.0f, 1.0f);
    } else {
        climateBias = 0.10f;
        gGame.weatherIntensity = clampf(0.10f + weatherWave * 0.12f + climateBias, 0.0f, 0.35f);
    }
    gGame.flow = std::max(1.0f, gGame.flow - 0.15f * dt);
    gGame.messageTimer = std::max(0.0f, gGame.messageTimer - dt);
    if (gGame.messageTimer <= 0.0f) {
        gGame.message.clear();
    }

    // Update story beats
    if (gGame.phase == Phase::Running && hasMissionStory(gGame.currentSeason, gGame.currentLevel)) {
        StoryChapter& chap = currentStoryChapter();
        float leadX = (gGame.lead == 0 ? gGame.naya.position.x : gGame.sol.position.x);
        float finishX = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
        float triggers[] = { finishX * 0.15f, finishX * 0.38f, finishX * 0.72f };
        
        if (gGame.storyBeatIndex < (int)chap.beats.size()) {
            if (leadX >= triggers[gGame.storyBeatIndex] &&
                !gGame.storyBeatTriggered[gGame.storyBeatIndex] && gVoice.dialogueCooldown <= 0.0f) {
                const CinematicLine& beat = chap.beats[gGame.storyBeatIndex];
                const float voiceDuration = gVoice.PlayDialogueAsset(
                    beat.lineId, beat.speaker, beat.text, beat.voiceAudioPath);
                if (voiceDuration > 0.0f) {
                    triggerChemistryDialogue(beat.speaker + ": " + beat.text, beat.color,
                                             voiceDuration + 0.15f);
                }
                gGame.storyBeatTriggered[gGame.storyBeatIndex] = true;
                gGame.storyBeatIndex++;
            }
        }
        if (gGame.storyCinematic.phase == CinematicStoryPhase::Chase1 &&
            isStoryMission(gGame.currentSeason, gGame.currentLevel) &&
            leadX >= gGame.storyCinematic.setbackTriggerX && gVoice.dialogueCooldown <= 0.0f) {
            triggerStorySetback();
            return;
        }
    }

    if (gGame.phase == Phase::LevelSelect) {
        static bool pReplayStory = false;
        const bool replayStoryDown = keyDown('V');
        const bool replayStoryPressed = replayStoryDown && !pReplayStory;
        pReplayStory = replayStoryDown;
        if (gTransition.active) return;
        if (gGame.menuSelectedSeason < 0 || gGame.menuSelectedSeason >= 3) {
            gGame.menuSelectedSeason = 0;
        }
        int seasonLvlCount = getSeasonLevelCount(gGame.menuSelectedSeason);
        if (seasonLvlCount <= 0) {
            gGame.menuSelectedLevel = 0;
            gGame.phase = Phase::CharacterSelect;
            gGame.message = "NO MISSIONS AVAILABLE";
            gGame.messageTimer = 1.5f;
            return;
        }
        if (gGame.menuSelectedLevel < 0 || gGame.menuSelectedLevel >= seasonLvlCount) {
            gGame.menuSelectedLevel = 0;
        }

        static bool pUp = false, pDown = false, pLeft = false, pRight = false, pEsc = false;
        bool up = keyDown(VK_UP) || keyDown('W');
        bool down = keyDown(VK_DOWN) || keyDown('S');
        bool left = keyDown(VK_LEFT) || keyDown('A');
        bool right = keyDown(VK_RIGHT) || keyDown('D');
        bool esc = keyDown(VK_ESCAPE);
        if (gStoryReplaySuppressEscape) {
            if (esc) esc = false;
            else gStoryReplaySuppressEscape = false;
        }
        bool replayStarted = false;

        if (up && !pUp) {
            gGame.menuSelectedLevel--;
            if (gGame.menuSelectedLevel < 0) gGame.menuSelectedLevel = seasonLvlCount - 1;
            gVoice.PlayUISelect();
        }
        if (down && !pDown) {
            gGame.menuSelectedLevel++;
            if (gGame.menuSelectedLevel >= seasonLvlCount) gGame.menuSelectedLevel = 0;
            gVoice.PlayUISelect();
        }
        if (left && !pLeft) {
            gGame.menuSelectedSeason = (gGame.menuSelectedSeason + 2) % 3;
            gGame.menuSelectedLevel = std::min(gGame.menuSelectedLevel, getSeasonLevelCount(gGame.menuSelectedSeason) - 1);
            gVoice.PlayUISelect();
        }
        if (right && !pRight) {
            gGame.menuSelectedSeason = (gGame.menuSelectedSeason + 1) % 3;
            gGame.menuSelectedLevel = std::min(gGame.menuSelectedLevel, getSeasonLevelCount(gGame.menuSelectedSeason) - 1);
            gVoice.PlayUISelect();
        }

        const bool mouseClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (mouseClick) {
            const Vector2 mouse = GetMousePosition();
            bool handled = false;
            for (int season = 0; season < 3; ++season) {
                if (CheckCollisionPointRec(mouse, missionSeasonBounds(season))) {
                    gGame.menuSelectedSeason = season;
                    gGame.menuSelectedLevel = std::min(gGame.menuSelectedLevel,
                                                       getSeasonLevelCount(season) - 1);
                    gVoice.PlayUISelect();
                    handled = true;
                    break;
                }
            }
            if (!handled) {
                for (int level = 0; level < seasonLvlCount; ++level) {
                    if (CheckCollisionPointRec(mouse, missionLevelBounds(level))) {
                        gGame.menuSelectedLevel = level;
                        gVoice.PlayUISelect();
                        handled = true;
                        break;
                    }
                }
            }
            if (!handled && CheckCollisionPointRec(mouse, missionLaunchBounds())) {
                launchSelectedMission();
                handled = true;
            }
            const bool replayAvailable = hasMissionStory(gGame.menuSelectedSeason, gGame.menuSelectedLevel) &&
                gGame.levelCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
            if (!handled && replayAvailable && CheckCollisionPointRec(mouse, storyReplayBounds())) {
                replayStarted = startStoryCinematicReplay(gGame.menuSelectedSeason, gGame.menuSelectedLevel);
            }
        }

        const bool replayAvailable = hasMissionStory(gGame.menuSelectedSeason, gGame.menuSelectedLevel) &&
            gGame.levelCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel];
        if (!mouseClick && replayStoryPressed && replayAvailable) {
            replayStarted = startStoryCinematicReplay(gGame.menuSelectedSeason, gGame.menuSelectedLevel);
        }
        if (replayStarted) {
            pUp = up; pDown = down; pLeft = left; pRight = right; pEsc = esc;
            return;
        }

        if (enterPressed && !mouseClick && !gTransition.active) launchSelectedMission();
        if (esc && !pEsc && !gTransition.active) {
            startTransition(TransitionType::SlideRight, 0.40f, Phase::CharacterSelect, false);
            gVoice.PlayUIBack();
        }
        
        pUp = up; pDown = down; pLeft = left; pRight = right; pEsc = esc;
        return;
    }

    if (gGame.phase == Phase::WeaponShop) {
        updateWeaponShopMenu(dt);
        return;
    }

    if (gGame.phase == Phase::AudioSettings) {
        updateAudioSettingsMenu(dt);
        return;
    }

    if (gGame.phase == Phase::Running) {
        gGame.levelTimer += dt;
        gGame.sumSyncVal += gGame.sync;
        gGame.syncValTicks++;
        
        float currentXSpeed = (gGame.naya.velocity.x + gGame.sol.velocity.x) * 0.5f;
        gGame.sumXSpeed += currentXSpeed;
        gGame.xSpeedTicks++;
    }
    
    // Record ghost frames
    if (gGame.phase == Phase::Running) {
        gCurrentRunFrames.push_back({gGame.lead == 0 ? gGame.naya.position : gGame.sol.position, gGame.lead == 0 ? gGame.naya.facing : gGame.sol.facing});
        gGame.ghostPlaybackTime += dt;
        updateRadiumPathTrails(dt);
        float bobN = gGame.naya.grounded ? std::sin(gGame.time * 14.0f + gGame.naya.position.x) * 0.12f : 0.0f;
        float bobS = gGame.sol.grounded ? std::sin(gGame.time * 14.0f + gGame.sol.position.x) * 0.12f : 0.0f;
        Vector3 headN = {gGame.naya.position.x, gGame.naya.position.y + bobN + 1.65f, gGame.naya.position.z};
        Vector3 headS = {gGame.sol.position.x, gGame.sol.position.y + bobS + 1.65f, gGame.sol.position.z};
        updateRunnerCharacterSystems(gGame.naya, gNayaHairStrands, headN, 0.30f, dt);
        updateRunnerCharacterSystems(gGame.sol, gSolHairStrands, headS, 0.30f, dt);
    }

    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    for (auto& cloud : gClouds) {
        cloud.position.x += cloud.speed * dt;
        if (cloud.position.x > avgX + 350.0f) cloud.position.x = avgX - 450.0f;
    }

    float skyAngle = gGame.time * 0.05f;
    gSun.position.y = std::cos(skyAngle) * 120.0f;
    gSun.position.x = avgX + std::sin(skyAngle) * 200.0f;

    if (gGame.phase == Phase::Ready && !gTransition.active) {
        static bool previousHomeUp = false;
        static bool previousHomeDown = false;
        const bool homeUp = keyDown(VK_UP) || keyDown('W');
        const bool homeDown = keyDown(VK_DOWN) || keyDown('S');
        if (homeUp && !previousHomeUp) {
            gGame.homeMenuSelected = (gGame.homeMenuSelected + static_cast<int>(HomeAction::Count) - 1) % static_cast<int>(HomeAction::Count);
            gVoice.PlayUISelect();
        }
        if (homeDown && !previousHomeDown) {
            gGame.homeMenuSelected = (gGame.homeMenuSelected + 1) % static_cast<int>(HomeAction::Count);
            gVoice.PlayUISelect();
        }
        previousHomeUp = homeUp;
        previousHomeDown = homeDown;

        HomeAction action = HomeAction::Count;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            action = homeActionAt(GetMousePosition());
            if (action != HomeAction::Count) gGame.homeMenuSelected = static_cast<int>(action);
        } else if (homeCPressed) {
            action = HomeAction::Customize;
        } else if (homeKPressed) {
            action = HomeAction::Skills;
        } else if (homeOPressed) {
            action = HomeAction::Audio;
        } else if (homeHPressed) {
            action = HomeAction::Controls;
        } else if (enterPressed) {
            const int selected = std::max(0, std::min(static_cast<int>(HomeAction::Count) - 1,
                                                      gGame.homeMenuSelected));
            action = static_cast<HomeAction>(selected);
        }
        if (action != HomeAction::Count) {
            activateHomeAction(action);
            return;
        }
    }

    if (gGame.phase == Phase::CarShop) {
        updateCarShopMenu(dt);
        return;
    }
    
    if (gGame.phase == Phase::Customization) {
        updateCustomizationMenu(dt);
        return;
    }

    if (gGame.phase == Phase::SkillTree) {
        static bool pUp = false, pDown = false, pLeft = false, pRight = false, pEsc = false;
        bool up = keyDown(VK_UP) || keyDown('W');
        bool down = keyDown(VK_DOWN) || keyDown('S');
        bool left = keyDown(VK_LEFT) || keyDown('A');
        bool right = keyDown(VK_RIGHT) || keyDown('D');
        bool esc = keyDown(VK_ESCAPE);

        if (up && !pUp) { gGame.menuSkillSelectedStat = (gGame.menuSkillSelectedStat + 4) % 5; gVoice.PlayUISelect(); }
        if (down && !pDown) { gGame.menuSkillSelectedStat = (gGame.menuSkillSelectedStat + 1) % 5; gVoice.PlayUISelect(); }
        if (left && !pLeft) { gGame.menuSelectedCharacter = 0; gVoice.PlayUISelect(); }
        if (right && !pRight) { gGame.menuSelectedCharacter = 1; gVoice.PlayUISelect(); }

        if (enterPressed && !gTransition.active) {
            int r = gGame.menuSelectedCharacter;
            int s = gGame.menuSkillSelectedStat;
            int level = getUpgradeLevel(r, s);
            int cost = (level + 1) * 2;
            if (level < 5 && gGame.tokens >= cost) {
                gGame.tokens -= cost;
                setUpgradeLevel(r, s, level + 1);
                
                // Synchronize glow level to runner properties
                if (s == 4) {
                    if (r == 0) gGame.naya.glowLevel = getUpgradeLevel(0, 4);
                    else gGame.sol.glowLevel = getUpgradeLevel(1, 4);
                }

                gVoice.PlayUISFX("upgrade.wav");
                gGame.message = "NEURAL LINK ENHANCED!";
                saveProgression();
                gGame.messageTimer = 1.0f;
            } else if (level >= 5) {
                gGame.message = "MAX LEVEL REACHED";
                gGame.messageTimer = 1.0f;
            } else {
                gGame.message = "INSUFFICIENT TOKENS";
                gGame.messageTimer = 1.0f;
            }
        }
        if (esc && !pEsc) { gGame.phase = Phase::Ready; gVoice.PlayUIBack(); }

        pUp = up; pDown = down; pLeft = left; pRight = right; pEsc = esc;
        return;
    }

    if (gGame.phase == Phase::CharacterSelect) {
        if (gTransition.active) return;
        static bool pLeft = false, pRight = false, pEsc = false;
        bool left = keyDown(VK_LEFT) || keyDown('A');
        bool right = keyDown(VK_RIGHT) || keyDown('D');
        bool esc = keyDown(VK_ESCAPE);

        if (left && !pLeft) { gGame.menuSelectedCharacter = 0; gVoice.PlayUISelect(); }
        if (right && !pRight) { gGame.menuSelectedCharacter = 1; gVoice.PlayUISelect(); }

        bool mouseClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (mouseClick) {
            const Vector2 mouse = GetMousePosition();
            for (int character = 0; character < 2; ++character) {
                if (CheckCollisionPointRec(mouse, characterCardBounds(character))) {
                    if (gGame.menuSelectedCharacter != character) gVoice.PlayUISelect();
                    gGame.menuSelectedCharacter = character;
                    break;
                }
            }
        }

        bool continueClicked = mouseClick &&
            CheckCollisionPointRec(GetMousePosition(), characterContinueBounds());
        if (continueClicked || (enterPressed && !mouseClick)) {
            gGame.lead = gGame.menuSelectedCharacter;
            gVoice.PlayUIConfirm();
            // Slide into level select for a cleaner UI transition
            startTransition(TransitionType::SlideLeft, 0.45f, Phase::LevelSelect, false);
        }
        if (esc && !pEsc && !gTransition.active) {
            gGame.phase = Phase::Ready;
            gVoice.PlayUIBack();
        }

        pLeft = left; pRight = right; pEsc = esc;
        return;
    }


    if (gGame.phase == Phase::Won) {
        const bool replayDown = keyDown('R');
        const bool replayPressed = replayDown && !gGame.previousRestart;
        gGame.previousRestart = replayDown;
        gGame.previousPause = keyDown('P');
        if (gTransition.active) return;

        if (gPendingCampaignCompletion.active) {
            if (IsKeyPressed(KEY_Y)) completePendingCampaignMission();
            return;
        }

        int resultAction = -1;
        const bool mouseClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (mouseClick) {
            const Vector2 mouse = GetMousePosition();
            if (gGame.storyChoiceActive) {
                for (int choice = 0; choice < 2; ++choice) {
                    if (CheckCollisionPointRec(mouse, missionResultStoryChoiceBounds(choice))) {
                        applyStoryChoice(choice);
                        break;
                    }
                }
            }
            for (int action = 0; action < 3; ++action) {
                if (CheckCollisionPointRec(mouse, missionResultActionBounds(action))) {
                    resultAction = action;
                    break;
                }
            }
        } else if (homeCPressed) {
            resultAction = 0;
        } else if (replayPressed) {
            resultAction = 1;
        } else if (enterPressed) {
            resultAction = 2;
        }

        if (resultAction == 0) {
            int nextSeason = -1;
            int nextLevel = -1;
            if (findNextCampaignMission(gGame.currentSeason, gGame.currentLevel, nextSeason, nextLevel)) {
                gGame.menuSelectedSeason = nextSeason;
                gGame.menuSelectedLevel = nextLevel;
                launchSelectedMission();
            } else {
                startTransition(TransitionType::Fade, 0.5f, Phase::Ready, false);
            }
        } else if (resultAction == 1) {
            gGame.menuSelectedSeason = gGame.currentSeason;
            gGame.menuSelectedLevel = gGame.currentLevel;
            launchSelectedMission();
        } else if (resultAction == 2) {
            gGame.menuSelectedSeason = gGame.currentSeason;
            gGame.menuSelectedLevel = gGame.currentLevel;
            startTransition(TransitionType::Fade, 0.5f, Phase::LevelSelect, false);
        }
        return;
    }

    if (enterPressed && !gTransition.active) {
        if (gGame.phase == Phase::Ready) {
            activateHomeAction(HomeAction::Play);
        }
    }

    bool pause = keyDown('P');
    if (pause && !gGame.previousPause) {
        if (gGame.phase == Phase::Running) {
            gGame.phase = Phase::Paused;
            gGame.pauseMenuSelected = 0;
            gVoice.PlayUIPause();
        }
    }
    gGame.previousPause = pause;

    bool restart = keyDown('R');
    if (restart && !gGame.previousRestart) {
        // Vehicle radio also uses R. Never treat a station change as a full restart,
        // and never jump out of menus/results into a live run.
        bool driving = gGame.gtaMode && gGame.inVehicle && gGame.phase == Phase::Running;
        if (!driving && (gGame.phase == Phase::Running || gGame.phase == Phase::Paused)) {
            if (!beginProfileMissionAttempt(gGame.currentSeason, gGame.currentLevel)) {
                gGame.previousRestart = true;
                return;
            }
            resetGame(false);
            gGame.phase = Phase::Running;
        }
    }
    gGame.previousRestart = restart;

    bool swapPressed = keyDown(VK_TAB) && !gGame.previousSwap;
    if (swapPressed) {
        gGame.lead = 1 - gGame.lead;
        gLeadPathHistory.clear();
        gFollowerPathDistance = 0.0f;
        gFollowerPathAcquired = false;
        gGame.message = "Lead swapped to " + (gGame.lead == 0 ? gGame.naya.name : gGame.sol.name) + ".";
        gVoice.CharacterSpeakContextual(gGame.lead == 0 ? gGame.naya : gGame.sol, 3);
        gVoice.PlayUIToggle();
        gGame.messageTimer = 0.9f;
    }
    gGame.previousSwap = keyDown(VK_TAB);

    static bool pFocus = false;
    bool focusToggle = keyDown('Q') && !pFocus;
    if (focusToggle && gGame.focusMeter > 10.0f) {
        gGame.focusMode = !gGame.focusMode;
    }
    pFocus = keyDown('Q');
    
    const bool syncPressed = skyline::world_simulation::ConsumePressedEdge(
        keyDown('E'), gGame.previousSyncLeap);

    if (gGame.phase != Phase::Running) {
        g_AudioCutoffTarget = 0.38f;
        return;
    }
    refreshWorldSimulationInteractionPrompt();
    if (syncPressed && !tryActivateWorldSimulationInteraction(true) && gGame.sync >= 45.0f) {
        performSyncLeap();
    }
    g_AudioCutoffTarget = (gGame.focusMode ? 0.48f : 1.0f);

    if (gGame.focusMode) {
        gGame.focusMeter -= dt * 25.0f;
        if (gGame.focusMeter <= 0.0f) {
            gGame.focusMode = false;
        }
    } else {
        gGame.focusMeter = std::min(100.0f, gGame.focusMeter + dt * 10.0f);
    }

    float originalDt = dt;
    if (gGame.focusMode) {
        dt *= 0.2f;
    }

    gGame.screenShake = std::max(0.0f, gGame.screenShake - originalDt * 2.5f); 

    tryEnterExitVehicle();
    updateDualRunnerSystem(gGame.focusMode ? originalDt * 1.5f : dt);
    updateTraffic(dt);
    updateDestructibleProps(dt);
    
    // GTA Mode Simulation updates
    spawnPedestrians();
    updatePedestrians(dt);
    updatePoliceVehicles(dt);
    updateGangs(dt);
    updateHelicopters(dt);
    updateMissionSystem(dt);
    updateSafeHouseInteraction();

    updateOpenWorldProcedural();
    updateSystemAnalysis(dt);
    
    updateKite(dt); // Flying Kite Guide

    // Reactive citizens cheering
    for (auto& c : gCitizens) {
        float distNaya = length(sub(c.position, gGame.naya.position));
        float distSol = length(sub(c.position, gGame.sol.position));
        if (distNaya < 12.0f || distSol < 12.0f) {
            c.bob += dt * 15.0f; // Rapid bobbing for cheering animation
        }
    }

    Runner& lead = gGame.lead == 0 ? gGame.naya : gGame.sol;

    // Rain Weather simulation
    if (gGame.currentSeason == 1) {
        int maxDrops = (int)(gGame.weatherIntensity * 400.0f);
        if ((int)gRainDrops.size() < maxDrops) {
            RainDrop r;
            r.position = Vec3{
                lead.position.x + (float)(rand() % 160 - 60),
                lead.position.y + 40.0f + (float)(rand() % 20),
                lead.position.z + (float)(rand() % 40 - 20)
            };
            r.length = 1.0f + (float)(rand() % 10) * 0.1f;
            r.speed = 28.0f + (float)(rand() % 10) + gGame.weatherIntensity * 15.0f;
            gRainDrops.push_back(r);
        }
        for (size_t i = 0; i < gRainDrops.size(); ++i) {
            gRainDrops[i].position.y -= gRainDrops[i].speed * dt;
            gRainDrops[i].position.x += (gRainDrops[i].speed * 0.05f + gGame.windSpeed * gGame.windDir * 0.2f) * dt; 
            if (gRainDrops[i].position.y < lead.position.y - 15.0f) {
                gRainDrops[i].position = Vec3{
                    lead.position.x + (float)(rand() % 160 - 60),
                    lead.position.y + 35.0f + (float)(rand() % 15),
                    lead.position.z + (float)(rand() % 40 - 20)
                };
            }
        }
        
        gLightningFlash = std::max(0.0f, gLightningFlash - dt * 4.0f);
        gLightningTimer -= dt;
        if (gLightningTimer <= 0.0f) {
            gLightningFlash = 0.25f + 0.35f * gGame.weatherIntensity;
            gLightningTimer = 4.0f + (float)(rand() % 60) * 0.1f;
            gLightningPos = Vec3{
                lead.position.x + (float)(rand() % 100 - 30),
                lead.position.y + 30.0f,
                lead.position.z + (float)(rand() % 40 - 20)
            };
            gGame.screenShake = std::max(gGame.screenShake, 0.6f);
            gVoice.PlayActionSFX("thunder.wav");
        }
    } else {
        gRainDrops.clear();
        gLightningFlash = 0.0f;
    }

    // Token collection & Particles
    for (auto& t : gTokens) {
        if (t.collected) continue;
        if (length(sub(gGame.naya.position, t.position)) < 3.2f || length(sub(gGame.sol.position, t.position)) < 3.2f) {
            t.collected = true;
            gGame.tokens++;
            if (!gGame.openWorldMode) MissionManager::TokenCollected(gGame.missionProgress);
            if (gGame.openWorldMode) {
                gGame.openWorldTokens++;
                gGame.cash += 100;
                int oldLevel = gGame.wantedLevel;
                gGame.wantedLevel = std::min(5, gGame.openWorldTokens / 3);
                if (gGame.wantedLevel > oldLevel) {
                    gGame.message = "WANTED LEVEL INCREASED!";
                    gGame.messageTimer = 2.5f;
                    gVoice.PlayActionSFX("alarm.wav");
                }
            }
            gScore += (int)(500 * gGame.syncMultiplier);
            gVoice.PlayActionSFX("token.wav");
            spawnExplosion(t.position, RGB(255, 215, 0));
        }
    }

    // Hack Terminal Interaction
    for (auto& ht : gHackTerminals) {
        if (ht.used) continue;
        if (length(sub(gGame.naya.position, ht.position)) < 2.5f || length(sub(gGame.sol.position, ht.position)) < 2.5f) {
            if (gGame.wantedLevel > 0) {
                ht.used = true;
                gGame.openWorldTokens = std::max(0, gGame.openWorldTokens - 3);
                gGame.wantedLevel = std::min(5, gGame.openWorldTokens / 3);
                gGame.message = "SYSTEMS HACKED: WANTED LEVEL DECREASED";
                gGame.messageTimer = 2.5f;
                gVoice.PlayActionSFX("hack.wav");
                spawnExplosion(ht.position, RGB(0, 255, 100));
            } else {
                gGame.message = "SYSTEMS SECURE: NO BOUNTY DETECTED";
                gGame.messageTimer = 1.0f;
            }
        }
    }

    // Compact in one forward pass. The old reverse-and-erase loop shifted the
    // whole vector once per expired particle, which was visible as spikes
    // whenever an explosion or busy rooftop party expired together.
    size_t particleWrite = 0;
    for (size_t i = 0; i < gParticles.size(); ++i) {
        Particle& particle = gParticles[i];
        particle.position = add(particle.position, mul(particle.velocity, dt));
        particle.velocity.y -= 4.0f * dt;
        particle.life -= dt;
        if (particle.life > 0.0f) {
            if (particleWrite != i) gParticles[particleWrite] = particle;
            ++particleWrite;
        }
    }
    gParticles.resize(particleWrite);

    collectEnergyDrinks();
    updatePlanes(dt);
    updateFlyingCars(dt);
    updateDragons(dt);
    
    if (gGame.checkpoint < (int)gCheckpoints.size() && lead.position.x >= gCheckpoints[gGame.checkpoint].x) {
        gGame.message = gCheckpoints[gGame.checkpoint].label + " reached!";
        gGame.messageTimer = 1.4f;
        gGame.checkpointNaya = gGame.naya.position;
        gGame.checkpointSol = gGame.sol.position;
        gGame.checkpoint++;
        if (!gGame.openWorldMode) {
            MissionManager::CheckpointReached(gGame.missionProgress);
            if (gPlayerProfileSelected && !gActiveGameId.empty()) {
                std::string metricError;
                if (!gPlayerDatabase.RecordMissionCheckpoint(
                        gActiveGameId, LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].missionId,
                        metricError)) {
                    LogWarning("[ProfileDB] Could not record mission checkpoint: %s\n", metricError.c_str());
                }
            }
        }
        gScore += (int)(100 * gGame.syncMultiplier);
        gVoice.PlayActionSFX("checkpoint.wav");
    }

    gGame.naya.hitTimer = std::max(0.0f, gGame.naya.hitTimer - dt);
    gGame.sol.hitTimer = std::max(0.0f, gGame.sol.hitTimer - dt);

    // Near miss detection
    if (!gGame.inVehicle) {
    for (size_t i = 0; i < gObstacles.size(); ++i) {
        const Obstacle& obs = gObstacles[i];
        float dx = obs.x - lead.position.x;
        if (dx >= -1.2f && dx <= 1.2f) {
            float dz = std::fabs(obs.z - lead.position.z);
            float obsHeight = obs.top - obs.bottom;
            float dy = std::fabs((obs.bottom + obs.top) * 0.5f - lead.position.y);
            if (dz < (obs.depth * 0.5f + 1.8f) && dy < (obsHeight * 0.5f + 1.8f)) {
                if (lead.hitTimer <= 0.0f && (int)i != gLastNearMissObstacleIdx) {
                    gLastNearMissObstacleIdx = (int)i;
                    triggerNearMiss(lead);
                }
            }
        }
    }
    }

    for (auto& p : gMovingPlatforms) {
        float t = std::sin(gGame.time * p.speed + p.timeOffset) * 0.5f + 0.5f;
        float oldX = p.x; float oldZ = p.z;
        p.x = lerpf(p.startX, p.endX, t); p.z = lerpf(p.startZ, p.endZ, t);
        if (lead.grounded && lead.position.x >= p.x - p.width * 0.5f && lead.position.x <= p.x + p.width * 0.5f &&
            std::fabs(lead.position.y - p.top) < 0.15f) {
            lead.position.x += (p.x - oldX); lead.position.z += (p.z - oldZ);
        }
    }

    for (auto& d : gDrones) {
        if (d.isPolice) {
            // Pursuit logic: move anchor toward lead player
            Vec3 pPos = (gGame.lead == 0 ? gGame.naya.position : gGame.sol.position);
            float pSpeed = d.isBoss ? d.speed * 1.4f : d.speed;
            Vec3 dir = normalize(sub(pPos, d.position));
            d.position = add(d.position, mul(dir, pSpeed * dt));
            // Stay at a fixed hover height relative to player
            d.position.y = approach(d.position.y, pPos.y + (d.isBoss ? 10.0f : 6.0f), dt * 2.0f);
        } else {
            // Standard patrol logic
            d.angle += d.speed * dt;
            d.position.x = d.anchor.x + std::cos(d.angle) * d.radius;
            d.position.z = d.anchor.z + std::sin(d.angle) * d.radius;
            d.position.y = d.anchor.y + std::sin(gGame.time * 2.0f) * 0.5f;
        }

        d.fireTimer -= dt;
        d.isFiring = false;
        d.isFiringSecondary = false;

        Runner* targets[] = { &gGame.naya, &gGame.sol };
        if (d.isBoss) {
            bool triggered = false;
            for (int i = 0; i < 2; i++) {
                float dist = length(sub(targets[i]->position, d.position));
                if (dist < 28.0f && d.fireTimer <= 0.0f) {
                    triggered = true;
                    if (i == 0) {
                        d.isFiring = true;
                        d.laserTarget = targets[i]->position;
                        d.laserTarget.y += 1.2f;
                    } else {
                        d.isFiringSecondary = true;
                        d.laserTargetSecondary = targets[i]->position;
                        d.laserTargetSecondary.y += 1.2f;
                    }
                    targets[i]->stamina = std::max(0.0f, targets[i]->stamina - 25.0f);
                    targets[i]->hitTimer = 0.4f;
                    gGame.laserHits++;
                    
                    // Play bullet impact sound at hit position
                    gVoice.PlaySpatialSFX("bullet_impact.wav", targets[i]->position, 0.9f);
                }
            }
            if (triggered) {
                d.fireTimer = 1.5f;
                gGame.screenShake = 1.5f;
                gVoice.PlayActionSFX("laser.wav");
            }
        } else {
            for (int i = 0; i < 2; i++) {
                float dist = length(sub(targets[i]->position, d.position));
                if (dist < 18.0f && d.fireTimer <= 0.0f) {
                    d.isFiring = true;
                    d.laserTarget = targets[i]->position;
                    d.laserTarget.y += 1.2f;
                    d.fireTimer = 3.0f;
                    targets[i]->stamina = std::max(0.0f, targets[i]->stamina - 20.0f);
                    targets[i]->hitTimer = 0.35f;
                    gGame.laserHits++;
                    gGame.message = targets[i]->name + " detected! Laser shock.";
                    gGame.messageTimer = 1.0f;
                    gGame.screenShake = 0.75f;
                    gVoice.PlayActionSFX("laser.wav");
                    
                    // Play bullet impact sound at hit position
                    gVoice.PlaySpatialSFX("bullet_impact.wav", targets[i]->position, 0.9f);
                    break;
                }
            }
        }
    }

    const float routeDistance = MissionManager::RouteDistance(gGame.naya.position.x, gGame.sol.position.x);
    MissionManager::Update(gGame.missionProgress, routeDistance, gGame.levelTimer);
    const float averageSync = gGame.syncValTicks > 0
        ? gGame.sumSyncVal / (float)gGame.syncValTicks : gGame.sync;
    const float objectiveStamina = gGame.currentSeason == 0
        ? gGame.naya.stamina : std::min(gGame.naya.stamina, gGame.sol.stamina);
    const float averageSpeed = gGame.xSpeedTicks > 0
        ? gGame.sumXSpeed / (float)gGame.xSpeedTicks : 0.0f;
    MissionManager::UpdateChallenge(gGame.missionProgress, averageSync,
                                    objectiveStamina, gGame.laserHits,
                                    averageSpeed, gGame.syncLeapCount, gGame.flow);
    if (gGame.missionProgress.destinationReached && gGame.phase == Phase::Running) {
        if (hasMissionStory(gGame.currentSeason, gGame.currentLevel) &&
            !gGame.storyCinematic.payoffTriggered) {
            if (gVoice.dialogueCooldown <= 0.0f) triggerStoryPayoff();
            return;
        }
        if (isStoryMission(gGame.currentSeason, gGame.currentLevel) &&
            gGame.storyChapter >= 0 && gGame.storyChapter < STORY_CHOICE_COUNT &&
            gGame.storyChoice[gGame.storyChapter] == -1) {
            gGame.storyChoiceActive = true;
        }
        completeCurrentCampaignMission();
    }

    // Save ghost data if new best time
    if (gGame.phase == Phase::Won && gGame.levelTimer < gGhostRuns[gGame.currentSeason][gGame.currentLevel].bestTime) {
        gGhostRuns[gGame.currentSeason][gGame.currentLevel].bestTime = gGame.levelTimer;
        gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames = gCurrentRunFrames;
    }
}

// ============================================================================
