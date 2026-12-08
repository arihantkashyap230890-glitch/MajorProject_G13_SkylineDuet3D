#pragma once

#include "Content.h"
#include "../audio/VoiceSystem.h"

class SkylineGame {
public:
    SkylineGame();
    void Run();

private:
    static constexpr float STREET_Y = -12.0f;
    static const int MAX_ATMOSPHERIC_PARTICLES = 80;

    Vec3 normalize(Vec3 a);
    Vec3 lerpVec(const Vec3& a, const Vec3& b, float t);
    COLORREF shade(COLORREF color, float factor);
    COLORREF lerpColor(COLORREF a, COLORREF b, float t);
    Color GdiToRaylibColor(COLORREF ref);
    COLORREF rgb(int r, int g, int b);
    bool keyDown(int virtualKey);
    COLORREF applyFog(COLORREF color, float depth, COLORREF skyHorizon);
    COLORREF getPresetColor(int preset);
    void initAtmosphericParticles();
    void updateAndRenderAtmosphericParticles(float dt, Vector3 center, Color skyColor);
    GameCamera makeCamera();
    bool surfaceAt(float x, float z, SurfaceHit& hit, float margin, int* platformIdx = nullptr, int* obstacleIdx = nullptr);
    bool roofAt(float x, float z, float& top);
    bool landingSurfaceBetween(Vec3 previous, Vec3 current, float& top, int* platformIdx = nullptr, int* obstacleIdx = nullptr);
    bool findMantleSurface(const Runner& runner, float& top, Vec3& snapPosition);
    bool resolveSideCollision(Runner& runner, Vec3 previous);
    void addObstacleOnSurface(float x, float z, float width, float depth, float height, COLORREF color, COLORREF trim, bool climbable, const std::string& kind);
    void spawnPlane(float x, float z, float speed);
    void spawnPowerUp(float x, float z, const std::string& type);
    void spawnEnergyDrink(float x, float z);
    void spawnDrone(float x, float z, float radius, float speed, bool isPolice = false, bool isBoss = false);
    void spawnCitizen(float x, float z, float height = -1000.0f);
    void spawnExplosion(Vec3 pos, COLORREF color);
    void triggerNearMiss(Runner& runner);
    void performSyncLeap();
    void resetKite();
    void updateKite(float dt);
    void saveProgression();
    void loadProgression();
    bool isSeasonUnlocked(int season);
    void resetLevelStats();
    void setupCourse();
    Runner makeRunner(const std::string& name, const std::string& role, const std::string& ability, float x, float y, float z, COLORREF suit, COLORREF trim, COLORREF gear, COLORREF trail, COLORREF hair, COLORREF skin);
    void resetGame();
    void updateRunnerMovement(Runner& runner, float dt, bool isLead, float moveXInput, float moveZInput, bool jumpPressed, bool dashPressed, bool slidePressed);
    void updateDualRunnerSystem(float dt);
    void updateWind(float dt);
    void updateBirds(float dt);
    void updatePlanes(float dt);
    void updateFlyingCars(float dt);
    void updateDragons(float dt);
    void collectEnergyDrinks();
    void updateChemistry(float dt);
    void triggerChemistryDialogue(const std::string& text, COLORREF color);
    void updateCustomizationMenu(float dt);
    void spawnOpenWorldChunk(int cx, int cz, COLORREF theme);
    void updateOpenWorldProcedural();
    void updateGame(float dt);
    void drawDynamicShadow3D(Vector3 pos, float height, float radius, float sunX, float sunY, float dayFactor);
    void drawRooftopDetail3D(const RooftopDetail& d, Color skyColor);
    void drawBird3D(const Bird& b, Color skyColor);
    float getBeatIntensity();
    bool isBeatTick();
    void drawBuilding3D(const Building& b, bool isBackdrop, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY);
    void drawObstacle3D(const Obstacle& obs, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY);
    void drawMovingPlatform3D(const MovingPlatform& p, Color skyColor, float dayFactor, float beatIntensity, float sunX, float sunY);
    void drawHair3D(Vector3 headPos, Color hairColor, int hairStyle, float scale);
    void drawArm3D(Vector3 jointPos, int side, float swingAngle, Color skin, Color suit, Color gear);
    void drawLeg3D(Vector3 jointPos, int side, float strideAngle, Color suit, Color gear, float heightScale);
    void drawHackTerminal3D(const HackTerminal& ht, Color skyColor);
    void drawRunner3D(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor);
    void drawGhostRunner3D(const Runner& r, Color skyColor, float sunX, float sunY, float dayFactor);
    void drawKite3D();
    void drawDrone3D(const Drone& d, Color skyColor);
    void drawFlyingCar3D(const FlyingCar& car, Color skyColor);
    void drawPlane3D(const Plane& plane, Color skyColor);
    void drawTree3D(const Tree& t, Color skyColor);
    void drawDragon3D(const Dragon& d, Color skyColor);
    void drawCitizen3D(const Citizen& c, Color skyColor);
    void drawPowerUp3D(const PowerUp& p, Color skyColor);
    void drawEnergyDrink3D(const EnergyDrink& ed, Color skyColor);
    void drawPlayfieldGuides3D();
    void drawWindIndicator2D(int x, int y);
    void drawMinimap2D(int x, int y, int w, int h);
    void drawSyncTether3D(Color tetherCol);
    void DrawTextShadowRaylib(const char* text, int x, int y, int size, Color color);
    void drawStatusBarRaylib(int x, int y, int w, int h, float value, Color color);
    void drawSkillTree2D();
    void drawCharacterSelect2D();
    void drawCustomizationMenu2D();
    void drawLevelSelect2D();
    void drawSpeedLines2D(float flow);
    void render();

