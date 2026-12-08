#include "SkylineGame.h"

void SkylineGame::updateRunnerMovement(Runner& runner, float dt, bool isLead, float moveXInput, float moveZInput, bool jumpPressed, bool dashPressed, bool slidePressed) {
    Vec3 previous = runner.position;

    runner.jumpBuffer = std::max(0.0f, runner.jumpBuffer - dt);
    runner.dashTimer = std::max(0.0f, runner.dashTimer - dt);
    runner.landTimer = std::max(0.0f, runner.landTimer - dt);
    runner.vaultTimer = std::max(0.0f, runner.vaultTimer - dt);
    runner.slideTimer = std::max(0.0f, runner.slideTimer - dt);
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
            gParticles.push_back(p);
            runner.sweatTimer = 0.2f;
        }
    }

    // Footstep dust emission
    if (runner.grounded && std::fabs(runner.velocity.x) > 2.0f) {
        runner.stepTimer += dt * std::fabs(runner.velocity.x);
        if (runner.stepTimer > 4.0f) {
            Particle p;
            p.position = runner.position;
            p.velocity = Vec3{ -runner.facing * 3.0f, 1.5f, (float)(rand()%10-5)*0.2f };
            p.life = 0.4f;
            p.color = RGB(180, 180, 180);
            p.active = true;
            gParticles.push_back(p);
           // Dynamic Footstep SFX: Pitch shifts higher with speed and heart rate
            if (IsSoundReady(gVoice.sfxFootstep)) {
                float velocityPitch = (std::fabs(runner.velocity.x) / 20.0f) * 0.35f;
                float fatiguePitch = (runner.heartRate - 70.0f) / 110.0f* 0.25f;
                SetSoundPitch(gVoice.sfxFootstep, 0.85f + velocityPitch + fatiguePitch);
                PlaySound(gVoice.sfxFootstep);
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
                    spawnExplosion(runner.position, rgb(102, 191, 255));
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

    if (jumpPressed) {
        runner.jumpBuffer = 0.18f;
        gVoice.PlayActionSFX("jump.wav");
    }

    if (slidePressed) {
        if (runner.grounded) {
            if (runner.slideTimer <= 0.0f) {
                runner.slideTimer = 0.6f;
                runner.velocity.x = std::max(runner.velocity.x, (isLead ? 19.5f : 16.5f));
                gVoice.PlayActionSFX("slide.wav");
                spawnExplosion(runner.position, runner.trail);
            }
        } else {
            if (runner.velocity.y > -22.0f) {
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
    float accel = (isLead ? 72.0f : 56.0f) * precisionBonus;
    float friction = runner.grounded ? 15.5f : 4.0f;
    if (gGame.currentSeason == 1 && runner.grounded) {
        friction *= (1.0f - gGame.weatherIntensity * 0.45f);
        accel *= (1.0f - gGame.weatherIntensity * 0.35f);
    }
    if (runner.hydroplaneTimer > 0.0f) {
        friction = 0.05f; // Near-zero friction
        accel = 120.0f;
    }

    float desiredX = (runner.slideTimer > 0.0f) ? speed : (moveXInput * speed);
    float desiredZ = (runner.hydroplaneTimer > 0.0f) ? 0.0f : (moveZInput * (runner.name == "Sol" ? 10.2f : 9.3f)); // Zero steering

    if (std::fabs(moveXInput) > 0.01f && runner.slideTimer <= 0.0f) runner.facing = moveXInput > 0.0f ? 1.0f : -1.0f;

    runner.velocity.x += (desiredX - runner.velocity.x) * clampf(accel * dt / std::max(1.0f, speed), 0.0f, 1.0f);
    runner.velocity.z += (desiredZ - runner.velocity.z) * clampf(32.0f * dt, 0.0f, 1.0f);

    if (std::fabs(moveXInput) < 0.01f && runner.slideTimer <= 0.0f) runner.velocity.x = lerpf(runner.velocity.x, 0.0f, clampf(friction * dt, 0.0f, 1.0f));
    if (std::fabs(moveZInput) < 0.01f) runner.velocity.z = lerpf(runner.velocity.z, 0.0f, clampf(friction * dt, 0.0f, 1.0f));

    bool bufferedJump = runner.jumpBuffer > 0.0f;
    bool coyote = gGame.time - runner.lastGrounded < (runner.name == "Sol" ? 0.20f : 0.16f);
    bool wallGrace = gGame.time - runner.lastWall < 0.22f;
    if (bufferedJump) {
        if (coyote) {
            runner.velocity.y = runner.name == "Naya" ? 17.2f : 16.4f;
            runner.grounded = false;
            runner.jumpBuffer = 0.0f;
            runner.stamina = std::max(0.0f, runner.stamina - 8.0f);
        } else if (wallGrace) {
            int side = runner.wallSide == 0 ? (runner.facing > 0.0f ? 1 : -1) : runner.wallSide;
            runner.velocity.y = 15.8f;
            runner.velocity.x = -side * (runner.name == "Naya" ? 19.5f : 17.8f);
            runner.facing = runner.velocity.x >= 0.0f ? 1.0f : -1.0f;
            runner.jumpBuffer = 0.0f;
            runner.focus = std::min(100.0f, runner.focus + 8.0f);
        } else if (runner.name == "Sol" && runner.airJumps > 0) {
            runner.velocity.y = 14.8f;
            runner.airJumps--;
            runner.jumpBuffer = 0.0f;
            spawnExplosion(runner.position, runner.trail);
        }
    }

    if (dashPressed && runner.dashReady && gGame.sync >= 10.0f && runner.stamina >= 12.0f) {
        float dashSpeed = runner.name == "Naya" ? 31.5f : 27.5f;
        runner.velocity.x = runner.facing * dashSpeed; runner.velocity.y = std::max(runner.velocity.y, 4.2f);
        runner.dashReady = false; runner.dashTimer = runner.name == "Naya" ? 0.24f : 0.18f;
        runner.stamina = std::max(0.0f, runner.stamina - 18.0f); gGame.sync -= 5.0f;
        gVoice.PlayActionSFX("dash.wav");
        gBoostFOV = 0.55f;
        spawnExplosion(runner.position, rgb(100, 200, 255));
    }

    float gravity = runner.dashTimer > 0.0f ? 23.0f : 32.0f;
    runner.velocity.y -= gravity * dt;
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
    }

    if (runner.position.y < -50.0f) {
        runner.position = runner.name == "Naya" ? gGame.checkpointNaya : gGame.checkpointSol;
        runner.velocity = {0.0f, 0.0f, 0.0f};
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
            runner.velocity.y = 3.4f;
            runner.velocity.x = runner.facing * 9.2f;
            runner.vaultTimer = 0.30f;
            runner.focus -= 18.0f;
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

    if (landed) {
        runner.position.y = landingTop;
        if (runner.velocity.y < 0.0f) runner.velocity.y = 0.0f;
        runner.grounded = true; runner.dashReady = true; runner.lastGrounded = gGame.time;
        if (runner.airTime > 0.18f) {
            runner.landTimer = 0.22f;
            runner.combo++;
            gGame.flowCombo = std::max(gGame.flowCombo, runner.combo);
            gVoice.PlayActionSFX("grunt.wav");

            // Radial ring of dust particles for high impact landing
            if (runner.airTime > 0.8f) {
                for (int i = 0; i < 12; i++) {
                    float ang = (float)i * (PI * 2.0f / 12.0f);
                    Particle p;
                    p.position = runner.position;
                    p.velocity = Vec3{ cosf(ang) * 5.0f, 0.5f, sinf(ang) * 5.0f };
                    p.life = 0.6f;
                    p.color = RGB(200, 200, 200);
                    p.active = true;
                    gParticles.push_back(p);
                }
            }
        }
        runner.airTime = 0.0f;

        if (obstacleIdx != -1 && gObstacles[obstacleIdx].kind == "jump_pad") {
            runner.velocity.y = 28.0f;
            runner.grounded = false;
            gGame.message = runner.name + " launched!";
            gGame.messageTimer = 1.0f;
            spawnExplosion(runner.position, rgb(0, 255, 255));
        }
    } else {
        runner.grounded = false;
    }
}

void SkylineGame::updateDualRunnerSystem(float dt) {
    auto updateWeaponLogic = [&](Runner& r, bool firePressed) {
        r.weaponCooldown -= dt;
        if (r.weaponCooldown < 0.2f) r.isFiringWeapon = false;
        if (firePressed && r.weaponCooldown <= 0.0f && r.stamina >= 15.0f && gGame.gtaMode) {
            int targetIdx = -1;
            float minDist = 35.0f;
            for (int i = 0; i < (int)gDrones.size(); i++) {
                if (!gDrones[i].isPolice) continue;
                float d = length(sub(gDrones[i].position, r.position));
                if (d < minDist) {
                    minDist = d;
                    targetIdx = i;
                }
            }
            if (targetIdx != -1) {
                r.isFiringWeapon = true;
                r.weaponTarget = gDrones[targetIdx].position;
                r.weaponCooldown = 0.75f;
                r.stamina -= 12.0f;
                spawnExplosion(gDrones[targetIdx].position, r.trail);
                gDrones.erase(gDrones.begin() + targetIdx);
                gVoice.PlayActionSFX("laser.wav");
                gScore += 250;
                gGame.message = "NEURAL PULSE: SECURITY DRONE DISABLED";
                gGame.messageTimer = 1.0f;
            }
        }
    };

    if (gGame.inVehicle && gGame.gtaMode) {
        updateVehicleDriving(dt);
        return;
    }
    float nayaMoveXInput = 0.0f;
    if (keyDown('D')) nayaMoveXInput = 1.0f;
    else if (keyDown('A')) nayaMoveXInput = -1.0f;
    float nayaMoveZInput = 0.0f;
    if (keyDown('W')) nayaMoveZInput = 1.0f;
    else if (keyDown('S')) nayaMoveZInput = -1.0f;
    bool nayaJumpPressed = keyDown(VK_SPACE);
    bool nayaDashPressed = keyDown(VK_SHIFT);
    bool nayaSlidePressed = keyDown(VK_CONTROL);
    bool nayaFirePressed = keyDown('X');

    float solMoveXInput = 0.0f;
    if (keyDown(VK_RIGHT)) solMoveXInput = 1.0f;
    else if (keyDown(VK_LEFT)) solMoveXInput = -1.0f;
    float solMoveZInput = 0.0f;
    if (keyDown(VK_UP)) solMoveZInput = 1.0f;
    else if (keyDown(VK_DOWN)) solMoveZInput = -1.0f;
    bool solJumpPressed = keyDown(VK_RSHIFT);
    bool solDashPressed = keyDown(VK_RCONTROL); 
    bool solSlidePressed = keyDown(VK_RCONTROL);
    bool solFirePressed = keyDown('M');

    updateWeaponLogic(gGame.naya, nayaFirePressed);
    updateWeaponLogic(gGame.sol, solFirePressed);

    updateRunnerMovement(gGame.naya, dt, gGame.lead == 0, nayaMoveXInput, nayaMoveZInput, nayaJumpPressed, nayaDashPressed, nayaSlidePressed);
    updateRunnerMovement(gGame.sol, dt, gGame.lead == 1, solMoveXInput, solMoveZInput, solJumpPressed, solDashPressed, solSlidePressed);
       float syncBonus = 1.0f + (float)(gGame.upgrades[0][3] + gGame.upgrades[1][3]) * 0.05f;

    float dist = fabs(gGame.naya.position.z - gGame.sol.position.z);
    if (dist < 1.5f) {
        gGame.sync += dt * 18.0f;
        gGame.sync += dt * 18.0f * syncBonus;
    } else {
        gGame.sync -= dt * 10.0f;
    }
    if (gGame.sync >= 100.0f) {
        Runner& lead = (gGame.lead == 0) ? gGame.naya : gGame.sol;
        Runner& follower = (gGame.lead == 0) ? gGame.sol : gGame.naya;

        float zDiff = lead.position.z - follower.position.z;
        if (std::fabs(zDiff) > 0.1f) {
            follower.velocity.z += zDiff * 18.0f * dt;
            follower.position.z += follower.velocity.z * dt; 
        }
    }

    gGame.sync = clampf(gGame.sync, 0.0f, 100.0f);

    bool comboPressed = keyDown('E');
    if (comboPressed && gGame.sync > 70.0f) {
        performSyncLeap();
        gGame.sync = 20.0f;
    }

    gGame.flow -= dt * 2.5f;
    if (gGame.flow < 0.0f) gGame.flow = 0.0f;

    gGame.screenShake = lerpf(gGame.screenShake, 0.0f, dt * 5.0f);
    if (gNearMissTimer > 0.0f) gNearMissTimer -= dt;
}

void SkylineGame::updateWind(float dt) {
    gGame.windTimer -= dt;
    if (gGame.windTimer <= 0.0f) {
        gGame.windTarget = (float)(rand() % 15);
        gGame.windDir = (rand() % 2 == 0) ? 1.0f : -1.0f;
        gGame.windTimer = 5.0f + (float)(rand() % 10);
    }
    gGame.windSpeed = approach(gGame.windSpeed, gGame.windTarget, dt * 0.2f);
}

void SkylineGame::updateBirds(float dt) {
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
        }
        if (b.position.x > lead.position.x + 100.0f) b.position.x = lead.position.x - 100.0f;
        if (b.position.x < lead.position.x - 120.0f) b.position.x = lead.position.x + 80.0f;
    }
}

void SkylineGame::updatePlanes(float dt) {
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

void SkylineGame::updateFlyingCars(float dt) {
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

void SkylineGame::updateDragons(float dt) {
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
                gParticles.push_back(p);
            }
        }

        if (d.position.x > avgX + 220.0f) {
            d.position.x = avgX - 120.0f;
        } else if (d.position.x < avgX - 160.0f) {
            d.position.x = avgX + 180.0f;
        }
    }
}

void SkylineGame::collectEnergyDrinks() {
    Runner* runners[] = { &gGame.naya, &gGame.sol };
    for (size_t i = 0; i < gEnergyDrinks.size(); ++i) {
        if (gEnergyDrinks[i].collected) continue;
        for (int r = 0; r < 2; ++r) {
            Vec3 d = sub(runners[r]->position, gEnergyDrinks[i].position);
            if (std::fabs(d.x) < 2.0f && std::fabs(d.z) < 2.0f && std::fabs(d.y) < 3.5f) {
                gEnergyDrinks[i].collected = true;
                runners[r]->stamina = std::min(100.0f, runners[r]->stamina + 45.0f);
                gScore += 50;
                gGame.sync = std::min(100.0f, gGame.sync + 2.0f);
                gGame.message = runners[r]->name + " grabbed energy";
                gGame.messageTimer = 1.0f;
                gVoice.PlayActionSFX("drink.wav");
                break;
            }
        }
    }
}

void SkylineGame::updateChemistry(float dt) {
    gGame.chemistryChat.timer = std::max(0.0f, gGame.chemistryChat.timer - dt);
    
    if (gGame.sync > 90.0f && (int)(gGame.time) % 15 == 0 && gGame.chemistryChat.timer <= 0.0f) {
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
        if (!reachedMaxSync) {
            triggerChemistryDialogue("MAX SYNC: NEON OVERLINK!", RGB(255, 255, 255));
            gVoice.CharacterSpeak(true, "MAX SYNC: NEON OVERLINK!");
            reachedMaxSync = true;
        }
    } else {
        reachedMaxSync = false;
    }
}

void SkylineGame::triggerChemistryDialogue(const std::string& text, COLORREF color) {
    gGame.chemistryChat.text = text;
    gGame.chemistryChat.timer = 2.5f;
    gGame.chemistryChat.color = color;
}

void SkylineGame::updateCustomizationMenu(float dt) {
    Runner& r = gGame.naya;
    gCustomize.selectorLerp = approach(gCustomize.selectorLerp, (float)gCustomize.selectedIndex, 0.15f);
    r.previewRotation += dt * 0.8f;
    r.previewBob += dt * 3.0f;

    static bool pUp=false, pDown=false, pLeft=false, pRight=false, pEnter=false;
    bool up = keyDown(VK_UP) || keyDown('W');
    bool down = keyDown(VK_DOWN) || keyDown('S');
    bool left = keyDown(VK_LEFT) || keyDown('A');
    bool right = keyDown(VK_RIGHT) || keyDown('D');
    bool enter = keyDown(VK_RETURN) || keyDown(VK_ESCAPE);

    if (up && !pUp) { gCustomize.selectedIndex--; if (gCustomize.selectedIndex < 0) gCustomize.selectedIndex = 4; }
    if (down && !pDown) { gCustomize.selectedIndex++; if (gCustomize.selectedIndex > 4) gCustomize.selectedIndex = 0; }

    int dir = 0;
    if (left && !pLeft) dir = -1;
    if (right && !pRight) dir = 1;

    if (dir != 0) {
        switch (gCustomize.selectedIndex) {
            case 0: r.bodyType = (r.bodyType + dir + BODY_COUNT) % BODY_COUNT; break;
            case 1: r.hairStyle = (r.hairStyle + dir + HAIR_COUNT) % HAIR_COUNT; break;
            case 2: r.hairColor = (r.hairColor + dir + COLOR_COUNT) % COLOR_COUNT; break;
            case 3: r.outfitStyle = (r.outfitStyle + dir + OUTFIT_COUNT) % OUTFIT_COUNT; break;
            case 4: r.outfitColor = (r.outfitColor + dir + COLOR_COUNT) % COLOR_COUNT; break;
        }
    }

    if (enter && !pEnter) {
        gGame.phase = Phase::Ready;
        r.suit = getPresetColor(r.outfitColor);
        r.hair = getPresetColor(r.hairColor);
    }
    
    pUp = up; pDown = down; pLeft = left; pRight = right; pEnter = enter;
}

void SkylineGame::updateGame(float dt) {
    gNearMissTimer = std::max(0.0f, gNearMissTimer - dt);
    if (gNearMissTimer > 0.0f) {
        dt *= 0.40f; // Bullet time
    }

    gVoice.dialogueCooldown = std::max(0.0f, gVoice.dialogueCooldown - dt);
    updateChemistry(dt);
     // Update looping wind sound based on current environmental speed
    if (IsMusicReady(gVoice.mWind)) {
        UpdateMusicStream(gVoice.mWind);
        float windPitch = 0.75f + (gGame.windSpeed / 15.0f) * 0.55f;
        float windVolume = 0.15f + (gGame.windSpeed / 15.0f) * 0.45f;
        SetMusicPitch(gVoice.mWind, windPitch);
        SetMusicVolume(gVoice.mWind, windVolume);
    }

    updateWind(dt);

    updateBirds(dt);

    gGame.time += dt;
    if (gGame.currentSeason == 1) {
        gGame.weatherIntensity = 0.5f + 0.5f * std::sin(gGame.time * 0.15f);
    } else {
        gGame.weatherIntensity = 0.0f;
    }
    gGame.flow = std::max(1.0f, gGame.flow - 0.15f * dt);
    gGame.messageTimer = std::max(0.0f, gGame.messageTimer - dt);
    if (gGame.messageTimer <= 0.0f) {
        gGame.message.clear();
    }

    if (gGame.phase == Phase::LevelSelect) {
        static bool pUp = false, pDown = false, pLeft = false, pRight = false, pEnter = false, pEsc = false;
        bool up = keyDown(VK_UP) || keyDown('W');
        bool down = keyDown(VK_DOWN) || keyDown('S');
        bool left = keyDown(VK_LEFT) || keyDown('A');
        bool right = keyDown(VK_RIGHT) || keyDown('D');
        bool enter = keyDown(VK_RETURN);
        bool esc = keyDown(VK_ESCAPE);
        
        if (up && !pUp) {
            gGame.menuSelectedLevel--;
            if (gGame.menuSelectedLevel < 0) gGame.menuSelectedLevel = 9;
        }
        if (down && !pDown) {
            gGame.menuSelectedLevel++;
            if (gGame.menuSelectedLevel > 9) gGame.menuSelectedLevel = 0;
        }
        if (left && !pLeft) {
            gGame.menuSelectedSeason = (gGame.menuSelectedSeason + 2) % 3;
        }
        if (right && !pRight) {
            gGame.menuSelectedSeason = (gGame.menuSelectedSeason + 1) % 3;
        }
        if (enter && !pEnter) {
            bool seasonUnlocked = isSeasonUnlocked(gGame.menuSelectedSeason);
            bool levelUnlocked = true;
            if (gGame.menuSelectedLevel > 0) {
                levelUnlocked = gGame.levelCompleted[gGame.menuSelectedSeason][gGame.menuSelectedLevel - 1];
            }
            
            if (seasonUnlocked && levelUnlocked) {
                gGame.currentSeason = gGame.menuSelectedSeason;
                gGame.currentLevel = gGame.menuSelectedLevel;
                resetGame();
                gGame.phase = Phase::Running;
            } else {
                gGame.message = "MISSION LOCKED!";
                gGame.messageTimer = 1.5f;
            }
        }
        if (esc && !pEsc) {
            gGame.phase = Phase::Ready;
        }
        
        pUp = up; pDown = down; pLeft = left; pRight = right; pEnter = enter; pEsc = esc;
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
    }

    float avgX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    for (auto& cloud : gClouds) {
        cloud.position.x += cloud.speed * dt;
        if (cloud.position.x > avgX + 350.0f) cloud.position.x = avgX - 450.0f;
    }

    float skyAngle = gGame.time * 0.05f;
    gSun.position.y = std::cos(skyAngle) * 120.0f;
    gSun.position.x = avgX + std::sin(skyAngle) * 200.0f;

    static bool previousC = false;
    bool cKey = keyDown('C');
    if (gGame.phase == Phase::Ready && cKey && !previousC) {
        gGame.phase = Phase::Customization;
        previousC = cKey;
        return;
    }
    previousC = cKey;
    
    static bool previousK = false;
    bool kKey = keyDown('K');
    if (gGame.phase == Phase::Ready && kKey && !previousK) {
        gGame.phase = Phase::SkillTree;
        previousK = kKey;
        return;
    }
    previousK = kKey;
    
    if (gGame.phase == Phase::Customization) {
        updateCustomizationMenu(dt);
        return;
    }

    if (gGame.phase == Phase::SkillTree) {
        static bool pUp = false, pDown = false, pLeft = false, pRight = false, pEnter = false, pEsc = false;
        bool up = keyDown(VK_UP) || keyDown('W');
        bool down = keyDown(VK_DOWN) || keyDown('S');
        bool left = keyDown(VK_LEFT) || keyDown('A');
        bool right = keyDown(VK_RIGHT) || keyDown('D');
        bool enter = keyDown(VK_RETURN);
        bool esc = keyDown(VK_ESCAPE);

        if (up && !pUp) gGame.menuSkillSelectedStat = (gGame.menuSkillSelectedStat + 3) % 4;
        if (down && !pDown) gGame.menuSkillSelectedStat = (gGame.menuSkillSelectedStat + 1) % 4;
        if (left && !pLeft) gGame.menuSelectedCharacter = 0;
        if (right && !pRight) gGame.menuSelectedCharacter = 1;

        if (enter && !pEnter) {
            int r = gGame.menuSelectedCharacter;
            int s = gGame.menuSkillSelectedStat;
            int level = gGame.upgrades[r][s];
            int cost = (level + 1) * 2;
            if (level < 5 && gGame.tokens >= cost) {
                gGame.tokens -= cost;
                gGame.upgrades[r][s]++;
                gVoice.PlayActionSFX("upgrade.wav");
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
        if (esc && !pEsc) gGame.phase = Phase::Ready;

        pUp = up; pDown = down; pLeft = left; pRight = right; pEnter = enter; pEsc = esc;
        return;
    }

    if (gGame.phase == Phase::CharacterSelect) {
        static bool pLeft = false, pRight = false, pEnter = false, pEsc = false;
        bool left = keyDown(VK_LEFT) || keyDown('A');
        bool right = keyDown(VK_RIGHT) || keyDown('D');
        bool enter = keyDown(VK_RETURN);
        bool esc = keyDown(VK_ESCAPE);

        if (left && !pLeft) gGame.menuSelectedCharacter = 0;
        if (right && !pRight) gGame.menuSelectedCharacter = 1;

        if (enter && !pEnter) {
            gGame.lead = gGame.menuSelectedCharacter;
            gGame.phase = Phase::LevelSelect;
        }
        if (esc && !pEsc) gGame.phase = Phase::Ready;

        pLeft = left; pRight = right; pEnter = enter; pEsc = esc;
        return;
    }


    bool enter = keyDown(VK_RETURN);
    if (enter && !gGame.previousEnter) {
        if (gGame.phase == Phase::Ready) {
            gGame.phase = Phase::CharacterSelect;
        } else if (gGame.phase == Phase::Paused) {
            gGame.phase = Phase::Running;
        } else if (gGame.phase == Phase::Won) {
            gGame.phase = Phase::LevelSelect;
        }
    }
    gGame.previousEnter = enter;

    bool pause = keyDown('P');
    if (pause && !gGame.previousPause) {
        if (gGame.phase == Phase::Running) gGame.phase = Phase::Paused;
        else if (gGame.phase == Phase::Paused) gGame.phase = Phase::Running;
    }
    gGame.previousPause = pause;

    bool restart = keyDown('R');
    if (restart && !gGame.previousRestart) {
        resetGame();
        gGame.phase = Phase::Running;
    }
    gGame.previousRestart = restart;

    bool swapPressed = keyDown('Q') && !gGame.previousSwap;
    if (swapPressed) {
        gGame.lead = 1 - gGame.lead;
        gGame.message = "Lead swapped to " + (gGame.lead == 0 ? gGame.naya.name : gGame.sol.name) + ".";
        gVoice.CharacterSpeakContextual(gGame.lead == 0 ? gGame.naya : gGame.sol, 3);
        gGame.messageTimer = 0.9f;
    }
    gGame.previousSwap = keyDown('Q');
    
    bool syncPressed = keyDown('E') && !gGame.previousSyncLeap;
    if (syncPressed && gGame.sync >= 45.0f) {
        performSyncLeap();
    }
    gGame.previousSyncLeap = keyDown('E');

    if (gGame.phase != Phase::Running) return;

    gGame.screenShake = std::max(0.0f, gGame.screenShake - dt * 2.5f); 

    if (gGame.gtaMode) {
        tryEnterExitVehicle();
        updateTraffic(dt);
    }
    
    updateDualRunnerSystem(dt);
    updateOpenWorldProcedural();
    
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
            if (gGame.openWorldMode) {
                gGame.openWorldTokens++;
                int oldLevel = gGame.wantedLevel;
                gGame.wantedLevel = std::min(5, gGame.openWorldTokens / 3);
                if (gGame.wantedLevel > oldLevel) {
                    gGame.message = "WANTED LEVEL INCREASED!";
                    gGame.messageTimer = 2.5f;
                    gVoice.PlayActionSFX("alarm.wav");
                }
            }
            gScore += 500;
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

    for (int i = (int)gParticles.size() - 1; i >= 0; i--) {
        gParticles[i].position = add(gParticles[i].position, mul(gParticles[i].velocity, dt));
        gParticles[i].velocity.y -= 4.0f * dt;
        gParticles[i].life -= dt;
        if (gParticles[i].life <= 0) gParticles.erase(gParticles.begin() + i);
    }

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
        gScore += 100;
        gVoice.PlayActionSFX("checkpoint.wav");
    }

    gGame.naya.hitTimer = std::max(0.0f, gGame.naya.hitTimer - dt);
    gGame.sol.hitTimer = std::max(0.0f, gGame.sol.hitTimer - dt);

    // Near miss detection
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
            d.position = add(d.position, mul(dir, d.speed * dt));
            d.position = add(d.position, mul(dir, pSpeed * dt));
            // Stay at a fixed hover height relative to player
            d.position.y = approach(d.position.y, pPos.y + 6.0f, dt * 2.0f);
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
                    gGame.screenShake = 0.75f;
                    gVoice.PlayActionSFX("laser.wav");
                    break; 
                }
            }
        }
    }

    float averageX = (gGame.naya.position.x + gGame.sol.position.x) * 0.5f;
    float finishX = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel].finishX;
    if (averageX >= finishX) {
        gGame.phase = Phase::Won;
        gVoice.PlayActionSFX("win.wav");
        
        bool taskOk = false;
        const LevelDef& currentDef = LEVEL_DEFS[gGame.currentSeason][gGame.currentLevel];
        
        if (currentDef.targetTokens > 0) {
            taskOk = (gGame.tokens >= currentDef.targetTokens);
        } else if (currentDef.timeLimit > 0.0f) {
            taskOk = (gGame.levelTimer <= currentDef.timeLimit);
        } else if (currentDef.minSync > 0.0f) {
            float avgSync = gGame.syncValTicks > 0 ? (gGame.sumSyncVal / (float)gGame.syncValTicks) : gGame.sync;
            taskOk = (avgSync >= currentDef.minSync);
        } else if (currentDef.minStamina > 0.0f) {
            if (gGame.currentSeason == 0) {
                taskOk = (gGame.naya.stamina >= currentDef.minStamina);
            } else {
                taskOk = (gGame.naya.stamina >= currentDef.minStamina && gGame.sol.stamina >= currentDef.minStamina);
            }
        } else if (currentDef.noDroneHits) {
            taskOk = (gGame.laserHits == 0);
        } else if (currentDef.speedThreshold > 0.0f) {
            float avgSpeed = gGame.xSpeedTicks > 0 ? (gGame.sumXSpeed / (float)gGame.xSpeedTicks) : 0.0f;
            taskOk = (avgSpeed >= currentDef.speedThreshold);
        } else if (currentDef.targetSyncLeaps > 0) {
            taskOk = (gGame.syncLeapCount >= currentDef.targetSyncLeaps);
        } else if (gGame.currentSeason == 0 && gGame.currentLevel == 2) {
            taskOk = (gGame.flow >= 1.3f);
        } else if (gGame.currentSeason == 1 && gGame.currentLevel == 2) {
            taskOk = (gGame.flow >= 1.5f);
        } else {
            taskOk = true;
        }
        
        gGame.levelCompleted[gGame.currentSeason][gGame.currentLevel] = true;
        if (taskOk) {
            gGame.taskCompleted[gGame.currentSeason][gGame.currentLevel] = true;
            gGame.message = "TASK COMPLETE! LEVEL WON!";
        } else {
            gGame.message = "LEVEL FINISHED (TASK FAILED)";
        }
        gGame.messageTimer = 3.5f;
        saveProgression();
    }

    // Save ghost data if new best time
    if (gGame.phase == Phase::Won && gGame.levelTimer < gGhostRuns[gGame.currentSeason][gGame.currentLevel].bestTime) {
        gGhostRuns[gGame.currentSeason][gGame.currentLevel].bestTime = gGame.levelTimer;
        gGhostRuns[gGame.currentSeason][gGame.currentLevel].frames = gCurrentRunFrames;
    }
}