    int gWidth = 1280;
    int gHeight = 720;
    GameState gGame{};
    CustomizationMenu gCustomize{};
    Kite gKite{};

    std::vector<Building> gBuildings;
    std::vector<Obstacle> gObstacles;
    std::vector<Cloud> gClouds;
    std::vector<Building> gBackdrop;
    std::vector<Token> gTokens;
    std::vector<FlyingCar> gFlyingCars;
    std::vector<Particle> gParticles;
    std::vector<Checkpoint> gCheckpoints;
    std::vector<Plane> gPlanes;
    Sun gSun{};
    std::vector<Tree> gTrees;
    std::vector<RooftopDetail> gRooftopDetails;
    std::vector<Dragon> gDragons;
    std::vector<Drone> gDrones;
    std::vector<Citizen> gCitizens;
    std::vector<Bird> gBirds;
    std::vector<PowerUp> gPowerUps;
    std::vector<MovingPlatform> gMovingPlatforms;
    std::vector<EnergyDrink> gEnergyDrinks;
    std::vector<RainDrop> gRainDrops;
    std::vector<Puddle> gPuddles;
    std::vector<HackTerminal> gHackTerminals;
    std::vector<StreetVehicle> gStreetVehicles;
    std::vector<StreetVehicle> gTrafficCars;
    std::vector<GhostFrame> gCurrentRunFrames;

    Music gBGM{};
    GhostRun gGhostRuns[3][10]{};
    AtmosphericParticle gAtmosphericParticles[MAX_ATMOSPHERIC_PARTICLES]{};
    VoiceSystem gVoice{};

    float gLightningTimer = 5.0f;
    float gLightningFlash = 0.0f;
    Vec3 gLightningPos = {0.0f, 0.0f, 0.0f};
    float gNearMissTimer = 0.0f;
    float gBoostFOV = 1.0f;
    int gLastNearMissObstacleIdx = -1;
    int gDifficulty = 1;
    int gScore = 0;

    Vec3 gCamPos = { -15.0f, 6.0f, 0.0f };
    Vec3 gCamTarget = { 10.0f, 1.5f, 0.0f };
    float gCamTilt = 0.0f;
    float gCamTiltTarget = 0.0f;
    float gCamBobY = 0.0f;
    float gCamSwayZ = 0.0f;
    float gCamSwayY = 0.0f;

    Shader gCelShader{};
    Shader gBloomShader{};
    RenderTexture2D gScreenTarget{};
    int gBuildingTextureTypeLoc = -1;
};
